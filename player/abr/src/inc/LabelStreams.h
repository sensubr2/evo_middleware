/*
 * Copyright (c) Synamedia. All rights reserved
 */
#ifndef LABELSTREAMS_H
#define LABELSTREAMS_H

#include "AbrCommon.h"

namespace abr {
    typedef porting::string LabelledStream;

    /// Helper functions for managing stream labels for subchannels and alternative media
    struct Label {
        /**
         * @param bitrate subchannel bitrate in bits per second
         * @returns label of form "Bitrate/num" where "num" is the bitrate in bps
         */
        static LabelledStream fromBitrate(BitsPerSecond bitrate);
        /**
         * @param subchannel subchannel details
         * @returns label of form "Bitrate/num" where "num" is the bitrate in bps
         */
        static LabelledStream fromBitrate(const ABR_SUBCHANNEL_DETAIL &subchannel);
        /**
         * @param name_bps subchannel bitrate in bits per second
         * @returns label of form "Bitrate/name_bps"
         */
        static LabelledStream fromBitrate(const porting::string& name_bps);
        /**
         * @param streamId subtitle stream id
         * @returns label of form "Media/video/unknown/streamId"
         */
        static LabelledStream fromVideo(int16_t streamId, uint32_t videoRate=0);
        /**
         * @param language subtitle language
         * @param streamId subtitle stream id
         * @param codec    subtitle codec
         * @param subtitleRate   subtitle bandwidth
         * @returns label of form "Media/subs/language/streamId/subtitleRate/codec"
         */
        static LabelledStream fromSubtitle(const porting::string& language, int16_t streamId, const porting::string& codec = "", uint32_t subtitleRate = 0, uint32_t flags = 0);
        /**
         * @param language audio language
         * @param streamId audio stream id
         * @param codec    audio codec
         * @param audioRate audio bandwidth
         * @returns label of form "Media/audio/language/streamId/audioRate/codec"
         */
        static LabelledStream fromAudio(const porting::string& language, int16_t streamId, const porting::string& codec, uint32_t audioRate=0, uint32_t flags = 0);
        /**
         * @param streamId stream id
         * @returns label of form "Media/other/uknown/streamId"
         */
        static LabelledStream fromUnknownType(int16_t streamId);

        /**
         * @param[in] mediaRate
         * @returns label of form "media/${mediatype}/${language}/${streamId}/${mediaRate}"
         */
        static LabelledStream addMediaRate(const LabelledStream &label, uint32_t mediaRate);

        /// @returns true if the label was created in a call to Label::fromBitrate()
        static bool hasBitrate(const LabelledStream& label);
        /// @returns true if the label was created in a call to
        ///      Label::[fromAudio,fromVideo,fromSubtitle,fromUnknown]
        static bool hasMedia(const LabelledStream& label);
        /// @returns a string containing the subchannel bitrate in kbps
        //static porting::string getBitrateAsStr(const LabelledStream& label);
        /// @returns the subchannel bitrate in bps
        static BitsPerSecond getBitrate(const LabelledStream& label);

        /// @returns true if the label was created in a call to Label::fromVideo()
        static bool hasVideo(const LabelledStream& label);
        /// @returns true if the label was created in a call to Label::fromSubtitle()
        static bool hasSubtitles(const LabelledStream& label);
        /// @returns true if the label was created in a call to Label::fromAudio()
        static bool hasAudio(const LabelledStream& label);
        /// @returns the language given during creation
        static porting::string getLanguage(const LabelledStream& label);
        /// @returns the stream id given during creation
        static porting::string getStreamIdAsStr(const LabelledStream& label);
        /// @returns the stream id given during creation
        static int16_t getStreamId(const LabelledStream& label);

        static porting::string getCodec(const LabelledStream& label);
        /// @returns the type - Bitstream or Media/[audio,subs,video] given during creation
        static porting::string getStreamType(const LabelledStream &label);
        /// @returns the flags of the stream properties given during creation
        static uint32_t getFlags(const LabelledStream &label);
        private:
        // Private mapping of fields within "Media" labels
        typedef enum {
            TYPE = 1,
            LANG,
            STREAM_ID,
            MEDIA_RATE,
            FLAGS,
            CODEC
        } LabelField;
        /// @returns a sub-string - private function.
        static porting::string getSubString(const LabelledStream &label, Label::LabelField field);

    };
}

#endif // LABELSTREAMS_H
