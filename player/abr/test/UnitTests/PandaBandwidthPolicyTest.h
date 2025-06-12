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
#ifndef PANDABANDWIDTHPOLICYTEST_H
#define PANDABANDWIDTHPOLICYTEST_H

#include "BandwidthPolicy.h"
#include "ABR.h"
#include "DeliveryClock.h"
#include "SegmentCount.h"
#include "SystemCounter.h"

#include "MockCallbacks.h"

#include "gtest/gtest.h"

namespace abr {

struct ConfigStr {
    ABR_SESSION_CONFIG m_config;

    ConfigStr();
};

struct TestSystemCounter : public BaseSystemCounter
{
    Primitive<AbsoluteTimeValue> m_now;

    TestSystemCounter(SystemCounterCallback *callback) {}

    virtual AbsoluteTimeValue get(const bool requestSystemClock = false) {
        return m_now;
    }
};

class PandaBandwidthPolicyTest : public ::testing::Test {
public:
    ::testing::NiceMock<MockAbrCallbacks> m_abrCallbacks;
    PandaBandwidthPolicyTest();
    ~PandaBandwidthPolicyTest();
    void setObservedRate();

    ConfigStr m_config;
    TestSystemCounter m_sc;
    deliverer::DeliveryClock m_dc;

    // Currently this test uses the Dummy PandA Policy as the unit under test.
    // This can be replaced by any other policy - ultimately the real ABR PandA implementation.
    // The Dummy PandA policy gives an idea of how the expectations in this unit test have been arrived at.
    BandwidthPolicy m_myPolicy; 
    
    SegmentCount m_cc;
protected:

    /* Even though the test fixture is a friend to BandwidthPolicy, the
    sub-tests are not, so they need accessor functions to test things... */
    void setCurrentBitrate(BitsPerSecond bitrate);

    bool usedPandaAlgorithm() const {
        return m_myPolicy.usedPandaAlgorithm();
    }
};

template <typename T>
class PandaBandwidthPolicyTypedTest : public PandaBandwidthPolicyTest {
public:
    T theTest; 
};

}

#endif // #define PANDABANDWIDTHPOLICYTEST_H

