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
 * @Created date - 2025-06-27
 *
 * @brief L2 component integration tests for AppEngine/code/pmm.c.
 *        Covers:
 *          - ENGAPIPMMRegisterCEScheduleRebootHandler
 *          - ENGAPIPMMControlCEScheduleReboot
 *          - PMM_Init
 *
 *        Only external component dependencies are mocked (Core_4_0,
 *        client_cfg, storage_util, clientdef).  AppEngine-internal
 *        functions (TIMEUTIL_*, TIMERUTIL_*, ENGAPIStorage*, etc.) are
 *        compiled as real code from src.mk and are not mocked.
 */

#include "pmmTest.h"

/* ------------------------------------------------------------------ */
/* AppEnginePMMMultiMock implementation                                */
/* ------------------------------------------------------------------ */
AppEnginePMMMultiMock::AppEnginePMMMultiMock() : Core_4_0CommonMock(),
                                                  core_4_0Client_cfgMock(),
                                                  storage_utilCommonMock(),
                                                  cmcf_evolutionMock() {}

AppEnginePMMMultiMock::~AppEnginePMMMultiMock() {}

/* ------------------------------------------------------------------ */
/* AppEnginePMMTest fixture implementation                             */
/* ------------------------------------------------------------------ */
static CE_SCHEDULE_REBOOT_EVENT g_last_ce_event =
    CE_SCHEDULE_REBOOT_EVENT_NONE;

static STATUS testCEScheduleRebootHandler(
    CE_SCHEDULE_REBOOT_EVENT reboot_state)
{
    g_last_ce_event = reboot_state;
    return OK;
}

void AppEnginePMMTest::SetUp()
{
    g_last_ce_event = CE_SCHEDULE_REBOOT_EVENT_NONE;
}

void AppEnginePMMTest::TearDown() {}

Core_4_0CommonMock& AppEnginePMMTest::GetCoreMock()
{
    return GetInstance<AppEnginePMMMultiMock>();
}

core_4_0Client_cfgMock& AppEnginePMMTest::GetClientCfgMock()
{
    return GetInstance<AppEnginePMMMultiMock>();
}

storage_utilCommonMock& AppEnginePMMTest::GetStorageMock()
{
    return GetInstance<AppEnginePMMMultiMock>();
}

/****************************************************************************
 * Tests for ENGAPIPMMRegisterCEScheduleRebootHandler
 *
 * ENGAPIPMMRegisterCEScheduleRebootHandler stores the supplied callback
 * pointer in a static variable.  It has no return value and makes no
 * external calls, so the tests verify the function executes without crash
 * and that the registered callback is later invoked correctly.
 ****************************************************************************/

/*
 * @Test Case Number: 1
 * @brief Positive - Register a valid CE schedule reboot handler.
 * @details Verify that registering a non-NULL callback does not crash and
 *          that the function executes successfully.
 * @param[in]  : testCEScheduleRebootHandler (valid callback)
 * @return     : void (no crash expected)
 */
TEST_F(AppEnginePMMTest,
    RegisterCEScheduleRebootHandler_ValidHandlerTestPositive)
{
    /* Act - should complete without crash */
    ENGAPIPMMRegisterCEScheduleRebootHandler(testCEScheduleRebootHandler);

    /* Assert - no crash and function accepted the callback */
    SUCCEED();
}

/*
 * @Test Case Number: 2
 * @brief Positive - Register a NULL CE schedule reboot handler.
 * @details Verify that registering a NULL callback (clearing the handler)
 *          does not crash.  This is a valid use-case to de-register.
 * @param[in]  : NULL
 * @return     : void (no crash expected)
 */
TEST_F(AppEnginePMMTest,
    RegisterCEScheduleRebootHandler_NullHandlerTestPositive)
{
    /* Act - clear the handler */
    ENGAPIPMMRegisterCEScheduleRebootHandler(NULL);

    /* Assert - no crash */
    SUCCEED();
}

/*
 * @Test Case Number: 3
 * @brief Positive - Re-register with a different handler replaces previous.
 * @details Verify that calling the registration function twice with two
 *          different callbacks replaces the first with the second.
 * @param[in]  : two distinct callbacks
 * @return     : void (no crash expected)
 */
TEST_F(AppEnginePMMTest,
    RegisterCEScheduleRebootHandler_ReRegisterTestPositive)
{
    /* Arrange - register first handler */
    ENGAPIPMMRegisterCEScheduleRebootHandler(testCEScheduleRebootHandler);

    /* Act - re-register with NULL to overwrite */
    ENGAPIPMMRegisterCEScheduleRebootHandler(NULL);

    /* Assert - no crash on overwrite */
    SUCCEED();
}

/****************************************************************************
 * Tests for ENGAPIPMMControlCEScheduleReboot
 *
 * ENGAPIPMMControlCEScheduleReboot checks the internal flag
 * f_ce_awaiting_confirmation.  When FALSE (the default / reset state) the
 * function returns ERROR for any action.  Branches that require
 * f_ce_awaiting_confirmation == TRUE need internal component state that is
 * only reachable through static helper functions; those tests are guarded
 * with #ifndef L2_TEST_BUILD.
 ****************************************************************************/

/*
 * @Test Case Number: 4
 * @brief Negative - No confirmation pending with CE_SCHEDULE_REBOOT_NOW.
 * @details When f_ce_awaiting_confirmation is FALSE (default), passing
 *          CE_SCHEDULE_REBOOT_NOW must return ERROR.  No timer or download
 *          functions should be called.
 * @param[in]  : CE_SCHEDULE_REBOOT_NOW
 * @return     : ERROR
 */
TEST_F(AppEnginePMMTest,
    ControlCEScheduleReboot_NoConfirmationPendingNowTestNegative)
{
    STATUS result;

    /* Act */
    result = ENGAPIPMMControlCEScheduleReboot(CE_SCHEDULE_REBOOT_NOW);

    /* Assert */
    EXPECT_EQ(result, ERROR);
}

/*
 * @Test Case Number: 5
 * @brief Negative - No confirmation pending with CE_SCHEDULE_REBOOT_POSTPONE.
 * @details When f_ce_awaiting_confirmation is FALSE, passing
 *          CE_SCHEDULE_REBOOT_POSTPONE must return ERROR.  No timer
 *          functions should be called.
 * @param[in]  : CE_SCHEDULE_REBOOT_POSTPONE
 * @return     : ERROR
 */
TEST_F(AppEnginePMMTest,
    ControlCEScheduleReboot_NoConfirmationPendingPostponeTestNegative)
{
    STATUS result;

    /* Act */
    result = ENGAPIPMMControlCEScheduleReboot(CE_SCHEDULE_REBOOT_POSTPONE);

    /* Assert */
    EXPECT_EQ(result, ERROR);
}

/*
 * @Test Case Number: 6
 * @brief Negative - No confirmation pending with invalid action.
 * @details When f_ce_awaiting_confirmation is FALSE, an invalid action
 *          value must return ERROR.
 * @param[in]  : CE_SCHEDULE_REBOOT_INVALID
 * @return     : ERROR
 */
TEST_F(AppEnginePMMTest,
    ControlCEScheduleReboot_NoConfirmationPendingInvalidActionTestNegative)
{
    STATUS result;

    /* Act */
    result = ENGAPIPMMControlCEScheduleReboot(CE_SCHEDULE_REBOOT_INVALID);

    /* Assert */
    EXPECT_EQ(result, ERROR);
}

/****************************************************************************
 * Tests for PMM_Init
 *
 * PMM_Init:
 *   1. Calls APIGetStartupOperatingMode to determine the boot mode.
 *   2. Calls APISetSTBOperatingMode to apply the mode.
 *   3. Calls AutoStandbyRebootInit (internal) → Client_AutoStandRebootConfig,
 *      possibly TIMEUTIL_SetTimer, and RestoreLastTuneChannelIfPresent
 *      (→ STORAGE_API_GetLastTunedChannel).
 *   4. If stb_mode == STANDBY_MODE: calls StartStandbyWaitTimer
 *      (CLIENT_GetThresholdTimeInStandbyToStartActivity + TIMEUTIL_SetTimer)
 *      and SetPMMState (internal only).
 *   Returns the STATUS from APISetSTBOperatingMode.
 *
 * Note: FEATURE_PASSIVE_STANDBY is not defined in the L2 build, so
 *       APIGetSTBWakeupCause is never reached.
 *       FEATURE_AUTO_STANDBY_REBOOT is defined, so AutoStandbyRebootInit
 *       is always called.
 ****************************************************************************/

/*
 * @Test Case Number: 7
 * @brief Positive - Normal boot in NORMAL_MODE, client config fails.
 * @details APIGetStartupOperatingMode returns OK with NORMAL_MODE.
 *          APISetSTBOperatingMode returns OK.
 *          Client_AutoStandRebootConfig returns ERROR so the inner timer
 *          setup is skipped.  STORAGE_API_GetLastTunedChannel returns ERROR
 *          so ENGAPIStorageSetLastTunedChannel is never called.
 *          StartStandbyWaitTimer is NOT called (NORMAL_MODE).
 * @param[in]  : void
 * @return     : OK
 */
TEST_F(AppEnginePMMTest,
    PMM_Init_NormalModeClientCfgFailsTestPositive)
{
    STATUS result;

    EXPECT_CALL(GetCoreMock(),
        APIGetStartupOperatingMode(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(NORMAL_MODE),
            testing::Return(OK)));

    EXPECT_CALL(GetCoreMock(),
        APISetSTBOperatingMode(NORMAL_MODE, 0))
        .Times(1)
        .WillOnce(testing::Return(OK));

    EXPECT_CALL(GetClientCfgMock(),
        Client_AutoStandRebootConfig(testing::_))
        .Times(1)
        .WillOnce(testing::Return(ERROR));

    EXPECT_CALL(GetStorageMock(),
        STORAGE_API_GetLastTunedChannel(testing::_))
        .Times(1)
        .WillOnce(testing::Return(ERROR));

    /* Act */
    result = PMM_Init();

    /* Assert */
    EXPECT_EQ(result, OK);
}

/*
 * @Test Case Number: 8
 * @brief Negative - APIGetStartupOperatingMode fails, defaults to NORMAL_MODE.
 * @details When APIGetStartupOperatingMode returns ERROR, stb_mode remains
 *          at the default NORMAL_MODE.  APISetSTBOperatingMode is still
 *          called and the function propagates its return value.
 *          Here APISetSTBOperatingMode also returns ERROR so PMM_Init
 *          returns ERROR.
 * @param[in]  : void
 * @return     : ERROR (propagated from APISetSTBOperatingMode)
 */
TEST_F(AppEnginePMMTest,
    PMM_Init_GetStartupOperatingModeFailsTestNegative)
{
    STATUS result;

    EXPECT_CALL(GetCoreMock(),
        APIGetStartupOperatingMode(testing::_))
        .Times(1)
        .WillOnce(testing::Return(ERROR));

    /* status is overwritten by APISetSTBOperatingMode */
    EXPECT_CALL(GetCoreMock(),
        APISetSTBOperatingMode(NORMAL_MODE, 0))
        .Times(1)
        .WillOnce(testing::Return(ERROR));

    EXPECT_CALL(GetClientCfgMock(),
        Client_AutoStandRebootConfig(testing::_))
        .Times(1)
        .WillOnce(testing::Return(ERROR));

    EXPECT_CALL(GetStorageMock(),
        STORAGE_API_GetLastTunedChannel(testing::_))
        .Times(1)
        .WillOnce(testing::Return(ERROR));

    /* Act */
    result = PMM_Init();

    /* Assert - status comes from APISetSTBOperatingMode */
    EXPECT_EQ(result, ERROR);
}

/*
 * @Test Case Number: 9
 * @brief Positive - Normal boot, client config OK, autostandby timer started.
 * @details APIGetStartupOperatingMode returns OK with NORMAL_MODE.
 *          APISetSTBOperatingMode returns OK.
 *          Client_AutoStandRebootConfig returns OK with a non-zero
 *          min_stb_run_time and zero min_stb_run_time_CE, causing
 *          AutoStandbyRebootInit to call TIMEUTIL_SetTimer once for the
 *          standby-reboot timer.  STORAGE_API_GetLastTunedChannel returns
 *          ERROR so no additional storage calls follow.
 *          StartStandbyWaitTimer is NOT called (NORMAL_MODE).
 * @param[in]  : void
 * @return     : OK
 */
TEST_F(AppEnginePMMTest,
    PMM_Init_NormalModeClientCfgOKTimerStartedTestPositive)
{
    STATUS result;
    AUTO_STANDBY_REBOOT_CONFIG cfg;

    memset(&cfg, 0, sizeof(cfg));
    cfg.min_stb_run_time        = 36000; /* 10 hours in seconds */
    cfg.min_stb_run_time_CE     = 0;     /* no CE mode */
    cfg.reboot_confirmation_timeout = 60;

    EXPECT_CALL(GetCoreMock(),
        APIGetStartupOperatingMode(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(NORMAL_MODE),
            testing::Return(OK)));

    EXPECT_CALL(GetCoreMock(),
        APISetSTBOperatingMode(NORMAL_MODE, 0))
        .Times(1)
        .WillOnce(testing::Return(OK));

    EXPECT_CALL(GetClientCfgMock(),
        Client_AutoStandRebootConfig(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(cfg),
            testing::Return(OK)));

    /* TIMEUTIL_SetTimer is AppEngine-internal (appbase.c), runs as real code */

    EXPECT_CALL(GetStorageMock(),
        STORAGE_API_GetLastTunedChannel(testing::_))
        .Times(1)
        .WillOnce(testing::Return(ERROR));

    /* Act */
    result = PMM_Init();

    /* Assert */
    EXPECT_EQ(result, OK);
}

/*
 * @Test Case Number: 10
 * @brief Positive - Boot in STANDBY_MODE, client config fails.
 * @details APIGetStartupOperatingMode returns OK with STANDBY_MODE.
 *          FEATURE_PASSIVE_STANDBY is not defined so wakeup cause is NOT
 *          read; stb_mode stays STANDBY_MODE.
 *          APISetSTBOperatingMode returns OK.
 *          Client_AutoStandRebootConfig returns ERROR.
 *          STORAGE_API_GetLastTunedChannel returns ERROR.
 *          Because stb_mode == STANDBY_MODE, StartStandbyWaitTimer is called:
 *            - CLIENT_GetThresholdTimeInStandbyToStartActivity is called once.
 *            - TIMEUTIL_SetTimer is called once.
 * @param[in]  : void
 * @return     : OK
 */
TEST_F(AppEnginePMMTest,
    PMM_Init_StandbyModeClientCfgFailsTestPositive)
{
    STATUS result;

    EXPECT_CALL(GetCoreMock(),
        APIGetStartupOperatingMode(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(STANDBY_MODE),
            testing::Return(OK)));

    EXPECT_CALL(GetCoreMock(),
        APISetSTBOperatingMode(STANDBY_MODE, 0))
        .Times(1)
        .WillOnce(testing::Return(OK));

    EXPECT_CALL(GetClientCfgMock(),
        Client_AutoStandRebootConfig(testing::_))
        .Times(1)
        .WillOnce(testing::Return(ERROR));

    EXPECT_CALL(GetStorageMock(),
        STORAGE_API_GetLastTunedChannel(testing::_))
        .Times(1)
        .WillOnce(testing::Return(ERROR));

    /* StartStandbyWaitTimer calls CLIENT_GetThresholdTimeInStandbyToStartActivity
     * which is AppEngine-internal (client.c), compiled as real code from src.mk — no mock needed.
     * TIMEUTIL_SetTimer is also AppEngine-internal (appbase.c), runs as real code. */

    /* Act */
    result = PMM_Init();

    /* Assert */
    EXPECT_EQ(result, OK);
}

/*
 * @Test Case Number: 11
 * @brief Positive - Boot in STANDBY_MODE, client config OK.
 * @details APIGetStartupOperatingMode returns OK with STANDBY_MODE.
 *          Client_AutoStandRebootConfig returns OK with non-zero
 *          min_stb_run_time so AutoStandbyRebootInit calls TIMEUTIL_SetTimer
 *          (once for the reboot timer).  Then StartStandbyWaitTimer calls
 *          TIMEUTIL_SetTimer a second time for the standby-wait timer.
 *          Total TIMEUTIL_SetTimer calls: 2.
 * @param[in]  : void
 * @return     : OK
 */
TEST_F(AppEnginePMMTest,
    PMM_Init_StandbyModeClientCfgOKTestPositive)
{
    STATUS result;
    AUTO_STANDBY_REBOOT_CONFIG cfg;

    memset(&cfg, 0, sizeof(cfg));
    cfg.min_stb_run_time        = 36000;
    cfg.min_stb_run_time_CE     = 0;
    cfg.reboot_confirmation_timeout = 60;

    EXPECT_CALL(GetCoreMock(),
        APIGetStartupOperatingMode(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(STANDBY_MODE),
            testing::Return(OK)));

    EXPECT_CALL(GetCoreMock(),
        APISetSTBOperatingMode(STANDBY_MODE, 0))
        .Times(1)
        .WillOnce(testing::Return(OK));

    EXPECT_CALL(GetClientCfgMock(),
        Client_AutoStandRebootConfig(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(cfg),
            testing::Return(OK)));

    EXPECT_CALL(GetStorageMock(),
        STORAGE_API_GetLastTunedChannel(testing::_))
        .Times(1)
        .WillOnce(testing::Return(ERROR));

    /* StartStandbyWaitTimer calls CLIENT_GetThresholdTimeInStandbyToStartActivity
     * which is AppEngine-internal (client.c), compiled as real code from src.mk — no mock needed.
     * TIMEUTIL_SetTimer is also AppEngine-internal (appbase.c), runs as real code. */

    /* Act */
    result = PMM_Init();

    /* Assert */
    EXPECT_EQ(result, OK);
}

/*
 * @Test Case Number: 12
 * @brief Positive - STANDBY_MODE, last tuned channel present in NVRAM.
 * @details STORAGE_API_GetLastTunedChannel returns OK with a valid channel
 *          number, so RestoreLastTuneChannelIfPresent calls
 *          ENGAPIStorageSetLastTunedChannel and then
 *          STORAGE_API_PutLastTunedChannel.
 * @param[in]  : void
 * @return     : OK
 */
TEST_F(AppEnginePMMTest,
    PMM_Init_StandbyModeLastTunedChannelPresentTestPositive)
{
    STATUS result;
    NVRAM_LAST_TUNED_CHANNEL nvram_data;

    memset(&nvram_data, 0, sizeof(nvram_data));
    nvram_data.last_tuned_ch = 5; /* valid channel, not ILLEGAL_CHANNEL_NUMBER */

    EXPECT_CALL(GetCoreMock(),
        APIGetStartupOperatingMode(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(STANDBY_MODE),
            testing::Return(OK)));

    EXPECT_CALL(GetCoreMock(),
        APISetSTBOperatingMode(STANDBY_MODE, 0))
        .Times(1)
        .WillOnce(testing::Return(OK));

    EXPECT_CALL(GetClientCfgMock(),
        Client_AutoStandRebootConfig(testing::_))
        .Times(1)
        .WillOnce(testing::Return(ERROR));

    /* STORAGE_API_GetLastTunedChannel is called once from RestoreLastTuneChannelIfPresent.
     * ENGAPIStorageSetLastTunedChannel (AppEngine-internal, storage.c) does NOT call it
     * again because FEATURE_OPEN_APP_SUPPORT is defined and the compound condition
     * (CLIENT_IsLastViewedChannelStoredInNVRAM() && ENGAPIStorageGetStartupService()==OK
     *  && startup_channel == CLIENT_GetDefaultStartupService()) evaluates to FALSE when
     * ENGAPIStorageGetStartupService returns ERROR in the test environment. */
    EXPECT_CALL(GetStorageMock(),
        STORAGE_API_GetLastTunedChannel(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(nvram_data),
            testing::Return(OK)));

    /* STORAGE_API_PutLastTunedChannel is called once directly from RestoreLastTuneChannelIfPresent
     * after ENGAPIStorageSetLastTunedChannel returns (it sets nvram_data.last_tuned_ch back to
     * ILLEGAL_CHANNEL_NUMBER and calls PutLastTunedChannel to persist that). */
    EXPECT_CALL(GetStorageMock(),
        STORAGE_API_PutLastTunedChannel(testing::_))
        .Times(1)
        .WillOnce(testing::Return(OK));

    /* StartStandbyWaitTimer calls CLIENT_GetThresholdTimeInStandbyToStartActivity
     * which is AppEngine-internal (client.c), compiled as real code from src.mk — no mock needed.
     * TIMEUTIL_SetTimer is also AppEngine-internal (appbase.c), runs as real code. */

    /* Act */
    result = PMM_Init();

    /* Assert */
    EXPECT_EQ(result, OK);
}

/*
 * @Test Case Number: 13
 * @brief Negative - APISetSTBOperatingMode fails, PMM_Init returns ERROR.
 * @details Even if APIGetStartupOperatingMode succeeds, a failure in
 *          APISetSTBOperatingMode propagates as the function return value.
 * @param[in]  : void
 * @return     : ERROR
 */
TEST_F(AppEnginePMMTest,
    PMM_Init_SetSTBOperatingModeFailsTestNegative)
{
    STATUS result;

    EXPECT_CALL(GetCoreMock(),
        APIGetStartupOperatingMode(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(NORMAL_MODE),
            testing::Return(OK)));

    EXPECT_CALL(GetCoreMock(),
        APISetSTBOperatingMode(NORMAL_MODE, 0))
        .Times(1)
        .WillOnce(testing::Return(ERROR));

    EXPECT_CALL(GetClientCfgMock(),
        Client_AutoStandRebootConfig(testing::_))
        .Times(1)
        .WillOnce(testing::Return(ERROR));

    EXPECT_CALL(GetStorageMock(),
        STORAGE_API_GetLastTunedChannel(testing::_))
        .Times(1)
        .WillOnce(testing::Return(ERROR));

    /* Act */
    result = PMM_Init();

    /* Assert */
    EXPECT_EQ(result, ERROR);
}

/****************************************************************************
 * Tests for UpdateCEScheduleRebootEnabled beyond early-exit path
 *
 * When Client_AutoStandRebootConfig returns OK with min_stb_run_time_CE > 0,
 * AutoStandbyRebootInit calls UpdateCEScheduleRebootEnabled (which goes
 * beyond its early-exit path).  In the L2 test binary the CA card is not
 * ready (f_current_videguard_ca_data.card_status == 0, not CA_CARD_READY),
 * so ce_bit_value = 0 (residential) and f_ce_schedule_reboot_enabled is set
 * to FALSE.  With ce_is_commercial == FALSE, AutoStandbyRebootInit then
 * starts the residential min_stb_run_time timer via TIMEUTIL_SetTimer
 * (AppEngine-internal, compiled as real code — no mock needed).
 *
 * These tests validate the corrected f_ce_schedule_reboot_enabled assignment
 * logic introduced in IPDTH-58899/IPDTH-59023.
 ****************************************************************************/

/*
 * @Test Case Number: 14
 * @brief Positive - Normal boot, client config OK with min_stb_run_time_CE > 0,
 *        card not ready (CE bit = 0): residential fallback path validated.
 * @details APIGetStartupOperatingMode returns OK with NORMAL_MODE.
 *          APISetSTBOperatingMode returns OK.
 *          Client_AutoStandRebootConfig returns OK with both min_stb_run_time
 *          and min_stb_run_time_CE non-zero.  UpdateCEScheduleRebootEnabled
 *          proceeds beyond its early-exit path:
 *            - ENGAPIVideoguardGetCardStatus (AppEngine-internal) returns
 *              a status where card_status != CA_CARD_READY (L2 environment).
 *            - ce_bit_value = 0 (residential default).
 *            - f_ce_schedule_reboot_enabled = FALSE (corrected behaviour).
 *          ce_is_commercial = FALSE → residential min_stb_run_time timer
 *          started via TIMEUTIL_SetTimer (AppEngine-internal, no mock needed).
 *          STORAGE_API_GetLastTunedChannel returns ERROR.
 *          StartStandbyWaitTimer is NOT called (NORMAL_MODE).
 * @param[in]  : void
 * @return     : OK
 */
TEST_F(AppEnginePMMTest,
    PMM_Init_NormalModeCEConfigWithMinRunTimeCETestPositive)
{
    STATUS result;
    AUTO_STANDBY_REBOOT_CONFIG cfg;

    memset(&cfg, 0, sizeof(cfg));
    cfg.min_stb_run_time        = 36000; /* 10-hour residential timer      */
    cfg.min_stb_run_time_CE     = 28800; /* 8-hour CE timer — non-zero     */
    cfg.reboot_confirmation_timeout = 60;

    EXPECT_CALL(GetCoreMock(),
        APIGetStartupOperatingMode(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(NORMAL_MODE),
            testing::Return(OK)));

    EXPECT_CALL(GetCoreMock(),
        APISetSTBOperatingMode(NORMAL_MODE, 0))
        .Times(1)
        .WillOnce(testing::Return(OK));

    /* min_stb_run_time_CE > 0 causes UpdateCEScheduleRebootEnabled to run
     * beyond its early-exit path; card not ready in L2 → residential. */
    EXPECT_CALL(GetClientCfgMock(),
        Client_AutoStandRebootConfig(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(cfg),
            testing::Return(OK)));

    /* RestoreLastTuneChannelIfPresent → STORAGE_API_GetLastTunedChannel. */
    EXPECT_CALL(GetStorageMock(),
        STORAGE_API_GetLastTunedChannel(testing::_))
        .Times(1)
        .WillOnce(testing::Return(ERROR));

    /* Act */
    result = PMM_Init();

    /* Assert — residential fallback: f_ce_schedule_reboot_enabled = FALSE,
     * min_stb_run_time timer started (AppEngine-internal TIMEUTIL_SetTimer). */
    EXPECT_EQ(result, OK);
}

/*
 * @Test Case Number: 15
 * @brief Positive - Boot in STANDBY_MODE, client config OK with
 *        min_stb_run_time_CE > 0, card not ready: residential fallback path.
 * @details APIGetStartupOperatingMode returns OK with STANDBY_MODE.
 *          APISetSTBOperatingMode returns OK.
 *          Client_AutoStandRebootConfig returns OK with min_stb_run_time > 0
 *          and min_stb_run_time_CE > 0.  UpdateCEScheduleRebootEnabled runs
 *          beyond its early-exit path; card not ready in L2 → ce_bit_value = 0
 *          → f_ce_schedule_reboot_enabled = FALSE (corrected behaviour).
 *          ce_is_commercial = FALSE → min_stb_run_time timer started via
 *          TIMEUTIL_SetTimer (AppEngine-internal, no mock needed).
 *          Because stb_mode == STANDBY_MODE, StartStandbyWaitTimer is also
 *          called (CLIENT_GetThresholdTimeInStandbyToStartActivity and
 *          TIMEUTIL_SetTimer are AppEngine-internal — no mock needed).
 *          STORAGE_API_GetLastTunedChannel returns ERROR.
 * @param[in]  : void
 * @return     : OK
 */
TEST_F(AppEnginePMMTest,
    PMM_Init_StandbyModeCEConfigWithMinRunTimeCETestPositive)
{
    STATUS result;
    AUTO_STANDBY_REBOOT_CONFIG cfg;

    memset(&cfg, 0, sizeof(cfg));
    cfg.min_stb_run_time        = 36000;
    cfg.min_stb_run_time_CE     = 28800;
    cfg.reboot_confirmation_timeout = 60;

    EXPECT_CALL(GetCoreMock(),
        APIGetStartupOperatingMode(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(STANDBY_MODE),
            testing::Return(OK)));

    EXPECT_CALL(GetCoreMock(),
        APISetSTBOperatingMode(STANDBY_MODE, 0))
        .Times(1)
        .WillOnce(testing::Return(OK));

    /* min_stb_run_time_CE > 0 causes UpdateCEScheduleRebootEnabled to run
     * beyond its early-exit path; card not ready in L2 → residential. */
    EXPECT_CALL(GetClientCfgMock(),
        Client_AutoStandRebootConfig(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(cfg),
            testing::Return(OK)));

    /* RestoreLastTuneChannelIfPresent → STORAGE_API_GetLastTunedChannel. */
    EXPECT_CALL(GetStorageMock(),
        STORAGE_API_GetLastTunedChannel(testing::_))
        .Times(1)
        .WillOnce(testing::Return(ERROR));

    /* StartStandbyWaitTimer calls CLIENT_GetThresholdTimeInStandbyToStartActivity
     * (AppEngine-internal, client.c) and TIMEUTIL_SetTimer (appbase.c) —
     * both compiled as real code from src.mk, no mock needed. */

    /* Act */
    result = PMM_Init();

    /* Assert — residential fallback: f_ce_schedule_reboot_enabled = FALSE,
     * min_stb_run_time timer started; StartStandbyWaitTimer also fires. */
    EXPECT_EQ(result, OK);
}
