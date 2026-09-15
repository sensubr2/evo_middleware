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
 * @Created date - 27-07-2026
 *
 * @brief This file contains the Test case implementation for the
    AppEngine/code/channelsegmentation/code/channelsegmentation.c file. It has
    UNIT test cases for the public interfaces of the channel segmentation main
    module: ENGAPICSGetSwitchedServiceInfo, ENGAPICSRegisterTunebackStatusListener,
    ENGAPICSSetSwitchedServiceData, ENGAPICSGetDiagnosticsInfo, CS_HandleStartLive,
    CS_HandleCardStaus and CS_HandleStreamEvent.
 */

#include "channelsegmentationMock.h"
#include "csacquisitionMock.h"
#include "cscampaignMock.h"
#include "csprofileMock.h"
#include "dvbsimMock.h"
#include "periodicrebootMock.h"

/* Spy flags set by the stub listeners so tests can assert which registered
 * listener actually received the tune-back callback. */
static bool g_listener_one_called = false;
static bool g_listener_two_called = false;

/* Stub listener functions for registration testing */
static void StubListenerOne(_in_ LOCATOR *serv_loc)
{
    (void)serv_loc;
    g_listener_one_called = true;
}

static void StubListenerTwo(_in_ LOCATOR *serv_loc)
{
    (void)serv_loc;
    g_listener_two_called = true;
}

namespace {

/*
 * Combined mock class for the channelsegmentation tests.
 *  - AppEngine_channelsegmentationMock : empty placeholder base for this suite
 *  - AppEngine_csacquisitionMock       : CLIENT_GetCS*MHCAppInfo, reached via
 *                                        the real CSACQUISITION_AcquisitionStart
 *  - AppEngine_cscampaignMock          : CSUTIL_GetCampaignFileData, reached via
 *                                        the real CSCAMPAIGN_GetCampaignFileInfo
 *  - AppEngine_csprofileMock           : ENGAPIVideoguardGetCardStatus
 *  - AppEngine_dvbsimMock              : tune-back exit helpers
 *  - AppEngine_periodicRebootMock      : ENGAPIAppBaseGetCurrentUTCTimeAsLong /
 *                                        TIMEUTIL_SetTimer / TIMEUTIL_ClearTimer
 *                                        (and the SafeC helpers via ciscosafecMock)
 */
class AppEngineChannelSegmentationMocks
    : public ::testing::NiceMock<AppEngine_channelsegmentationMock>,
      public ::testing::NiceMock<AppEngine_csacquisitionMock>,
      public ::testing::NiceMock<AppEngine_cscampaignMock>,
      public ::testing::NiceMock<AppEngine_csprofileMock>,
      public ::testing::NiceMock<AppEngine_dvbsimMock>,
      public ::testing::NiceMock<AppEngine_periodicRebootMock>
{
public:
    AppEngineChannelSegmentationMocks() {}
    ~AppEngineChannelSegmentationMocks() {}
};

class AppEngineChannelSegmentationTest
    : public EvoBaseFixture<AppEngineChannelSegmentationMocks>
{
public:
    void SetUp()
    {
        CSCAMPAIGN_ResetForTest();
        CSPROFILE_ResetForTest();
        CHANNELSEGMENTATION_ResetForTest();
    }

    void TearDown()
    {
        /* Verify and clear each base mock subobject individually; with multiple
         * inheritance the combined-type pointer has the same address as the first
         * base only, so calling VerifyAndClearExpectations on the combined type
         * would miss expectations registered on the other bases. */
        ::testing::Mock::VerifyAndClearExpectations(&GetInstance<AppEngine_channelsegmentationMock>());
        ::testing::Mock::VerifyAndClearExpectations(&GetInstance<AppEngine_csacquisitionMock>());
        ::testing::Mock::VerifyAndClearExpectations(&GetInstance<AppEngine_cscampaignMock>());
        ::testing::Mock::VerifyAndClearExpectations(&GetInstance<AppEngine_csprofileMock>());
        ::testing::Mock::VerifyAndClearExpectations(&GetInstance<AppEngine_periodicRebootMock>());
        /* After clearing expectations, install a real free action so that
         * CSPROFILE_ResetForTest() and CSCAMPAIGN_ResetForTest() → FreeServiceCampaignData()
         * actually release cached allocations instead of silently leaking them
         * via the NiceMock no-op default. */
        ON_CALL(GetInstance<AppEngine_csprofileMock>(), APPBASE_Free(testing::_))
            .WillByDefault(testing::Invoke([](void **ptr) -> STATUS {
                if (ptr != NULL && *ptr != NULL)
                {
                    free(*ptr);
                    *ptr = NULL;
                }
                return OK;
            }));
        CHANNELSEGMENTATION_ResetForTest();
        CSPROFILE_ResetForTest();
        CSCAMPAIGN_ResetForTest();
    }
};

/**************************************************************************************************
* Unit Test functions for ENGAPICSGetDiagnosticsInfo
**************************************************************************************************/

/**
* @Test Case Number: 1
* @brief: Test ENGAPICSGetDiagnosticsInfo with a NULL diagnostics pointer
* @details: Verify that when the diagnostics output pointer is NULL the function
*           returns NOT_OK without any further processing.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineChannelSegmentationTest, ENGAPICSGetDiagnosticsInfo_NullDiagnostics_TestNegative)
{
    STATUS status = ENGAPICSGetDiagnosticsInfo(NULL);

    EXPECT_EQ(NOT_OK, status);
}

/**************************************************************************************************
* Unit Test functions for ENGAPICSGetSwitchedServiceInfo
**************************************************************************************************/

/**
* @Test Case Number: 2
* @brief: Test ENGAPICSGetSwitchedServiceInfo with NULL serv_loc
* @details: Verify that when serv_loc is NULL the function returns ERROR
*           without dereferencing the pointer.
*           Validates the Coverity CWE-476 fix: the NULL check uses || so
*           either NULL input triggers an early return.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineChannelSegmentationTest, ENGAPICSGetSwitchedServiceInfo_NullServLocTestNegative)
{
    SWITCHED_SERVICE_INFO switched_info;
    STATUS status;

    status = ENGAPICSGetSwitchedServiceInfo(NULL, &switched_info);

    EXPECT_EQ(status, (STATUS)ERROR);
}

/**
* @Test Case Number: 3
* @brief: Test ENGAPICSGetSwitchedServiceInfo with NULL switched_serv_info
* @details: Verify that when switched_serv_info is NULL the function returns
*           ERROR without dereferencing the pointer.
*           Validates the Coverity CWE-476 fix: the original && condition
*           would not have caught this case (only both-NULL triggered the
*           guard), but the corrected || condition does.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineChannelSegmentationTest, ENGAPICSGetSwitchedServiceInfo_NullSwitchedServInfoTestNegative)
{
    LOCATOR serv_loc;
    STATUS status;

    memset(&serv_loc, 0, sizeof(serv_loc));

    status = ENGAPICSGetSwitchedServiceInfo(&serv_loc, NULL);

    EXPECT_EQ(status, (STATUS)ERROR);
}

/**
* @Test Case Number: 4
* @brief: Test ENGAPICSGetSwitchedServiceInfo when the smart card is removed
* @details: Verify that when the card status is reported as removed the function
*           returns ERROR and does not attempt to retrieve applicable profiles.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineChannelSegmentationTest, ENGAPICSGetSwitchedServiceInfo_CardRemoved_TestNegative)
{
    LOCATOR serv_loc = {0};
    SWITCHED_SERVICE_INFO switched_serv_info = {0};

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        ENGAPIVideoguardGetCardStatus(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>((UBYTE)CA_CARD_REMOVED),
            testing::Return(OK)));

    STATUS status = ENGAPICSGetSwitchedServiceInfo(&serv_loc, &switched_serv_info);

    EXPECT_EQ(ERROR, status);
}

/**************************************************************************************************
* Unit Test functions for ENGAPICSSetSwitchedServiceData
**************************************************************************************************/

/**
* @Test Case Number: 5
* @brief: Test ENGAPICSSetSwitchedServiceData with a NULL switched service info pointer
* @details: Verify that when a NULL switched service info pointer is supplied the function
*           does not start the tune-back timer (the current UTC time is not queried).
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineChannelSegmentationTest, ENGAPICSSetSwitchedServiceData_NullInfo_TestNegative)
{
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPIAppBaseGetCurrentUTCTimeAsLong(testing::_))
        .Times(0);

    ENGAPICSSetSwitchedServiceData(NULL);
}

/**************************************************************************************************
* Unit Test functions for ENGAPICSRegisterTunebackStatusListener
**************************************************************************************************/

/**
* @Test Case Number: 6
* @brief: Test ENGAPICSRegisterTunebackStatusListener actually delivers the
*         tune-back callback to the registered listener.
* @details: Register a listener, arm the tune-back timer via
*           ENGAPICSSetSwitchedServiceData (capturing the timer procedure), force
*           the application type to A_EPG, then invoke the captured timer
*           procedure (TuneBackTimeoutProc). Assert that the registered listener's
*           callback actually fired — i.e. registration wires the listener into the
*           notification path, not merely "does not crash".
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineChannelSegmentationTest, ENGAPICSRegisterTunebackStatusListener_ValidListener_TestPositive)
{
    g_listener_one_called = false;
    g_listener_two_called = false;

    ENGAPICSRegisterTunebackStatusListener(StubListenerOne);

    /* Arm the tune-back timer and capture the timer procedure it installs. */
    TIMEUTIL_TIMER *captured_timer = nullptr;
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPIAppBaseGetCurrentUTCTimeAsLong(testing::_))
        .WillRepeatedly(testing::DoAll(
            testing::SetArgPointee<0>((ULONG)100),
            testing::Return(OK)));
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        TIMEUTIL_SetTimer(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SaveArg<0>(&captured_timer),
            testing::Return(OK)));

    SWITCHED_SERVICE_INFO switched_serv_info = {0};
    switched_serv_info.slot_end_time = (ULONG)110;
    ENGAPICSSetSwitchedServiceData(&switched_serv_info);

    ASSERT_NE(nullptr, captured_timer);
    ASSERT_NE((TIMEUTIL_TIMER_PROC)nullptr, captured_timer->timer_proc);

    /* Application must be EPG for the listener notification branch to run. */
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPIStatesGetApplicationType())
        .WillRepeatedly(testing::Return(A_EPG));

    /* Fire the tune-back timeout: the registered listener must be invoked. */
    captured_timer->timer_proc(captured_timer);

    EXPECT_TRUE(g_listener_one_called);

    /* Restore global module state for other suites in the shared L1 executable. */
    ENGAPICSRegisterTunebackStatusListener(NULL);
}

/**************************************************************************************************
* Unit Test functions for CS_HandleStartLive
**************************************************************************************************/

/**
* @Test Case Number: 7
* @brief: Test CS_HandleStartLive triggers channel segmentation acquisition
* @details: Verify that CS_HandleStartLive initiates the channel segmentation data
*           acquisition. The real CSACQUISITION_AcquisitionStart is exercised and
*           attempts to retrieve the MHC application information for both the
*           profile and campaign clients (each requested exactly once). The
*           retrieval is stubbed to fail so the deterministic path is taken.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineChannelSegmentationTest, CS_HandleStartLive_TriggersAcquisition_TestPositive)
{
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
        CLIENT_GetCSProfileMHCAppInfo(testing::_))
        .Times(1)
        .WillOnce(testing::Return(ERROR));

    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
        CLIENT_GetCSCampaignMHCAppInfo(testing::_))
        .Times(1)
        .WillOnce(testing::Return(ERROR));

    CS_HandleStartLive();
}

/**************************************************************************************************
* Unit Test functions for CS_HandleStreamEvent
**************************************************************************************************/

/**
* @Test Case Number: 8
* @brief: Test CS_HandleStreamEvent when the tune-back timer is not running
* @details: Verify that when no tune-back timer is active, handling a stream event does
*           not attempt to clear a timer.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineChannelSegmentationTest, CS_HandleStreamEvent_TimerNotRunning_TestPositive)
{
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        TIMEUTIL_ClearTimer(testing::_))
        .Times(0);

    CS_HandleStreamEvent();
}

/**
* @Test Case Number: 9
* @brief: Test ENGAPICSGetDiagnosticsInfo aggregation behaviour and document the
*         partial-failure design gap.
* @details: ENGAPICSGetDiagnosticsInfo combines three sub-reports via status |= ...
*           (channelsegmentation.c L203-205). This test forces the campaign
*           sub-report into its data-unavailable branch: no campaign is cached and
*           CSUTIL_GetCampaignFileData returns NOT_OK, so CSCAMPAIGN_GetCampaignFileInfo
*           writes the "NA" placeholder filename. Despite this failed/degraded
*           sub-report, the aggregate status is still OK.
*
*           To keep all three aggregated sub-calls observable, the profile module is
*           seeded with a distinctive profile_version and a three-entry applicable-
*           profile list, then the test asserts every aggregated output field:
*           the campaign file name ("NA"), the profile_version and profile_file_name
*           (from CSPROFILE_GetProfileFileInfo), and num_profile / applicable_profiles
*           (from GetUserProfiles -> CSPROFILE_GetApplicableProfiles). Dropping any one
*           of the three sub-calls in ENGAPICSGetDiagnosticsInfo would change one of
*           these fields and fail the test.
*
*           DESIGN GAP (locked in and documented here): the three sub-getters only
*           return NOT_OK on NULL output pointers — for a non-NULL diagnostics
*           struct CSCAMPAIGN_GetCampaignFileInfo and CSPROFILE_GetProfileFileInfo
*           always return OK (falling back to "NA"), and GetUserProfiles swallows
*           CSPROFILE_GetApplicableProfiles errors and unconditionally returns OK
*           (channelsegmentation.c L351). Therefore a partial sub-report failure
*           can NOT propagate to the aggregate status. This test asserts the
*           current always-OK-for-non-null behaviour and verifies the degraded
*           sub-report is observable only in the report contents ("NA"), not the
*           status — so any future change that lets partial failure surface will
*           break this test and prompt a review.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineChannelSegmentationTest, ENGAPICSGetDiagnosticsInfo_ValidPointer_TestPositive)
{
    CS_DIAGNOSTICS_INFO diagnostics = {0};

    /* Seed distinctive profile/version/applicable-profile values so the profile
       and applicable-profile sub-reports are individually observable. A non-zero,
       non-INVALID (0xFFFF) profile_version drives CSPROFILE into the READY state so
       CSPROFILE_GetProfileFileInfo returns this version plus the profile file name,
       and CSPROFILE_GetApplicableProfiles returns these three profile ids. Dropping
       either aggregated sub-call from ENGAPICSGetDiagnosticsInfo would now change one
       of the asserted output fields and fail this test. */
    STORAGE_CHANNEL_SEGMENTATION_INFO channel_seg_info = {0};
    channel_seg_info.profile_version = (USHORT)0x0203; /* distinctive, != INVALID_PROFILE_VERSION */
    channel_seg_info.profiles_count = 3;
    channel_seg_info.profile_ids_list[0] = 11;
    channel_seg_info.profile_ids_list[1] = 22;
    channel_seg_info.profile_ids_list[2] = 33;

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        STORAGE_API_GetChannelSegmentationInfo(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(channel_seg_info),
            testing::Return(OK)));

    /* Real memcpy_s so the seeded profile ids are actually copied into the module
       (CSPROFILE_LoadApplicableProfileList and CSPROFILE_GetApplicableProfiles both
       use memcpy_s); without this the NiceMock no-op leaves applicable_profiles zero. */
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memcpy_s(testing::_, testing::_, testing::_, testing::_))
        .WillRepeatedly(testing::Invoke([](void *dest, size_t dmax, const void *src, size_t slen) -> int {
            if (dest != NULL && src != NULL && slen <= dmax) { memcpy(dest, src, slen); }
            return 0;
        }));

    CSPROFILE_LoadApplicableProfileList();

    /* Force the campaign sub-report to its data-unavailable branch: no cached
       campaign (reset in SetUp) and the FFS read fails, so "NA" is written. */
    EXPECT_CALL(GetInstance<AppEngine_cscampaignMock>(),
        CSUTIL_GetCampaignFileData(testing::_, testing::_))
        .WillRepeatedly(testing::Return(NOT_OK));

    /* Real strcpy_s so the fallback filename can be asserted. */
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        strcpy_s(testing::_, testing::_, testing::_))
        .WillRepeatedly(testing::Invoke([](char *dest, size_t dmax, const char *src) -> int {
            strncpy(dest, src, dmax - 1);
            dest[dmax - 1] = '\0';
            return 0;
        }));

    STATUS status = ENGAPICSGetDiagnosticsInfo(&diagnostics);

    /* Aggregate remains OK even though the campaign sub-report had no data. */
    EXPECT_EQ(OK, status);
    /* Campaign sub-report: degraded (data-unavailable) branch, observable only in
       the contents ("NA"), not the status. */
    EXPECT_STREQ("NA", (const char *)diagnostics.campaign_file_name);
    /* Profile sub-report (CSPROFILE_GetProfileFileInfo): the seeded version and the
       profile file name must be reported. Dropping this aggregated sub-call would
       leave these fields zero-initialised and fail here. */
    EXPECT_EQ((USHORT)0x0203, diagnostics.profile_version);
    EXPECT_STREQ("profile-binary.dat", (const char *)diagnostics.profile_file_name);
    /* Applicable-profiles sub-report (GetUserProfiles -> CSPROFILE_GetApplicableProfiles):
       the seeded count and ids must be reported. Dropping this aggregated sub-call
       would leave num_profile at 0 and fail here. */
    EXPECT_EQ((UBYTE)3, diagnostics.num_profile);
    EXPECT_EQ((UBYTE)11, diagnostics.applicable_profiles[0]);
    EXPECT_EQ((UBYTE)22, diagnostics.applicable_profiles[1]);
    EXPECT_EQ((UBYTE)33, diagnostics.applicable_profiles[2]);
}

/**
* @Test Case Number: 10
* @brief: Test ENGAPICSGetSwitchedServiceInfo for a service that is not an
*         enhanced segmented service.
* @details: Verify that when the smart card is ready but the requested service
*           is not an enhanced segmented service (or the user has no applicable
*           segmentation), the function does not resolve a switched service and
*           returns a non-success status. This covers the error-handling
*           requirement that the STB tunes to the original service when no valid
*           switched service can be resolved. The card status is always queried
*           exactly once on this path.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineChannelSegmentationTest, ENGAPICSGetSwitchedServiceInfo_NoSwitchedServiceResolved_TestNegative)
{
    /* Set profile_version to a non-zero value so that CSPROFILE reaches
       CS_PROFILE_DATA_STATUS_READY, causing CSPROFILE_GetApplicableProfiles()
       to return OK (with an empty list) rather than an error.  profiles_count
       is intentionally 0 — no actual profiles are loaded. */
    STORAGE_CHANNEL_SEGMENTATION_INFO channel_seg_info = {0};
    channel_seg_info.profile_version = 1;
    channel_seg_info.profiles_count = 0;

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        STORAGE_API_GetChannelSegmentationInfo(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(channel_seg_info),
            testing::Return(OK)));

    CSPROFILE_LoadApplicableProfileList();

    LOCATOR serv_loc = {0};
    SWITCHED_SERVICE_INFO switched_serv_info = {0};

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        ENGAPIVideoguardGetCardStatus(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>((UBYTE)CA_CARD_READY),
            testing::Return(OK)));

    STATUS status = ENGAPICSGetSwitchedServiceInfo(&serv_loc, &switched_serv_info);

    EXPECT_EQ(NOT_OK, status);
}

/**************************************************************************************************
* Unit Test functions for CS_HandleCardStaus
**************************************************************************************************/

/**
* @Test Case Number: 11
* @brief: Test CS_HandleCardStaus forwards CA_CARD_REMOVED to the profile module.
* @details: CS_HandleCardStaus is a thin wrapper that must forward its card_status
*           argument to CSPROFILE_HandleCardStatus. The csprofile test-support
*           translation unit routes that C symbol through the csprofile mock before
*           invoking the real implementation, so the forwarded argument value is
*           directly observable here.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineChannelSegmentationTest, CS_HandleCardStaus_CardRemoved_TestPositive)
{
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        CSPROFILE_HandleCardStatus((UBYTE)CA_CARD_REMOVED))
        .Times(1);

    CS_HandleCardStaus((UBYTE)CA_CARD_REMOVED);
}

/**************************************************************************************************
* Additional Unit Test functions for ENGAPICSSetSwitchedServiceData
**************************************************************************************************/

/**
* @Test Case Number: 12
* @brief: Test ENGAPICSSetSwitchedServiceData starts the tune-back timer and it
*         can subsequently be cancelled by a stream event.
* @details: Verify that when a valid switched service info with a slot end time
*           in the future is supplied, the function reads the current UTC time
*           and arms the tune-back timer (TIMEUTIL_SetTimer invoked once). This
*           realises the requirement to tune back to the original service after
*           the segmentation slot expires. A subsequent CS_HandleStreamEvent
*           then clears the running timer (TIMEUTIL_ClearTimer invoked once),
*           which also restores the module timer state for later tests.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineChannelSegmentationTest, ENGAPICSSetSwitchedServiceData_ValidInfoStartsTimer_TestPositive)
{
    SWITCHED_SERVICE_INFO switched_serv_info = {0};
    /* Use a small deterministic future time relative to the mocked current UTC time. */
    switched_serv_info.slot_end_time = (ULONG)110;
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPIAppBaseGetCurrentUTCTimeAsLong(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>((ULONG)100),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        TIMEUTIL_SetTimer(testing::_))
        .Times(1);

    ENGAPICSSetSwitchedServiceData(&switched_serv_info);

    /* The tune-back timer is now running; a stream event must cancel it. This
       also resets the module's static timer state. */
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        TIMEUTIL_ClearTimer(testing::_))
        .Times(1);

    CS_HandleStreamEvent();
}

/**
* @Test Case Number: 13
* @brief: Test ENGAPICSRegisterTunebackStatusListener replaces the previous
*         listener (second registration wins) — proven by firing the callback.
* @details: Register two different listeners sequentially, arm the tune-back timer
*           (capturing the timer procedure), force the application type to A_EPG and
*           invoke the captured timer procedure. Assert that ONLY the second
*           listener's callback fired and the first did not, proving the second
*           registration replaced the first rather than both being retained.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineChannelSegmentationTest, ENGAPICSRegisterTunebackStatusListener_MultipleRegistrations_TestPositive)
{
    g_listener_one_called = false;
    g_listener_two_called = false;

    /* First registration, then replaced by the second. */
    ENGAPICSRegisterTunebackStatusListener(StubListenerOne);
    ENGAPICSRegisterTunebackStatusListener(StubListenerTwo);

    /* Arm the tune-back timer and capture the installed timer procedure. */
    TIMEUTIL_TIMER *captured_timer = nullptr;
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPIAppBaseGetCurrentUTCTimeAsLong(testing::_))
        .WillRepeatedly(testing::DoAll(
            testing::SetArgPointee<0>((ULONG)100),
            testing::Return(OK)));
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        TIMEUTIL_SetTimer(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SaveArg<0>(&captured_timer),
            testing::Return(OK)));

    SWITCHED_SERVICE_INFO switched_serv_info = {0};
    switched_serv_info.slot_end_time = (ULONG)110;
    ENGAPICSSetSwitchedServiceData(&switched_serv_info);

    ASSERT_NE(nullptr, captured_timer);
    ASSERT_NE((TIMEUTIL_TIMER_PROC)nullptr, captured_timer->timer_proc);

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPIStatesGetApplicationType())
        .WillRepeatedly(testing::Return(A_EPG));

    /* Fire the tune-back timeout. */
    captured_timer->timer_proc(captured_timer);

    /* Only the second listener must have been notified. */
    EXPECT_FALSE(g_listener_one_called);
    EXPECT_TRUE(g_listener_two_called);

    /* Restore global module state for other suites in the shared L1 executable. */
    ENGAPICSRegisterTunebackStatusListener(NULL);
}

/**
* @Test Case Number: 14
* @brief: Test CS_HandleStreamEvent idempotency across two calls with a live timer.
* @details: Arm a live tune-back timer via ENGAPICSSetSwitchedServiceData, then call
*           CS_HandleStreamEvent() twice. The first call must clear the running timer
*           (TIMEUTIL_ClearTimer invoked exactly once) and mark it stopped; the second
*           call must be a safe no-op that does NOT clear the timer again. This proves
*           the handler is idempotent — repeated stream events do not repeatedly clear
*           an already-stopped timer.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineChannelSegmentationTest, CS_HandleStreamEvent_IdempotentClearTimer_TestPositive)
{
    /* Arm a live tune-back timer. */
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPIAppBaseGetCurrentUTCTimeAsLong(testing::_))
        .WillRepeatedly(testing::DoAll(
            testing::SetArgPointee<0>((ULONG)100),
            testing::Return(OK)));
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        TIMEUTIL_SetTimer(testing::_))
        .Times(1)
        .WillOnce(testing::Return(OK));

    SWITCHED_SERVICE_INFO switched_serv_info = {0};
    switched_serv_info.slot_end_time = (ULONG)110;
    ENGAPICSSetSwitchedServiceData(&switched_serv_info);

    /* Across two stream events, the running timer is cleared exactly once (first
       call); the second call finds no running timer and must not clear again. */
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        TIMEUTIL_ClearTimer(testing::_))
        .Times(1)
        .WillOnce(testing::Return(OK));

    CS_HandleStreamEvent();  /* clears the live timer */
    CS_HandleStreamEvent();  /* safe no-op: timer already stopped */
}

/**
* @Test Case Number: 15
* @brief: Test ENGAPICSGetSwitchedServiceInfo with NULL service locator and NULL switched service info.
* @details: Verify that the function returns ERROR when both the service locator
*           and switched service info pointers are NULL, validating parameter checks
*           occur before any other processing.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineChannelSegmentationTest, ENGAPICSGetSwitchedServiceInfo_BothPointersNull_TestNegative)
{
    STATUS result = ENGAPICSGetSwitchedServiceInfo(NULL, NULL);
    EXPECT_EQ(ERROR, result);
}

/**
* @Test Case Number: 16
* @brief: Test ENGAPICSGetSwitchedServiceInfo resolves a switched service on the
*         fully successful (positive) path.
* @details: Seed an applicable profile (id 5) and an active campaign for enhanced
*           segmented service 100 whose switched service is 200. With the card
*           ready, an applicable profile available, the requested service being an
*           enhanced segmented service, an active matching campaign, and DVBSIM
*           resolving a locator for the switched service, the function must return
*           OK and populate switched_serv_info (slot_end_time from the campaign and
*           the original service locator). This covers the previously untested
*           success path (only negative paths existed before).
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineChannelSegmentationTest, ENGAPICSGetSwitchedServiceInfo_ActiveSwitchedServiceResolved_TestPositive)
{
    /* Applicable profile list: profile id 5, data status READY. */
    STORAGE_CHANNEL_SEGMENTATION_INFO channel_seg_info = {0};
    channel_seg_info.profile_version = 1;
    channel_seg_info.profiles_count = 1;
    channel_seg_info.profile_ids_list[0] = 5;

    /* Real memcpy_s so the applicable-profile list, matched campaign and output
       locator are actually copied through the resolve path. */
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memcpy_s(testing::_, testing::_, testing::_, testing::_))
        .WillRepeatedly(testing::Invoke([](void *dest, rsize_t dmax, const void *src, rsize_t slen) {
            memcpy(dest, src, slen);
            return 0;
        }));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        STORAGE_API_GetChannelSegmentationInfo(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(channel_seg_info),
            testing::Return(OK)));

    CSPROFILE_LoadApplicableProfileList();

    /* Active campaign for enhanced service 100 -> switched service 200, matching
       profile id 5, slot [100,900), expiration far in the future. */
    CSCAMPAIGN_SeedSingleCampaignForTest((USHORT)100, (USHORT)200, (UBYTE)5,
        (ULONG)100, (ULONG)900, /*expiration_date=*/(ULONG)100000);

    /* Card ready. */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        ENGAPIVideoguardGetCardStatus(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>((UBYTE)CA_CARD_READY),
            testing::Return(OK)));

    /* Current time inside the slot window and before expiry; queried by
       IsCampaignActive() and the slot-window check. */
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPIAppBaseGetCurrentUTCTimeAsLong(testing::_))
        .WillRepeatedly(testing::DoAll(
            testing::SetArgPointee<0>((ULONG)500),
            testing::Return(OK)));

    /* DVBSIM resolves a locator for the switched service id (200). Seed a non-zero
       service id so the switched_serv_loc copy is observable (a regression that
       dropped the copy would leave it zero). */
    LOCATOR resolved_loc = {0};
    resolved_loc.loc.srv_ref.service_id = (USHORT)200;
    EXPECT_CALL(GetInstance<AppEngine_dvbsimMock>(),
        SDBM_API_GetLocatorByDVBServiceId((USHORT)200, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<2>(resolved_loc),
            testing::Return(OK)));

    LOCATOR serv_loc = {0};
    serv_loc.loc.srv_ref.service_id = (USHORT)100;
    SWITCHED_SERVICE_INFO switched_serv_info = {0};

    STATUS status = ENGAPICSGetSwitchedServiceInfo(&serv_loc, &switched_serv_info);

    EXPECT_EQ(OK, status);
    /* slot_end_time is copied from the matched campaign's end_time only on the
       fully successful path. */
    EXPECT_EQ((ULONG)900, switched_serv_info.slot_end_time);
    /* Both locators must be populated on the success path:
       - switched_serv_loc is the DVBSIM-resolved locator for the switched service (200).
       - original_serv_loc is a copy of the caller's input locator (100). */
    EXPECT_EQ((USHORT)200, switched_serv_info.switched_serv_loc.loc.srv_ref.service_id);
    EXPECT_EQ((USHORT)100, switched_serv_info.original_serv_loc.loc.srv_ref.service_id);
}

}  // namespace
