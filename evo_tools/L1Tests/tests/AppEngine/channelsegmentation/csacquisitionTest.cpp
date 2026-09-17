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
#include "periodicrebootMock.h"

using ::testing::_;
using ::testing::Return;
namespace {

static void PopulateModuleInfo(APPENG_MHC_MODULE_INFO *module_info,
    UBYTE version, const char *module_name)
{
    memset(module_info, 0, sizeof(APPENG_MHC_MODULE_INFO));
    module_info->version = version;
    strcpy(reinterpret_cast<char *>(module_info->module_name), module_name);
}

/*
 * Combined mock class for the csacquisition tests. Only the csacquisition
 * mock is required because every dependency exercised by the suite
 * (CLIENT_GetCS*MHCAppInfo, MHCCLIENT_SetMHCAppInfo, MHCCLIENT_CreateClient)
 * is provided by AppEngine_csacquisitionMock.
 */
class AppEngineCsAcquisitionMocks
    : public ::testing::NiceMock<AppEngine_csacquisitionMock>,
      public ::testing::NiceMock<AppEngine_periodicRebootMock>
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
        ::testing::Mock::VerifyAndClearExpectations(&GetInstance<AppEngine_periodicRebootMock>());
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

/**
* @Test Case Number: 10
* @brief: Test profile acquisition callback through stored MHC listener on
*         session acquired event.
* @details: Capture the listener stored by AquisitionStartProfile through the
*           MHCCLIENT_SetMHCAppInfo call made by CSACQUISITION_AcquisitionStart.
*           After client setup succeeds, invoke the captured listener with
*           AP_EV_MHC_CLIENT_SESSION_AC_ACQUIRED and a successful profile
*           session payload. Verify that the callback reaches
*           CSHandleAcquisitionInit, drives AcquireCSProfile, requests module
*           info, and then acquires the module.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCsAcquisitionTest,
    CSACQUISITION_AcquisitionStart_ProfileListenerSessionAcquiredTriggersAcquire_TestPositive)
{
    APPENG_MHC_CLIENT_LISTENER profile_listener = NULL;
    APPENG_MHC_SESSION_PAYLOAD session_payload = {
        APPENG_MHC_CLIENT_CS_PROFILE, TRUE};

    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
                CLIENT_GetCSProfileMHCAppInfo(_))
        .Times(1)
        .WillOnce(Return(OK));

    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
                MHCCLIENT_SetMHCAppInfo(APPENG_MHC_CLIENT_CS_PROFILE, _))
        .Times(1)
        .WillOnce(testing::Invoke(
            [&profile_listener](APPENG_MHC_CLIENT_ID, APPENG_MHC_APP_INFO *app_info) {
                profile_listener = app_info->listener;
                return OK;
            }));

    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
                MHCCLIENT_CreateClient(APPENG_MHC_CLIENT_CS_PROFILE))
        .Times(1)
        .WillOnce(Return(OK));

    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
                CLIENT_GetCSCampaignMHCAppInfo(_))
        .Times(1)
        .WillOnce(Return(ERROR));

    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
                MHCCLIENT_SetMHCAppInfo(APPENG_MHC_CLIENT_CS_CAMPAIGN, _))
        .Times(0);

    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
                MHCCLIENT_CreateClient(APPENG_MHC_CLIENT_CS_CAMPAIGN))
        .Times(0);

    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
                MHCCLIENT_GetModuleInfo(APPENG_MHC_CLIENT_CS_PROFILE, 0, 1, _, _))
        .Times(1)
        .WillOnce(testing::Invoke(
            [](ULONG, USHORT, USHORT, USHORT *total_count,
               APPENG_MHC_MODULE_INFO *module_info) {
                *total_count = 1;
                PopulateModuleInfo(module_info, 7, "csprofile.bin");
                return OK;
            }));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
                memset_s(testing::_, testing::_, testing::_, testing::_))
        .Times(2)
        .WillRepeatedly(testing::Invoke(
            [](void *dest, rsize_t destsz, int ch, rsize_t count)
            {
                memset(dest, ch, count);
                return 0;
            }));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
                strcpy_s(testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke(
            [](char *dest, rsize_t destsz, const char *src)
            {
                strcpy(dest, src);
                return 0;
            }));

    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
                MHCCLIENT_AcquireModule(APPENG_MHC_CLIENT_CS_PROFILE, _, _))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<2>((ULONG)0x1234),
            Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
                MHCCLIENT_GetModuleInfo(APPENG_MHC_CLIENT_CS_CAMPAIGN, 0, 1, _, _))
        .Times(0);

    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
                MHCCLIENT_AcquireModule(APPENG_MHC_CLIENT_CS_CAMPAIGN, _, _))
        .Times(0);

    CSACQUISITION_AcquisitionStart();

    ASSERT_NE(nullptr, profile_listener);
    profile_listener(AP_EV_MHC_CLIENT_SESSION_AC_ACQUIRED, &session_payload);
}

/**
* @Test Case Number: 11
* @brief: Test profile acquisition callback negative path on session acquired
*         event when module info retrieval fails.
* @details: Capture the profile listener during
*           CSACQUISITION_AcquisitionStart and invoke it with
*           AP_EV_MHC_CLIENT_SESSION_AC_ACQUIRED. Force
*           MHCCLIENT_GetModuleInfo to return ERROR so AcquireCSProfile fails
*           before MHCCLIENT_AcquireModule is reached.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCsAcquisitionTest,
    CSACQUISITION_AcquisitionStart_ProfileListenerSessionAcquiredModuleInfoFails_TestNegative)
{
    APPENG_MHC_CLIENT_LISTENER profile_listener = NULL;
    APPENG_MHC_SESSION_PAYLOAD session_payload = {
        APPENG_MHC_CLIENT_CS_PROFILE, TRUE};

    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
                CLIENT_GetCSProfileMHCAppInfo(_))
        .Times(1)
        .WillOnce(Return(OK));

    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
                MHCCLIENT_SetMHCAppInfo(APPENG_MHC_CLIENT_CS_PROFILE, _))
        .Times(1)
        .WillOnce(testing::Invoke(
            [&profile_listener](APPENG_MHC_CLIENT_ID, APPENG_MHC_APP_INFO *app_info) {
                profile_listener = app_info->listener;
                return OK;
            }));

    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
                MHCCLIENT_CreateClient(APPENG_MHC_CLIENT_CS_PROFILE))
        .Times(1)
        .WillOnce(Return(OK));

    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
                CLIENT_GetCSCampaignMHCAppInfo(_))
        .Times(1)
        .WillOnce(Return(ERROR));

    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
                MHCCLIENT_SetMHCAppInfo(APPENG_MHC_CLIENT_CS_CAMPAIGN, _))
        .Times(0);

    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
                MHCCLIENT_CreateClient(APPENG_MHC_CLIENT_CS_CAMPAIGN))
        .Times(0);

    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
                MHCCLIENT_GetModuleInfo(APPENG_MHC_CLIENT_CS_PROFILE, 0, 1, _, _))
        .Times(1)
        .WillOnce(Return(ERROR));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
                memset_s(testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke(
            [](void *dest, rsize_t destsz, int ch, rsize_t count)
            {
                memset(dest, ch, count);
                return 0;
            }));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
                strcpy_s(testing::_, testing::_, testing::_))
        .Times(0);

    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
                MHCCLIENT_AcquireModule(APPENG_MHC_CLIENT_CS_PROFILE, _, _))
        .Times(0);

    CSACQUISITION_AcquisitionStart();

    ASSERT_NE(nullptr, profile_listener);
    profile_listener(AP_EV_MHC_CLIENT_SESSION_AC_ACQUIRED, &session_payload);
}

/**
* @Test Case Number: 12
* @brief: Test campaign acquisition callback through stored MHC listener on
*         session version changed event.
* @details: Capture the listener stored by AquisitionStartCompaign through the
*           MHCCLIENT_SetMHCAppInfo call made by CSACQUISITION_AcquisitionStart.
*           After client setup succeeds, invoke the captured listener with
*           AP_EV_MHC_CLIENT_SESSION_VERSION_CHANGED and a successful campaign
*           session payload. Verify that the callback reaches
*           CSHandleVersionChanged, drives AcquireCSCampaign, requests module
*           info, and then acquires the module.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCsAcquisitionTest,
    CSACQUISITION_AcquisitionStart_CampaignListenerVersionChangedTriggersAcquire_TestPositive)
{
    APPENG_MHC_CLIENT_LISTENER campaign_listener = NULL;
    APPENG_MHC_SESSION_PAYLOAD session_payload = {
        APPENG_MHC_CLIENT_CS_CAMPAIGN, TRUE};

    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
                CLIENT_GetCSProfileMHCAppInfo(_))
        .Times(1)
        .WillOnce(Return(ERROR));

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
        .WillOnce(testing::Invoke(
            [&campaign_listener](APPENG_MHC_CLIENT_ID, APPENG_MHC_APP_INFO *app_info) {
                campaign_listener = app_info->listener;
                return OK;
            }));

    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
                MHCCLIENT_CreateClient(APPENG_MHC_CLIENT_CS_CAMPAIGN))
        .Times(1)
        .WillOnce(Return(OK));

    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
                MHCCLIENT_GetModuleInfo(APPENG_MHC_CLIENT_CS_CAMPAIGN, 0, 1, _, _))
        .Times(1)
        .WillOnce(testing::Invoke(
            [](ULONG, USHORT, USHORT, USHORT *total_count,
               APPENG_MHC_MODULE_INFO *module_info) {
                *total_count = 1;
                PopulateModuleInfo(module_info, 9, "cscampaign.bin");
                return OK;
            }));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
                memset_s(testing::_, testing::_, testing::_, testing::_))
        .Times(2)
        .WillRepeatedly(testing::Invoke(
            [](void *dest, rsize_t destsz, int ch, rsize_t count)
            {
                memset(dest, ch, count);
                return 0;
            }));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
                strcpy_s(testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke(
            [](char *dest, rsize_t destsz, const char *src)
            {
                strcpy(dest, src);
                return 0;
            }));

    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
                MHCCLIENT_AcquireModule(APPENG_MHC_CLIENT_CS_CAMPAIGN, _, _))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<2>((ULONG)0x5678),
            Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
                MHCCLIENT_GetModuleInfo(APPENG_MHC_CLIENT_CS_PROFILE, 0, 1, _, _))
        .Times(0);

    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
                MHCCLIENT_AcquireModule(APPENG_MHC_CLIENT_CS_PROFILE, _, _))
        .Times(0);

    CSACQUISITION_AcquisitionStart();

    ASSERT_NE(nullptr, campaign_listener);
    campaign_listener(AP_EV_MHC_CLIENT_SESSION_VERSION_CHANGED,
        &session_payload);
}

/**
* @Test Case Number: 13
* @brief: Test campaign acquisition callback negative path on session version
*         changed event when module info retrieval fails.
* @details: Capture the campaign listener during
*           CSACQUISITION_AcquisitionStart and invoke it with
*           AP_EV_MHC_CLIENT_SESSION_VERSION_CHANGED. Force
*           MHCCLIENT_GetModuleInfo to return ERROR so AcquireCSCampaign fails
*           before MHCCLIENT_AcquireModule is reached.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCsAcquisitionTest,
    CSACQUISITION_AcquisitionStart_CampaignListenerVersionChangedModuleInfoFails_TestNegative)
{
    APPENG_MHC_CLIENT_LISTENER campaign_listener = NULL;
    APPENG_MHC_SESSION_PAYLOAD session_payload = {
        APPENG_MHC_CLIENT_CS_CAMPAIGN, TRUE};

    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
                CLIENT_GetCSProfileMHCAppInfo(_))
        .Times(1)
        .WillOnce(Return(ERROR));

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
        .WillOnce(testing::Invoke(
            [&campaign_listener](APPENG_MHC_CLIENT_ID, APPENG_MHC_APP_INFO *app_info) {
                campaign_listener = app_info->listener;
                return OK;
            }));

    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
                MHCCLIENT_CreateClient(APPENG_MHC_CLIENT_CS_CAMPAIGN))
        .Times(1)
        .WillOnce(Return(OK));

    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
                MHCCLIENT_GetModuleInfo(APPENG_MHC_CLIENT_CS_CAMPAIGN, 0, 1, _, _))
        .Times(1)
        .WillOnce(Return(ERROR));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
                memset_s(testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke(
            [](void *dest, rsize_t destsz, int ch, rsize_t count)
            {
                memset(dest, ch, count);
                return 0;
            }));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
                strcpy_s(testing::_, testing::_, testing::_))
        .Times(0);

    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
                MHCCLIENT_AcquireModule(APPENG_MHC_CLIENT_CS_CAMPAIGN, _, _))
        .Times(0);

    CSACQUISITION_AcquisitionStart();

    ASSERT_NE(nullptr, campaign_listener);
    campaign_listener(AP_EV_MHC_CLIENT_SESSION_VERSION_CHANGED,
        &session_payload);
}

/**
* @Test Case Number: 14
* @brief: Test profile acquisition callback through stored MHC listener on
*         session version changed event.
* @details: Capture the listener stored by AquisitionStartProfile through the
*           MHCCLIENT_SetMHCAppInfo call made by CSACQUISITION_AcquisitionStart.
*           After client setup succeeds, invoke the captured listener with
*           AP_EV_MHC_CLIENT_SESSION_VERSION_CHANGED and a successful profile
*           module payload. Verify that the callback reaches
*           CSHandleVersionChanged, drives AcquireCSProfile, requests module
*           info, and then acquires the module.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCsAcquisitionTest,
    CSACQUISITION_AcquisitionStart_ProfileListenerVersionChangedTriggersAcquire_TestPositive)
{
    APPENG_MHC_CLIENT_LISTENER profile_listener = NULL;
    APPENG_MHC_MODULE_PAYLOAD module_payload = {
        APPENG_MHC_CLIENT_CS_PROFILE, 0, TRUE, 0, 0, NULL};

    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
                CLIENT_GetCSProfileMHCAppInfo(_))
        .Times(1)
        .WillOnce(Return(OK));

    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
                MHCCLIENT_SetMHCAppInfo(APPENG_MHC_CLIENT_CS_PROFILE, _))
        .Times(1)
        .WillOnce(testing::Invoke(
            [&profile_listener](APPENG_MHC_CLIENT_ID, APPENG_MHC_APP_INFO *app_info) {
                profile_listener = app_info->listener;
                return OK;
            }));

    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
                MHCCLIENT_CreateClient(APPENG_MHC_CLIENT_CS_PROFILE))
        .Times(1)
        .WillOnce(Return(OK));

    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
                CLIENT_GetCSCampaignMHCAppInfo(_))
        .Times(1)
        .WillOnce(Return(ERROR));

    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
                MHCCLIENT_SetMHCAppInfo(APPENG_MHC_CLIENT_CS_CAMPAIGN, _))
        .Times(0);

    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
                MHCCLIENT_CreateClient(APPENG_MHC_CLIENT_CS_CAMPAIGN))
        .Times(0);

    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
                MHCCLIENT_GetModuleInfo(APPENG_MHC_CLIENT_CS_PROFILE, 0, 1, _, _))
        .Times(1)
        .WillOnce(testing::Invoke(
            [](ULONG, USHORT, USHORT, USHORT *total_count,
               APPENG_MHC_MODULE_INFO *module_info) {
                *total_count = 1;
                PopulateModuleInfo(module_info, 11, "csprofile_vc.bin");
                return OK;
            }));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
                memset_s(testing::_, testing::_, testing::_, testing::_))
        .Times(2)
        .WillRepeatedly(testing::Invoke(
            [](void *dest, rsize_t destsz, int ch, rsize_t count)
            {
                memset(dest, ch, count);
                return 0;
            }));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
                strcpy_s(testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke(
            [](char *dest, rsize_t destsz, const char *src)
            {
                strcpy(dest, src);
                return 0;
            }));

    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
                MHCCLIENT_AcquireModule(APPENG_MHC_CLIENT_CS_PROFILE, _, _))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<2>((ULONG)0x9ABC),
            Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
                MHCCLIENT_GetModuleInfo(APPENG_MHC_CLIENT_CS_CAMPAIGN, 0, 1, _, _))
        .Times(0);

    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
                MHCCLIENT_AcquireModule(APPENG_MHC_CLIENT_CS_CAMPAIGN, _, _))
        .Times(0);

    CSACQUISITION_AcquisitionStart();

    ASSERT_NE(nullptr, profile_listener);
    profile_listener(AP_EV_MHC_CLIENT_SESSION_VERSION_CHANGED, &module_payload);
}

/**
* @Test Case Number: 15
* @brief: Test profile acquisition callback negative path on session version
*         changed event when module info retrieval fails.
* @details: Capture the profile listener during
*           CSACQUISITION_AcquisitionStart and invoke it with
*           AP_EV_MHC_CLIENT_SESSION_VERSION_CHANGED. Force
*           MHCCLIENT_GetModuleInfo to return ERROR so AcquireCSProfile fails
*           before MHCCLIENT_AcquireModule is reached.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCsAcquisitionTest,
    CSACQUISITION_AcquisitionStart_ProfileListenerVersionChangedModuleInfoFails_TestNegative)
{
    APPENG_MHC_CLIENT_LISTENER profile_listener = NULL;
    APPENG_MHC_MODULE_PAYLOAD module_payload = {
        APPENG_MHC_CLIENT_CS_PROFILE, 0, TRUE, 0, 0, NULL};

    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
                CLIENT_GetCSProfileMHCAppInfo(_))
        .Times(1)
        .WillOnce(Return(OK));

    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
                MHCCLIENT_SetMHCAppInfo(APPENG_MHC_CLIENT_CS_PROFILE, _))
        .Times(1)
        .WillOnce(testing::Invoke(
            [&profile_listener](APPENG_MHC_CLIENT_ID, APPENG_MHC_APP_INFO *app_info) {
                profile_listener = app_info->listener;
                return OK;
            }));

    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
                MHCCLIENT_CreateClient(APPENG_MHC_CLIENT_CS_PROFILE))
        .Times(1)
        .WillOnce(Return(OK));

    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
                CLIENT_GetCSCampaignMHCAppInfo(_))
        .Times(1)
        .WillOnce(Return(ERROR));

    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
                MHCCLIENT_SetMHCAppInfo(APPENG_MHC_CLIENT_CS_CAMPAIGN, _))
        .Times(0);

    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
                MHCCLIENT_CreateClient(APPENG_MHC_CLIENT_CS_CAMPAIGN))
        .Times(0);

    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
                MHCCLIENT_GetModuleInfo(APPENG_MHC_CLIENT_CS_PROFILE, 0, 1, _, _))
        .Times(1)
        .WillOnce(Return(ERROR));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
                memset_s(testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke(
            [](void *dest, rsize_t destsz, int ch, rsize_t count)
            {
                memset(dest, ch, count);
                return 0;
            }));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
                strcpy_s(testing::_, testing::_, testing::_))
        .Times(0);

    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
                MHCCLIENT_AcquireModule(APPENG_MHC_CLIENT_CS_PROFILE, _, _))
        .Times(0);

    CSACQUISITION_AcquisitionStart();

    ASSERT_NE(nullptr, profile_listener);
    profile_listener(AP_EV_MHC_CLIENT_SESSION_VERSION_CHANGED, &module_payload);
}

/**
* @Test Case Number: 16
* @brief: Test campaign acquisition callback through stored MHC listener on
*         session acquired event.
* @details: Capture the listener stored by AquisitionStartCompaign through the
*           MHCCLIENT_SetMHCAppInfo call made by CSACQUISITION_AcquisitionStart.
*           After client setup succeeds, invoke the captured listener with
*           AP_EV_MHC_CLIENT_SESSION_AC_ACQUIRED and a successful campaign
*           session payload. Verify that the callback reaches
*           CSHandleAcquisitionInit, drives AcquireCSCampaign, requests module
*           info, and then acquires the module.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCsAcquisitionTest,
    CSACQUISITION_AcquisitionStart_CampaignListenerSessionAcquiredTriggersAcquire_TestPositive)
{
    APPENG_MHC_CLIENT_LISTENER campaign_listener = NULL;
    APPENG_MHC_SESSION_PAYLOAD session_payload = {
        APPENG_MHC_CLIENT_CS_CAMPAIGN, TRUE};

    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
                CLIENT_GetCSProfileMHCAppInfo(_))
        .Times(1)
        .WillOnce(Return(ERROR));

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
        .WillOnce(testing::Invoke(
            [&campaign_listener](APPENG_MHC_CLIENT_ID, APPENG_MHC_APP_INFO *app_info) {
                campaign_listener = app_info->listener;
                return OK;
            }));

    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
                MHCCLIENT_CreateClient(APPENG_MHC_CLIENT_CS_CAMPAIGN))
        .Times(1)
        .WillOnce(Return(OK));

    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
                MHCCLIENT_GetModuleInfo(APPENG_MHC_CLIENT_CS_CAMPAIGN, 0, 1, _, _))
        .Times(1)
        .WillOnce(testing::Invoke(
            [](ULONG, USHORT, USHORT, USHORT *total_count,
               APPENG_MHC_MODULE_INFO *module_info) {
                *total_count = 1;
                PopulateModuleInfo(module_info, 13, "cscampaign_ac.bin");
                return OK;
            }));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
                memset_s(testing::_, testing::_, testing::_, testing::_))
        .Times(2)
        .WillRepeatedly(testing::Invoke(
            [](void *dest, rsize_t destsz, int ch, rsize_t count)
            {
                memset(dest, ch, count);
                return 0;
            }));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
                strcpy_s(testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke(
            [](char *dest, rsize_t destsz, const char *src)
            {
                strcpy(dest, src);
                return 0;
            }));

    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
                MHCCLIENT_AcquireModule(APPENG_MHC_CLIENT_CS_CAMPAIGN, _, _))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<2>((ULONG)0xDEF0),
            Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
                MHCCLIENT_GetModuleInfo(APPENG_MHC_CLIENT_CS_PROFILE, 0, 1, _, _))
        .Times(0);

    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
                MHCCLIENT_AcquireModule(APPENG_MHC_CLIENT_CS_PROFILE, _, _))
        .Times(0);

    CSACQUISITION_AcquisitionStart();

    ASSERT_NE(nullptr, campaign_listener);
    campaign_listener(AP_EV_MHC_CLIENT_SESSION_AC_ACQUIRED, &session_payload);
}

/**
* @Test Case Number: 17
* @brief: Test campaign acquisition callback negative path on session acquired
*         event when module info retrieval fails.
* @details: Capture the campaign listener during
*           CSACQUISITION_AcquisitionStart and invoke it with
*           AP_EV_MHC_CLIENT_SESSION_AC_ACQUIRED. Force
*           MHCCLIENT_GetModuleInfo to return ERROR so AcquireCSCampaign fails
*           before MHCCLIENT_AcquireModule is reached.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCsAcquisitionTest,
    CSACQUISITION_AcquisitionStart_CampaignListenerSessionAcquiredModuleInfoFails_TestNegative)
{
    APPENG_MHC_CLIENT_LISTENER campaign_listener = NULL;
    APPENG_MHC_SESSION_PAYLOAD session_payload = {
        APPENG_MHC_CLIENT_CS_CAMPAIGN, TRUE};

    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
                CLIENT_GetCSProfileMHCAppInfo(_))
        .Times(1)
        .WillOnce(Return(ERROR));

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
        .WillOnce(testing::Invoke(
            [&campaign_listener](APPENG_MHC_CLIENT_ID, APPENG_MHC_APP_INFO *app_info) {
                campaign_listener = app_info->listener;
                return OK;
            }));

    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
                MHCCLIENT_CreateClient(APPENG_MHC_CLIENT_CS_CAMPAIGN))
        .Times(1)
        .WillOnce(Return(OK));

    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
                MHCCLIENT_GetModuleInfo(APPENG_MHC_CLIENT_CS_CAMPAIGN, 0, 1, _, _))
        .Times(1)
        .WillOnce(Return(ERROR));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
                memset_s(testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke(
            [](void *dest, rsize_t destsz, int ch, rsize_t count)
            {
                memset(dest, ch, count);
                return 0;
            }));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
                strcpy_s(testing::_, testing::_, testing::_))
        .Times(0);

    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
                MHCCLIENT_AcquireModule(APPENG_MHC_CLIENT_CS_CAMPAIGN, _, _))
        .Times(0);

    CSACQUISITION_AcquisitionStart();

    ASSERT_NE(nullptr, campaign_listener);
    campaign_listener(AP_EV_MHC_CLIENT_SESSION_AC_ACQUIRED, &session_payload);
}

}  // namespace
