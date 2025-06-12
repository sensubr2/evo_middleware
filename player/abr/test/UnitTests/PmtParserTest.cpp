/*
 * Copyright (c) 2012: NDS Limited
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
#include "PmtParserTest.h"

#include "PMT.h"
#include "UsefulAssert.h"
#include "CodecNumbers.h"

//#define TEST_PMT_DEBUG
#ifdef TEST_PMT_DEBUG
#include <iostream>
#include <sstream>
#include <string>
#include <typeinfo>
#endif /* TEST_PMT_DEBUG */

namespace abr {

    /* Test data */
    static ABR_STREAM_DETAIL expected_results_single_audio_single_video[] =
    {
        {IGNORE_STREAM, 0x901, ABR_STREAM_VIDEO, 0u, {'M', 'P', 'G', '1'}, ""},
        {IGNORE_STREAM, 0x902, ABR_STREAM_AUDIO, abr::codecs::CODEC_AUDIO_MPEG1_LAYER2, "", "eng"}
    };

    /* Left this one with loads of follow-on info */
    static unsigned char pmt_packet_single_audio_single_video[] =
    {
        /* TS header */
        0x47, /* Sync byte */
        0x00, /* PID Hi, TS Priority, PES Start, ts_error */
        0x00, /* PID Lo */
        0x10, /* Cont Count, Adapation, scramble */

        /* PMT Data */
        0x02u,           /* table_id */                                              /* [0] */
        0xB1u, 0xDFu,     /* last 12 bits = section length */
        0x27u, 0xBAu,     /* transport stream id/program number */
        0xC9u,           /* 2bit reserved, 5bit = version num = , 1bit = curr/next */
        0x00u,           /* section number*/
        0x00u,           /* last section number*/
        0xE9u, 0x00u,     /* last 13 bits = PCR PID */
        0xF0u, 0x11u,     /* last 12 bits = prog info length */
            0x0Bu, 0x02u, 0x4Au, 0x1Fu,
            0x0Eu, 0x03u, 0xC3u, 0x17u, 0x46u,
            0x10u, 0x06u, 0xC2u, 0x00u, 0x09u, 0xC0u, 0x08u, 0x00u,

            /* ES 1 */
            0x01u,           /* stream type : MPEG-1 Video */                        /* [29] */
            0xE9u, 0x01u,     /* last 13 bits = elementary PID */
            0xF0u, 0x1Cu,     /* last 12 bits = ES info length */
                0x0Eu, 0x03u, 0xC0u, 0x4Fu, 0xF0u,
                0x02u, 0x03u, 0x1Au, 0x48u, 0x5Fu,
                0x06u, 0x01u, 0x04u,
                0x52u, 0x01u, 0x00u,
                0x5Fu, 0x04u, 0x4Fu, 0x54u, 0x56u, 0x00u,
                0xFEu, 0x04u, 0x56u, 0x49u, 0x44u, 0x00u,

            /* ES 2 */
            0x04u,           /* stream type : MPEG-2 Audio */                        /* [62] */
            0xE9u, 0x02u,     /* last 13 bits = elementary PID */
            0xF0u, 0x1Du,     /* last 12 bits = ES info length */
                0x0Eu, 0x03u, 0xC0u, 0x02u, 0x0Au,
                0x03u, 0x01u, 0x6Fu,
                0x0Au, 0x04u, 0x65u, 0x6Eu, 0x67u, 0x00u,
                0x5Fu, 0x04u, 0x4Fu, 0x54u, 0x56u, 0x00u,
                0xFEu, 0x04u, 0x41u, 0x55u, 0x44u, 0x00u,
                0x52u, 0x01u, 0x8Au,

            /* ES 3 */
            0x06u,           /* stream type : PES packets containing private data */ /* [96] */
            0xE9u, 0x03u,     /* last 13 bits = elementary PID */
            0xF0u, 0x0Fu,     /* last 12 bits = ES info length */
                0x0Eu, 0x03u, 0xC0u, 0x00u, 0xBCu,
                0x56u, 0x05u, 0x65u, 0x6Eu, 0x67u, 0x10u, 0x88u,
                0x52u, 0x01u, 0x40u,

            /* etc */
            0x06u,                                                                   /* [116] */
            0xE9u, 0x04u,
            0xF0u, 0x0Fu,
                0x0Eu, 0x03u, 0xC0u, 0x01u, 0x78u, 0x56u, 0x05u, 0x65u, 0x6Eu, 0x67u, 0x09u, 0x00u, 0x52u, 0x01u, 0x42u,

            0x05u,
            0xE9u, 0x80u,
            0xF0u, 0x17u,
                0x0Eu, 0x03u, 0xC0u, 0x3Au, 0xDFu, 0x0Fu, 0x04u, 0x4Fu, 0x54u, 0x56u, 0x00u, 0x90u, 0x01u, 0x90u, 0xFEu, 0x04u, 0x45u, 0x54u, 0x56u, 0x00u, 0x52u, 0x01u, 0x64u,

                                    0x05u, 0xE9u, 0x81u, 0xF0u, 0x17u, 0x0Eu, 0x03u, 0xC0u, 0x3Au, 0xDFu, 0x0Fu, 0x04u,
            0x4Fu, 0x54u, 0x56u, 0x00u, 0x90u, 0x01u, 0x90u, 0xFEu, 0x04u, 0x53u, 0x44u, 0x44u, 0x00u, 0x52u, 0x01u, 0x66u,
            0x05u, 0xE9u, 0x82u, 0xF0u, 0x14u, 0x0Eu, 0x03u, 0xC0u, 0x3Au, 0xDFu, 0x0Fu, 0x04u, 0x4Fu, 0x54u, 0x56u, 0x00u,
            0x90u, 0x01u, 0x90u, 0xFEu, 0x04u, 0x57u, 0x49u, 0x41u, 0x31u, 0x05u, 0xE9u, 0x83u, 0xF0u, 0x14u, 0x0Eu, 0x03u,
            0xC0u, 0x3Au, 0xDFu, 0x0Fu, 0x04u, 0x4Fu, 0x54u, 0x56u, 0x00u, 0x90u, 0x01u, 0x90u, 0xFEu, 0x04u, 0x57u, 0x49u,
            0x41u, 0x32u, 0x05u, 0xE9u, 0x84u, 0xF0u, 0x14u, 0x0Eu, 0x03u, 0xC0u, 0x3Au, 0xDFu, 0x0Fu, 0x04u, 0x4Fu, 0x54u,
            0x56u, 0x00u, 0x90u, 0x01u, 0x90u, 0xFEu, 0x04u, 0x57u, 0x49u, 0x41u, 0x33u, 0x05u, 0xE9u, 0x85u, 0xF0u, 0x14u,
            0x0Eu, 0x03u, 0xC0u, 0x3Au, 0xDFu, 0x0Fu, 0x04u, 0x4Fu, 0x54u, 0x56u, 0x00u, 0x90u, 0x01u, 0x90u, 0xFEu, 0x04u,
            0x57u, 0x54u, 0x56u, 0x43u, 0x05u, 0xE9u, 0x86u, 0xF0u, 0x14u, 0x0Eu, 0x03u, 0xC0u, 0x3Au, 0xDFu, 0x0Fu, 0x04u,
            0x4Fu, 0x54u, 0x56u, 0x00u, 0x90u, 0x01u, 0x90u, 0xFEu, 0x04u, 0x57u, 0x54u, 0x56u, 0x30u, 0x05u, 0xECu, 0x01u,
            0xF0u, 0x17u, 0x0Eu, 0x03u, 0xC0u, 0x3Au, 0xDFu, 0x0Fu, 0x04u, 0x4Fu, 0x54u, 0x56u, 0x00u, 0x90u, 0x01u, 0x90u,
            0xFEu, 0x04u, 0x54u, 0x58u, 0x54u, 0x00u, 0x52u, 0x01u, 0x3Au, 0x05u, 0xECu, 0x02u, 0xF0u, 0x17u, 0x0Eu, 0x03u,
            0xC0u, 0x3Au, 0xDFu, 0x0Fu, 0x04u, 0x4Fu, 0x54u, 0x56u, 0x00u, 0x90u, 0x01u, 0x90u, 0xFEu, 0x04u, 0x54u, 0x58u,
            0x54u, 0x01u, 0x52u, 0x01u, 0x3Bu, 0x05u, 0xECu, 0x03u, 0xF0u, 0x17u, 0x0Eu, 0x03u, 0xC0u, 0x3Au, 0xDFu, 0x0Fu,
            0x04u, 0x4Fu, 0x54u, 0x56u, 0x00u, 0x90u, 0x01u, 0x90u, 0xFEu, 0x04u, 0x54u, 0x58u, 0x54u, 0x02u, 0x52u, 0x01u,
            0x3Cu, 0x05u, 0xECu, 0x04u, 0xF0u, 0x17u, 0x0Eu, 0x03u, 0xC0u, 0x3Au, 0xDFu, 0x0Fu, 0x04u, 0x4Fu, 0x54u, 0x56u,
            0x00u, 0x90u, 0x01u, 0x90u, 0xFEu, 0x04u, 0x54u, 0x58u, 0x54u, 0x03u, 0x52u, 0x01u, 0x3Du, 0x05u, 0xE9u, 0x8Bu,
            0xF0u, 0x14u, 0x0Eu, 0x03u, 0xC0u, 0x3Au, 0xDFu, 0x0Fu, 0x04u, 0x4Fu, 0x54u, 0x56u, 0x00u, 0x90u, 0x01u, 0x90u,
            0xFEu, 0x04u, 0x49u, 0x53u, 0x4Du, 0x00u, 0x05u, 0xE4u, 0x04u, 0xF0u, 0x13u, 0x5Fu, 0x04u, 0x4Fu, 0x54u, 0x56u,
            0x00u, 0x90u, 0x01u, 0x9Du, 0xFEu, 0x04u, 0x54u, 0x47u, 0x54u, 0x00u, 0x66u, 0x02u, 0x01u, 0x07u,

            /* CRC */
            0x45u, 0x4Cu, 0x3Bu, 0xB8u
    };

    static ABR_STREAM_DETAIL expected_results_single_audio_multiple_video[] =
    { {IGNORE_STREAM, 0x901, ABR_STREAM_VIDEO, 0, {'H', '2', '6', '4'}, ""},
      {IGNORE_STREAM, 0x902, ABR_STREAM_AUDIO, abr::codecs::CODEC_AUDIO_MPEG1_LAYER2, "", "eng"},
      {IGNORE_STREAM, 0x904, ABR_STREAM_VIDEO, 0, {'H', '2', '6', '4'}, ""}
    };

    static unsigned char pmt_packet_single_audio_multiple_video[] =
    {
        /* TS header */
        0x47, /* Sync byte */
        0x00, /* PID Hi, TS Priority, PES Start, ts_error */
        0x00, /* PID Lo */
        0x10, /* Cont Count, Adapation, scramble */

        0x02u,           /* table_id */                                              /* [0] */
        0xB0u, 0x96u,     /* last 12 bits = section length */
        0x27u, 0xBAu,     /* transport stream id/program number */
        0xC9u,           /* 2bit reserved, 5bit = version num = , 1bit = curr/next */
        0x00u,           /* section number*/
        0x00u,           /* last section number*/
        0xE9u, 0x00u,     /* last 13 bits = PCR PID */
        0xF0u, 0x11u,     /* last 12 bits = prog info length */
            0x0Bu, 0x02u, 0x4Au, 0x1Fu,
            0x0Eu, 0x03u, 0xC3u, 0x17u, 0x46u,
            0x10u, 0x06u, 0xC2u, 0x00u, 0x09u, 0xC0u, 0x08u, 0x00u,

            /* ES 1 */
            0x02u,           /* stream type : MPEG-2 Video */                        /* [29] */
            0xE9u, 0x01u,     /* last 13 bits = elementary PID */
            0xF0u, 0x1Cu,     /* last 12 bits = ES info length */
                0x0Eu, 0x03u, 0xC0u, 0x4Fu, 0xF0u,
                0x02u, 0x03u, 0x1Au, 0x48u, 0x5Fu,
                0x06u, 0x01u, 0x04u,
                0x52u, 0x01u, 0x00u,
                0x5Fu, 0x04u, 0x4Fu, 0x54u, 0x56u, 0x00u,
                0xFEu, 0x04u, 0x56u, 0x49u, 0x44u, 0x00u,

            /* ES 2 */
            0x04u,           /* stream type : MPEG-2 Audio */                        /* [62] */
            0xE9u, 0x02u,     /* last 13 bits = elementary PID */
            0xF0u, 0x1Du,     /* last 12 bits = ES info length */
                0x0Eu, 0x03u, 0xC0u, 0x02u, 0x0Au,
                0x03u, 0x01u, 0x6Fu,
                0x0Au, 0x04u, 0x65u, 0x6Eu, 0x67u, 0x00u,
                0x5Fu, 0x04u, 0x4Fu, 0x54u, 0x56u, 0x00u,
                0xFEu, 0x04u, 0x41u, 0x55u, 0x44u, 0x00u,
                0x52u, 0x01u, 0x8Au,

            /* ES 3 */
            0x06u,           /* stream type : PES packets containing private data */ /* [96] */
            0xE9u, 0x03u,     /* last 13 bits = elementary PID */
            0xF0u, 0x0Fu,     /* last 12 bits = ES info length */
                0x0Eu, 0x03u, 0xC0u, 0x00u, 0xBCu,
                0x56u, 0x05u, 0x65u, 0x6Eu, 0x67u, 0x10u, 0x88u,
                0x52u, 0x01u, 0x40u,


            /* ES 4 */
            0x02u,           /* stream type : MPEG-2 Video */                        /* [116] */
            0xE9u, 0x04u,     /* last 13 bits = elementary PID */
            0xF0u, 0x1Cu,     /* last 12 bits = ES info length */
                0x0Eu, 0x03u, 0xC0u, 0x4Fu, 0xF0u,
                0x02u, 0x03u, 0x1Au, 0x48u, 0x5Fu,
                0x06u, 0x01u, 0x04u,
                0x52u, 0x01u, 0x00u,
                0x5Fu, 0x04u, 0x4Fu, 0x54u, 0x56u, 0x00u,
                0xFEu, 0x04u, 0x56u, 0x49u, 0x44u, 0x00u,

            /* CRC */
            0x45u, 0x4Cu, 0x3Bu, 0xB8u
    };

    static ABR_STREAM_DETAIL expected_results_multiple_audio_single_video[] =
    { {IGNORE_STREAM, 0x901, ABR_STREAM_VIDEO, 0, {'A', 'V', 'C', '1'}, ""},
      {IGNORE_STREAM, 0x902, ABR_STREAM_AUDIO, abr::codecs::CODEC_AUDIO_MPEG1_LAYER2, "", "eng"},
      {IGNORE_STREAM, 0x904, ABR_STREAM_AUDIO, abr::codecs::CODEC_AUDIO_MPEG1_LAYER2, "", "fre"}
    };

    static unsigned char pmt_packet_multiple_audio_single_video[] =
    {
        /* TS header */
        0x47, /* Sync byte */
        0x00, /* PID Hi, TS Priority, PES Start, ts_error */
        0x00, /* PID Lo */
        0x10, /* Cont Count, Adapation, scramble */

        0x02u,           /* table_id */                                              /* [0] */
        0xB0u, 0x97u,     /* last 12 bits = section length */
        0x27u, 0xBAu,     /* transport stream id/program number */
        0xC9u,           /* 2bit reserved, 5bit = version num = , 1bit = curr/next */
        0x00u,           /* section number*/
        0x00u,           /* last section number*/
        0xE9u, 0x00u,     /* last 13 bits = PCR PID */
        0xF0u, 0x11u,     /* last 12 bits = prog info length */
            0x0Bu, 0x02u, 0x4Au, 0x1Fu,
            0x0Eu, 0x03u, 0xC3u, 0x17u, 0x46u,
            0x10u, 0x06u, 0xC2u, 0x00u, 0x09u, 0xC0u, 0x08u, 0x00u,

            /* ES 1 */
            0x10u,           /* stream type : MPEG-4 Video */                        /* [29] */
            0xE9u, 0x01u,     /* last 13 bits = elementary PID */
            0xF0u, 0x1Cu,     /* last 12 bits = ES info length */
                0x0Eu, 0x03u, 0xC0u, 0x4Fu, 0xF0u,
                0x02u, 0x03u, 0x1Au, 0x48u, 0x5Fu,
                0x06u, 0x01u, 0x04u,
                0x52u, 0x01u, 0x00u,
                0x5Fu, 0x04u, 0x4Fu, 0x54u, 0x56u, 0x00u,
                0xFEu, 0x04u, 0x56u, 0x49u, 0x44u, 0x00u,

            /* ES 2 */
            0x04u,           /* stream type : MPEG-2 Audio */                        /* [62] */
            0xE9u, 0x02u,     /* last 13 bits = elementary PID */
            0xF0u, 0x1Du,     /* last 12 bits = ES info length */
                0x0Eu, 0x03u, 0xC0u, 0x02u, 0x0Au,
                0x03u, 0x01u, 0x6Fu,
                0x0Au, 0x04u, 0x65u, 0x6Eu, 0x67u, 0x00u,
                0x5Fu, 0x04u, 0x4Fu, 0x54u, 0x56u, 0x00u,
                0xFEu, 0x04u, 0x41u, 0x55u, 0x44u, 0x00u,
                0x52u, 0x01u, 0x8Au,

            /* ES 3 */
            0x06u,           /* stream type : PES packets containing private data */   /* [96] */
            0xE9u, 0x03u,     /* last 13 bits = elementary PID */
            0xF0u, 0x0Fu,     /* last 12 bits = ES info length */
                0x0Eu, 0x03u, 0xC0u, 0x00u, 0xBCu,
                0x56u, 0x05u, 0x65u, 0x6Eu, 0x67u, 0x10u, 0x88u,
                0x52u, 0x01u, 0x40u,


            /* ES 4 */
            0x04u,           /* stream type : MPEG-2 Audio */                        /* [116] */
            0xE9u, 0x04u,     /* last 13 bits = elementary PID */
            0xF0u, 0x1Du,     /* last 12 bits = ES info length */
                0x0Eu, 0x03u, 0xC0u, 0x02u, 0x0Au,
                0x03u, 0x01u, 0x6Fu,
                0x0Au, 0x04u, 0x66u, 0x72u, 0x65u, 0x00u,
                0x5Fu, 0x04u, 0x4Fu, 0x54u, 0x56u, 0x00u,
                0xFEu, 0x04u, 0x41u, 0x55u, 0x44u, 0x00u,
                0x52u, 0x01u, 0x8Au,

            /* CRC */
            0x45u, 0x4Cu, 0x3Bu, 0xB8u
    };

    static ABR_STREAM_DETAIL expected_results_multiple_audio_single_video_2[] =
    { {IGNORE_STREAM, 0x901, ABR_STREAM_VIDEO, 0, {'H', '2', '6', '4'}, ""},
      {IGNORE_STREAM, 0x902, ABR_STREAM_AUDIO, abr::codecs::CODEC_AUDIO_AC3_1, "", "eng"},
      {IGNORE_STREAM, 0x904, ABR_STREAM_AUDIO, abr::codecs::CODEC_AUDIO_AC3_1, "", "fre"}
    };

    static unsigned char pmt_packet_multiple_audio_single_video_2[] =
    {
        /* TS header */
        0x47, /* Sync byte */
        0x00, /* PID Hi, TS Priority, PES Start, ts_error */
        0x00, /* PID Lo */
        0x10, /* Cont Count, Adapation, scramble */

        0x02u,           /* table_id */                                              /* [0] */
        0xB0u, 0x97u,     /* last 12 bits = section length */
        0x27u, 0xBAu,     /* transport stream id/program number */
        0xC9u,           /* 2bit reserved, 5bit = version num = , 1bit = curr/next */
        0x00u,           /* section number*/
        0x00u,           /* last section number*/
        0xE9u, 0x00u,     /* last 13 bits = PCR PID */
        0xF0u, 0x11u,     /* last 12 bits = prog info length */
            0x0Bu, 0x02u, 0x4Au, 0x1Fu,
            0x0Eu, 0x03u, 0xC3u, 0x17u, 0x46u,
            0x10u, 0x06u, 0xC2u, 0x00u, 0x09u, 0xC0u, 0x08u, 0x00u,

            /* ES 1 */
            0xDBu,            /* stream type : H.264 */
            0xE9u, 0x01u,     /* last 13 bits = elementary PID */
            0xF0u, 0x1Cu,     /* last 12 bits = ES info length */
                0x0Eu, 0x03u, 0xC0u, 0x4Fu, 0xF0u,
                0x02u, 0x03u, 0x1Au, 0x48u, 0x5Fu,
                0x06u, 0x01u, 0x04u,
                0x52u, 0x01u, 0x00u,
                0x5Fu, 0x04u, 0x4Fu, 0x54u, 0x56u, 0x00u,
                0xFEu, 0x04u, 0x56u, 0x49u, 0x44u, 0x00u,

            /* ES 2 */
            0xC2u,            /* stream type : AC3 enhanced Audio */
            0xE9u, 0x02u,     /* last 13 bits = elementary PID */
            0xF0u, 0x1Du,     /* last 12 bits = ES info length */
                0x0Eu, 0x03u, 0xC0u, 0x02u, 0x0Au,
                0x03u, 0x01u, 0x6Fu,
                0x0Au, 0x04u, 0x65u, 0x6Eu, 0x67u, 0x00u,
                0x5Fu, 0x04u, 0x4Fu, 0x54u, 0x56u, 0x00u,
                0xFEu, 0x04u, 0x41u, 0x55u, 0x44u, 0x00u,
                0x52u, 0x01u, 0x8Au,

            /* ES 3 */
            0x06u,           /* stream type : PES packets containing private data */   /* [96] */
            0xE9u, 0x03u,     /* last 13 bits = elementary PID */
            0xF0u, 0x0Fu,     /* last 12 bits = ES info length */
                0x0Eu, 0x03u, 0xC0u, 0x00u, 0xBCu,
                0x56u, 0x05u, 0x65u, 0x6Eu, 0x67u, 0x10u, 0x88u,
                0x52u, 0x01u, 0x40u,

            /* ES 4 */
            0xC1u,            /* stream type : AC3 Audio */
            0xE9u, 0x04u,     /* last 13 bits = elementary PID */
            0xF0u, 0x1Du,     /* last 12 bits = ES info length */
                0x0Eu, 0x03u, 0xC0u, 0x02u, 0x0Au,
                0x03u, 0x01u, 0x6Fu,
                0x0Au, 0x04u, 0x66u, 0x72u, 0x65u, 0x00u,
                0x5Fu, 0x04u, 0x4Fu, 0x54u, 0x56u, 0x00u,
                0xFEu, 0x04u, 0x41u, 0x55u, 0x44u, 0x00u,
                0x52u, 0x01u, 0x8Au,

            /* CRC */
            0x45u, 0x4Cu, 0x3Bu, 0xB8u
    };


    static ABR_STREAM_DETAIL expected_results_aac_audio_single_video[] =
    { {IGNORE_STREAM, 0x901, ABR_STREAM_VIDEO, 0, {'H', '2', '6', '4'}, ""},
      {IGNORE_STREAM, 0x902, ABR_STREAM_AUDIO, abr::codecs::CODEC_AUDIO_AC3_1, "", "fre"}
    };


    static unsigned char pmt_packet_aac_audio_single_video[] =
    {
        /* TS header */
        0x47, /* Sync byte */
        0x00, /* PID Hi, TS Priority, PES Start, ts_error */
        0x00, /* PID Lo */
        0x10, /* Cont Count, Adapation, scramble */

        0x02u,           /* table_id */                                              /* [0] */
        0xB0u, 0x59u,     /* last 12 bits = section length */
        0x27u, 0xBAu,     /* transport stream id/program number */
        0xC9u,           /* 2bit reserved, 5bit = version num = , 1bit = curr/next */
        0x00u,           /* section number*/
        0x00u,           /* last section number*/
        0xE9u, 0x00u,     /* last 13 bits = PCR PID */
        0xF0u, 0x11u,     /* last 12 bits = prog info length */
            0x0Bu, 0x02u, 0x4Au, 0x1Fu,
            0x0Eu, 0x03u, 0xC3u, 0x17u, 0x46u,
            0x10u, 0x06u, 0xC2u, 0x00u, 0x09u, 0xC0u, 0x08u, 0x00u,

            /* ES 1 */
            0x02u,           /* stream type : MPEG-2 Video */                        /* [29] */
            0xE9u, 0x01u,     /* last 13 bits = elementary PID */
            0xF0u, 0x1Cu,     /* last 12 bits = ES info length */
                0x0Eu, 0x03u, 0xC0u, 0x4Fu, 0xF0u,
                0x02u, 0x03u, 0x1Au, 0x48u, 0x5Fu,
                0x06u, 0x01u, 0x04u,
                0x52u, 0x01u, 0x00u,
                0x5Fu, 0x04u, 0x4Fu, 0x54u, 0x56u, 0x00u,
                0xFEu, 0x04u, 0x56u, 0x49u, 0x44u, 0x00u,

            /* ES 2 */
            0x81u,           /* stream type : AAC Audio */                         /* [62] */
            0xE9u, 0x02u,     /* last 13 bits = elementary PID */
            0xF0u, 0x15u,     /* last 12 bits = ES info length */
                0x0Eu, 0x03u, 0xC0u, 0x00u, 0xBCu,
                0x0Au, 0x04u, 0x66u, 0x72u, 0x65u, 0x00u,
                0x56u, 0x05u, 0x65u, 0x6Eu, 0x67u, 0x10u, 0x88u,
                0x52u, 0x01u, 0x40u,

            /* CRC */
            0x45u, 0x4Cu, 0x3Bu, 0xB8u
    };

    static ABR_STREAM_DETAIL expected_results_aac_audio_single_video_2[] =
    {
        {IGNORE_STREAM, 0x901, ABR_STREAM_VIDEO, 0u, {'H', 'E', 'V', 'C'}, ""},
        {IGNORE_STREAM, 0x902, ABR_STREAM_AUDIO, abr::codecs::CODEC_AUDIO_AAC_1, "", "fre"}
    };

    static unsigned char pmt_packet_aac_audio_single_video_2[] =
    {
        /* TS header */
        0x47, /* Sync byte */
        0x00, /* PID Hi, TS Priority, PES Start, ts_error */
        0x00, /* PID Lo */
        0x10, /* Cont Count, Adapation, scramble */

        0x02u,           /* table_id */                                              /* [0] */
        0xB0u, 0x59u,     /* last 12 bits = section length */
        0x27u, 0xBAu,     /* transport stream id/program number */
        0xC9u,           /* 2bit reserved, 5bit = version num = , 1bit = curr/next */
        0x00u,           /* section number*/
        0x00u,           /* last section number*/
        0xE9u, 0x00u,     /* last 13 bits = PCR PID */
        0xF0u, 0x11u,     /* last 12 bits = prog info length */
            0x0Bu, 0x02u, 0x4Au, 0x1Fu,
            0x0Eu, 0x03u, 0xC3u, 0x17u, 0x46u,
            0x10u, 0x06u, 0xC2u, 0x00u, 0x09u, 0xC0u, 0x08u, 0x00u,

            /* ES 1 */
            0x24u,            /* HEVC video stream / ITU-T Rec. H.265 | ISO/IEC 23008-2 */
            0xE9u, 0x01u,     /* last 13 bits = elementary PID */
            0xF0u, 0x1Cu,     /* last 12 bits = ES info length */
                0x0Eu, 0x03u, 0xC0u, 0x4Fu, 0xF0u,
                0x02u, 0x03u, 0x1Au, 0x48u, 0x5Fu,
                0x06u, 0x01u, 0x04u,
                0x52u, 0x01u, 0x00u,
                0x5Fu, 0x04u, 0x4Fu, 0x54u, 0x56u, 0x00u,
                0xFEu, 0x04u, 0x56u, 0x49u, 0x44u, 0x00u,

            /* ES 2 */
            0xCFu,            /* stream type : AAC Audio */
            0xE9u, 0x02u,     /* last 13 bits = elementary PID */
            0xF0u, 0x15u,     /* last 12 bits = ES info length */
                0x0Eu, 0x03u, 0xC0u, 0x00u, 0xBCu,
                0x0Au, 0x04u, 0x66u, 0x72u, 0x65u, 0x00u,
                0x56u, 0x05u, 0x65u, 0x6Eu, 0x67u, 0x10u, 0x88u,
                0x52u, 0x01u, 0x40u,

            /* CRC */
            0x45u, 0x4Cu, 0x3Bu, 0xB8u
    };

    static unsigned char pmt_packet_no_audio_no_video[] =
    {
        /* TS header */
        0x47, /* Sync byte */
        0x00, /* PID Hi, TS Priority, PES Start, ts_error */
        0x00, /* PID Lo */
        0x10, /* Cont Count, Adapation, scramble */

        0x02u,           /* table_id */                                              /* [0] */
        0xB0u, 0x32u,     /* last 12 bits = section length */
        0x27u, 0xBAu,     /* transport stream id/program number */
        0xC9u,           /* 2bit reserved, 5bit = version num = , 1bit = curr/next */
        0x00u,           /* section number*/
        0x00u,           /* last section number*/
        0xE9u, 0x00u,     /* last 13 bits = PCR PID */
        0xF0u, 0x11u,     /* last 12 bits = prog info length */
            0x0Bu, 0x02u, 0x4Au, 0x1Fu,
            0x0Eu, 0x03u, 0xC3u, 0x17u, 0x46u,
            0x10u, 0x06u, 0xC2u, 0x00u, 0x09u, 0xC0u, 0x08u, 0x00u,

            /* ES 1 */
            0x06u,           /* stream type : PES packets containing private data */ /* [29] */
            0xE9u, 0x03u,     /* last 13 bits = elementary PID */
            0xF0u, 0x0Fu,     /* last 12 bits = ES info length */
                0x0Eu, 0x03u, 0xC0u, 0x00u, 0xBCu,
                0x56u, 0x05u, 0x65u, 0x6Eu, 0x67u, 0x10u, 0x88u,
                0x52u, 0x01u, 0x40u,

            /* CRC */
            0x45u, 0x4Cu, 0x3Bu, 0xB8u
    };

    static ABR_STREAM_DETAIL expected_results_private_audio_single_video[] =
    { {IGNORE_STREAM, 0x901, ABR_STREAM_VIDEO, 0, {'H', '2', '6', '4'}, ""},
      {IGNORE_STREAM, 0x902, ABR_STREAM_AUDIO, abr::codecs::CODEC_AUDIO_AC3_1, "", "eng"}
    };

    unsigned char pmt_packet_private_audio_single_video[] =
    {
        /* TS header */
        0x47, /* Sync byte */
        0x00, /* PID Hi, TS Priority, PES Start, ts_error */
        0x00, /* PID Lo */
        0x10, /* Cont Count, Adapation, scramble */

        0x02u,           /* table_id */                                              /* [0] */
        0xB0u, 0x5Bu,     /* last 12 bits = section length */
        0x27u, 0xBAu,     /* transport stream id/program number */
        0xC9u,           /* 2bit reserved, 5bit = version num = , 1bit = curr/next */
        0x00u,           /* section number*/
        0x00u,           /* last section number*/
        0xE9u, 0x00u,     /* last 13 bits = PCR PID */
        0xF0u, 0x11u,     /* last 12 bits = prog info length */
            0x0Bu, 0x02u, 0x4Au, 0x1Fu,
            0x0Eu, 0x03u, 0xC3u, 0x17u, 0x46u,
            0x10u, 0x06u, 0xC2u, 0x00u, 0x09u, 0xC0u, 0x08u, 0x00u,

            /* ES 1 */
            0x02u,           /* stream type : MPEG-2 Video */                        /* [29] */
            0xE9u, 0x01u,     /* last 13 bits = elementary PID */
            0xF0u, 0x1Cu,     /* last 12 bits = ES info length */
                0x0Eu, 0x03u, 0xC0u, 0x4Fu, 0xF0u,
                0x02u, 0x03u, 0x1Au, 0x48u, 0x5Fu,
                0x06u, 0x01u, 0x04u,
                0x52u, 0x01u, 0x00u,
                0x5Fu, 0x04u, 0x4Fu, 0x54u, 0x56u, 0x00u,
                0xFEu, 0x04u, 0x56u, 0x49u, 0x44u, 0x00u,

            /* ES 2 */
            0x06u,           /* stream type : PES packets containing private data */ /* [62] */
            0xE9u, 0x02u,     /* last 13 bits = elementary PID */
            0xF0u, 0x17u,     /* last 12 bits = ES info length */
                0x0Eu, 0x03u, 0xC0u, 0x00u, 0xBCu,
                0x0Au, 0x04u, 0x65u, 0x6Eu, 0x67u, 0x00u,
                0x6Au, 0x00u, /* NOT using this data, so setting to 0 - not sure what a valid content would be */
                0x56u, 0x05u, 0x65u, 0x6Eu, 0x67u, 0x10u, 0x88u,
                0x52u, 0x01u, 0x40u,

            /* CRC */
            0x45u, 0x4Cu, 0x3Bu, 0xB8u
    };

    static unsigned char pmt_sample_enc[] =
    {
        /* TS header */
        0x47, /* Sync byte */
        0x40, /* PID Hi, TS Priority, PES Start, ts_error */
        0x10, /* PID Lo */
        0x10, /* Cont Count, Adapation, scramble */

        0x00u,           /* table offset*/
        0x02u,           /* table_id */                                              /* [0] */
        0xB0u, 0x3Eu,     /* last 12 bits = section length */
        0x00u, 0x01u,     /* transport stream id/program number */
        0xC3u,           /* 2bit reserved, 5bit = version num = , 1bit = curr/next */
        0x00u,           /* section number*/
        0x00u,           /* last section number*/
        0xE1u, 0xE1u,     /* last 13 bits = PCR PID */
        0xF0u, 0x00u,     /* last 12 bits = prog info length 17*/

                          /* ES 1 */
                          0xDBu,           /* stream type : MPEG-2 Video */                        
                          0xE1u, 0xE1u,     /* last 13 bits = elementary PID */
                          0xF0u, 0x06u,     /* last 12 bits = ES info length */
                          0x0Fu, 0x04u, 0x7Au, 0x61u, 0x76u, 0x63u,


                          /*28 ES 2 */
                          0xCFu,           /* stream type : MPEG-2 Audio */                        
                          0xE1u, 0xE2u,     /* last 13 bits = elementary PID */
                          0xF0u, 0x21u,     /* last 12 bits = ES info length */
                          0x0Fu, 0x04u, 0x61u, 0x61u, 0x63u, 0x64u,
                          0x05u, 0x13u, 0x61u, 0x70u, 0x61u, 0x64u,
                          0x7Au, 0x61u, 0x63u, 0x70u, 0x00u, 0x00u,
                          0x01u, 0x07u, 0x14u, 0x10u, 0x56u, 0xE5u,
                          0xADu, 0x48u, 0x80u, 0x0Au, 0x04u, 0x65u,
                          0x6Eu, 0x67u, 0x00u,

                          /*66 CRC */
                          0x85u, 0x0Fu, 0x8Bu, 0xB2u
    };



TEST_F(PmtParserTest, testNoAudioVideo){
    const iso13818_1::PMT pmt(reinterpret_cast<unsigned char*>(&pmt_packet_no_audio_no_video[0]));

    pmt.parsePmt(m_streamCollection, sizeof(pmt_packet_no_audio_no_video));

    EXPECT_EQ(static_cast<size_t>(0), m_streamCollection.size());

}


TEST_F(PmtParserTest, testSingleAudioVideo){
    const iso13818_1::PMT pmt(reinterpret_cast<unsigned char*>(&pmt_packet_single_audio_single_video[0]));

    pmt.parsePmt(m_streamCollection, sizeof(pmt_packet_single_audio_single_video));

    {
        SCOPED_TRACE("testSingleAudioVideo");
        checkExpectedStreams(m_streamCollection,
                                 &expected_results_single_audio_single_video[0],
                                 sizeof(expected_results_single_audio_single_video) / sizeof(ABR_STREAM_DETAIL));
    }
}


TEST_F(PmtParserTest, testSingleAudioMultipleVideo){
    const iso13818_1::PMT pmt(reinterpret_cast<unsigned char*>(&pmt_packet_single_audio_multiple_video[0]));

    pmt.parsePmt(m_streamCollection, sizeof(pmt_packet_single_audio_multiple_video));

    {
        SCOPED_TRACE("testSingleAudioMultipleVideo");
        checkExpectedStreams(m_streamCollection,
                                 &expected_results_single_audio_multiple_video[0],
                                 sizeof(expected_results_single_audio_multiple_video) / sizeof(ABR_STREAM_DETAIL));
    }
}


TEST_F(PmtParserTest, testMultipleAudioSingleVideo){
    const iso13818_1::PMT pmt(reinterpret_cast<unsigned char*>(&pmt_packet_multiple_audio_single_video[0]));

    pmt.parsePmt(m_streamCollection, sizeof(pmt_packet_multiple_audio_single_video));

    {
        SCOPED_TRACE("testSingleAudioMultipleVideo");
        checkExpectedStreams(m_streamCollection,
                                 &expected_results_multiple_audio_single_video[0],
                                 sizeof(expected_results_multiple_audio_single_video) / sizeof(ABR_STREAM_DETAIL));
    }
}

TEST_F(PmtParserTest, testMultipleAudioSingleVideo2){
    const iso13818_1::PMT pmt(reinterpret_cast<unsigned char*>(&pmt_packet_multiple_audio_single_video_2[0]));

    pmt.parsePmt(m_streamCollection, sizeof(pmt_packet_multiple_audio_single_video_2));

    {
        SCOPED_TRACE("testSingleAudioMultipleVideo2");
        checkExpectedStreams(m_streamCollection,
                                 &expected_results_multiple_audio_single_video_2[0],
                                 sizeof(expected_results_multiple_audio_single_video_2) / sizeof(ABR_STREAM_DETAIL));
    }
}


TEST_F(PmtParserTest, testAacAudioSingleVideo){
    const iso13818_1::PMT pmt(reinterpret_cast<unsigned char*>(&pmt_packet_aac_audio_single_video[0]));

    pmt.parsePmt(m_streamCollection, sizeof(pmt_packet_aac_audio_single_video));

    {
        SCOPED_TRACE("testSingleAudioMultipleVideo");
        checkExpectedStreams(m_streamCollection,
                                 &expected_results_aac_audio_single_video[0],
                                 sizeof(expected_results_aac_audio_single_video) / sizeof(ABR_STREAM_DETAIL));
    }
}

TEST_F(PmtParserTest, testAacAudioSingleVideo2){
    const iso13818_1::PMT pmt(reinterpret_cast<unsigned char*>(&pmt_packet_aac_audio_single_video_2[0]));

    pmt.parsePmt(m_streamCollection, sizeof(pmt_packet_aac_audio_single_video_2));

    {
        SCOPED_TRACE("testSingleAudioMultipleVideo2");
        checkExpectedStreams(m_streamCollection,
                                 &expected_results_aac_audio_single_video_2[0],
                                 sizeof(expected_results_aac_audio_single_video_2) / sizeof(ABR_STREAM_DETAIL));
    }
}


TEST_F(PmtParserTest, testPrivateAudioSingleVideo){
    const iso13818_1::PMT pmt(reinterpret_cast<unsigned char*>(&pmt_packet_private_audio_single_video[0]));

    pmt.parsePmt(m_streamCollection, sizeof(pmt_packet_private_audio_single_video));

    {
        SCOPED_TRACE("testPrivateAudioSingleVideo");
        checkExpectedStreams(m_streamCollection,
                                 &expected_results_private_audio_single_video[0],
                                 sizeof(expected_results_private_audio_single_video) / sizeof(ABR_STREAM_DETAIL));
    }
}

TEST_F(PmtParserTest, postSampleEncChanges) {
    iso13818_1::PMT pmt(reinterpret_cast<unsigned char*>(&pmt_sample_enc[0]));

    pmt.parsePmt(m_streamCollection, sizeof(pmt_sample_enc));
    unsigned short size = 0;
    unsigned char *start = pmt.getSectionData(size);
    uint32_t originalCRC = pmt.calculateCrc(start, 61, start + 61);


    EXPECT_EQ(0x850F8B82u, originalCRC);
    EXPECT_TRUE(pmt.replaceSampleEncryptionStreamType());

    uint32_t newCRC = pmt.calculateCrc(start, 61, start + 61);

    EXPECT_TRUE(newCRC != originalCRC);
    // Check the CRC in orginal location now has the new value
    EXPECT_EQ(0x4d, pmt_sample_enc[66]);
    EXPECT_EQ(0xe1, pmt_sample_enc[67]);
    EXPECT_EQ(0x05, pmt_sample_enc[68]);
    EXPECT_EQ(0x62, pmt_sample_enc[69]);



}


void PmtParserTest::checkExpectedStreams(abr::porting::vector<ABR_STREAM_DETAIL> & m_streamCollection,
                                         ABR_STREAM_DETAIL* expected_results,
                                         int expected_size) const {
#ifdef TEST_PMT_DEBUG
    LOG_MESSAGE("ES Count = " + abr::porting::lexical_cast<abr::porting::string> (m_streamCollection.size()) );
    for (unsigned int i = 0; i < m_streamCollection.size(); i++){
         LOG_MESSAGE("ES["                  +  abr::porting::lexical_cast<abr::porting::string> (i) + "]" );
         LOG_MESSAGE("\t _iselected = "     + (m_streamCollection[i]._isSelected == IGNORE_STREAM? "IGNORE_STREAM":"USE_STREAM" ));
         LOG_MESSAGE("\t _id = 0x"          + formatSegmentNumber<porting::string> (m_streamCollection[i]._id) );
         LOG_MESSAGE("\t _type = "          + (m_streamCollection[i]._type == ABR_STREAM_AUDIO ? "AUDIO":"VIDEO"));
         LOG_MESSAGE("\t _audioCodec = 0x"  + formatSegmentNumber<porting::string> (m_streamCollection[i]._audioCodec) );
         LOG_MESSAGE("\t _videoCodec = "    + (m_streamCollection[i]._videoCodec));
         LOG_MESSAGE("\t _lang = "          + (m_streamCollection[i]._lang) );
    }
#endif

    /* First check expected size */
    EXPECT_EQ(static_cast<size_t>(expected_size), m_streamCollection.size());

    /* Now the individual elements */
    for (unsigned int i = 0; i < m_streamCollection.size(); i++){
        EXPECT_EQ(expected_results[i]._isSelected, m_streamCollection[i]._isSelected);
        EXPECT_EQ(expected_results[i]._id, m_streamCollection[i]._id        );
        EXPECT_EQ(expected_results[i]._type, m_streamCollection[i]._type      );
        EXPECT_EQ(expected_results[i]._audioCodec, m_streamCollection[i]._audioCodec);
        EXPECT_EQ(0, ::strncmp(m_streamCollection[i]._videoCodec, expected_results[i]._videoCodec, abr::codecs::FOURCC_SIZE));
        EXPECT_STREQ(m_streamCollection[i]._lang, expected_results[i]._lang);
    }
}

}
