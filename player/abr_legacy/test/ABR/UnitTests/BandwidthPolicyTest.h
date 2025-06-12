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
#ifndef BANDWIDTHPOLICYTEST_H
#define BANDWIDTHPOLICYTEST_H

#include "BandwidthPolicy.h"
#include "ABR.h"
#include "DeliveryClock.h"
#include "SegmentCount.h"
#include "SystemCounter.h"

#include "gtest/gtest.h"

namespace abr {

struct ConfigStruct {
    ABR_SESSION_CONFIG m_config;

    ConfigStruct(short ptsBurstAdaptationMs);
};

struct TestSystemCounter : public BaseSystemCounter
{
    Primitive<AbsoluteTimeValue> m_now;

    TestSystemCounter(SystemCounterCallback *callback) {}

    virtual AbsoluteTimeValue get(const bool requestSystemClock = false) {
        return m_now;
    }
};

class BandwidthPolicyTest : public ::testing::Test {
public:
    BandwidthPolicyTest(short ptsBurstAdaptationMs = 0);
    void setObservedRate();

    ConfigStruct m_config;
    TestSystemCounter m_sc;
    deliverer::DeliveryClock m_dc;
    BandwidthPolicy m_myPolicy;
    SegmentCount m_cc;
    
    DurationMs m_interRequestTime;

protected:

    /* Even though the test fixture is a friend to BandwidthPolicy, the
    sub-tests are not, so they need accessor functions to test things... */
    BandwidthPolicyState getState (BandwidthPolicy &p);

    unsigned long getEstimatedFileSizeInBits (BandwidthPolicy &p);

    DurationMs getCurrentEstimatedDLTimeMs(BandwidthPolicy &p, const BitsPerSecond averageTransferRate);

    BitsPerSecond getAverageTransferRate(BandwidthPolicy &p);

    void setWasEarlyTimeout(BandwidthPolicy &p, bool isEarly);

    void setMoreAccurateDurationMs(BandwidthPolicy &p, DurationMs dur);

    void setAfterChangeTuneTimeMs (BandwidthPolicy &p, DurationMs time);

    void getOptimumSubchannel(BandwidthPolicy &p, const DurationMs timeForDownloadMs, const BitsPerSecond averageTransferRate, const bool isLastChunk);

    bool isHighestBitrate(BandwidthPolicy &p);

    bool isLowestBitrate(BandwidthPolicy &p);

    porting::vector<SubChannel>& getSubchans(BandwidthPolicy &p);

    bool isChannelChangeDeadlineSet(BandwidthPolicy &p);

};

template <typename T>
class BandwidthPolicyTypedTest : public BandwidthPolicyTest {
public:
    T theTest; 
};

}

#endif

