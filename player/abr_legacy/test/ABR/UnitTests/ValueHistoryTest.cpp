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
 * $Id: ValueHistoryTest.cpp 5360 2012-11-16 16:11:52Z webbr $
 */
#include "ValueHistoryTest.h"

#include "AbrCommon.h"
#include "ValueHistory.h"

namespace abr {

TEST_F(ValueHistoryTest, check0MinValues) {
    abr::ValueHistory<int, 4> valueHistory;
    EXPECT_EQ(0, valueHistory.getAverage());
    EXPECT_FALSE(valueHistory.add(3));
    EXPECT_EQ(3, valueHistory.getAverage());
    EXPECT_FALSE(valueHistory.add(5));
    EXPECT_EQ(4, valueHistory.getAverage());

    EXPECT_FALSE(valueHistory.add(7));
    EXPECT_TRUE(valueHistory.add(9));

    EXPECT_EQ(6, valueHistory.getAverage());
    EXPECT_TRUE(valueHistory.add(11));
    EXPECT_EQ(8, valueHistory.getAverage());
    EXPECT_TRUE(valueHistory.add(13));
    EXPECT_EQ(10, valueHistory.getAverage());

    valueHistory.clear();
    EXPECT_TRUE(valueHistory.empty());
    EXPECT_EQ(0, valueHistory.getAverage());
    // Zero except if we provide a different 'no samples' value.
    EXPECT_EQ(123, valueHistory.getAverage(123));
    EXPECT_FALSE(valueHistory.add(5));
    EXPECT_FALSE(valueHistory.empty());
    EXPECT_EQ(5, valueHistory.getAverage());
}

TEST_F(ValueHistoryTest, checkNon0MinValues) {
    abr::ValueHistory<int, 4, 4> valueHistory(5);

    EXPECT_EQ(5, valueHistory.getAverage());
    valueHistory.add(25); // Now contains 5, 5, 5, 25 = 30. Average = 10.

    EXPECT_EQ(10, valueHistory.getAverage());

    valueHistory.add(25); // Now contains 5, 5, 25, 25 = 60.  Average = 15.
    EXPECT_EQ(15, valueHistory.getAverage());

    valueHistory.add(75);
    valueHistory.add(75);
    valueHistory.add(125); // Now contains 25, 75, 75, 125 = 300.  Average = 75.
    EXPECT_EQ(75, valueHistory.getAverage());

    valueHistory.clear(5);
    EXPECT_EQ(5, valueHistory.getAverage());

    valueHistory.add(25); // Now contains 5, 5, 5, 25 = 30. Average = 10.

    EXPECT_EQ(10, valueHistory.getAverage());

    valueHistory.add(1250000000);
    valueHistory.add(1250000000);
    valueHistory.add(1250000000);
    valueHistory.add(1250000000);
    EXPECT_EQ(1250000000, valueHistory.getAverage());

    EXPECT_FALSE(valueHistory.empty());

    valueHistory.clear(-1250000000);
    EXPECT_EQ(-1250000000, valueHistory.getAverage());

}


} // namespace abr

