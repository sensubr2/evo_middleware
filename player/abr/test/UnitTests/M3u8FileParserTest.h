/*
 * Copyright (c) 2013: NDS Limited 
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
#ifndef M3U8FILEPARSERTEST_H
#define M3U8FILEPARSERTEST_H

#include "GtestHelper.h"
#include "gtest/gtest.h"

#include "M3u8Representation.h"

#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT

namespace abr {

namespace m3u8 {


class M3u8FileParserTest : public ::testing::Test {
public:

    const M3u8Representation* getRepresentation(M3u8FileParser& parser);

};

} // namespace m3u8

} // namespace abr

#endif

#endif
