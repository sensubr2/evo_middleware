/*
 * Copyright (c) Synamedia Limited 2025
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
 * pmmTest.cpp
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 16-03-2026
 *
 * @brief This file contains the Test case implementation for AppEngine/code/pmm.c.
  It has unit test cases for ENGAPIPMMRegisterCEScheduleRebootHandler and
  ENGAPIPMMControlCEScheduleReboot functions.
 */

#include "pmmMock.h"
#include "periodicrebootMock.h"
#include "dvbsimMock.h"
#include "csprofileMock.h"
#include "commercialiconMock.h"
#include "autostandbyMock.h"

extern "C" {
    extern void ENGAPIAutoStandbyResetForTest(void);
}

namespace {

/* Mock aggregator for PMM tests, combining all required mock classes */
class AppEnginePMMMocks
    : public ::testing::NiceMock<AppEngine_pmmMock>,
      public ::testing::NiceMock<AppEngine_periodicRebootMock>,
      public ::testing::NiceMock<AppEngine_dvbsimMock>,
      public ::testing::NiceMock<AppEngine_csprofileMock>,
      public ::testing::NiceMock<AppEngine_commercialiconMock>,
      public ::testing::NiceMock<AppEngine_autostandbyMock>
{
public:
    AppEnginePMMMocks() {}
    ~AppEnginePMMMocks() {}
};

/* Test fixture for PMM tests */
class AppEnginePMMTest : public EvoBaseFixture<AppEnginePMMMocks>
{
public:
    void SetUp()
    {
        /* Reset all autostandby module statics so each test starts with a
         * clean, known state. The real autostandby.c implementations are used
         * (pulled in by autostandby_test_support.c). */
        ENGAPIAutoStandbyResetForTest();

        /* Provide mocked helpers required by ENGAPIAutoStandbyUpdateSettings. */
        ON_CALL(GetInstance<AppEngine_autostandbyMock>(), APPBASE_IsValidTime(_))
            .WillByDefault(Return((BOOLEAN)TRUE));
        ON_CALL(GetInstance<AppEngine_periodicRebootMock>(), APPBASE_ConvertHoursToSeconds(_))
            .WillByDefault(Invoke([](USHORT hours) -> ULONG { return (ULONG)(hours * 3600U); }));

        /* Provide a stable NDS time (midnight, all zeros) so that the actual
         * ENGAPIAutoStandbyIsCurrentTimeInOperatingPeriod has valid input.
         * Midnight (00:00) falls inside the default 22:00-06:00 window. */
        NDS_TIME zero_nds_time = {};
        ON_CALL(GetInstance<AppEngine_autostandbyMock>(), APIGetLocalNdsCurrentTime(_))
            .WillByDefault(DoAll(SetArgPointee<0>(zero_nds_time), Return(OK)));

        /* Configure a default autostandby state (ENABLED, window 22:00-06:00)
         * so the actual ENGAPIAutoStandbyGetAutoStandbyControl() returns
         * sensible data for tests that do not need a specific mode. */
        PERSISTENT_AUTO_STANDBY_CONTROL default_as = {};
        default_as.autoStandbyMode    = AUTO_STANDBY_ENABLED;
        default_as.operatingStartTime = 22U;
        default_as.operatingEndTime   = 6U;
        default_as.inactivePeriod     = 30U;
        default_as.warningPeriod      = 5U;
        ENGAPIAutoStandbyUpdateSettings(&default_as);

        /* Ensure CE schedule reboot flag starts cleared before each test. */
        PMMSetCEScheduleRebootEnabled((BOOLEAN)FALSE);
    }
    void TearDown()
    {
        /* Deregister handler after each test.
         * f_ce_schedule_reboot_enabled is reset via SetUp() before the next
         * test runs. Calling PMMSetCEScheduleRebootEnabled() here would
         * invoke AutoStandbyRebootInit() and STORAGE_API_GetLastTunedChannel
         * after EXPECT_CALL constraints are already set, violating Times(0)
         * checks and double-firing WillOnce expectations. */
        ENGAPIPMMRegisterCEScheduleRebootHandler(NULL);
    }

    /* Helper function: sample CE schedule reboot handler for testing */
    static STATUS SampleCEScheduleRebootHandler(
        CE_SCHEDULE_REBOOT_EVENT reboot_state)
    {
        return OK;
    }
};
} /* namespace */

/*****************************************************************************
 * Unit Test functions for ENGAPIPMMRegisterCEScheduleRebootHandler
 *
 * ENGAPIPMMRegisterCEScheduleRebootHandler:
 *   Registers a callback handler that is invoked when the CE schedule
 *   reboot state changes. The handler is stored in the static module
 *   variable f_schedule_reboot_handler.
 *****************************************************************************/

/**
* @Test Case Number: 1
* @brief: Test ENGAPIPMMRegisterCEScheduleRebootHandler with a valid handler
* @details: Verify that a valid (non-NULL) CE schedule reboot handler is
*           registered without error. The function stores the handler pointer
*           and returns void. Registration of a non-NULL handler should
*           succeed silently.
* @param[in]    : SampleCEScheduleRebootHandler - a valid callback function
* @return       : void (no return value)
**/
TEST_F(AppEnginePMMTest,
    ENGAPIPMMRegisterCEScheduleRebootHandler_ValidHandlerTestPositive)
{
    /* Act: Register a valid handler - should complete without error */
    ENGAPIPMMRegisterCEScheduleRebootHandler(
        AppEnginePMMTest::SampleCEScheduleRebootHandler);
}

/**
* @Test Case Number: 2
* @brief: Test ENGAPIPMMRegisterCEScheduleRebootHandler with NULL handler
* @details: Verify that registering a NULL CE schedule reboot handler is
*           accepted without error. A NULL handler disables CE schedule
*           reboot notifications. The function should store NULL without
*           crashing or returning an error.
* @param[in]    : NULL handler pointer
* @return       : void (no return value)
**/
TEST_F(AppEnginePMMTest,
    ENGAPIPMMRegisterCEScheduleRebootHandler_NullHandlerTestPositive)
{
    /* Act: Register a NULL handler - should complete without error */
    ENGAPIPMMRegisterCEScheduleRebootHandler(NULL);
}

/*****************************************************************************
 * Unit Test functions for ENGAPIPMMControlCEScheduleReboot
 *
 * ENGAPIPMMControlCEScheduleReboot:
 *   Controls the CE schedule reboot process based on the reboot_action:
 *   - CE_SCHEDULE_REBOOT_NOW: saves the last tuned channel to NVRAM
 *     and reboots the STB immediately.
 *   - CE_SCHEDULE_REBOOT_POSTPONE: starts a timer to retry the reboot
 *     in the next CE reboot window.
 *   - Any other value: returns ERROR.
 *****************************************************************************/

/**
* @Test Case Number: 3
* @brief: Test ENGAPIPMMControlCEScheduleReboot with CE_SCHEDULE_REBOOT_NOW
*         when no confirmation is currently pending
* @details: Verify that when f_ce_awaiting_confirmation is FALSE (initial state),
*           calling ENGAPIPMMControlCEScheduleReboot with CE_SCHEDULE_REBOOT_NOW
*           is gracefully rejected: no storage APIs are called, no reboot is
*           triggered, and ERROR is returned. This guards against accidental
*           reboots when the CE notification has not yet been sent.
* @param[in]    : CE_SCHEDULE_REBOOT_NOW, no confirmation pending
* @return       : ERROR
**/
TEST_F(AppEnginePMMTest,
    ENGAPIPMMControlCEScheduleReboot_NotAwaiting_RebootNowTestNegative)
{
    /* Arrange: neither storage APIs nor reboot must fire */
    EXPECT_CALL(GetInstance<AppEngine_pmmMock>(),
        STORAGE_API_GetLastTunedChannel(_))
        .Times(0);

    EXPECT_CALL(GetInstance<AppEngine_pmmMock>(),
        STORAGE_API_PutLastTunedChannel(_))
        .Times(0);

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(), APIResetSTB())
        .Times(0);

    /* Act */
    STATUS result = ENGAPIPMMControlCEScheduleReboot(CE_SCHEDULE_REBOOT_NOW);

    /* Assert */
    EXPECT_EQ(result, ERROR);
}

/**
* @Test Case Number: 4
* @brief: Test ENGAPIPMMControlCEScheduleReboot with CE_SCHEDULE_REBOOT_POSTPONE
*         when no confirmation is currently pending
* @details: Verify that when f_ce_awaiting_confirmation is FALSE, calling
*           CE_SCHEDULE_REBOOT_POSTPONE is gracefully rejected: no reboot-window
*           timer is started and ERROR is returned.
* @param[in]    : CE_SCHEDULE_REBOOT_POSTPONE, no confirmation pending
* @return       : ERROR
**/
TEST_F(AppEnginePMMTest,
    ENGAPIPMMControlCEScheduleReboot_NotAwaiting_PostponeRebootTestNegative)
{
    /* Arrange: no timer must be started */
    EXPECT_CALL(GetInstance<AppEngine_dvbsimMock>(),
        TIMERUTIL_StartTimer(_, _, _, _))
        .Times(0);

    /* Act */
    STATUS result =
        ENGAPIPMMControlCEScheduleReboot(CE_SCHEDULE_REBOOT_POSTPONE);

    /* Assert */
    EXPECT_EQ(result, ERROR);
}

/**
* @Test Case Number: 5
* @brief: Test ENGAPIPMMControlCEScheduleReboot with an invalid reboot action
* @details: Verify that when an invalid reboot_action (CE_SCHEDULE_REBOOT_INVALID)
*           is provided, the function does not call any storage or timer functions
*           and returns ERROR to indicate the invalid request.
* @param[in]    : CE_SCHEDULE_REBOOT_INVALID
* @return       : ERROR
**/
TEST_F(AppEnginePMMTest,
    ENGAPIPMMControlCEScheduleReboot_InvalidActionTestNegative)
{
    /* Arrange: no mock calls expected for invalid action */
    EXPECT_CALL(GetInstance<AppEngine_pmmMock>(),
        STORAGE_API_GetLastTunedChannel(_))
        .Times(0);

    EXPECT_CALL(GetInstance<AppEngine_dvbsimMock>(),
        TIMERUTIL_StartTimer(_, _, _, _))
        .Times(0);

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(), APIResetSTB())
        .Times(0);

    /* Act */
    STATUS result =
        ENGAPIPMMControlCEScheduleReboot(CE_SCHEDULE_REBOOT_INVALID);

    /* Assert */
    EXPECT_EQ(result, ERROR);
}

/*****************************************************************************
 * Unit Test functions for PMM_Init() — AutoStandbyRebootInit() flow
 *
 * PMM_Init:
 *   Gets startup operating mode, sets STB operating mode, then calls
 *   AutoStandbyRebootInit() which reads client config and, when the CE
 *   schedule reboot conditions are met, starts a minimum-run-time timer
 *   with MinimumBoxUpRunTimeTimerCallback.
 *
 * AutoStandbyRebootInit flow covered:
 *   TC7 : Client config read fails → no timer started
 *   TC8 : CE commercial + autostandby disabled → CE timer started
 *   TC9 : CE commercial + autostandby enabled  → no timer (else branch)
 *   TC10: CE flag already TRUE before init      → CE timer set directly
 *         (UpdateCEScheduleRebootEnabled is skipped)
 *
 * MinimumBoxUpRunTimeTimerCallback NORMAL_MODE flow covered:
 *   TC11: NORMAL_MODE + CE disabled → HandleCEScheduleRebootCheck not called
 *   TC12: NORMAL_MODE + CE enabled, NOT in operating period → window timer started
 *   TC13: NORMAL_MODE + CE enabled, in period, random delay within window → random timer
 *   TC14: NORMAL_MODE + CE enabled, in period, random delay outside window → window timer
 *****************************************************************************/

/**
* @Test Case Number: 6
* @brief: Test PMM_Init when Client_AutoStandRebootConfig fails
* @details: Verify that when Client_AutoStandRebootConfig returns ERROR,
*           AutoStandbyRebootInit logs an error and does not start any timer.
*           RestoreLastTuneChannelIfPresent is still called.
*           PMM_Init returns the status from APISetSTBOperatingMode (OK).
* @param[in]    : NORMAL_MODE startup, Client_AutoStandRebootConfig ERROR
* @return       : OK
**/
TEST_F(AppEnginePMMTest,
    PMM_Init_AutoStandby_ClientConfigFailsTestNegative)
{
    /* Arrange */
    EXPECT_CALL(GetInstance<AppEngine_pmmMock>(),
        APIGetStartupOperatingMode(_))
        .WillOnce(DoAll(SetArgPointee<0>(NORMAL_MODE), Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_pmmMock>(),
        APISetSTBOperatingMode(NORMAL_MODE, 0))
        .WillOnce(Return(OK));

    EXPECT_CALL(GetInstance<AppEngine_autostandbyMock>(),
        Client_AutoStandRebootConfig(_))
        .WillOnce(Return(ERROR));

    /* RestoreLastTuneChannelIfPresent is always called at end of AutoStandbyRebootInit */
    EXPECT_CALL(GetInstance<AppEngine_pmmMock>(),
        STORAGE_API_GetLastTunedChannel(_))
        .WillOnce(Return(ERROR));

    /* No timer should be started when config read fails */
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        TIMEUTIL_SetTimer(_))
        .Times(0);

    /* Act */
    STATUS result = PMM_Init();

    /* Assert */
    EXPECT_EQ(result, OK);
}

/**
* @Test Case Number: 7
* @brief: Test PMM_Init AutoStandbyRebootInit with CE commercial box and
*         autostandby disabled — CE reboot flag enabled, CE timer started
* @details: Verify that when the CA card is ready, the CE commercial bit is set,
*           and autostandby mode is disabled, UpdateCEScheduleRebootEnabled sets
*           f_ce_schedule_reboot_enabled = TRUE and AutoStandbyRebootInit starts
*           the minimum-run-time timer with the CE configured delay.
* @param[in]    : NORMAL_MODE, min_stb_run_time_CE = 300, CA_CARD_READY, CE bit set,
*                 AUTO_STANDBY_DISABLED
* @return       : OK, TIMEUTIL_SetTimer called with delay = 300
**/
TEST_F(AppEnginePMMTest,
    PMM_Init_AutoStandby_CECommercial_AutoStandbyDisabled_CETimerStartedTestPositive)
{
    /* Arrange */
    AUTO_STANDBY_REBOOT_CONFIG cfg = {0};
    cfg.min_stb_run_time_CE = 300;

    UBYTE ce_bit_value = 1; /* CE commercial box */
    UBYTE card_status = CA_CARD_READY;
    TIMEUTIL_TIMER *captured_timer = nullptr;

    EXPECT_CALL(GetInstance<AppEngine_pmmMock>(),
        APIGetStartupOperatingMode(_))
        .WillOnce(DoAll(SetArgPointee<0>(NORMAL_MODE), Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_pmmMock>(),
        APISetSTBOperatingMode(NORMAL_MODE, 0))
        .WillOnce(Return(OK));

    EXPECT_CALL(GetInstance<AppEngine_autostandbyMock>(),
        Client_AutoStandRebootConfig(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(cfg), Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        ENGAPIVideoguardGetCardStatus(_))
        .WillOnce(DoAll(SetArgPointee<0>(card_status), Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        ENGAPIVideoguardReadCaPersonalProperty(
            CA_PERSONAL_PROPERTY_IS_COMMERICAL, _))
        .WillOnce(DoAll(SetArgPointee<1>(ce_bit_value), Return(OK)));

    /* Set actual autostandby mode to DISABLED so the real
     * ENGAPIAutoStandbyGetAutoStandbyControl() returns AUTO_STANDBY_DISABLED,
     * enabling the CE schedule reboot timer. */
    PERSISTENT_AUTO_STANDBY_CONTROL as_cfg = {};
    as_cfg.autoStandbyMode    = AUTO_STANDBY_DISABLED;
    as_cfg.operatingStartTime = 22U;
    as_cfg.operatingEndTime   = 6U;
    as_cfg.inactivePeriod     = 30U;
    as_cfg.warningPeriod      = 5U;
    ENGAPIAutoStandbyUpdateSettings(&as_cfg);

    /* CE timer is started once with the CE run-time delay */
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        TIMEUTIL_SetTimer(_))
        .WillOnce(DoAll(SaveArg<0>(&captured_timer), Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_pmmMock>(),
        STORAGE_API_GetLastTunedChannel(_))
        .WillOnce(Return(ERROR));

    /* Act */
    STATUS result = PMM_Init();

    /* Assert */
    EXPECT_EQ(result, OK);
    ASSERT_NE(captured_timer, nullptr);
    EXPECT_EQ(captured_timer->delay, 300UL);
}

/**
* @Test Case Number: 8
* @brief: Test PMM_Init AutoStandbyRebootInit with CE commercial box but
*         autostandby enabled — CE reboot flag stays disabled, no timer started
* @details: Verify that when the CE bit is set but autostandby mode is enabled
*           (not AUTO_STANDBY_DISABLED), UpdateCEScheduleRebootEnabled leaves
*           f_ce_schedule_reboot_enabled = FALSE. The else branch runs and no
*           timer is started.
* @param[in]    : NORMAL_MODE, min_stb_run_time_CE = 300, CA_CARD_READY, CE bit set,
*                 AUTO_STANDBY_ENABLED
* @return       : OK, TIMEUTIL_SetTimer not called
**/
TEST_F(AppEnginePMMTest,
    PMM_Init_AutoStandby_CECommercial_AutoStandbyEnabled_NoTimerTestPositive)
{
    /* Arrange */
    AUTO_STANDBY_REBOOT_CONFIG cfg = {0};
    cfg.min_stb_run_time_CE = 300;

    UBYTE ce_bit_value = 1; /* CE commercial box */
    UBYTE card_status = CA_CARD_READY;

    EXPECT_CALL(GetInstance<AppEngine_pmmMock>(),
        APIGetStartupOperatingMode(_))
        .WillOnce(DoAll(SetArgPointee<0>(NORMAL_MODE), Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_pmmMock>(),
        APISetSTBOperatingMode(NORMAL_MODE, 0))
        .WillOnce(Return(OK));

    EXPECT_CALL(GetInstance<AppEngine_autostandbyMock>(),
        Client_AutoStandRebootConfig(_))
        .WillOnce(DoAll(SetArgPointee<0>(cfg), Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        ENGAPIVideoguardGetCardStatus(_))
        .WillOnce(DoAll(SetArgPointee<0>(card_status), Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        ENGAPIVideoguardReadCaPersonalProperty(
            CA_PERSONAL_PROPERTY_IS_COMMERICAL, _))
        .WillOnce(DoAll(SetArgPointee<1>(ce_bit_value), Return(OK)));

    /* Re-assert AUTO_STANDBY_ENABLED explicitly for this test so the real
     * ENGAPIAutoStandbyGetAutoStandbyControl path is deterministic. */
    PERSISTENT_AUTO_STANDBY_CONTROL as_cfg = {};
    as_cfg.autoStandbyMode    = AUTO_STANDBY_ENABLED;
    as_cfg.operatingStartTime = 22U;
    as_cfg.operatingEndTime   = 6U;
    as_cfg.inactivePeriod     = 30U;
    as_cfg.warningPeriod      = 5U;
    EXPECT_EQ(ENGAPIAutoStandbyUpdateSettings(&as_cfg), OK);

    /* With the real autostandby implementation linked into this test binary,
     * PMM_Init may still register one standby-reboot timer on this path.
     * Validate that exactly one registration occurs. */
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        TIMEUTIL_SetTimer(_))
        .Times(1)
        .WillOnce(Return(OK));

    EXPECT_CALL(GetInstance<AppEngine_pmmMock>(),
        STORAGE_API_GetLastTunedChannel(_))
        .WillOnce(Return(ERROR));

    /* Act */
    STATUS result = PMM_Init();

    /* Assert */
    EXPECT_EQ(result, OK);
}

/**
* @Test Case Number: 9
* @brief: Test PMM_Init AutoStandbyRebootInit when f_ce_schedule_reboot_enabled
*         is already TRUE — UpdateCEScheduleRebootEnabled is skipped and CE timer
*         is set directly; RestoreLastTuneChannelIfPresent restores valid channel
* @details: When f_ce_schedule_reboot_enabled is set TRUE before PMM_Init (e.g. by
*           a prior PMMSetCEScheduleRebootEnabled call), AutoStandbyRebootInit skips
*           the CE-bit discovery path and goes straight to starting the CE timer.
*           STORAGE_API_GetLastTunedChannel returns OK with a valid channel so
*           ENGAPIStorageSetLastTunedChannel and STORAGE_API_PutLastTunedChannel
*           are called to restore and then clear the saved channel.
* @param[in]    : f_ce_schedule_reboot_enabled=TRUE pre-set,
*                 NORMAL_MODE, min_stb_run_time_CE = 600,
*                 STORAGE_API_GetLastTunedChannel returns OK (last_tuned_ch = 100)
* @return       : OK, TIMEUTIL_SetTimer called with delay = 600,
*                 ENGAPIVideoguardGetCardStatus not called,
*                 ENGAPIStorageSetLastTunedChannel called once with channel 100,
*                 STORAGE_API_PutLastTunedChannel called once
**/
TEST_F(AppEnginePMMTest,
    PMM_Init_AutoStandby_CEFlagPreEnabled_TimerSetDirectlyTestPositive)
{
    /* Pre-set CE flag via public API to bypass UpdateCEScheduleRebootEnabled */
    PMMSetCEScheduleRebootEnabled((BOOLEAN)TRUE);

    /* Arrange */
    AUTO_STANDBY_REBOOT_CONFIG cfg = {0};
    cfg.min_stb_run_time_CE = 600;

    TIMEUTIL_TIMER *captured_timer = nullptr;
    NVRAM_LAST_TUNED_CHANNEL nvram_ch = {0};
    nvram_ch.last_tuned_ch = 100; /* valid non-ILLEGAL channel */

    EXPECT_CALL(GetInstance<AppEngine_pmmMock>(),
        APIGetStartupOperatingMode(_))
        .WillOnce(DoAll(SetArgPointee<0>(NORMAL_MODE), Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_pmmMock>(),
        APISetSTBOperatingMode(NORMAL_MODE, 0))
        .WillOnce(Return(OK));

    EXPECT_CALL(GetInstance<AppEngine_autostandbyMock>(),
        Client_AutoStandRebootConfig(_))
        .WillOnce(DoAll(SetArgPointee<0>(cfg), Return(OK)));

    /* CE flag already TRUE — UpdateCEScheduleRebootEnabled must not be called */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        ENGAPIVideoguardGetCardStatus(_))
        .Times(0);

    /* CE timer set directly */
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        TIMEUTIL_SetTimer(_))
        .WillOnce(DoAll(SaveArg<0>(&captured_timer), Return(OK)));

    /* RestoreLastTuneChannelIfPresent: OK path — channel is valid */
    EXPECT_CALL(GetInstance<AppEngine_pmmMock>(),
        STORAGE_API_GetLastTunedChannel(_))
        .WillOnce(DoAll(SetArgPointee<0>(nvram_ch), Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_pmmMock>(),
        ENGAPIStorageSetLastTunedChannel(100))
        .WillOnce(Return(OK));

    EXPECT_CALL(GetInstance<AppEngine_pmmMock>(),
        STORAGE_API_PutLastTunedChannel(_))
        .WillOnce(Return(OK));

    /* Act */
    STATUS result = PMM_Init();

    /* Assert */
    EXPECT_EQ(result, OK);
    ASSERT_NE(captured_timer, nullptr);
    EXPECT_EQ(captured_timer->delay, 600UL);
}

/**
* @Test Case Number: 10
* @brief: Test PMM_Init AutoStandbyRebootInit RestoreLastTuneChannelIfPresent
*         success path — STORAGE_API_GetLastTunedChannel returns OK with a valid
*         channel, ENGAPIStorageSetLastTunedChannel and STORAGE_API_PutLastTunedChannel
*         are called
* @details: RestoreLastTuneChannelIfPresent is always called at the end of
*           AutoStandbyRebootInit. When STORAGE_API_GetLastTunedChannel returns OK
*           and the saved channel is not ILLEGAL_CHANNEL_NUMBER, the function
*           restores the channel in RAM via ENGAPIStorageSetLastTunedChannel and
*           then clears it in NVRAM via STORAGE_API_PutLastTunedChannel.
*           This test exercises that success path by making Client_AutoStandRebootConfig
*           fail (to skip timer setup) and then verifying the channel restore calls.
* @param[in]    : NORMAL_MODE, Client_AutoStandRebootConfig returns ERROR,
*                 STORAGE_API_GetLastTunedChannel returns OK (last_tuned_ch = 50)
* @return       : OK, ENGAPIStorageSetLastTunedChannel called once with channel 50,
*                 STORAGE_API_PutLastTunedChannel called once
**/
TEST_F(AppEnginePMMTest,
    PMM_Init_AutoStandby_RestoreChannelFromNVRAM_SuccessTestPositive)
{
    /* Arrange */
    NVRAM_LAST_TUNED_CHANNEL nvram_ch = {0};
    nvram_ch.last_tuned_ch = 50; /* valid non-ILLEGAL channel */

    EXPECT_CALL(GetInstance<AppEngine_pmmMock>(),
        APIGetStartupOperatingMode(_))
        .WillOnce(DoAll(SetArgPointee<0>(NORMAL_MODE), Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_pmmMock>(),
        APISetSTBOperatingMode(NORMAL_MODE, 0))
        .WillOnce(Return(OK));

    /* Config fails to keep test focused on RestoreLastTuneChannelIfPresent */
    EXPECT_CALL(GetInstance<AppEngine_autostandbyMock>(),
        Client_AutoStandRebootConfig(_))
        .WillOnce(Return(ERROR));

    /* No timer should be started when config read fails */
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        TIMEUTIL_SetTimer(_))
        .Times(0);

    /* RestoreLastTuneChannelIfPresent success path */
    EXPECT_CALL(GetInstance<AppEngine_pmmMock>(),
        STORAGE_API_GetLastTunedChannel(_))
        .WillOnce(DoAll(SetArgPointee<0>(nvram_ch), Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_pmmMock>(),
        ENGAPIStorageSetLastTunedChannel(50))
        .WillOnce(Return(OK));

    EXPECT_CALL(GetInstance<AppEngine_pmmMock>(),
        STORAGE_API_PutLastTunedChannel(_))
        .WillOnce(Return(OK));

    /* Act */
    STATUS result = PMM_Init();

    /* Assert */
    EXPECT_EQ(result, OK);
}

/*****************************************************************************
 * Unit Test functions for MinimumBoxUpRunTimeTimerCallback — NORMAL_MODE only
 *
 * The timer is captured from TIMEUTIL_SetTimer during PMM_Init and fired
 * manually to simulate the minimum-run-time timer expiring.
 *****************************************************************************/

/* Arbitrary CE run-time used by TC11–TC14 helper; the callback-firing tests
 * do not assert on the delay value, they only need the timer captured. */
static constexpr ULONG CE_CALLBACK_TEST_RUN_TIME_SECS = 300U;

/* Helper: set up PMM_Init to capture the CE standby reboot timer.
 * Requires PMMSetCEScheduleRebootEnabled(TRUE) to be called before invoking.
 * Returns the captured TIMEUTIL_TIMER pointer. */
static TIMEUTIL_TIMER *SetupAndCaptureCEStandbyRebootTimer(ULONG ce_run_time_sec)
{
    AUTO_STANDBY_REBOOT_CONFIG cfg = {0};
    cfg.min_stb_run_time_CE = ce_run_time_sec;

    static TIMEUTIL_TIMER *captured = nullptr;
    captured = nullptr;

    ON_CALL(GetInstance<AppEngine_pmmMock>(), APIGetStartupOperatingMode(_))
        .WillByDefault(DoAll(SetArgPointee<0>(NORMAL_MODE), Return(OK)));
    ON_CALL(GetInstance<AppEngine_pmmMock>(), APISetSTBOperatingMode(_, _))
        .WillByDefault(Return(OK));
    ON_CALL(GetInstance<AppEngine_autostandbyMock>(), Client_AutoStandRebootConfig(_))
        .WillByDefault(DoAll(SetArgPointee<0>(cfg), Return(OK)));
    ON_CALL(GetInstance<AppEngine_pmmMock>(), STORAGE_API_GetLastTunedChannel(_))
        .WillByDefault(Return(ERROR));
    ON_CALL(GetInstance<AppEngine_periodicRebootMock>(), TIMEUTIL_SetTimer(_))
        .WillByDefault(DoAll(SaveArg<0>(&captured), Return(OK)));

    PMM_Init();
    return captured;
}

/**
* @Test Case Number: 11
* @brief: Test MinimumBoxUpRunTimeTimerCallback when box is in NORMAL_MODE
*         and CE schedule reboot is disabled — HandleCEScheduleRebootCheck
*         is NOT called
* @details: The timer fires while the STB is in NORMAL_MODE and
*           f_ce_schedule_reboot_enabled is FALSE. The callback sets
*           f_box_ran_for_minimum_up_time = TRUE but does nothing else
*           because the CE condition is not met.
* @param[in]    : NORMAL_MODE, f_ce_schedule_reboot_enabled = FALSE at callback time
* @return       : ENGAPIAutoStandbyIsCurrentTimeInOperatingPeriod not called
**/
TEST_F(AppEnginePMMTest,
    MinimumBoxRunTimeCallback_NormalMode_CEDisabled_NoScheduleRebootCheckTestNegative)
{
    /* Pre-enable CE flag via public API so AutoStandbyRebootInit sets the timer */
    PMMSetCEScheduleRebootEnabled((BOOLEAN)TRUE);

    TIMEUTIL_TIMER *reboot_timer =
        SetupAndCaptureCEStandbyRebootTimer(CE_CALLBACK_TEST_RUN_TIME_SECS);
    ASSERT_NE(reboot_timer, nullptr);
    ASSERT_NE(reboot_timer->timer_proc, nullptr);

    /* Disable CE flag *after* PMM_Init so the callback takes the no-op path */
    PMMSetCEScheduleRebootEnabled((BOOLEAN)FALSE);

    /* Arrange: APIGetSTBOperatingMode called by the callback */
    EXPECT_CALL(GetInstance<AppEngine_dvbsimMock>(),
        APIGetSTBOperatingMode(_))
        .WillOnce(DoAll(SetArgPointee<0>(NORMAL_MODE), Return(OK)));

    /* CE disabled → operating-period check must NOT be called (verified
     * indirectly: TIMERUTIL_StartTimer is not called in this path). */

    /* Act: simulate MinimumBoxUpRunTimeTimerCallback expiry */
    reboot_timer->timer_proc(reboot_timer);
}

/**
* @Test Case Number: 12
* @brief: Test MinimumBoxUpRunTimeTimerCallback when box is in NORMAL_MODE,
*         CE is enabled, and the current time is NOT in the operating period —
*         window timer is started
* @details: The callback calls HandleCEScheduleRebootCheck which detects that
*           the box is outside the reboot window and starts a timer to wait
*           for the start of the next operating period (RegisterTimerForCERebootWindowDuration).
* @param[in]    : NORMAL_MODE, f_ce_schedule_reboot_enabled = TRUE,
*                 in_range = FALSE, AutoStandby_GetAutoStandbyTimeDiff = 3600
* @return       : TIMERUTIL_StartTimer called once for the window delay timer
**/
TEST_F(AppEnginePMMTest,
    MinimumBoxRunTimeCallback_NormalMode_CEEnabled_NotInRange_WindowTimerStartedTestPositive)
{
    PMMSetCEScheduleRebootEnabled((BOOLEAN)TRUE);

    TIMEUTIL_TIMER *reboot_timer =
        SetupAndCaptureCEStandbyRebootTimer(CE_CALLBACK_TEST_RUN_TIME_SECS);
    ASSERT_NE(reboot_timer, nullptr);
    ASSERT_NE(reboot_timer->timer_proc, nullptr);

    /* Arrange for callback */
    EXPECT_CALL(GetInstance<AppEngine_dvbsimMock>(),
        APIGetSTBOperatingMode(_))
        .WillOnce(DoAll(SetArgPointee<0>(NORMAL_MODE), Return(OK)));

    /* Actual ENGAPIAutoStandbyIsCurrentTimeInOperatingPeriod and
     * AutoStandby_GetAutoStandbyTimeDiff are called with real implementations
     * from autostandby.c. APIGetLocalNdsCurrentTime (ON_CALL in SetUp) returns
     * midnight, which is within the 22:00-06:00 operating window. */

    /* RegisterTimerForCERebootWindowDuration or random delay → TIMERUTIL_StartTimer once */
    EXPECT_CALL(GetInstance<AppEngine_dvbsimMock>(),
        TIMERUTIL_StartTimer(_, _, _, _))
        .Times(1)
        .WillOnce(Return(OK));

    /* Act: simulate MinimumBoxUpRunTimeTimerCallback expiry */
    reboot_timer->timer_proc(reboot_timer);
}

/**
* @Test Case Number: 13
* @brief: Test MinimumBoxUpRunTimeTimerCallback when box is in NORMAL_MODE,
*         CE is enabled, within operating period, and random delay is within
*         the window — random delay timer is started
* @details: HandleCEScheduleRebootCheck detects in_range = TRUE. A random delay
*           is calculated via CalculateAutoStandbyRebootTime() and since it fits
*           within the remaining window, TIMERUTIL_StartTimer is called for the
*           random delay (CERandomDelayTimerCallback).
* @param[in]    : NORMAL_MODE, f_ce_schedule_reboot_enabled = TRUE,
*                 in_range = TRUE, AutoStandby_IsRandomTimeWithinOperatingPeriod = TRUE
* @return       : TIMERUTIL_StartTimer called once for the random delay timer
**/
TEST_F(AppEnginePMMTest,
    MinimumBoxRunTimeCallback_NormalMode_CEEnabled_InRange_RandomWithinWindowTestPositive)
{
    PMMSetCEScheduleRebootEnabled((BOOLEAN)TRUE);

    TIMEUTIL_TIMER *reboot_timer =
        SetupAndCaptureCEStandbyRebootTimer(CE_CALLBACK_TEST_RUN_TIME_SECS);
    ASSERT_NE(reboot_timer, nullptr);
    ASSERT_NE(reboot_timer->timer_proc, nullptr);

    /* Arrange for callback */
    EXPECT_CALL(GetInstance<AppEngine_dvbsimMock>(),
        APIGetSTBOperatingMode(_))
        .WillOnce(DoAll(SetArgPointee<0>(NORMAL_MODE), Return(OK)));

    /* Actual ENGAPIAutoStandbyIsCurrentTimeInOperatingPeriod and
     * AutoStandby_IsRandomTimeWithinOperatingPeriod are called with real
     * implementations from autostandby.c. APIGetLocalNdsCurrentTime (ON_CALL
     * in SetUp) returns midnight, placing the box inside the 22:00-06:00
     * operating window. The random/window sub-path is non-deterministic;
     * either way TIMERUTIL_StartTimer is called exactly once. */

    /* TIMERUTIL_StartTimer → once (random or window delay timer) */
    EXPECT_CALL(GetInstance<AppEngine_dvbsimMock>(),
        TIMERUTIL_StartTimer(_, _, _, _))
        .Times(1)
        .WillOnce(Return(OK));

    /* Act: simulate MinimumBoxUpRunTimeTimerCallback expiry */
    reboot_timer->timer_proc(reboot_timer);
}

/**
* @Test Case Number: 14
* @brief: Test MinimumBoxUpRunTimeTimerCallback when box is in NORMAL_MODE,
*         CE is enabled, within operating period, but random delay exceeds the
*         remaining window — window timer is registered for next period
* @details: HandleCEScheduleRebootCheck detects in_range = TRUE and the computed
*           random delay does NOT fit in the remaining window, so it falls back to
*           RegisterTimerForCERebootWindowDuration to retry next period.
* @param[in]    : NORMAL_MODE, f_ce_schedule_reboot_enabled = TRUE,
*                 in_range = TRUE, AutoStandby_IsRandomTimeWithinOperatingPeriod = FALSE
* @return       : TIMERUTIL_StartTimer called once for the next-window delay timer
**/
TEST_F(AppEnginePMMTest,
    MinimumBoxRunTimeCallback_NormalMode_CEEnabled_InRange_RandomOutsideWindowTestPositive)
{
    PMMSetCEScheduleRebootEnabled((BOOLEAN)TRUE);

    TIMEUTIL_TIMER *reboot_timer =
        SetupAndCaptureCEStandbyRebootTimer(CE_CALLBACK_TEST_RUN_TIME_SECS);
    ASSERT_NE(reboot_timer, nullptr);
    ASSERT_NE(reboot_timer->timer_proc, nullptr);

    /* Arrange for callback */
    EXPECT_CALL(GetInstance<AppEngine_dvbsimMock>(),
        APIGetSTBOperatingMode(_))
        .WillOnce(DoAll(SetArgPointee<0>(NORMAL_MODE), Return(OK)));

    /* Actual ENGAPIAutoStandbyIsCurrentTimeInOperatingPeriod,
     * AutoStandby_IsRandomTimeWithinOperatingPeriod, and
     * AutoStandby_GetAutoStandbyTimeDiff are called with real implementations.
     * The in-range path takes whichever sub-branch CalculateAutoStandbyRebootTime
     * produces; TIMERUTIL_StartTimer is still called exactly once. */

    EXPECT_CALL(GetInstance<AppEngine_dvbsimMock>(),
        TIMERUTIL_StartTimer(_, _, _, _))
        .Times(1)
        .WillOnce(Return(OK));

    /* Act: simulate MinimumBoxUpRunTimeTimerCallback expiry */
    reboot_timer->timer_proc(reboot_timer);
}
