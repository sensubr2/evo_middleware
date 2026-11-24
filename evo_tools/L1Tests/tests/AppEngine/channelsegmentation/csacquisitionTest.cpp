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
#include "cscampaignMock.h"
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
 * Combined acquisition mocks, including the Campaign file reader used when
 * module completion delegates processing to the Campaign module.
 */
class AppEngineCsAcquisitionMocks
    : public ::testing::NiceMock<AppEngine_csacquisitionMock>,
      public ::testing::NiceMock<AppEngine_periodicRebootMock>,
      public ::testing::NiceMock<AppEngine_cscampaignMock>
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
        CSACQUISITION_ResetForTest();
        ON_CALL(GetInstance<AppEngine_csacquisitionMock>(), CSPROFILE_ProcessPendingUpdates())
            .WillByDefault(Return(OK));
        ON_CALL(GetInstance<AppEngine_csacquisitionMock>(), CSPROFILE_GenerateProfileIdList())
            .WillByDefault(testing::Invoke([]() { CSACQUISITION_ProfileProcessingComplete(); }));
        ON_CALL(GetInstance<AppEngine_periodicRebootMock>(), memset_s(_, _, _, _))
            .WillByDefault(testing::Invoke([](void *dest, rsize_t, int value, rsize_t size) {
                memset(dest, value, size);
                return 0;
            }));
        ON_CALL(GetInstance<AppEngine_csacquisitionMock>(), CSUTIL_CreateFileStoragePath(_, _, _))
            .WillByDefault(testing::Invoke([](STORAGE_FILE_SYSTEM_TYPE, UBYTE *name, UBYTE *path) {
                strcpy(reinterpret_cast<char *>(path), reinterpret_cast<const char *>(name));
            }));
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
        CSACQUISITION_ResetForTest();
    }

    APPENG_MHC_CLIENT_LISTENER profile_listener = NULL;

    void StartProfile()
    {
        EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(), CLIENT_GetCSProfileMHCAppInfo(_))
            .WillOnce(Return(OK));
        EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(), CLIENT_GetCSCampaignMHCAppInfo(_))
            .WillOnce(Return(ERROR));
        EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(), MHCCLIENT_SetMHCAppInfo(APPENG_MHC_CLIENT_CS_PROFILE, _))
            .WillOnce(testing::Invoke([this](APPENG_MHC_CLIENT_ID, APPENG_MHC_APP_INFO *info) -> STATUS {
                profile_listener = info->listener;
                return OK;
            }));
        EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(), MHCCLIENT_CreateClient(APPENG_MHC_CLIENT_CS_PROFILE))
            .WillOnce(Return(OK));
        CSACQUISITION_AcquisitionStart();
        ASSERT_NE(nullptr, profile_listener);
    }

    void ExpectProfile(UBYTE version, ULONG handle)
    {
        EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
            MHCCLIENT_GetModuleInfo(APPENG_MHC_CLIENT_CS_PROFILE, 0, 1, _, _))
            .WillOnce(testing::Invoke([version](ULONG, USHORT, USHORT, USHORT *count,
                APPENG_MHC_MODULE_INFO *info) -> STATUS {
                *count = 1;
                PopulateModuleInfo(info, version, PROFILE_BINARY_FILE);
                return OK;
            }));
        EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(), MHCCLIENT_AcquireModule(APPENG_MHC_CLIENT_CS_PROFILE, _, _))
            .WillOnce(testing::DoAll(testing::SetArgPointee<2>(handle), Return(OK)));
    }
};

/**************************************************************************************************
* Unit Test functions for CSACQUISITION_AcquisitionStart
**************************************************************************************************/

TEST_F(AppEngineCsAcquisitionTest, ClientStateIsIndependentAndFailedLookupRetainsAcquiredModule)
{
    APPENG_MHC_CLIENT_LISTENER profile_listener = NULL;
    APPENG_MHC_CLIENT_LISTENER campaign_listener = NULL;
    APPENG_MHC_SESSION_PAYLOAD profile_session = {APPENG_MHC_CLIENT_CS_PROFILE, TRUE};
    APPENG_MHC_SESSION_PAYLOAD campaign_session = {APPENG_MHC_CLIENT_CS_CAMPAIGN, TRUE};
    APPENG_MHC_MODULE_PAYLOAD profile_module = {
        APPENG_MHC_CLIENT_CS_PROFILE, 0x1234, TRUE, 0, 0, NULL};
    APPENG_MHC_MODULE_PAYLOAD campaign_module = {
        APPENG_MHC_CLIENT_CS_CAMPAIGN, 0x5678, TRUE, 0, 0, NULL};

    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(), CLIENT_GetCSProfileMHCAppInfo(_))
        .WillOnce(Return(OK));
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(), CLIENT_GetCSCampaignMHCAppInfo(_))
        .WillOnce(Return(OK));
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(), MHCCLIENT_SetMHCAppInfo(_, _))
        .Times(2).WillRepeatedly(testing::Invoke(
            [&](APPENG_MHC_CLIENT_ID client, APPENG_MHC_APP_INFO *info) -> STATUS {
                if (client == APPENG_MHC_CLIENT_CS_PROFILE) { profile_listener = info->listener; }
                else { campaign_listener = info->listener; }
                return OK;
            }));
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(), MHCCLIENT_CreateClient(_))
        .Times(2).WillRepeatedly(Return(OK));
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(), memset_s(_, _, _, _))
        .Times(3).WillRepeatedly(testing::Invoke(
            [](void *dest, rsize_t, int value, rsize_t count) {
                memset(dest, value, count);
                return 0;
            }));
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(), strcpy_s(_, _, _)).Times(0);
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
        MHCCLIENT_GetModuleInfo(APPENG_MHC_CLIENT_CS_PROFILE, 0, 1, _, _))
        .WillOnce(testing::Invoke(
            [](ULONG, USHORT, USHORT, USHORT *count, APPENG_MHC_MODULE_INFO *info) -> STATUS {
                *count = 1;
                PopulateModuleInfo(info, 7, PROFILE_BINARY_FILE);
                return OK;
            }));
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
        MHCCLIENT_GetModuleInfo(APPENG_MHC_CLIENT_CS_CAMPAIGN, 0, 1, _, _))
        .WillOnce(testing::Invoke(
            [](ULONG, USHORT, USHORT, USHORT *count, APPENG_MHC_MODULE_INFO *info) -> STATUS {
                *count = 1;
                PopulateModuleInfo(info, 8, CAMPAIGN_BINARY_FILE);
                return OK;
            }))
        .WillOnce(testing::Invoke(
            [](ULONG, USHORT, USHORT, USHORT *, APPENG_MHC_MODULE_INFO *info) -> STATUS {
                PopulateModuleInfo(info, 9, "failed-candidate.dat");
                return ERROR;
            }));
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(), MHCCLIENT_AcquireModule(_, _, _))
        .Times(2).WillRepeatedly(testing::Invoke(
            [](ULONG client, UBYTE *name, ULONG *handle) -> STATUS {
                const bool profile = client == APPENG_MHC_CLIENT_CS_PROFILE;
                EXPECT_STREQ(profile ? PROFILE_BINARY_FILE : CAMPAIGN_BINARY_FILE,
                    reinterpret_cast<const char *>(name));
                *handle = profile ? 0x1234 : 0x5678;
                return OK;
            }));
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(), CSPROFILE_GenerateProfileIdList())
        .Times(1);
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(), CSUTIL_CreateFileStoragePath(_, _, _))
        .Times(2).WillRepeatedly(testing::Invoke(
            [](STORAGE_FILE_SYSTEM_TYPE type, UBYTE *name, UBYTE *path) {
                EXPECT_EQ(STORAGE_FILE_SYSTEM_RAM, type);
                strcpy(reinterpret_cast<char *>(path), reinterpret_cast<const char *>(name));
            }));
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(), APPBASE_OFSDelete(_))
        .Times(2).WillRepeatedly(testing::Invoke(
            [](const UBYTE *path) -> STATUS {
                EXPECT_TRUE(strcmp(reinterpret_cast<const char *>(path), PROFILE_BINARY_FILE) == 0 ||
                    strcmp(reinterpret_cast<const char *>(path), CAMPAIGN_BINARY_FILE) == 0);
                return OK;
            }));
    EXPECT_CALL(GetInstance<AppEngine_cscampaignMock>(),
        CSUTIL_GetFileData(CsUtilPathEq(CS_CAMPAIGN_RAM_PATH), _, _))
        .WillOnce(Return(NOT_OK));
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
        MHCCLIENT_DeleteModuleSync(APPENG_MHC_CLIENT_CS_PROFILE, 0x1234)).WillOnce(Return(OK));
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
        MHCCLIENT_DeleteModule(APPENG_MHC_CLIENT_CS_CAMPAIGN, 0x5678)).WillOnce(Return(OK));

    CSACQUISITION_AcquisitionStart();
    ASSERT_NE(nullptr, profile_listener);
    ASSERT_NE(nullptr, campaign_listener);
    profile_listener(AP_EV_MHC_CLIENT_SESSION_AC_ACQUIRED, &profile_session);
    campaign_listener(AP_EV_MHC_CLIENT_SESSION_AC_ACQUIRED, &campaign_session);
    campaign_listener(AP_EV_MHC_CLIENT_SESSION_VERSION_CHANGED, &campaign_module);
    profile_listener(AP_EV_MHC_CLIENT_MODULE_ACQUIRE, &profile_module);
    campaign_listener(AP_EV_MHC_CLIENT_MODULE_ACQUIRE, &campaign_module);
}

TEST_F(AppEngineCsAcquisitionTest, LatestPendingWaitsForProcessingThenSyncReleaseAndFileCleanup)
{
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(), CSPROFILE_ProcessPendingUpdates()).Times(0);
    StartProfile();
    ExpectProfile(7, 0x1234);
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(), CSPROFILE_GenerateProfileIdList())
        .WillOnce(testing::Invoke([]() {}));
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(), MHCCLIENT_DeleteModule(_, _)).Times(0);
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(), MHCCLIENT_DeleteModuleSync(_, _)).Times(0);
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(), APPBASE_OFSDelete(_)).Times(0);
    APPENG_MHC_SESSION_PAYLOAD session = {APPENG_MHC_CLIENT_CS_PROFILE, TRUE};
    APPENG_MHC_MODULE_PAYLOAD acquired = {APPENG_MHC_CLIENT_CS_PROFILE, 0x1234, TRUE, 0, 0, NULL};
    profile_listener(AP_EV_MHC_CLIENT_SESSION_AC_ACQUIRED, &session);
    profile_listener(AP_EV_MHC_CLIENT_SESSION_VERSION_CHANGED, &session);
    profile_listener(AP_EV_MHC_CLIENT_SESSION_VERSION_CHANGED, &session);
    EXPECT_TRUE(CSACQUISITION_HasPendingProfileForTest());
    profile_listener(AP_EV_MHC_CLIENT_MODULE_ACQUIRE, &acquired);
    profile_listener(AP_EV_MHC_CLIENT_MODULE_ACQUIRE, &acquired);
    EXPECT_TRUE(CSACQUISITION_ProfileBusyForTest());
    ::testing::Mock::VerifyAndClearExpectations(&GetInstance<AppEngine_csacquisitionMock>());
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(), CSPROFILE_ProcessPendingUpdates()).Times(0);
    {
        testing::InSequence cleanup_order;
        EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(), MHCCLIENT_DeleteModuleSync(APPENG_MHC_CLIENT_CS_PROFILE, 0x1234))
            .WillOnce(Return(OK));
        EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(), APPBASE_OFSDelete(_)).WillOnce(Return(OK));
        ExpectProfile(9, 0x5678);
    }
    ASSERT_EQ(OK, CSACQUISITION_ProfileProcessingComplete());
    EXPECT_TRUE(CSACQUISITION_ProfileBusyForTest());
    EXPECT_FALSE(CSACQUISITION_HasPendingProfileForTest());
    EXPECT_TRUE(CSACQUISITION_ProfileUpdatePending());
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(), APPBASE_OFSDelete(_)).Times(0);
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(), CSPROFILE_GenerateProfileIdList()).Times(0);
    profile_listener(AP_EV_MHC_CLIENT_MODULE_ACQUIRE, &acquired);
}

TEST_F(AppEngineCsAcquisitionTest, CachedUpdateWakeupRunsOnlyAfterSyncAndFileCleanup)
{
    StartProfile();
    ExpectProfile(7, 0x1234);
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(), CSPROFILE_GenerateProfileIdList())
        .WillOnce(testing::Invoke([]() {}));
    APPENG_MHC_SESSION_PAYLOAD session = {APPENG_MHC_CLIENT_CS_PROFILE, TRUE};
    APPENG_MHC_MODULE_PAYLOAD acquired = {APPENG_MHC_CLIENT_CS_PROFILE, 0x1234, TRUE, 0, 0, NULL};
    profile_listener(AP_EV_MHC_CLIENT_SESSION_AC_ACQUIRED, &session);
    profile_listener(AP_EV_MHC_CLIENT_MODULE_ACQUIRE, &acquired);
    ASSERT_TRUE(CSACQUISITION_ProfileUpdatePending());
    {
        testing::InSequence terminal_order;
        EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(), MHCCLIENT_DeleteModuleSync(APPENG_MHC_CLIENT_CS_PROFILE, 0x1234))
            .WillOnce(Return(OK));
        EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(), APPBASE_OFSDelete(_)).WillOnce(Return(OK));
        EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(), CSPROFILE_ProcessPendingUpdates())
            .WillOnce(testing::Invoke([]() -> STATUS {
                EXPECT_FALSE(CSACQUISITION_ProfileUpdatePending());
                return OK;
            }));
    }
    EXPECT_EQ(OK, CSACQUISITION_ProfileProcessingComplete());
}

TEST_F(AppEngineCsAcquisitionTest, CachedUpdateWakeupFailureIsReturnedWithoutReleasingTwice)
{
    StartProfile();
    ExpectProfile(7, 0x1234);
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(), CSPROFILE_GenerateProfileIdList())
        .WillOnce(testing::Invoke([]() {}));
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(), MHCCLIENT_DeleteModuleSync(APPENG_MHC_CLIENT_CS_PROFILE, 0x1234))
        .WillOnce(Return(OK));
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(), APPBASE_OFSDelete(_)).WillOnce(Return(OK));
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(), CSPROFILE_ProcessPendingUpdates())
        .WillOnce(Return(NOT_OK));
    APPENG_MHC_SESSION_PAYLOAD session = {APPENG_MHC_CLIENT_CS_PROFILE, TRUE};
    APPENG_MHC_MODULE_PAYLOAD acquired = {APPENG_MHC_CLIENT_CS_PROFILE, 0x1234, TRUE, 0, 0, NULL};
    profile_listener(AP_EV_MHC_CLIENT_SESSION_AC_ACQUIRED, &session);
    profile_listener(AP_EV_MHC_CLIENT_MODULE_ACQUIRE, &acquired);
    EXPECT_EQ(NOT_OK, CSACQUISITION_ProfileProcessingComplete());
    EXPECT_FALSE(CSACQUISITION_ProfileBusyForTest());
    EXPECT_FALSE(CSACQUISITION_ProfileUpdatePending());
}

TEST_F(AppEngineCsAcquisitionTest, InlineCompletionReleasesOnlyAfterGenerationReturns)
{
    StartProfile();
    ExpectProfile(7, 0x1234);
    bool generation_finished = false;
    bool released = false;
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(), CSPROFILE_GenerateProfileIdList())
        .WillOnce(testing::Invoke([&]() {
            EXPECT_EQ(OK, CSACQUISITION_ProfileProcessingComplete());
            EXPECT_FALSE(released);
            generation_finished = true;
        }));
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(), MHCCLIENT_DeleteModuleSync(APPENG_MHC_CLIENT_CS_PROFILE, 0x1234))
        .WillOnce(testing::Invoke([&](ULONG, ULONG) -> STATUS {
            EXPECT_TRUE(generation_finished);
            released = true;
            return OK;
        }));
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(), APPBASE_OFSDelete(_))
        .WillOnce(testing::Invoke([&](const UBYTE *) -> STATUS {
            EXPECT_TRUE(released);
            return OK;
        }));
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(), MHCCLIENT_DeleteModule(_, _)).Times(0);
    APPENG_MHC_SESSION_PAYLOAD session = {APPENG_MHC_CLIENT_CS_PROFILE, TRUE};
    APPENG_MHC_MODULE_PAYLOAD acquired = {APPENG_MHC_CLIENT_CS_PROFILE, 0x1234, TRUE, 0, 0, NULL};
    profile_listener(AP_EV_MHC_CLIENT_SESSION_AC_ACQUIRED, &session);
    profile_listener(AP_EV_MHC_CLIENT_MODULE_ACQUIRE, &acquired);
    EXPECT_FALSE(CSACQUISITION_ProfileBusyForTest());
    EXPECT_FALSE(CSACQUISITION_HasPendingProfileForTest());
    ::testing::Mock::VerifyAndClearExpectations(&GetInstance<AppEngine_csacquisitionMock>());
}

TEST_F(AppEngineCsAcquisitionTest, SyncAndFileErrorsRetainOwnershipWithoutDeletingTheModuleTwice)
{
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(), CSPROFILE_ProcessPendingUpdates()).Times(0);
    StartProfile();
    ExpectProfile(7, 0x1234);
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(), MHCCLIENT_DeleteModuleSync(APPENG_MHC_CLIENT_CS_PROFILE, 0x1234))
        .WillOnce(Return(NOT_OK));
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(), APPBASE_OFSDelete(_)).Times(0);
    APPENG_MHC_SESSION_PAYLOAD session = {APPENG_MHC_CLIENT_CS_PROFILE, TRUE};
    APPENG_MHC_MODULE_PAYLOAD acquired = {APPENG_MHC_CLIENT_CS_PROFILE, 0x1234, TRUE, 0, 0, NULL};
    profile_listener(AP_EV_MHC_CLIENT_SESSION_AC_ACQUIRED, &session);
    profile_listener(AP_EV_MHC_CLIENT_MODULE_ACQUIRE, &acquired);
    EXPECT_TRUE(CSACQUISITION_ProfileBusyForTest());
    ::testing::Mock::VerifyAndClearExpectations(&GetInstance<AppEngine_csacquisitionMock>());
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(), CSPROFILE_ProcessPendingUpdates()).Times(0);
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(), MHCCLIENT_DeleteModuleSync(APPENG_MHC_CLIENT_CS_PROFILE, 0x1234))
        .WillOnce(Return(OK));
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(), APPBASE_OFSDelete(_))
        .WillOnce(Return(NOT_OK));
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(), MHCCLIENT_GetModuleInfo(_, _, _, _, _)).Times(0);
    profile_listener(AP_EV_MHC_CLIENT_SESSION_VERSION_CHANGED, &session);
    EXPECT_TRUE(CSACQUISITION_ProfileBusyForTest());
    EXPECT_TRUE(CSACQUISITION_HasPendingProfileForTest());
    ::testing::Mock::VerifyAndClearExpectations(&GetInstance<AppEngine_csacquisitionMock>());
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(), CSPROFILE_ProcessPendingUpdates()).Times(0);
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(), MHCCLIENT_DeleteModuleSync(_, _)).Times(0);
    {
        testing::InSequence file_cleanup_before_acquire;
        EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(), APPBASE_OFSDelete(_)).WillOnce(Return(OK));
        ExpectProfile(13, 0x5678);
    }
    profile_listener(AP_EV_MHC_CLIENT_SESSION_VERSION_CHANGED, &session);
    EXPECT_FALSE(CSACQUISITION_HasPendingProfileForTest());
}

TEST_F(AppEngineCsAcquisitionTest, FailedAcquisitionRetriesOnceWithoutReleasingAndLaterSuccessProcessesNormally)
{
    StartProfile();
    ExpectProfile(7, 0x1234);
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(), CSPROFILE_GenerateProfileIdList()).Times(0);
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(), APPBASE_OFSDelete(_)).Times(0);
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(), MHCCLIENT_DeleteModuleSync(_, _)).Times(0);
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(), MHCCLIENT_DeleteModule(_, _)).Times(0);
    APPENG_MHC_SESSION_PAYLOAD session = {APPENG_MHC_CLIENT_CS_PROFILE, TRUE};
    APPENG_MHC_MODULE_PAYLOAD acquired = {APPENG_MHC_CLIENT_CS_PROFILE, 0x1234, FALSE, 0, 0, NULL};
    profile_listener(AP_EV_MHC_CLIENT_SESSION_AC_ACQUIRED, &session);
    ExpectProfile(9, 0x5678);
    profile_listener(AP_EV_MHC_CLIENT_MODULE_ACQUIRE, &acquired);
    EXPECT_FALSE(CSACQUISITION_HasPendingProfileForTest());
    EXPECT_TRUE(CSACQUISITION_ProfileBusyForTest());
    acquired.handle = 0x5678;
    ExpectProfile(10, 0x9ABC);
    profile_listener(AP_EV_MHC_CLIENT_MODULE_ACQUIRE, &acquired);
    EXPECT_FALSE(CSACQUISITION_HasPendingProfileForTest());
    EXPECT_TRUE(CSACQUISITION_ProfileBusyForTest());
    ::testing::Mock::VerifyAndClearExpectations(&GetInstance<AppEngine_csacquisitionMock>());
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(), CSPROFILE_GenerateProfileIdList()).Times(1);
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(), MHCCLIENT_DeleteModuleSync(APPENG_MHC_CLIENT_CS_PROFILE, 0x9ABC))
        .WillOnce(Return(OK));
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(), APPBASE_OFSDelete(_)).WillOnce(Return(OK));
    acquired.handle = 0x9ABC;
    acquired.request_status = TRUE;
    profile_listener(AP_EV_MHC_CLIENT_MODULE_ACQUIRE, &acquired);
    EXPECT_FALSE(CSACQUISITION_ProfileBusyForTest());
    EXPECT_FALSE(CSACQUISITION_HasPendingProfileForTest());
}

TEST_F(AppEngineCsAcquisitionTest, FailedAcquisitionRetryLookupFailureKeepsPendingWithoutAnInlineLoop)
{
    StartProfile();
    ExpectProfile(7, 0x1234);
    APPENG_MHC_SESSION_PAYLOAD session = {APPENG_MHC_CLIENT_CS_PROFILE, TRUE};
    APPENG_MHC_MODULE_PAYLOAD acquired = {APPENG_MHC_CLIENT_CS_PROFILE, 0x1234, FALSE, 0, 0, NULL};
    profile_listener(AP_EV_MHC_CLIENT_SESSION_AC_ACQUIRED, &session);
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(), MHCCLIENT_GetModuleInfo(_, _, _, _, _))
        .WillOnce(Return(NOT_OK));
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(), MHCCLIENT_AcquireModule(_, _, _)).Times(0);
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(), MHCCLIENT_DeleteModuleSync(_, _)).Times(0);
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(), APPBASE_OFSDelete(_)).Times(0);
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(), CSPROFILE_GenerateProfileIdList()).Times(0);
    profile_listener(AP_EV_MHC_CLIENT_MODULE_ACQUIRE, &acquired);
    EXPECT_TRUE(CSACQUISITION_HasPendingProfileForTest());
    EXPECT_FALSE(CSACQUISITION_ProfileBusyForTest());
    profile_listener(AP_EV_MHC_CLIENT_MODULE_ACQUIRE, &acquired);
    ::testing::Mock::VerifyAndClearExpectations(&GetInstance<AppEngine_csacquisitionMock>());
    ExpectProfile(9, 0x5678);
    profile_listener(AP_EV_MHC_CLIENT_SESSION_VERSION_CHANGED, &session);
    EXPECT_FALSE(CSACQUISITION_HasPendingProfileForTest());
    EXPECT_TRUE(CSACQUISITION_ProfileBusyForTest());
}

TEST_F(AppEngineCsAcquisitionTest, ActiveProfileWorkDefersReadingANewlyAcquiredFile)
{
    StartProfile();
    ExpectProfile(7, 0x1234);
    BOOLEAN processing = FALSE;
    ON_CALL(GetInstance<AppEngine_csacquisitionMock>(), CSPROFILE_IsProcessing())
        .WillByDefault(testing::Invoke([&]() -> BOOLEAN { return processing; }));
    APPENG_MHC_SESSION_PAYLOAD session = {APPENG_MHC_CLIENT_CS_PROFILE, TRUE};
    APPENG_MHC_MODULE_PAYLOAD acquired = {APPENG_MHC_CLIENT_CS_PROFILE, 0x1234, TRUE, 0, 0, NULL};
    profile_listener(AP_EV_MHC_CLIENT_SESSION_AC_ACQUIRED, &session);
    processing = TRUE;
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(), CSPROFILE_GenerateProfileIdList()).Times(0);
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(), MHCCLIENT_DeleteModuleSync(_, _)).Times(0);
    profile_listener(AP_EV_MHC_CLIENT_MODULE_ACQUIRE, &acquired);
    ::testing::Mock::VerifyAndClearExpectations(&GetInstance<AppEngine_csacquisitionMock>());
    processing = FALSE;
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(), CSPROFILE_GenerateProfileIdList()).Times(1);
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(), MHCCLIENT_DeleteModuleSync(APPENG_MHC_CLIENT_CS_PROFILE, 0x1234))
        .WillOnce(Return(OK));
    EXPECT_EQ(OK, CSACQUISITION_ProfileProcessingComplete());
    ON_CALL(GetInstance<AppEngine_csacquisitionMock>(), CSPROFILE_IsProcessing()).WillByDefault(Return(FALSE));
}

TEST_F(AppEngineCsAcquisitionTest, EmptyLatestLookupKeepsPendingIntentForALaterEvent)
{
    StartProfile();
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(), MHCCLIENT_GetModuleInfo(_, _, _, _, _))
        .WillOnce(Return(OK));
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(), MHCCLIENT_AcquireModule(_, _, _)).Times(0);
    APPENG_MHC_SESSION_PAYLOAD session = {APPENG_MHC_CLIENT_CS_PROFILE, TRUE};
    profile_listener(AP_EV_MHC_CLIENT_SESSION_AC_ACQUIRED, &session);
    EXPECT_TRUE(CSACQUISITION_HasPendingProfileForTest());
    EXPECT_FALSE(CSACQUISITION_ProfileBusyForTest());
    EXPECT_TRUE(CSACQUISITION_ProfileUpdatePending());
    ::testing::Mock::VerifyAndClearExpectations(&GetInstance<AppEngine_csacquisitionMock>());
    ExpectProfile(9, 0x1234);
    profile_listener(AP_EV_MHC_CLIENT_SESSION_VERSION_CHANGED, &session);
    EXPECT_FALSE(CSACQUISITION_HasPendingProfileForTest());
}

TEST_F(AppEngineCsAcquisitionTest, OpenFailuresKeepPendingAndReleaseAnyReturnedHandle)
{
    StartProfile();
    APPENG_MHC_SESSION_PAYLOAD session = {APPENG_MHC_CLIENT_CS_PROFILE, TRUE};
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(), MHCCLIENT_GetModuleInfo(_, _, _, _, _))
        .Times(2).WillRepeatedly(testing::Invoke([](ULONG, USHORT, USHORT, USHORT *count,
            APPENG_MHC_MODULE_INFO *info) -> STATUS {
            *count = 1;
            PopulateModuleInfo(info, 9, PROFILE_BINARY_FILE);
            return OK;
        }));
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(), MHCCLIENT_AcquireModule(_, _, _))
        .WillOnce(testing::DoAll(testing::SetArgPointee<2>((ULONG)MHC_API_INVALID_HANDLE), Return(OK)))
        .WillOnce(testing::DoAll(testing::SetArgPointee<2>((ULONG)0x1234), Return(NOT_OK)));
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(), MHCCLIENT_DeleteModuleSync(APPENG_MHC_CLIENT_CS_PROFILE, 0x1234))
        .WillOnce(Return(OK));
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(), CSPROFILE_GenerateProfileIdList()).Times(0);
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(), APPBASE_OFSDelete(_)).Times(0);
    profile_listener(AP_EV_MHC_CLIENT_SESSION_AC_ACQUIRED, &session);
    EXPECT_TRUE(CSACQUISITION_HasPendingProfileForTest());
    EXPECT_FALSE(CSACQUISITION_ProfileBusyForTest());
    profile_listener(AP_EV_MHC_CLIENT_SESSION_VERSION_CHANGED, &session);
    EXPECT_FALSE(CSACQUISITION_ProfileBusyForTest());
    EXPECT_TRUE(CSACQUISITION_HasPendingProfileForTest());
    ExpectProfile(11, 0x5678);
    profile_listener(AP_EV_MHC_CLIENT_SESSION_VERSION_CHANGED, &session);
    EXPECT_FALSE(CSACQUISITION_HasPendingProfileForTest());
}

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
        .Times(1)
        .WillRepeatedly(testing::Invoke(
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
        .Times(0);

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
        .Times(1)
        .WillRepeatedly(testing::Invoke(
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
        .Times(0);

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
        .Times(1)
        .WillRepeatedly(testing::Invoke(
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
        .Times(0);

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
        .Times(1)
        .WillRepeatedly(testing::Invoke(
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
        .Times(0);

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
