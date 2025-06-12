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
#include "AbrCommon.h"
#include "RegisterParser.h"
#include "StaticPolicy.h"
#include "EnableSupportedFormats.h"

#ifdef ABR_ENABLE_DASH_MPD_SUPPORT
#include "DashFileParser.h"
#endif
#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT
#include "M3u8FileParser.h"
#endif
#include "RegisterParser.h"

namespace abr {

EnableSupportedFormats::EnableSupportedFormats() {

#ifdef ABR_ENABLE_DASH_MPD_SUPPORT
    static RegisterParser<abr::dash::DashFileParser, false> registerDashParser;
#endif

#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT
#ifdef ABR_USE_DEFAULT_EXTENSION_M3U8
    static RegisterParser<abr::m3u8::M3u8FileParser, true> registerM3u8Parser;
#else
    static RegisterParser<abr::m3u8::M3u8FileParser, false> registerM3u8Parser;
#endif /* ABR_USE_DEFAULT_EXTENSION_M3U8 */
#endif
}

} // namespace abr // LCOV_EXCL_LINE

