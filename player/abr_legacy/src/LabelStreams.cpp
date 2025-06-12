/*
 * Copyright (c) 2014: Cisco Systems Ltd 
 *
 * P R O P R I E T A R Y  &  C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with any 
 * other associated intellectual property rights are vested in Cisco Systems Ltd and
 * may not be used except in accordance with the terms of the licence that you
 * have entered into with Cisco Systems Ltd. Use of this material without an express
 * licence from Cisco Systems Ltd shall be an infringement of copyright and any other
 * intellectual property rights that may be incorporated with this material.
 *
 * $Id: $
 */

#include "LabelStreams.h"

namespace legacy_abr {
    const char SEPARATOR = '/';
    const porting::string SEPARATOR_STR = "/";
    const porting::string BITRATE_STR = "Bitrate";
    const porting::string MEDIA_STR = "Media";
    
    // format = "Bitrate/${Name}"
    // format = "Media/subs/${language}/${streamId}"
    // format = "Media/audio/${language}/${streamId}"
    // format = "Media/other/uknown/${streamId}"
    const porting::string MEDIA_SUBS_PREFIX = MEDIA_STR + SEPARATOR_STR + "subs" + SEPARATOR_STR;
    const porting::string MEDIA_AUDIO_PREFIX = MEDIA_STR + SEPARATOR_STR + "audio" + SEPARATOR_STR;
    const porting::string MEDIA_OTHER_PREFIX = MEDIA_STR + SEPARATOR_STR + "other" + SEPARATOR_STR + "unknown" + SEPARATOR_STR;

    const BitsPerSecond BitrateMultiplier = 1000;

    LabelledStream Label::fromBitrate(BitsPerSecond bitrate) {
        return BITRATE_STR + SEPARATOR_STR + porting::lexical_cast<porting::string>(bitrate / BitrateMultiplier);
    }
    LabelledStream Label::fromBitrate(const porting::string& name_kbps) {
        return BITRATE_STR + SEPARATOR_STR + name_kbps;
    }
    LabelledStream Label::fromBitrate(unsigned long kbps) {
        return fromBitrate(porting::lexical_cast<porting::string>(kbps));
    }

    LabelledStream Label::fromSubtitle(const porting::string& language, int16_t streamId) {
        return MEDIA_SUBS_PREFIX + language + SEPARATOR_STR + porting::lexical_cast<porting::string>(streamId);
    }
    LabelledStream Label::fromAudio(const porting::string& language, int16_t streamId) {
        return MEDIA_AUDIO_PREFIX + language + SEPARATOR_STR + porting::lexical_cast<porting::string>(streamId);
    }
    LabelledStream Label::fromUnknownType(int16_t streamId) {
        return MEDIA_OTHER_PREFIX + porting::lexical_cast<porting::string>(streamId);
    }

    bool Label::hasBitrate(const LabelledStream& label) {
        return label.find(BITRATE_STR.c_str()) == 0;
    }
    porting::string Label::getBitrateAsStr(const LabelledStream& label) {
        porting::string result;
        porting::string::size_type firstSeparator = label.find(SEPARATOR);
        if(firstSeparator != porting::string::npos) {
            result = label.substr(firstSeparator + 1);
        }
        return result;
    }
    BitsPerSecond Label::getBitrate(const LabelledStream& label) {
        BitsPerSecond result = 0;
        porting::string bitrateStr = getBitrateAsStr(label);
        if(!bitrateStr.empty()) {
            result = porting::lexical_cast<long>(bitrateStr) * BitrateMultiplier;
        }
        return result;
    }

    bool Label::hasSubtitles(const LabelledStream& label) {
        return label.find(MEDIA_SUBS_PREFIX.c_str()) == 0;
    }
    bool Label::hasAudio(const LabelledStream& label) {
        return label.find(MEDIA_AUDIO_PREFIX.c_str()) == 0;
    }
    porting::string Label::getLanguage(const LabelledStream& label) {
        porting::string result;
        porting::string::size_type firstSeparator = label.find(SEPARATOR);
        if(firstSeparator != porting::string::npos) {
            porting::string::size_type secondSeparator = label.find(SEPARATOR, firstSeparator + 1);
            if(secondSeparator != porting::string::npos) {
                porting::string::size_type thirdSeparator = label.find(SEPARATOR, secondSeparator + 1);
                if(thirdSeparator != porting::string::npos) {
                    result = label.substr(secondSeparator + 1, thirdSeparator - secondSeparator - 1);
                }
            }
        }
        return result;
    }
    int16_t Label::getStreamId(const LabelledStream& label) {
        int16_t result = 0;
        porting::string::size_type firstSeparator = label.find(SEPARATOR);
        if(firstSeparator != porting::string::npos) {
            porting::string::size_type secondSeparator = label.find(SEPARATOR, firstSeparator + 1);
            if(secondSeparator != porting::string::npos) {
                porting::string::size_type thirdSeparator = label.find(SEPARATOR, secondSeparator + 1);
                if(thirdSeparator != porting::string::npos) {
                    result = static_cast<int16_t>(porting::lexical_cast<int>(label.substr(thirdSeparator + 1)));
                }
            }
        }
        return result;
    }
}
