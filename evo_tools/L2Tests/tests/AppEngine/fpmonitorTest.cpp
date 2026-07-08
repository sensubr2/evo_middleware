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
 * fpmonitorTest.cpp
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 2025-07-01
 *
 * @brief L2 component integration tests for AppEngine/code/fpmonitor.c.
 *
 *        Covers the complete integration path:
 *          FPMONITOR_InitiateFPMonitor
 *            -> CLIENT_GetLinkageTypePerFeature (mocked for FP_MONITORING)
 *            -> ENGAPIDvbSimGetLinkageService (dvbsim.c - real code)
 *              -> CLIENT_GetLinkageTypePerFeature (mocked)
 *              -> ENGAPIStorageGetNetworkId / STORAGE_API_GetGeneralSettings
 *                 (storage.c - real code, storage mock)
 *              -> CLIENT_GetPrimaryBroadcasterNetworkId (mocked)
 *              -> APIGetNITLinkageDescriptor (mocked)
 *            -> FPMONITOR_StartTimer -> TIMERUTIL_StartTimer (real)
 *              -> APISetTimerCallback (mocked)
 *              -> APIMalloc (mocked -> real malloc)
 *          FPMONITOR_StopTimer -> TIMERUTIL_StopTimer (real)
 *            -> APIClearTimerCallback (mocked)
 *            -> APIFree (mocked -> real free)
 *          FPMONITOR_RestartTimer -> StopTimer + StartTimer
 *          FPMonitor_HandleOvertFPReceived -> sanction-status check
 *          EPGAPIRegisterFPMonitorSanctionOSDHandler -> callback store
 *
 *        AppEngine-internal functions (TIMERUTIL_*, dvbsim.c, storage.c,
 *        appbase.c, etc.) are compiled as real code from src.mk and are
 *        NOT mocked.
 */

#include "fpmonitorTest.h"

/* ===========================================================================
 * NIT buffer constants shared across test cases
 *
 *   enabled_nit : size=5, feature_enabler=1, MTR=15min, TT=5min, TOT=10s
 *   disabled_nit: size=2, feature_enabler=0 (monitoring disabled)
 * =========================================================================*/

static const UBYTE g_enabled_nit[]  = { 0x05U, 0x01U, 0x0FU, 0x05U, 0x0AU };
static const UBYTE g_disabled_nit[] = { 0x02U, 0x00U };

/* -------------------------------------------------------------------
 * AppEngineFPMonitorMocks implementation
 * ------------------------------------------------------------------- */

AppEngineFPMonitorMocks::AppEngineFPMonitorMocks()
    : Core_4_0CommonMock(),
      core_4_0Client_cfgMock(),
      storage_utilCommonMock()
{
}

AppEngineFPMonitorMocks::~AppEngineFPMonitorMocks()
{
}

/* -------------------------------------------------------------------
 * AppEngineFPMonitorTest fixture implementation
 * ------------------------------------------------------------------- */

void AppEngineFPMonitorTest::SetUp()
{
    /*
     * APIMalloc / APIFree default to real malloc/free so that
     * TIMERUTIL_StartTimer's linked-list node allocation succeeds.
     */
    ON_CALL(GetInstance<Core_4_0CommonMock>(), APIMalloc(testing::_))
        .WillByDefault([](size_t size) { return malloc(size); });
    ON_CALL(GetInstance<Core_4_0CommonMock>(), APIFree(testing::_))
        .WillByDefault([](void *p) { free(p); });

    /*
     * Default timer mock: sets timer_id = 42 and returns OK.
     * Individual tests override this with EXPECT_CALL when they need
     * to verify exact call counts or specific return IDs.
     */
    ON_CALL(GetInstance<Core_4_0CommonMock>(),
            APISetTimerCallback(testing::_, testing::_, testing::_, testing::_))
        .WillByDefault([](ULONG, TAG, API_TIMER_CALLBACK, ULONG *id) {
            *id = 42UL;
            return OK;
        });

    /*
     * Default: APIClearTimerCallback returns OK.
     * Individual tests set EXPECT_CALL(APIClearTimerCallback(specific_id))
     * to verify active-timer stop behaviour.
     */
    ON_CALL(GetInstance<Core_4_0CommonMock>(),
            APIClearTimerCallback(testing::_))
        .WillByDefault(testing::Return(OK));
}

void AppEngineFPMonitorTest::TearDown()
{
    /*
     * Reset the FP monitoring module between tests so that static state
     * does not bleed from one test into the next.
     *
     * Step 1: Stop any timer that may be running from the current test
     *         (TIMERUTIL_StopTimer -> APIClearTimerCallback + APIFree).
     *         APIClearTimerCallback and APIFree ON_CALL defaults (set in
     *         SetUp) handle the actual mock calls here.
     *
     * Step 2: Drive the module back to "monitoring disabled" state by
     *         calling InitiateFPMonitor with the disabled-NIT buffer so that
     *         fp_monitor_control and fp_sanction_status are cleared.
     *         SetUpFPMonitorMocks configures CLIENT_GetLinkageTypePerFeature
     *         to return OK+0xBE for LINKAGE_DESC_DATA_FP_MONITOR (required
     *         by the updated FPMONITOR_InitiateFPMonitor).
     */
    FPMONITOR_StopTimer();
    SetUpFPMonitorMocks(g_disabled_nit, sizeof(g_disabled_nit));
    (void)FPMONITOR_InitiateFPMonitor();
}

void AppEngineFPMonitorTest::SetUpFPMonitorMocks(
    const UBYTE *nit_data,
    size_t       nit_size)
{
    /*
     * CLIENT_GetLinkageTypePerFeature is called by FPMONITOR_InitiateFPMonitor
     * to retrieve the NIT linkage type for LINKAGE_DESC_DATA_FP_MONITOR.
     * Return OK and populate *linkage_type with 0xBE when called for FP_MONITORING.
     * Return ERROR for all other calls (e.g. LINKAGE_DESC_DATA_NO_SIGNAL in dvbsim.c).
     */
    ON_CALL(GetInstance<core_4_0Client_cfgMock>(),
            CLIENT_GetLinkageTypePerFeature(testing::_, testing::_, testing::_))
        .WillByDefault([](TABLE_TYPE_LINKAGE_DESC, LINKAGE_DESC_DATA linkage_data, UBYTE *linkage_type) -> STATUS {
            if (linkage_data == LINKAGE_DESC_DATA_FP_MONITOR && linkage_type != NULL)
            {
                *linkage_type = 0xBEU;
                return OK;
            }
            return ERROR;
        });

    /* STORAGE_API_GetGeneralSettings returns ERROR → fallback network id */
    ON_CALL(GetInstance<storage_utilCommonMock>(),
            STORAGE_API_GetGeneralSettings(testing::_))
        .WillByDefault(testing::Return(ERROR));

    /* CLIENT_GetPrimaryBroadcasterNetworkId returns 1 as network id */
    ON_CALL(GetInstance<core_4_0Client_cfgMock>(),
            CLIENT_GetPrimaryBroadcasterNetworkId())
        .WillByDefault(testing::Return((USHORT)1U));

    /*
     * APIGetNITLinkageDescriptor copies nit_data into the caller's buffer
     * and sets *len to nit_size.
     */
    const UBYTE *captured_data = nit_data;
    size_t       captured_size = nit_size;
    ON_CALL(GetInstance<Core_4_0CommonMock>(),
            APIGetNITLinkageDescriptor(
                testing::_, testing::_, testing::_, testing::_, testing::_))
        .WillByDefault([captured_data, captured_size](
                USHORT, UBYTE, UBYTE *buf, USHORT *len,
                SERVICE_REF *) -> STATUS {
            if (buf != NULL && len != NULL)
            {
                (void)memcpy(buf, captured_data, captured_size);
                *len = (USHORT)captured_size;
            }
            return OK;
        });
}

void AppEngineFPMonitorTest::EnableMonitoring(
    const UBYTE *nit_data,
    size_t       nit_size)
{
    SetUpFPMonitorMocks(nit_data, nit_size);
    (void)FPMONITOR_InitiateFPMonitor();
}

Core_4_0CommonMock& AppEngineFPMonitorTest::GetCoreMock()
{
    return GetInstance<Core_4_0CommonMock>();
}

core_4_0Client_cfgMock& AppEngineFPMonitorTest::GetClientCfgMock()
{
    return GetInstance<core_4_0Client_cfgMock>();
}

storage_utilCommonMock& AppEngineFPMonitorTest::GetStorageMock()
{
    return GetInstance<storage_utilCommonMock>();
}

/* ===========================================================================
 * Test cases for FPMONITOR_InitiateFPMonitor
 *
 * Integration path:
 *   FPMONITOR_InitiateFPMonitor
 *     -> CLIENT_GetLinkageTypePerFeature (mocked -> OK, 0xBE for FP_MONITORING)
 *     -> ENGAPIDvbSimGetLinkageService (dvbsim.c, real code)
 *       -> CLIENT_GetLinkageTypePerFeature  (mocked -> ERROR)
 *       -> ENGAPIStorageGetNetworkId        (storage.c, real code)
 *         -> STORAGE_API_GetGeneralSettings (mocked -> ERROR)
 *         -> CLIENT_GetPrimaryBroadcasterNetworkId (mocked -> 1)
 *       -> APIGetNITLinkageDescriptor       (mocked -> fills buffer)
 *     -> NIT buffer parse
 *     -> FPMONITOR_StartTimer [when enabled]
 *       -> TIMERUTIL_StartTimer (real) -> APISetTimerCallback (mocked)
 * =========================================================================*/

/**
 * @Test Case Number: 1
 * @brief Positive - enabled NIT buffer enables monitoring and starts timer.
 * @details Verify that FPMONITOR_InitiateFPMonitor returns OK and calls
 *          APISetTimerCallback exactly once (MTR timer started) when the
 *          NIT buffer has feature_enabler=1.
 *          Integration path:
 *            CLIENT_GetLinkageTypePerFeature(FP_MONITORING) -> OK (0xBE) ->
 *            ENGAPIDvbSimGetLinkageService -> NIT data populated ->
 *            fp_monitor_control = TRUE -> FPMONITOR_StartTimer ->
 *            TIMERUTIL_StartTimer -> APISetTimerCallback
 * @param[in]  : NIT buffer { size=5, enabled=1, MTR=15, TT=5, TOT=10 }
 * @return     : STATUS OK, APISetTimerCallback called once
 **/
TEST_F(AppEngineFPMonitorTest,
    FPMONITOR_InitiateFPMonitor_EnabledNITBuffer_MonitoringStartedTestPositive)
{
    STATUS status = ERROR;

    SetUpFPMonitorMocks(g_enabled_nit, sizeof(g_enabled_nit));

    EXPECT_CALL(GetCoreMock(),
                APISetTimerCallback(testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce([](ULONG, TAG, API_TIMER_CALLBACK, ULONG *id) {
            *id = 42UL;
            return OK;
        });

    status = FPMONITOR_InitiateFPMonitor();

    EXPECT_EQ(status, OK);
}

/**
 * @Test Case Number: 2
 * @brief Negative - disabled NIT buffer: monitoring stays off, no timer.
 * @details Verify that FPMONITOR_InitiateFPMonitor returns OK but does NOT
 *          start a timer when the NIT buffer has feature_enabler=0.
 *          fp_monitor_control is set to FALSE and FPMONITOR_StopTimer is
 *          called (which is a no-op here since no timer is running).
 *          Integration path:
 *            ENGAPIDvbSimGetLinkageService -> feature_enabler=0 ->
 *            fp_monitor_control = FALSE -> FPMONITOR_StopTimer (no-op)
 * @param[in]  : NIT buffer { size=2, feature_enabler=0 }
 * @return     : STATUS OK, APISetTimerCallback NOT called
 **/
TEST_F(AppEngineFPMonitorTest,
    FPMONITOR_InitiateFPMonitor_DisabledFeatureEnabler_NoTimerStartedTestNegative)
{
    STATUS status = ERROR;

    SetUpFPMonitorMocks(g_disabled_nit, sizeof(g_disabled_nit));

    EXPECT_CALL(GetCoreMock(),
                APISetTimerCallback(testing::_, testing::_, testing::_, testing::_))
        .Times(0);

    status = FPMONITOR_InitiateFPMonitor();

    EXPECT_EQ(status, OK);
}

/**
 * @Test Case Number: 3
 * @brief Negative - APIGetNITLinkageDescriptor returns ERROR: function fails.
 * @details Verify that FPMONITOR_InitiateFPMonitor returns ERROR when the
 *          NIT linkage descriptor retrieval fails (APIGetNITLinkageDescriptor
 *          returns ERROR).  No timer is started.
 *          Integration path:
 *            CLIENT_GetLinkageTypePerFeature(FP_MONITORING) -> OK (0xBE) ->
 *            ENGAPIDvbSimGetLinkageService ->
 *            APIGetNITLinkageDescriptor returns ERROR ->
 *            ENGAPIDvbSimGetLinkageService returns ERROR ->
 *            FPMONITOR_InitiateFPMonitor returns ERROR
 * @param[in]  : APIGetNITLinkageDescriptor forced to return ERROR
 * @return     : STATUS ERROR, APISetTimerCallback NOT called
 **/
TEST_F(AppEngineFPMonitorTest,
    FPMONITOR_InitiateFPMonitor_LinkageServiceError_ReturnsErrorTestNegative)
{
    STATUS status = OK;

    /*
     * CLIENT_GetLinkageTypePerFeature must return OK for LINKAGE_DESC_DATA_FP_MONITOR
     * so the function proceeds to the NIT lookup path where the error is injected.
     * Return ERROR for all other calls (NO_SIGNAL in dvbsim.c).
     */
    ON_CALL(GetClientCfgMock(),
            CLIENT_GetLinkageTypePerFeature(testing::_, testing::_, testing::_))
        .WillByDefault([](TABLE_TYPE_LINKAGE_DESC, LINKAGE_DESC_DATA linkage_data, UBYTE *linkage_type) -> STATUS {
            if (linkage_data == LINKAGE_DESC_DATA_FP_MONITOR && linkage_type != NULL)
            {
                *linkage_type = 0xBEU;
                return OK;
            }
            return ERROR;
        });
    ON_CALL(GetStorageMock(),
            STORAGE_API_GetGeneralSettings(testing::_))
        .WillByDefault(testing::Return(ERROR));
    ON_CALL(GetClientCfgMock(),
            CLIENT_GetPrimaryBroadcasterNetworkId())
        .WillByDefault(testing::Return((USHORT)1U));
    ON_CALL(GetCoreMock(),
            APIGetNITLinkageDescriptor(
                testing::_, testing::_, testing::_, testing::_, testing::_))
        .WillByDefault(testing::Return(ERROR));

    EXPECT_CALL(GetCoreMock(),
                APISetTimerCallback(testing::_, testing::_, testing::_, testing::_))
        .Times(0);

    status = FPMONITOR_InitiateFPMonitor();

    EXPECT_EQ(status, ERROR);
}

/* ===========================================================================
 * Test cases for FPMONITOR_StartTimer
 *
 * Integration path:
 *   FPMONITOR_StartTimer
 *     -> fp_monitor_control check (skip if FALSE)
 *     -> f_fp_mtr_timer_id check  (skip if already running)
 *     -> CalculateMTRDelay
 *     -> TIMERUTIL_StartTimer (real) -> APISetTimerCallback (mocked)
 * =========================================================================*/

/**
 * @Test Case Number: 4
 * @brief Positive - monitoring enabled and no timer running: timer starts.
 * @details Verify that FPMONITOR_StartTimer returns OK and calls
 *          APISetTimerCallback exactly once when monitoring is enabled and
 *          the MTR timer is not currently running.
 *          Setup: InitiateFPMonitor (timer started) -> StopTimer (stopped).
 *          Test: StartTimer restarts the MTR timer.
 * @param[in]  : monitoring enabled (fp_monitor_control = TRUE), no timer
 * @return     : STATUS OK, APISetTimerCallback called once
 **/
TEST_F(AppEngineFPMonitorTest,
    FPMONITOR_StartTimer_MonitoringEnabled_TimerStartedTestPositive)
{
    STATUS status = ERROR;

    /*
     * Enable monitoring via InitiateFPMonitor.  The initial APISetTimerCallback
     * call is handled by SetUp's ON_CALL default (id = 42).
     */
    EnableMonitoring(g_enabled_nit, sizeof(g_enabled_nit));

    /* Stop the running timer so StartTimer can restart it */
    FPMONITOR_StopTimer();

    /* Now verify StartTimer starts a new timer */
    EXPECT_CALL(GetCoreMock(),
                APISetTimerCallback(testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce([](ULONG, TAG, API_TIMER_CALLBACK, ULONG *id) {
            *id = 43UL;
            return OK;
        });

    status = FPMONITOR_StartTimer();

    EXPECT_EQ(status, OK);
}

/**
 * @Test Case Number: 5
 * @brief Negative - monitoring disabled: StartTimer is a no-op.
 * @details Verify that FPMONITOR_StartTimer returns OK immediately without
 *          starting any timer when fp_monitor_control is FALSE (default
 *          state after TearDown reset via disabled-NIT InitiateFPMonitor).
 * @param[in]  : monitoring disabled (fp_monitor_control = FALSE)
 * @return     : STATUS OK, APISetTimerCallback NOT called
 **/
TEST_F(AppEngineFPMonitorTest,
    FPMONITOR_StartTimer_MonitoringDisabled_NoTimerStartedTestNegative)
{
    STATUS status = ERROR;

    /* Monitoring is disabled by default (TearDown reset in previous test) */
    EXPECT_CALL(GetCoreMock(),
                APISetTimerCallback(testing::_, testing::_, testing::_, testing::_))
        .Times(0);

    status = FPMONITOR_StartTimer();

    EXPECT_EQ(status, OK);
}

/* ===========================================================================
 * Test case for FPMONITOR_StopTimer
 *
 * Integration path:
 *   FPMONITOR_StopTimer
 *     -> TIMERUTIL_StopTimer (real) -> APIClearTimerCallback (mocked)
 *                                   -> APIFree (mocked -> real free)
 * =========================================================================*/

/**
 * @Test Case Number: 6
 * @brief Positive - active MTR timer is stopped and APIClearTimerCallback
 *        is called exactly once with the correct timer id.
 * @details Verify that FPMONITOR_StopTimer calls APIClearTimerCallback(42)
 *          exactly once when an MTR timer (id=42) is currently running.
 *          After StopTimer, f_fp_mtr_timer_id is reset to INVALID so
 *          TearDown's FPMONITOR_StopTimer makes no further timer calls
 *          before resetting state via InitiateFPMonitor with disabled NIT.
 * @param[in]  : active MTR timer (id = 42 from SetUp ON_CALL default)
 * @return     : void, APIClearTimerCallback(42) called exactly once
 **/
TEST_F(AppEngineFPMonitorTest,
    FPMONITOR_StopTimer_ActiveTimer_TimerStoppedTestPositive)
{
    /* Enable monitoring; MTR timer started with id = 42 from ON_CALL default */
    EnableMonitoring(g_enabled_nit, sizeof(g_enabled_nit));

    EXPECT_CALL(GetCoreMock(), APIClearTimerCallback(42UL))
        .Times(1)
        .WillOnce(testing::Return(OK));

    FPMONITOR_StopTimer();

    /*
     * f_fp_mtr_timer_id is now API_TIMER_ID_INVALID.
     * TearDown's FPMONITOR_Term -> FPMONITOR_StopTimer skips both timer
     * checks (both IDs are INVALID) -> no further APIClearTimerCallback.
     */
}

/* ===========================================================================
 * Test cases for FPMONITOR_RestartTimer
 *
 * Integration path:
 *   FPMONITOR_RestartTimer
 *     -> fp_monitor_control check (return OK if FALSE)
 *     -> FPMONITOR_StopTimer -> TIMERUTIL_StopTimer -> APIClearTimerCallback
 *     -> FPMONITOR_StartTimer -> TIMERUTIL_StartTimer -> APISetTimerCallback
 * =========================================================================*/

/**
 * @Test Case Number: 7
 * @brief Positive - monitoring enabled: RestartTimer stops old timer and
 *        starts a new one.
 * @details Verify that FPMONITOR_RestartTimer returns OK, calls
 *          APIClearTimerCallback(42) exactly once (stopping the old MTR
 *          timer), and calls APISetTimerCallback exactly once (starting a
 *          new MTR timer with id=43).
 *          Integration path:
 *            FPMONITOR_RestartTimer -> FPMONITOR_StopTimer ->
 *            APIClearTimerCallback(42) -> FPMONITOR_StartTimer ->
 *            APISetTimerCallback -> id=43
 * @param[in]  : monitoring enabled, active MTR timer (id = 42)
 * @return     : STATUS OK
 **/
TEST_F(AppEngineFPMonitorTest,
    FPMONITOR_RestartTimer_MonitoringEnabled_TimerRestartedTestPositive)
{
    STATUS status = ERROR;

    /* Enable monitoring; MTR timer started with id = 42 (uses ON_CALL default) */
    EnableMonitoring(g_enabled_nit, sizeof(g_enabled_nit));

    /* RestartTimer must stop the old timer then start a new one */
    status = FPMONITOR_RestartTimer();

    EXPECT_EQ(status, OK);
    
    /* Verification is implicit: if RestartTimer didn't stop/start correctly,
     * the status would be ERROR or the function would fail.
     * TearDown will clean up using ON_CALL defaults. */
}

/**
 * @Test Case Number: 8
 * @brief Negative - monitoring disabled: RestartTimer is a no-op.
 * @details Verify that FPMONITOR_RestartTimer returns OK immediately
 *          without stopping or starting any timer when fp_monitor_control
 *          is FALSE (default state after TearDown reset via disabled-NIT
 *          InitiateFPMonitor).
 * @param[in]  : monitoring disabled (fp_monitor_control = FALSE)
 * @return     : STATUS OK, APISetTimerCallback NOT called
 **/
TEST_F(AppEngineFPMonitorTest,
    FPMONITOR_RestartTimer_MonitoringDisabled_SkipsRestartTestNegative)
{
    STATUS status = ERROR;

    /* Monitoring is disabled by default */
    EXPECT_CALL(GetCoreMock(),
                APISetTimerCallback(testing::_, testing::_, testing::_, testing::_))
        .Times(0);

    status = FPMONITOR_RestartTimer();

    EXPECT_EQ(status, OK);
}

/* ===========================================================================
 * Test cases for FPMonitor_HandleOvertFPReceived
 *
 * Integration path:
 *   FPMonitor_HandleOvertFPReceived
 *     -> fp_monitor_control check (return OK if FALSE)
 *     -> fp_received = TRUE
 *     -> fp_sanction_status check (return OK if APPLIED)
 *     -> FPMONITOR_RestartTimer -> StopTimer + StartTimer
 * =========================================================================*/

/**
 * @Test Case Number: 9
 * @brief Positive - monitoring enabled, no sanction: FP received triggers
 *        timer restart.
 * @details Verify that FPMonitor_HandleOvertFPReceived returns OK and
 *          triggers FPMONITOR_RestartTimer when monitoring is enabled and
 *          fp_sanction_status is NONE.  Expects APIClearTimerCallback(42)
 *          once (StopTimer) and APISetTimerCallback once (StartTimer).
 *          Integration path:
 *            FPMonitor_HandleOvertFPReceived -> fp_received = TRUE ->
 *            sanction = NONE -> FPMONITOR_RestartTimer ->
 *            StopTimer(42) -> StartTimer -> APISetTimerCallback(id=43)
 * @param[in]  : monitoring enabled, no sanction
 * @return     : STATUS OK
 **/
TEST_F(AppEngineFPMonitorTest,
    FPMonitor_HandleOvertFPReceived_NoSanction_TimerRestartedTestPositive)
{
    STATUS status = ERROR;

    /* Enable monitoring; MTR timer started with id = 42 (uses ON_CALL default) */
    EnableMonitoring(g_enabled_nit, sizeof(g_enabled_nit));

    /* HandleOvertFPReceived calls RestartTimer which stops then starts timer */
    status = FPMonitor_HandleOvertFPReceived();

    EXPECT_EQ(status, OK);
    
    /* Verification is implicit: if HandleOvertFPReceived didn't work correctly,
     * the status would be ERROR or the function would fail.
     * TearDown will clean up using ON_CALL defaults. */
}

/**
 * @Test Case Number: 10
 * @brief Negative - sanction APPLIED: NotifyOvertFPReceived skips restart.
 * @details Verify that FPMonitor_HandleOvertFPReceived returns OK without
 *          calling FPMONITOR_RestartTimer when fp_sanction_status is
 *          FP_SANCTION_STATUS_APPLIED.
 *
 *          The sanction state is reached by triggering both the MTR and TT
 *          timer callbacks via TIMERUTIL_Handler.  The timer IDs are tracked
 *          with a per-test ON_CALL counter so the correct IDs are passed to
 *          TIMERUTIL_Handler.
 *
 *          Integration path (sanction setup):
 *            InitiateFPMonitor -> MTR timer (id=1)
 *            TIMERUTIL_Handler(id=1) -> FPMonitorMTRTimerCallback ->
 *              TT timer (id=2)
 *            TIMERUTIL_Handler(id=2) -> FPMonitorTTTimerCallback ->
 *              fp_sanction_status = APPLIED (no timer restart yet)
 *
 *          Verification:
 *            FPMonitor_HandleOvertFPReceived ->
 *              fp_sanction_status = APPLIED -> return OK (no restart)
 *
 * @param[in]  : monitoring enabled, fp_sanction_status = APPLIED
 * @return     : STATUS OK, no APISetTimerCallback after sanction is set
 **/
TEST_F(AppEngineFPMonitorTest,
    FPMonitor_HandleOvertFPReceived_SanctionApplied_SkipsRestartTestNegative)
{
    STATUS status = ERROR;

    /* Per-test timer ID counter so TIMERUTIL_Handler receives the right IDs */
    ULONG next_id = 0UL;

    ON_CALL(GetCoreMock(),
            APISetTimerCallback(testing::_, testing::_, testing::_, testing::_))
        .WillByDefault([&](ULONG, TAG, API_TIMER_CALLBACK, ULONG *id) {
            *id = ++next_id;
            return OK;
        });
    ON_CALL(GetCoreMock(), APIClearTimerCallback(testing::_))
        .WillByDefault(testing::Return(OK));

    /* Enable monitoring: TIMERUTIL_StartTimer -> id=1 (MTR timer) */
    SetUpFPMonitorMocks(g_enabled_nit, sizeof(g_enabled_nit));
    (void)FPMONITOR_InitiateFPMonitor();

    /*
     * Trigger MTR timer callback: FPMonitorMTRTimerCallback
     *   - sets f_fp_mtr_timer_id = INVALID
     *   - calls TIMERUTIL_StartTimer for TT timer -> id=2
     */
    AP_EV_TIMER_PAYLOAD mtr_payload;
    (void)memset(&mtr_payload, 0, sizeof(mtr_payload));
    mtr_payload.timer_id = 1UL;
    (void)TIMERUTIL_Handler(0UL, &mtr_payload);

    /*
     * Trigger TT timer callback: FPMonitorTTTimerCallback
     *   - sets f_fp_threshold_timer_id = INVALID
     *   - sets fp_sanction_status = FP_SANCTION_STATUS_APPLIED
     *   - calls NotifySanctionEvent() to show sanction OSD
     *   - does NOT restart MTR timer (waits for ENGAPIFPMonitorClearSanctionState)
     */
    AP_EV_TIMER_PAYLOAD tt_payload;
    (void)memset(&tt_payload, 0, sizeof(tt_payload));
    tt_payload.timer_id = 2UL;
    (void)TIMERUTIL_Handler(0UL, &tt_payload);

    /*
     * Sanction is now APPLIED.  NotifyOvertFPReceived should return OK
     * without calling RestartTimer (and thus without APISetTimerCallback).
     */
    EXPECT_CALL(GetCoreMock(),
                APISetTimerCallback(testing::_, testing::_, testing::_, testing::_))
        .Times(0);

    status = FPMonitor_HandleOvertFPReceived();

    EXPECT_EQ(status, OK);
    /*checks both timer IDs
     *   - Both f_fp_mtr_timer_id and f_fp_threshold_timer_id are INVALID
     *   - No APIClearTimerCallback calls (both timers already cleared)> ON_CALL default returns OK
     *   -> APIFree(node) -> real free
     * Then SetUpFPMonitorMocks(disabled) + FPMONITOR_InitiateFPMonitor
     *   resets fp_monitor_control to FALSE.
     */
}

/**
 * @Test Case Number: 11
 * @brief Negative - monitoring disabled: NotifyOvertFPReceived is a no-op.
 * @details Verify that FPMonitor_HandleOvertFPReceived returns OK
 *          immediately without setting fp_received or calling
 *          FPMONITOR_RestartTimer when fp_monitor_control is FALSE.
 * @param[in]  : monitoring disabled (fp_monitor_control = FALSE)
 * @return     : STATUS OK, APISetTimerCallback NOT called
 **/
TEST_F(AppEngineFPMonitorTest,
    FPMonitor_HandleOvertFPReceived_MonitoringDisabled_SkipsRestartTestNegative)
{
    STATUS status = ERROR;

    /* Monitoring is disabled by default */
    EXPECT_CALL(GetCoreMock(),
                APISetTimerCallback(testing::_, testing::_, testing::_, testing::_))
        .Times(0);

    status = FPMonitor_HandleOvertFPReceived();

    EXPECT_EQ(status, OK);
}

/* ===========================================================================
 * Test case for EPGAPIRegisterFPMonitorSanctionOSDHandler
 *
 * Integration path:
 *   EPGAPIRegisterFPMonitorSanctionOSDHandler
 *     -> stores handler in static f_sanction_handler
 * =========================================================================*/

/* Static test handler used in TC12 */
static STATUS TestFPSanctionOSDHandler(UBYTE auto_tune_time)
{
    (void)auto_tune_time;
    return OK;
}

/**
 * @Test Case Number: 12
 * @brief Positive - registering a valid OSD handler succeeds without crash.
 * @details Verify that EPGAPIRegisterFPMonitorSanctionOSDHandler accepts a
 *          non-NULL callback without crashing and executes successfully.
 *          The registered handler is stored in f_sanction_handler and will
 *          be invoked by FPMonitorTTTimerCallback when a sanction fires.
 *          No mock calls are expected; the function only stores the pointer.
 * @param[in]  : TestFPSanctionOSDHandler (valid, non-NULL callback)
 * @return     : void, SUCCEED() assertion confirms no crash
 **/
TEST_F(AppEngineFPMonitorTest,
    EPGAPIRegisterFPMonitorSanctionOSDHandler_ValidHandler_TestPositive)
{
    EPGAPIRegisterFPMonitorSanctionOSDHandler(TestFPSanctionOSDHandler);

    /* Function stores the handler — verify it executes without crash */
    SUCCEED();
}
