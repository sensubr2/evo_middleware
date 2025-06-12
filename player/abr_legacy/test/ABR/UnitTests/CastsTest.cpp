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
 * $Id: CastsTest.cpp 5635 2013-01-02 16:36:36Z webbr $
 */

#include "AbrCommon.h"
#include "Casts.h"
#include "UsefulAssert.h"

#include "gtest/gtest.h"

namespace abr {

TEST(CastsTest, CastsTest) {
    using namespace abr::porting;
    //Check saturation in 32 bits
    EXPECT_EQ(numeric_limits<short>::max(), saturating_cast<short>(numeric_limits<int>::max()));
    EXPECT_EQ(numeric_limits<unsigned short>::max(), saturating_cast<unsigned short>(numeric_limits<unsigned int>::max()));
    EXPECT_EQ(numeric_limits<short>::min(), saturating_cast<short>(numeric_limits<int>::min()));
    EXPECT_EQ(numeric_limits<unsigned short>::min(), saturating_cast<unsigned short>(numeric_limits<int>::min()));
    EXPECT_EQ(1, saturating_cast<short>(1));
    //Check saturation in 64 bits
    EXPECT_EQ(numeric_limits<int>::max(), saturating_cast<int>(numeric_limits<int64_t>::max()));
    EXPECT_EQ(numeric_limits<unsigned int>::max(), saturating_cast<unsigned int>(numeric_limits<uint64_t>::max()));
    EXPECT_EQ(numeric_limits<int>::min(), saturating_cast<int>(numeric_limits<int64_t>::min()));
    EXPECT_EQ(numeric_limits<unsigned int>::min(), saturating_cast<unsigned int>(numeric_limits<int64_t>::min()));
    EXPECT_EQ(-1, saturating_cast<int>(-1));
}

} //namespace abr
