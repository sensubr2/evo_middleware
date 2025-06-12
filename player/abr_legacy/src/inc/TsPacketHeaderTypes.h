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
#ifndef TSPACKETHEADERTYPES_H
#define TSPACKETHEADERTYPES_H

#include "BitstreamOverlayStorage.h"
#include "BitstreamStructures.h"

namespace legacy_iso13818_1 {

namespace ts_packet {
    
namespace adaptation_field {

namespace payload {

namespace pcr {

    enum Fields {
        PROGRAM_CLOCK_REFERENCE_BASE,
        RESERVED,
        PROGRAM_CLOCK_REFERENCE_EXTENSION
    };

    typedef bitstream::Field3<
        bitstream::OverlayStorage,
        Fields,
        bitstream::Uimsbf<33>, PROGRAM_CLOCK_REFERENCE_BASE,
        bitstream::Bslbf<6>, RESERVED,
        bitstream::Uimsbf<9>, PROGRAM_CLOCK_REFERENCE_EXTENSION
    > Type;

} // namespace pcr

namespace opcr {

    enum Fields {
        ORIGINAL_PROGRAM_CLOCK_REFERENCE_BASE,
        RESERVED,
        ORIGINAL_PROGRAM_CLOCK_REFERENCE_EXTENSION
    };

    typedef bitstream::Field3<
        bitstream::OverlayStorage,
        Fields,
        bitstream::Uimsbf<33>, ORIGINAL_PROGRAM_CLOCK_REFERENCE_BASE,
        bitstream::Bslbf<6>, RESERVED,
        bitstream::Uimsbf<9>, ORIGINAL_PROGRAM_CLOCK_REFERENCE_EXTENSION
    > Type;

} // namespace opcr

namespace splicing_point {

    enum Fields {
        SPLICE_COUNTDOWN
    };

    typedef bitstream::Field1<
        bitstream::OverlayStorage,
        Fields,
        bitstream::Uimsbf<8>, SPLICE_COUNTDOWN
    > Type;

} // namespace splicing_point

namespace transport_private_data {

    enum Fields {
        TRANSPORT_PRIVATE_DATA_LENGTH,
        PRIVATE_DATA_BYTES
    };

    typedef bitstream::Field2<
        bitstream::OverlayStorage,
        Fields,
        bitstream::Uimsbf<8>, TRANSPORT_PRIVATE_DATA_LENGTH,
        legacy_abr::porting::vector<bitstream::Bslbf<8> >, PRIVATE_DATA_BYTES
    > Type;

} // namespace tranport_private_data

namespace adaptation_field_extension {

namespace ltw {

    enum Fields {
        LTW_VALID_FLAG,
        LTW_OFFSET
    };

    typedef bitstream::Field2<
        bitstream::OverlayStorage,
        Fields,
        bitstream::Bslbf<1>, LTW_VALID_FLAG,
        bitstream::Uimsbf<15>, LTW_OFFSET
    > Type;

} // namespace ltw

namespace piecewise_rate {

    enum Fields {
        RESERVED,
        PIECEWISE_RATE
    };

    typedef bitstream::Field2<
        bitstream::OverlayStorage,
        Fields,
        bitstream::Bslbf<2>, RESERVED,
        bitstream::Uimsbf<22>, PIECEWISE_RATE
    > Type;

} // namespace piecewise_rate

namespace seamless_splice {

    enum Fields {
        SPLICE_TYPE,
        DTS_NEXT_AU_32_30,
        MARKER_BIT,
        DTS_NEXT_AU_29_15,
        MARKER_BIT_2,
        DTS_NEXT_AU_14_0,
        MARKET_BIT_3
    };

    typedef bitstream::Field7<
        bitstream::OverlayStorage,
        Fields,
        bitstream::Bslbf<4>, SPLICE_TYPE,
        bitstream::Bslbf<3>, DTS_NEXT_AU_32_30,
        bitstream::Bslbf<1>, MARKER_BIT,
        bitstream::Bslbf<15>, DTS_NEXT_AU_29_15,
        bitstream::Bslbf<1>, MARKER_BIT_2,
        bitstream::Bslbf<15>, DTS_NEXT_AU_14_0,
        bitstream::Bslbf<1>, MARKET_BIT_3
    > Type;

} // namespace seamless_splice

    enum Fields {
        ADAPTATION_FIELD_EXTENSION_LENGTH,
        LTW_FLAG,
        PIECEWISE_RATE_FLAG,
        SEAMLESS_SPLICE_FLAG,
        RESERVED,
        LTW,
        PIECEWISE_RATE,
        SEAMLESS_SPLICE,
        RESERVED_2
    };

    typedef bitstream::Field9<
        bitstream::OverlayStorage,
        Fields,
        bitstream::Uimsbf<8>, ADAPTATION_FIELD_EXTENSION_LENGTH,
        bitstream::Bslbf<1>, LTW_FLAG,
        bitstream::Bslbf<1>, PIECEWISE_RATE_FLAG,
        bitstream::Bslbf<1>, SEAMLESS_SPLICE_FLAG,
        bitstream::Bslbf<5>, RESERVED,
        bitstream::OptionalValue<ltw::Type>, LTW,
        bitstream::OptionalValue<piecewise_rate::Type>, PIECEWISE_RATE,
        bitstream::OptionalValue<seamless_splice::Type>, SEAMLESS_SPLICE,
        legacy_abr::porting::vector<bitstream::Bslbf<8> >, RESERVED_2
    > Type;

} // namespace adaptation_field_extension

    enum Fields {
        DISCONTINUITY_INDICATOR,
        RANDOM_ACCESS_INDICATOR,
        ELEMENTARY_STREAM_PRIORITY_INDICATOR,
        PCR_FLAG,
        OPCR_FLAG,
        SPLICING_POINT_FLAG,
        TRANSPORT_PRIVATE_DATA_FLAG,
        ADAPTATION_FIELD_EXTENSION_FLAG,
        PCR,
        OPCR,
        SPLICING_POINT,
        TRANSPORT_PRIVATE_DATA,
        ADAPTATION_FIELD_EXTENSION,
        STUFFING_BYTES
    };

    typedef bitstream::Field14<
        bitstream::OverlayStorage,
        Fields,
        bitstream::Bslbf<1>, DISCONTINUITY_INDICATOR,
        bitstream::Bslbf<1>, RANDOM_ACCESS_INDICATOR,
        bitstream::Bslbf<1>, ELEMENTARY_STREAM_PRIORITY_INDICATOR,
        bitstream::Bslbf<1>, PCR_FLAG,
        bitstream::Bslbf<1>, OPCR_FLAG,
        bitstream::Bslbf<1>, SPLICING_POINT_FLAG,
        bitstream::Bslbf<1>, TRANSPORT_PRIVATE_DATA_FLAG,
        bitstream::Bslbf<1>, ADAPTATION_FIELD_EXTENSION_FLAG,
        bitstream::OptionalValue<pcr::Type>, PCR,
        bitstream::OptionalValue<opcr::Type>, OPCR,
        bitstream::OptionalValue<splicing_point::Type>, SPLICING_POINT,
        bitstream::OptionalValue<transport_private_data::Type>, TRANSPORT_PRIVATE_DATA,
        bitstream::OptionalValue<adaptation_field_extension::Type>, ADAPTATION_FIELD_EXTENSION,
        legacy_abr::porting::vector<bitstream::Bslbf<1> >, STUFFING_BYTES
    > Type;

} // namespace payload

  enum Fields {
    ADAPTATION_FIELD_LENGTH,
    ADAPTATION_FIELD_PAYLOAD
  };

  typedef bitstream::Field2<
    bitstream::OverlayStorage,
    Fields,
    bitstream::Uimsbf<8>, ADAPTATION_FIELD_LENGTH,
    bitstream::OptionalValue<payload::Type>, ADAPTATION_FIELD_PAYLOAD
  > Type;

} // namespace adaptation_field


  enum Fields {
    SYNC_BYTE,
    TRANSPORT_ERROR_INDICATOR,
    PAYLOAD_UNIT_START_INDICATOR,
    TRANSPORT_PRIORITY,
    PID,
    TRANSPORT_SCRAMBLING_CONTROL,
    ADAPTATION_FIELD_CONTROL,
    CONTINUITY_COUNTER,
    ADAPTATION_FIELD
  };

  typedef bitstream::Field9<
    bitstream::OverlayStorage,
    Fields,
    bitstream::Bslbf<8>, SYNC_BYTE,
    bitstream::Bslbf<1>, TRANSPORT_ERROR_INDICATOR,
    bitstream::Bslbf<1>, PAYLOAD_UNIT_START_INDICATOR,
    bitstream::Bslbf<1>, TRANSPORT_PRIORITY,
    bitstream::Uimsbf<13>, PID,
    bitstream::Bslbf<2>, TRANSPORT_SCRAMBLING_CONTROL,
    bitstream::Bslbf<2>, ADAPTATION_FIELD_CONTROL,
    bitstream::Uimsbf<4>, CONTINUITY_COUNTER,
    bitstream::OptionalValue<adaptation_field::Type>, ADAPTATION_FIELD
  > Type;

} // namespace ts_packet

} // namespace iso13818_1

#endif
