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

#include "ContentDownloader.h"
#include "EncryptionMethod.h"
#include "M3u8DocumentScope.h"
#include "M3u8MediaSource.h"
#include "M3u8Tag.h"
#include "TextParser.h"
#include "PortableObjects.h"
#include "M3u8ExtStreamInfRepresentation.h"

namespace legacy_abr {


namespace m3u8 {

const Static<M3u8ContentLoader::TagHandlerMapType, ABR_STATIC_POLICY> M3u8ContentLoader::m_tagHandlers(&M3u8ContentLoader::tagHandlersInitializer);

M3u8ContentLoader::M3u8ContentLoader(
    const porting::vector<char> &doc,
    porting::shared_ptr<ByteRangeUri>& fileDetails,
    M3u8Tag::TagMapType &tagMap) :
    m_fileDetails(fileDetails),
    m_tagMap(tagMap),
    m_errorHandler(fileDetails),
    m_uriBuilder(m_mediaSources, m_representations, m_errorHandler, m_tagMap) {
    m_errorHandler.m_document = &doc;
}

void M3u8ContentLoader::operator()() {
    LOG_MILESTONE("Parsing index file.");
    // @TODO: HLS spec specifies that filename or content-type can be used to specify encoding.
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

                            if (tag.isExtension() && !m_enableExtensionTags) {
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
                                // commit the media information (save to representation)
                                porting::shared_ptr<ByteRangeUri> uriDetails(new ByteRangeUri(data.getUri()));
                                m_uriBuilder.commit(uriDetails, m_mediaSequence, m_targetDurationMs, m_versionNumber, m_iframesOnly);
                                urlScope.exitScope(m_uriBuilder.getDocumentTypeRef());
                            }
                            if (tag.getType() == TAG_EXT_X_I_FRAME_STREAM_INF)
                            {
                                const UriPair& uri = m_uriBuilder.asPlaylistUri().getUri();
                                // commit the media information (save to representation)
                                porting::shared_ptr<ByteRangeUri> uriDetails(new ByteRangeUri(uri));
                                m_uriBuilder.commit(uriDetails, m_mediaSequence, m_targetDurationMs, m_versionNumber, m_iframesOnly);
                                urlScope.exitScope(m_uriBuilder.getDocumentTypeRef());
                            }
                        }
                        break;
                    case M3U8_ENTRY_URI:
                        {
                            // Generate the correct URI for this playlist
                            porting::shared_ptr<ByteRangeUri> uriDetails(new ByteRangeUri(
                                make_pair(Uri(line, m_fileDetails->getAbsoluteUri()), Uri(line.str()))
                                ));

                            m_uriBuilder.commit(uriDetails, m_mediaSequence, m_targetDurationMs, m_versionNumber, m_iframesOnly);
                            urlScope.exitScope(m_uriBuilder.getDocumentTypeRef());
                        }
                        break;
                    default:
                        // default case required for MISRA compliance - if this is an error it needs to be handled as such
                        break;
                }
            }

            // if the event type is set to VOD and there is no end tag
            if (m_setType == VOD && !m_endTagExists) {
                LOG_WARNING("The event type is set to VOD but no end of list tag was found.");
                 // simulate that is exist.
                 m_endTagExists = true;
            }
            
            if (!m_errorHandler.m_errorOccurred) {
                m_uriBuilder.handleEndOfDocument();
            }
        }
    }

    if (!m_errorHandler.m_errorOccurred) {
        if (!m_mediaSources.get()) {
            LOG_MILESTONE("Found no media sources in this file.");
        } else {
            LOG_MILESTONE("Found " +
                porting::lexical_cast<porting::string>(m_mediaSources->size()) +
                " media sources (sequence " +
                porting::lexical_cast<porting::string>(m_mediaSources->front().m_mediaSequenceNo) +
                "-" +
                porting::lexical_cast<porting::string>(m_mediaSources->back().m_mediaSequenceNo) +
                ")");
            
        }
        // update the audio codecs for all the ext-media representation.
        // this can be done only after the whole document is parsed
        m_representations.updateAudioCodecs();
    }
    LOG_MILESTONE("Parse of " + static_cast<const porting::string&>(m_fileDetails->getAbsoluteUri()) + " complete.");
}

bool M3u8ContentLoader::parsedOk() const {
    return !m_errorHandler.m_errorOccurred;
}

DEPRECATED_ABR_ASSET_TYPE M3u8ContentLoader::getAssetType() const {
    return m_eventType;
}

unsigned long M3u8ContentLoader::getTargetDuration() const {
    return m_targetDurationMs;
}

int M3u8ContentLoader::getVersionNumber() const {
    return m_versionNumber;
}


void M3u8ContentLoader::parseDocument(const porting::vector<char> &doc) {}

static bool durationSecondsToMs(const StringOverlay &durationStr, unsigned long &value, const bool supportDecimal) {
    enum { maxDecimalPoints = 3 };
    static const int decimalMultiplier[maxDecimalPoints + 1] = { 1000, 100, 10, 1 };
    int nextDecimalPosition = 0;
    bool parseOk = true;
    value = 0;

    for (StringOverlay::const_iterator i = durationStr.begin(); i != durationStr.end(); ++i) {
        switch (*i) {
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
                if (nextDecimalPosition <= maxDecimalPoints) {
                    if (!nextDecimalPosition) {
                        value *= 10;
                    }
                    value += decimalMultiplier[nextDecimalPosition] * (*i - '0');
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
    
    if (!parseOk) {
        value = 0;
    }

    return parseOk;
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

M3u8RepresentationSet M3u8ContentLoader::getDefaultRepresentationSet() {

    // Large default bitrate is used in order for the maxBufferSpace
    // in BufferReceiver to be big enough not to run out of memory
    // in case there is no master playlist.
    static const int defaultBitsPerSecond = 100000000;

    M3u8RepresentationSet reps;

    if (!m_representations.empty()) {
        // clean out any representations already in the list
        m_representations.clear();
        // this is probably not what the caller intended to do
        LOG_WARNING("getDefaultRepresentationSet has been called on a non-empty M3u8RepresentationSet.");
    }

    // Create a default representation to represent the media set
    reps.push_back(M3u8RepresentationSetItemType(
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
                getTargetDuration())));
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
    enum { numberOfMandatoryExtInfCsvParameters = 2 };
    M3u8Tag::CSVListParameter<>::ResultType result(0);
    result.reserve(2);
    tag.parameterAs<M3u8Tag::CSVListParameter<> >(result);

    unsigned long durationMs = 0;

    if (result.size() < numberOfMandatoryExtInfCsvParameters) {
        m_errorHandler.logM3u8Error("EXTINF tag must has a minimum of 2 comma-separated parameter values.");
    // First field is the duration.
    } else if (!durationSecondsToMs(result.front(), durationMs, m_versionNumber >= minimumVersionForFloatingPointDuration)) {
        m_errorHandler.logM3u8Error("Duration in EXTINF tag is invalid.");
    } else {
        if ((m_targetDurationMs > 0) && (durationMs > m_targetDurationMs)) {
            m_errorHandler.logM3u8Warning("Duration in EXTINF tag exceeds value specified in EXT-X-TARGETDURATION.");
        }
        m_uriBuilder.asMediaSourceUri().setDurationMs(durationMs);
        m_uriBuilder.asMediaSourceUri().setUTCasEpochMs(m_currentUtcAsEpochMs);
        if (m_currentUtcAsEpochMs.isValid()){
            m_currentUtcAsEpochMs += durationMs;
        }
    }
}

void M3u8ContentLoader::handleTagExtXKey(const M3u8Tag &tag) {
    static const porting::string methodNvpName = "METHOD";
    static const porting::string uriNvpName = "URI";
    static const porting::string ivNvpName = "IV";

    M3u8Tag::NVPCSVListParameter::ResultType nvps;
    if (tag.parameterAs<M3u8Tag::NVPCSVListParameter>(nvps)) {
        const StringOverlay methodStr = nvps[StringOverlay(methodNvpName.c_str(), methodNvpName.size())];

        crypt::InitializationVector iv;

        if (methodStr == "AES-128") {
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

            if (uriStr.empty()) {
                m_errorHandler.logM3u8Error("Missing required URI parameter for tag EXT-X-KEY for method AES-128.");
            } else {
                if (!uriStr.dequote('"')) {
                    m_errorHandler.logM3u8Warning("EXT-X-KEY parameter URI should be quoted pair, but contained no quotation.");
                }
                // Associate new decrypt key.
                m_uriBuilder.associateDecryptKey(crypt::ENCRYPTION_METHOD_AES_128, Uri(uriStr, m_fileDetails->getAbsoluteUri()), iv);
            }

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
        } else if (methodStr == "CA") {
            // Do nothing with this for now - but don't fail if we get it - it will be used in future.
        } else {
            m_errorHandler.logM3u8Error("METHOD contains unrecognised value for tag EXT-X-KEY.");
        }
    } else {
        m_errorHandler.logM3u8Error("METHOD missing from EXT-X-KEY parameter list.");
    }
}

void M3u8ContentLoader::handleTagExtXMediaSequence(const M3u8Tag &tag) {
    if (!tag.parameterAs<M3u8Tag::IntegerParam>(m_mediaSequence)) {
        m_errorHandler.logM3u8Error("EXT-X-MEDIA-SEQUENCE tag value could not be intpreted.");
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

    bool parsingOK = true;
    M3u8Tag::NVPCSVListParameter::ResultType nvps;
    if (tag.parameterAs<M3u8Tag::NVPCSVListParameter>(nvps)) {

        StringOverlay groupIdStr = nvps[StringOverlay(groupIdNvpName.c_str(), groupIdNvpName.size())];
        StringOverlay nameStr = nvps[StringOverlay(nameNvpName.c_str(), nameNvpName.size())];
        StringOverlay uriStr = nvps[StringOverlay(uriNvpName.c_str(), uriNvpName.size())];
        StringOverlay langStr = nvps[StringOverlay(langNvpName.c_str(), langNvpName.size())];
        StringOverlay typeStr = nvps[StringOverlay(typeNvpName.c_str(), typeNvpName.size())];
        StringOverlay forcedStr = nvps[StringOverlay(forceNvpName.c_str(), forceNvpName.size())];
        StringOverlay defaultStr = nvps[StringOverlay(typeNvpName.c_str(), typeNvpName.size())];


        DEPRECATED_ABR_STREAM_TYPE streamType;

        // first check if mandatory fields exist
        if (groupIdStr.empty()) {
            m_errorHandler.logM3u8Error("GROUP-ID missing from EXT-X-MEDIA parameter list.");
            parsingOK = false;
        }   
        if (typeStr.empty()) {
           m_errorHandler.logM3u8Error("TYPE missing from EXT-X-MEDIA parameter list.");
            parsingOK = false;
        } 
        if (typeStr.str() == subtitlesTypeName) {
            streamType = DEPRECATED_ABR_STREAM_SUBTITLE;
            // URI is mandatory for a subtitles stream
            if (uriStr.empty()) {
                // in case of subtitles type the URI is mandatory
                m_errorHandler.logM3u8Error("URI missing from EXT-X-MEDIA parameter list.");
                parsingOK = false;
            }
        } else if (typeStr.str() == audioTypeName) {
            streamType = DEPRECATED_ABR_STREAM_AUDIO;
        } else {
            // audio and subtitles are the only types supported
            parsingOK = false;
        }

        if (parsingOK) {
            groupIdStr.dequote('\"');
            nameStr.dequote('\"');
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
                if (streamType == DEPRECATED_ABR_STREAM_SUBTITLE) {
                    mediaSelectionFlags |= DEPRECATED_ABR_MEDIA_SELECTION_FORCE;
                    data.setSelected(true);
                } else {
                    m_errorHandler.logM3u8Warning("FORCED flag was set for non subtitles stream, ignored.");
                }
            }
            if (M3u8Tag::parseBooleanValue(defaultNvpName,nvps,res) && (res == true)) {
                mediaSelectionFlags |= DEPRECATED_ABR_MEDIA_SELECTION_DEFAULT;
            }
            if (M3u8Tag::parseBooleanValue(autoselectNvpName,nvps,res) && (res == true)) {
                mediaSelectionFlags |= DEPRECATED_ABR_MEDIA_SELECTION_AUTOSELECT;
            }
            data.setMediaSelectionFlags(mediaSelectionFlags);
            // id will be set later...

            // save the data if the parsing was ok.
            m_uriBuilder.asPlaylistUri().setExtMediaData(data);
        }
    }
}


void M3u8ContentLoader::handleTagExtXSource(const M3u8Tag &tag){
    doTagExtXSource(tag);
}


void M3u8ContentLoader::handleTagExtXRemote(const M3u8Tag &tag) {
    doTagExtXRemote(tag);
}

void M3u8ContentLoader::handleTagExtXProgramDateTime(const M3u8Tag &tag){
    StringOverlay dateTime;
    tag.parameterAs<M3u8Tag::StringParam>(dateTime);
    UtcTimeInstant epocTime(dateTime.str().c_str());
    if (!epocTime.isValid()) {
        m_errorHandler.logM3u8Error(porting::string("EXT-X-PROGRAM-DATE-TIME value doent have the proper format") + dateTime.str() + "'.");
    } else {
        m_utcAsEpochMs = epocTime ;
        m_currentUtcAsEpochMs = epocTime ;// epoc time in miliseconds.
    }

}


void M3u8ContentLoader::handleTagExtXPlaylistType(const M3u8Tag &tag) {
    StringOverlay eventType;
    tag.parameterAs<M3u8Tag::StringParam>(eventType);
    if (eventType == "EVENT") {
        m_setType = EVENT;
        if (m_endTagExists) {
            m_eventType = DEPRECATED_ABR_ASSET_TYPE_VOD;
        } else {
            m_eventType = DEPRECATED_ABR_ASSET_TYPE_GROWING_VOD;
        }
    } else if (eventType == "VOD") {
        m_setType = VOD;
        m_eventType = DEPRECATED_ABR_ASSET_TYPE_VOD;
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
    m_eventType = DEPRECATED_ABR_ASSET_TYPE_VOD;
}

void M3u8ContentLoader::handleTagExtXVersion(const M3u8Tag &tag) {
    const int maxSupportedVersionNumber = 5;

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
}

void M3u8ContentLoader::handleTagExtXStart(const M3u8Tag &tag) {

    static const porting::string timeOffsetNvpName = "TIME-OFFSET";
    static const porting::string targetTuningTimeNvpName = "CISCO-TARGET-TUNING-TIME";

    bool parsingOK = true;
    M3u8Tag::NVPCSVListParameter::ResultType nvps;
    if (tag.parameterAs<M3u8Tag::NVPCSVListParameter>(nvps)) {

        StringOverlay timeOffsetStr = nvps[StringOverlay(timeOffsetNvpName.c_str(), timeOffsetNvpName.size())];
        StringOverlay targetTuningTimeStr = nvps[StringOverlay(targetTuningTimeNvpName.c_str(), targetTuningTimeNvpName.size())];

        unsigned long timeOffsetMs = 0;
        unsigned long targetTuningTimeMs = 0;

        // first check if mandatory field exist
        if (timeOffsetStr.empty()) {
            m_errorHandler.logM3u8Error("TIME-OFFSET missing from EXT-X-START parameter list.");
            parsingOK = false;
        }  else {
            if (!durationSecondsToMs(timeOffsetStr, timeOffsetMs, true)) {
                m_errorHandler.logM3u8Error("Time Offset in EXT-x-START tag is invalid.");
            }
        }
        if (!targetTuningTimeStr.empty()) {
            if (!durationSecondsToMs(targetTuningTimeStr, targetTuningTimeMs, true)) {
                m_errorHandler.logM3u8Error("Target Tuning Time in EXT-x-START tag is invalid.");
                parsingOK = false;
            }
        }

        if (parsingOK) {
            m_targetTuningTimeIsSet = true;
            m_targetTuningTimeMs = targetTuningTimeMs;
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
            (TAG_EXT_X_MEDIASEQUENCE, &M3u8ContentLoader::handleTagExtXMediaSequence)
            (TAG_EXT_X_PROGRAM_DATE_TIME,&M3u8ContentLoader::handleTagExtXProgramDateTime)
            (TAG_EXT_X_PLAYLIST_TYPE, &M3u8ContentLoader::handleTagExtXPlaylistType)
            (TAG_EXT_X_STREAM_INF, &M3u8ContentLoader::handleTagExtXStreamInf)
            (TAG_EXT_X_TARGETDURATION, &M3u8ContentLoader::handleTagExtXTargetDuration)
            (TAG_EXT_X_VERSION, &M3u8ContentLoader::handleTagExtXVersion)
            (TAG_EXT_X_DISCONTINUITY, &M3u8ContentLoader::handleTagExtXDiscontinuity)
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
        unsigned long durationMs = 0;
        durationSecondsToMs(durationStr, durationMs, m_versionNumber >= minimumVersionForFloatingPointDuration);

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
        m_uriBuilder.commit( remoteDetails, m_mediaSequence, getTargetDuration(), getVersionNumber(), isIFrameOnly());
    }
}

} // namespace m3u8

} // namespace legacy_abr

#endif // ABR_ENABLE_HLS_M3U8_SUPPORT
