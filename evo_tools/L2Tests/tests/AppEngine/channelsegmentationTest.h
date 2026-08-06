/*
 * Copyright (c) Synamedia Limited 2026
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * Synamedia Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with Synamedia Limited.
 * Use of this material without an express license from Synamedia Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 */

/**
 * ============================
 * channelsegmentationTest.h
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 2026-07-24
 *
 * @brief Header file for L2 component test definitions for AppEngine
 *        channelsegmentation module.  Contains mock class and test fixture
 *        declarations for cscampaign.c and csprofile.c testing.
 *        Only external component mocks are used — AppEngine-internal
 *        functions (appbase.c, csutil.c, TIMEUTIL_*, etc.) are compiled as
 *        real code from src.mk.
 *        External APIs mocked: APIOfsObjectOpen (core_4_0), EngineDebug /
 *        EngineDebugHeader (AppEngineCommonMock), memset_s / memcpy_s /
 *        strcpy_s (ciscosafec).
 */

#ifndef CHANNELSEGMENTATION_TEST_H
#define CHANNELSEGMENTATION_TEST_H

#include "core_4_0CommonMock.h"
#include "AppEngineCommonMock.h"
#include "ciscosafecCommonMock.h"

#ifdef __cplusplus
extern "C" {
#endif

#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#include "type.h"
#include "device.h"
#include "apitype.h"
#include "xtv1_037.h"
#include "appbase.h"
#include "appdebug.h"
#include "channelsegmentation.h"
#include "csacquisition.h"
#include "cscampaign.h"
#include "csprofile.h"

#ifdef __cplusplus
}
#endif

#include <gtest/gtest.h>
#include <gmock/gmock.h>

/*
 * Multi-mock class for AppEngine ChannelSegmentation L2 component tests.
 * Only external component dependencies are mocked; AppEngine-internal
 * functions are compiled as real code from src.mk.
 */
class AppEngineChannelSegmentationMocks : public Core_4_0CommonMock,
                                          public AppEngineCommonMock,
                                          public ciscosafecCommonMock
{
public:
    AppEngineChannelSegmentationMocks();
    virtual ~AppEngineChannelSegmentationMocks();
};

/*
 * L2 Component Test Fixture for AppEngine ChannelSegmentation module.
 * Tests component-level integration with real cscampaign.c / csprofile.c.
 * Mocking: APIOfsObjectOpen, EngineDebug/Header, safe-C string/mem functions.
 */
class AppEngineChannelSegmentationTest :
    public EvoBaseFixture<AppEngineChannelSegmentationMocks>
{
public:
    void SetUp() override;
    void TearDown() override;
};

#endif /* CHANNELSEGMENTATION_TEST_H */
