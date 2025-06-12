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
#include "BitstreamCommon.h"

namespace bitstream {

const abr::porting::uint8_t BIT_MASK[8] = {
    Binary<0x00000001>::value,
    Binary<0x00000010>::value,
    Binary<0x00000100>::value,
    Binary<0x00001000>::value,
    Binary<0x00010000>::value,
    Binary<0x00100000>::value,
    Binary<0x01000000>::value,
    Binary<0x10000000>::value
};

const abr::porting::uint8_t BIT_MASK_LEFT[9] = {
    Binary<0x00000000>::value,
    Binary<0x10000000>::value,
    Binary<0x11000000>::value,
    Binary<0x11100000>::value,
    Binary<0x11110000>::value,
    Binary<0x11111000>::value,
    Binary<0x11111100>::value,
    Binary<0x11111110>::value,
    Binary<0x11111111>::value
};

const abr::porting::uint8_t BIT_MASK_RIGHT[9] = {
    Binary<0x00000000>::value,
    Binary<0x00000001>::value,
    Binary<0x00000011>::value,
    Binary<0x00000111>::value,
    Binary<0x00001111>::value,
    Binary<0x00011111>::value,
    Binary<0x00111111>::value,
    Binary<0x01111111>::value,
    Binary<0x11111111>::value
};

} // namespace bitstream // LCOV_EXCL_LINE
