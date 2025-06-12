/*
 * Copyright (c) Synamedia. All rights reserved
 */
#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT

#include "M3u8ExtStreamInfRepresentation.h"
#include "LabelStreams.h"

namespace abr {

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
    ABR_ASSET_TYPE assetType,
    DurationMs targetDuration) :
        M3u8Representation(uriDetails,name,tagMap,mediaSources,id,assetType,targetDuration),
        m_programId(programId),
        m_bandwidth(bandwidth),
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

// See http://www.mp4ra.org/codecs.html for offical registry of codec strings
enum CodecType {Video, Audio};
// List of recognised codecs - not necessarily supported!
// These strings must match the start of the codec value from the attribute, eg assume wildcard match after these strings
static const porting::map<porting::string, CodecType> RecognisedCodecs = porting::map_list_of<porting::string, CodecType>
("avc1.", Video) // H264
("mp4a.", Audio) // MPEG Audio
("ac-3", Audio)  // Dolby AC-3
("ec-3", Audio)  // Dolby Enhanced AC-3
("hev1.", Video) // H265
("hvc1.", Video) // H265
("ac-4", Audio)  // Dolby AC-4
("mp4v.", Video) // MPEG Video
("dts", Audio)   // DTS multiple variants starting with dts*
("avc2.", Video) // H264
("avc3.", Video) // H264
("avc4.", Video) // H264
("alac.", Audio) // Apple lossless audio codec
("dvav.", Video) // AVC-based "Dolby Vision"
("dvhe.", Video) // HEVC-based "Dolby Vision"
("dra1.", Audio) // DRA Audio
("drac.", Video) // Dirac Video Coder
;

struct MatchAtStart
{
    const porting::string& target;
    MatchAtStart(const porting::string& t) : target(t) {}
    bool operator()(const porting::map<porting::string, CodecType>::value_type &v) {
        return (target.find(v.first) == 0);
    }
};

void M3u8ExtStreamInfRepresentation::parseCodecsString(const porting::string &codecs) {

    if (!codecs.empty()) {
        size_t currPos = 0;
        size_t nextPos;
        size_t codecLen = codecs.length();
        porting::vector<porting::string> unrecognisedCodecs;

        while (currPos < codecLen)
        {
            nextPos = codecs.find(',',currPos);
            if (nextPos > codecLen) {
                nextPos = codecLen;
            }

            porting::string codec = codecs.substr(currPos,nextPos-currPos);
            porting::trim(codec); // remove any whitespace
            MatchAtStart matcher(codec);
            porting::map<porting::string, CodecType>::const_iterator matched = porting::find_if(RecognisedCodecs.begin(), RecognisedCodecs.end(), matcher);
            if (matched != RecognisedCodecs.end()) {
                if (matched->second == Video) {
                    if (m_videoCodec.empty()) {
                        m_videoCodec = codec;
                        LOG_LOW("Recognised Video codec: " + m_videoCodec);
                    } else {
                        LOG_WARNING("Already found Video codec (" + m_videoCodec + "), but found extra codec: " + codec);
                    }
                } else { // must be Audio
                    if (m_audioCodec.empty()) {
                        m_audioCodec = codec;
                        LOG_LOW("Recognised Audio codec: " + m_audioCodec);
                    } else {
                        LOG_WARNING("Already found Audio codec (" + m_audioCodec + "), but found extra codec: " + codec);
                    }
                }
            } else {
                LOG_MESSAGE("Unknown codec found: " + codec);
                unrecognisedCodecs.push_back(codec);
            }
            currPos = nextPos+1;
        }

        // see if there was a codec we didn't recognise, update codecs to avoid/trigger detection as an audio-only subchannel
        // one known video codec and an unknown codec -> probably audio codec
        // one known audio codec and an unknown codec -> probably video codec
        // one unknown codec is probably audio codec
        while(!unrecognisedCodecs.empty()) {
            porting::string unrecognisedCodec = unrecognisedCodecs.back();
            unrecognisedCodecs.pop_back();
            if (m_videoCodec.empty()) {
                if(!m_audioCodec.empty()) {
                    // avoid thinking this subchannel is audio-only, assume this unknown codec is video
                    LOG_ERROR("Didn't find a video codec, but found unknown codec, assuming is it video: " + unrecognisedCodec);
                    m_videoCodec = unrecognisedCodec;
                } else {
                    // assume this subchannel is audio-only, so it gets ignored
                    LOG_ERROR("Didn't find an audio codec, but found unknown codec, assuming it is audio: " + unrecognisedCodec);
                    m_audioCodec = unrecognisedCodec;
                }
            } else {
                if(m_audioCodec.empty()) {
                    // Probably an audio codec
                    LOG_ERROR("Didn't find an audio codec, but found unknown codec, assuming it is audio: " + unrecognisedCodec);
                    m_audioCodec = unrecognisedCodec;
                }
            }
        }
    }
}

} // namespace m3u8

} // namespace abr // LCOV_EXCL_LINE

#endif // ABR_ENABLE_HLS_M3U8_SUPPORT
