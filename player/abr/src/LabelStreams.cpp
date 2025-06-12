/*
 * Copyright (c) Synamedia. All rights reserved
 */

#include "LabelStreams.h"

namespace abr {
    const char SEPARATOR = '/';
    const porting::string SEPARATOR_STR = "/";
    const porting::string BITRATE_STR = "Bitrate";
    const porting::string MEDIA_STR = "Media";

    // format = "Bitrate/${Name}"
    // format = "Media/subs/${language}/${streamId}/${mediaRate}/${flags}/${codec}"
    // format = "Media/audio/${language}/${streamId}/${mediaRate}/${flags}/${codec}"
    // format = "Media/video/uknown/${streamId}/${mediaRate}"
    // format = "Media/other/uknown/${streamId}"
    const porting::string MEDIA_SUBS_PREFIX = MEDIA_STR + SEPARATOR_STR + "subs" + SEPARATOR_STR;
    const porting::string MEDIA_AUDIO_PREFIX = MEDIA_STR + SEPARATOR_STR + "audio" + SEPARATOR_STR;
    const porting::string MEDIA_VIDEO_PREFIX = MEDIA_STR + SEPARATOR_STR + "video" + SEPARATOR_STR + "unknown" + SEPARATOR_STR;
    const porting::string MEDIA_OTHER_PREFIX = MEDIA_STR + SEPARATOR_STR + "other" + SEPARATOR_STR + "unknown" + SEPARATOR_STR;


    LabelledStream Label::fromBitrate(BitsPerSecond bitrate) {
        return BITRATE_STR + SEPARATOR_STR + porting::lexical_cast<porting::string>(bitrate);
    }

    LabelledStream Label::fromBitrate(const ABR_SUBCHANNEL_DETAIL &subchannel) {
        return fromBitrate(static_cast<BitsPerSecond>(subchannel._bitrateBps));
    }

    LabelledStream Label::fromBitrate(const porting::string& name_kbps) {
        return BITRATE_STR + SEPARATOR_STR + name_kbps;
    }

    LabelledStream Label::fromVideo(int16_t streamId, uint32_t videoRate) {
        return (MEDIA_VIDEO_PREFIX + porting::lexical_cast<porting::string>(streamId) +
                SEPARATOR_STR + porting::lexical_cast<porting::string>(videoRate));
    }

    LabelledStream Label::fromSubtitle(const porting::string& language, int16_t streamId, const porting::string& codec, uint32_t mediaRate, uint32_t flags) {
        LabelledStream subtitleLabel = MEDIA_SUBS_PREFIX + language + SEPARATOR_STR + porting::lexical_cast<porting::string>(streamId) + SEPARATOR_STR + porting::lexical_cast<porting::string>(mediaRate) + SEPARATOR_STR + porting::lexical_cast<porting::string>(flags);
        if( codec.empty() ) {
            return subtitleLabel;
        }
        return subtitleLabel + SEPARATOR_STR + codec ;
    }

    LabelledStream Label::fromAudio(const porting::string& language, int16_t streamId, const porting::string& codec, uint32_t mediaRate, uint32_t flags) {
        return (MEDIA_AUDIO_PREFIX + language +
            SEPARATOR_STR + porting::lexical_cast<porting::string>(streamId)  +
            SEPARATOR_STR + porting::lexical_cast<porting::string>(mediaRate) +
            SEPARATOR_STR + porting::lexical_cast<porting::string>(flags)) +
            SEPARATOR_STR + codec;
    }

    LabelledStream Label::fromUnknownType(int16_t streamId) {
        return MEDIA_OTHER_PREFIX + porting::lexical_cast<porting::string>(streamId);
    }

    LabelledStream Label::addMediaRate(const LabelledStream &label, uint32_t mediaRate) {
        porting::string result = label;
        if (hasMedia(label) && (mediaRate > 0) && hasVideo(label)) {
            // Check if it already has a media rate, if so, replace it
            porting::string::size_type firstSeparator = label.find(SEPARATOR);
            if(firstSeparator != porting::string::npos) {
                porting::string::size_type secondSeparator = label.find(SEPARATOR, firstSeparator + 1);
                if(secondSeparator != porting::string::npos) {
                    porting::string::size_type thirdSeparator = label.find(SEPARATOR, secondSeparator + 1);
                    if(thirdSeparator != porting::string::npos) {
                        porting::string::size_type fourthSeparator = label.find(SEPARATOR, thirdSeparator + 1);
                        if(fourthSeparator != porting::string::npos) {
                            // there is already one present, we need to remove it
                            result = label.substr(0, fourthSeparator);
                        }
                        // Just add it it othe end
                        result += SEPARATOR_STR + porting::lexical_cast<porting::string>(mediaRate);
                    }
                }
            }
        }
        return result;
    }

    bool Label::hasBitrate(const LabelledStream& label) {
        return label.find(BITRATE_STR.c_str()) == 0;
    }

    bool Label::hasMedia(const LabelledStream &label) {
        return label.find(MEDIA_STR.c_str()) == 0;
    }

    BitsPerSecond Label::getBitrate(const LabelledStream& label) {
        BitsPerSecond result = 0;
        porting::string bitrateStr;

        if (hasBitrate(label)) {
            porting::string::size_type firstSeparator = label.find(SEPARATOR);
            if(firstSeparator != porting::string::npos) {
                bitrateStr = label.substr(firstSeparator + 1);
            }
        } else if (hasMedia(label)) {
            bitrateStr = getSubString(label, MEDIA_RATE);
        } else {
            // Feed MISRA :(
        }

        if (!bitrateStr.empty()) {
            result = porting::lexical_cast<long>(bitrateStr);
        }
        return result;
    }

    bool Label::hasVideo(const LabelledStream& label) {
        return label.find(MEDIA_VIDEO_PREFIX.c_str()) == 0;
    }

    bool Label::hasSubtitles(const LabelledStream& label) {
        return label.find(MEDIA_SUBS_PREFIX.c_str()) == 0;
    }

    bool Label::hasAudio(const LabelledStream& label) {
        return label.find(MEDIA_AUDIO_PREFIX.c_str()) == 0;
    }

    porting::string Label::getLanguage(const LabelledStream& label) {
        porting::string result;
        if (hasMedia(label)) {
            result = getSubString(label, LANG);
        }
        return result;
    }

    porting::string Label::getStreamIdAsStr(const LabelledStream& label) {
        porting::string result;
        if (hasMedia(label)) {
            result = getSubString(label, STREAM_ID);
        }
        return result;
    }

    int16_t Label::getStreamId(const LabelledStream& label) {
        int16_t result = 0;
        porting::string idStr = getStreamIdAsStr(label);
        if (!idStr.empty()) {
            result = static_cast<int16_t>(porting::lexical_cast<int>(idStr));
        }
        return result;
    }

    porting::string Label::getCodec(const LabelledStream& label) {
        porting::string result;
        if (hasMedia(label)) {
            result = getSubString(label, CODEC);
        }
        return result;
    }

    porting::string Label::getStreamType(const LabelledStream &label) {
        porting::string result;
        if (hasMedia(label)) {
            result = getSubString(label, TYPE);
        } else if (hasBitrate(label)) {
            porting::string::size_type firstSeparator = label.find(SEPARATOR);
            if (firstSeparator != porting::string::npos) {
                result = label.substr(0, firstSeparator);
            }

        } else {
            // Feed MISRA :(
        }
        return result;
    }

    uint32_t Label::getFlags(const LabelledStream &label) {
        uint32_t result = 0;
        if (hasMedia(label)) {
            const porting::string &flagString = getSubString(label, FLAGS);
            if (!flagString.empty()) {
                result = static_cast<uint32_t>(porting::lexical_cast<long>(flagString));
                // Remove the "_DEFAULT, _AUTOSELECT and _FORCE flags as these are
                // added in DashPeriod, and we only want to reflect flags specific to
                // the Dash Protocol
                result &= ~(ABR_MEDIA_SELECTION_DEFAULT | ABR_MEDIA_SELECTION_AUTOSELECT | ABR_MEDIA_SELECTION_FORCE);
            }
        }
        return result;
    }

    porting::string Label::getSubString(const LabelledStream &label, LabelField field)
    {
        porting::string result;

        // porting::string::npos defined as -1, hopefully
        porting::string::size_type separator = porting::string::npos;
        bool foundSeparator = true;

        for(uint32_t i = 0; i < static_cast<uint32_t>(field) && foundSeparator; i++) {
            separator = label.find(SEPARATOR, separator + 1);
            if (separator == porting::string::npos) {
                foundSeparator = false;
            }
        }

        if (foundSeparator) {
            porting::string::size_type subStrEnd = label.find(SEPARATOR, separator + 1);
            result = label.substr(separator + 1, (subStrEnd == porting::string::npos ? subStrEnd : subStrEnd - separator - 1));
        }

        return result;
    }

} // namespace abr // LCOV_EXCL_LINE
