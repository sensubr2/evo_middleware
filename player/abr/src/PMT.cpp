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
#include "PMT.h"
#include "BitstreamBuffer.h"
#include "BitstreamLocalStorage.h"
#include "BitstreamParser.h"
#include "BitstreamStructures.h"
#include "CodecNumbers.h"
#include "DvbNumbers.h"

namespace iso13818_1 {


PMT::PMT(unsigned char* const data)
    : TSPacket(data) {
}


PMT::~PMT() {
}

namespace ts_pmt_hdr {

    enum Fields {
        TABLE_ID,
        SECTION_SYNTAX_INDICATOR,
        FIXED_0,
        RESERVED_NO_1,
        SECTION_LENGTH,
        PROGRAM_NUMBER,
        RESERVED_NO_2,
        VERSION_NUMBER,
        CURRENT_NEXT_INDICATOR,
        SECTION_NUMBER,
        LAST_SECTION_NUMBER,
        RESERVED_NO_3,
        PCR_PID,
        RESERVED_NO_4,
        PROGRAM_INFO_LENGTH
    };

    typedef bitstream::Field15<
        bitstream::LocalStorage,
        Fields,
        bitstream::Uimsbf<8>, TABLE_ID,
        bitstream::Bslbf<1>, SECTION_SYNTAX_INDICATOR,
        bitstream::Bslbf<1>, FIXED_0,
        bitstream::Bslbf<2>, RESERVED_NO_1,
        bitstream::Uimsbf<12>, SECTION_LENGTH,
        bitstream::Uimsbf<16>, PROGRAM_NUMBER,
        bitstream::Bslbf<2>, RESERVED_NO_2,
        bitstream::Uimsbf<5>, VERSION_NUMBER,
        bitstream::Bslbf<1>, CURRENT_NEXT_INDICATOR,
        bitstream::Uimsbf<8>, SECTION_NUMBER,
        bitstream::Uimsbf<8>, LAST_SECTION_NUMBER,
        bitstream::Bslbf<3>, RESERVED_NO_3,
        bitstream::Uimsbf<13>, PCR_PID,
        bitstream::Bslbf<4>, RESERVED_NO_4,
        bitstream::Uimsbf<12>, PROGRAM_INFO_LENGTH
    > Type;

};

namespace ts_pmt_es_info {

    enum Fields {
        STREAM_TYPE,
        RESERVED_NO_1,
        ELEMENTARY_PID,
        RESERVED_NO_2,
        ES_INFO_LENGTH
    };

    typedef bitstream::Field5<
        bitstream::LocalStorage,
        Fields,
        bitstream::Uimsbf<8>, STREAM_TYPE,
        bitstream::Bslbf<3>, RESERVED_NO_1,
        bitstream::Uimsbf<13>, ELEMENTARY_PID,
        bitstream::Bslbf<4>, RESERVED_NO_2,
        bitstream::Uimsbf<12>, ES_INFO_LENGTH
    > Type;

};

void PMT::findStreamType(const unsigned char  mpeg_stream_type,
                         bool*                p_private_stream,
                         ABR_STREAM_DETAIL*   stream,
                         bool &addStream) const {
    switch (mpeg_stream_type)
    {
        /* Audio stream types */
        case iso13818_1::MPEG_ST_MPEG_1_AUDIO:
        case iso13818_1::MPEG_ST_MPEG_2_AUDIO:
        case iso13818_1::MPEG_ST_MPEG_4_AUDIO:  //FIXME: Confirm this codec
            stream->_type = ABR_STREAM_AUDIO;
            stream->_audioCodec = abr::codecs::CODEC_AUDIO_MPEG1_LAYER2 ;
            addStream = true;
            break;

        case iso13818_1::MPEG_ST_MPEG_2_AUDIO_AAC:
            stream->_type = ABR_STREAM_AUDIO;
            stream->_audioCodec = abr::codecs::CODEC_AUDIO_AAC_1 ;
            addStream = true;
            break;

        case iso13818_1::MPEG_ST_MPEG_EAC3_AUDIO:
        case iso13818_1::MPEG_ST_ATSC_A52_AC_3_AUDIO:
            stream->_type = ABR_STREAM_AUDIO;
            stream->_audioCodec = abr::codecs::CODEC_AUDIO_AC3_1 ;
            addStream = true;
            break;

        /* Video stream types */
        case iso13818_1::MPEG_ST_MPEG_1_VIDEO:
            stream->_type = ABR_STREAM_VIDEO;
            ::strncpy(stream->_videoCodec, abr::codecs::CODEC_VIDEO_MPEG1, abr::codecs::FOURCC_SIZE) ;
            addStream = true;
            break;

        case iso13818_1::MPEG_ST_MPEG_2_VIDEO:
        case iso13818_1::MPEG_ST_SCTE_54_MPEG_2_VIDEO:   //FIXME: Confirm this codec
            stream->_type = ABR_STREAM_VIDEO;
            ::strncpy(stream->_videoCodec, abr::codecs::CODEC_VIDEO_H264, abr::codecs::FOURCC_SIZE) ;
            addStream = true;
            break;

        case iso13818_1::MPEG_ST_MPEG_4_VIDEO:
        case iso13818_1::MPEG_ST_MPEG_4_VIDEO_AVC:
            stream->_type = ABR_STREAM_VIDEO;
            ::strncpy(stream->_videoCodec, abr::codecs::CODEC_VIDEO_AVC1, abr::codecs::FOURCC_SIZE) ;
            addStream = true;
            break;

        /* Private Data - currently only used for AC3 data */
        case iso13818_1::MPEG_ST_STREAM_PRIVATE_DATA:
            *p_private_stream = true;
            break;

        case iso13818_1::MPEG_ST_MPEG_VIDEO_HEVC:
            stream->_type = ABR_STREAM_VIDEO;
            ::strncpy(stream->_videoCodec, abr::codecs::CODEC_VIDEO_HEVC, abr::codecs::FOURCC_SIZE) ;
            addStream = true;
            break;

        /* Sample encrypted types */
        case iso13818_1::MPEG_ST_MPEG_4_VIDEO_AVC_SAMPLE_ENCRYPTION:
            stream->_type = ABR_STREAM_VIDEO;
            ::strncpy(stream->_videoCodec, abr::codecs::CODEC_VIDEO_H264, abr::codecs::FOURCC_SIZE) ;
            addStream = true;
            break;

        case iso13818_1::MPEG_ST_AUDIO_AAC_SAMPLE_ENCRYPTION:
            stream->_type = ABR_STREAM_AUDIO;
            stream->_audioCodec = abr::codecs::CODEC_AUDIO_AAC_1 ;
            addStream = true;
            break;

        case MPEG_ST_AUDIO_AC3_SAMPLE_ENCRYPTION:
            stream->_type = ABR_STREAM_AUDIO;
            stream->_audioCodec = abr::codecs::CODEC_AUDIO_AC3_1 ;
            addStream = true;
            break;

        case iso13818_1::MPEG_ST_AUDIO_AC3_ENHANCED_SAMPLE_ENCRYPTION:
            stream->_type = ABR_STREAM_AUDIO;
            stream->_audioCodec = abr::codecs::CODEC_AUDIO_AC3_1 ;
            addStream = true;
            break;

        default:
            /* Currently only A/V streams are handled - all others are skipped. */
            break;
    }
}

bool PMT::parseEsDescriptors(unsigned char* current_pos,
                             int descriptor_length_to_read,
                             bool private_stream,
                             ABR_STREAM_DETAIL* stream,
                             bool &addStream,
                             int& remainingPacketSize) const {

    while (descriptor_length_to_read >= 2) {
        if(remainingPacketSize < 2) {
            return false;
        }
        unsigned char tag = *current_pos++;
        unsigned char len = *current_pos++;
        remainingPacketSize -= 2;

        switch (tag) {
            case iso13818_1::MPEG_DT_ISO_639_LANGUAGE:
                if(remainingPacketSize < 3) {
                    return false;
                }
                memcpy(stream->_lang, current_pos, 3);
                break;

            /* Private Data Descriptors */
            case etsi_dvb::DVB_DT_AC3_DVB_AUDIO_STREAM:
            case etsi_dvb::DVB_DT_EAC3_DVB_AUDIO_STREAM:
                if (private_stream == true) {
                stream->_type = ABR_STREAM_AUDIO;
                stream->_audioCodec = abr::codecs::CODEC_AUDIO_AC3_1 ;
                addStream = true;
                } else {
                    // Error message
                }
                break;

            default:
                /* Skip - not handling other descriptors for now */
                break;
        }

        if(static_cast<int>(len) > descriptor_length_to_read || remainingPacketSize < len) {
            return false;
        }

        current_pos += len;
        remainingPacketSize -= len;
        descriptor_length_to_read -= (len + 2); // Tag + Len value as well
    }

    return true;
}


bool PMT::parsePmt(abr::porting::vector<ABR_STREAM_DETAIL> & streamCollection, const int sectionSize) const {
    unsigned short size = 0;
    unsigned char* current_pos = getSectionData(size);
    unsigned short bytes_remaining = 0;

    unsigned short packetPayload = 0;
    getPacketPayload(&packetPayload);
    int remainingPacketSize = packetPayload;

    // Remove any previous TS details
    streamCollection.clear();

    /* Parse Header */
    if(current_pos != NULL) {
        ts_pmt_hdr::Type pmt_header;
        bitstream::BitstreamParser<bitstream::BitstreamBuffer<const unsigned char*> > hdr_parser(bitstream::BitstreamBuffer<const unsigned char*>(current_pos, iso13818_1::MPEG_PMT_HDR_LEN_BYTES * BITS_IN_BYTE));
        hdr_parser.parseAll(pmt_header);

        if(remainingPacketSize < iso13818_1::MPEG_PMT_HDR_LEN_BYTES) {
            return false;
        }
        current_pos     += iso13818_1::MPEG_PMT_HDR_LEN_BYTES;
        remainingPacketSize -= iso13818_1::MPEG_PMT_HDR_LEN_BYTES;
        bytes_remaining = static_cast<unsigned short>(pmt_header.get<ts_pmt_hdr::SECTION_LENGTH>().m_data.m_value
                       - iso13818_1::MPEG_PMT_HDR_LEN_BYTES_AFTER_LENGTH /* Have already parsed rest of header */
                       - iso13818_1::MPEG_PMT_CRC_LEN_BYTES /* length includes CRC */);

        /* Process Program Info : At present, just skip over */
        if(remainingPacketSize < pmt_header.get<ts_pmt_hdr::PROGRAM_INFO_LENGTH>().m_data.m_value) {
            return false;
        }
        current_pos     += pmt_header.get<ts_pmt_hdr::PROGRAM_INFO_LENGTH>().m_data.m_value;
        remainingPacketSize -= pmt_header.get<ts_pmt_hdr::PROGRAM_INFO_LENGTH>().m_data.m_value;
        bytes_remaining = static_cast<unsigned short>(
            bytes_remaining - pmt_header.get<ts_pmt_hdr::PROGRAM_INFO_LENGTH>().m_data.m_value);
        if(bytes_remaining > sectionSize) {
            return false;
        }
    }
    /* Process ES info */
    while (bytes_remaining > 0)
    {
        ABR_STREAM_DETAIL stream = {};
        bool private_stream = false;
        bool addStream = false;

        ts_pmt_es_info::Type es_info;
        bitstream::BitstreamParser<bitstream::BitstreamBuffer<const unsigned char*> > es_parser(bitstream::BitstreamBuffer<const unsigned char*>(current_pos, iso13818_1::MPEG_PMT_ES_HDR_LEN_BYTES * BITS_IN_BYTE));
        es_parser.parseAll(es_info);

        if(remainingPacketSize < iso13818_1::MPEG_PMT_ES_HDR_LEN_BYTES) {
            return false;
        }
        current_pos     += iso13818_1::MPEG_PMT_ES_HDR_LEN_BYTES;
        remainingPacketSize -= iso13818_1::MPEG_PMT_ES_HDR_LEN_BYTES;
        bytes_remaining = static_cast<unsigned short>(
            bytes_remaining - iso13818_1::MPEG_PMT_ES_HDR_LEN_BYTES);

        if(es_info.get<ts_pmt_es_info::ES_INFO_LENGTH>().m_data.m_value <= bytes_remaining) {
            stream._id = es_info.get<ts_pmt_es_info::ELEMENTARY_PID>().m_data.m_value;
            findStreamType(es_info.get<ts_pmt_es_info::STREAM_TYPE>().m_data.m_value, &private_stream, &stream, addStream);

            /* Parse ES Descriptors  */
            if(!parseEsDescriptors(current_pos, es_info.get<ts_pmt_es_info::ES_INFO_LENGTH>().m_data.m_value, private_stream, &stream, addStream, remainingPacketSize)) {
                return false;
            }

            /* and move along the pointer */
            current_pos += es_info.get<ts_pmt_es_info::ES_INFO_LENGTH>().m_data.m_value;
            bytes_remaining = static_cast<unsigned short>(
                bytes_remaining - es_info.get<ts_pmt_es_info::ES_INFO_LENGTH>().m_data.m_value);

            if (addStream == true){
                // Add this stream to the overall list of streams
                streamCollection.push_back(stream);
            }
        } else {
            return false;
        }
    }

    return true;
}

uint32_t PMT::polyDiv (unsigned char bNextData, unsigned int ulRemainder) {
    unsigned int ulData = (unsigned int)(bNextData << 24); // data moved to most significant byte

    for (int nCount = 0; nCount < 8; nCount++) {
        if ((ulData ^ ulRemainder) & 0x80000000) { // If msb of (data XOR remainder) is true
            ulRemainder = (ulRemainder << 1) ^ 0x04C11DB7; // shift and subtract poly
        } else {
            ulRemainder <<= 1; // otherwise, transparent shift
        }

        ulData <<= 1; // move next bit of data
    }
    return ulRemainder;
}

uint32_t PMT::calculateCrc (const unsigned char *pbData, size_t nLength, const unsigned char *pbEnd, unsigned int ulCrc) {
    while (nLength && pbData < pbEnd) {
        ulCrc = polyDiv (*pbData, ulCrc);
        ++pbData;
        --nLength;
    }
    return ulCrc;
}

bool PMT::replaceSampleEncryptionStreamType() {
    unsigned short size = 0;
    unsigned char* sectionStart = getSectionData(size);
    unsigned char* current_pos = sectionStart;
    unsigned short bytes_remaining = 0;
    int remainingPacketSize = 0;
    getPacketPayload(reinterpret_cast<unsigned short*>(&remainingPacketSize));

    /* Parse Header */
    if(current_pos != NULL) {
        ts_pmt_hdr::Type pmt_header;
        bitstream::BitstreamParser<bitstream::BitstreamBuffer<const unsigned char*> > hdr_parser(bitstream::BitstreamBuffer<const unsigned char*>(current_pos, iso13818_1::MPEG_PMT_HDR_LEN_BYTES * BITS_IN_BYTE));
        hdr_parser.parseAll(pmt_header);

        if(remainingPacketSize < iso13818_1::MPEG_PMT_HDR_LEN_BYTES) {
            LOG_LOW("Could not replace the encryption type: starting parsing header and packet size is too small.");
            return false;
        }
        current_pos     += iso13818_1::MPEG_PMT_HDR_LEN_BYTES;
        remainingPacketSize -= iso13818_1::MPEG_PMT_HDR_LEN_BYTES;
        bytes_remaining = static_cast<unsigned short>(pmt_header.get<ts_pmt_hdr::SECTION_LENGTH>().m_data.m_value
                       - iso13818_1::MPEG_PMT_HDR_LEN_BYTES_AFTER_LENGTH /* Have already parsed rest of header */
                       - iso13818_1::MPEG_PMT_CRC_LEN_BYTES /* length includes CRC */);

        /* Process Program Info : At present, just skip over */
        if(remainingPacketSize < pmt_header.get<ts_pmt_hdr::PROGRAM_INFO_LENGTH>().m_data.m_value) {
            LOG_LOW("Could not replace the encryption type: processing program info and packet size is too small.");
            return false;
        }
        current_pos     += pmt_header.get<ts_pmt_hdr::PROGRAM_INFO_LENGTH>().m_data.m_value;
        remainingPacketSize -= pmt_header.get<ts_pmt_hdr::PROGRAM_INFO_LENGTH>().m_data.m_value;
        bytes_remaining = static_cast<unsigned short>(
            bytes_remaining - pmt_header.get<ts_pmt_hdr::PROGRAM_INFO_LENGTH>().m_data.m_value);
    }

    bool needToUpdateCrc = false;
    /* Process ES info */
    getPacketPayload(reinterpret_cast<unsigned short*>(&remainingPacketSize));
    while (bytes_remaining > 0) {
        ABR_STREAM_DETAIL stream = {};
        bool private_stream = false;
        bool addStream = false;

        ts_pmt_es_info::Type es_info;
        bitstream::BitstreamParser<bitstream::BitstreamBuffer<const unsigned char*> >
            es_parser(bitstream::BitstreamBuffer<const unsigned char*>(current_pos, iso13818_1::MPEG_PMT_ES_HDR_LEN_BYTES * BITS_IN_BYTE));
        es_parser.parseAll(es_info);

        stream._id = es_info.get<ts_pmt_es_info::ELEMENTARY_PID>().m_data.m_value;
        switch (es_info.get<ts_pmt_es_info::STREAM_TYPE>().m_data.m_value) {
            /* Audio stream types */
            case iso13818_1::MPEG_ST_MPEG_1_AUDIO:
            case iso13818_1::MPEG_ST_MPEG_2_AUDIO:
            case iso13818_1::MPEG_ST_MPEG_4_AUDIO:  //FIXME: Confirm this codec
            case iso13818_1::MPEG_ST_MPEG_2_AUDIO_AAC:
            case iso13818_1::MPEG_ST_ATSC_A52_AC_3_AUDIO:

            /* Video stream types */
            case iso13818_1::MPEG_ST_MPEG_1_VIDEO:
            case iso13818_1::MPEG_ST_MPEG_2_VIDEO:
            case iso13818_1::MPEG_ST_SCTE_54_MPEG_2_VIDEO:   //FIXME: Confirm this codec
            case iso13818_1::MPEG_ST_MPEG_4_VIDEO:
            case iso13818_1::MPEG_ST_MPEG_4_VIDEO_AVC:
            case iso13818_1::MPEG_ST_STREAM_PRIVATE_DATA:
            case iso13818_1::MPEG_ST_MPEG_VIDEO_HEVC:
                break;

            /* Sample encrypted types - stream type needs to be changed to pre-sample encrypted type to be recognised by VLC. */
            case iso13818_1::MPEG_ST_MPEG_4_VIDEO_AVC_SAMPLE_ENCRYPTION:
                *current_pos = MPEG_ST_MPEG_4_VIDEO_AVC;
                needToUpdateCrc = true;
                break;

            case iso13818_1::MPEG_ST_AUDIO_AAC_SAMPLE_ENCRYPTION:
                *current_pos = MPEG_ST_MPEG_2_AUDIO_AAC;
                needToUpdateCrc = true;
                break;

            case MPEG_ST_AUDIO_AC3_SAMPLE_ENCRYPTION:
                *current_pos = MPEG_ST_ATSC_A52_AC_3_AUDIO;
                needToUpdateCrc = true;
                break;

            case iso13818_1::MPEG_ST_AUDIO_AC3_ENHANCED_SAMPLE_ENCRYPTION:
                *current_pos = MPEG_ST_MPEG_EAC3_AUDIO;
                break;

            default:
                /* Currently only A/V streams are handled - all others are skipped. */
                break;
        }

        if(remainingPacketSize < iso13818_1::MPEG_PMT_ES_HDR_LEN_BYTES) {
            LOG_LOW("Could not replace the encryption type: packet size is too small after checking ts_pmt_es_info::STREAM_TYPE.");
            return false;
        }
        current_pos     += iso13818_1::MPEG_PMT_ES_HDR_LEN_BYTES;
        remainingPacketSize -= iso13818_1::MPEG_PMT_ES_HDR_LEN_BYTES;
        bytes_remaining = static_cast<unsigned short>(
            bytes_remaining - iso13818_1::MPEG_PMT_ES_HDR_LEN_BYTES);

        /* Parse ES Descriptors  */
        if(!parseEsDescriptors(current_pos, es_info.get<ts_pmt_es_info::ES_INFO_LENGTH>().m_data.m_value, private_stream, &stream, addStream, remainingPacketSize)) {
            LOG_LOW("Could not replace the encryption type: could not parse ES descriptors.");
            return false;
        }

        /* and move along the pointer */
        if(remainingPacketSize < es_info.get<ts_pmt_es_info::ES_INFO_LENGTH>().m_data.m_value) {
            LOG_LOW("Could not replace the encryption type: packet size is too small after parsing ES descriptors.");
            return false;
        }
        current_pos += es_info.get<ts_pmt_es_info::ES_INFO_LENGTH>().m_data.m_value;
        remainingPacketSize -= es_info.get<ts_pmt_es_info::ES_INFO_LENGTH>().m_data.m_value;
        bytes_remaining = static_cast<unsigned short>(
            bytes_remaining - es_info.get<ts_pmt_es_info::ES_INFO_LENGTH>().m_data.m_value);
    }

    if (needToUpdateCrc) {
        if(remainingPacketSize < 4) {
            LOG_LOW("Could not replace the encryption type: need to update CRC and packet size is too small.");
            return false;
        }
        uint32_t newCRC = calculateCrc(sectionStart, (current_pos - sectionStart), current_pos, -1);
        *current_pos     = static_cast<unsigned char>((newCRC >> 24) & 0xFF);
        *(current_pos+1) = static_cast<unsigned char>((newCRC >> 16) & 0xFF);
        *(current_pos+2) = static_cast<unsigned char>((newCRC >> 8) & 0xFF);
        *(current_pos+3) = static_cast<unsigned char>((newCRC >> 0) & 0xFF);
    }

    return true;
}

} // namespace iso13818_1 // LCOV_EXCL_LINE
