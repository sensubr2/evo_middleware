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
#ifndef PAT_H
#define PAT_H

#include "BitstreamLocalStorage.h"
#include "BitstreamParser.h"
#include "BitstreamOptionalValue.h"
#include "BitstreamStructures.h"
#include "BitstreamTypes.h"

namespace legacy_iso13818_1 {

namespace pat {

namespace program_entry {
    enum Fields {
        PROGRAM_NUMBER,
        RESERVED,
        PID
    };

    typedef bitstream::Field3<
        bitstream::LocalStorage,
        Fields,
        bitstream::Uimsbf<16>, PROGRAM_NUMBER,
        bitstream::Bslbf<3>, RESERVED,
        bitstream::Uimsbf<13>, PID
    > Type;

} // namespace program_entry

    enum Fields {
        TABLE_ID,
        SECTION_SYNTAX_INDICATOR,
        ZERO_BIT,
        RESERVED,
        SECTION_LENGTH,
        TRANSPORT_STREAM_ID,
        RESERVED_2,
        VERSION_NUMBER,
        CURRENT_NEXT_INDICATOR,
        SECTION_NUMBER,
        LAST_SECTION_NUMBER,
        PROGRAM_ENTRIES,
        CRC_32
    };

    typedef bitstream::Field13<
        bitstream::LocalStorage,
        Fields,
        bitstream::Uimsbf<8>, TABLE_ID,
        bitstream::Bslbf<1>, SECTION_SYNTAX_INDICATOR,
        bitstream::Bslbf<1>, ZERO_BIT,
        bitstream::Bslbf<2>, RESERVED,
        bitstream::Uimsbf<12>, SECTION_LENGTH,
        bitstream::Uimsbf<16>, TRANSPORT_STREAM_ID,
        bitstream::Bslbf<2>, RESERVED_2,
        bitstream::Uimsbf<5>, VERSION_NUMBER,
        bitstream::Bslbf<1>, CURRENT_NEXT_INDICATOR,
        bitstream::Uimsbf<8>, SECTION_NUMBER,
        bitstream::Uimsbf<8>, LAST_SECTION_NUMBER,
        legacy_abr::porting::vector<program_entry::Type>, PROGRAM_ENTRIES,
        bitstream::Uimsbf<32>, CRC_32
    > Type;

} // namespace pat

} // namespace iso13818_1

#endif

