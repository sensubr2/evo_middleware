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
#ifndef SYSTEMCOUNTERTEST_H
#define SYSTEMCOUNTERTEST_H

#ifdef ABR_USE_DECODER_CLOCK

#include "ABR.h"
#include "PortableObjects.h"
#include "gtest/gtest.h"

namespace abr {

class SystemCounter;

class SystemCounterTest : public ::testing::Test {

protected:
    static ::testing::AssertionResult isWithinTolerance(ABR_PTS_90_KHZ testTime, SystemCounter *systemCounter);

    porting::list<ABR_PTS_90_KHZ> m_clockTimes;

}; //end of SystemCounterTest

}; //end of abr

#endif

#endif
