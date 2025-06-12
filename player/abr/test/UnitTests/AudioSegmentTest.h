/*
 * Copyright (c) 2017: NDS Limited 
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
#ifndef AUDIOSEGMENTTEST_H
#define AUDIOSEGMENTTEST_H

#include "gtest/gtest.h"

#include "UnitTestCommon.h"
#include "IsoBmffFragment.h"
#include "IsoBmffSegmentSplitter.h"
#include "IsoBmffSegmentParser.h"

namespace abr {

class AudioSegmentTest : public ::testing::Test {
public:
    porting::shared_ptr<GroupedSegmentListBase> loadAudioSegment(const char* initAudioSegmentFile, const char* audioSegmentFile);
};

}   // namespace abr

#endif // #ifndef AUDIOSEGMENTTEST_H

