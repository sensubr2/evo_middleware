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
#ifndef BPFSTRUCTURES_H
#define BPFSTRUCTURES_H

#include "ABR_legacy.h"
#include "BitstreamLocalStorage.h"
#include "BitstreamParser.h"
#include "BitstreamOptionalValue.h"
#include "BitstreamStructures.h"
#include "BitstreamTypes.h"

namespace legacy_abr {

namespace global_metadata {

namespace sub_channel_data {

    enum Fields {
        SUB_CHANNEL_ENTRY_LENGTH,
        RESERVED,
        SUB_CHANNEL_LOCATION_LENGTH,
        SUB_CHANNEL_LOCATION_UTF8_CHAR,
        SUB_CHANNEL_BITRATE,
        HORIZONTAL_RESOLUTION,
        VERTICAL_RESOLUTION
    };

    typedef bitstream::Field7<
        bitstream::LocalStorage,
        Fields,
        bitstream::Uimsbf<16>, SUB_CHANNEL_ENTRY_LENGTH,
        bitstream::Bslbf<4>, RESERVED,
        bitstream::Uimsbf<12>, SUB_CHANNEL_LOCATION_LENGTH,
        porting::vector<bitstream::LocalStorage<bitstream::Uimsbf<8> > >, SUB_CHANNEL_LOCATION_UTF8_CHAR,
        bitstream::Uimsbf<32>, SUB_CHANNEL_BITRATE,
        bitstream::Uimsbf<16>, HORIZONTAL_RESOLUTION,
        bitstream::Uimsbf<16>, VERTICAL_RESOLUTION
    > Type;

        
} // namespace sub_channel_data

    enum Fields {
        FIRST_CHUNK_NUMBER,
        LAST_CHUNK_NUMBER,
        RESERVED,
        SUB_CHANNEL_STRUCTURE,
        DURATION,
        FRAME_COUNT,
        PRE_ROLL,
        IN_POINT,
        POST_ROLL,
        OUT_POINT,
        SUB_CHANNEL_LOOP_LENGTH,
        SUB_CHANNEL_DATA
    };

    typedef bitstream::Field12<
        bitstream::LocalStorage,
        Fields,
        bitstream::Uimsbf<32>, FIRST_CHUNK_NUMBER,
        bitstream::Uimsbf<32>, LAST_CHUNK_NUMBER,
        bitstream::Uimsbf<27>, RESERVED,
        bitstream::Uimsbf<5>, SUB_CHANNEL_STRUCTURE,
        bitstream::Uimsbf<32>, DURATION,
        bitstream::Uimsbf<32>, FRAME_COUNT,
        bitstream::Uimsbf<32>, PRE_ROLL,
        bitstream::Uimsbf<32>, IN_POINT,
        bitstream::Uimsbf<32>, POST_ROLL,
        bitstream::Uimsbf<32>, OUT_POINT,
        bitstream::Uimsbf<32>, SUB_CHANNEL_LOOP_LENGTH,
        porting::vector<sub_channel_data::Type>, SUB_CHANNEL_DATA
    > Type;

} // namespace global_metadata

namespace chunk_metadata {

namespace entry_flags {

    enum Fields {
        MORE_BYTES,
        PSI,
        DISCONTINUITY,
        PTS,
        XECM,
        RESERVED
    };

    typedef bitstream::Field6<
        bitstream::LocalStorage,
        Fields,
        bitstream::Bslbf<1>, MORE_BYTES,
        bitstream::Bslbf<1>, PSI,
        bitstream::Bslbf<1>, DISCONTINUITY,
        bitstream::Bslbf<1>, PTS,
        bitstream::Bslbf<1>, XECM,
        bitstream::Bslbf<3>, RESERVED
    > Type;

} // namespace entry_flags

namespace psi_data {

    enum Fields {
        DATA_LENGTH,
        SECTION_DATA
    };

    typedef bitstream::Field2<
        bitstream::LocalStorage,
        Fields,
        bitstream::Uimsbf<16>, DATA_LENGTH,
        porting::vector<bitstream::LocalStorage<bitstream::Uimsbf<8> >  >, SECTION_DATA
    > Type;

} // namespace psi_data

namespace discontinuity_data {

    enum Fields {
        ABSOLUTE_VIDEO_PTS_VALUE
    };

    typedef bitstream::Field1<
        bitstream::LocalStorage,
        Fields,
        bitstream::Uimsbf<40>, ABSOLUTE_VIDEO_PTS_VALUE
    > Type;

} // namespace discontinuity_data

namespace pts_data { 

    enum Fields {
        VIDEO_PTS_DELTA
    };

    typedef bitstream::Field1<
        bitstream::LocalStorage,
        Fields,
        bitstream::Uimsbf<32>, VIDEO_PTS_DELTA
    > Type;

} // namespace pts_data

namespace xecm_data {

namespace xecm_data_entry {

    enum Fields {
        ECM_PID,
        XECM_DATA_LENGTH,
        XECM_DATA
    };

    typedef bitstream::Field3<
        bitstream::LocalStorage,
        Fields,
        bitstream::Uimsbf<16>, ECM_PID,
        bitstream::Uimsbf<8>, XECM_DATA_LENGTH,
        porting::vector<bitstream::LocalStorage<bitstream::Uimsbf<8> > >, XECM_DATA
    > Type;

}

    enum Fields {
        DATA_LENGTH,
        XECM_DATA_ENTRIES 
    };

    typedef bitstream::Field2<
        bitstream::LocalStorage,
        Fields,
        bitstream::Uimsbf<16>, DATA_LENGTH,
        porting::vector<xecm_data_entry::Type>, XECM_DATA_ENTRIES
    > Type;

} // namespace xecm_data

    enum Fields {
        TIMESTAMP,
        ENTRY_FLAGS,
        ENTRY_DATA_LENGTH,
        PSI_DATA,
        DISCONTINUITY_DATA,
        PTS_DATA,
        XECM_DATA
    };

    typedef bitstream::Field7<
        bitstream::LocalStorage,
        Fields,
        bitstream::Uimsbf<32>, TIMESTAMP,
        porting::vector<entry_flags::Type>, ENTRY_FLAGS,
        bitstream::Uimsbf<24>, ENTRY_DATA_LENGTH,
        bitstream::OptionalValue<psi_data::Type>, PSI_DATA,
        bitstream::OptionalValue<discontinuity_data::Type>, DISCONTINUITY_DATA,
        bitstream::OptionalValue<pts_data::Type>, PTS_DATA,
        bitstream::OptionalValue<xecm_data::Type>, XECM_DATA
    > Type;

} // namespace chunk_metadata

namespace binary_pointer_file {

    enum Fields {
        VERSION,
        METADATA_LENGTH,
        GLOBAL_METADATA,
        INDEX_LENGTH,
        CHUNK_METADATA
    };

    typedef bitstream::Field5<
        bitstream::LocalStorage,
        Fields,
        bitstream::Uimsbf<8>, VERSION,
        bitstream::Uimsbf<32>, METADATA_LENGTH,
        global_metadata::Type, GLOBAL_METADATA,
        bitstream::Uimsbf<32>, INDEX_LENGTH,
        porting::vector<chunk_metadata::Type>, CHUNK_METADATA
    > Type;

} // namespace binary_pointer_file

} // namespace bitstream

#endif
