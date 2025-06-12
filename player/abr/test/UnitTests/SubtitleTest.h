/*
 * Copyright (c) 2014: NDS Limited 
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
#ifndef SUBTITLETEST_H
#define SUBTITLETEST_H

#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT

#include "gtest/gtest.h"

#include "UnitTestCommon.h"
#include "IsoBmffFragment.h"
#include "IsoBmffSegmentSplitter.h"
#include "IsoBmffSegmentParser.h"

namespace abr {

class SubtitleTest : public ::testing::Test {
};

}   // namespace abr

#endif // #ifdef ABR_ENABLE_HLS_M3U8_SUPPORT

#endif // #ifndef SUBTITLETEST_H

