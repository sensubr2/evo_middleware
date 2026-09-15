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
 * csacquisitionTest.cpp
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 27-07-2026
 *
 * @brief This file contains the Test case implementation for the
    AppEngine/code/channelsegmentation/code/csacquisition.c file. It has UNIT
    test cases for the only public interface of the channel segmentation
    acquisition module: CSACQUISITION_AcquisitionStart.

    The function orchestrates the acquisition of the channel segmentation
    profile and campaign data over MHC. Each per-client dependency
    (CLIENT_GetCS*MHCAppInfo, MHCCLIENT_SetMHCAppInfo, MHCCLIENT_CreateClient)
    is redirected to a gmock wrapper via csacquisitionMock, so the suite drives
    both the deterministic MHC-info-unavailable path and the full downstream
    setup/create sequence deterministically without perturbing other suites that
    share the same test executable. Test Case 1 covers the info-unavailable path
    (both clients) and Test Case 2 its profile-then-campaign ordering, while Test
    Cases 3-9 cover the SetMHCAppInfo / CreateClient failure and success paths for
    the profile and campaign clients, including the full happy-path where both
    clients are created.
 */

#include "csacquisitionMock.h"

using ::testing::_;
using ::testing::Return;
namespace {

/*
 * Combined mock class for the csacquisition tests. Only the csacquisition
 * mock is required because every dependency exercised by the suite
 * (CLIENT_GetCS*MHCAppInfo, MHCCLIENT_SetMHCAppInfo, MHCCLIENT_CreateClient)
 * is provided by AppEngine_csacquisitionMock.
 */
class AppEngineCsAcquisitionMocks
    : public ::testing::NiceMock<AppEngine_csacquisitionMock>
{
public:
    AppEngineCsAcquisitionMocks() {}
    ~AppEngineCsAcquisitionMocks() {}
};

class AppEngineCsAcquisitionTest
    : public EvoBaseFixture<AppEngineCsAcquisitionMocks>
{
public:
    void SetUp()
    {
        CSACQUISITION_SetMHCClientHooksForTest(
            CSACQUISITION_Test_MHCCLIENT_SetMHCAppInfo,
            CSACQUISITION_Test_MHCCLIENT_CreateClient,
            CSACQUISITION_Test_MHCCLIENT_GetModuleInfo,
            CSACQUISITION_Test_MHCCLIENT_AcquireModule,
            CSACQUISITION_Test_MHCCLIENT_DeleteModule);
    }

    void TearDown()
    {
        ::testing::Mock::VerifyAndClearExpectations(&GetInstance<AppEngine_csacquisitionMock>());
        CSACQUISITION_ResetMHCClientHooksForTest();
    }
};

/**************************************************************************************************
* Unit Test functions for CSACQUISITION_AcquisitionStart
**************************************************************************************************/

/**
* @Test Case Number: 1
* @brief: Test CSACQUISITION_AcquisitionStart when the MHC application info
*         cannot be retrieved for either client.
* @details: Verify that when both CLIENT_GetCSProfileMHCAppInfo and
*           CLIENT_GetCSCampaignMHCAppInfo return ERROR, the function still
*           attempts both the profile and campaign acquisition (each info
*           retrieval is invoked exactly once) and returns without reaching the
*           MHC client creation path.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCsAcquisitionTest, CSACQUISITION_AcquisitionStart_ClientInfoUnavailable_TestNegative)
{
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
                CLIENT_GetCSProfileMHCAppInfo(_))
        .Times(1)
        .WillOnce(Return(ERROR));

    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
                CLIENT_GetCSCampaignMHCAppInfo(_))
        .Times(1)
        .WillOnce(Return(ERROR));

    /* Both info retrievals fail, so neither client is configured nor created. */
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
                MHCCLIENT_SetMHCAppInfo(APPENG_MHC_CLIENT_CS_PROFILE, _))
        .Times(0);
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
                MHCCLIENT_SetMHCAppInfo(APPENG_MHC_CLIENT_CS_CAMPAIGN, _))
        .Times(0);
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
                MHCCLIENT_CreateClient(APPENG_MHC_CLIENT_CS_PROFILE))
        .Times(0);
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
                MHCCLIENT_CreateClient(APPENG_MHC_CLIENT_CS_CAMPAIGN))
        .Times(0);

    CSACQUISITION_AcquisitionStart();
}

/**
* @Test Case Number: 2
* @brief: Test CSACQUISITION_AcquisitionStart orchestration ordering.
* @details: Verify that CSACQUISITION_AcquisitionStart drives the profile
*           acquisition before the campaign acquisition. Both info retrievals
*           are stubbed to return ERROR so that the deterministic path (no MHC
*           client creation) is exercised, and an ordered sequence confirms the
*           profile client info is requested before the campaign client info.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCsAcquisitionTest, CSACQUISITION_AcquisitionStart_AttemptsProfileThenCampaign_TestPositive)
{
    ::testing::InSequence sequence;

    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
                CLIENT_GetCSProfileMHCAppInfo(_))
        .Times(1)
        .WillOnce(Return(ERROR));

    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
                CLIENT_GetCSCampaignMHCAppInfo(_))
        .Times(1)
        .WillOnce(Return(ERROR));

    /* Both info retrievals fail, so neither client is configured nor created. */
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
                MHCCLIENT_SetMHCAppInfo(APPENG_MHC_CLIENT_CS_PROFILE, _))
        .Times(0);
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
                MHCCLIENT_SetMHCAppInfo(APPENG_MHC_CLIENT_CS_CAMPAIGN, _))
        .Times(0);
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
                MHCCLIENT_CreateClient(APPENG_MHC_CLIENT_CS_PROFILE))
        .Times(0);
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
                MHCCLIENT_CreateClient(APPENG_MHC_CLIENT_CS_CAMPAIGN))
        .Times(0);

    CSACQUISITION_AcquisitionStart();
}

/**
* @Test Case Number: 3
* @brief: Test CSACQUISITION_AcquisitionStart when MHCCLIENT_SetMHCAppInfo fails for profile.
* @details: Verify that when CLIENT_GetCSProfileMHCAppInfo returns OK but
*           MHCCLIENT_SetMHCAppInfo returns ERROR, the function does not proceed
*           to MHCCLIENT_CreateClient.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCsAcquisitionTest, CSACQUISITION_AcquisitionStart_SetProfileMHCAppInfoFails_TestNegative)
{
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
                CLIENT_GetCSProfileMHCAppInfo(_))
        .Times(1)
        .WillOnce(Return(OK));

    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
                MHCCLIENT_SetMHCAppInfo(APPENG_MHC_CLIENT_CS_PROFILE, _))
        .Times(1)
        .WillOnce(Return(ERROR));

    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
                MHCCLIENT_CreateClient(APPENG_MHC_CLIENT_CS_PROFILE))
        .Times(0);

    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
                CLIENT_GetCSCampaignMHCAppInfo(_))
        .Times(1)
        .WillOnce(Return(ERROR));

    /* Verify campaign SetMHCAppInfo is not called when GetCSCampaignMHCAppInfo fails */
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
                MHCCLIENT_SetMHCAppInfo(APPENG_MHC_CLIENT_CS_CAMPAIGN, _))
        .Times(0);

    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
                MHCCLIENT_CreateClient(APPENG_MHC_CLIENT_CS_CAMPAIGN))
        .Times(0);

    CSACQUISITION_AcquisitionStart();
}

/**
* @Test Case Number: 4
* @brief: Test CSACQUISITION_AcquisitionStart when MHCCLIENT_CreateClient fails for profile.
* @details: CSACQUISITION_AcquisitionStart returns void, so no error status is
*           observable. Verify instead — via the MHC client call sequence — that when
*           the profile MHCCLIENT_SetMHCAppInfo succeeds but MHCCLIENT_CreateClient
*           returns ERROR, the failure of one client does not abort the orchestration:
*           the function still proceeds to the campaign client, attempting
*           CLIENT_GetCSCampaignMHCAppInfo (stubbed to fail here so campaign
*           MHCCLIENT_SetMHCAppInfo is not reached).
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCsAcquisitionTest, CSACQUISITION_AcquisitionStart_CreateProfileClientFails_TestNegative)
{
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
                CLIENT_GetCSProfileMHCAppInfo(_))
        .Times(1)
        .WillOnce(Return(OK));

    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
                MHCCLIENT_SetMHCAppInfo(APPENG_MHC_CLIENT_CS_PROFILE, _))
        .Times(1)
        .WillOnce(Return(OK));

    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
                MHCCLIENT_CreateClient(APPENG_MHC_CLIENT_CS_PROFILE))
        .Times(1)
        .WillOnce(Return(ERROR));

    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
                CLIENT_GetCSCampaignMHCAppInfo(_))
        .Times(1)
        .WillOnce(Return(ERROR));

    /* Verify campaign SetMHCAppInfo is not called when GetCSCampaignMHCAppInfo fails */
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
                MHCCLIENT_SetMHCAppInfo(APPENG_MHC_CLIENT_CS_CAMPAIGN, _))
        .Times(0);

    CSACQUISITION_AcquisitionStart();
}

/**
* @Test Case Number: 5
* @brief: Test CSACQUISITION_AcquisitionStart when MHCCLIENT_SetMHCAppInfo fails for campaign.
* @details: Verify that when CLIENT_GetCSCampaignMHCAppInfo returns OK but
*           MHCCLIENT_SetMHCAppInfo returns ERROR, the function does not proceed
*           to MHCCLIENT_CreateClient for campaign.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCsAcquisitionTest, CSACQUISITION_AcquisitionStart_SetCampaignMHCAppInfoFails_TestNegative)
{
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
                CLIENT_GetCSProfileMHCAppInfo(_))
        .Times(1)
        .WillOnce(Return(ERROR));

    /* Verify profile SetMHCAppInfo is not called when GetCSProfileMHCAppInfo fails */
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
                MHCCLIENT_SetMHCAppInfo(APPENG_MHC_CLIENT_CS_PROFILE, _))
        .Times(0);

    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
                MHCCLIENT_CreateClient(APPENG_MHC_CLIENT_CS_PROFILE))
        .Times(0);

    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
                CLIENT_GetCSCampaignMHCAppInfo(_))
        .Times(1)
        .WillOnce(Return(OK));

    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
                MHCCLIENT_SetMHCAppInfo(APPENG_MHC_CLIENT_CS_CAMPAIGN, _))
        .Times(1)
        .WillOnce(Return(ERROR));

    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
                MHCCLIENT_CreateClient(APPENG_MHC_CLIENT_CS_CAMPAIGN))
        .Times(0);

    CSACQUISITION_AcquisitionStart();
}

/**
* @Test Case Number: 6
* @brief: Test CSACQUISITION_AcquisitionStart when MHCCLIENT_CreateClient fails for campaign.
* @details: CSACQUISITION_AcquisitionStart returns void, so no error status is
*           observable; the campaign-client creation failure is observable only
*           through the MHC client call sequence. Verify that when the profile info
*           retrieval fails (so the profile client is skipped) but the campaign
*           MHCCLIENT_SetMHCAppInfo succeeds, the campaign MHCCLIENT_CreateClient is
*           still invoked and its ERROR return is the terminal step of the
*           orchestration.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCsAcquisitionTest, CSACQUISITION_AcquisitionStart_CreateCampaignClientFails_TestNegative)
{
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
                CLIENT_GetCSProfileMHCAppInfo(_))
        .Times(1)
        .WillOnce(Return(ERROR));

    /* Verify profile SetMHCAppInfo is not called when GetCSProfileMHCAppInfo fails */
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
                MHCCLIENT_SetMHCAppInfo(APPENG_MHC_CLIENT_CS_PROFILE, _))
        .Times(0);

    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
                CLIENT_GetCSCampaignMHCAppInfo(_))
        .Times(1)
        .WillOnce(Return(OK));

    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
                MHCCLIENT_SetMHCAppInfo(APPENG_MHC_CLIENT_CS_CAMPAIGN, _))
        .Times(1)
        .WillOnce(Return(OK));

    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
                MHCCLIENT_CreateClient(APPENG_MHC_CLIENT_CS_CAMPAIGN))
        .Times(1)
        .WillOnce(Return(ERROR));

    CSACQUISITION_AcquisitionStart();
}

/**
* @Test Case Number: 7
* @brief: Test CSACQUISITION_AcquisitionStart with successful profile client setup but campaign fails at GetMHCAppInfo.
* @details: Verify that when profile MHC app info retrieval succeeds and SetMHCAppInfo succeeds, but campaign
*           GetMHCAppInfo fails, the function still attempts profile client creation and handles campaign failure gracefully.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCsAcquisitionTest, CSACQUISITION_AcquisitionStart_ProfileSuccessfulCampaignInfoFails_TestPositive)
{
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
                CLIENT_GetCSProfileMHCAppInfo(_))
        .Times(1)
        .WillOnce(Return(OK));

    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
                MHCCLIENT_SetMHCAppInfo(APPENG_MHC_CLIENT_CS_PROFILE, _))
        .Times(1)
        .WillOnce(Return(OK));

    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
                MHCCLIENT_CreateClient(APPENG_MHC_CLIENT_CS_PROFILE))
        .Times(1)
        .WillOnce(Return(OK));

    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
                CLIENT_GetCSCampaignMHCAppInfo(_))
        .Times(1)
        .WillOnce(Return(ERROR));

    /* Verify campaign SetMHCAppInfo is not called when GetCSCampaignMHCAppInfo fails */
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
                MHCCLIENT_SetMHCAppInfo(APPENG_MHC_CLIENT_CS_CAMPAIGN, _))
        .Times(0);

    CSACQUISITION_AcquisitionStart();
}

/**
* @Test Case Number: 8
* @brief: Test CSACQUISITION_AcquisitionStart with successful campaign client setup but profile fails at GetMHCAppInfo.
* @details: Verify that when campaign MHC app info retrieval succeeds but profile GetMHCAppInfo fails,
*           the campaign path still proceeds with SetMHCAppInfo and CreateClient after the profile path fails.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCsAcquisitionTest, CSACQUISITION_AcquisitionStart_ProfileInfoFailsCampaignSuccessful_TestPositive)
{
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
                CLIENT_GetCSProfileMHCAppInfo(_))
        .Times(1)
        .WillOnce(Return(ERROR));

    /* Verify profile SetMHCAppInfo is not called when GetCSProfileMHCAppInfo fails */
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
                MHCCLIENT_SetMHCAppInfo(APPENG_MHC_CLIENT_CS_PROFILE, _))
        .Times(0);

    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
                CLIENT_GetCSCampaignMHCAppInfo(_))
        .Times(1)
        .WillOnce(Return(OK));

    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
                MHCCLIENT_SetMHCAppInfo(APPENG_MHC_CLIENT_CS_CAMPAIGN, _))
        .Times(1)
        .WillOnce(Return(OK));

    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
                MHCCLIENT_CreateClient(APPENG_MHC_CLIENT_CS_CAMPAIGN))
        .Times(1)
        .WillOnce(Return(OK));

    CSACQUISITION_AcquisitionStart();
}

/**
* @Test Case Number: 9
* @brief: Test CSACQUISITION_AcquisitionStart when both clients are successfully created.
* @details: Verify that when both profile and campaign acquisition succeed (both GetMHCAppInfo, SetMHCAppInfo,
*           and CreateClient return OK), the function completes successfully and calls both paths.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCsAcquisitionTest, CSACQUISITION_AcquisitionStart_BothClientsSuccessful_TestPositive)
{
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
                CLIENT_GetCSProfileMHCAppInfo(_))
        .Times(1)
        .WillOnce(Return(OK));

    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
                MHCCLIENT_SetMHCAppInfo(APPENG_MHC_CLIENT_CS_PROFILE, _))
        .Times(1)
        .WillOnce(Return(OK));

    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
                MHCCLIENT_CreateClient(APPENG_MHC_CLIENT_CS_PROFILE))
        .Times(1)
        .WillOnce(Return(OK));

    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
                CLIENT_GetCSCampaignMHCAppInfo(_))
        .Times(1)
        .WillOnce(Return(OK));

    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
                MHCCLIENT_SetMHCAppInfo(APPENG_MHC_CLIENT_CS_CAMPAIGN, _))
        .Times(1)
        .WillOnce(Return(OK));

    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
                MHCCLIENT_CreateClient(APPENG_MHC_CLIENT_CS_CAMPAIGN))
        .Times(1)
        .WillOnce(Return(OK));

    CSACQUISITION_AcquisitionStart();
}

}  // namespace
