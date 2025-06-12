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

#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT

#include "M3u8Common.h"

namespace legacy_abr {

namespace m3u8 {

const unsigned int M3u8Common::m_bitrateMultiplier = 1000;

unsigned int M3u8Common::getBitrateMultiplier() {
    return m_bitrateMultiplier;
}

} // namespace m3u8

} // namespace legacy_abr

#endif  // #ifdef ABR_ENABLE_HLS_M3U8_SUPPORT
