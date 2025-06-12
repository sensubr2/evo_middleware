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
#ifndef __AUDIO_FRAME_HEADER_PARSER_H__
#define __AUDIO_FRAME_HEADER_PARSER_H__

#include "Decoder.h"
#include "Primitive.h"

namespace legacy_iso13818_1 {
    //The minimum number of bytes in the entire header (fixed + variable).
    static const unsigned char ADTS_TOTAL_HEADER_LENGTH = 7;
    /**
     * Searches for the first audio-frame header in a payload and parses that header.
     * The AudioSpecificConfig is defined in iso14496_3 and is compatible with iso13818_7 (MP2 AAC).
     * This class will extract the necessary fields from the bitstream to populate AudioSpecificConfig.
     * Currently, non AAC (i.e. layers 1-3, MP1, MP2-BC) are not supported.
     * 
     * The ADTS header comprises two sections:
     *
     * The fixed portion is the same for every audio frame in the stream so finding one is sufficient
     * to initialise certain parameters (e.g. sampling frequency).
     *
     * The variable portion changes for each frame. 
     */
    class AudioFrameHeaderParser {
    public:
        /**
         * Constructor.
         */
        AudioFrameHeaderParser();
        /**
         * Return the audio object type (2 bits).
         * (N.B. this is adjusted to account for the Null type not specified in ADTS).
         */
        unsigned char getObjectType() const;
        /** 
         * Return the sampling frequency index (4 bits) of the audio content.
         */
        unsigned char getSamplingFrequencyIndex() const;
        /**
         * Return the channel configuration (3 bits) for the audio content.
         */
        unsigned char getChannelConfiguration() const;
        /**
         * Search the PES data specified for the first audio header and parse it.
         * @param[in] data The PES data to search.
         * @return true if an audio header was found and parsed.
         */
        bool parse(const legacy_iso13818_1::TS_PAYLOAD_PORTIONS &data);
        /**
         * Search the PES data specified for the first audio header and read the total frame length.
         */
        bool extractFirstAacFrameLength(const legacy_iso13818_1::TS_PAYLOAD_PORTIONS &data, unsigned short &frameLength);
        /**
         *
         */
        bool extractNextAacFrame(legacy_iso13818_1::TS_PAYLOAD_PORTIONS &data, legacy_iso13818_1::TS_PAYLOAD_PORTIONS &nextFrame, unsigned short &frameLength);
    private:
        /**
         * Searches for an audio sync word and prepares the ADTS header in memory.
         */
        bool findAudioFrameHeader(const unsigned char *& es, unsigned long &esLen);
        /**
         * Read the ID field directly from the header assuming it is fully populated.
         */
        bool isIdSet() const;
        /**
         * Read the layer field directly from the header assuming it is fully populated.
         */
        unsigned char getLayer() const;
        //number of bytes matched so far in ES
        unsigned char m_matchCount;
        //sampling frequency
        unsigned char m_samplingFrequency;
        //channel configuration
        unsigned char m_channelConfiguration;
        //object type
        unsigned char m_objectType;
        //temporary buffer for holding header to deal with case where it crosses a payload boundary
        unsigned char m_fixedAdtsHeader[ADTS_TOTAL_HEADER_LENGTH];
        //the aac frame length
        Primitive<unsigned short> m_frameLength;
    };
} //namespace iso13818_1


#endif
