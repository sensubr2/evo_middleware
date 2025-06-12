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

namespace legacy_iso13818_1 {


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
                         DEPRECATED_ABR_STREAM_DETAIL*   stream,
                         bool &addStream) const {
    switch (mpeg_stream_type)
    {
        /* Audio stream types */
        case legacy_iso13818_1::MPEG_ST_MPEG_1_AUDIO:
        case legacy_iso13818_1::MPEG_ST_MPEG_2_AUDIO:
        case legacy_iso13818_1::MPEG_ST_MPEG_4_AUDIO:  //TODO: Confirm this codec
            stream->_type = DEPRECATED_ABR_STREAM_AUDIO;
            stream->_audioCodec = legacy_abr::codecs::CODEC_AUDIO_MPEG1_LAYER2 ;
            addStream = true;
            break;

        case legacy_iso13818_1::MPEG_ST_MPEG_2_AUDIO_AAC:
            stream->_type = DEPRECATED_ABR_STREAM_AUDIO;
            stream->_audioCodec = legacy_abr::codecs::CODEC_AUDIO_AAC_1 ;
            addStream = true;
            break;

        case legacy_iso13818_1::MPEG_ST_ATSC_A52_AC_3_AUDIO:
            stream->_type = DEPRECATED_ABR_STREAM_AUDIO;
            stream->_audioCodec = legacy_abr::codecs::CODEC_AUDIO_AC3_1 ;
            addStream = true;
            break;

        /* Video stream types */
        case legacy_iso13818_1::MPEG_ST_MPEG_1_VIDEO:
            stream->_type = DEPRECATED_ABR_STREAM_VIDEO;
            ::strncpy(stream->_videoCodec, legacy_abr::codecs::CODEC_VIDEO_MPEG1, legacy_abr::codecs::FOURCC_SIZE) ;
            addStream = true;
            break;

        case legacy_iso13818_1::MPEG_ST_MPEG_2_VIDEO:
        case legacy_iso13818_1::MPEG_ST_SCTE_54_MPEG_2_VIDEO:   //TODO: Confirm this codec
            stream->_type = DEPRECATED_ABR_STREAM_VIDEO;
            ::strncpy(stream->_videoCodec, legacy_abr::codecs::CODEC_VIDEO_H264, legacy_abr::codecs::FOURCC_SIZE) ;
            addStream = true;
            break;

        case legacy_iso13818_1::MPEG_ST_MPEG_4_VIDEO:
        case legacy_iso13818_1::MPEG_ST_MPEG_4_VIDEO_AVC:
            stream->_type = DEPRECATED_ABR_STREAM_VIDEO;
            ::strncpy(stream->_videoCodec, legacy_abr::codecs::CODEC_VIDEO_AVC1, legacy_abr::codecs::FOURCC_SIZE) ;
            addStream = true;
            break;

        /* Private Data - currently only used for AC3 data */
        case legacy_iso13818_1::MPEG_ST_STREAM_PRIVATE_DATA:
            *p_private_stream = true;
            break;

        default:
            /* Currently only A/V streams are handled - all others are skipped. */
            break;
    }
}


void PMT::parseEsDescriptors(unsigned char* current_pos,
                             int descriptor_length_to_read,
                             bool private_stream,
                             DEPRECATED_ABR_STREAM_DETAIL* stream,
                             bool &addStream) const {

    while (descriptor_length_to_read > 0){
        unsigned char tag = *current_pos++;
        unsigned char len = *current_pos++;

        switch (tag) {
            case legacy_iso13818_1::MPEG_DT_ISO_639_LANGUAGE:
                memcpy(stream->_lang, current_pos, 3);
                break;

            /* Private Data Descriptors */
            case etsi_dvb::DVB_DT_AC3_DVB_AUDIO_STREAM:
            case etsi_dvb::DVB_DT_EAC3_DVB_AUDIO_STREAM:
                if (private_stream == true) {
                stream->_type = DEPRECATED_ABR_STREAM_AUDIO;
                stream->_audioCodec = legacy_abr::codecs::CODEC_AUDIO_AC3_1 ;
                addStream = true;
                } else {
                    // Error message
                }
                break;

            default:
                /* Skip - not handling other descriptors for now */
                break;
        }
        current_pos += len;
        descriptor_length_to_read -= (len + 2); // Tag + Len value as well
    }
}


void PMT::parsePmt(legacy_abr::porting::vector<DEPRECATED_ABR_STREAM_DETAIL> & streamCollection) const {
    unsigned short size = 0;
    unsigned char* current_pos = getSectionData(size);
    unsigned short bytes_remaining ;

    // Remove any previous TS details
    streamCollection.clear();

    /* Parse Header */
    ts_pmt_hdr::Type pmt_header;
    bitstream::BitstreamParser<bitstream::BitstreamBuffer<const unsigned char*> > hdr_parser(bitstream::BitstreamBuffer<const unsigned char*>(current_pos, legacy_iso13818_1::MPEG_PMT_HDR_LEN_BYTES * BITS_IN_BYTE));
    hdr_parser.parseAll(pmt_header);

    current_pos     += legacy_iso13818_1::MPEG_PMT_HDR_LEN_BYTES;
    bytes_remaining = (pmt_header.get<ts_pmt_hdr::SECTION_LENGTH>().m_data.m_value
                       - legacy_iso13818_1::MPEG_PMT_HDR_LEN_BYTES_AFTER_LENGTH /* Have already parsed rest of header */
                       - legacy_iso13818_1::MPEG_PMT_CRC_LEN_BYTES /* length includes CRC */);

    /* Process Program Info : At present, just skip over */
    current_pos     += pmt_header.get<ts_pmt_hdr::PROGRAM_INFO_LENGTH>().m_data.m_value;
    bytes_remaining -= pmt_header.get<ts_pmt_hdr::PROGRAM_INFO_LENGTH>().m_data.m_value;

    /* Process ES info */
    while (bytes_remaining > 0)
    {
        DEPRECATED_ABR_STREAM_DETAIL stream = {};
        bool private_stream = false;
        bool addStream = false ;

        ts_pmt_es_info::Type es_info;
        bitstream::BitstreamParser<bitstream::BitstreamBuffer<const unsigned char*> > es_parser(bitstream::BitstreamBuffer<const unsigned char*>(current_pos, legacy_iso13818_1::MPEG_PMT_ES_HDR_LEN_BYTES * BITS_IN_BYTE));
        es_parser.parseAll(es_info);

        current_pos     += legacy_iso13818_1::MPEG_PMT_ES_HDR_LEN_BYTES;
        bytes_remaining -= legacy_iso13818_1::MPEG_PMT_ES_HDR_LEN_BYTES;

        stream._id = es_info.get<ts_pmt_es_info::ELEMENTARY_PID>().m_data.m_value;
        findStreamType(es_info.get<ts_pmt_es_info::STREAM_TYPE>().m_data.m_value, &private_stream, &stream, addStream);

        /* Parse ES Descriptors  */
        parseEsDescriptors(current_pos, es_info.get<ts_pmt_es_info::ES_INFO_LENGTH>().m_data.m_value, private_stream, &stream, addStream);

        /* and move along the pointer */
        current_pos += es_info.get<ts_pmt_es_info::ES_INFO_LENGTH>().m_data.m_value;
        bytes_remaining -= es_info.get<ts_pmt_es_info::ES_INFO_LENGTH>().m_data.m_value;

        if (addStream == true){
            // Add this stream to the overall list of streams
            streamCollection.push_back(stream);
        }
    }
}


}// iso13818_1
