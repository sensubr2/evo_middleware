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
 * $Id: BitrateSelectionRequirements.h 8112 2013-12-19 10:56:28Z rutlandp $
 */

#ifndef __HLS_VOD_POSITIONING_TESTS_H__
#define __HLS_VOD_POSITIONING_TESTS_H__

#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT

#include "BufferReceiverTest.h"

/**
 * @file abrreq016tests
 * The tests in this module cover the bitrate selection requirements outlined in ABR-REQ-016.
 */

namespace abr {
namespace network_tests {

struct AbrReq016Scenario3_1_Data;

/**
 * Section 3.1, initial tune behaviour.
 */
class AbrReq016Scenario3_1 : public BufferReceiverNetworkInteractionTest, public ::testing::WithParamInterface<const AbrReq016Scenario3_1_Data *> {
public:
    virtual void SetUp();
    virtual void initialiseConfiguration(ABR_SESSION_CONFIG &config);
};

//Only if tuple is available...
#if GTEST_HAS_TR1_TUPLE

/**
 * Section 3.2, channel change behaviour.
 * Each test consists of two asset scenarios (encapsulated in AbrReq016Scenario3_1_Data) joined together to check
 * the rate selection logic after channel change.
 * Additionally, a long is specified to control the after channel change tune time parameter in the configuration.
 * A tuple is used to specify the two assets and the long as this reduces the amount of code needed to define and
 * instantiate the tests (thus is easier to maintain).
 */
class AbrReq016Scenario3_2 : 
    public BufferReceiverNetworkInteractionTest, 
    public ::testing::WithParamInterface<std::tr1::tuple<const AbrReq016Scenario3_1_Data *, const AbrReq016Scenario3_1_Data *, long > > {
public:
    virtual void initialiseConfiguration(ABR_SESSION_CONFIG &config);
protected:
    /**
     * Helper function to set up expectations for a single asset scenario.
     * @param[in] scenario The asset
     * @param[in] isFirst Indicates if this is the first or second asset
     */
    void recordExpectation(const AbrReq016Scenario3_1_Data *scenario, const bool isFirst);
    /**
     * Execute the test.
     */
    void executeThisThenThatTest();
    ///Tracks the segment count across the two assets (i.e. with 3 segments per asset, this member will be "4" when recording the 2nd expectation of the 2nd asset.
    Primitive<int> m_baseSegmentIndex;
};

class AbrReq016Scenario3_2_InitialTuneMode : public AbrReq016Scenario3_2 {
};

class AbrReq016Scenario3_2_TargetChannelChangeMode : public AbrReq016Scenario3_2 {
};

class AbrReq016Scenario3_2_UsePreviousMode : public AbrReq016Scenario3_2 {
};

#endif

} //namespace network_tests
} //namespace abr

#endif

#endif //__HLS_VOD_POSITIONING_TESTS_H__
