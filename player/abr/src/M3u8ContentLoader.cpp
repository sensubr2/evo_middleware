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

#include "M3u8ContentLoader.h"

#include "EncryptionMethod.h"
#include "M3u8DocumentScope.h"
#include "M3u8MediaSource.h"
#include "M3u8Tag.h"
#include "TextParser.h"
#include "PortableObjects.h"
#include "M3u8ExtStreamInfRepresentation.h"
#include "M3u8ExtIFrameStreamInfRepresentation.h"
#include "M3u8ExtMediaRepresentation.h"

namespace abr {


namespace m3u8 {

const Static<M3u8ContentLoader::TagHandlerMapType, ABR_STATIC_POLICY> M3u8ContentLoader::m_tagHandlers(&M3u8ContentLoader::tagHandlersInitializer);

M3u8ContentLoader::M3u8ContentLoader(
    const porting::vector<char> &doc,
    porting::shared_ptr<ByteRangeUri>& fileDetails,
    M3u8Tag::TagMapType &tagMap,
    porting::shared_ptr<DateRanges> dateRanges,
    porting::shared_ptr<M3u8MediaSourceSet> lastParsedSourceSet)
    : m_fileDetails(fileDetails)
    , m_tagMap(tagMap)
    , m_errorHandler(fileDetails)
    , m_uriBuilder(m_mediaSources, m_representations, m_errorHandler, m_tagMap)
    , m_dateRanges(dateRanges)
    , m_mediaSources(lastParsedSourceSet) {
    m_errorHandler.m_document = &doc;
}

void M3u8ContentLoader::operator()() {
    LOG_MILESTONE("Parsing index file.");
    bool found_first_uri = false;
    bool foundExtinf = false;
    m_programDateTimeRequired = false;
    m_programDateTimeFound = false;
    // start the manifest parse timer
    unsigned long t = porting::getMillisecondCounter();

    /// @TODO: HLS spec specifies that filename or content-type can be used to specify encoding.
    //  - Content-type: application/vnd.apple.mpegurl = UTF-8
    //  - Content-type: audio/mpegurl = US-ASCII
    // Currently we only use filename, since we don't have access to content-type field in our API.
    TextParser parser(*m_errorHandler.m_document);

    {
        M3u8DocumentScope documentScope(SCOPED_SINGLETON_PER_FILE, m_tagMap, m_errorHandler, m_uriBuilder.getDocumentTypeRef(), true);

        {
            M3u8DocumentScope urlScope(SCOPED_SINGLETON_PER_URL, m_tagMap, m_errorHandler, m_uriBuilder.getDocumentTypeRef(), false);

            while (!parser.eof() && !m_errorHandler.m_errorOccurred) {
                StringOverlay line = parser.readline();

                m_errorHandler.m_lineNo = parser.getLineNo();

                bool leadingWhitespace = false;

                switch (getM3u8EntryType(line, leadingWhitespace)) {
                    case M3U8_ENTRY_BLANK:
                        if (leadingWhitespace) {
                            m_errorHandler.logM3u8Warning("Blank line with whitespace.");
                        }
                        // Do nothing else.
                        break;
                    case M3U8_ENTRY_COMMENT:
                        if (leadingWhitespace) {
                            m_errorHandler.logM3u8Warning("Comment with leading whitespace.");
                        }
                        // Do nothing else.
                        break;
                    case M3U8_ENTRY_TAG:
                        {
                            M3u8Tag tag(line, m_tagMap, urlScope, urlScope.inScope() ? SCOPED_SINGLETON_PER_URL : SCOPED_SINGLETON_PER_FILE, m_errorHandler);

                            if (tag.getType() == TAG_EXTINF) {
                                foundExtinf = true;
                            }

                            if (tag.isExtension() && !m_enableExtensionTags) {
                                // HLS spec (RFC8216) requires the first line to be #EXTM3U
                                // we have unit tests that check we support files without #EXTM3U and we then ignore any tag apart from #EXTINF
                                // while this seems crazy, we will continue to support this until given a good reason not to
                                m_errorHandler.logM3u8Message("Extension tag found, but EXTM3U not specified. Tag will be ignored.");
                            } else {
                                // Unwrap tag handlers using conversion by taking reference.
                                const TagHandlerMapType &tagHandlers = m_tagHandlers;
                                TagHandlerMapType::const_iterator f = tagHandlers.find(tag.getType());

                                if (f != tagHandlers.end()) {
                                    (this->*(f->second))(tag);
                                }
                            }
                            if (tag.getType() == TAG_EXT_X_MEDIA)
                            {
                                const ExtMediaStreamData & data = m_uriBuilder.asExtMediaUri().getExtMediaData();
                                if (data.getStreamType() < ABR_STREAM_TYPE_MAX) {
                                    porting::shared_ptr<ByteRangeUri> emptyInitSection;
                                    // commit the media information (save to representation)
                                    porting::shared_ptr<ByteRangeUri> uriDetails(new ByteRangeUri(data.getUri()));
                                    m_uriBuilder.commit(uriDetails, emptyInitSection, m_mediaSequence, m_targetDurationMs, m_versionNumber, m_iframesOnly);
                                    urlScope.exitScope(m_uriBuilder.getDocumentTypeRef());
                                }
                            }
                            if (tag.getType() == TAG_EXT_X_I_FRAME_STREAM_INF)
                            {
                                const UriPair& uri = m_uriBuilder.asPlaylistUri().getUri();
                                porting::shared_ptr<ByteRangeUri> emptyInitSection;
                                // commit the media information (save to representation)
                                porting::shared_ptr<ByteRangeUri> uriDetails(new ByteRangeUri(uri));
                                m_uriBuilder.commit(uriDetails, emptyInitSection, m_mediaSequence, m_targetDurationMs, m_versionNumber, m_iframesOnly);
                                urlScope.exitScope(m_uriBuilder.getDocumentTypeRef());
                            }
                        }
                        break;
                    case M3U8_ENTRY_URI:
                        if (!foundExtinf && !m_enableExtensionTags) {
                            // HLS spec (RFC8216) requires the first line to be #EXTM3U
                            // we have unit tests that check we support files without #EXTM3U and we then ignore any tag apart from #EXTINF
                            // while this seems crazy, we will continue to support this until given a good reason not to
                            // However, if we get here then there are no EXTINF or EXTM3U tags before this non-tag line
                            // this is not a playlist at all!
                            m_errorHandler.logM3u8Error("Found non-tag line before seeing EXTM3U tag, not a playlist.");
                        } else {
                            // Generate the correct URI for this playlist
                            porting::shared_ptr<ByteRangeUri> uriDetails(new ByteRangeUri(
                                make_pair(Uri(line, m_fileDetails->getAbsoluteUri()), Uri(line.str()))
                                ));

                            bool process = true;

                            if (!found_first_uri) {
                                found_first_uri = true;

                                // Use media sources from the last parse (if provided) to optimise this one
                                if (m_mediaSources.get()) {
                                    if(!m_mediaSources->empty()) {
                                        M3u8MediaSource first = m_mediaSources.get()->front();
                                        if(m_mediaSequence < static_cast<MediaSequenceType>(first.m_mediaSequenceNo.value())) {
                                            m_errorHandler.logM3u8ProdError("Sequence number " + porting::lexical_cast<porting::string>(m_mediaSequence) + " is before the last sequence number " + porting::lexical_cast<porting::string>(first.m_mediaSequenceNo));
                                            m_errorHandler.m_errorStatus = ABR_STATUS_PLAYLIST_LAST_SEGMENT_SEQUENCE_REGRESSION;
                                            process = false;
                                        }
                                    }
                                    if(process) {
                                        // Zap any remembered entries that are now too old
                                        if ( m_mediaSources->trimToSequence(m_mediaSequence.value()) == false ) {
                                            // We didn't even find the MS in the list, reset the media source list to allow clean parse
                                            LOG_MILESTONE("Media Source not found. Reparse the entire manifest");
                                            m_mediaSources.reset(new M3u8MediaSourceSet(m_targetDurationMs, m_versionNumber, m_iframesOnly));
                                        } else if (m_mediaSources->size() != 0) {
                                            M3u8MediaSource last = m_mediaSources.get()->back();
                                            if (parser.skipPastLine(last.m_uriDetails.get()->getRelativeUri().toString().c_str())) {
                                                // Working on the next one
                                                m_mediaSequence = static_cast<MediaSequenceType>(last.m_mediaSequenceNo.value() + 1);
                                                // Starts immediately after the last, discontinuities will be flagged
                                                m_currentUtcAsEpochMs = last.m_utcAsEpochMs + last.m_durationMs;
                                                process = false;
                                            } else {
                                                // Should not end up here, but if we did then reset the media source list to allow clean parse
                                                LOG_MILESTONE("Could not find URI - Clear source set and reparse entire manifest");
                                                m_mediaSources.reset(new M3u8MediaSourceSet(m_targetDurationMs, m_versionNumber, m_iframesOnly));
                                            }
                                        }
                                    }
                                }
                            }

                            if (process)
                            {
                                m_uriBuilder.commit(uriDetails,
                                                m_initSectionUriDetails,
                                                m_mediaSequence,
                                                m_targetDurationMs,
                                                m_versionNumber,
                                                m_iframesOnly,
                                                m_discontinuityExists,
                                                m_discontinuitySequence);
                            }
                            m_discontinuityExists = false;
                            m_seenKeyTagVGDRM = false;
                            urlScope.exitScope(m_uriBuilder.getDocumentTypeRef());
                        }
                        break;
                    default:
                        // default case required for MISRA compliance - if this is an error it needs to be handled as such
                        break;
                } // switch

                if (m_mediaSources.get()) {
                    if (m_mediaSources->size() > MAX_NUM_MEDIA_SOURCES) {
                        m_errorHandler.logM3u8Error("Too many media sources found (more than " +
                            porting::lexical_cast<porting::string>(MAX_NUM_MEDIA_SOURCES) + ")");
                    }
                }

            } // while

            // if the event type is set to VOD and there is no end tag
            if (m_setType == VOD && !m_endTagExists) {
                LOG_WARNING("The event type is set to VOD but no end of list tag was found.");
                 // simulate that is exist.
                 m_endTagExists = true;
            }

            if (!m_errorHandler.m_errorOccurred) {
                m_uriBuilder.handleEndOfDocument();
            }
        } // urlScope
    } // documentScope

    if (m_programDateTimeRequired && !m_programDateTimeFound) {
        m_errorHandler.logM3u8Error("If a playlist contains an EXT-X-DATERANGE tag, it MUST also contain at least one EXT-X-PROGRAM-DATE-TIME tag.");
    }

    if (rangesWithEndOnNextOverlap()) {
        m_errorHandler.logM3u8Error("If a DATERANGE tag contains END-ON-NEXT=YES, other date ranges with the same CLASS attribute must not overlap.");
    }

    if (!m_errorHandler.m_errorOccurred) {
        if (!m_mediaSources.get() || m_mediaSources->empty()) {
            LOG_PROD_MILESTONE("Found no media sources in this file.");
        } else {
            LOG_PROD_MILESTONE("Found " +
                porting::lexical_cast<porting::string>(m_mediaSources->size()) +
                " media sources (sequence " +
                porting::lexical_cast<porting::string>(m_mediaSources->front().m_mediaSequenceNo) +
                "-" +
                porting::lexical_cast<porting::string>(m_mediaSources->back().m_mediaSequenceNo) +
                ")" +
                (m_eventType == ABR_ASSET_TYPE_LIVE ? " Live" : (m_eventType == ABR_ASSET_TYPE_GROWING_VOD ? " Growing" : " VOD")));
            m_mediaSources->setAssetType(m_eventType);
            m_mediaSources->forceReload(false);
        }
        // update the audio codecs for all the ext-media representation.
        // this can be done only after the whole document is parsed
        m_representations.updateAudioCodecs();
    }
    // stop the manifest parse timer
    t = porting::getMillisecondCounter() - t;
    LOG_MILESTONE("Parse of " + static_cast<const porting::string&>(m_fileDetails->getAbsoluteUri()) + " took " + porting::lexical_cast<porting::string>(t) + " ms");
}

bool M3u8ContentLoader::parsedOk(ABR_STATUS& errorStatus) {
    if(m_errorHandler.m_errorOccurred && ABR_STATUS_NOT_A_PROBLEM == m_errorHandler.m_errorStatus) {
        // no specific error has been set. Will set it to the default one
        m_errorHandler.m_errorStatus = ABR_STATUS_POINTER_FILE_CORRUPT;
    }
    errorStatus = m_errorHandler.m_errorStatus;
    return !m_errorHandler.m_errorOccurred;
}

ABR_ASSET_TYPE M3u8ContentLoader::getAssetType() const {
    return m_eventType;
}

DurationMs M3u8ContentLoader::getTargetDuration() const {
    return m_targetDurationMs;
}

int M3u8ContentLoader::getVersionNumber() const {
    return m_versionNumber;
}


void M3u8ContentLoader::parseDocument(const porting::vector<char> &doc) {}


template<typename newtype>
bool convertSecondsTo(const StringOverlay &durationStr, newtype &value, const porting::vector<int>& decimalMultiplier, const bool supportDecimal, const bool supportNegative) {
    bool parseOk = true;
    bool negative = false;
    unsigned int nextDecimalPosition = 0;
    value = 0;

    for (StringOverlay::const_iterator i = durationStr.begin(); i != durationStr.end(); ++i) {
        switch (*i) {
        case '-':
            if(supportNegative && i == durationStr.begin()) {
                negative = true;
            } else {
                // not expecting negative values
                // or minus sign is not at start of string
                parseOk = false;
            }
            break;
        case '0':
        case '1':
        case '2':
        case '3':
        case '4':
        case '5':
        case '6':
        case '7':
        case '8':
        case '9':
            if (nextDecimalPosition <= decimalMultiplier.size() - 1) {
                if (!nextDecimalPosition) {
                    value *= 10;
                }
                newtype sizedMultiplier = decimalMultiplier[nextDecimalPosition];
                value += sizedMultiplier * (*i - '0');
                if (nextDecimalPosition) {
                    ++nextDecimalPosition;
                }
            }
            break;
        case '.':
            if (supportDecimal && nextDecimalPosition == 0) {
                nextDecimalPosition = 1;
            } else {
                parseOk = false;
            }
            break;
        default:
            // Unsupported character in numeric value.
            parseOk = false;
            break;
        }
    }

    if(negative) {
        value = -value;
    }

    if (!parseOk) {
        value = 0;
    }

    return parseOk;
}

bool durationSecondsToNanos(const StringOverlay &durationStr, DurationNanos &value, const bool supportDecimal, const bool supportNegative) {
    enum { maxDecimalPoints = 9 };
    //static const int decimalMultiplier[maxDecimalPoints + 1] = { 1000000000, 100000000, 10000000, 1000000, 100000, 10000, 1000, 100, 10, 1 };
    static const porting::vector<int> decimalMultiplier = porting::list_of<int>(1000000000)(100000000)(10000000)(1000000)(100000)(10000)(1000)(100)(10)(1);
    return convertSecondsTo<DurationNanos>(durationStr, value, decimalMultiplier, supportDecimal, supportNegative);
}
bool durationSecondsToMs(const StringOverlay &durationStr, DurationMs &value, const bool supportDecimal, const bool supportNegative) {
    enum { maxDecimalPoints = 3 };
    //static const int decimalMultiplier[maxDecimalPoints + 1] = { 1000, 100, 10, 1 };
    static const porting::vector<int> decimalMultiplier = porting::list_of<int>(1000)(100)(10)(1);
    return convertSecondsTo<DurationMs>(durationStr, value, decimalMultiplier, supportDecimal, supportNegative);
}

porting::shared_ptr<M3u8MediaSourceSet> M3u8ContentLoader::getMediaSources() {
    porting::shared_ptr<M3u8MediaSourceSet> mediaSources;

    if (m_mediaSources.get()) {
        mediaSources = m_mediaSources;
    } else {
        mediaSources.reset(new M3u8MediaSourceSet());
    }
    if (mediaSources->empty()){
        // something has probably gone wrong if there where no media sources found
        LOG_WARNING("No playlist could be found ");
    }
    return mediaSources;
}

M3u8RepresentationSet M3u8ContentLoader::getRepresentations() {
    return m_representations;
}

M3u8RepresentationSet M3u8ContentLoader::getDefaultRepresentationSet(M3u8Representation::TYPE streamType) {

    // Large default bitrate is used in order for the maxBufferSpace
    // in BufferReceiver to be big enough not to run out of memory
    // in case there is no master playlist.
    static const int defaultBitsPerSecond = 100000000;
    const ExtMediaStreamData streamData;

    if (!m_representations.empty()) {
        // clean out any representations already in the list
        m_representations.clear();
        // this is probably not what the caller intended to do
        LOG_WARNING("getDefaultRepresentationSet has been called on a non-empty M3u8RepresentationSet.");
    }

    // Create a default representation according to the stream type to represent the media set
    M3u8RepresentationSetItemType m3u8RepresentationSetItemType;
    switch(streamType) {

    case M3u8Representation::EXT_STREAM_INF:
        m3u8RepresentationSetItemType.reset(
            new M3u8ExtStreamInfRepresentation(
                m_fileDetails,
                0 /* a default program id */,
                defaultBitsPerSecond /* default bit rate */,
                0 /* unknown horizontal resolution */,
                0 /* unknown vertical resolution */,
                "",
                m_tagMap,
                getMediaSources(),
                0,
                getAssetType(),
                getTargetDuration()));
        break;
    case M3u8Representation::EXT_I_FRAME_STREAM_INF:
        m3u8RepresentationSetItemType.reset(
            new M3u8ExtIFrameStreamInfRepresentation(
                m_fileDetails,
                0 /* a default program id */,
                defaultBitsPerSecond /* default bit rate */,
                0 /* unknown horizontal resolution */,
                0 /* unknown vertical resolution */,
                "",
                m_tagMap,
                getMediaSources(),
                0,
                getAssetType(),
                getTargetDuration()));
        break;
    case M3u8Representation::EXT_MEDIA:
        m3u8RepresentationSetItemType.reset(
            new M3u8ExtMediaRepresentation(
            (porting::shared_ptr<ByteRangeUri>&)m_fileDetails,
                "",
                m_tagMap,
                getMediaSources(),
                streamData,
                0,
                getAssetType()));
        break;
    default:
        // Required by Misra
        break;
    }

    M3u8RepresentationSet reps;
    if (m3u8RepresentationSetItemType.get()) {
        reps.push_back(M3u8RepresentationSetPerUri(m_fileDetails->getAbsoluteUri()));
        reps[0].m3u8RepresentationSetItems.push_back(m3u8RepresentationSetItemType);
    }
    return reps;
}

void M3u8ContentLoader::handleUnknownTag(const M3u8Tag &tag) {
    m_errorHandler.logM3u8Message("Found an unrecognised tag.  Tag will be ignored as per M3U8 specification.");
}

void M3u8ContentLoader::handleTagExtM3u(const M3u8Tag &tag) {
    if (m_errorHandler.m_lineNo != 1) {
        m_errorHandler.logM3u8Warning("Found tag EXTM3U, but tag expected at beginning of file.");
    }
    m_enableExtensionTags = true;
}

void M3u8ContentLoader::handleTagExtInf(const M3u8Tag &tag) {
    const int minimumVersionForFloatingPointDuration = 3;
    enum { numberOfMandatoryExtInfCsvParameters = 1 };
    M3u8Tag::CSVListParameter<>::ResultType result(0);
    result.reserve(2);
    tag.parameterAs<M3u8Tag::CSVListParameter<> >(result);

    DurationMs durationMs = 0;

    if (result.size() < numberOfMandatoryExtInfCsvParameters) {
        m_errorHandler.logM3u8Error("EXTINF tag must have a minimum of 1 comma-separated parameter values.");
    // First field is the duration.
    } else if (!durationSecondsToMs(result.front(), durationMs, m_versionNumber >= minimumVersionForFloatingPointDuration, false)) {
        m_errorHandler.logM3u8Error("Duration in EXTINF tag is invalid.");
    } else {
        // Duration can't exceed target duration afer rounding to nearest integer second
        // Rounding duration is the same as increasing integer target duration by half a second
        if ((m_targetDurationMs > 0) && (durationMs > (m_targetDurationMs + 499))) {
            m_errorHandler.logM3u8Warning("Duration in EXTINF tag exceeds value specified in EXT-X-TARGETDURATION.");
        }
        // check if we can get better granularity
        DurationNanos durNano = 0;
        if (durationSecondsToNanos(result.front(), durNano, m_versionNumber >= minimumVersionForFloatingPointDuration, false)) {
            if (durNano % 1000000 != 0) {
                // we have need better than ms granularity for this asset!
                if (!m_seenHighPrecisionAudio) {
                    LOG_LOW("We need better than millisecond granularity for this asset, using nanoseconds");
                    m_seenHighPrecisionAudio = true;
                }
                m_uriBuilder.asMediaSourceUri().setDurationNanos(durNano);
            }
        }
        m_uriBuilder.asMediaSourceUri().setDurationMs(durationMs);
        m_uriBuilder.asMediaSourceUri().setUTCasEpochMs(m_currentUtcAsEpochMs);
        if (m_currentUtcAsEpochMs.isValid()) {
            m_currentUtcAsEpochMs += durationMs;
        }
    }
}

void M3u8ContentLoader::handleTagExtXKey(const M3u8Tag &tag) {
    static const porting::string methodNvpName = "METHOD";
    static const porting::string uriNvpName = "URI";
    static const porting::string ivNvpName = "IV";
    static const porting::string keyFormatNvpName = "KEYFORMAT";

    M3u8Tag::NVPCSVListParameter::ResultType nvps;
    if (tag.parameterAs<M3u8Tag::NVPCSVListParameter>(nvps)) {
        const StringOverlay methodStr = nvps[StringOverlay(methodNvpName.c_str(), methodNvpName.size())];

        crypt::InitializationVector iv;

        if (methodStr == "AES-128" || methodStr == "SAMPLE-AES") {
            StringOverlay uriStr = nvps[StringOverlay(uriNvpName.c_str(), uriNvpName.size())];
            const StringOverlay ivStr = nvps[StringOverlay(ivNvpName.c_str(), ivNvpName.size())];

            if (!ivStr.empty()) {
                // Use hex encoded IV from file.
                iv = crypt::InitializationVector(
                    IntType<crypt::InitializationVector::IV_ENCODING_HEX>(),
                    porting::make_pair(reinterpret_cast<const unsigned char *>(ivStr.begin()), ivStr.end() - ivStr.begin()));

                switch (iv.getParseStatus()) {
                    case crypt::InitializationVector::IV_PARSE_ERROR:
                        m_errorHandler.logM3u8Error("Error parsing IV from EXT-X-KEY tag.");
                    case crypt::InitializationVector::IV_PARSE_WARNING:
                        m_errorHandler.logM3u8Warning("Non-conformant IV parameter whilst parsing EXT-X-KEY tag.");
                    case crypt::InitializationVector::IV_PARSE_OK:
                        // Nothing to do.
                        break;
                    default:
                        // default case required for MISRA compliance - if this is an error it needs to be handled as such
                        break;
                }
            }

            const StringOverlay defaultKeyFormat("identity", strlen("identity"));
            StringOverlay keyFormatStr = nvps[StringOverlay(keyFormatNvpName.c_str(), keyFormatNvpName.size())];
            if(keyFormatStr.empty()) {
                // no KEYFORMAT is the same as "identity" KEYFORMAT
                keyFormatStr = defaultKeyFormat;
            } else {
                if(!keyFormatStr.dequote('"')) {
                    m_errorHandler.logM3u8Warning("EXT-X-KEY parameter KEYFORMAT should be quoted string, but contained no quotation.");
                }
            }
            // if present, use VG-DRM key identified by GUID
            // if VG-DRM not present, use identity key tag
            // if the identity tag is seen before a VG-DRM tag,
            // we will use the VG-DRM tag as only one DecryptKey can be associated with the UriBuilder
            bool ignoreKeyTag = false;
            if(keyFormatStr == VGDRM_KEYFORMAT) {
                // Matched VG-DRM GUID
                m_seenKeyTagVGDRM = true;
            } else if(keyFormatStr != defaultKeyFormat) {
                // Not VG-DRM, not identity
                LOG_MESSAGE("Ignoring EXT-X-KEY tag with KEYFORMAT = " + keyFormatStr.str());
                ignoreKeyTag = true;
            } else {
                // identity KEYFORMAT, allowed if no VG-DRM key seen
                if(m_seenKeyTagVGDRM) {
                    LOG_MESSAGE("Ignoring EXT-X-KEY tag after seeing VG-DRM tag");
                    ignoreKeyTag = true;
                }
            }

            if(!ignoreKeyTag) {
                if (uriStr.empty()) {
                    m_errorHandler.logM3u8Error("Missing required URI parameter for tag EXT-X-KEY for method AES-128.");
                } else {
                    if (!uriStr.dequote('"')) {
                        m_errorHandler.logM3u8Warning("EXT-X-KEY parameter URI should be quoted string, but contained no quotation.");
                    }
                    // Associate new decrypt key.
                    if (methodStr == "AES-128") {
                        m_uriBuilder.associateDecryptKey(crypt::ENCRYPTION_METHOD_AES_128, Uri(uriStr, m_fileDetails->getAbsoluteUri()), iv);
                    } else { // methodStr == "SAMPLE-AES"
                        m_uriBuilder.associateDecryptKey(crypt::ENCRYPTION_METHOD_SAMPLE_AES, Uri(uriStr, m_fileDetails->getAbsoluteUri()), iv);
                    }
                }
            }
            StringOverlay keyTagParams;
            tag.parameterAs<M3u8Tag::StringParam>(keyTagParams);
            // Append the key string
            m_uriBuilder.appendKeyTagString(keyTagParams);
        } else if (methodStr == "NONE") {
            // Clear encryption persistence.
            if (nvps.size() != 1) {
                m_errorHandler.logM3u8Warning("Expected no additional parameters for METHOD NONE in EXT-X-KEY parameter list.  Extra parameters will be ignored");
                for (M3u8Tag::NVPCSVListParameter::ResultType::const_iterator i = nvps.begin(); i != nvps.end(); ++i) {
                    if (i->first != methodNvpName) {
                        m_errorHandler.logM3u8Warning(porting::string("Extra parameter ") + i->first.str() + " will be ignored.");
                    }
                }
            }
            m_uriBuilder.associateDecryptKey(crypt::ENCRYPTION_METHOD_NONE, Uri(""), iv);
            m_seenKeyTagVGDRM = false;
        } else if (methodStr == "CA") {
            // Do nothing with this for now - but don't fail if we get it - it will be used in future.
        } else {
            m_errorHandler.logM3u8Error("METHOD contains unrecognised value for tag EXT-X-KEY.");
        }
    } else {
        m_errorHandler.logM3u8Error("METHOD missing from EXT-X-KEY parameter list.");
    }
}

void M3u8ContentLoader::handleTagExtXMap(const M3u8Tag &tag) {
    static const porting::string mediaInitSectionUri = "URI";
    static const porting::string mediaInitSectionByteRange = "BYTERANGE";

    M3u8Tag::NVPCSVListParameter::ResultType nvps;
    if (tag.parameterAs<M3u8Tag::NVPCSVListParameter>(nvps)) {

        // First of all check the protocol version
        if ((m_iframesOnly && m_versionNumber < 5) || (!m_iframesOnly && m_versionNumber < 6)) {
            m_errorHandler.logM3u8Error("Tag EXT-X-MAP is present but version(" + porting::lexical_cast<porting::string>(m_versionNumber) + ") is wrong");
            return;
        }

        m_initSectionUriDetails.reset(new ByteRangeUri());
        StringOverlay uriStr = nvps[StringOverlay(mediaInitSectionUri.c_str(), mediaInitSectionUri.size())];
        if (uriStr.empty()) {
            m_errorHandler.logM3u8Error("Missing required URI parameter for tag EXT-X-MAP");
        }
        else {
            if (!uriStr.dequote('"')) {
                m_errorHandler.logM3u8Warning("EXT-X-MAP parameter URI should be quoted string, but contained no quotation.");
            }
            else {
                m_initSectionUriDetails->setAbsoluteUri(Uri(uriStr, m_fileDetails->getAbsoluteUri()));
                m_initSectionUriDetails->setRelativeUri(Uri(uriStr.str()));
            }
        }

        StringOverlay byteRangeStr = nvps[StringOverlay(mediaInitSectionByteRange.c_str(), mediaInitSectionByteRange.size())];
        abr_uint64_t l = 0, o = 0;
        if (byteRangeStr.size() > 0) {
            byteRangeStr.dequote('\"');
            StringOverlay::const_iterator sep = byteRangeStr.find('@');
            StringOverlay lentStr = byteRangeStr.substr(byteRangeStr.begin(), sep);
            if (lentStr.asUnsigned(l)) {
                bool hasOffset = false;
                if (sep != byteRangeStr.end()) {
                    StringOverlay offSetStr = byteRangeStr.substr(++sep, byteRangeStr.end());
                    if (offSetStr.asUnsigned(o)) {
                        hasOffset = true;
                    }
                }
                if (hasOffset) {
                    m_initSectionUriDetails->setByteRange(ByteRange(l, o));
                }
                else {
                    m_initSectionUriDetails->setByteRange(ByteRange(l, 0));
                }
            }
        }
    }
}

void M3u8ContentLoader::handleTagExtXMediaSequence(const M3u8Tag &tag) {
    if (!tag.parameterAs<M3u8Tag::IntegerParam>(m_mediaSequence)) {
        m_errorHandler.logM3u8Error("EXT-X-MEDIA-SEQUENCE tag value could not be interpreted.");
    }
}

void M3u8ContentLoader::handleTagExtXMedia(const M3u8Tag &tag) {

    static const porting::string groupIdNvpName = "GROUP-ID";
    static const porting::string nameNvpName = "NAME";
    static const porting::string uriNvpName = "URI";
    static const porting::string typeNvpName = "TYPE";
    static const porting::string autoselectNvpName = "AUTOSELECT";
    static const porting::string forceNvpName = "FORCED";
    static const porting::string defaultNvpName = "DEFAULT";
    static const porting::string langNvpName = "LANGUAGE";
    static const porting::string subtitlesTypeName = "SUBTITLES";
    static const porting::string audioTypeName = "AUDIO";
    static const porting::string ccTypeName = "CLOSED-CAPTIONS";

    M3u8Tag::NVPCSVListParameter::ResultType nvps;
    if (tag.parameterAs<M3u8Tag::NVPCSVListParameter>(nvps)) {

        StringOverlay groupIdStr = nvps[StringOverlay(groupIdNvpName.c_str(), groupIdNvpName.size())];
        StringOverlay nameStr = nvps[StringOverlay(nameNvpName.c_str(), nameNvpName.size())];
        StringOverlay uriStr = nvps[StringOverlay(uriNvpName.c_str(), uriNvpName.size())];
        StringOverlay langStr = nvps[StringOverlay(langNvpName.c_str(), langNvpName.size())];
        StringOverlay typeStr = nvps[StringOverlay(typeNvpName.c_str(), typeNvpName.size())];


        ABR_STREAM_TYPE streamType;

        // first check if mandatory fields exist
        if (groupIdStr.empty()) {
            m_errorHandler.logM3u8Error("GROUP-ID missing from EXT-X-MEDIA parameter list.");
            return;
        }
        if (typeStr.empty()) {
           m_errorHandler.logM3u8Error("TYPE missing from EXT-X-MEDIA parameter list.");
           return;
        } else if (typeStr.str() == subtitlesTypeName) {
            streamType = ABR_STREAM_SUBTITLE;
            // URI is mandatory for a subtitles stream
            if (uriStr.empty()) {
                // in case of subtitles type the URI is mandatory
                m_errorHandler.logM3u8Error("URI missing from EXT-X-MEDIA parameter list.");
                return;
            }
        } else if (typeStr.str() == audioTypeName) {
            streamType = ABR_STREAM_AUDIO;
        } else if (typeStr.str() == ccTypeName) {
            // Despite it not being supported, We need to differentiate closed captions
            // so we can still parse the line successfully, but avoid creating a separate representation for it.
            streamType = ABR_STREAM_TYPE_MAX;
        } else {
            // audio and subtitles are the only types supported
            return;
        }

        groupIdStr.dequote('\"');
        nameStr.dequote('\"');
        if(groupIdStr.empty() || nameStr.empty()) {
            return;
        }
        ExtMediaStreamData data(streamType, nameStr.str(),groupIdStr.str());

        if (!uriStr.empty()) {
            UriPair uri;

            uriStr.dequote('\"');
            uri.absoluteUri = Uri(uriStr, m_fileDetails->getAbsoluteUri());
            uri.relativeUri =  Uri(uriStr.str());
            data.setUri(uri);
        }

        if (langStr.empty()) {
             m_errorHandler.logM3u8Warning("LANGUAGE missing from EXT-X-MEDIA parameter list.");
        } else {
            langStr.dequote('\"');
            data.setLang(langStr.str());
        }

        // parse the boolean selection flags
        bool res;

        int mediaSelectionFlags = 0;
        if (M3u8Tag::parseBooleanValue(forceNvpName,nvps,res) && (res == true)) {
            // forced flag should be set for subtitles only
            if (streamType == ABR_STREAM_SUBTITLE) {
                mediaSelectionFlags |= ABR_MEDIA_SELECTION_FORCE;
                data.setSelected(true);
            } else {
                m_errorHandler.logM3u8Warning("FORCED flag was set for non subtitles stream, ignored.");
            }
        }
        if (M3u8Tag::parseBooleanValue(defaultNvpName,nvps,res) && (res == true)) {
            mediaSelectionFlags |= ABR_MEDIA_SELECTION_DEFAULT;
        }
        if (M3u8Tag::parseBooleanValue(autoselectNvpName,nvps,res) && (res == true)) {
            mediaSelectionFlags |= ABR_MEDIA_SELECTION_AUTOSELECT;
        }
        data.setMediaSelectionFlags(mediaSelectionFlags);
        // id will be set later...

        // save the data if the parsing was ok.
        m_uriBuilder.asPlaylistUri().setExtMediaData(data);
    }
}

void M3u8ContentLoader::handleTagExtXSource(const M3u8Tag &tag){
    doTagExtXSource(tag);
}

void M3u8ContentLoader::handleTagExtXRemote(const M3u8Tag &tag) {
    doTagExtXRemote(tag);
}

void M3u8ContentLoader::handleTagExtXProgramDateTime(const M3u8Tag &tag) {
    m_programDateTimeFound = true;

    StringOverlay dateTime;
    tag.parameterAs<M3u8Tag::StringParam>(dateTime);
    UtcTimeInstant epochTime(dateTime.str().c_str());
    if (!epochTime.isValid()) {
        m_errorHandler.logM3u8Error(porting::string("EXT-X-PROGRAM-DATE-TIME value doesn't have the proper format ") + dateTime.str() + ".");
    } else {
        m_currentUtcAsEpochMs = epochTime; // epoch time in milliseconds.
    }
}

void M3u8ContentLoader::handleTagExtXDaterange(const M3u8Tag &tag) {
    // If we have a daterange tag, we should also have at least one program-date-time tag.
    m_programDateTimeRequired = true;

    static const porting::string idNvpName = "ID";
    static const porting::string classNvpName = "CLASS";
    static const porting::string startDateNvpName = "START-DATE";
    static const porting::string endDateNvpName = "END-DATE";
    static const porting::string endOnNextNvpName = "END-ON-NEXT";
    static const porting::string durationNvpName = "DURATION";

    M3u8Tag::NVPCSVListParameter::ResultType nvps;
    if (tag.parameterAs<M3u8Tag::NVPCSVListParameter>(nvps)) {
        StringOverlay idStr = nvps[StringOverlay(idNvpName.c_str(), idNvpName.size())];
        StringOverlay classStr = nvps[StringOverlay(classNvpName.c_str(), classNvpName.size())];
        StringOverlay startDateStr = nvps[StringOverlay(startDateNvpName.c_str(), startDateNvpName.size())];
        StringOverlay endOnNextStr = nvps[StringOverlay(endOnNextNvpName.c_str(), endOnNextNvpName.size())];
        StringOverlay durationStr = nvps[StringOverlay(durationNvpName.c_str(), durationNvpName.size())];
        StringOverlay endDateStr = nvps[StringOverlay(endDateNvpName.c_str(), endDateNvpName.size())];
        porting::shared_ptr<DateRange> range(new DateRange);
        bool error = false;

        // check that mandatory fields exist
        if (idStr.empty()) {
            m_errorHandler.logM3u8Error("There is no ID in the EXT-X-DATERANGE tag.");
            error = true;
        } else {
            idStr.dequote('\"');
            if (idStr.empty()) {
                m_errorHandler.logM3u8Error("ID in the EXT-X-DATERANGE tag is empty.");
                error = true;
            } else {
                if (std::find(m_dateRangeIds.begin(), m_dateRangeIds.end(), idStr.str()) != m_dateRangeIds.end()) {
                    m_errorHandler.logM3u8Error("This date range ID is not unique: " + idStr.str());
                } else {
                    range->parsedDetails.id = idStr.str();
                }
                m_dateRangeIds.push_back(idStr.str());
            }
        }

        UtcTimeInstant startDate;
        UtcTimeInstant endDate;

        if (startDateStr.empty()) {
            m_errorHandler.logM3u8Error("There is no START-DATE in the EXT-X-DATERANGE tag.");
            error = true;
        } else {
            startDateStr.dequote('\"');
            if (startDateStr.empty()) {
                m_errorHandler.logM3u8Error("START-DATE in the EXT-X-DATERANGE tag is empty.");
                error = true;
            } else {
                startDate = UtcTimeInstant(startDateStr.str().c_str());

                if (!startDate.isValid()) {
                    m_errorHandler.logM3u8Error("START-DATE attribute value is in incorrect format.");
                    error = true;
                } else {
                    range->parsedDetails.startDate = startDate;
                }
            }
        }

        if (startDate.isValid() && !endDateStr.empty()) {
            endDateStr.dequote('\"');
            if (endDateStr.empty()) {
                m_errorHandler.logM3u8Error("END-DATE in the EXT-X-DATERANGE tag is empty.");
                error = true;
            } else {
                endDate = UtcTimeInstant(endDateStr.str().c_str());

                if (!endDate.isValid()) {
                    m_errorHandler.logM3u8Error("END-DATE attribute value is in incorrect format.");
                    error = true;
                } else if (endDate < startDate) {
                    m_errorHandler.logM3u8Error("The value ot END-DATE attribute must be equal to or later than the value of the START-DATE attribute.");
                    error = true;
                } else {
                    range->parsedDetails.endDate = endDate;
                }
            }
        }

        if (!durationStr.empty()) {
            DurationMs durationMs;
            durationSecondsToMs(durationStr, durationMs, true, false);

            range->parsedDetails.duration = durationMs;
            range->parsedDetails.durationSet = true;

            // If a Date Range contains both a DURATION attribute and an END-DATE
            // attribute, the value of the END-DATE attribute MUST be equal to the
            // value of the START-DATE attribute plus the value of the DURATION
            // attribute.
            if (endDate.isValid() && startDate.isValid()) {
                if ( (startDate + durationMs) != endDate ) {
                    m_errorHandler.logM3u8Error("the value of the END-DATE attribute MUST be equal to the value of the START-DATE attribute plus the value of the DURATION attribute.");
                    error = true;
                }
            }
        } else {
            range->parsedDetails.duration = 0;
        }

        if (!classStr.empty()) {
            classStr.dequote('\"');
            range->parsedDetails.className = classStr.str();
        }

        if (!endOnNextStr.empty()) {
            if (classStr.empty()) {
                m_errorHandler.logM3u8Error("There is an END-ON-NEXT attribute in the EXT-X-DATERANGE tag, but no CLASS attribute.");
                error = true;
            }

            if (endOnNextStr.size() == 3 && endOnNextStr.find("YES") != endOnNextStr.end()) {
                if (!durationStr.empty()) {
                    m_errorHandler.logM3u8Error("An EXT-X-DATERANGE tag with an END-ON-NEXT=YES attribute MUST NOT contain DURATION attribute.");
                    error = true;
                } else if (!endDateStr.empty()) {
                    m_errorHandler.logM3u8Error("An EXT-X-DATERANGE tag with an END-ON-NEXT=YES attribute MUST NOT contain END-DATE attribute.");
                    error = true;
                } else { // All is well
                    m_rangesThatShouldNotOverlap.push_back(classStr.str());
                    range->parsedDetails.endOnNext = true;
                }
            } else {
                m_errorHandler.logM3u8Error("There is an END-ON-NEXT attribute in the EXT-X-DATERANGE tag, but the value is not YES.");
                error = true;
            }
        }

        if (!error && m_dateRanges) {
            for (M3u8Tag::NVPCSVListParameter::ResultType::iterator nvpsIt = nvps.begin();
                nvpsIt != nvps.end();
                ++nvpsIt) {

                if (!nvpsIt->second.empty()) {
                    nvpsIt->second.dequote('\"');
                    range->dateRangeTag.insert(porting::pair<porting::string, porting::string>(nvpsIt->first.str(), nvpsIt->second.str()));
                }
            }

            m_dateRanges->push_back(range);
        }
    }
}

void M3u8ContentLoader::handleTagExtXPlaylistType(const M3u8Tag &tag) {
    StringOverlay eventType;
    tag.parameterAs<M3u8Tag::StringParam>(eventType);
    if (eventType == "EVENT") {
        m_setType = EVENT;
        if (m_endTagExists) {
            m_eventType = ABR_ASSET_TYPE_VOD;
        } else {
            m_eventType = ABR_ASSET_TYPE_GROWING_VOD;
        }
    } else if (eventType == "VOD") {
        m_setType = VOD;
        m_eventType = ABR_ASSET_TYPE_VOD;
    } else {
        m_errorHandler.logM3u8Error(porting::string("Expected EXT-X-PLAYLIST-TYPE value to be either EVENT or VOD.  Event type is marked as '") + eventType.str() + "'.");
    }
}

void M3u8ContentLoader::handleTagExtXStreamInf(const M3u8Tag &tag) {
    static const porting::string bandwidthNvpLabel = "BANDWIDTH";
    static const porting::string codecsNvpLabel = "CODECS";
    static const porting::string resolutionNvpLabel = "RESOLUTION";
    static const porting::string audioNvpLabel = "AUDIO";
    static const porting::string videoNvpLabel = "VIDEO";
    static const porting::string subchannelNameLabel = "NAME";
    static const porting::string subtitlesNvpLabel = "SUBTITLES";

    // Ignore "PROGRAM-ID" for now, and don't fail if it's missing either

    M3u8Tag::NVPCSVListParameter::ResultType nvps;
    if (tag.parameterAs<M3u8Tag::NVPCSVListParameter>(nvps)) {
        const StringOverlay bandwidthStr = nvps[StringOverlay(bandwidthNvpLabel.c_str(), bandwidthNvpLabel.size())];
        StringOverlay codecsStr= nvps[StringOverlay(codecsNvpLabel.c_str(), codecsNvpLabel.size())];
        const StringOverlay resolutionStr = nvps[StringOverlay(resolutionNvpLabel.c_str(), resolutionNvpLabel.size())];
        StringOverlay audioStr = nvps[StringOverlay(audioNvpLabel.c_str(), audioNvpLabel.size())];
        StringOverlay videoStr = nvps[StringOverlay(videoNvpLabel.c_str(), videoNvpLabel.size())];
        StringOverlay subtitlesStr = nvps[StringOverlay(subtitlesNvpLabel.c_str(), subtitlesNvpLabel.size())];
        const StringOverlay nameStr = nvps[StringOverlay(subchannelNameLabel.c_str(), subchannelNameLabel.size())];

        if (bandwidthStr.empty()) {
            m_errorHandler.logM3u8Error("BANDWIDTH missing from EXT-X-STREAM-INF parameter list.");
        } else {
            M3u8PlaylistUriTagData &playlistUriTagData = m_uriBuilder.asPlaylistUri();
            int bandwidthVal = 0;
            int programIdVal = 0;

            if (!bandwidthStr.asInt(bandwidthVal)) {
                m_errorHandler.logM3u8Error("Expected integer BANDWIDTH parameter in EXT-X-STREAM-INF.");
            } else {
                playlistUriTagData.setProgramId(programIdVal);
                playlistUriTagData.setBandwidth(bandwidthVal);
                if (!codecsStr.empty()) {
                    codecsStr.dequote('\"');
                    playlistUriTagData.setCodecs(codecsStr.str());
                } else {
                    playlistUriTagData.setCodecs("");
                }

                if (!resolutionStr.empty()) {
                    M3u8Tag::DecimalResolutionParameter::ResultType resolution;

                    if (!M3u8Tag::DecimalResolutionParameter()(resolutionStr, resolution)) {
                        m_errorHandler.logM3u8Warning("RESOLUTION parameter could not be parsed in EXT-X-STREAM-INF parameter list.");
                    } else if (resolution.first <= 0 || resolution.second <= 0) {
                        m_errorHandler.logM3u8Warning("RESOLUTION parameter must contain positive integer values only.");
                    } else {
                        playlistUriTagData.setResolution(resolution);
                    }

                }

                if (!audioStr.empty()) {
                    audioStr.dequote('\"');
                    playlistUriTagData.setAudioRendition(audioStr.str());
                }

                if (!videoStr.empty()) {
                    videoStr.dequote('\"');
                    playlistUriTagData.setVideoRendition(videoStr.str());
                }

                if (!subtitlesStr.empty()) {
                    subtitlesStr.dequote('\"');
                    playlistUriTagData.setSubtitleRendition(subtitlesStr.str());
                }

                if (!nameStr.empty()) {
                    playlistUriTagData.setName(nameStr.str());
                } else {
                    playlistUriTagData.setName(""); // Otherwise last seen name would be used for subchannels with no names
                }
            }
        }
    } else {
        m_errorHandler.logM3u8Error("Error parsing EXT-X-STREAM-INF parameters.");
    }
}

void M3u8ContentLoader::handleTagExtXIFrameStreamInf(const M3u8Tag &tag) {
    m_iframesAvailable = true;

    static const porting::string bandwidthNvpLabel = "BANDWIDTH";
    static const porting::string codecsNvpLabel = "CODECS";
    static const porting::string resolutionNvpLabel = "RESOLUTION";
    static const porting::string videoNvpLabel = "VIDEO";
    static const porting::string subchannelNameLabel = "NAME";
    static const porting::string uriNvpLabel = "URI";

    // Ignore "PROGRAM-ID" for now, and don't fail if it's missing either

    M3u8Tag::NVPCSVListParameter::ResultType nvps;
    if (tag.parameterAs<M3u8Tag::NVPCSVListParameter>(nvps)) {
        const StringOverlay bandwidthStr = nvps[StringOverlay(bandwidthNvpLabel.c_str(), bandwidthNvpLabel.size())];
        StringOverlay codecsStr= nvps[StringOverlay(codecsNvpLabel.c_str(), codecsNvpLabel.size())];
        const StringOverlay resolutionStr = nvps[StringOverlay(resolutionNvpLabel.c_str(), resolutionNvpLabel.size())];
        StringOverlay videoStr = nvps[StringOverlay(videoNvpLabel.c_str(), videoNvpLabel.size())];
        const StringOverlay nameStr = nvps[StringOverlay(subchannelNameLabel.c_str(), subchannelNameLabel.size())];
        StringOverlay uriStr = nvps[StringOverlay(uriNvpLabel.c_str(), uriNvpLabel.size())];

        uriStr.dequote('\"');
        if(uriStr.empty()) {
            m_errorHandler.logM3u8Error("URI missing from EXT-X-I-FRAME-STREAM-INF parameter list.");
        } else {
            if (bandwidthStr.empty()) {
                m_errorHandler.logM3u8Error("BANDWIDTH missing from EXT-X-I-FRAME-STREAM-INF parameter list.");
            } else {
                M3u8PlaylistUriTagData &playlistUriTagData = m_uriBuilder.asPlaylistUri();
                int bandwidthVal = 0;
                int programIdVal = 0;

                playlistUriTagData.setUri(Uri(uriStr, m_fileDetails->getAbsoluteUri()), Uri(uriStr.str()));

                if (!bandwidthStr.asInt(bandwidthVal)) {
                    m_errorHandler.logM3u8Error("Expected integer BANDWIDTH parameter in EXT-X-I-FRAME-STREAM-INF.");
                } else {
                    playlistUriTagData.setProgramId(programIdVal);
                    playlistUriTagData.setBandwidth(bandwidthVal);
                    if (!codecsStr.empty()) {
                        codecsStr.dequote('\"');
                        playlistUriTagData.setCodecs(codecsStr.str());
                    } else {
                        playlistUriTagData.setCodecs("");
                    }

                    if (!resolutionStr.empty()) {
                        M3u8Tag::DecimalResolutionParameter::ResultType resolution;

                        if (!M3u8Tag::DecimalResolutionParameter()(resolutionStr, resolution)) {
                            m_errorHandler.logM3u8Warning("RESOLUTION parameter could not be parsed in EXT-X-I-FRAME-STREAM-INF parameter list.");
                        } else if (resolution.first <= 0 || resolution.second <= 0) {
                            m_errorHandler.logM3u8Warning("RESOLUTION parameter must contain positive integer values only.");
                        } else {
                            playlistUriTagData.setResolution(resolution);
                        }

                    }

                    if (!videoStr.empty()) {
                        videoStr.dequote('\"');
                        playlistUriTagData.setVideoRendition(videoStr.str());
                    }

                    if (!nameStr.empty()) {
                        playlistUriTagData.setName(nameStr.str());
                    } else {
                        playlistUriTagData.setName(""); // Otherwise last seen name would be used for subchannels with no names
                    }
                }
            }
        }
    } else {
        m_errorHandler.logM3u8Error("Error parsing EXT-X-I-FRAME-STREAM-INF parameters.");
    }
}

void M3u8ContentLoader::handleTagExtXTargetDuration(const M3u8Tag &tag) {
    enum { MS_IN_SECONDS = 1000 };

    int targetDuration = 0;

    if (!tag.parameterAs<M3u8Tag::IntegerParam>(targetDuration)) {
        m_errorHandler.logM3u8Error("Could not parse value from EXT-X-TARGETDURATION.");
    } else if (targetDuration < 0) {
        m_errorHandler.logM3u8Error("Parameter for EXT-X-TARGETDURATION is negative.");
    } else {
        m_targetDurationMs = targetDuration * MS_IN_SECONDS;
    }
}

void M3u8ContentLoader::handleTagExtXEndList(const M3u8Tag &tag) {
    // Live asset that are off air are treated as VOD
    // in the last reload of the playlist.
    m_endTagExists = true;
    m_eventType = ABR_ASSET_TYPE_VOD;
}

void M3u8ContentLoader::handleTagExtXVersion(const M3u8Tag &tag) {
    const int maxSupportedVersionNumber = 6;

    if (!tag.parameterAs<M3u8Tag::IntegerParam>(m_versionNumber)) {
        m_errorHandler.logM3u8Warning(porting::string("Couldn't parse version number from EXT-X-VERSION tag. Will assume version ") + porting::lexical_cast<porting::string>(maxSupportedVersionNumber));
        m_versionNumber = maxSupportedVersionNumber;
    } else if (m_versionNumber < 1) {
        m_errorHandler.logM3u8Error("Version number value is invalid in EXT-X-VERSION tag.");
    } else if (m_versionNumber > maxSupportedVersionNumber) {
        m_errorHandler.logM3u8Warning("Version number in EXT-X-VERSION is greater than maximum supported version.  Some features may not be supported.");
    } else {
        // MISRA requirement to terminate if-else-if with an unconditional else
    }
}


void M3u8ContentLoader::handleTagExtXDiscontinuity(const M3u8Tag &tag) {
    LOG_MESSAGE("Found EXT-X-DISCONTINUITY tag.");
    m_discontinuityExists = true;
    m_discontinuitySequence++;
}

void M3u8ContentLoader::handleTagExtXDiscontinuitySequence(const M3u8Tag &tag) {
    LOG_MESSAGE("Found EXT-X-DISCONTINUITY-SEQUENCE tag.");
    if (!tag.parameterAs<M3u8Tag::IntegerParam>(m_discontinuitySequence)) {
        m_errorHandler.logM3u8Error("EXT-X-DISCONTINUITY-SEQUENCE tag value could not be interpreted.");
    }
}


void M3u8ContentLoader::handleTagExtXStart(const M3u8Tag &tag) {

    static const porting::string timeOffsetNvpName = "TIME-OFFSET";
    static const porting::string targetTuningTimeNvpName = "CISCO-TARGET-TUNING-TIME";
    static const porting::string preciseNvpName = "PRECISE";

    M3u8Tag::NVPCSVListParameter::ResultType nvps;
    if (tag.parameterAs<M3u8Tag::NVPCSVListParameter>(nvps)) {

        StringOverlay timeOffsetStr = nvps[StringOverlay(timeOffsetNvpName.c_str(), timeOffsetNvpName.size())];
        StringOverlay targetTuningTimeStr = nvps[StringOverlay(targetTuningTimeNvpName.c_str(), targetTuningTimeNvpName.size())];
        StringOverlay preciseStr = nvps[StringOverlay(preciseNvpName.c_str(), preciseNvpName.size())];

        DurationMs timeOffsetMs = 0;
        DurationMs targetTuningTimeMs = 0;

        // first check if mandatory field exist
        if (timeOffsetStr.empty()) {
            m_errorHandler.logM3u8Error("TIME-OFFSET missing from EXT-X-START parameter list.");
        }  else {
            if (!durationSecondsToMs(timeOffsetStr, timeOffsetMs, true, true)) {
                m_errorHandler.logM3u8Error("Time Offset in EXT-X-START tag is invalid.");
            } else {
                m_startOffsetIsSet = true;
                m_startOffsetMs = timeOffsetMs;
            }
        }
        // optional precision is ignored by our client
        if (!preciseStr.empty()) {
            if (preciseStr.find("YES") != preciseStr.end()) {
                m_errorHandler.logM3u8Message("ignoring PRECISE=YES in EXT-X-START parameter list.");
            }
        }
        // target tuning time is Cisco propriatry tag, not always present
        if (!targetTuningTimeStr.empty()) {
            if (!durationSecondsToMs(targetTuningTimeStr, targetTuningTimeMs, true, false)) {
                m_errorHandler.logM3u8Error("Target Tuning Time in EXT-x-START tag is invalid.");
            } else {
                m_targetTuningTimeIsSet = true;
                m_targetTuningTimeMs = targetTuningTimeMs;
            }
        }
    }
}

void M3u8ContentLoader::handleTagExtXIFramesOnly(const M3u8Tag &tag) {
    m_iframesOnly = true;
}

void M3u8ContentLoader::handleTagExtXByteRange(const M3u8Tag &tag) {
    M3u8Tag::ByteRangeParameter::ResultType byteRange;
    if(tag.parameterAs<M3u8Tag::ByteRangeParameter>(byteRange)) {
        if(byteRange.hasOffset) {
            m_uriBuilder.asMediaSourceUri().setByteRange(byteRange.length, byteRange.offset);
        } else {
            m_uriBuilder.asMediaSourceUri().setByteRange(byteRange.length);
        }
    } else {
        m_errorHandler.logM3u8Error("Error parsing EXT-X-BYTERANGE parameters.");
    }
}

M3u8ContentLoader::M3u8EntryType M3u8ContentLoader::getM3u8EntryType(const StringOverlay &entry, bool &leadingWhitespace) {

    M3u8EntryType entryType = M3U8_ENTRY_BLANK;

    bool finishedAnalysis = entry.empty();
    leadingWhitespace = false;

    for (StringOverlay::const_iterator i = entry.begin(); i != entry.end() && !finishedAnalysis; ++i) {
        static const porting::string tagPrefix = "EXT";
        switch (*i) {
            case ' ':
            case '\t':
                // Leading whitespace.
                leadingWhitespace = true;
                break;
            case '#':
                // Line content starts with comment or tag character.
                entryType = M3U8_ENTRY_COMMENT;
                // Discard #.
                ++i;
                // Is it at least as long as the tag prefix?
                if (static_cast<size_t>(entry.end() - i) > tagPrefix.length()) {
                    bool eq = true;
                    for (size_t count = 0; count < tagPrefix.length() && eq; ++count) {
                        eq = (*(i + count) == tagPrefix[count]);
                    }

                    if (eq) {
                        entryType = M3U8_ENTRY_TAG;
                    }
                }

                finishedAnalysis = true;
                break;
            default:
                // Assume this is a URI.
                entryType = M3U8_ENTRY_URI;
                finishedAnalysis = true;
                break;
        }
    }

    return entryType;
}

M3u8ContentLoader::TagHandlerMapType M3u8ContentLoader::tagHandlersInitializer() {
    return
        porting::map_list_of<TagType, M3u8ContentLoader::TagHandler>
            (TAG_UNKNOWN, &M3u8ContentLoader::handleUnknownTag)
            (TAG_EXTM3U, &M3u8ContentLoader::handleTagExtM3u)
            (TAG_EXTINF, &M3u8ContentLoader::handleTagExtInf)
            (TAG_EXT_X_ENDLIST, &M3u8ContentLoader::handleTagExtXEndList)
            (TAG_EXT_X_KEY, &M3u8ContentLoader::handleTagExtXKey)
            (TAG_EXT_X_MAP, &M3u8ContentLoader::handleTagExtXMap)
            (TAG_EXT_X_MEDIASEQUENCE, &M3u8ContentLoader::handleTagExtXMediaSequence)
            (TAG_EXT_X_PROGRAM_DATE_TIME,&M3u8ContentLoader::handleTagExtXProgramDateTime)
            (TAG_EXT_X_DATERANGE,&M3u8ContentLoader::handleTagExtXDaterange)
            (TAG_EXT_X_PLAYLIST_TYPE, &M3u8ContentLoader::handleTagExtXPlaylistType)
            (TAG_EXT_X_STREAM_INF, &M3u8ContentLoader::handleTagExtXStreamInf)
            (TAG_EXT_X_TARGETDURATION, &M3u8ContentLoader::handleTagExtXTargetDuration)
            (TAG_EXT_X_VERSION, &M3u8ContentLoader::handleTagExtXVersion)
            (TAG_EXT_X_DISCONTINUITY, &M3u8ContentLoader::handleTagExtXDiscontinuity)
            (TAG_EXT_X_DISCONTINUITY_SEQUENCE, &M3u8ContentLoader::handleTagExtXDiscontinuitySequence)
            (TAG_EXT_X_MEDIA, &M3u8ContentLoader::handleTagExtXMedia)
            (TAG_EXT_X_SOURCE,&M3u8ContentLoader::handleTagExtXSource)
            (TAG_EXT_X_REMOTE,&M3u8ContentLoader::handleTagExtXRemote)
            (TAG_EXT_X_START,&M3u8ContentLoader::handleTagExtXStart)
            (TAG_EXT_X_I_FRAME_STREAM_INF, &M3u8ContentLoader::handleTagExtXIFrameStreamInf)
            (TAG_EXT_X_I_FRAMES_ONLY,&M3u8ContentLoader::handleTagExtXIFramesOnly)
            (TAG_EXT_X_BYTERANGE,&M3u8ContentLoader::handleTagExtXByteRange);
}

URL_TYPE M3u8ContentLoader::getUrlType() const {
    return m_uriBuilder.getCurrentUrlType();
}

bool M3u8ContentLoader::isDynamicallyUpdating() const{
    return (!m_endTagExists && m_setType != VOD);
}

bool M3u8ContentLoader::getTargetTuningTimeMs(DurationMs& targetTuningTimeMs) {
    if (m_targetTuningTimeIsSet) {
        targetTuningTimeMs = m_targetTuningTimeMs;
    }
    return m_targetTuningTimeIsSet;
}

bool M3u8ContentLoader::getStartOffsetMs(DurationMs& startOffsetMs) {
    if (m_startOffsetIsSet) {
        startOffsetMs = m_startOffsetMs;
    }
    return m_startOffsetIsSet;
}

bool M3u8ContentLoader::isIFrameOnly() const {
    return m_iframesOnly;
}

void M3u8ContentLoaderExt:: doTagExtXSource(const M3u8Tag &tag) {
    StringOverlay source;
    tag.parameterAs<M3u8Tag::StringParam>(source);
    source.trim();
    source.dequote('\"');
    m_representations.setRemoteUri(Uri(source.str()));
}

void M3u8ContentLoaderExt::doTagExtXRemote(const M3u8Tag &tag) {
    const int minimumVersionForFloatingPointDuration = 3;
    static const porting::string durationName = "DURATION";
    static const porting::string uriName = "URI";
    static const porting::string byteRangeName = "BYTERANGE";

    M3u8Tag::NVPCSVListParameter::ResultType nvps;
    if (tag.parameterAs<M3u8Tag::NVPCSVListParameter>(nvps)) {

        StringOverlay durationStr = nvps[StringOverlay(durationName.c_str(), durationName.size())];
        StringOverlay uriStr = nvps[StringOverlay(uriName.c_str(), uriName.size())];
        StringOverlay byteRangeStr = nvps[StringOverlay(byteRangeName.c_str(), byteRangeName.size())];
        uriStr.dequote('\"');
        DurationMs durationMs = 0;
        durationSecondsToMs(durationStr, durationMs, m_versionNumber >= minimumVersionForFloatingPointDuration, false);

        M3u8MediaSource::RemoteInfo info;
        bool hasOffset = false;
        info.m_uri = porting::shared_ptr<Uri>(new Uri(uriStr.str()));
        info.m_durationMs = durationMs;
        m_uriBuilder.asMediaSourceUri().setRemoteInfo(info);
        abr_uint64_t l=0, o=0;
        if (byteRangeStr.size()>0) {
            byteRangeStr.dequote('\"');
            StringOverlay::const_iterator sep = byteRangeStr.find('@');
            StringOverlay lentStr = byteRangeStr.substr(byteRangeStr.begin(),sep);
            if (lentStr.asUnsigned(l)) {
                info.m_byteRange.setLength(l);
                if (sep != byteRangeStr.end()) {
                    StringOverlay offSetStr = byteRangeStr.substr(++sep,byteRangeStr.end());
                    if (offSetStr.asUnsigned(o)) {
                        info.m_byteRange.setOffset(o);
                        hasOffset = true;
                    }
                }
                if (hasOffset) {
                    m_uriBuilder.asMediaSourceUri().setByteRange(l, o);
                } else {
                    m_uriBuilder.asMediaSourceUri().setByteRange(l);
                }
            }
        }
        info.m_byteRange =  m_uriBuilder.asMediaSourceUri().getByteRange();
        m_uriBuilder.asMediaSourceUri().setRemoteInfo(info);
        porting::shared_ptr<ByteRangeUri> remoteDetails(new ByteRangeUri(make_pair(Uri(), Uri())));
        remoteDetails->setByteRange(info.m_byteRange);
        porting::shared_ptr<ByteRangeUri> emptyInitSection;
        m_uriBuilder.commit( remoteDetails, emptyInitSection, m_mediaSequence, getTargetDuration(), getVersionNumber(), isIFrameOnly());
    }
}

bool M3u8ContentLoader::rangesWithEndOnNextOverlap() {
    // Divide all ranges by class ids
    bool error = false;
    if (m_dateRanges && !m_dateRanges->empty()) {
        porting::map<porting::string, DateRanges> rangesByClass;
        porting::map<porting::string, DateRanges>::iterator mapIter;
        for (DateRanges::iterator r = m_dateRanges->begin();
            r != m_dateRanges->end(); ++r) {
            if (std::find(m_rangesThatShouldNotOverlap.begin(), m_rangesThatShouldNotOverlap.end(), r->get()->parsedDetails.className) != m_rangesThatShouldNotOverlap.end()) {
                mapIter = rangesByClass.find(r->get()->parsedDetails.className);
                if (mapIter == rangesByClass.end()) {
                    DateRanges classIdVector;
                    classIdVector.push_back(*r);
                    rangesByClass.insert(porting::pair<porting::string, DateRanges>(r->get()->parsedDetails.className, classIdVector));
                } else {
                    mapIter->second.push_back(*r);
                }
            }
        }

        // Sort vector for all classes by startTime
        for (porting::map<porting::string, DateRanges>::iterator classIdIter = rangesByClass.begin();
            classIdIter != rangesByClass.end(); ++classIdIter) {

            for (DateRanges::iterator r = classIdIter->second.begin();
                r != classIdIter->second.end(); ++r) {

                DateRanges::iterator rr = r;
                ++rr;
                while (rr != classIdIter->second.end()) {
                    if (r->get()->parsedDetails.startDate > rr->get()->parsedDetails.startDate) {
                        std::iter_swap(r, rr);
                    }
                    ++rr;
                }
            }
        }

        // Populate endTime for all ranges
        for (porting::map<porting::string, DateRanges>::iterator classIter = rangesByClass.begin();
            classIter != rangesByClass.end(); ++classIter) {

            for (DateRanges::iterator r = classIter->second.begin();
                r != classIter->second.end(); ++r) {

                if (!r->get()->parsedDetails.endDateSet || !r->get()->parsedDetails.endDate.isValid()) {
                    if (r->get()->parsedDetails.durationSet && r->get()->parsedDetails.duration != 0) {
                        r->get()->parsedDetails.endDate = r->get()->parsedDetails.startDate + r->get()->parsedDetails.duration;
                        r->get()->parsedDetails.endDateSet = true;
                    } else if (r->get()->parsedDetails.endOnNext) {
                        DateRanges::iterator next = r;
                        ++next;
                        if (next != classIter->second.end()){
                            r->get()->parsedDetails.endDate = next->get()->parsedDetails.startDate;
                            r->get()->parsedDetails.endDateSet = true;
                        }
                    }
                }
            }
        }

        // Check that the ranges do not overlap
        for (porting::map<porting::string, DateRanges>::iterator classIter = rangesByClass.begin();
            classIter != rangesByClass.end(); ++classIter) {

            DateRanges::iterator r = classIter->second.begin();
            DateRanges::iterator rr = r;
            ++rr;
            while (r != classIter->second.end() && rr != classIter->second.end()) {
                if (!r->get()->parsedDetails.endDateSet) {
                    error = true; // If no end date could be calculated, we assume that this ranges continues forever. If there is another range after this range, this is an error.
                } else if (r->get()->parsedDetails.endDate > rr->get()->parsedDetails.startDate) {
                    error = true;
                }
                ++r;
                ++rr;
            }
        }
    }
    return error;
}

MediaSequenceType M3u8ContentLoader::getCurrentMediaSequence() const {
    return m_mediaSequence;
}

} // namespace m3u8

} // namespace abr // LCOV_EXCL_LINE

#endif // ABR_ENABLE_HLS_M3U8_SUPPORT
