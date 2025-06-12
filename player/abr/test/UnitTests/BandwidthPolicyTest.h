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
#include "BandwidthPolicyInline.h"
#include "ABR.h"
#include "DeliveryClock.h"
#include "SegmentCount.h"
#include "SystemCounter.h"

#include "MockCallbacks.h"

#include "gtest/gtest.h"

namespace abr {

struct ConfigStruct {
    ABR_SESSION_CONFIG m_config;

    ConfigStruct(short ptsBurstAdaptationMs, int tuneTime, int lowerBound, int minBuffered);
};

struct TestSystemCounter : public BaseSystemCounter
{
    Primitive<AbsoluteTimeValue> m_now;

    TestSystemCounter(SystemCounterCallback *callback) {}

    virtual AbsoluteTimeValue get(const bool requestSystemClock = false) {
        return m_now;
    }
};

struct bitrateExpectation {
    DurationMs m_bufferDuration;
    BitsPerSecond m_transferRate;
    BitsPerSecond m_expectedBandwidth;
    int m_expectTimeout;
    DurationMs m_duration;
    BandwidthPolicy::TimeoutReason m_timeoutReason;
    int m_newState;

    bitrateExpectation(DurationMs bufferDuration,
        BitsPerSecond transferRate,
        BitsPerSecond expectedBandwidth,
        int expectTimeout,
        DurationMs segDur = 2000) :
        m_bufferDuration(bufferDuration),
        m_transferRate(transferRate),
        m_expectedBandwidth(expectedBandwidth),
        m_expectTimeout(expectTimeout),
        m_duration(segDur),
        m_timeoutReason(BandwidthPolicy::TIMEOUT_NONE),
        m_newState(-1)
    {
    }
};

class BandwidthPolicyTest : public ::testing::Test {
public:
    ::testing::NiceMock<MockAbrCallbacks> m_abrCallbacks;
    BandwidthPolicyTest(short ptsBurstAdaptationMs = 0, int tuneTime = 0, int lowerBound = 0, int minBuffered = 0);
    void setObservedRate(int bitrate = 1200000);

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

    void getOptimumSubchannel(BandwidthPolicy &p, const DurationMs timeForDownloadMs, const BitsPerSecond averageTransferRate);

    bool isHighestBitrate(BandwidthPolicy &p);

    bool isLowestBitrate(BandwidthPolicy &p);

    porting::vector<SubChannel>& getSubchans(BandwidthPolicy &p);

    BandwidthPolicy::SubChannels::iterator getCurrentSubchannel(BandwidthPolicy &p);

    void runScenario(porting::vector<bitrateExpectation> expectations, bool satisfiedPreflightBuffer);

    void configureStrategy(BandwidthPolicy& p);

    void updateInterRequestTime(BandwidthPolicy& p, DurationMs newVal);

};

struct bitrateTest {
    porting::vector<bitrateExpectation> m_bitrateExpectations;
};



// tune time, lower bound, max buffer; all in Ms
template<int tt, int lb, int mb>
class BandwidthPolicyTestWithPreflightOptions: public BandwidthPolicyTest,
                                               public testing::WithParamInterface<const bitrateTest*> {
public:
    BandwidthPolicyTestWithPreflightOptions() :
    BandwidthPolicyTest(0, tt, lb, mb){}
};


template <typename T>
class BandwidthPolicyTypedTest : public BandwidthPolicyTest {
public:
    T theTest; 
};
}

#endif

