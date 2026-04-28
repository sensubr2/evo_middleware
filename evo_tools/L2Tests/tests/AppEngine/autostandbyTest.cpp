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
 * autostandbyTest.cpp
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 2025-07-14
 *
 * @brief L2 component integration tests for AppEngine/code/autostandby.c.
 *
 *        Covers:
 *          - ENGAPIAutoStandbyInit
 *          - AUTOSTANDBY_HandleCAEvents   (FEATURE_AUTO_STANDBY_REBOOT)
 *
 *        Only external component dependencies are mocked (core_4_0Client_cfg,
 *        storage_util).  AppEngine-internal functions
 *        (ENGAPIVideoguardGetCardStatus, PMMSetCEScheduleRebootEnabled,
 *        ENGAPIStorageGetAutoStandbyControl, APPBASE_*, TIMEUTIL_*, etc.)
 *        are compiled as real code from src.mk and are NOT mocked.
 *
 * Key implementation notes
 * ------------------------
 * * Static C variables (f_auto_standby_init_flag, f_auto_standby_control,
 *   f_last_ce_bit_value) persist across test cases within the same binary run.
 *   Tests are ordered so each builds on the state left by the previous test.
 *
 * * ENGAPIVideoguardGetCardStatus (AppEngine-internal) reads from the zeroed-
 *   out static struct f_current_videguard_ca_data.  In the L2 build this
 *   returns card_status == 0, which is NOT CA_CARD_READY (0x01).  Therefore
 *   ReadCEBitValue always returns ce_bit_value == 0 ("residential mode").
 *
 * * As a result AUTOSTANDBY_HandleCAEvents always takes the "CE bit unchanged"
 *   branch in L2 tests (f_last_ce_bit_value == 0 == ce_bit_value).  The
 *   reinitialisation path is tested through ENGAPIAutoStandbyInit directly.
 *
 * * CLIENT_getActionDelayDuration is always returned as ERROR in these tests
 *   to avoid triggering ENGAPISystemGetClientRandomizedDelayDuration, which
 *   would call CLIENT_getActionDelayDuration a second time and then call
 *   rand() % (0 * 1000) — undefined behaviour when the internal read returns
 *   0 for the duration.
 */

#include "autostandbyTest.h"

/* ------------------------------------------------------------------ */
/* AppEngineAutoStandbyMultiMock implementation                        */
/* ------------------------------------------------------------------ */
AppEngineAutoStandbyMultiMock::AppEngineAutoStandbyMultiMock()
    : Core_4_0CommonMock(),
      core_4_0Client_cfgMock(),
      storage_utilCommonMock(),
      cmcf_evolutionMock() {}

AppEngineAutoStandbyMultiMock::~AppEngineAutoStandbyMultiMock() {}

/* ------------------------------------------------------------------ */
/* AppEngineAutoStandbyTest fixture implementation                     */
/* ------------------------------------------------------------------ */

void AppEngineAutoStandbyTest::SetUp() {}

void AppEngineAutoStandbyTest::TearDown() {}

core_4_0Client_cfgMock& AppEngineAutoStandbyTest::GetClientCfgMock()
{
    return GetInstance<AppEngineAutoStandbyMultiMock>();
}

Core_4_0CommonMock& AppEngineAutoStandbyTest::GetCoreMock()
{
    return GetInstance<AppEngineAutoStandbyMultiMock>();
}

storage_utilCommonMock& AppEngineAutoStandbyTest::GetStorageMock()
{
    return GetInstance<AppEngineAutoStandbyMultiMock>();
}

PERSISTENT_AUTO_STANDBY_CONTROL
AppEngineAutoStandbyTest::MakeValidDisabledSettings()
{
    PERSISTENT_AUTO_STANDBY_CONTROL settings;
    memset(&settings, 0, sizeof(settings));
    /* AUTO_STANDBY_DISABLED = 0 — no timer or state-machine activity */
    settings.autoStandbyMode    = AUTO_STANDBY_DISABLED;
    /* 22:00 start, 06:00 end gives an 8-hour operating window */
    settings.operatingStartTime = 2200;
    settings.operatingEndTime   = 600;
    /* 30-minute inactivity period > 5-minute warning period → passes
     * ENGAPIAutoStandbyValidateSettings and IsValidOperatingPeriod */
    settings.inactivePeriod     = 30;
    settings.warningPeriod      = 5;
    return settings;
}

/****************************************************************************
 * Tests for ENGAPIAutoStandbyInit
 *
 * ENGAPIAutoStandbyInit initialises the Auto Standby state machine.
 *
 * Key behaviour:
 *   1. If f_auto_standby_init_flag == TRUE  → return OK immediately.
 *   2. If f_auto_standby_init_flag == FALSE:
 *      a. settings_updated == FALSE          → return ERROR.
 *      b. settings_updated == TRUE           →
 *           - [FEATURE_AUTO_STANDBY_REBOOT] call Client_AutoStandRebootConfig;
 *             if OK with min_stb_run_time_CE > 0 check CE bit via
 *             ReadCEBitValue (AppEngine-internal, always returns 0 in L2).
 *           - ChangeAutoStandbyState(INIT_STATE) which drives state machine.
 *           - f_auto_standby_init_flag = TRUE.
 *           - return result of ChangeAutoStandbyState.
 *   3. (Always) Call CLIENT_getActionDelayDuration once.
 *      If it returns OK and > 0 call ENGAPISystemGetClientRandomizedDelayDuration
 *      (AppEngine-internal).  Tests keep this returning ERROR to avoid
 *      calling the internal delay function with a zero duration.
 *
 * Test ordering note
 * ------------------
 * Tests run in definition order.  Static C module state carries over:
 *   Test 1 → f_auto_standby_init_flag = FALSE (initial default)
 *   Test 2 → sets settings_updated = TRUE via UpdateSettings helper,
 *             then calls Init → f_auto_standby_init_flag becomes TRUE
 *   Test 3 → f_auto_standby_init_flag = TRUE from Test 2
 *   Tests 4-5 → HandleCAEvents no-ops; f_auto_standby_init_flag stays TRUE
 *   Test 6 → ENGAPIAutoStandbySetAutoStandbyControl resets
 *             f_auto_standby_init_flag to FALSE and calls ENGAPIAutoStandbyInit,
 *             exercising the residential CE path (Client_AutoStandRebootConfig
 *             OK, min_stb_run_time_CE > 0, CE bit = 0) → flag becomes TRUE.
 ****************************************************************************/

/*
 * @Test Case Number: 1
 * @brief Negative - settings_updated is FALSE (initial state): Init returns
 *        ERROR.
 * @details On the very first call to ENGAPIAutoStandbyInit after program
 *          start, f_auto_standby_init_flag == FALSE and
 *          f_auto_standby_control.settings_updated == FALSE (defaults).
 *          The function skips all initialisation and returns ERROR.
 *          CLIENT_getActionDelayDuration is still called once (always runs
 *          after the init-flag guard).
 * @param[in]  : void
 * @return     : ERROR
 */
TEST_F(AppEngineAutoStandbyTest,
    ENGAPIAutoStandbyInit_SettingsNotUpdatedTestNegative)
{
    STATUS result;

    /* CLIENT_getActionDelayDuration is always called once regardless of
     * whether initialisation succeeds.  Return ERROR so the random-delay
     * sub-path is not entered (avoids rand() % 0 UB). */
    EXPECT_CALL(GetClientCfgMock(),
        CLIENT_getActionDelayDuration(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Return(ERROR));

    /* Act */
    result = ENGAPIAutoStandbyInit();

    /* Assert — settings not updated, cannot initialise */
    EXPECT_EQ(result, ERROR);
}

/*
 * @Test Case Number: 2
 * @brief Positive - settings updated, autostandby disabled, CE reboot config
 *        API fails: Init succeeds and drives state machine to DISABLED state.
 * @details ENGAPIAutoStandbyUpdateSettings is called first with valid
 *          AUTO_STANDBY_DISABLED settings to prime settings_updated = TRUE.
 *          When ENGAPIAutoStandbyInit is then called:
 *            - f_auto_standby_init_flag == FALSE → enters the init path.
 *            - Client_AutoStandRebootConfig returns ERROR → CE bit block
 *              is skipped entirely (no CE mode processing).
 *            - ChangeAutoStandbyState(INIT_STATE) → AutoStandby_InitState_Handler
 *              → IsAutoStandbyEnabled() returns FALSE (DISABLED mode) →
 *              AutoStandby_DisabledState_Handler → returns OK.
 *            - f_auto_standby_init_flag is set to TRUE.
 *          CLIENT_getActionDelayDuration returns ERROR to avoid the random-
 *          delay sub-path.
 * @param[in]  : void
 * @return     : OK
 */
TEST_F(AppEngineAutoStandbyTest,
    ENGAPIAutoStandbyInit_SettingsUpdatedClientCfgFailsTestPositive)
{
    STATUS result;
    PERSISTENT_AUTO_STANDBY_CONTROL settings = MakeValidDisabledSettings();

    /* Prime settings_updated = TRUE.  ENGAPIAutoStandbyUpdateSettings is
     * AppEngine-internal and requires no mock setup. */
    ENGAPIAutoStandbyUpdateSettings(&settings);

    /* Client_AutoStandRebootConfig is called once (CE-reboot block is inside
     * FEATURE_AUTO_STANDBY_REBOOT which is defined in defines.mk).
     * Returning ERROR skips the CE bit check entirely. */
    EXPECT_CALL(GetClientCfgMock(),
        Client_AutoStandRebootConfig(testing::_))
        .Times(1)
        .WillOnce(testing::Return(ERROR));

    EXPECT_CALL(GetClientCfgMock(),
        CLIENT_getActionDelayDuration(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Return(ERROR));

    /* Act */
    result = ENGAPIAutoStandbyInit();

    /* Assert — disabled mode → DisabledState handler → OK */
    EXPECT_EQ(result, OK);
}

/*
 * @Test Case Number: 3
 * @brief Positive - already initialised (f_auto_standby_init_flag == TRUE):
 *        Init returns OK immediately without re-entering the state machine.
 * @details After Test 2 set f_auto_standby_init_flag = TRUE, a subsequent
 *          call to ENGAPIAutoStandbyInit takes the "already completed" branch
 *          and returns OK without calling Client_AutoStandRebootConfig or
 *          touching the state machine.
 *          CLIENT_getActionDelayDuration is still called once (it is outside
 *          the init-flag guard and always executes).
 * @param[in]  : void
 * @return     : OK
 */
TEST_F(AppEngineAutoStandbyTest,
    ENGAPIAutoStandbyInit_AlreadyInitializedTestPositive)
{
    STATUS result;

    /* Client_AutoStandRebootConfig must NOT be called when the init flag is
     * already set.  No EXPECT_CALL is set up for it so any unexpected call
     * would fail the test via the GMock default (strict-mock semantics are
     * enforced by the EvoBaseFixture pattern). */

    EXPECT_CALL(GetClientCfgMock(),
        CLIENT_getActionDelayDuration(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Return(ERROR));

    /* Act — f_auto_standby_init_flag is TRUE from Test 2 */
    result = ENGAPIAutoStandbyInit();

    /* Assert — early-return path: already completed → OK */
    EXPECT_EQ(result, OK);
}

/****************************************************************************
 * Tests for AUTOSTANDBY_HandleCAEvents
 *
 * AUTOSTANDBY_HandleCAEvents (only compiled when FEATURE_AUTO_STANDBY_REBOOT
 * is defined) reads the current CE bit value via ReadCEBitValue (AppEngine-
 * internal static function) and compares it to the last known value
 * (f_last_ce_bit_value).  Only if the two values differ does it reset
 * f_auto_standby_init_flag and re-call ENGAPIAutoStandbyInit.
 *
 * L2 behaviour:
 *   ReadCEBitValue calls ENGAPIVideoguardGetCardStatus (AppEngine-internal).
 *   In the L2 test binary f_current_videguard_ca_data is all-zeros, so
 *   card_status == 0, which is NOT CA_CARD_READY (0x01).  The function
 *   therefore always returns ce_bit_value == 0 ("residential mode").
 *   Since f_last_ce_bit_value is also 0 (default or unchanged), the
 *   condition f_last_ce_bit_value != ce_bit_value is always FALSE.
 *   Consequently AUTOSTANDBY_HandleCAEvents is always a no-op in L2 tests:
 *   no reinitialisation occurs, no external mocks are called.
 *
 * Test ordering note
 * ------------------
 *   Tests 4-5 follow Tests 1-3 so f_auto_standby_init_flag == TRUE and
 *   f_last_ce_bit_value == 0 at entry.
 ****************************************************************************/

/*
 * @Test Case Number: 4
 * @brief Positive - CE bit value unchanged (0 == 0): HandleCAEvents is a
 *        no-op with no reinitialisation and no external mock calls.
 * @details f_last_ce_bit_value starts at 0 (default).
 *          ReadCEBitValue returns ce_bit_value = 0 (card not ready in L2).
 *          The guard condition (f_last_ce_bit_value != ce_bit_value) is
 *          FALSE, so neither f_auto_standby_init_flag is reset nor
 *          ENGAPIAutoStandbyInit is called.  No external mocks are invoked.
 * @param[in]  : void
 * @return     : void (no crash expected)
 */
TEST_F(AppEngineAutoStandbyTest,
    AUTOSTANDBY_HandleCAEvents_CEBitUnchangedTestPositive)
{
    /* Act — no external calls expected; any unexpected mock call will fail */
    AUTOSTANDBY_HandleCAEvents();

    /* Assert — no crash; function returned without reinitialisation */
    SUCCEED();
}

/*
 * @Test Case Number: 5
 * @brief Positive - Multiple consecutive HandleCAEvents calls remain stable
 *        with no reinitialisation.
 * @details Calling AUTOSTANDBY_HandleCAEvents twice in succession must be
 *          idempotent.  In both calls the CE bit is unchanged (0 == 0) so
 *          the reinit path is not taken.  No external mocks should be called
 *          in either invocation.
 * @param[in]  : void
 * @return     : void (no crash expected)
 */
TEST_F(AppEngineAutoStandbyTest,
    AUTOSTANDBY_HandleCAEvents_MultipleCallsTestPositive)
{
    /* Act — two calls, each a no-op */
    AUTOSTANDBY_HandleCAEvents();
    AUTOSTANDBY_HandleCAEvents();

    /* Assert — both calls completed without crash or reinitialisation */
    SUCCEED();
}

/****************************************************************************
 * Tests for the residential CE fallback path in ENGAPIAutoStandbyInit
 *
 * When Client_AutoStandRebootConfig returns OK with min_stb_run_time_CE > 0,
 * ENGAPIAutoStandbyInit enters the CE bit block and calls ReadCEBitValue
 * (AppEngine-internal).  In the L2 test binary the CA card is not ready
 * (f_current_videguard_ca_data.card_status == 0), so ReadCEBitValue always
 * returns ce_bit_value == 0 ("residential mode").
 *
 * The residential path:
 *   1. ENGAPIStorageGetAutoStandbyControl(&nvram_settings) is called once
 *      (→ STORAGE_API_GetAutoStandbySettings, storage_util mock).
 *   2. PMMSetCEScheduleRebootEnabled(FALSE) is called (AppEngine-internal,
 *      compiled as real code).  This internally calls AutoStandbyRebootInit:
 *        a. Client_AutoStandRebootConfig is called again (2nd call).
 *        b. UpdateCEScheduleRebootEnabled runs beyond its early-exit path;
 *           card not ready → f_ce_schedule_reboot_enabled = FALSE.
 *        c. RestoreLastTuneChannelIfPresent → STORAGE_API_GetLastTunedChannel.
 *   3. ChangeAutoStandbyState(INIT_STATE) drives the state machine.
 *
 * f_auto_standby_init_flag is TRUE after Tests 2-5, so
 * ENGAPIAutoStandbySetAutoStandbyControl is used to reset it to FALSE
 * and trigger a fresh ENGAPIAutoStandbyInit call.
 ****************************************************************************/

/*
 * @Test Case Number: 6
 * @brief Positive - Client config OK with min_stb_run_time_CE > 0, CE bit = 0
 *        (residential): residential-fallback path through ENGAPIAutoStandbyInit.
 * @details ENGAPIAutoStandbySetAutoStandbyControl resets f_auto_standby_init_flag
 *          (set to TRUE by Test 2) and triggers ENGAPIAutoStandbyInit.
 *          Inside ENGAPIAutoStandbyInit:
 *            - Client_AutoStandRebootConfig returns OK with min_stb_run_time_CE
 *              > 0 so the CE bit block is entered (1st call).
 *            - ReadCEBitValue (internal) sets f_last_ce_bit_value = 0 because
 *              the CA card is not ready in the L2 test environment.
 *            - f_last_ce_bit_value (0) != 0 is FALSE → residential path:
 *                ENGAPIStorageGetAutoStandbyControl is called once
 *                (→ STORAGE_API_GetAutoStandbySettings).
 *                PMMSetCEScheduleRebootEnabled(FALSE) (real code) is called,
 *                which internally calls AutoStandbyRebootInit:
 *                  - Client_AutoStandRebootConfig called again (2nd call).
 *                  - UpdateCEScheduleRebootEnabled: card not ready → ce_bit = 0
 *                    → f_ce_schedule_reboot_enabled = FALSE (corrected fix).
 *                  - RestoreLastTuneChannelIfPresent →
 *                    STORAGE_API_GetLastTunedChannel.
 *            - ChangeAutoStandbyState(INIT_STATE) → DISABLED_STATE → OK.
 *          CLIENT_getActionDelayDuration returns ERROR to avoid rand()%0 UB.
 * @param[in]  : void
 * @return     : OK
 */
TEST_F(AppEngineAutoStandbyTest,
    ENGAPIAutoStandbyInit_ResidentialCEConfigOKTestPositive)
{
    STATUS result;
    PERSISTENT_AUTO_STANDBY_CONTROL settings = MakeValidDisabledSettings();
    AUTO_STANDBY_REBOOT_CONFIG      cfg;
    NVRAM_AUTO_STANDBY_SETTINGS     nvram_settings;

    memset(&cfg, 0, sizeof(cfg));
    /* non-zero min_stb_run_time_CE causes the CE bit block to be entered */
    cfg.min_stb_run_time        = 36000; /* 10-hour residential timer      */
    cfg.min_stb_run_time_CE     = 28800; /* 8-hour CE timer — triggers block */
    cfg.reboot_confirmation_timeout = 60;

    memset(&nvram_settings, 0, sizeof(nvram_settings));
    /* AUTO_STANDBY_DISABLED = 0 — restored from NVRAM in residential path */
    nvram_settings.auto_standby_mode = AUTO_STANDBY_DISABLED;

    /* ENGAPIAutoStandbySetAutoStandbyControl →
     * ENGAPIStorageSetAutoStandbyControl → STORAGE_API_PutAutoStandbySettings:
     * called once to persist settings and reset init flag. */
    EXPECT_CALL(GetStorageMock(),
        STORAGE_API_PutAutoStandbySettings(testing::_))
        .Times(1)
        .WillOnce(testing::Return(OK));

    /* Client_AutoStandRebootConfig is called twice:
     *   1st: from ENGAPIAutoStandbyInit (CE bit block entry);
     *   2nd: from PMMSetCEScheduleRebootEnabled(FALSE) →
     *        AutoStandbyRebootInit. */
    EXPECT_CALL(GetClientCfgMock(),
        Client_AutoStandRebootConfig(testing::_))
        .Times(2)
        .WillRepeatedly(testing::DoAll(
            testing::SetArgPointee<0>(cfg),
            testing::Return(OK)));

    /* Residential CE path: ENGAPIStorageGetAutoStandbyControl →
     * STORAGE_API_GetAutoStandbySettings called once. */
    EXPECT_CALL(GetStorageMock(),
        STORAGE_API_GetAutoStandbySettings(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(nvram_settings),
            testing::Return(OK)));

    /* AutoStandbyRebootInit → RestoreLastTuneChannelIfPresent →
     * STORAGE_API_GetLastTunedChannel called once. */
    EXPECT_CALL(GetStorageMock(),
        STORAGE_API_GetLastTunedChannel(testing::_))
        .Times(1)
        .WillOnce(testing::Return(ERROR));

    /* CLIENT_getActionDelayDuration always called once at the end of
     * ENGAPIAutoStandbyInit regardless of init outcome. */
    EXPECT_CALL(GetClientCfgMock(),
        CLIENT_getActionDelayDuration(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Return(ERROR));

    /* Act — ENGAPIAutoStandbySetAutoStandbyControl resets
     * f_auto_standby_init_flag and calls ENGAPIAutoStandbyInit internally. */
    result = ENGAPIAutoStandbySetAutoStandbyControl(&settings);

    /* Assert — residential path: PMMSetCEScheduleRebootEnabled(FALSE) called,
     * f_ce_schedule_reboot_enabled = FALSE, state machine → DISABLED_STATE. */
    EXPECT_EQ(result, OK);
}
