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
#ifndef BITSTREAMCOMMON_H
#define BITSTREAMCOMMON_H

#include "AbrCommon.h"

namespace bitstream {

// A zero indexed bit mask for single bits, where index zero is the left-bit.
extern const abr::porting::uint8_t BIT_MASK[8];

// A zero indexed bit mask for multiple bits, where each index enables another left-hand bit.
extern const abr::porting::uint8_t BIT_MASK_LEFT[9];

// A zero indexed bit mask for multiple bits, where each index enables another right-hand bit.
extern const abr::porting::uint8_t BIT_MASK_RIGHT[9];


// Translates a hexadecimal number like 0x00100 to the value of the binary number 00100b
// Only use numbers with 1 and 0 numerals
template<unsigned long long n>
struct Binary {
  enum { value = (n % 16) + 2 * Binary< n / 16 >::value } ;
};

template<>
struct Binary<0> {
  enum { value = 0 };
};

} // namespace bitstream

#endif
