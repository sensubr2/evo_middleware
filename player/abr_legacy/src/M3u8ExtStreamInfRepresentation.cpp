/*
 * Copyright (c) 2014: Cisco Limited 
 *
 * P R O P R I E T A R Y  &  C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with any 
 * other associated intellectual property rights are vested in Cisco Limited and
 * may not be used except in accordance with the terms of the licence that you
 * have entered into with Cisco Limited. Use of this material without an express
 * licence from Cisco Limited shall be an infringement of copyright and any other
 * intellectual property rights that may be incorporated with this material.
 *
 * $Id: $
 */
#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT

#include "M3u8ExtStreamInfRepresentation.h"
#include "M3u8Common.h"
#include "LabelStreams.h"

namespace legacy_abr {

namespace m3u8 {


M3u8ExtStreamInfRepresentation::M3u8ExtStreamInfRepresentation(
    const porting::shared_ptr<ByteRangeUri>& uriDetails,
    const int programId,
    const int bandwidth,
    const int horizontalResolution,
    const int verticalResolution,
    const porting::string &name,
    M3u8Tag::TagMapType &tagMap,
    porting::shared_ptr<M3u8MediaSourceSet> mediaSources,
    int16_t id,
    DEPRECATED_ABR_ASSET_TYPE assetType,
    unsigned long targetDuration
    ) : M3u8Representation(uriDetails,name,tagMap,mediaSources,id,assetType,targetDuration),
        m_programId(programId),
        m_bandwidth(bandwidth / M3u8Common::getBitrateMultiplier()),
        m_horizontalResolution(horizontalResolution),
        m_verticalResolution(verticalResolution)
{
    m_label = Label::fromBitrate(static_cast<BitsPerSecond>(bandwidth));
}

M3u8ExtStreamInfRepresentation::TYPE M3u8ExtStreamInfRepresentation::getType() const {
    return EXT_STREAM_INF;
}

int M3u8ExtStreamInfRepresentation::getBandwidth() const {
    return m_bandwidth;
}

int M3u8ExtStreamInfRepresentation::getHorizontalResolution() const {
    return m_horizontalResolution;
}

int M3u8ExtStreamInfRepresentation::getVerticalResolution() const {
    return m_verticalResolution;
}

const porting::string &M3u8ExtStreamInfRepresentation::getAudioGroup() const {
    return m_audioGroup;
}

const porting::string &M3u8ExtStreamInfRepresentation::getVideoGroup() const {
    return m_videoGroup;
}

const porting::string &M3u8ExtStreamInfRepresentation::getSubtitleGroup() const {
    return m_subtitleGroup;
}

const porting::string &M3u8ExtStreamInfRepresentation::getAudioCodec() const {
    return m_audioCodec;
}

const porting::string &M3u8ExtStreamInfRepresentation::getVideoCodec() const {
    return m_videoCodec;
}

void M3u8ExtStreamInfRepresentation::setAudioGroup(const porting::string &group){
    m_audioGroup = group;
}

void M3u8ExtStreamInfRepresentation::setVideoGroup(const porting::string &group){
    m_videoGroup = group;
}

void M3u8ExtStreamInfRepresentation::setSubtitleGroup(const porting::string &group){
    m_subtitleGroup = group;
}



porting::string M3u8ExtStreamInfRepresentation::toText() const {

    // ignore PROGRAM-ID for now.

    porting::string line = porting::string("#EXT-X-STREAM-INF:BANDWIDTH=") +
                                           porting::lexical_cast<porting::string>(m_bandwidth * M3u8Common::getBitrateMultiplier());
    if (m_horizontalResolution> 0 && m_verticalResolution > 0) {
        line += porting::string(",RESOLUTION=") + porting::lexical_cast<porting::string>(m_horizontalResolution) + "x" +
                porting::lexical_cast<porting::string>(m_horizontalResolution);
    }
    if (!m_audioGroup.empty()) {

        line +=porting::string(",AUDIO=\"") + m_audioGroup + "\"";
    }
    if (!m_videoGroup.empty()) {

        line +=porting::string(",VIDEO=\"") + m_videoGroup + "\"";
    }
    porting::string codecs;
    porting::string comma = "";
    if (!m_audioCodec.empty()) {
        codecs=m_audioCodec;
        comma = ",";
    }
    if (!m_videoCodec.empty()) {
        codecs =comma + m_videoCodec ;
    }
    if (!codecs.empty()) {
        line += porting::string(",CODECS=\"") + codecs + "\"";
    }

    return line;
}


// See http://www.mp4ra.org/codecs.html for offical registry of codec strings
// These strings must match the start of the codec value from the attribute, eg assume wildcard match after these strings
static const porting::list<porting::string> RecognisedVideoCodecs = porting::list_of<porting::string>("avc1.");
static const porting::list<porting::string> RecognisedAudioCodecs = porting::list_of<porting::string>("mp4a.") /*("ac-3")*/;

void M3u8ExtStreamInfRepresentation::parseCodecsString(const porting::string &codecs) {

    if (!codecs.empty()) {
        unsigned int currPos = 0;
        unsigned int nextPos;
        unsigned int codecLen = codecs.length();

        porting::string unrecognisedCodec;

        while (currPos < codecLen)
        {
            nextPos = codecs.find(',',currPos);
            if (nextPos > codecLen) {
                nextPos = codecLen;
            }

            porting::string codec = codecs.substr(currPos,nextPos-currPos);
            porting::trim(codec); // remove any whitespace

            bool recognised = false;
            if(!recognised) {
                // see if this codec is a video codec
                for(porting::list<porting::string>::const_iterator videoCodec = RecognisedVideoCodecs.begin(); videoCodec != RecognisedVideoCodecs.end(); ++videoCodec) {
                    if (codec.find(videoCodec->c_str()) == 0) {
                        if (m_videoCodec.empty()) {
                            m_videoCodec = codec;
                        } else {
                            LOG_WARNING("Already found codec (" + m_videoCodec + ") but found extra codec: " + codec);
                        }
                        recognised = true;
                    } 
                }
            }
            if(!recognised) {
                // see if this codec is an audio codec
                for(porting::list<porting::string>::const_iterator audioCodec = RecognisedAudioCodecs.begin(); audioCodec != RecognisedAudioCodecs.end(); ++audioCodec) {
                    if (codec.find(audioCodec->c_str()) == 0) {
                        if (m_audioCodec.empty()) {
                            m_audioCodec = codec;
                        } else {
                            LOG_WARNING("Already found Video codec (" + m_audioCodec + ") but found extra codec: " + codec);
                        }
                        recognised = true;
                    } 
                }
            }

            if(!recognised) {
                LOG_MESSAGE("Unknown codec found: " + codec);
                unrecognisedCodec = codec;
            }
            currPos = nextPos+1;   
        }

        // see if there was a codec we didn't recognise, update codecs to avoid/trigger detection as an audio-only subchannel
        // one known video codec and an unknown codec -> probably audio codec
        // one known audio codec and an unknown codec -> probably video codec
        // one unknown codec is probably audio codec
        if(!unrecognisedCodec.empty()) {
            if (m_videoCodec.empty()) {
                if(!m_audioCodec.empty()) {
                    // avoid thinking this subchannel is audio-only, assume this unknown codec is video 
                    LOG_ERROR("Didn't find a video codec but found unknown codec, assuming is video: " + unrecognisedCodec);
                    m_videoCodec = unrecognisedCodec;
                } else {
                    // assume this subchannel is audio-only, so it gets ignored
                    LOG_ERROR("Didn't find an audio codec but found unknown codec, assuming is audio: " + unrecognisedCodec);
                    m_audioCodec = unrecognisedCodec;
                }
            } else {
                if(!m_audioCodec.empty()) {
                    // Probably an audio codec
                    LOG_ERROR("Didn't find an audio codec but found unknown codec, assuming is audio: " + unrecognisedCodec);
                    m_audioCodec = unrecognisedCodec;
                }
            }
        }
    }
}

} // namespace m3u8

} // namespace legacy_abr

#endif // ABR_ENABLE_HLS_M3U8_SUPPORT
