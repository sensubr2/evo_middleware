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
 * @Created date - 01-07-2025
 *
 * @brief This file contains the L1 Unit Test cases for ENGAPIAutoStandbyInit()
 *        and AUTOSTANDBY_HandleCAEvents() in AppEngine/code/autostandby.c.
 *
 *        Functions under test:
 *          - ENGAPIAutoStandbyInit        (TC1–TC8)
 *          - AUTOSTANDBY_HandleCAEvents   (TC9–TC12)
 *
 * @note FEATURE_AUTO_STANDBY_REBOOT must be defined (see CMakeLists.txt)
 *       to exercise the CE bit paths in both functions.
 */

#include "autostandbyMock.h"
#include "pmmMock.h"

/* -------------------------------------------------------------------------
 * Test constants
 * ------------------------------------------------------------------------- */

/** Valid auto standby operating window: 22:00 to 06:00 */
static constexpr USHORT TEST_AS_START_HOUR      = 22U;
static constexpr USHORT TEST_AS_END_HOUR        = 6U;

/** Inactive period: 30 minutes, warning period: 5 minutes */
static constexpr USHORT TEST_AS_INACTIVE_MINS   = 30U;
static constexpr USHORT TEST_AS_WARNING_MINS    = 5U;

/** CE minimum run time that activates the CE block in ENGAPIAutoStandbyInit */
static constexpr ULONG  TEST_CE_MIN_RUN_TIME    = 100U;

/** Non-zero CE bit value indicating a commercial (CE) box */
static constexpr UBYTE  CE_BIT_COMMERCIAL       = 1U;

/** CE bit value of zero indicating a residential box */
static constexpr UBYTE  CE_BIT_RESIDENTIAL      = 0U;

extern "C" {
    extern void ENGAPIAutoStandbyResetForTest(void);
}
/* -------------------------------------------------------------------------
 * Aggregated mock fixture
 * ------------------------------------------------------------------------- */

namespace {

/**
 * @brief Aggregated mock class that inherits from all mocks needed by
 *        autostandby.c so that all singleton instances are satisfied.
 */
class AppEngineAutostandbyMocks
    : public ::testing::NiceMock<AppEngine_autostandbyMock>,
      public ::testing::NiceMock<AppEngine_periodicRebootMock>,
      public ::testing::NiceMock<AppEngine_commercialiconMock>,
    public ::testing::NiceMock<AppEngine_csprofileMock>,
    public ::testing::NiceMock<AppEngine_pmmMock>
{
public:
    AppEngineAutostandbyMocks() {}
    ~AppEngineAutostandbyMocks() {}
};

/* -------------------------------------------------------------------------
 * Test fixture
 * ------------------------------------------------------------------------- */

class AppEngineAutostandbyTest : public EvoBaseFixture<AppEngineAutostandbyMocks>
{
public:
    void SetUp() override
    {
        /* Reset all autostandby C-level statics so tests are fully isolated. */
        ENGAPIAutoStandbyResetForTest();

        /* Real PMMSetCEScheduleRebootEnabled() can call into pmm.c and invoke
         * RestoreLastTuneChannelIfPresent(). Keep the default path side-effect
         * free for autostandby-focused tests. */
        ON_CALL(GetInstance<AppEngine_pmmMock>(),
            STORAGE_API_GetLastTunedChannel(testing::_))
            .WillByDefault(testing::Return(ERROR));

        /* APPBASE_IsValidTime must return TRUE so ENGAPIAutoStandbyValidateSettings
         * accepts the provided operating-period hours. */
        ON_CALL(GetInstance<AppEngine_autostandbyMock>(),
            APPBASE_IsValidTime(testing::_))
            .WillByDefault(testing::Return((BOOLEAN)TRUE));

        /* Use an Invoke lambda so each hour value is converted correctly —
         * a constant 3600 would make start==end and cause validation failure. */
        ON_CALL(GetInstance<AppEngine_periodicRebootMock>(),
            APPBASE_ConvertHoursToSeconds(testing::_))
            .WillByDefault(testing::Invoke([](USHORT hours) -> ULONG {
                return (ULONG)(hours * 3600U);
            }));

        PERSISTENT_AUTO_STANDBY_CONTROL settings;
        memset(&settings, 0, sizeof(settings));
        settings.autoStandbyMode     = AUTO_STANDBY_ENABLED;
        settings.operatingStartTime  = TEST_AS_START_HOUR;
        settings.operatingEndTime    = TEST_AS_END_HOUR;
        settings.inactivePeriod      = TEST_AS_INACTIVE_MINS;
        settings.warningPeriod       = TEST_AS_WARNING_MINS;

        STATUS update_result = ENGAPIAutoStandbyUpdateSettings(&settings);
        (void)update_result; /* settings_updated=TRUE on success */
    }

    void TearDown() override
    {
        /* Deregister handlers so no stale callbacks remain */
        ENGAPIAutoStandbyRegisterAutoStandbyHandler(NULL);
        ENGAPIAutoStandbyRegisterTMSAutoStandbyHandler(NULL);
    }
};

} /* namespace */

/* =========================================================================
 * ENGAPIAutoStandbyInit — Test cases TC1–TC8
 * ========================================================================= */

/**
 * @Test Case Number: 1
 * @brief: ENGAPIAutoStandbyInit returns OK immediately when already initialised
 * @details: After the first successful call (which sets f_auto_standby_init_flag=TRUE),
 *           a second call must return OK without invoking any external API.
 * @param[in]  : None
 * @return     : None
 */
TEST_F(AppEngineAutostandbyTest,
    AutoStandbyInit_AlreadyInitialized_ReturnsOKImmediatelyTestPositive)
{
    /* Allow the first init to proceed — CE config returns ERROR so CE block
     * is skipped; state machine transitions happen via periodicReboot mocks. */
    EXPECT_CALL(GetInstance<AppEngine_autostandbyMock>(),
        Client_AutoStandRebootConfig(testing::_))
        .Times(1)
        .WillOnce(testing::Return(ERROR));

    EXPECT_CALL(GetInstance<AppEngine_autostandbyMock>(),
        CLIENT_getActionDelayDuration(testing::_, testing::_))
        .Times(2)
        .WillOnce(testing::Return(ERROR))
        .WillOnce(testing::Return(ERROR));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPISystemGetSTBOpertingMode(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(NORMAL_MODE),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        APPBASE_IsBoxWithinOperatingPeriod(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Return((BOOLEAN)FALSE));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        TIMEUTIL_ClearTimer(testing::_))
        .Times(0);

    EXPECT_CALL(GetInstance<AppEngine_autostandbyMock>(),
        CLIENT_GetSoftwareDownloadStandbyWaitTime())
        .Times(1)
        .WillOnce(testing::Return(60U));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        APISetCoreConfigParam(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Return(OK));

    /* First init must succeed */
    STATUS first_result = ENGAPIAutoStandbyInit();
    EXPECT_EQ(OK, first_result);

    /* On the second call, only the already-initialised guard should fire —
     * no new external calls should be made beyond NiceMock defaults. */
    STATUS second_result = ENGAPIAutoStandbyInit();
    EXPECT_EQ(OK, second_result);
}

/**
 * @Test Case Number: 2
 * @brief: ENGAPIAutoStandbyInit returns ERROR when settings have not been updated
 * @details: If ENGAPIAutoStandbyUpdateSettings was never called (settings_updated=FALSE),
 *           ENGAPIAutoStandbyInit returns ERROR early (CE block skipped). Note that
 *           CLIENT_getActionDelayDuration is still invoked unconditionally at the
 *           end of the function regardless of the settings_updated guard.
 * @param[in]  : None
 * @return     : None
 */
TEST_F(AppEngineAutostandbyTest,
    AutoStandbyInit_SettingsNotUpdated_ReturnsErrorTestNegative)
{
    /* Reset all module state so settings_updated=FALSE (undoing SetUp's
     * UpdateSettings call). This simulates the module never having been
     * configured. */
    ENGAPIAutoStandbyResetForTest();

    /* CE block and state machine never entered — settings_updated=FALSE
     * guard short-circuits before the FEATURE_AUTO_STANDBY_REBOOT section. */
    EXPECT_CALL(GetInstance<AppEngine_autostandbyMock>(),
        Client_AutoStandRebootConfig(testing::_))
        .Times(0);

    /* CLIENT_getActionDelayDuration is called unconditionally at the end of
     * ENGAPIAutoStandbyInit regardless of the settings_updated guard. */
    EXPECT_CALL(GetInstance<AppEngine_autostandbyMock>(),
        CLIENT_getActionDelayDuration(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Return(ERROR));

    STATUS result = ENGAPIAutoStandbyInit();
    EXPECT_EQ(ERROR, result);
}

/**
 * @Test Case Number: 3
 * @brief: ENGAPIAutoStandbyInit skips CE block when Client_AutoStandRebootConfig fails
 * @details: When Client_AutoStandRebootConfig returns ERROR, the entire CE bit block
 *           is skipped and auto standby still proceeds to ChangeAutoStandbyState.
 *           ENGAPIVideoguardGetCardStatus must NOT be called.
 * @param[in]  : None
 * @return     : None
 */
TEST_F(AppEngineAutostandbyTest,
    AutoStandbyInit_CEConfigFails_ProceedsToInitStateTestNegative)
{
    EXPECT_CALL(GetInstance<AppEngine_autostandbyMock>(),
        Client_AutoStandRebootConfig(testing::_))
        .Times(1)
        .WillOnce(testing::Return(ERROR));

    /* CE bit read must not occur */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        ENGAPIVideoguardGetCardStatus(testing::_))
        .Times(0);

    EXPECT_CALL(GetInstance<AppEngine_autostandbyMock>(),
        CLIENT_getActionDelayDuration(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Return(ERROR));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPISystemGetSTBOpertingMode(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(NORMAL_MODE),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        APPBASE_IsBoxWithinOperatingPeriod(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Return((BOOLEAN)FALSE));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        TIMEUTIL_ClearTimer(testing::_))
        .Times(0);

    EXPECT_CALL(GetInstance<AppEngine_autostandbyMock>(),
        CLIENT_GetSoftwareDownloadStandbyWaitTime())
        .Times(1)
        .WillOnce(testing::Return(60U));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        APISetCoreConfigParam(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Return(OK));

    STATUS result = ENGAPIAutoStandbyInit();
    EXPECT_EQ(OK, result);
}

/**
 * @Test Case Number: 4
 * @brief: ENGAPIAutoStandbyInit skips CE block when min_stb_run_time_CE is zero
 * @details: Even if Client_AutoStandRebootConfig succeeds, when min_stb_run_time_CE==0
 *           the CE bit block is not entered. ENGAPIVideoguardGetCardStatus must not
 *           be called.
 * @param[in]  : None
 * @return     : None
 */
TEST_F(AppEngineAutostandbyTest,
    AutoStandbyInit_CERunTimeZero_CEBlockSkippedTestNegative)
{
    AUTO_STANDBY_REBOOT_CONFIG config;
    memset(&config, 0, sizeof(config));
    config.min_stb_run_time_CE = 0U; /* CE block guard */

    EXPECT_CALL(GetInstance<AppEngine_autostandbyMock>(),
        Client_AutoStandRebootConfig(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(config),
            testing::Return(OK)));

    /* With min_stb_run_time_CE==0 the CE bit must never be read */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        ENGAPIVideoguardGetCardStatus(testing::_))
        .Times(0);

    EXPECT_CALL(GetInstance<AppEngine_autostandbyMock>(),
        CLIENT_getActionDelayDuration(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Return(ERROR));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPISystemGetSTBOpertingMode(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(NORMAL_MODE),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        APPBASE_IsBoxWithinOperatingPeriod(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Return((BOOLEAN)FALSE));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        TIMEUTIL_ClearTimer(testing::_))
        .Times(0);

    EXPECT_CALL(GetInstance<AppEngine_autostandbyMock>(),
        CLIENT_GetSoftwareDownloadStandbyWaitTime())
        .Times(1)
        .WillOnce(testing::Return(60U));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        APISetCoreConfigParam(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Return(OK));

    STATUS result = ENGAPIAutoStandbyInit();
    EXPECT_EQ(OK, result);
}

/**
 * @Test Case Number: 5
 * @brief: ENGAPIAutoStandbyInit applies residential CE mode when card is not ready
 * @details: When GetCardStatus returns ERROR (card not ready), ReadCEBitValue sets
 *           f_last_ce_bit_value to 0. The residential path runs unconditionally:
 *           ENGAPIStorageGetAutoStandbyControl is called to restore NVRAM mode and
 *           PMMSetCEScheduleRebootEnabled(FALSE) is called.
 *           PMMSetCEScheduleRebootEnabled triggers AutoStandbyRebootInit which calls
 *           Client_AutoStandRebootConfig a second time (returns ERROR → early exit).
 * @param[in]  : None
 * @return     : None
 */
TEST_F(AppEngineAutostandbyTest,
    AutoStandbyInit_CEBitUnchanged_NoModeChangeTestNegative)
{
    AUTO_STANDBY_REBOOT_CONFIG config;
    memset(&config, 0, sizeof(config));
    config.min_stb_run_time_CE = TEST_CE_MIN_RUN_TIME;

    /* Client_AutoStandRebootConfig is called twice:
     *   1st: inside ENGAPIAutoStandbyInit (CE block check)
     *   2nd: inside AutoStandbyRebootInit (triggered by PMMSetCEScheduleRebootEnabled(FALSE));
     *        returns ERROR so AutoStandbyRebootInit exits early */
    EXPECT_CALL(GetInstance<AppEngine_autostandbyMock>(),
        Client_AutoStandRebootConfig(testing::_))
        .Times(2)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(config),
            testing::Return(OK)))
        .WillOnce(testing::Return(ERROR));

    /* Card not ready → GetCardStatus returns ERROR → f_last_ce_bit_value = 0
     * → residential path runs unconditionally (no UpdateCEScheduleRebootEnabled
     * since 2nd Client_AutoStandRebootConfig returns ERROR) */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        ENGAPIVideoguardGetCardStatus(testing::_))
        .Times(1)
        .WillOnce(testing::Return(ERROR));

    /* Residential path: NVRAM mode restored to ENABLED so IsAutoStandbyEnabled()
     * returns TRUE and the state-machine reaches ENGAPISystemGetSTBOpertingMode */
    PERSISTENT_AUTO_STANDBY_CONTROL nvram_ce_settings;
    memset(&nvram_ce_settings, 0, sizeof(nvram_ce_settings));
    nvram_ce_settings.autoStandbyMode = AUTO_STANDBY_ENABLED;
    EXPECT_CALL(GetInstance<AppEngine_autostandbyMock>(),
        ENGAPIStorageGetAutoStandbyControl(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(nvram_ce_settings),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_autostandbyMock>(),
        CLIENT_getActionDelayDuration(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Return(ERROR));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPISystemGetSTBOpertingMode(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(NORMAL_MODE),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        APPBASE_IsBoxWithinOperatingPeriod(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Return((BOOLEAN)FALSE));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        TIMEUTIL_ClearTimer(testing::_))
        .Times(0);

    EXPECT_CALL(GetInstance<AppEngine_autostandbyMock>(),
        CLIENT_GetSoftwareDownloadStandbyWaitTime())
        .Times(1)
        .WillOnce(testing::Return(60U));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        APISetCoreConfigParam(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Return(OK));

    STATUS result = ENGAPIAutoStandbyInit();
    EXPECT_EQ(OK, result);
}

/**
 * @Test Case Number: 6
 * @brief: Commercial box with AUTO_STANDBY_ENABLED — autostandby disabled, CE reboot disabled
 * @details: When CE bit changes to non-zero (commercial) and auto_standby_mode is
 *           AUTO_STANDBY_ENABLED, the mode is overridden to AUTO_STANDBY_DISABLED
 *           and PMMSetCEScheduleRebootEnabled(FALSE) is called.
 * @param[in]  : None
 * @return     : None
 */
TEST_F(AppEngineAutostandbyTest,
    AutoStandbyInit_CommercialBox_AutoStandbyEnabled_CERebootDisabledTestPositive)
{
    AUTO_STANDBY_REBOOT_CONFIG config;
    memset(&config, 0, sizeof(config));
    config.min_stb_run_time_CE = TEST_CE_MIN_RUN_TIME;

    /* Client_AutoStandRebootConfig is called twice:
     *   1st: inside ENGAPIAutoStandbyInit (CE block check)
     *   2nd: inside AutoStandbyRebootInit (triggered by PMMSetCEScheduleRebootEnabled(FALSE));
     *        returns ERROR so AutoStandbyRebootInit exits early */
    EXPECT_CALL(GetInstance<AppEngine_autostandbyMock>(),
        Client_AutoStandRebootConfig(testing::_))
        .Times(2)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(config),
            testing::Return(OK)))
        .WillOnce(testing::Return(ERROR));

    /* Card ready, CE bit = 1 → commercial box */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        ENGAPIVideoguardGetCardStatus(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(1U), /* card inserted & ready */
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        ENGAPIVideoguardReadCaPersonalProperty(CA_PERSONAL_PROPERTY_IS_COMMERICAL, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<1>(CE_BIT_COMMERCIAL),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_autostandbyMock>(),
        CLIENT_getActionDelayDuration(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Return(ERROR));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPISystemGetSTBOpertingMode(testing::_))
        .Times(0);

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        APPBASE_IsBoxWithinOperatingPeriod(testing::_, testing::_))
        .Times(0);

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        TIMEUTIL_ClearTimer(testing::_))
        .Times(0);

    EXPECT_CALL(GetInstance<AppEngine_autostandbyMock>(),
        CLIENT_GetSoftwareDownloadStandbyWaitTime())
        .Times(1)
        .WillOnce(testing::Return(60U));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        APISetCoreConfigParam(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Return(OK));

    STATUS result = ENGAPIAutoStandbyInit();
    EXPECT_EQ(OK, result);
}

/**
 * @Test Case Number: 7
 * @brief: Commercial box with AUTO_STANDBY_DISABLED — CE schedule reboot enabled
 * @details: When CE bit changes to non-zero (commercial) and auto_standby_mode is
 *           AUTO_STANDBY_DISABLED, PMMSetCEScheduleRebootEnabled(TRUE) is called.
 *           The mode is not changed.
 * @param[in]  : None
 * @return     : None
 */
TEST_F(AppEngineAutostandbyTest,
    AutoStandbyInit_CommercialBox_AutoStandbyDisabled_CERebootEnabledTestPositive)
{
    /* Update settings to DISABLED before calling init */
    PERSISTENT_AUTO_STANDBY_CONTROL settings;
    memset(&settings, 0, sizeof(settings));
    settings.autoStandbyMode     = AUTO_STANDBY_DISABLED;
    settings.operatingStartTime  = TEST_AS_START_HOUR;
    settings.operatingEndTime    = TEST_AS_END_HOUR;
    settings.inactivePeriod      = TEST_AS_INACTIVE_MINS;
    settings.warningPeriod       = TEST_AS_WARNING_MINS;

    /* No need to re-set APPBASE_ConvertHoursToSeconds here — SetUp's Invoke
     * lambda is still active and correctly converts hours to seconds. */
    ENGAPIAutoStandbyUpdateSettings(&settings);

    AUTO_STANDBY_REBOOT_CONFIG config;
    memset(&config, 0, sizeof(config));
    config.min_stb_run_time_CE = TEST_CE_MIN_RUN_TIME;

    /* Client_AutoStandRebootConfig is called twice:
     *   1st: inside ENGAPIAutoStandbyInit (CE block check)
     *   2nd: inside AutoStandbyRebootInit (triggered by PMMSetCEScheduleRebootEnabled(TRUE)) */
    EXPECT_CALL(GetInstance<AppEngine_autostandbyMock>(),
        Client_AutoStandRebootConfig(testing::_))
        .Times(2)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(config),
            testing::Return(OK)))
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(config),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        ENGAPIVideoguardGetCardStatus(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(1U),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        ENGAPIVideoguardReadCaPersonalProperty(CA_PERSONAL_PROPERTY_IS_COMMERICAL, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<1>(CE_BIT_COMMERCIAL),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_autostandbyMock>(),
        CLIENT_getActionDelayDuration(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Return(ERROR));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPISystemGetSTBOpertingMode(testing::_))
        .Times(0);

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        APPBASE_IsBoxWithinOperatingPeriod(testing::_, testing::_))
        .Times(0);

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        TIMEUTIL_ClearTimer(testing::_))
        .Times(0);

    EXPECT_CALL(GetInstance<AppEngine_autostandbyMock>(),
        CLIENT_GetSoftwareDownloadStandbyWaitTime())
        .Times(1)
        .WillOnce(testing::Return(60U));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        APISetCoreConfigParam(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Return(OK));

    STATUS result = ENGAPIAutoStandbyInit();
    EXPECT_EQ(OK, result);
}

/**
 * @Test Case Number: 8
 * @brief: Residential box — NVRAM settings restored, CE schedule reboot disabled
 * @details: When CE bit transitions to 0 (residential), ENGAPIStorageGetAutoStandbyControl
 *           is called to restore NVRAM auto standby mode, and PMMSetCEScheduleRebootEnabled(FALSE)
 *           is called. This test primes f_last_ce_bit_value to 1 first (via a prior init)
 *           then changes CE bit back to 0.
 * @param[in]  : None
 * @return     : None
 */
TEST_F(AppEngineAutostandbyTest,
    AutoStandbyInit_ResidentialBox_NVRAMRestored_CERebootDisabledTestPositive)
{
    /* --- Phase 1: Prime f_last_ce_bit_value to CE_BIT_COMMERCIAL (1) --- */
    AUTO_STANDBY_REBOOT_CONFIG config;
    memset(&config, 0, sizeof(config));
    config.min_stb_run_time_CE = TEST_CE_MIN_RUN_TIME;

    /* Client_AutoStandRebootConfig is called four times:
     *   1st: inside ENGAPIAutoStandbyInit Phase 1 (CE block check)
     *   2nd: inside AutoStandbyRebootInit (triggered by PMMSetCEScheduleRebootEnabled(FALSE) in Phase 1)
     *        — f_ce_schedule_reboot_enabled changes to FALSE, UpdateCEScheduleRebootEnabled runs
     *   3rd: inside ENGAPIAutoStandbyInit Phase 2 (residential CE block check)
     *   4th: inside AutoStandbyRebootInit (triggered by PMMSetCEScheduleRebootEnabled(FALSE) in Phase 2);
     *        returns ERROR so AutoStandbyRebootInit exits early */
    EXPECT_CALL(GetInstance<AppEngine_autostandbyMock>(),
        Client_AutoStandRebootConfig(testing::_))
        .Times(4)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(config),
            testing::Return(OK)))
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(config),
            testing::Return(OK)))
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(config),
            testing::Return(OK)))
        .WillOnce(testing::Return(ERROR));

    /* ENGAPIVideoguardGetCardStatus is called 4 times:
     *   1st: ReadCEBitValue in ENGAPIAutoStandbyInit (Phase 1)
     *   2nd: UpdateCEScheduleRebootEnabled in AutoStandbyRebootInit (Phase 1)
     *   3rd: ReadCEBitValue in AUTOSTANDBY_HandleCAEvents
     *   4th: ReadCEBitValue in ENGAPIAutoStandbyInit (Phase 2, residential) */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        ENGAPIVideoguardGetCardStatus(testing::_))
        .Times(4)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(1U),
            testing::Return(OK)))
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(1U),
            testing::Return(OK)))
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(1U),
            testing::Return(OK)))
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(1U),
            testing::Return(OK)));          /* all calls: card ready */

    /* ENGAPIVideoguardReadCaPersonalProperty is called 4 times:
     *   1st (Phase-1 Init ReadCEBitValue): COMMERCIAL — triggers the CE->residential path in Phase 1
     *   2nd (UpdateCEScheduleRebootEnabled in Phase-1 AutoStandbyRebootInit): RESIDENTIAL
     *        — pmm.c's independent CE bit re-check; returning RESIDENTIAL keeps
     *        f_ce_schedule_reboot_enabled=FALSE (no further recursive trigger)
     *   3rd (HandleCAEvents ReadCEBitValue): RESIDENTIAL — detects CE bit change 1→0
     *   4th (Phase-2 Init ReadCEBitValue): RESIDENTIAL — confirms residential transition */
    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        ENGAPIVideoguardReadCaPersonalProperty(CA_PERSONAL_PROPERTY_IS_COMMERICAL, testing::_))
        .Times(4)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<1>(CE_BIT_COMMERCIAL), /* 1st (Phase-1 Init): commercial */
            testing::Return(OK)))
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<1>(CE_BIT_RESIDENTIAL), /* 2nd (Phase-1 UpdateCEScheduleRebootEnabled): residential */
            testing::Return(OK)))
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<1>(CE_BIT_RESIDENTIAL), /* 3rd (Phase-2 HandleCAEvents outer): residential */
            testing::Return(OK)))
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<1>(CE_BIT_RESIDENTIAL), /* 4th (Phase-2 Init inner): residential */
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_autostandbyMock>(),
        CLIENT_getActionDelayDuration(testing::_, testing::_))
        .Times(2)
        .WillOnce(testing::Return(ERROR))
        .WillOnce(testing::Return(ERROR));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPISystemGetSTBOpertingMode(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(NORMAL_MODE),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        APPBASE_IsBoxWithinOperatingPeriod(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Return((BOOLEAN)FALSE));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        TIMEUTIL_ClearTimer(testing::_))
        .Times(0);

    EXPECT_CALL(GetInstance<AppEngine_autostandbyMock>(),
        CLIENT_GetSoftwareDownloadStandbyWaitTime())
        .Times(2)
        .WillOnce(testing::Return(60U))
        .WillOnce(testing::Return(60U));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        APISetCoreConfigParam(testing::_, testing::_))
        .Times(2)
        .WillOnce(testing::Return(OK))
        .WillOnce(testing::Return(OK));

    /* First init — commercial — sets f_last_ce_bit_value = 1 */
    STATUS first = ENGAPIAutoStandbyInit();
    EXPECT_EQ(OK, first);

    /* --- Phase 2: Re-init with CE bit = 0 (residential change) --- */

    /* Unregister auto-standby handler (does not reset init flag or trigger re-init) */
    ENGAPIAutoStandbyRegisterAutoStandbyHandler(NULL); /* triggers no re-init */

    /* NVRAM restore must be called when transitioning to residential */
    PERSISTENT_AUTO_STANDBY_CONTROL nvram_settings;
    memset(&nvram_settings, 0, sizeof(nvram_settings));
    nvram_settings.autoStandbyMode = AUTO_STANDBY_ENABLED;

    EXPECT_CALL(GetInstance<AppEngine_autostandbyMock>(),
        ENGAPIStorageGetAutoStandbyControl(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(nvram_settings),
            testing::Return(OK)));

    /* AUTOSTANDBY_HandleCAEvents will reset f_auto_standby_init_flag and
     * call ENGAPIAutoStandbyInit internally when CE bit changes */
    AUTOSTANDBY_HandleCAEvents();
}

/* =========================================================================
 * AUTOSTANDBY_HandleCAEvents — Test cases TC9–TC12
 * ========================================================================= */

/**
 * @Test Case Number: 9
 * @brief: AUTOSTANDBY_HandleCAEvents: CE bit unchanged — no re-initialisation
 * @details: When ReadCEBitValue returns the same value already stored in
 *           f_last_ce_bit_value (both zero by default), ENGAPIAutoStandbyInit
 *           must not be triggered. Verifying indirectly: Client_AutoStandRebootConfig
 *           (which is the first distinctive call inside ENGAPIAutoStandbyInit)
 *           must not be invoked.
 * @param[in]  : None
 * @return     : None
 */
TEST_F(AppEngineAutostandbyTest,
    HandleCAEvents_CEBitUnchanged_NoReinitTestNegative)
{
    /* CE bit reads return 0 — matches the initial f_last_ce_bit_value of 0 */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        ENGAPIVideoguardGetCardStatus(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(1U),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        ENGAPIVideoguardReadCaPersonalProperty(CA_PERSONAL_PROPERTY_IS_COMMERICAL, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<1>(CE_BIT_RESIDENTIAL), /* same as default */
            testing::Return(OK)));

    /* ENGAPIAutoStandbyInit should NOT be called because CE bit is unchanged */
    EXPECT_CALL(GetInstance<AppEngine_autostandbyMock>(),
        Client_AutoStandRebootConfig(testing::_))
        .Times(0);

    /* ENGAPIAutoStandbyInit never called — CLIENT_getActionDelayDuration never reached */
    EXPECT_CALL(GetInstance<AppEngine_autostandbyMock>(),
        CLIENT_getActionDelayDuration(testing::_, testing::_))
        .Times(0);

    AUTOSTANDBY_HandleCAEvents();
}

/**
 * @Test Case Number: 10
 * @brief: AUTOSTANDBY_HandleCAEvents: CE bit changed residential→commercial triggers reinit
 * @details: When CE bit changes from 0 (residential) to 1 (commercial),
 *           f_auto_standby_init_flag is reset and ENGAPIAutoStandbyInit is called.
 *           Verified by observing that Client_AutoStandRebootConfig is invoked.
 * @param[in]  : None
 * @return     : None
 */
TEST_F(AppEngineAutostandbyTest,
    HandleCAEvents_CEBitChanged_ResidentialToCommercial_ReinitsAutoStandbyTestPositive)
{
    /* CE bit changes to 1 (commercial) — different from default f_last_ce_bit_value=0 */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        ENGAPIVideoguardGetCardStatus(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(1U),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        ENGAPIVideoguardReadCaPersonalProperty(CA_PERSONAL_PROPERTY_IS_COMMERICAL, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<1>(CE_BIT_COMMERCIAL),
            testing::Return(OK)));

    /* Reinit path: Client_AutoStandRebootConfig is the first CE-block call */
    EXPECT_CALL(GetInstance<AppEngine_autostandbyMock>(),
        Client_AutoStandRebootConfig(testing::_))
        .Times(1)
        .WillOnce(testing::Return(ERROR)); /* skip CE internals */

    EXPECT_CALL(GetInstance<AppEngine_autostandbyMock>(),
        CLIENT_getActionDelayDuration(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Return(ERROR));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPISystemGetSTBOpertingMode(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(NORMAL_MODE),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        APPBASE_IsBoxWithinOperatingPeriod(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Return((BOOLEAN)FALSE));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        TIMEUTIL_ClearTimer(testing::_))
        .Times(0);

    EXPECT_CALL(GetInstance<AppEngine_autostandbyMock>(),
        CLIENT_GetSoftwareDownloadStandbyWaitTime())
        .Times(1)
        .WillOnce(testing::Return(60U));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        APISetCoreConfigParam(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Return(OK));

    AUTOSTANDBY_HandleCAEvents();
}

/**
 * @Test Case Number: 11
 * @brief: AUTOSTANDBY_HandleCAEvents: CE bit changed commercial→residential triggers reinit
 * @details: After priming f_last_ce_bit_value to 1 (commercial), when CE bit changes
 *           to 0 (residential), HandleCAEvents triggers reinit and ENGAPIStorageGetAutoStandbyControl
 *           is called to restore NVRAM settings. PMMSetCEScheduleRebootEnabled(FALSE) is called.
 * @param[in]  : None
 * @return     : None
 */
TEST_F(AppEngineAutostandbyTest,
    HandleCAEvents_CEBitChanged_CommercialToResidential_ReinitsAutoStandbyTestPositive)
{
    /* Phase 1: Prime f_last_ce_bit_value=1 via the first HandleCAEvents call.
     * AUTOSTANDBY_HandleCAEvents reads the CE bit first, then calls
     * ENGAPIAutoStandbyInit which reads it a second time internally.
     * Both reads in Phase 1 must return COMMERCIAL so that
     * f_last_ce_bit_value is actually updated to 1 inside Init.
     * PMMSetCEScheduleRebootEnabled(FALSE) → AutoStandbyRebootInit →
     * UpdateCEScheduleRebootEnabled performs a 3rd CE bit read (returns RESIDENTIAL).
     *
     * CE bit read sequence:
     *  - 1st: AUTOSTANDBY_HandleCAEvents (Phase 1) → commercial (detects change 0→1)
     *  - 2nd: ENGAPIAutoStandbyInit (Phase 1, called by HandleCAEvents) → commercial
     *         (f_last_ce_bit_value updated 0→1)
     *  - 3rd: UpdateCEScheduleRebootEnabled (Phase 1, via AutoStandbyRebootInit) → residential
     *         (f_ce_schedule_reboot_enabled stays FALSE)
     *  - 4th: AUTOSTANDBY_HandleCAEvents (Phase 2) → residential (detects change 1→0)
     *  - 5th: ENGAPIAutoStandbyInit (Phase 2, re-called by HandleCAEvents) → residential
     *         (f_last_ce_bit_value updated 1→0, NVRAM auto-standby mode restored)
     */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        ENGAPIVideoguardGetCardStatus(testing::_))
        .Times(5)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(1U),
            testing::Return(OK)))
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(1U),
            testing::Return(OK)))
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(1U),
            testing::Return(OK)))
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(1U),
            testing::Return(OK)))
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(1U),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        ENGAPIVideoguardReadCaPersonalProperty(CA_PERSONAL_PROPERTY_IS_COMMERICAL, testing::_))
        .Times(5)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<1>(CE_BIT_COMMERCIAL), /* 1st: HandleCAEvents (Phase 1) reads → commercial */
            testing::Return(OK)))
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<1>(CE_BIT_COMMERCIAL), /* 2nd: ENGAPIAutoStandbyInit (Phase 1) re-reads → commercial (updates f_last_ce_bit_value to 1) */
            testing::Return(OK)))
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<1>(CE_BIT_RESIDENTIAL), /* 3rd: UpdateCEScheduleRebootEnabled (Phase 1 AutoStandbyRebootInit) → residential */
            testing::Return(OK)))
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<1>(CE_BIT_RESIDENTIAL), /* 4th: Phase 2 HandleCAEvents detects change 1→0 */
            testing::Return(OK)))
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<1>(CE_BIT_RESIDENTIAL), /* 5th: Phase 2 Init restores NVRAM */
            testing::Return(OK)));

    AUTO_STANDBY_REBOOT_CONFIG ce_reboot_config;
    memset(&ce_reboot_config, 0, sizeof(ce_reboot_config));
    ce_reboot_config.min_stb_run_time_CE = TEST_CE_MIN_RUN_TIME;

    /* Client_AutoStandRebootConfig is called four times:
     *   1st: ENGAPIAutoStandbyInit (Phase 1, called by HandleCAEvents)
     *   2nd: AutoStandbyRebootInit (Phase 1, via PMMSetCEScheduleRebootEnabled(FALSE))
     *   3rd: ENGAPIAutoStandbyInit (Phase 2, re-called by HandleCAEvents)
     *   4th: AutoStandbyRebootInit (Phase 2, via PMMSetCEScheduleRebootEnabled(FALSE));
     *        returns ERROR so AutoStandbyRebootInit exits early */
    EXPECT_CALL(GetInstance<AppEngine_autostandbyMock>(),
        Client_AutoStandRebootConfig(testing::_))
        .Times(4)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(ce_reboot_config),
            testing::Return(OK)))
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(ce_reboot_config),
            testing::Return(OK)))
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(ce_reboot_config),
            testing::Return(OK)))
        .WillOnce(testing::Return(ERROR));

    PERSISTENT_AUTO_STANDBY_CONTROL nvram_settings;
    memset(&nvram_settings, 0, sizeof(nvram_settings));
    nvram_settings.autoStandbyMode = AUTO_STANDBY_ENABLED;

    EXPECT_CALL(GetInstance<AppEngine_autostandbyMock>(),
        ENGAPIStorageGetAutoStandbyControl(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(nvram_settings),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_autostandbyMock>(),
        CLIENT_getActionDelayDuration(testing::_, testing::_))
        .Times(2)
        .WillOnce(testing::Return(ERROR))
        .WillOnce(testing::Return(ERROR));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPISystemGetSTBOpertingMode(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(NORMAL_MODE),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        APPBASE_IsBoxWithinOperatingPeriod(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Return((BOOLEAN)FALSE));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        TIMEUTIL_ClearTimer(testing::_))
        .Times(0);

    EXPECT_CALL(GetInstance<AppEngine_autostandbyMock>(),
        CLIENT_GetSoftwareDownloadStandbyWaitTime())
        .Times(2)
        .WillOnce(testing::Return(60U))
        .WillOnce(testing::Return(60U));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        APISetCoreConfigParam(testing::_, testing::_))
        .Times(2)
        .WillOnce(testing::Return(OK))
        .WillOnce(testing::Return(OK));

    /* First call: primes f_last_ce_bit_value to 1 */
    AUTOSTANDBY_HandleCAEvents();

    /* Second call: CE bit changes back to 0 — triggers reinit with residential path */
    AUTOSTANDBY_HandleCAEvents();
}

/**
 * @Test Case Number: 12
 * @brief: AUTOSTANDBY_HandleCAEvents: card not ready — CE bit defaults to 0, no reinit
 * @details: When ENGAPIVideoguardGetCardStatus returns ERROR (card not ready),
 *           ReadCEBitValue leaves ce_bit_value at 0. Since f_last_ce_bit_value is
 *           also 0 (initial), no reinit is triggered. ENGAPIAutoStandbyInit
 *           (via Client_AutoStandRebootConfig) must NOT be called.
 * @param[in]  : None
 * @return     : None
 */
TEST_F(AppEngineAutostandbyTest,
    HandleCAEvents_CardNotReady_CEBitDefaultsZero_NoReinitTestNegative)
{
    /* Card not ready: GetCardStatus returns ERROR */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        ENGAPIVideoguardGetCardStatus(testing::_))
        .Times(1)
        .WillOnce(testing::Return(ERROR));

    /* CA property must not be read when card is not ready */
    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        ENGAPIVideoguardReadCaPersonalProperty(CA_PERSONAL_PROPERTY_IS_COMMERICAL, testing::_))
        .Times(0);

    /* CE bit defaults to 0 == f_last_ce_bit_value (0), so no reinit */
    EXPECT_CALL(GetInstance<AppEngine_autostandbyMock>(),
        Client_AutoStandRebootConfig(testing::_))
        .Times(0);

    /* ENGAPIAutoStandbyInit never called — CLIENT_getActionDelayDuration never reached */
    EXPECT_CALL(GetInstance<AppEngine_autostandbyMock>(),
        CLIENT_getActionDelayDuration(testing::_, testing::_))
        .Times(0);

    AUTOSTANDBY_HandleCAEvents();
}

/**
 * @Test Case Number: 13
 * @brief: AUTOSTANDBY_HandleCAEvents: card inserted but not CA_CARD_READY — CE bit defaults to 0, no reinit
 * @details: When ENGAPIVideoguardGetCardStatus returns OK but card_status is NOT
 *           CA_CARD_READY (e.g. card present but still initialising), ReadCEBitValue
 *           skips ENGAPIVideoguardReadCaPersonalProperty and defaults ce_bit_value
 *           to 0. Since f_last_ce_bit_value is also 0, no reinit is triggered.
 *           Coverage: ReadCEBitValue else-branch when status==OK but card not ready.
 * @param[in]  : None
 * @return     : None
 */
TEST_F(AppEngineAutostandbyTest,
    HandleCAEvents_CardInsertedNotReady_CEBitDefaultsZero_NoReinitTestNegative)
{
    /* GetCardStatus returns OK but card_status=0 (not CA_CARD_READY which is 1U).
     * This exercises the ReadCEBitValue else-branch:
     *   status==OK but card_status != CA_CARD_READY → ce_bit_value stays 0. */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        ENGAPIVideoguardGetCardStatus(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(0U), /* card present but NOT CA_CARD_READY */
            testing::Return(OK)));

    /* CA property read must be skipped when card is not CA_CARD_READY */
    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        ENGAPIVideoguardReadCaPersonalProperty(CA_PERSONAL_PROPERTY_IS_COMMERICAL, testing::_))
        .Times(0);

    /* ce_bit_value defaults to 0 == f_last_ce_bit_value (0), so no reinit */
    EXPECT_CALL(GetInstance<AppEngine_autostandbyMock>(),
        Client_AutoStandRebootConfig(testing::_))
        .Times(0);

    /* ENGAPIAutoStandbyInit never called — CLIENT_getActionDelayDuration never reached */
    EXPECT_CALL(GetInstance<AppEngine_autostandbyMock>(),
        CLIENT_getActionDelayDuration(testing::_, testing::_))
        .Times(0);

    AUTOSTANDBY_HandleCAEvents();
}

/**
 * @Test Case Number: 14
 * @brief: AUTOSTANDBY_HandleCAEvents: CA property read fails — CE bit defaults to 0, no reinit
 * @details: When ENGAPIVideoguardGetCardStatus returns OK with CA_CARD_READY status
 *           but ENGAPIVideoguardReadCaPersonalProperty returns ERROR, ReadCEBitValue
 *           forces ce_bit_value back to 0. Since f_last_ce_bit_value is also 0,
 *           no reinit is triggered.
 *           Coverage: ReadCEBitValue inner-if when property read returns ERROR.
 * @param[in]  : None
 * @return     : None
 */
TEST_F(AppEngineAutostandbyTest,
    HandleCAEvents_CEPropertyReadFails_CEBitDefaultsZero_NoReinitTestNegative)
{
    /* Card is CA_CARD_READY (1U) so ENGAPIVideoguardReadCaPersonalProperty is entered */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        ENGAPIVideoguardGetCardStatus(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(1U), /* CA_CARD_READY */
            testing::Return(OK)));

    /* Property read returns ERROR → ce_bit_value forced to 0 inside ReadCEBitValue.
     * This exercises the inner error-handling path:
     *   status = ENGAPIVideoguardReadCaPersonalProperty(...) != OK → *ce_bit_value = 0 */
    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        ENGAPIVideoguardReadCaPersonalProperty(CA_PERSONAL_PROPERTY_IS_COMMERICAL, testing::_))
        .Times(1)
        .WillOnce(testing::Return(ERROR));

    /* ce_bit_value forced to 0 == f_last_ce_bit_value (0), so no reinit */
    EXPECT_CALL(GetInstance<AppEngine_autostandbyMock>(),
        Client_AutoStandRebootConfig(testing::_))
        .Times(0);

    /* ENGAPIAutoStandbyInit never called — CLIENT_getActionDelayDuration never reached */
    EXPECT_CALL(GetInstance<AppEngine_autostandbyMock>(),
        CLIENT_getActionDelayDuration(testing::_, testing::_))
        .Times(0);

    AUTOSTANDBY_HandleCAEvents();
}
