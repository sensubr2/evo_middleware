/*
 * Copyright (c) 2011: NDS Limited 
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
#include "AbrCommon.h"

#include "SegmentCount.h"
#include "ConsumerCallback.h"
#include "StreamStatistics.h"

namespace abr {

StreamStatistics::StreamStatistics() {
    memset(&m_feedback, 0, sizeof(ABR_FEEDBACK_DETAIL));
}

void StreamStatistics::setBufferDuration(const DurationMs duration) {
    if(m_feedback._bufferDuration != static_cast<unsigned long>(duration)) {
        LOG_LOW("StreamStatistics::setBufferDuration = " + porting::lexical_cast<porting::string>(duration));
        m_feedback._bufferDuration = static_cast<unsigned long>(duration);
    }
}

DurationMs StreamStatistics::getBufferDuration() const {
    return static_cast<DurationMs>(m_feedback._bufferDuration);
}

void StreamStatistics::adjustBufferLevel(const long adjustment) {
    m_feedback._bufferLevelBytes += adjustment;

}

bool StreamStatistics::setLastSegmentBitrate(const BitsPerSecond bitrate) {
    bool labelledBitrateChanged = false;
    unsigned long newBitrate = static_cast<unsigned long>(bitrate);

    LOG_LOW("StreamStatistics::setLastSegmentBitrate(" + porting::lexical_cast<porting::string>(newBitrate)+")");

    if (m_feedback._downloadedChunkBitrate != newBitrate) {
        m_feedback._downloadedChunkBitrate = newBitrate;
        labelledBitrateChanged = true;
    }
    return labelledBitrateChanged;
}

void StreamStatistics::setObservedBitrate(const BitsPerSecond bitrate) {
    unsigned long newBitrate = static_cast<unsigned long>(bitrate);

    LOG_LOW("StreamStatistics::setObservedBitrate(" + porting::lexical_cast<porting::string>(newBitrate)+")");

    if ((!m_bitrateChanged) || (newBitrate < m_feedback._lowestBitrate)) {
            m_feedback._lowestBitrate = newBitrate;
    }

    if ((!m_bitrateChanged) || (newBitrate > m_feedback._highestBitrate)) {
            m_feedback._highestBitrate = newBitrate;
    }

    m_feedback._observedBitrate = newBitrate;
    m_bitrateChanged = true;
}

void StreamStatistics::setCurrentSegmentId(const unsigned long currentSegmentId, const iso13818_1::PCR &firstPcrInSegment) {
    if (currentSegmentId != SegmentCount::LAST_SEGMENT_NOT_SET) {
        m_currentSegmentId = currentSegmentId;
        m_firstPcrInSegment = firstPcrInSegment;
    }
}

void StreamStatistics::setCurrentSegmentId(const unsigned long currentSegmentId) {
    if (currentSegmentId != SegmentCount::LAST_SEGMENT_NOT_SET) {
        m_currentSegmentId = currentSegmentId;
    }
}

unsigned long StreamStatistics::getCurrentSegmentId() const {
    return m_currentSegmentId;
}

void StreamStatistics::getCurrentPlaybackPosition(unsigned long &currentSegmentId, iso13818_1::PCR &firstPcrInSegment) const {
    currentSegmentId = m_currentSegmentId;
    firstPcrInSegment = m_firstPcrInSegment;
}

void StreamStatistics::setActiveUri(const porting::string &uriString) {
    const porting::uint16_t streamId = 0; // this is always zero for transport stream encapsulated data
    m_activeStreamUri[ABR_STREAM_VIDEO] = porting::make_pair(uriString, streamId);
}

void StreamStatistics::setActiveUri(const porting::string &uri, ABR_STREAM_TYPE streamType, porting::uint16_t streamId) {
    m_activeStreamUri[streamType] = porting::make_pair(uri, streamId);
}

void StreamStatistics::setCurrentSegmentRange(const ABR_SEGMENT_RANGE *segmentRanges, int streamCount ) {
    memcpy(&m_feedback._segmentRanges, segmentRanges, sizeof(ABR_SEGMENT_RANGE)*streamCount);
    for (int streamType = 0; streamType < streamCount; streamType++) {
        LOG_LOW("StreamStatistics::startchunk = " + porting::lexical_cast<porting::string>(m_feedback._segmentRanges[streamType]._start) +
            " endChunk = "+ porting::lexical_cast<porting::string>(m_feedback._segmentRanges[streamType]._end) +
            " valid = " + porting::lexical_cast<porting::string>(m_feedback._segmentRanges[streamType]._valid) +
            " for streamType = " + to_string((ABR_STREAM_TYPE)streamType));
    }
}

void StreamStatistics::setDownloadElapsedTimePerStream(ABR_STREAM_TYPE streamType, DurationMs elapsedTime) {
    if (ABR_STREAM_AUDIO <= streamType && streamType < ABR_STREAM_TYPE_MAX) {
        m_feedback._downloadElapsedTime[streamType] = static_cast<unsigned long>(elapsedTime);
        LOG_LOW("StreamStatistics::downloadElapsedTime = "+ porting::lexical_cast<porting::string>(elapsedTime) +
            " for streamType = " + to_string((ABR_STREAM_TYPE)streamType));
    } else {
        LOG_LOW("StreamStatistics::setDownloadElapsedTimePerStream - invalid stream type");
    }
}

void StreamStatistics::setPlaylistStats(ABR_PLAYLIST_STATS playlistStats) {
    memcpy(&m_feedback._playlistStats,&playlistStats,sizeof(ABR_PLAYLIST_STATS));
    LOG_LOW("StreamStatistics::assetType = " + to_string((ABR_ASSET_TYPE)m_feedback._playlistStats._assetType)
            +" downloadElapsedTime for Playlist = " + porting::lexical_cast<porting::string>(m_feedback._playlistStats._downloadElapsedTime));
    if (m_feedback._playlistStats._protocol == ABR_PROTOCOL_TYPE_DASH) {
        LOG_LOW("StreamStatistics::PlaylistPublishedTime = " + porting::lexical_cast<porting::string>(m_feedback._playlistStats._attrib._dash._publishTime));
    }
}

void StreamStatistics::clearActiveUri(ABR_STREAM_TYPE streamType) {
    m_activeStreamUri.erase(streamType);
}

void StreamStatistics::setAttainedPlaybackSpeed(const int attainedPlaybackSpeed) {
    if (m_feedback._attainedPlaybackSpeed != attainedPlaybackSpeed) {
        LOG_MILESTONE("StreamStatistics::setAttainedPlaybackSpeed = " + porting::lexical_cast<porting::string>(attainedPlaybackSpeed));
        m_feedback._attainedPlaybackSpeed = attainedPlaybackSpeed;
    }
}

void StreamStatistics::setAcquiredByteCount(const unsigned long acquiredBytes) {
    m_feedback._acquiredByteCount = acquiredBytes;
}

void StreamStatistics::setDownloadedChunkInfo(unsigned long chunkNo, unsigned long chunkSize, unsigned long chunkBitrate) {
    m_feedback._downloadedChunkNo = chunkNo;
    m_feedback._downloadedChunkSize = chunkSize;
    m_feedback._downloadedChunkObservedBitrate = chunkBitrate;
}
void StreamStatistics::setDecoderChunkInfo(unsigned long chunkNo, unsigned long chunkSize, unsigned long chunkBitrate, unsigned long chunkLabelledBitrate) {
    m_feedback._decoderChunkNo = chunkNo;
    m_feedback._decoderChunkSize = chunkSize;
    m_feedback._decoderChunkBitrate = chunkLabelledBitrate;
    m_feedback._decoderChunkObservedBitrate = chunkBitrate;
}

void StreamStatistics::addUpdaterFunctor(porting::shared_ptr<UpdaterFunctor> updaterFunctor) {

    UpdateFunctorsList::iterator findIter = porting::find(m_updaterFunctors.begin(), m_updaterFunctors.end(), updaterFunctor);
    bool find = (findIter != m_updaterFunctors.end());

    if (!find) {
        updaterFunctor->setStreamStatistics(this);
        m_updaterFunctors.push_back(updaterFunctor);
    }
}

bool StreamStatistics::removeUpdaterFunctor(porting::shared_ptr<UpdaterFunctor> updaterFunctor) {

   UpdateFunctorsList::iterator findIter = porting::find(m_updaterFunctors.begin(), m_updaterFunctors.end(), updaterFunctor);
   bool find = (findIter != m_updaterFunctors.end());
   if (find) {
        m_updaterFunctors.erase(findIter);
   }
   return find;
}

void StreamStatistics::addPrivateHeader(ABR_STREAM_TYPE streamType, const porting::string& privateHeader, const porting::string& value) {
    m_streamPrivateHeaders[streamType].push_back(porting::make_pair(privateHeader, value));
}

ABR_FEEDBACK_HEADER* StreamStatistics::createHeaderList(porting::vector<porting::pair<porting::string, porting::string> >& headers) {
    ABR_FEEDBACK_HEADER *listHead = NULL;

    for (porting::vector<porting::pair<porting::string, porting::string> >::const_iterator iter = headers.begin(); iter != headers.end(); ++iter) {
        ABR_FEEDBACK_HEADER *header(new ABR_FEEDBACK_HEADER);
        header->header = iter->first.c_str();
        header->value = iter->second.c_str();

        // Link new header in to the list
        header->nextHeader = listHead;
        listHead = header;
    }

    return listHead;
}

void StreamStatistics::freeHeaderList(ABR_FEEDBACK_HEADER *headers) {
    ABR_FEEDBACK_HEADER *next = NULL;
    while (headers != NULL) {
        next = headers->nextHeader;
        delete headers;
        headers = next;
    }
}

void StreamStatistics::exposeStats(ConsumerStatusCallback *c) {
    for (UpdateFunctorsList::iterator it = m_updaterFunctors.begin(); it != m_updaterFunctors.end(); ++it) {
        if (it->get() != NULL) {
            (*(*it))(m_feedback);
        }
    }

    // assemble the active playlist URI list
    // this will need expanding when multiple streams are implemented
    ABR_FEEDBACK_URI feedBackUri;
    ABR_FEEDBACK_URI feedBackUriAudio;
    ABR_FEEDBACK_URI feedBackUriSubtitles;
    feedBackUri.nextUriSource = NULL; // just this single entry in the list for now
    feedBackUri.streamID = 0; // this is always zero for transport stream encapsulated data
    feedBackUri.uri = ""; // always supply one ABR_FEEDBACK_URI, but give it an empty string by default
    feedBackUri.requestedPrivateHeaders = NULL;
    feedBackUriAudio.requestedPrivateHeaders = NULL;
    feedBackUriSubtitles.requestedPrivateHeaders = NULL;

    StreamUriMap::iterator uri = m_activeStreamUri.find(ABR_STREAM_VIDEO);
    if(uri != m_activeStreamUri.end()) {
        feedBackUri.uri = uri->first.c_str();
        feedBackUri.streamID = uri->second;

        StreamPrivateHeaderMap::iterator headers = m_streamPrivateHeaders.find(ABR_STREAM_VIDEO);
        if (headers != m_streamPrivateHeaders.end()) {
            feedBackUri.requestedPrivateHeaders = createHeaderList(*headers);
        }
    }
    uri = m_activeStreamUri.find(ABR_STREAM_AUDIO);
    if(uri != m_activeStreamUri.end()) {
        feedBackUriAudio.nextUriSource = NULL;
        feedBackUriAudio.uri = uri->first.c_str();
        feedBackUriAudio.streamID = uri->second;
        StreamPrivateHeaderMap::iterator headers = m_streamPrivateHeaders.find(ABR_STREAM_AUDIO);
        if (headers != m_streamPrivateHeaders.end()) {
            feedBackUriAudio.requestedPrivateHeaders = createHeaderList(*headers);
        }
        feedBackUri.nextUriSource = &feedBackUriAudio;
    }
    uri = m_activeStreamUri.find(ABR_STREAM_SUBTITLE);
    if(uri != m_activeStreamUri.end()) {
        feedBackUriSubtitles.nextUriSource = NULL;
        feedBackUriSubtitles.uri = uri->first.c_str();
        feedBackUriSubtitles.streamID = uri->second;
        StreamPrivateHeaderMap::iterator headers = m_streamPrivateHeaders.find(ABR_STREAM_SUBTITLE);
        if (headers != m_streamPrivateHeaders.end()) {
            feedBackUriSubtitles.requestedPrivateHeaders = createHeaderList(*headers);
        }
        if(feedBackUri.nextUriSource == NULL) {
            feedBackUri.nextUriSource = &feedBackUriSubtitles;
        } else {
            feedBackUriAudio.nextUriSource = &feedBackUriSubtitles;
        }
    }

    m_feedback._activePlaylistUriList = &feedBackUri;

    c->handleStatistics(m_feedback);

    // Delete the allocated memory for the header lists
    freeHeaderList(feedBackUri.requestedPrivateHeaders);
    freeHeaderList(feedBackUriAudio.requestedPrivateHeaders);
    freeHeaderList(feedBackUriSubtitles.requestedPrivateHeaders);

    m_feedback._activePlaylistUriList = NULL;
    m_feedback._lowestBitrate = m_feedback._observedBitrate;
    m_feedback._highestBitrate = m_feedback._observedBitrate;
    m_bitrateChanged = false;
    m_streamPrivateHeaders[ABR_STREAM_VIDEO].clear();
    m_streamPrivateHeaders[ABR_STREAM_AUDIO].clear();
    m_streamPrivateHeaders[ABR_STREAM_SUBTITLE].clear();
}

void StreamStatistics::reset(ConsumerStatusCallback *const c) {
    memset(&m_feedback, 0, sizeof(ABR_FEEDBACK_DETAIL));
    m_bitrateChanged = false;
    c->handleStatistics(m_feedback);
}

bool StreamStatistics::hasObservedBitrateChanged() {
    return m_bitrateChanged;
}

} // namespace abr // LCOV_EXCL_LINE

