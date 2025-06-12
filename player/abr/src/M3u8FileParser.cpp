/*
 * Copyright (c) 2012: NDS Limited
 *
 * P R O P R I E T A R Y  &  C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with any
 * other associated intellectual property rights are vested in NDS Limited and
 * may not be used except in accordance with the terms of the licence that you
 * have entered into with NDS Limited. Use of this material without an express
 * licence from NDS Limited shall be an infringement of copyright and any other
 * intellectual property rights that may be incorporated with this material.
 *
 * $Id: $
 */
#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT

#include "M3u8FileParser.h"

#include "M3u8MediaSource.h"
#include "SegmentCount.h"
#include "DeliveryMode.h"
#include "Casts.h"
#include "ProtocolCommon.h"

#include <stdlib.h>

namespace abr {

namespace m3u8 {

const Primitive<unsigned int> M3u8FileParser::initial_ReloadFactor = 0;
const Primitive<unsigned int> M3u8FileParser::second_ReloadFactor = 1;

porting::string M3u8FileParser::ReloadContext::toString() const {
     porting::string ret = porting::string("   currentTime: ") + porting::lexical_cast<porting::string>(static_cast<long>(currentTime)) +
        ",  lastReadTime: "+ porting::lexical_cast<porting::string>(lastReadTime) +
        ",  manifestHasChanged: "+ porting::lexical_cast<porting::string>(manifestHasChanged) +
        ",  labelledBitrate: "+ labelledBitrate +
        ",  currentSegment: "+ porting::lexical_cast<porting::string>(currentSegment) +
        ",  allowUpdateNextReloadFactor: "+ porting::lexical_cast<porting::string>(allowUpdateNextReloadFactor) +
        ",  currentBufferDuration: "+ porting::lexical_cast<porting::string>(currentBufferDuration)
        ;
     return ret;
}

void M3u8FileParser::accept(IFileParserVisitor& visitor){
    visitor.visit(*this);
}


M3u8FileParser::M3u8FileParser(
    const porting::string &fileLocation,
    const porting::string &fileName,
    const ParserRegister::TokenType manifestFileType,
    const DurationMs livePointGuardMs,
    const short ptsBurstAdaptationMs,
    const ABR_SESSION_TYPE sessionType) :
        FileParserBase(livePointGuardMs),
        m_tagMap(M3u8Tag::createTagMap()),
        m_lastBitrate(""),
        m_fileName(fileName),
        m_abrSessionType(sessionType){

    porting::string theFullFileName;
    if(fileName.find(":") != porting::string::npos) {
        theFullFileName = fileName;
    } else {
        theFullFileName = fileLocation + fileName;
    }

    m_masterPlaylistFilename = theFullFileName;
    m_dateRangeParser.reset(new DateRangeParser());
    m_dateRanges.reset(new DateRanges());
}


porting::auto_ptr<M3u8ContentLoader> M3u8FileParser::getM3u8ContentLoader(
    const porting::vector<char> &doc,
    porting::shared_ptr<ByteRangeUri> fileDetails,
    porting::shared_ptr<DateRanges> dateRanges) {

    return porting::auto_ptr<M3u8ContentLoader>(
                 new M3u8ContentLoader(doc,
                                       fileDetails,
                                       m_tagMap,
                                       dateRanges,
                                       (m_ignoreLastPlaylist) ? porting::shared_ptr<M3u8MediaSourceSet>() : m_lastMediaSourceSet));
}

porting::shared_ptr<DateRanges> M3u8FileParser::getDateRanges() {
    return m_dateRanges;
}

bool M3u8FileParser::parseDocument(porting::shared_ptr<DateRanges> dateRanges,
                                   const porting::vector<char> &doc,
                                   const porting::string &filePath,
                                   const porting::string& responseTime,
                                   const porting::string &lastBitrate) {
    m_dateRanges = dateRanges;
    return parseDocument(doc, filePath, responseTime, lastBitrate);
}

bool M3u8FileParser::parseDocument(const porting::vector<char> &doc,
                                   const porting::string &filePath,
                                   const porting::string& responseTime,
                                   const porting::string &lastBitrate) {
    // parse the document into an internal storage class
    porting::auto_ptr<M3u8ContentLoader> contentLoader = getM3u8ContentLoader(
        doc,
        porting::shared_ptr<ByteRangeUri>(new ByteRangeUri(make_pair(Uri(filePath), Uri(m_fileName)))),
        m_dateRanges);
    (*contentLoader)();
    m_isValid = contentLoader->parsedOk(m_errorStatus);
    m_mediaSequenceOfLastPlaylist = contentLoader->getCurrentMediaSequence();

    if (m_isValid) {
        // Update the last bitrate
        if (Label::hasBitrate(lastBitrate))
        {
            m_lastBitrate = lastBitrate;
        }
        URL_TYPE urlType = contentLoader->getUrlType();

        switch (urlType) {
        case URL_TYPE_MASTER_PLAYLIST:
            // This is an initial parse or re-parse of a master index file, so use the
            // fresh set of representations generated by the parsing of the master index document.
            // The following information will remain unknown until a media source playlist is parsed:
            // - 1) asset type: a Live or VOD asset
            // - 2) target duration
            {
                // update representations info.
                m_representations = contentLoader->getRepresentations();
                if (m_representations.empty()) {
                    // something must have gone wrong with the parse
                    m_isValid = false;
                } else {
                    if (contentLoader->getTargetTuningTimeMs(m_targetTuningTimeMs)) {
                        m_targetTuningTimeIsSet = SET_IN_MASTER_PLAYLIST;
                    }
                    if (contentLoader->getStartOffsetMs(m_startOffsetMs)) {
                        m_startOffsetIsSet = SET_IN_MASTER_PLAYLIST;
                    }
                }
            }

            break;

        case URL_TYPE_MEDIA_PLAYLIST:
            // there are two valid scenarios when parsing a document containing a media source set
            // 1) a master index has not been parsed previously: therefore it doesn't exist and this is single bitrate content
            // 2) there is a representation in the previously parsed master index file to match the uri of this document

            // Check for scenario 1: there is no master index file
            if (m_representations.empty()) {
                // create a new representation set with a single default representation populated with the media source set
                M3u8RepresentationSet temp = contentLoader->getDefaultRepresentationSet();
                m_representations.swap(temp);
                const M3u8Representation* rep = m_representations.getFirstNonEmptyRepresentation(isTrickSpeedModeEnabled());
                if (NULL == rep ||
                    !rep->getMediaSourceSet().get() ||
                    rep->getMediaSourceSet()->empty()) {
                    // an empty media source set must mean that the document was not parsed successfully
                    m_isValid = false;
                }
            } else {
                // Scenario 2: there is a representation in the previously parsed master index document to match the
                //             uri of this media source playlistdocument

                // Populate the matching representation with the parsed contents of the media source playlist document
                m_isValid = m_representations.populateRepresentation(lastBitrate.empty() ?
                                                                         filePath :
                                                                         m_representations.getPlaylistUrl(lastBitrate, isTrickSpeedModeEnabled()).absoluteUri,
                                                                      lastBitrate,
                                                                     *contentLoader);

                if (m_isValid) {
                    // asset type and target duration can now be updated from the parsed contents of the media source playlist document
                    m_assetType = contentLoader->getAssetType();
                    m_isDynamicallyUpdating = contentLoader->isDynamicallyUpdating();
                    m_targetDuration = contentLoader->getTargetDuration();
                }
                // Media playlist target tune times override Master playlist values
                if (contentLoader->getTargetTuningTimeMs(m_targetTuningTimeMs)) {
                    m_targetTuningTimeIsSet = SET_IN_THIS_MEDIA_PLAYLIST;
                } else if (m_targetTuningTimeIsSet != SET_IN_MASTER_PLAYLIST) {
                    m_targetTuningTimeIsSet = NOT_SET;
                } else { // Else clause is required for MISRA compliance
                }
                // Media playlist start offset values do NOT override Master playlist values
                // Spec says values MUST be the same in Master and Media playlist
                if (m_startOffsetIsSet != SET_IN_MASTER_PLAYLIST) {
                    if (contentLoader->getStartOffsetMs(m_startOffsetMs)) {
                        m_startOffsetIsSet = SET_IN_THIS_MEDIA_PLAYLIST;
                    }
                } else {
#ifdef ABR_ENABLE_LOGGING
                    DurationMs mediaStartOffset = 0;
                    if (contentLoader->getStartOffsetMs(mediaStartOffset)) {
                        if(mediaStartOffset != m_startOffsetMs) {
                            LOG_WARNING("Media playlist has different EXT-X-START:TIME-OFFSET value to Master playlist ( "
                                + porting::lexical_cast<porting::string>(mediaStartOffset) + " != "
                                + porting::lexical_cast<porting::string>(m_startOffsetMs) +
                                " ), ignoring media playlist value");
                        }
                    }
#endif
                }
            }

            break;

        case URL_TYPE_UNKNOWN:
        default:
            // this shouldn't happen
            m_isValid = false;
            break;
        }
    }

    if (m_abrSessionType == ABR_SESSION_TYPE_NRTRECORDING) {
        // Save the previously parsed media sources for NRT sessions in order to
        // provide them to the content loader so it can optimise the next parse
        m_lastMediaSourceSet = contentLoader->getMediaSources();
    }

    return m_isValid;
}

porting::map<porting::string, ParserRegister::TokenType> M3u8FileParser::getExtensionDetails() {
    return
        porting::map_list_of<porting::string, ParserRegister::TokenType>
            ("m3u8", MANIFEST_M3U8)
            ("m3u", MANIFEST_M3U);
}

porting::map<porting::string, ParserRegister::TokenType> M3u8FileParser::getContentTypeDetails() {
    return
        porting::map_list_of<porting::string, ParserRegister::TokenType>
            ("application/vnd.apple.mpegurl", MANIFEST_M3U8)
            ("audio/mpegurl", MANIFEST_M3U);
}

ABR_ASSET_TYPE M3u8FileParser::getAssetType() const {
    return m_assetType;
}

DurationMs M3u8FileParser::getTargetDuration() const {
    return m_targetDuration;
}

bool M3u8FileParser::isPlaylistValid(const porting::string& labelledBitrate) const {
    bool segmentRangeIsValid = m_isValid;

    if (segmentRangeIsValid) {
        const porting::shared_ptr<M3u8MediaSourceSet> mediaSources = m_representations.getMediaSourceSet(labelledBitrate, isTrickSpeedModeEnabled());
        if (!mediaSources.get() || mediaSources->empty()) {
            segmentRangeIsValid = false;
        }
    }

    if (segmentRangeIsValid == false) {
        LOG_WARNING("Playlist for the bitrate " + labelledBitrate + " is invalid.");
    }

    return segmentRangeIsValid;
}

void M3u8FileParser::getSegmentRange(unsigned long &startChunk, unsigned long &endChunk, const porting::string& labelledBitrate, const bool requestPreviousPlaylist) const {
    if (m_isValid || (!m_isValid && requestPreviousPlaylist)) {
        const porting::shared_ptr<M3u8MediaSourceSet> mediaSources = m_representations.getMediaSourceSet(labelledBitrate, isTrickSpeedModeEnabled());

        if (mediaSources.get() && !mediaSources->empty()) {
            startChunk = mediaSources->front().m_mediaSequenceNo;
            endChunk = mediaSources->back().m_mediaSequenceNo;
        } else {
            LOG_WARNING("Cannot resolve segment range.");
        }
    }
}

bool M3u8FileParser::getLivePosition(const porting::string& labelledBitrate, DurationMs& livePosition, BaseBandwidthPolicy& policy, unsigned long* liveSequenceNumber) const {

    unsigned long first = 0, last = 0;
    unsigned long liveSequenceNo = 0;
    M3u8MediaSource* liveMediaSource = NULL;

    if(isValid()) {
        getSegmentRange(first, last, labelledBitrate);
        DurationMs prescribedStartOffset = 0;
        M3u8FileParser::PlaylistTagSetLocation tagLoc = getStartOffsetMs(prescribedStartOffset);
        if (tagLoc != M3u8FileParser::NOT_SET && prescribedStartOffset >= 0) {
            // distance from 'first'

            getSegmentByTime(labelledBitrate, prescribedStartOffset, liveSequenceNo);
            if (liveSequenceNo == (unsigned long)CommonPerTypeState::CommonSegmentDetails::INVALID_SEGMENT) {
                LOG_WARNING("Couldn't find the exact segment by time. Live position will be the end of last segment.");
            }

        } else if (prescribedStartOffset < 0) {
            //distance from 'end'
            DurationMs timeUntil = 0;
            bool found = false;
            M3u8RepresentationSet::const_iterator repSetIter;
            for (repSetIter = m_representations.begin(); repSetIter != m_representations.end() && !found; ++repSetIter) {
                for (size_t j = 0; j < repSetIter->m3u8RepresentationSetItems.size(); ++j) {
                    if (repSetIter->m3u8RepresentationSetItems[j]->getLabel() == labelledBitrate) {
                        const M3u8MediaSource* src = repSetIter->m3u8RepresentationSetItems[j]->getMediaSourceBySequenceId(last, timeUntil);
                        if (src != NULL) {
                            timeUntil += static_cast<DurationMs>(src->m_durationMs);
                        }
                        found = true;
                        break;
                    }
                }
            }
            // prescribed start will be a negative number in this case, so += is used
            timeUntil += prescribedStartOffset;
            if (timeUntil < 0) {
                timeUntil = 0;
            }

            getSegmentByTime(labelledBitrate, timeUntil, liveSequenceNo);
            if (liveSequenceNo == (unsigned long)CommonPerTypeState::CommonSegmentDetails::INVALID_SEGMENT) {
                LOG_WARNING("Couldn't find the exact segment by time. Live position will be the start of first segment.");
                liveSequenceNo = first;
            }
        } else {
            // find the live chunk number
            liveSequenceNo = last - getTuneDistanceFromLive(labelledBitrate) + 1;
            if (liveSequenceNo < first) {
                liveSequenceNo = first;
            }
        }
        // calculate the position
        liveMediaSource = const_cast<M3u8MediaSource*>(getMediaSourceByLabelAndSequenceId(labelledBitrate, liveSequenceNo, livePosition));
        if (NULL != liveSequenceNumber && NULL != liveMediaSource) {
            *liveSequenceNumber = liveMediaSource->m_mediaSequenceNo;
        }
    } else {
        LOG_ERROR("Document is invalid, cannot get live position.");
    }
    return (liveMediaSource != NULL);
}

bool M3u8FileParser::getPositionByFragmentUriDetails(const porting::string& labelledBitrate, const ByteRangeUri& fragmentUriDetails, DurationMs& position) {

    M3u8RepresentationSet::const_iterator repIter;
    unsigned int pos = getRepresentationByLabel(labelledBitrate, repIter);
    if (repIter != m_representations.end()) {
        return (NULL != repIter->m3u8RepresentationSetItems[pos]->getMediaSourceByUriDetails(fragmentUriDetails, position));
    }
    return false;
}

DurationMs M3u8FileParser::getSegmentLengthMs(const porting::string& labelledBitrate) const {
    DurationMs chunkDurationMs = 0;
    DurationMs durationMs = 0;
    const porting::shared_ptr<M3u8MediaSourceSet> mediaSources = m_representations.getMediaSourceSet(labelledBitrate, isTrickSpeedModeEnabled());

    if (mediaSources.get() && !mediaSources->empty()) {
        for (
            porting::vector<M3u8MediaSource>::const_iterator mediaSourceIter = mediaSources->begin();
            mediaSourceIter != mediaSources->end();
            ++mediaSourceIter) {
            durationMs += mediaSourceIter->m_durationMs;
        }
        chunkDurationMs = durationMs / static_cast<unsigned int>(mediaSources->size());
    } else {
        LOG_ERROR("Cannot resolve segment length");
    }

    return chunkDurationMs;
}

bool M3u8FileParser::getTimeUntilSegment(const porting::string& labelledBitrate, unsigned long segmentNo, DurationMs& timeUntilSegment, bool iframeSegment) const {
    timeUntilSegment = 0;
    bool found = false;
    bool done = false;
    const porting::shared_ptr<M3u8MediaSourceSet> mediaSources = m_representations.getMediaSourceSet(labelledBitrate, isTrickSpeedModeEnabled());
    if (mediaSources.get() && !mediaSources->empty()) {
        for (MediaSourceIterator mediaSourceIter = mediaSources->begin();
             mediaSourceIter != mediaSources->end();
             ++mediaSourceIter) {
            // If this segment is after a discontinuity, compare change in UTC time to see the duration that has passed
            timeUntilSegment += discontinuityGapSizeFromUtcTimestamp(mediaSourceIter, mediaSourceIter == mediaSources->begin(), false);

            if(mediaSourceIter->m_mediaSequenceNo == segmentNo) {
                found = true;
                done = true;
            } else if(mediaSourceIter->m_mediaSequenceNo < segmentNo) {
                timeUntilSegment += static_cast<DurationMs>(mediaSourceIter->m_durationMs);
            } else {
                found = false;
                done = true;
            }
            if (done) {
                break;
            }
        }
    }

    if(!found) {
        timeUntilSegment = 0;
        LOG_LOW("Segment " + porting::lexical_cast<porting::string>(segmentNo) + " could not be found. Time until segment is set to 0.");
    } else {
        LOG_LOW("Segment " + porting::lexical_cast<porting::string>(segmentNo) +
            " is " + porting::lexical_cast<porting::string>(timeUntilSegment) +
            "ms from the start of the playlist");
    }

    return found;
}

bool M3u8FileParser::getTimeBetweenSegments(const porting::string& labelledBitrate,
                                            const unsigned long startFragmentId,
                                            const unsigned long endFragmentId,
                                            DurationMs& timeUntilSegment) const {
    timeUntilSegment = 0;
    bool foundStart = false, foundEnd = false;
    const porting::shared_ptr<M3u8MediaSourceSet> mediaSources = m_representations.getMediaSourceSet(labelledBitrate, isTrickSpeedModeEnabled());

    if (mediaSources.get() && !mediaSources->empty()) {
        porting::vector<M3u8MediaSource>::const_iterator mediaSourceIter;
        for (mediaSourceIter = mediaSources->begin(); mediaSourceIter != mediaSources->end(); ++mediaSourceIter) {
            if(!foundStart && mediaSourceIter->m_mediaSequenceNo == startFragmentId) {
                foundStart = true;
            }

            if(foundStart) {
                // If this segment is after a discontinuity, compare change in UTC time to see the duration that has passed
                if (startFragmentId != endFragmentId) {
                    timeUntilSegment += discontinuityGapSizeFromUtcTimestamp(mediaSourceIter, mediaSourceIter == mediaSources->begin(), false);
                }
                if(mediaSourceIter->m_mediaSequenceNo == endFragmentId) {
                    foundEnd = true;
                    break;
                } else if(mediaSourceIter->m_mediaSequenceNo < endFragmentId) {
                    timeUntilSegment += static_cast<DurationMs>(mediaSourceIter->m_durationMs);
                } else {
                    break;
                }
            }
        }
    }
    if(!foundEnd) {
        timeUntilSegment = 0;
    } else {
        LOG_LOW("Segment " + porting::lexical_cast<porting::string>(endFragmentId) +
            " is " + porting::lexical_cast<porting::string>(timeUntilSegment) +
            "ms after segment " + porting::lexical_cast<porting::string>(startFragmentId));
    }
    return foundEnd;
}

void M3u8FileParser::getSegmentByTime(const porting::string& labelledBitrate, DurationMs timeUntilSegment, unsigned long& segmentNo, bool iframeSegment) const {
    DurationMs timeSinceStart = 0;
    bool found = false;
    const porting::shared_ptr<M3u8MediaSourceSet> mediaSources = m_representations.getMediaSourceSet(labelledBitrate, isTrickSpeedModeEnabled());
    if (mediaSources.get() && !mediaSources->empty()) {
        for (
            MediaSourceIterator mediaSourceIter = mediaSources->begin();
            mediaSourceIter != mediaSources->end();
            ++mediaSourceIter) {

            // If this segment is after a discontinuity, compare change in UTC time to see the duration that has passed
            timeSinceStart += discontinuityGapSizeFromUtcTimestamp(mediaSourceIter, mediaSourceIter == mediaSources->begin(), false);

            DurationMs nextSegment = timeSinceStart + static_cast<DurationMs>(mediaSourceIter->m_durationMs);
            if (nextSegment > timeUntilSegment)
                if(timeUntilSegment >= timeSinceStart || mediaSourceIter->m_discontinuityOffsetFromPrevious == 1) {
                segmentNo = mediaSourceIter->m_mediaSequenceNo ;
                found = true;
                break;
            }
            timeSinceStart = nextSegment;
        }
    }

    if(!found) {
        segmentNo = (unsigned long)CommonPerTypeState::CommonSegmentDetails::INVALID_SEGMENT;
        LOG_LOW("Could not find segment " + porting::lexical_cast<porting::string>(timeUntilSegment) + "ms from the start of the playlist.");
    } else {
        LOG_LOW("Segment found " + porting::lexical_cast<porting::string>(timeUntilSegment) +
            "ms from the start of the playlist is "+
            porting::lexical_cast<porting::string>(segmentNo));
    }
}

void M3u8FileParser::getUtcSegmentRange(UtcTimeInstant& begin,UtcTimeInstant& end, const porting::string& labelledBitrate) const {
    porting::shared_ptr<M3u8MediaSourceSet> mediaSources;
    if(labelledBitrate.empty()) {
        // no bitrate specified - use first non-empty one
        const M3u8Representation* rep = m_representations.getFirstNonEmptyRepresentation(isTrickSpeedModeEnabled());
        if(rep) {
            mediaSources = rep->getMediaSourceSet();
        }
    } else {
        mediaSources = m_representations.getMediaSourceSet(labelledBitrate, isTrickSpeedModeEnabled());
    }
    if(mediaSources) {
        if (mediaSources.get() && !mediaSources->empty()) {
            begin = mediaSources->front().m_utcAsEpochMs;
            end = UtcTimeInstant(mediaSources->back().m_utcAsEpochMs() + mediaSources->back().m_durationMs);
        }
    }
}

int M3u8FileParser::getReviewBufferDepthInSegments(const porting::string& labelledBitrate) const {
    int ret = 0;
    if (isValid()) {
        unsigned long startChunk = 0;
        unsigned long endChunk = 0;
        getSegmentRange(startChunk, endChunk, labelledBitrate);
        ret = static_cast<int>(endChunk - startChunk + 1);
    }

    return ret;
}

porting::vector<ABR_SUBCHANNEL_DETAIL> M3u8FileParser::getSubchannelDetails() {
    return m_representations.getSubchannelCollection(isTrickSpeedModeEnabled());
}

void M3u8FileParser::parseDateRanges(porting::shared_ptr<DateRanges> dateRanges,
                                     const UtcTimeInstant& programDateTime,
                                     const DurationMs segmentDuration,
                                     porting::shared_ptr<DownloadableSegment> segment) {
    m_dateRangeParser->parse(dateRanges, programDateTime, segmentDuration, segment);
}

ByteRangeUri M3u8FileParser::generateURI(const porting::string &baseURL,
                                 const porting::string &streamLabel,
                                 const unsigned long chunkNumber,
                                 porting::shared_ptr<crypt::DecryptionKey> &decryptionKey,
                                 porting::string &manifestUri) const {

    ByteRangeUri uriDetails;

    DurationMs currentPositionMs;
    const M3u8MediaSource *const mediaSource = getMediaSourceByLabelAndSequenceId(streamLabel, chunkNumber, currentPositionMs);
    if (NULL != mediaSource) {
        uriDetails = *mediaSource->m_uriDetails;
        decryptionKey = mediaSource->m_decryptionKey;
    } else {
        LOG_ERROR(
            "Could not find media source for media sequence number " +
             porting::lexical_cast<porting::string>(chunkNumber) +
             " in representation '" +
             streamLabel +
             "'.");
    }

    manifestUri = getPlaylistUrl(streamLabel).absoluteUri;
    return uriDetails;
}

ByteRangeUri M3u8FileParser::generateURI(const porting::string &streamLabel,
                                 CurrentPosition& currentPosition,
                                 const NEXT_FRAGMENT_DIRECTION nextFragmentDirection,
                                 porting::shared_ptr<crypt::DecryptionKey> &decryptionKey,
                                 porting::string &manifestUri,
                                 unsigned long& sequenceNumber,
                                 DurationMs& chunkDuration,
                                 int& streamId) const {

    ByteRangeUri uriDetails;
    M3u8RepresentationSet::const_iterator repIter;
    unsigned int pos = getRepresentationByLabel(streamLabel, repIter);
    if (repIter != m_representations.end()) {

        if(!(currentPosition.playlistPosition != INVALID_POSITION ||
           (currentPosition.playlistPosition == INVALID_POSITION && currentPosition.presentationPosition == INVALID_POSITION)))
        {
            DurationMs foundPosition = INVALID_POSITION;
            const M3u8MediaSource *const mediaSource =
                repIter->m3u8RepresentationSetItems[pos]->getMediaSourceByRelativeUri(currentPosition.currentFragmentUri, foundPosition);
            if(mediaSource != NULL) {
                currentPosition.playlistPosition = foundPosition;
            }
        }

        if(currentPosition.playlistPosition != INVALID_POSITION ||
           (currentPosition.playlistPosition == INVALID_POSITION && currentPosition.presentationPosition == INVALID_POSITION)) {

            const M3u8MediaSource *const mediaSource =
                repIter->m3u8RepresentationSetItems[pos]->getMediaSourceByDirection(currentPosition.playlistPosition, nextFragmentDirection);
            if (mediaSource) {
                uriDetails = *mediaSource->m_uriDetails;
                decryptionKey = mediaSource->m_decryptionKey;
                sequenceNumber = mediaSource->m_mediaSequenceNo;
                chunkDuration = static_cast<DurationMs>(mediaSource->m_durationMs);
                currentPosition.currentFragmentUri = mediaSource->m_uriDetails.get()->getRelativeUri();
                streamId = repIter->m3u8RepresentationSetItems[pos]->getStreamUniqueId();
            } else {
                LOG_ERROR("Could not find media source for position " +
                    porting::lexical_cast<porting::string>(currentPosition.playlistPosition) + " in representation '" + streamLabel + "'.");
            }
        } else {
                LOG_ERROR("Could not find media source for presentation position " +
                    porting::lexical_cast<porting::string>(currentPosition.presentationPosition) + " in representation '" + streamLabel + "'.");
        }
    } else {
        LOG_ERROR("Could not find representation for stream label '" + streamLabel + "'.  Cannot resolve chunk.");
    }
    manifestUri = getPlaylistUrl(streamLabel).absoluteUri;
    return uriDetails;
}

void M3u8FileParser::generateURI(const porting::string &streamLabel,
                             const unsigned long chunkNumber,
                             porting::shared_ptr<crypt::DecryptionKey> &decryptionKey,
                             porting::string &manifestUri,
                             DurationMs& chunkDuration,
                             UtcTimeInstant& utcAsEpochMs,
                             int& streamId,
                             CurrentPosition& currentPosition,
                             ByteRangeUri& chunkUri,
                             ByteRangeUri& mediaInitSectionUri) const {

    M3u8RepresentationSet::const_iterator repIter;
    unsigned int pos = getRepresentationByLabel(streamLabel, repIter);
    if (repIter != m_representations.end()) {

        currentPosition.playlistPosition = INVALID_POSITION;
        const M3u8MediaSource *const mediaSource =
            repIter->m3u8RepresentationSetItems[pos]->getMediaSourceBySequenceId(chunkNumber, currentPosition.playlistPosition);

        if (mediaSource) {
            chunkUri = *mediaSource->m_uriDetails;
            if (mediaSource->m_mediaInitSectionUriDetails.get()) {
                mediaInitSectionUri = *mediaSource->m_mediaInitSectionUriDetails;
            }
            decryptionKey = mediaSource->m_decryptionKey;
            chunkDuration = static_cast<DurationMs>(mediaSource->m_durationMs);
            currentPosition.currentFragmentUri = mediaSource->m_uriDetails.get()->getRelativeUri();
            utcAsEpochMs = mediaSource->m_utcAsEpochMs;
            streamId = repIter->m3u8RepresentationSetItems[pos]->getStreamUniqueId();
        } else {
            LOG_ERROR("Could not find media source for sequence id: " +
                porting::lexical_cast<porting::string>(chunkNumber) + " in representation '" + streamLabel + "'.");
        }

    } else {
        LOG_ERROR("Could not find representation for stream label '" + streamLabel + "'.  Cannot resolve chunk.");
    }
    manifestUri = getPlaylistUrl(streamLabel).absoluteUri;
}

bool M3u8FileParser::isValid() const {
    return m_isValid;
}

bool M3u8FileParser::hasPlaylistBeenLoaded(const porting::string& label) {
    const bool trickSpeedOption = isTrickSpeedModeEnabled();
    bool hasBeenLoaded = false;
    if (!m_representations.empty()) {
        const porting::shared_ptr<M3u8MediaSourceSet> mediaSources = m_representations.getMediaSourceSet(label, trickSpeedOption);
        if (mediaSources.get() != 0) {
            hasBeenLoaded = true;
            if (mediaSources->isReloadRequired()) {
                LOG_LOW(label + " has been loaded, but forcing reload");
                hasBeenLoaded = false;
            }
        }
    }
    return hasBeenLoaded;
}

void M3u8FileParser::forceReloadAfterSwitchToVod() {
    for (M3u8RepresentationSet::const_iterator repIter = m_representations.begin();
         repIter != m_representations.end();
         ++repIter) {

        for (size_t i = 0; i < repIter->m3u8RepresentationSetItems.size(); ++i) {
            const M3u8Representation *rep = repIter->m3u8RepresentationSetItems[i].get();

            porting::shared_ptr<M3u8MediaSourceSet> mediaSources = rep->getMediaSourceSet();
            if (mediaSources.get() != 0) {
                if (mediaSources->getAssetType() != ABR_ASSET_TYPE_VOD) {
                    mediaSources->forceReload(true);
                }
            }
        }
    }
}

void M3u8FileParser::forceReloadAfterMasterPlaylistReload() {
    for (M3u8RepresentationSet::const_iterator repIter = m_representations.begin();
         repIter != m_representations.end();
         ++repIter) {

        for (size_t i = 0; i < repIter->m3u8RepresentationSetItems.size(); ++i) {
            const M3u8Representation *rep = repIter->m3u8RepresentationSetItems[i].get();

            porting::shared_ptr<M3u8MediaSourceSet> mediaSources = rep->getMediaSourceSet();
            if (mediaSources.get() != 0) {
                mediaSources->forceReload(true);
            }
        }
    }
}

void M3u8FileParser::forceReloadOfOtherPlaylists(const porting::string& label) {
    const bool trickSpeedOption = isTrickSpeedModeEnabled();
    for (M3u8RepresentationSet::const_iterator repIter = m_representations.begin();
        repIter != m_representations.end();
        ++repIter) {

        for (size_t i = 0; i < repIter->m3u8RepresentationSetItems.size(); ++i) {
            bool matched = false;
            if (repIter->m3u8RepresentationSetItems[i]->getLabel() == label) {
                // Only match I-Frame playlists for trick speed enabled
                if ((trickSpeedOption && repIter->m3u8RepresentationSetItems[i]->getType() == M3u8Representation::EXT_I_FRAME_STREAM_INF) ||
                    (!trickSpeedOption && repIter->m3u8RepresentationSetItems[i]->getType() != M3u8Representation::EXT_I_FRAME_STREAM_INF)) {
                    matched = true;
                    break;
                }
            }
            if (!matched) {
                const M3u8Representation* rep = repIter->m3u8RepresentationSetItems[i].get();
                porting::shared_ptr<M3u8MediaSourceSet> mediaSources = rep->getMediaSourceSet();
                if (mediaSources.get() != 0) {
                    mediaSources->forceReload(true);
                }
            }
        }
    }
}

bool M3u8FileParser::isReloadRequired(const ReloadContext &context, AbsoluteTimeValue &nextReloadTime) {
    // if the type is GROWING VOD, check if isReloadForVodRequired
    // else do the default behaviour.
    bool reload = false;
    nextReloadTime = context.currentTime; // assume next time is now

    if (getAssetType() == ABR_ASSET_TYPE_LIVE) {
        reload = isReloadForLiveRequired(context, nextReloadTime);
    } else {
        reload = isReloadForVodRequired(context, nextReloadTime);
    }

    return reload;
}

bool M3u8FileParser::isReloadForLiveRequired(const ReloadContext &context, AbsoluteTimeValue &nextReloadTime) {
    bool doReload = false;

    porting::string sch_key = porting::string(Label::hasBitrate(context.labelledBitrate)? "Video" : context.labelledBitrate);
    SchedulersMap::iterator sch = m_schedulers.find(sch_key);
    if(sch == m_schedulers.end()) {
        m_schedulers[sch_key] = getNewFixScheduler();
        sch = m_schedulers.find(sch_key);
    }

    bool trickSpeedOption = isTrickSpeedModeEnabled();

    // If representation is not available yet then a reload is always required for both Live and VOD
    if (!m_representations.empty() && m_representations.getMediaSourceSet(context.labelledBitrate, trickSpeedOption).get() == 0) {
        // no media sources have been parsed yet, so a reload IS required
        doReload = true;
        LOG_LOW("Reloading manifest: representation for " + context.labelledBitrate+ " is empty");
    } else {
        // do this for Live assets
        if (m_isDynamicallyUpdating) {
            unsigned long first = 0, last=0;
            bool closeToLivePoint = false;
            getSegmentRange(first, last, context.labelledBitrate);
            if ((last - first) + 1 < getTuneDistanceFromLive(context.labelledBitrate)) {
                closeToLivePoint = true;
            }
            bool shouldSwitchSchedulers;
            doReload = sch->second->needsToBeReloaded(context, nextReloadTime, shouldSwitchSchedulers, closeToLivePoint);
            if(shouldSwitchSchedulers) {
                switchSchedulers(context);
                doReload = sch->second->needsToBeReloaded(context, nextReloadTime, shouldSwitchSchedulers, closeToLivePoint);
            }
        }
    }

    return doReload;
}

void M3u8FileParser::switchSchedulers(const ReloadContext &context) {

    porting::string sch_key = porting::string(Label::hasBitrate(context.labelledBitrate)? "Video" :context.labelledBitrate);
    SchedulersMap::iterator sch = m_schedulers.find(sch_key);
    if(sch != m_schedulers.end()) {

        if(sch->second->getType() == Reloader::FIX_SCHEDULER) {
            LOG_LOW("Switching to FallbackScheduler");
            AbsoluteTimeValue nextReadTime = sch->second->m_nextReadTime;
            AbsoluteTimeValue nextReadTimePending = sch->second->m_nextReadTimePending;
            unsigned long currentSegment = sch->second->m_currentSegment;
            porting::string currentLabelledBitrate(sch->second->m_currentLabelledBitrate);

            sch->second = getNewFallbackScheduler();
            sch->second->m_nextReadTime = nextReadTime;
            sch->second->m_nextReadTimePending = nextReadTimePending;
            sch->second->m_currentSegment = currentSegment;
            sch->second->m_currentLabelledBitrate = currentLabelledBitrate;

        } else if(sch->second->getType() == Reloader::FALLBACK_SCHEDULER) {
            LOG_LOW("Switching to FixScheduler");
            AbsoluteTimeValue nextReadTime = sch->second->m_nextReadTime;
            AbsoluteTimeValue nextReadTimePending = sch->second->m_nextReadTimePending;
            sch->second = getNewFixScheduler();
            sch->second->m_nextReadTime = nextReadTime;
            sch->second->m_nextReadTimePending = nextReadTimePending;
        } else {
            // Required by Misra
        }
        sch->second->m_isFirstcall = false;
    }
}

bool M3u8FileParser::isReloadForVodRequired(const ReloadContext &context, AbsoluteTimeValue &nextReloadTime){
    bool trickSpeedOption = isTrickSpeedModeEnabled();
    bool doReload = false;
    unsigned long start = 0;
    unsigned long end = 0;
    // If representation is not available yet then a reload is always required for both Live and VOD
    if (!m_representations.empty() && m_representations.getMediaSourceSet(context.labelledBitrate, trickSpeedOption).get() == 0) {
        // no media sources have been parsed yet, so a reload IS required
        doReload = true;
    } else if (m_isDynamicallyUpdating) {
        // if the manifest has changed since the last reload, reinitialise subsequent reload times
        if ( !m_representations.empty() &&
              m_representations.getMediaSourceSet(context.labelledBitrate, trickSpeedOption).get() &&
             !m_representations.getMediaSourceSet(context.labelledBitrate, trickSpeedOption)->empty()) {

            getSegmentRange(start,end,context.labelledBitrate);
            doReload = ((end < context.currentSegment) || (end - context.currentSegment) <= 1); // we have download the penultimate segment in the playlist
            // if not the case but time has elapsed almost to the end of the playlist the reload it.
            if (!doReload) {
                AbsoluteTimeValue lastSegmentDuration = static_cast<AbsoluteTimeValue>(m_representations.getMediaSourceSet(context.labelledBitrate, trickSpeedOption)->rbegin()->m_durationMs);
                DeliveryMode dm;
                AbsoluteTimeValue assetDuration  = getTotalDuration(context.labelledBitrate);

                // NGDEV-59374 Force reload when time elapsed since last reload exceeds last segment duration
                //             to allow accurate asset duration re-calculation in growing VOD
                if(((context.currentTime - context.lastReadTime) >= assetDuration-lastSegmentDuration) ||
                   ((context.currentTime - context.lastReadTime) >= lastSegmentDuration)) {
                    doReload = true;
                    LOG_MILESTONE("Reloading EVENT type VOD asset, Time elapsed since last reload : " +
                                  porting::lexical_cast<porting::string>(context.currentTime - context.lastReadTime) +
                                  " exceeds last segment duration: " + porting::lexical_cast<porting::string>(lastSegmentDuration) +
                                  " or is too close to asset Duration" + porting::lexical_cast<porting::string>(assetDuration));
                } else {
                    LOG_MESSAGE("NOT reloading because currentSegment (" +porting::lexical_cast<porting::string>(context.currentSegment) +
                                ") is behind end (" +porting::lexical_cast<porting::string>(end) +
                                ") and last reload time "  + porting::lexical_cast<porting::string>(context.currentTime - context.lastReadTime) +
                                " does not exceed lastSegmentDuration: " + porting::lexical_cast<porting::string>(lastSegmentDuration) +
                                " and is not close enough to asset Duration: " + porting::lexical_cast<porting::string>(assetDuration));

                    nextReloadTime = context.lastReadTime + lastSegmentDuration;
                }
            } else {
                LOG_MILESTONE("Reloading EVENT type VOD asset, current segment: " + porting::lexical_cast<porting::string>(context.currentSegment) +
                              "  too close to last one: " + porting::lexical_cast<porting::string>(end));
            }
        }

    } else {
        LOG_MESSAGE("NOT DynamicallyUpdating VOD: this asset will not  reload the playlist");
    }

    return doReload;
}


void M3u8FileParser::adjustForDiscontinuities(const porting::string &oldStreamLabel, const porting::string &newStreamLabel, porting::shared_ptr<SegmentCount> &segmentCount) const {
    int oldDiscontinuitySequence = 0;
    int oldDiscontinuityOffsetFromPrevious = 0;
    int oldDiscontinuityOffsetFromNext = 0;
    unsigned int oldMediaSequenceNo = 0;
    int mediaSequenceOffset = 0;
    bool found = false;
    bool continueSearching = true;

    // Check for a discontinuity sequence / offset count in the old stream
    for (M3u8RepresentationSet::const_iterator repIter = m_representations.begin();
        repIter != m_representations.end() && !found && continueSearching;
        ++repIter) {

        for (size_t i = 0; i < repIter->m3u8RepresentationSetItems.size(); ++i) {
            const M3u8Representation *rep = repIter->m3u8RepresentationSetItems[i].get();

            if ((rep->getLabel() == oldStreamLabel) &&
                (rep)->getMediaSourceSet().get()) {

                porting::vector<M3u8MediaSource>::const_iterator prevIter = rep->getMediaSourceSet()->begin();
                for (; (prevIter != rep->getMediaSourceSet()->end() && !found); ++prevIter) {
                    // Find the segment in the old stream
                    if (prevIter->m_mediaSequenceNo == segmentCount->getNextSegmentNumber()) {
                        // If there is a non-zero discontinuity offset we need to track discontinuities
                        // across representations. If the media source does not have a negative discontinuity
                        // offset but does have a positive one that means it is between the last discontinuity
                        // and the end of the playlist.
                        oldDiscontinuitySequence = prevIter->m_discontinuitySequence;
                        oldDiscontinuityOffsetFromPrevious = prevIter->m_discontinuityOffsetFromPrevious;
                        oldDiscontinuityOffsetFromNext = prevIter->m_discontinuityOffsetFromNext;
                        oldMediaSequenceNo = static_cast<unsigned int>(prevIter->m_mediaSequenceNo);
                        found = true;
                    }
                }
                if (!found && !rep->getMediaSourceSet()->empty()) {
                    // If we didn't find the next segment in the old stream (e.g. if we are at the end of live)
                    // then we will see what the last discontinuity count in the old stream was, and try to match
                    // that in the new stream.
                    oldDiscontinuitySequence = rep->getMediaSourceSet()->back().m_discontinuitySequence;
                    oldDiscontinuityOffsetFromPrevious = rep->getMediaSourceSet()->back().m_discontinuityOffsetFromPrevious;
                    oldDiscontinuityOffsetFromNext = rep->getMediaSourceSet()->back().m_discontinuityOffsetFromNext;
                    oldMediaSequenceNo = static_cast<unsigned int>(rep->getMediaSourceSet()->back().m_mediaSequenceNo);
                }
                continueSearching = false;
                break;
            }
        }
    }

    if (oldDiscontinuityOffsetFromPrevious | oldDiscontinuityOffsetFromNext) {
        found = false;
        continueSearching = true;
        for (M3u8RepresentationSet::const_iterator repIter = m_representations.begin();
                repIter != m_representations.end() && !found && continueSearching;
                ++repIter) {

            for (size_t i = 0; i < repIter->m3u8RepresentationSetItems.size(); ++i) {
                const M3u8Representation *rep = repIter->m3u8RepresentationSetItems[i].get();

                if ((rep->getLabel() == newStreamLabel) &&
                    (rep)->getMediaSourceSet().get()) {
                    // If there is a discontinuity sequence count we need to take it into account when
                    // finding the segment to reposition to - if there is no discontinuity sequence count
                    // we will use the media sequence number and assume that it is consistent across
                    // representations.
                    porting::vector<M3u8MediaSource>::const_iterator sourceIter = rep->getMediaSourceSet()->begin();
                    for (; (sourceIter != rep->getMediaSourceSet()->end() && !found); ++sourceIter) {
                        if (sourceIter->m_discontinuitySequence == oldDiscontinuitySequence) {
                            if ((oldDiscontinuityOffsetFromNext && (sourceIter->m_discontinuityOffsetFromNext == oldDiscontinuityOffsetFromNext)) ||
                                (oldDiscontinuityOffsetFromPrevious && (sourceIter->m_discontinuityOffsetFromPrevious == oldDiscontinuityOffsetFromPrevious))) {
                                // We match on either the positive or negative offsets to allow for the case where
                                // the end points of the representations may differ by more than 1 segment.
                                if (sourceIter->m_mediaSequenceNo != oldMediaSequenceNo) {
                                    mediaSequenceOffset = static_cast<int>(sourceIter->m_mediaSequenceNo - oldMediaSequenceNo);
                                }
                                found = true;
                            }
                        }
                    }
                    if (mediaSequenceOffset && !rep->getMediaSourceSet()->empty()) {
                        // If there is a difference in media sequence numbers between the representations we will adjust
                        // the nextSegmentNumber - we only do this if the adjusted segment number is in the range of the
                        // new stream, as otherwise we would not be switching to the new stream.
                        if ((rep->getMediaSourceSet()->front().m_mediaSequenceNo <= segmentCount->getNextSegmentNumber() + mediaSequenceOffset) &&
                            (rep->getMediaSourceSet()->back().m_mediaSequenceNo >= segmentCount->getNextSegmentNumber() + mediaSequenceOffset)) {
                            LOG_MESSAGE("Adjusting for media sequence offset " + porting::lexical_cast<porting::string>(mediaSequenceOffset) +
                                " between streams (" + oldStreamLabel +
                                ")->(" + newStreamLabel + ")");
                            segmentCount->setPosition(segmentCount->getNextSegmentNumber() + mediaSequenceOffset);
                        }
                    }
                    continueSearching = false;
                    break;
                }
            }
        }
    }

}

bool M3u8FileParser::reposition(const porting::string &segmentURL, const porting::string &streamLabel, porting::shared_ptr<SegmentCount> &segmentCount) const {

    // When we reload a playlist we need to check if we need to adjust for discontinuities
    if (m_previousStreamLabel.empty()) {
        m_previousStreamLabel = streamLabel;
    }
    if (m_previousStreamLabel != streamLabel) {
       // If we are repositioning and the bitrate has changed we will check if we need
        // to adjust for discontinuities - this could be the case if we decided to change
        // bitrate and did not have the playlist of the new bitrate already downloaded.
        adjustForDiscontinuities(m_previousStreamLabel, streamLabel, segmentCount);
    }

    bool found = false;

    LOG_LOW("Reposition segmentCount = " + porting::lexical_cast<porting::string>(segmentCount->getNextSegmentNumber())
            + " segmentURL = " + segmentURL);

    for (M3u8RepresentationSet::const_iterator repIter = m_representations.begin();
            repIter != m_representations.end() && !found;
            ++repIter) {

        for (size_t i = 0; i < repIter->m3u8RepresentationSetItems.size() && !found; ++i) {
            const M3u8Representation *rep = repIter->m3u8RepresentationSetItems[i].get();

            if ((rep->getLabel() == streamLabel) &&
                (rep)->getMediaSourceSet().get()) {

                porting::vector<M3u8MediaSource>::const_iterator sourceIter = rep->getMediaSourceSet()->begin();
                if (sourceIter != rep->getMediaSourceSet()->end() && sourceIter->m_mediaSequenceNo > segmentCount->getNextSegmentNumber()) {
                    segmentCount->setPosition(sourceIter->m_mediaSequenceNo);
                    found = true;
                    LOG_MESSAGE("Our position has fallen off the back of the review buffer, repositioning to the start of the review buffer");
                }
                else {
                    for (; ((sourceIter != rep->getMediaSourceSet()->end()) && !found); ++sourceIter) {
                        if (sourceIter->m_mediaSequenceNo == segmentCount->getNextSegmentNumber()) {
                            found = true;
                            segmentCount->setPosition(sourceIter->m_mediaSequenceNo);
                        }
                    }
                }
            }
        }
    }

    if (found) {
        m_previousStreamLabel = streamLabel;
    }

    return found;
}

MANIFEST_FILE_TYPE M3u8FileParser::getManifestType() {
    return MANIFEST_M3U8;
}

UriPair M3u8FileParser::getPlaylistUrl(const porting::string& labelledBitrate) const {
    return m_representations.getPlaylistUrl(labelledBitrate, isTrickSpeedModeEnabled());
}

UriPair M3u8FileParser::getPlaylistUrlAndStreamId(const porting::string& labelledBitrate, porting::uint16_t &streamId) const {

    UriPair urls;
    M3u8RepresentationSet::const_iterator repIter;
    unsigned int pos = getRepresentationByLabel(labelledBitrate, repIter);
    if (repIter != m_representations.end()) {
        urls.absoluteUri = repIter->m3u8RepresentationSetItems[pos]->getAbsoluteUri();
        urls.relativeUri = repIter->m3u8RepresentationSetItems[pos]->getRelativeUri();
        streamId = static_cast<porting::uint16_t>(repIter->m3u8RepresentationSetItems[pos]->getStreamUniqueId());
    } else {
        // no matching bitrate was found
        LOG_WARNING("Could not find representation for bandwidth '" + labelledBitrate + "'.");
    }
    return urls;
}

void M3u8FileParser::getPlaylistsUrls(MediaPlaylistsUris& playlists) {
    m_representations.getPlaylistsUrls(playlists);
}

unsigned long M3u8FileParser::getDistanceForDuration(const porting::string& labelledBitrate, DurationMs duration) const {
    const porting::shared_ptr<M3u8MediaSourceSet> mediaSources = m_representations.getMediaSourceSet(labelledBitrate, isTrickSpeedModeEnabled());
    unsigned long numOfChunks = 0;
    Primitive<DurationMs> accumulatedDuration = 0;
    if (mediaSources.get() && !mediaSources->empty())
    {
        while ((mediaSources->size() > numOfChunks) && (accumulatedDuration < (duration)))
        {
            accumulatedDuration += static_cast<DurationMs>(mediaSources->at(mediaSources->size() - numOfChunks - 1).m_durationMs);
            numOfChunks++;
        }
    }
    return numOfChunks;
}

void M3u8FileParser::overrideDistanceFromLive(DurationMs newDistanceMs) {
    m_distanceOverridden = true;
    m_overriddenDistanceMs = newDistanceMs;
}


unsigned long M3u8FileParser::getThreeTargetDurations(const porting::string& labelledBitrate, porting::vector<DurationMs> &chunksDuration) const{
    const porting::shared_ptr<M3u8MediaSourceSet> mediaSources = m_representations.getMediaSourceSet(labelledBitrate, isTrickSpeedModeEnabled());
    unsigned long numOfChunks = 0;
    Primitive<DurationMs> accumulatedTargetDuration = 0;
    if (mediaSources.get() && !mediaSources->empty())
    {
        while ((mediaSources->size() > numOfChunks) && (accumulatedTargetDuration < (m_targetDuration * 3)))
        {
            chunksDuration.push_back(static_cast<DurationMs>(mediaSources->at(mediaSources->size() - numOfChunks-1).m_durationMs));
            accumulatedTargetDuration += static_cast<DurationMs>(mediaSources->at(mediaSources->size() - numOfChunks - 1).m_durationMs);
            numOfChunks++;
        }
    }
    return numOfChunks;

}

unsigned long M3u8FileParser::getTuneDistanceFromLive(const porting::string& labelledBitrate ) const {
    porting::vector<DurationMs> chunksDuration;
    return m_distanceOverridden ? getDistanceForDuration(labelledBitrate, m_overriddenDistanceMs)
                                : getThreeTargetDurations(labelledBitrate, chunksDuration);
}


bool M3u8FileParser::isAlgorithmicNaming() const {
    return false;
}

bool M3u8FileParser::isDynamicallyUpdating() const {
    return m_isDynamicallyUpdating;
}

void M3u8FileParser::populateStreamDetails(porting::vector<ExtMediaStreamData>& extMediaData) {
    if(!isTrickSpeedModeEnabled()) {
        m_representations.getExtMediaCollection(extMediaData);
    }
}

void M3u8FileParser::populateVideoStreamDetails(porting::vector<ABR_STREAM_DETAIL> &streamDetailsForRefreshing) {
    if(!isTrickSpeedModeEnabled()) {
        m_representations.populateFirstVideoSourceData(streamDetailsForRefreshing);
    }
}

M3u8FileParser::PlaylistTagSetLocation M3u8FileParser::getTargetTuningTimeMs(DurationMs& targetTuningTimeMs) const {

    if(m_targetTuningTimeIsSet != NOT_SET) {
       targetTuningTimeMs = m_targetTuningTimeMs;
    }
    return m_targetTuningTimeIsSet;
}

M3u8FileParser::PlaylistTagSetLocation M3u8FileParser::getStartOffsetMs(DurationMs& startOffsetMs) const {

    if(m_startOffsetIsSet != NOT_SET) {
       startOffsetMs = m_startOffsetMs;
    }
    return m_startOffsetIsSet;
}

bool M3u8FileParser::mediaPlaylistIsIFrameOnly(const porting::string& labelledBitrate) {
    bool isIFrameOnly = false;
    const porting::shared_ptr<M3u8MediaSourceSet> mediaSources = m_representations.getMediaSourceSet(labelledBitrate, true);
    if(mediaSources.get()) {
        isIFrameOnly = mediaSources->isIFrameOnly();
    }
    return isIFrameOnly;
}

int M3u8FileParser::getRepresentationsSize(const bool trickSpeedEnabled) const {
    return m_representations.getMediaSourceSetSize(trickSpeedEnabled);
}

void M3u8FileParser::setTrickSpeedOption(const bool enabled) {
    porting::mutex::scoped_lock l(m_trickSpeedMutex);
    m_trickSpeedEnabled = enabled;
}

bool M3u8FileParser::isTrickSpeedModeEnabled() const {
    porting::mutex::scoped_lock l(m_trickSpeedMutex);
    return m_trickSpeedEnabled;
}

bool M3u8FileParser::isMediaSourceFirstAfterDiscontinuity(const porting::string &streamLabel, const unsigned long chunkNumber) const {

    bool isFirstAfterDiscontinuity = false;
    DurationMs currentPositionMs;
    const M3u8MediaSource *const mediaSource = getMediaSourceByLabelAndSequenceId(streamLabel, chunkNumber, currentPositionMs);
    if (NULL != mediaSource) {
        isFirstAfterDiscontinuity = mediaSource->m_isFirstAfterDiscontinuity;
    } else {
        LOG_ERROR("Could not find media source for media sequence number " +
                  porting::lexical_cast<porting::string>(chunkNumber) +
                  " in representation '" + streamLabel + "'.");
    }
    return isFirstAfterDiscontinuity;
}

DurationMs M3u8FileParser::discontinuityGapSizeFromUtcTimestamp(MediaSourceIterator mediaSourceIter, bool firstSegment, bool logDiscontinuities) const {
    DurationMs adjustment = 0;
    if (mediaSourceIter->m_discontinuityOffsetFromPrevious == 1) {
        // Work out size of discontinuity
        if (mediaSourceIter->m_utcAsEpochMs.isValid() && !firstSegment) {
            MediaSourceIterator prev = mediaSourceIter; --prev;
            if (mediaSourceIter->m_utcAsEpochMs > (prev->m_utcAsEpochMs + prev->m_durationMs/4)) {
                adjustment -= static_cast<DurationMs>(prev->m_durationMs); // remove the previous duration, as it will be added again with the differences of epochs
                adjustment += saturating_cast<DurationMs>((mediaSourceIter->m_utcAsEpochMs - prev->m_utcAsEpochMs)());
                if (logDiscontinuities) {
                    LOG_LOW("Discontinuity in playlist: added " + porting::lexical_cast<porting::string>(adjustment) + "ms");
                }
            } else {
                // only allow up to 3/4 of the previous segment to be overlap this segment
                // negative gaps will lead to odd seeking behaviour,
                // same utc time references two different segments, so should be avoided?
                // banning all subtractions prevents negative leap second corrections
                adjustment -= static_cast<DurationMs>((3*prev->m_durationMs)/4);
                if (logDiscontinuities) {
                    LOG_LOW("Discontinuity in playlist: overlapping segments, removing " + porting::lexical_cast<porting::string>(adjustment) + "ms");
                }
            }
        } else {
            if (logDiscontinuities) {
                LOG_LOW("Discontinuity in playlist: unknown duration");
            }
        }
    }
    return adjustment;
}

DurationMs M3u8FileParser::getTotalDuration(const porting::string& labelledBitrate) const{
    DurationMs totalTime = 0;
    const porting::shared_ptr<M3u8MediaSourceSet> mediaSources = m_representations.getMediaSourceSet(labelledBitrate, isTrickSpeedModeEnabled());

    if (mediaSources.get() && !mediaSources->empty()) {
        for(MediaSourceIterator mediaSourceIter = mediaSources->begin();
            mediaSourceIter != mediaSources->end();
            ++mediaSourceIter)
        {
            totalTime += discontinuityGapSizeFromUtcTimestamp(mediaSourceIter, mediaSourceIter == mediaSources->begin(), true);
            totalTime += static_cast<DurationMs>(mediaSourceIter->m_durationMs);
        }

#ifdef ABR_ENABLE_LOGGING
        UtcTimeInstant firstTimestamp;
        UtcTimeInstant lastTimestamp;
        getUtcSegmentRange(firstTimestamp, lastTimestamp, labelledBitrate);
        if (firstTimestamp.isValid() && lastTimestamp.isValid() && lastTimestamp() > firstTimestamp()) {
            const porting::uint64_t utcTimeDifference = (lastTimestamp - firstTimestamp)();
            if (totalTime != static_cast<DurationMs>(utcTimeDifference)) {
                LOG_LOW("Total Duration - Counting segments: "
                    + porting::lexical_cast<porting::string>(totalTime)
                    + ", delta Utc first/last: "
                    + porting::lexical_cast<porting::string>(utcTimeDifference));
            }
        }
#endif
    }
    if (getAssetType() == ABR_ASSET_TYPE_LIVE) {
        totalTime -= getLivePointGuardMs();
    }
    return totalTime;
}


 unsigned int M3u8FileParser::getRepresentationByLabel(const porting::string &label, M3u8RepresentationSet::const_iterator& repIter) const {

    bool trickSpeedModeEnabled = isTrickSpeedModeEnabled();
    bool found = false;
    size_t i = 0;
    repIter = m_representations.begin();
    while (repIter != m_representations.end() && !found) {
        for (i = 0; i < repIter->m3u8RepresentationSetItems.size(); ++i) {
            if (repIter->m3u8RepresentationSetItems[i]->getLabel() == label) {
                if ((trickSpeedModeEnabled && repIter->m3u8RepresentationSetItems[i]->getType() == M3u8Representation::EXT_I_FRAME_STREAM_INF) ||
                    (!trickSpeedModeEnabled && repIter->m3u8RepresentationSetItems[i]->getType() != M3u8Representation::EXT_I_FRAME_STREAM_INF)) {
                    found = true;
                    break;
                }
            }
        }
        if (!found) {
            ++repIter;
        }
    }
    return static_cast<unsigned int>(i);
}

const M3u8MediaSource* M3u8FileParser::getMediaSourceByLabelAndSequenceId(const porting::string &streamLabel, const unsigned long chunkNumber, DurationMs& currentPositionMs) const {

    const M3u8MediaSource* mediaSource = NULL;
    M3u8RepresentationSet::const_iterator repIter;
    unsigned int pos = getRepresentationByLabel(streamLabel, repIter);
    if (repIter != m_representations.end()) {
        mediaSource = repIter->m3u8RepresentationSetItems[pos]->getMediaSourceBySequenceId(chunkNumber, currentPositionMs);
    }
    return mediaSource;
}

bool M3u8FileParser::Reloader::needsToBeReloaded(const ReloadContext &context, AbsoluteTimeValue &nextReloadTime, bool &switchSchedulers, bool closeToLivePoint) {

    porting::string previousReadTimeStr = porting::lexical_cast<porting::string>(context.lastReadTime);
    // if the last asked reload is done, update the next reload time.
    if(context.lastManifestReloadIsDone) {
        m_nextReadTime += m_nextReadTimePending;
    }
    m_nextReadTimePending = 0;  // reset it

    LOG_LOW("needsToBeReloaded?, current time: " + porting::lexical_cast<porting::string>(context.currentTime)
        +", next reload time:" + porting::lexical_cast<porting::string>(m_nextReadTime)
         +", last reload time:" + previousReadTimeStr);

    bool doReload = false;
    switchSchedulers = shouldSwitchScheduler(context);
    if(!switchSchedulers) {
        if (m_isFirstcall) {
            initOnFirstCall(context);
        }
        if (closeToLivePoint) {
            m_nextReadTime = context.currentTime;
            m_nextReadTimePending = getIncrement();
        }

        const DurationMs elapsedSinceLastRead = (context.currentTime - context.lastReadTime);
        if(elapsedSinceLastRead > ReloadContext::minReloadElasedMs) {
            nextReloadTime = m_nextReadTime;

            if (context.currentTime >= m_nextReadTime) {
                doReload = true;
                do {
                    // Keep the amount of time we need to update the m_nextReadTime
                    // when the manifest is actually reloaded.
                    m_nextReadTimePending += getIncrement();
                } while (m_nextReadTime + m_nextReadTimePending < context.currentTime);

                m_currentSegment = context.currentSegment;
                m_currentLabelledBitrate = context.labelledBitrate;
                LOG_LOW("Reloading playlist, current reload time:" + porting::lexical_cast<porting::string>(m_nextReadTime));
                nextReloadTime = m_nextReadTime + m_nextReadTimePending;
            }
        } else {
            if (context.currentTime >= m_nextReadTime) {
                do {
                    // Keep the amount of time we need to update the m_nextReadTime
                    // when the manifest is actually reloaded.
                    m_nextReadTimePending += getIncrement();
                } while (m_nextReadTime + m_nextReadTimePending <= context.lastReadTime + ReloadContext::minReloadElasedMs);
                nextReloadTime = m_nextReadTime + m_nextReadTimePending;
            }
            LOG_LOW("Deferring reloading playlist, too close to last reload");
        }
    }

    return doReload;
}

porting::shared_ptr<M3u8FileParser::Reloader> M3u8FileParser::getNewFixScheduler() {
    return porting::shared_ptr<FixScheduler>(new FixScheduler(getTargetDuration()));
}

porting::shared_ptr<M3u8FileParser::Reloader> M3u8FileParser::getNewFallbackScheduler(){
    return porting::shared_ptr<FallbackScheduler>(new FallbackScheduler(getTargetDuration()));
}

void M3u8FileParser::ignoreLastPlaylist(const bool bIgnoreLastPlaylist) {
    m_ignoreLastPlaylist = bIgnoreLastPlaylist;
}

ABR_STATUS M3u8FileParser::getParsingErrorStatus() const {
    return m_errorStatus;
}

bool M3u8FileParser::getNanoSecondAccurateSegmentDuration(const porting::string streamLabel, const int segmentId, DurationNanos& durationNano) {
    M3u8RepresentationSet::const_iterator repIter;
    unsigned int pos = getRepresentationByLabel(streamLabel, repIter);
    if (repIter != m_representations.end()) {
        CurrentPosition currentPosition;
        currentPosition.playlistPosition = INVALID_POSITION;
        const M3u8MediaSource *const mediaSource =
            repIter->m3u8RepresentationSetItems[pos]->getMediaSourceBySequenceId(segmentId, currentPosition.playlistPosition);
        if (mediaSource) {
            durationNano = mediaSource->m_durationNanos;
            return mediaSource->m_hasNanoGranularity;
        }
    }
    return false;
}

MediaSequenceType M3u8FileParser::getMediaSequenceOfLastPlaylist() const {
    return m_mediaSequenceOfLastPlaylist;
}


DurationMs M3u8FileParser::getReviewBufferDepth() const {
    DurationMs rbdMs = 0;
    if (!m_representations.empty() && !m_representations.front().m3u8RepresentationSetItems.empty()) {
        rbdMs = getTotalDuration(m_representations.front().m3u8RepresentationSetItems.front()->getLabel());
    }
    return rbdMs;
}


} // namespace m3u8

} // namespace abr // LCOV_EXCL_LINE

#endif // ABR_ENABLE_HLS_M3U8_SUPPORT
