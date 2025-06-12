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
#ifndef LABELSTREAMS_H
#define LABELSTREAMS_H

#include "AbrCommon.h"

namespace legacy_abr {
    typedef porting::string LabelledStream;

    /// Helper functions for managing stream labels for subchannels and alternative media
    struct Label {
        /**
         * @param bitrate subchannel bitrate in bits per second
         * @returns label of form "Bitrate/num" where "num" is the bitrate in kbps
         */
        static LabelledStream fromBitrate(BitsPerSecond bitrate);
        /**
         * @param name_kbps subchannel bitrate in kilobits per second
         * @returns label of form "Bitrate/name_kbps"
         */
        static LabelledStream fromBitrate(const porting::string& name_kbps);
        /**
         * @param kbps subchannel bitrate in kilobits per second
         * @returns label of form "Bitrate/kbps"
         */
        static LabelledStream fromBitrate(unsigned long kbps);
        /**
         * @param language subtitle language
         * @param streamId subtitle stream id
         * @returns label of form "Media/subs/language/streamId"
         */
        static LabelledStream fromSubtitle(const porting::string& language, int16_t streamId);
        /**
         * @param language audio language
         * @param streamId audio stream id
         * @returns label of form "Media/audio/language/streamId"
         */
        static LabelledStream fromAudio(const porting::string& language, int16_t streamId);
        /**
         * @param streamId stream id
         * @returns label of form "Media/other/uknown/streamId"
         */
        static LabelledStream fromUnknownType(int16_t streamId);
        
        /// @returns true if the label was created in a call to Label::fromBitrate()
        static bool hasBitrate(const LabelledStream& label);
        /// @returns a string containing the subchannel bitrate in kbps
        static porting::string getBitrateAsStr(const LabelledStream& label);
        /// @returns the subchannel bitrate in bps
        static BitsPerSecond getBitrate(const LabelledStream& label);
        
        /// @returns true if the label was created in a call to Label::fromSubtitle()
        static bool hasSubtitles(const LabelledStream& label);
        /// @returns true if the label was created in a call to Label::fromAudio()
        static bool hasAudio(const LabelledStream& label);
        /// @returns the language given during creation
        static porting::string getLanguage(const LabelledStream& label);
        /// @returns the stream id given during creation
        static int16_t getStreamId(const LabelledStream& label);
    };
}

#endif // LABELSTREAMS_H
