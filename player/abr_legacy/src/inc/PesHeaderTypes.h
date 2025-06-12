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
#ifndef PESHEADERTYPES_H
#define PESHEADERTYPES_H

#include "BitstreamOverlayStorage.h"
#include "BitstreamStructures.h"
#include "PortableObjects.h"

namespace legacy_iso13818_1 {

namespace pes {

namespace stream_id_group_1 {

    namespace pts_dts_10 {

        enum Fields {
            BIN_VALUE_0010,
            PTS_32_30,
            MARKER_BIT,
            PTS_29_15,
            MARKER_BIT_2,
            PTS_14_0,
            MARKER_BIT_3
        };

        typedef bitstream::Field7<
            bitstream::OverlayStorage,
            Fields,
            bitstream::Bslbf<4>, BIN_VALUE_0010,
            bitstream::Bslbf<3>, PTS_32_30,
            bitstream::Bslbf<1>, MARKER_BIT,
            bitstream::Bslbf<15>, PTS_29_15,
            bitstream::Bslbf<1>, MARKER_BIT_2,
            bitstream::Bslbf<15>, PTS_14_0,
            bitstream::Bslbf<1>, MARKER_BIT_3
        > Type;

    } // namespace pts_dts_10

    namespace pts_dts_11 {

        enum Fields {
            BIN_VALUE_0011,
            PTS_32_30,
            MARKER_BIT,
            PTS_29_15,
            MARKER_BIT_2,
            PTS_14_0,
            MARKER_BIT_3,
            BIN_VALUE_0001,
            DTS_32_30,
            MARKER_BIT_4,
            DTS_29_15,
            MARKER_BIT_5,
            DTS_14_0,
            MARKER_BIT_6
        };

        typedef bitstream::Field14<
            bitstream::OverlayStorage,
            Fields,
            bitstream::Bslbf<4>, BIN_VALUE_0011,
            bitstream::Bslbf<3>, PTS_32_30,
            bitstream::Bslbf<1>, MARKER_BIT,
            bitstream::Bslbf<15>, PTS_29_15,
            bitstream::Bslbf<1>, MARKER_BIT_2,
            bitstream::Bslbf<15>, PTS_14_0,
            bitstream::Bslbf<1>, MARKER_BIT_3,
            bitstream::Bslbf<4>, BIN_VALUE_0001,
            bitstream::Bslbf<3>, DTS_32_30,
            bitstream::Bslbf<1>, MARKER_BIT_4,
            bitstream::Bslbf<15>, DTS_29_15,
            bitstream::Bslbf<1>, MARKER_BIT_5,
            bitstream::Bslbf<15>, DTS_14_0,
            bitstream::Bslbf<1>, MARKER_BIT_6
        > Type;

    } // namespace pts_dts_11

    namespace escr {

        enum Fields {
            RESERVED,
            ESCR_BASE_32_30,
            MARKER_BIT,
            ESCR_BASE_29_15,
            MARKER_BIT_2,
            ESCR_BASE_14_0,
            MARKER_BIT_3,
            ESCR_EXTENSION,
            MARKER_BIT_4
        };

        typedef bitstream::Field9<
            bitstream::OverlayStorage,
            Fields,
            bitstream::Bslbf<2>, RESERVED,
            bitstream::Bslbf<3>, ESCR_BASE_32_30,
            bitstream::Bslbf<1>, MARKER_BIT,
            bitstream::Bslbf<15>, ESCR_BASE_29_15,
            bitstream::Bslbf<1>, MARKER_BIT_2,
            bitstream::Bslbf<15>, ESCR_BASE_14_0,
            bitstream::Bslbf<1>, MARKER_BIT_3,
            bitstream::Uimsbf<9>, ESCR_EXTENSION,
            bitstream::Bslbf<1>, MARKER_BIT_4
        > Type;

    } // namespace escr

    namespace es_rate {

        enum Fields {
            MARKER_BIT,
            ES_RATE,
            MARKER_BIT_2
        };

        typedef bitstream::Field3<
            bitstream::OverlayStorage,
            Fields,
            bitstream::Bslbf<1>, MARKER_BIT,
            bitstream::Uimsbf<22>, ES_RATE,
            bitstream::Bslbf<1>, MARKER_BIT_2
        > Type;

    } // namespace es_rate

    namespace dsm_trick_mode {

        namespace trick_mode_control_fast_forward {

            enum Fields {
                FIELD_ID,
                INTRA_SLICE_REFRESH,
                FREQUENCY_TRUNCATION
            };

            typedef bitstream::Field3<
                bitstream::OverlayStorage,
                Fields,
                bitstream::Bslbf<2>, FIELD_ID,
                bitstream::Bslbf<1>, INTRA_SLICE_REFRESH,
                bitstream::Bslbf<2>, FREQUENCY_TRUNCATION
            > Type;

        } // namespace trick_mode_control_fast_forward

        namespace trick_mode_control_slow_motion {

            enum Fields {
                REP_CNTRL
            };

            typedef bitstream::Field1<
                bitstream::OverlayStorage,
                Fields,
                bitstream::Uimsbf<5>, REP_CNTRL
            > Type;

        } // namespace trick_mode_control_slow_motion

        namespace trick_mode_control_freeze_frame {

            enum Fields {
                FIELD_ID,
                RESERVED
            };

            typedef bitstream::Field2<
                bitstream::OverlayStorage,
                Fields,
                bitstream::Uimsbf<2>, FIELD_ID,
                bitstream::Bslbf<3>, RESERVED
            > Type;

        } // namespace trick_mode_control_freeze_frame

        namespace trick_mode_control_fast_reverse {

            enum Fields {
                FIELD_ID,
                INTRA_SLICE_REFRESH,
                FREQUENCY_TRUNCATION
            };

            typedef bitstream::Field3<
                bitstream::OverlayStorage,
                Fields,
                bitstream::Bslbf<2>, FIELD_ID,
                bitstream::Bslbf<1>, INTRA_SLICE_REFRESH,
                bitstream::Bslbf<2>, FREQUENCY_TRUNCATION
            > Type;

        } // namespace trick_mode_control_fast_reverse

        namespace trick_mode_control_slow_reverse {

            enum Fields {
                REP_CNTRL
            };

            typedef bitstream::Field1<
                bitstream::OverlayStorage,
                Fields,
                bitstream::Uimsbf<5>, REP_CNTRL
            > Type;

        } // namespace trick_mode_control_slow_reverse

        enum Fields {
            TRICK_MODE_CONTROL,
            TRICK_MODE_CONTROL_GROUP_FAST_FORWARD,
            TRICK_MODE_CONTROL_GROUP_SLOW_MOTION,
            TRICK_MODE_CONTROL_GROUP_FREEZE_FRAME,
            TRICK_MODE_CONTROL_GROUP_FAST_REVERSE,
            TRICK_MODE_CONTROL_GROUP_SLOW_REVERSE,
            RESERVED
        };

        typedef bitstream::Field7<
            bitstream::OverlayStorage,
            Fields,
            bitstream::Uimsbf<3>, TRICK_MODE_CONTROL,
            bitstream::OptionalValue<trick_mode_control_fast_forward::Type>, TRICK_MODE_CONTROL_GROUP_FAST_FORWARD,
            bitstream::OptionalValue<trick_mode_control_slow_motion::Type>, TRICK_MODE_CONTROL_GROUP_SLOW_MOTION,
            bitstream::OptionalValue<trick_mode_control_freeze_frame::Type>, TRICK_MODE_CONTROL_GROUP_FREEZE_FRAME,
            bitstream::OptionalValue<trick_mode_control_fast_reverse::Type>, TRICK_MODE_CONTROL_GROUP_FAST_REVERSE,
            bitstream::OptionalValue<trick_mode_control_slow_reverse::Type>, TRICK_MODE_CONTROL_GROUP_SLOW_REVERSE,
            bitstream::Bslbf<5>, RESERVED
        > Type;

    } // namespace dsm_trick_mode

    namespace additional_copy_info {

        enum Fields {
            MARKER_BIT,
            ADDITIONAL_COPY_INFO,
        };

        typedef bitstream::Field2<
            bitstream::OverlayStorage,
            Fields,
            bitstream::Bslbf<1>, MARKER_BIT,
            bitstream::Bslbf<7>, ADDITIONAL_COPY_INFO
        > Type;

    } // namespace additional_copy_info

    namespace pes_crc {

        enum Fields {
            PREVIOUS_PES_PACKET_CRC
        };

        typedef bitstream::Field1<
            bitstream::OverlayStorage,
            Fields,
            bitstream::Bslbf<16>, PREVIOUS_PES_PACKET_CRC
        > Type;

    } // namespace pes_crc_flag

    namespace pes_extension {

        namespace pack_header {
            enum Fields { TODO };
            // @TODO
            typedef bitstream::Field1<
                bitstream::OverlayStorage,
                Fields,
                bitstream::Uimsbf<8>, TODO
            > Type;
        } // namespace pack_header

        namespace pes_private_data {
            enum Fields {
                PES_PRIVATE_DATA
            };

            typedef bitstream::Field1<
                bitstream::OverlayStorage,
                Fields,
                bitstream::Bslbf<128>, PES_PRIVATE_DATA
            > Type;

        } // namespace pes_private_data

        namespace pack_header_field {

            enum Fields {
                PACK_FIELD_LENGTH,
                PACK_HEADER
            };

            typedef bitstream::Field2<
                bitstream::OverlayStorage,
                Fields,
                bitstream::Uimsbf<8>, PACK_FIELD_LENGTH,
                pack_header::Type, PACK_HEADER
            > Type;

        } // namespace pack_header_field

        namespace program_packet_sequence_counter {

            enum Fields {
                MARKER_BIT,
                PROGRAM_PACKET_SEQUENCE_COUNTER,
                MARKER_BIT_2,
                MPEG1_MPEG2_IDENTIFIER,
                ORIGINAL_STUFF_LENGTH
            };

            typedef bitstream::Field5<
                bitstream::OverlayStorage,
                Fields,
                bitstream::Bslbf<1>, MARKER_BIT,
                bitstream::Uimsbf<7>, PROGRAM_PACKET_SEQUENCE_COUNTER,
                bitstream::Bslbf<1>, MARKER_BIT_2,
                bitstream::Bslbf<1>, MPEG1_MPEG2_IDENTIFIER,
                bitstream::Uimsbf<6>, ORIGINAL_STUFF_LENGTH                
            > Type;

        } // namespace program_packet_sequence_counter

        namespace p_std_buffer {

            enum Fields {
                BIN_VALUE_01,
                P_STD_BUFFER_SCALE,
                P_STD_BUFFER_SIZE
            };

            typedef bitstream::Field3<
                bitstream::OverlayStorage,
                Fields,
                bitstream::Bslbf<2>, BIN_VALUE_01,
                bitstream::Bslbf<1>, P_STD_BUFFER_SCALE,
                bitstream::Bslbf<13>, P_STD_BUFFER_SIZE
            > Type;

        } // namespace p_std_buffer

        namespace pes_extension_2 {

            namespace stream_id_extension {

                enum Fields {
                    STREAM_ID_EXTENSION,
                    RESERVED
                };

                typedef bitstream::Field2<
                    bitstream::OverlayStorage,
                    Fields,
                    bitstream::Uimsbf<7>, STREAM_ID_EXTENSION,
                    legacy_abr::porting::vector<bitstream::Bslbf<8> >, RESERVED
                > Type;

            } // namespace stream_id_extension

            enum Fields {
                MARKER_BIT,
                PES_EXTENSION_FIELD_LENGTH,
                STREAM_ID_EXTENSION_FLAG,
                STREAM_ID_EXTENSION
            };

            typedef bitstream::Field4<
                bitstream::OverlayStorage,
                Fields,
                bitstream::Bslbf<1>, MARKER_BIT,
                bitstream::Uimsbf<7>, PES_EXTENSION_FIELD_LENGTH,
                bitstream::Bslbf<1>, STREAM_ID_EXTENSION_FLAG,
                bitstream::OptionalValue<stream_id_extension::Type>, STREAM_ID_EXTENSION
            > Type;

        } // namespace pes_extension_2

        enum Fields {
            PES_PRIVATE_DATA_FLAG,
            PACK_HEADER_FIELD_FLAG,
            PROGRAM_PACKET_SEQUENCE_COUNTER_FLAG,
            P_STD_BUFFER_FLAG,
            RESERVED,
            PES_EXTENSION_FLAG_2,
            PES_PRIVATE_DATA,
            PACK_HEADER_FIELD,
            PROGRAM_PACKET_SEQUENCE_COUNTER,
            P_STD_BUFFER,
            PES_EXTENSION_2
        };

        typedef bitstream::Field11<
            bitstream::OverlayStorage,
            Fields,
            bitstream::Bslbf<1>, PES_PRIVATE_DATA_FLAG,
            bitstream::Bslbf<1>, PACK_HEADER_FIELD_FLAG,
            bitstream::Bslbf<1>, PROGRAM_PACKET_SEQUENCE_COUNTER_FLAG,
            bitstream::Bslbf<1>, P_STD_BUFFER_FLAG,
            bitstream::Bslbf<3>, RESERVED,
            bitstream::Bslbf<1>, PES_EXTENSION_FLAG_2,
            bitstream::OptionalValue<pes_private_data::Type>, PES_PRIVATE_DATA,
            bitstream::OptionalValue<pack_header_field::Type>, PACK_HEADER_FIELD,
            bitstream::OptionalValue<program_packet_sequence_counter::Type>, PROGRAM_PACKET_SEQUENCE_COUNTER,
            bitstream::OptionalValue<p_std_buffer::Type>, P_STD_BUFFER,
            bitstream::OptionalValue<pes_extension_2::Type>, PES_EXTENSION_2
            
        > Type;

    } // namespace pes_extension

    enum Fields {
        BIN_VALUE_10,
        PES_SCRAMBLING_CONTROL,
        PES_PRIORITY,
        DATA_ALIGNMENT_INDICATOR,
        COPYRIGHT,
        ORIGINAL_OR_COPY,
        PTS_DTS_FLAGS,
        ESCR_FLAG,
        ES_RATE_FLAG,
        DSM_TRICK_MODE_FLAG,
        ADDITION_COPY_INFO_FLAG,
        PES_CRC_FLAG,
        PES_EXTENSION_FLAG,
        PES_HEADER_LENGTH,
        PTS_DTS_10,
        PTS_DTS_11,
        ESCR,
        ES_RATE,
        DSM_TRICK_MODE,
        ADDITIONAL_COPY_INFO,
        PES_CRC,
        PES_EXTENSION,
        STUFFING_BYTES,
        PES_PACKET_DATA_BYTES
    };

    typedef bitstream::Field24<
        bitstream::OverlayStorage,
        Fields,
        bitstream::Bslbf<2>, BIN_VALUE_10,
        bitstream::Bslbf<2>, PES_SCRAMBLING_CONTROL,
        bitstream::Bslbf<1>, PES_PRIORITY,
        bitstream::Bslbf<1>, DATA_ALIGNMENT_INDICATOR,
        bitstream::Bslbf<1>, COPYRIGHT,
        bitstream::Bslbf<1>, ORIGINAL_OR_COPY,
        bitstream::Bslbf<2>, PTS_DTS_FLAGS,
        bitstream::Bslbf<1>, ESCR_FLAG,
        bitstream::Bslbf<1>, ES_RATE_FLAG,
        bitstream::Bslbf<1>, DSM_TRICK_MODE_FLAG,
        bitstream::Bslbf<1>, ADDITION_COPY_INFO_FLAG,
        bitstream::Bslbf<1>, PES_CRC_FLAG,
        bitstream::Bslbf<1>, PES_EXTENSION_FLAG,
        bitstream::Uimsbf<8>, PES_HEADER_LENGTH,
        bitstream::OptionalValue<pts_dts_10::Type>, PTS_DTS_10,
        bitstream::OptionalValue<pts_dts_11::Type>, PTS_DTS_11,
        bitstream::OptionalValue<escr::Type>, ESCR,
        bitstream::OptionalValue<es_rate::Type>, ES_RATE,
        bitstream::OptionalValue<dsm_trick_mode::Type>, DSM_TRICK_MODE,
        bitstream::OptionalValue<additional_copy_info::Type>, ADDITIONAL_COPY_INFO,
        bitstream::OptionalValue<pes_crc::Type>, PES_CRC,
        bitstream::OptionalValue<pes_extension::Type>, PES_EXTENSION,
        legacy_abr::porting::vector<bitstream::Bslbf<8> >, STUFFING_BYTES,
        legacy_abr::porting::vector<bitstream::Bslbf<8> >, PES_PACKET_DATA_BYTES
    > Type;

} // namespace stream_id_group_1

namespace stream_id_group_2 {

    enum Fields {
        PES_PACKET_DATA_BYTES,
    };

    typedef bitstream::Field1<
        bitstream::OverlayStorage,
        Fields,
        legacy_abr::porting::vector<bitstream::Bslbf<8> >, PES_PACKET_DATA_BYTES
    > Type;

} // namespace stream_id_group_2

namespace stream_id_group_3 {

    enum Fields {
        PADDING_BYTES
    };

    typedef bitstream::Field1<
        bitstream::OverlayStorage,
        Fields,
        legacy_abr::porting::vector<bitstream::Bslbf<8> >, PADDING_BYTES
    > Type;

} // namespace stream_id_group_3

    enum Fields {
        PACKET_START_CODE_PREFIX,
        STREAM_ID,
        PES_PACKET_LENGTH,
        STREAM_ID_GROUP_1,
        STREAM_ID_GROUP_2,
        STREAM_ID_PADDING
    };

    typedef bitstream::Field6<
        bitstream::OverlayStorage,
        Fields,
        bitstream::Bslbf<24>, PACKET_START_CODE_PREFIX,
        bitstream::Uimsbf<8>, STREAM_ID,
        bitstream::Uimsbf<16>, PES_PACKET_LENGTH,
        bitstream::OptionalValue<stream_id_group_1::Type>, STREAM_ID_GROUP_1,
        bitstream::OptionalValue<stream_id_group_2::Type>, STREAM_ID_GROUP_2,
        bitstream::OptionalValue<stream_id_group_3::Type>, STREAM_ID_PADDING
    > Type;

} // namespace pes

} // namespace iso13818_1

#endif
