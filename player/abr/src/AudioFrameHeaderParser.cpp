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
#include "AudioFrameHeaderParser.h"

namespace iso13818_1 {

AudioFrameHeaderParser::AudioFrameHeaderParser()
: m_matchCount(0)
, m_samplingFrequency(0)
, m_channelConfiguration(0)
, m_objectType(0) {
    ::memset(m_fixedAdtsHeader, 0, ADTS_TOTAL_HEADER_LENGTH);
}

bool AudioFrameHeaderParser::findAudioFrameHeader(const unsigned char *& es, unsigned long &esLen) {
    static const unsigned char syncWord[] = { 0xFF, 0xF0 };
    static const unsigned char syncWordLength = sizeof(syncWord);

    const unsigned char *p = es;
    //only run matching algorithm if the match count is less than the audio frame header length
    for(; p != es + esLen; ++p) {
        if (m_matchCount >= ADTS_TOTAL_HEADER_LENGTH) {
            break;
        }
        //it's not 2 whole bytes, just the first 12 bits to match
        //if the match has been made then continue copying into the private buffer
        if(m_matchCount >= syncWordLength || syncWord[m_matchCount]  == (*p & syncWord[m_matchCount])) {
            m_fixedAdtsHeader[m_matchCount++] = *p;
        } else {
            m_matchCount = 0;
        }
    }
    if(m_matchCount == ADTS_TOTAL_HEADER_LENGTH) {
        //the entire header has been copied so update the position, reset the match count and move along.
        esLen -= (p - es);
        m_matchCount = 0;

       // if header says CRC is present, we must move a further 2 bytes.
        if((m_fixedAdtsHeader[1] & 0x01) == 0) {
            esLen -= 2;
            p += 2;
        }
        es = p;
    }
    return es == p;
}

/**
 * Parses the fixed header of ADTS (audio data transport stream).
 * @param[in] es Pointer to the 3rd byte of the header. The caller must ensure that 5 bytes including this position can be read.
 * @param[out] objectType The object type.
 * @param[out] samplingFrequency The sampling frequency.
 * @param[out] channelConfiguration The channel configuration.
 */
static void parseAdtsHeader(const unsigned char *const es, unsigned char &objectType, unsigned char &samplingFrequencyIndex, unsigned char &channelConfiguration, unsigned short &frameLength) {

    //the fixed header ...
    //first two bits are profile/object type
    objectType = static_cast<unsigned char>(es[0] >> 6);
    //next 4 bits are sampling frequency index
    samplingFrequencyIndex = static_cast<unsigned char>((es[0] >> 2) & 0x0F);
    //next 1 bit is private
    //next 3 bits are channel configuration
    channelConfiguration = static_cast<unsigned char>((es[0] & 1) << 2 | es[1] >> 6);

    //the variable header ...
    //first 2 bits are copyright related ... ignore
    //next 13 bits are the frame length (that of the entire frame including this header)
    const unsigned short lengthTop2Bits = static_cast<unsigned short>((static_cast<unsigned short>(es[1]) & 3) << 11);
    const unsigned short lengthMiddle8Bits = static_cast<unsigned short>(static_cast<unsigned short>(es[2]) << 3);
    const unsigned short lengthLow3Bits  = static_cast<unsigned short>(static_cast<unsigned short>(es[3]) >> 5);

    frameLength = lengthTop2Bits | lengthMiddle8Bits | lengthLow3Bits ;

    const unsigned char blockCount = es[4] & 0x3;
    if(blockCount > 0) {
        LOG_WARNING("Multiple data per block");
    }
}

bool AudioFrameHeaderParser::isIdSet() const {
    return (m_fixedAdtsHeader[1] & 0x08) != 0; //first bit after sync
}

unsigned char AudioFrameHeaderParser::getLayer() const {
    return static_cast<unsigned char>((m_fixedAdtsHeader[1] & 0x06) >> 2); //next two bits
}

bool AudioFrameHeaderParser::parse(const iso13818_1::TS_PAYLOAD_PORTIONS &data) {
    bool hasFoundAudioFrame = false;
    for(iso13818_1::TS_PAYLOAD_PORTIONS::const_iterator n = data.begin();n != data.end() && !hasFoundAudioFrame; ++n) {
        const ABR_DATA_PARTICLE &portion = *n;
        const unsigned char *es = portion._data;
        unsigned long esLength = portion._dataLength;
        if(esLength > 0 && findAudioFrameHeader(es, esLength)) {
            //common fixed header format for all types and layers ...
            //sync: 12 (fff)
            //id: 1
            //layer: 2
            //protection_bit : 1
            //...
            //to maintain some level of compatibility, all the MPEG audio formats we're interested
            //are overlays of the original MP1 header. A combination of the ID and layer fields allow
            //us to know what specification is in use for a given stream.
            const unsigned char layer = getLayer();
            if((m_fixedAdtsHeader[1] & 0x01) == 0) {
                LOG_WARNING("Protection bit is used");
            }

            //currently, only ADTS syntax is supported (that used by AAC onwards)
            if(isIdSet()) {
                //this is either MP1 (iso11172_3) or MP2 AAC (iso13818_7)
                if(layer == 0) {
                    //this reserved value indicates "layer 4" which is not part of MP1 ... use AAC
                    parseAdtsHeader(m_fixedAdtsHeader + 2, m_objectType, m_samplingFrequency, m_channelConfiguration, m_frameLength);
                } else {
                    LOG_ERROR("MP1 audio is not supported");
                }
            } else {
                //this is either MP2 BC (iso13818_3) or MP4 (iso14996_3)
                if(layer == 0) {
                    //this reserved value indicates "layer 4" which is not part of MP2 BC ... use MP4
                    parseAdtsHeader(m_fixedAdtsHeader + 2, m_objectType, m_samplingFrequency, m_channelConfiguration, m_frameLength);
                } else {
                    LOG_ERROR("MP2 BC audio is not supported\n");
                }
            }
            //force the loop to exit next time around as a match has been made
            hasFoundAudioFrame = true;
        }
    }
    return hasFoundAudioFrame;
}

bool AudioFrameHeaderParser::extractFirstAacFrameLength(const iso13818_1::TS_PAYLOAD_PORTIONS &data, unsigned short &frameLength) {
    bool ok = parse(data);
    if(ok) {
        frameLength = m_frameLength;
    }
    return ok;
}

bool AudioFrameHeaderParser::extractNextAacFrame(iso13818_1::TS_PAYLOAD_PORTIONS &data, iso13818_1::TS_PAYLOAD_PORTIONS &nextFrame, unsigned short &frameLength) {
    //first check if the frame length is known (this is true in the first loop) and if
    //it isn't, work it out
    if(frameLength == 0) {
        extractFirstAacFrameLength(data, frameLength);
    }
    //at this stage, a non-zero frame length will have been found if there is data remaining
    if(frameLength != 0) {
//        LOG_LOW("Found audio frame with length: " + abr::porting::lexical_cast<abr::porting::string>(frameLength));
        //remove this number of bytes from data and put that data in nextFrame
        unsigned long bytesToSwap = frameLength;
        for(iso13818_1::TS_PAYLOAD_PORTIONS::iterator n = data.begin();n != data.end() && bytesToSwap > 0; ++n) {
            ABR_DATA_PARTICLE &portion = *n;
            if(portion._dataLength > bytesToSwap) {
                //insert an entry in nextFrame for these bytes
                ABR_DATA_PARTICLE copied(portion);
                copied._dataLength = bytesToSwap;//static_cast<unsigned char>(bytesToSwap);
                nextFrame.push_back(copied);
                //all of these bytes are in this portion so simply reduce the amount of data in this portion
                portion._data += bytesToSwap;
                portion._dataLength -= bytesToSwap;
                bytesToSwap = 0;
            } else if(portion._dataLength != 0) {
                //put the portion in nextFrame and then simply
                //leave a zero length portion in the collection (it will be less expensive than
                //removing the entry from the front of the vector).
                nextFrame.push_back(portion);
                bytesToSwap -= portion._dataLength;
                portion._dataLength = 0;
            } else {
                //MISRA compliance
            }
        }
    }
    return frameLength != 0;
}

unsigned char AudioFrameHeaderParser::getSamplingFrequencyIndex() const {
    return m_samplingFrequency;
}

unsigned char AudioFrameHeaderParser::getChannelConfiguration() const {
    return m_channelConfiguration;
}

unsigned char AudioFrameHeaderParser::getObjectType() const {
    // (add one as the Null type is not carried in ADTS)
    return static_cast<unsigned char>(m_objectType + 1);
}

} //namespace iso13818_1 // LCOV_EXCL_LINE

