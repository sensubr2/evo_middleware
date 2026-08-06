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
 * channelsegmentationTest.cpp
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 2026-07-29
 *
 * @brief Unit tests for channelsegmentation.c.
 *        Covers ENGAPICSGetSwitchedServiceInfo NULL parameter guard
 *        (Coverity CWE-476 fix).
 */

#include "cscampaignMock.h"
#include "csprofileMock.h"
#include "periodicrebootMock.h"
#include "dvbsimMock.h"
#include "commercialiconMock.h"

namespace {
class AppEngineChannelSegmentationL1Mocks
    : public ::testing::NiceMock<AppEngine_cscampaignMock>,
      public ::testing::NiceMock<AppEngine_csprofileMock>,
      public ::testing::NiceMock<AppEngine_periodicRebootMock>,
      public ::testing::NiceMock<AppEngine_dvbsimMock>,
      public ::testing::NiceMock<AppEngine_commercialiconMock>
{
public:
    AppEngineChannelSegmentationL1Mocks() {}
    ~AppEngineChannelSegmentationL1Mocks() {}
};

class AppEngineChannelSegmentationL1Test
    : public EvoBaseFixture<AppEngineChannelSegmentationL1Mocks>
{
public:
    void SetUp(){}
    void TearDown(){}
};
}

/*************************************************************************************
 * Unit Test functions for ENGAPICSGetSwitchedServiceInfo
 *
 * ENGAPICSGetSwitchedServiceInfo:
 *   Returns channel segmentation switch info for a given service locator.
 *   Must guard against NULL input/output parameters (Coverity CWE-476).
 ************************************************************************************/

/**
 * @Test Case Number: 1
 * @brief: Test ENGAPICSGetSwitchedServiceInfo with NULL serv_loc
 * @details: Verify that when serv_loc is NULL the function returns ERROR
 *           without dereferencing the pointer.
 *           Validates the Coverity CWE-476 fix: the NULL check uses || so
 *           either NULL input triggers an early return.
 * @param[in]    :  None
 * @return       :  None
 **/
TEST_F(AppEngineChannelSegmentationL1Test,
    ENGAPICSGetSwitchedServiceInfo_NullServLocTestNegative)
{
    SWITCHED_SERVICE_INFO switched_info;
    STATUS status;

    status = ENGAPICSGetSwitchedServiceInfo(NULL, &switched_info);

    EXPECT_EQ(status, (STATUS)ERROR);
}

/**
 * @Test Case Number: 2
 * @brief: Test ENGAPICSGetSwitchedServiceInfo with NULL switched_serv_info
 * @details: Verify that when switched_serv_info is NULL the function returns
 *           ERROR without dereferencing the pointer.
 *           Validates the Coverity CWE-476 fix: the original && condition
 *           would not have caught this case (only both-NULL triggered the
 *           guard), but the corrected || condition does.
 * @param[in]    :  None
 * @return       :  None
 **/
TEST_F(AppEngineChannelSegmentationL1Test,
    ENGAPICSGetSwitchedServiceInfo_NullSwitchedServInfoTestNegative)
{
    LOCATOR serv_loc;
    STATUS status;

    memset(&serv_loc, 0, sizeof(serv_loc));

    status = ENGAPICSGetSwitchedServiceInfo(&serv_loc, NULL);

    EXPECT_EQ(status, (STATUS)ERROR);
}
