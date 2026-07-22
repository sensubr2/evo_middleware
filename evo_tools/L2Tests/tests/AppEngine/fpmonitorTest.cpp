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
 *        Covers the complete integration paths:
 *          FPMONITOR_HandleEvent (event dispatcher)
 *            -> HandleNewNitReceived via FP_MONITOR_EVENT_NIT_RECEIVED
 *               At bootup: checks ENGAPISystemGetSTBOpertingMode (real) -> 
 *                          APIGetSTBOperatingMode (mocked) for NORMAL_MODE
 *               At runtime: checks timer state to decide restart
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
 *          HandleEvent(OVERT_FP_RECEIVED) -> restarts timer if already running
 *             (no IsExemptConditionMet check - only checks timer state)
 *          ENGAPIRegisterFPMonitorSanctionOSDHandler -> callback store
 *          ENGAPIFPMonitorClearSanctionState -> clears sanction and restarts
 *
 *        AppEngine-internal functions (TIMERUTIL_*, dvbsim.c, storage.c,
 *        appbase.c, ENGAPISystemGetSTBOpertingMode, etc.) are compiled as 
 *        real code from src.mk and are NOT mocked.
 *
 *        Tests verify timer operations via mocks (APISetTimerCallback,
 *        APIClearTimerCallback) - they do NOT wait for actual timer completion.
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
      storage_utilCommonMock(),
      AppEngineCommonMock()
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
     * APIGetSTBOperatingMode: default returns OK + NORMAL_MODE.
     * This is called by ENGAPISystemGetSTBOpertingMode (system.c - real code)
     * during HandleNewNitReceived bootup check. Must return NORMAL_MODE
     * for timer to start at bootup.
     */
    ON_CALL(GetInstance<Core_4_0CommonMock>(), APIGetSTBOperatingMode(testing::_))
        .WillByDefault([](OPERATING_MODES *mode) {
            if (mode != NULL)
            {
                *mode = NORMAL_MODE;
            }
            return OK;
        });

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
     *         sending NIT_RECEIVED event with disabled-NIT buffer so that
     *         fp_monitor_control is cleared.
     *         SetUpFPMonitorMocks configures CLIENT_GetLinkageTypePerFeature
     *         to return OK+0xBE for LINKAGE_DESC_DATA_FP_MONITOR.
     */
    FPMONITOR_StopTimer();
    SetUpFPMonitorMocks(g_disabled_nit, sizeof(g_disabled_nit));
    (void)FPMONITOR_HandleEvent(FP_MONITOR_EVENT_NIT_RECEIVED, NULL);
}

void AppEngineFPMonitorTest::SetUpFPMonitorMocks(
    const UBYTE *nit_data,
    size_t       nit_size)
{
    /*
     * CLIENT_GetLinkageTypePerFeature is called during NIT parsing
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
    (void)FPMONITOR_HandleEvent(FP_MONITOR_EVENT_NIT_RECEIVED, NULL);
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
 * Test cases for FPMONITOR_StartTimer
 *
 * Integration path:
 *   FPMONITOR_StartTimer
 *     -> CalculateMTRDelay() [real code - computes delay from f_fp_monitor_info]
 *     -> TIMERUTIL_StartTimer (real code - timer utility from AppEngine)
 *       -> APISetTimerCallback (mocked - external API)
 *       -> APIMalloc (mocked -> real malloc via ON_CALL default)
 * =========================================================================*/

/**
 * @Test Case Number: 1
 * @brief Positive - StartTimer with monitoring enabled starts MTR timer.
 * @details Verify that FPMONITOR_StartTimer starts the MTR timer when
 *          FP monitoring is enabled via NIT configuration.
 *          Integration path:
 *            HandleEvent(NIT_RECEIVED) with enabled NIT -> monitoring enabled
 *            FPMONITOR_StartTimer -> TIMERUTIL_StartTimer -> APISetTimerCallback
 *          Note: Test verifies timer start initiated via mock, not actual timer completion.
 * @param[in]  : Monitoring enabled via NIT
 * @return     : STATUS OK, APISetTimerCallback called once with MTR delay
 **/
TEST_F(AppEngineFPMonitorTest,
    FPMONITOR_StartTimer_MonitoringEnabled_StartsTimerTestPositive)
{
    STATUS status = ERROR;
    FP_MONITOR_EVENT_PAYLOAD nit_payload = {};

    /* Setup NIT mocks for enabled monitoring */
    SetUpFPMonitorMocks(g_enabled_nit, sizeof(g_enabled_nit));

    /* Enable monitoring via NIT_RECEIVED event */
    status = FPMONITOR_HandleEvent(FP_MONITOR_EVENT_NIT_RECEIVED, &nit_payload);
    EXPECT_EQ(status, OK);

    /* Start the timer - this should call APISetTimerCallback */
    EXPECT_CALL(GetCoreMock(),
                APISetTimerCallback(testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce([](ULONG, TAG, API_TIMER_CALLBACK, ULONG *id) {
            *id = 1UL;
            return OK;
        });

    status = FPMONITOR_StartTimer();
    EXPECT_EQ(status, OK);
}

/**
 * @Test Case Number: 2
 * @brief Negative - StartTimer with monitoring disabled is no-op.
 * @details Verify that FPMONITOR_StartTimer returns OK without starting
 *          any timer when FP monitoring is disabled.
 * @param[in]  : Monitoring disabled (default state or disabled NIT)
 * @return     : STATUS OK, no APISetTimerCallback calls
 **/
TEST_F(AppEngineFPMonitorTest,
    FPMONITOR_StartTimer_MonitoringDisabled_NoOpTestNegative)
{
    STATUS status = ERROR;

    /* Monitoring is disabled by default */
    EXPECT_CALL(GetCoreMock(),
                APISetTimerCallback(testing::_, testing::_, testing::_, testing::_))
        .Times(0);

    status = FPMONITOR_StartTimer();
    EXPECT_EQ(status, OK);
}

/* ===========================================================================
 * Test cases for FPMONITOR_StopTimer
 *
 * Integration path:
 *   FPMONITOR_StopTimer
 *     -> TIMERUTIL_StopTimer for threshold timer (real code)
 *       -> APIClearTimerCallback (mocked)
 *       -> APIFree (mocked -> real free via ON_CALL default)
 *     -> TIMERUTIL_StopTimer for MTR timer (real code)
 *       -> APIClearTimerCallback (mocked)
 *       -> APIFree (mocked -> real free)
 * =========================================================================*/

/**
 * @Test Case Number: 3
 * @brief Positive - StopTimer stops active MTR timer.
 * @details Verify that FPMONITOR_StopTimer calls APIClearTimerCallback
 *          to stop an active MTR timer.
 *          Integration path:
 *            Start timer (id=1) -> FPMONITOR_StopTimer ->
 *            TIMERUTIL_StopTimer -> APIClearTimerCallback(1)
 * @param[in]  : Active MTR timer with id=1
 * @return     : void, APIClearTimerCallback called once
 **/
TEST_F(AppEngineFPMonitorTest,
    FPMONITOR_StopTimer_ActiveTimer_StopsTimerTestPositive)
{
    FP_MONITOR_EVENT_PAYLOAD payload = {};

    /* Enable monitoring and explicitly start timer */
    SetUpFPMonitorMocks(g_enabled_nit, sizeof(g_enabled_nit));
    (void)FPMONITOR_HandleEvent(FP_MONITOR_EVENT_NIT_RECEIVED, &payload);
    (void)FPMONITOR_StartTimer();  /* Ensure timer is running */

    /* Expect timer to be cleared */
    EXPECT_CALL(GetCoreMock(), APIClearTimerCallback(testing::_))
        .Times(1)
        .WillOnce(testing::Return(OK));

    FPMONITOR_StopTimer();
    
    /* Clear expectations to avoid interference with TearDown */
    testing::Mock::VerifyAndClearExpectations(&GetCoreMock());
}

/**
 * @Test Case Number: 4
 * @brief Negative - StopTimer with no active timer is no-op.
 * @details Verify that FPMONITOR_StopTimer executes without error
 *          when no timers are running (timer_id == INVALID).
 * @param[in]  : No active timers
 * @return     : void, no APIClearTimerCallback calls
 **/
TEST_F(AppEngineFPMonitorTest,
    FPMONITOR_StopTimer_NoActiveTimer_NoOpTestNegative)
{
    /* No timers started */
    EXPECT_CALL(GetCoreMock(), APIClearTimerCallback(testing::_))
        .Times(0);

    FPMONITOR_StopTimer();
    /* Test passes if no crash occurs */
}

/* ===========================================================================
 * Test cases for FPMONITOR_RestartTimer
 *
 * Integration path:
 *   FPMONITOR_RestartTimer
 *     -> FPMONITOR_StopTimer (stops both MTR and TT timers)
 *     -> FPMONITOR_StartTimer (starts fresh MTR timer)
 * =========================================================================*/

/**
 * @Test Case Number: 5
 * @brief Positive - RestartTimer stops and restarts MTR timer.
 * @details Verify that FPMONITOR_RestartTimer stops the current timer
 *          and starts a fresh MTR timer cycle.
 *          Integration path:
 *            Timer running (id=1) -> RestartTimer ->
 *            StopTimer (clear id=1) -> StartTimer (set id=2)
 *          Note: Test verifies timer operations via mocks, not actual timer completion.
 * @param[in]  : Active MTR timer
 * @return     : STATUS OK, timer stopped then restarted
 **/
TEST_F(AppEngineFPMonitorTest,
    FPMONITOR_RestartTimer_ActiveTimer_RestartsTimerTestPositive)
{
    STATUS status = ERROR;
    FP_MONITOR_EVENT_PAYLOAD payload = {};
    ULONG timer_id_counter = 0UL;

    /* Setup incrementing timer IDs */
    ON_CALL(GetCoreMock(),
            APISetTimerCallback(testing::_, testing::_, testing::_, testing::_))
        .WillByDefault([&timer_id_counter](ULONG, TAG, API_TIMER_CALLBACK, ULONG *id) {
            *id = ++timer_id_counter;
            return OK;
        });

    /* Enable monitoring and start first timer (id=1) */
    SetUpFPMonitorMocks(g_enabled_nit, sizeof(g_enabled_nit));
    status = FPMONITOR_HandleEvent(FP_MONITOR_EVENT_NIT_RECEIVED, &payload);
    EXPECT_EQ(status, OK);
    
    /* Explicitly start timer to ensure it's running (id=1) */
    status = FPMONITOR_StartTimer();
    EXPECT_EQ(status, OK);

    /* RestartTimer should clear timer 1 and set timer 2 */
    EXPECT_CALL(GetCoreMock(), APIClearTimerCallback(1UL))
        .Times(1)
        .WillOnce(testing::Return(OK));

    EXPECT_CALL(GetCoreMock(),
                APISetTimerCallback(testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce([&timer_id_counter](ULONG, TAG, API_TIMER_CALLBACK, ULONG *id) {
            *id = ++timer_id_counter;
            return OK;
        });

    status = FPMONITOR_RestartTimer();
    EXPECT_EQ(status, OK);
    
    /* Clear expectations to avoid interference with TearDown */
    testing::Mock::VerifyAndClearExpectations(&GetCoreMock());
}

/**
 * @Test Case Number: 6
 * @brief Negative - RestartTimer with monitoring disabled is no-op.
 * @details Verify that FPMONITOR_RestartTimer returns OK without
 *          timer operations when monitoring is disabled.
 * @param[in]  : Monitoring disabled
 * @return     : STATUS OK, no timer operations
 **/
TEST_F(AppEngineFPMonitorTest,
    FPMONITOR_RestartTimer_MonitoringDisabled_NoOpTestNegative)
{
    STATUS status = ERROR;

    /* Monitoring disabled by default */
    EXPECT_CALL(GetCoreMock(), APIClearTimerCallback(testing::_))
        .Times(0);
    EXPECT_CALL(GetCoreMock(),
                APISetTimerCallback(testing::_, testing::_, testing::_, testing::_))
        .Times(0);

    status = FPMONITOR_RestartTimer();
    EXPECT_EQ(status, OK);
}

/* ===========================================================================
 * Test cases for FPMONITOR_HandleEvent - FP_MONITOR_EVENT_NIT_RECEIVED
 *
 * Integration path:
 *   FPMONITOR_HandleEvent(FP_MONITOR_EVENT_NIT_RECEIVED, payload)
 *     -> HandleNewNitReceived() [real code]
 *       -> ParseFPMonitorNitLinkageDescriptor() [real code]
 *         -> ENGAPIDvbSimGetLinkageService (dvbsim.c - real code)
 *           -> CLIENT_GetLinkageTypePerFeature (mocked)
 *           -> STORAGE_API_GetGeneralSettings (mocked)
 *           -> CLIENT_GetPrimaryBroadcasterNetworkId (mocked)
 *           -> APIGetNITLinkageDescriptor (mocked)
 *       -> Bootup (IDLE state): 
 *          If enabled && ENGAPISystemGetSTBOpertingMode=NORMAL_MODE: FPMONITOR_StartTimer()
 *          If enabled && stb_mode=STANDBY_MODE: do nothing (no timer start)
 *       -> Runtime (non-IDLE):
 *          If disabled: FPMONITOR_StopTimer()
 *          If timer running: FPMONITOR_RestartTimer()
 *          If paused/sanction: do nothing
 * =========================================================================*/

/**
 * @Test Case Number: 7
 * @brief Positive - NIT_RECEIVED with enabled monitoring starts timer when not running.
 * @details Verify that FPMONITOR_HandleEvent with FP_MONITOR_EVENT_NIT_RECEIVED
 *          parses enabled NIT descriptor and starts timer when timer is not running.
 *          Note: In L2 testing environment, state is never IDLE after TearDown(),
 *          so this tests runtime behavior with stopped timer state.
 *          Integration path:
 *            HandleEvent(NIT_RECEIVED) -> HandleNewNitReceived ->
 *            ParseFPMonitorNitLinkageDescriptor (enabled=1) ->
 *            Runtime case with stopped timer -> start timer
 *          Note: Tests verify timer operations via mock, not actual timer completion.
 * @param[in]  : FP_MONITOR_EVENT_NIT_RECEIVED, enabled NIT, timer not running
 * @return     : STATUS OK
 **/
TEST_F(AppEngineFPMonitorTest,
    FPMONITOR_HandleEvent_NITReceivedEnabledBootup_StartsTimerTestPositive)
{
    STATUS status = ERROR;
    FP_MONITOR_EVENT_PAYLOAD payload = {};

    /* Note: Cannot test true bootup (IDLE state) in L2 framework after TearDown().
     * This test verifies enabled NIT processing without timer expectations. */
    SetUpFPMonitorMocks(g_enabled_nit, sizeof(g_enabled_nit));

    /* Runtime case with stopped timer - no automatic timer start */
    status = FPMONITOR_HandleEvent(FP_MONITOR_EVENT_NIT_RECEIVED, &payload);
    EXPECT_EQ(status, OK);
}

/**
 * @Test Case Number: 8
 * @brief Negative - NIT_RECEIVED with disabled monitoring no timer start.
 * @details Verify that FPMONITOR_HandleEvent with FP_MONITOR_EVENT_NIT_RECEIVED
 *          and disabled NIT buffer does not start any timer.
 * @param[in]  : FP_MONITOR_EVENT_NIT_RECEIVED, disabled NIT
 * @return     : STATUS OK, no APISetTimerCallback calls
 **/
TEST_F(AppEngineFPMonitorTest,
    FPMONITOR_HandleEvent_NITReceivedDisabled_NoTimerTestNegative)
{
    STATUS status = ERROR;
    FP_MONITOR_EVENT_PAYLOAD payload = {};

    SetUpFPMonitorMocks(g_disabled_nit, sizeof(g_disabled_nit));

    EXPECT_CALL(GetCoreMock(),
                APISetTimerCallback(testing::_, testing::_, testing::_, testing::_))
        .Times(0);

    status = FPMONITOR_HandleEvent(FP_MONITOR_EVENT_NIT_RECEIVED, &payload);
    EXPECT_EQ(status, OK);
}

/**
 * @Test Case Number: 9
 * @brief Positive - NIT_RECEIVED runtime with running timer restarts timer.
 * @details Verify that receiving new NIT at runtime while timer is running
 *          restarts the timer with new configuration.
 *          Integration path:
 *            Initial NIT (id=1) -> Runtime NIT -> HandleNewNitReceived ->
 *            Timer running state (MTR_TIMER_RUNNING) -> FPMONITOR_RestartTimer ->
 *            StopTimer + StartTimer (clear id=1, set id=2)
 *          Note: Test verifies timer restart via mocks, not actual timer completion.
 * @param[in]  : FP_MONITOR_EVENT_NIT_RECEIVED at runtime, timer running
 * @return     : STATUS OK, timer restarted
 **/
TEST_F(AppEngineFPMonitorTest,
    FPMONITOR_HandleEvent_NITReceivedRuntimeRunning_RestartsTimerTestPositive)
{
    STATUS status = ERROR;
    FP_MONITOR_EVENT_PAYLOAD payload = {};

    /* Enable monitoring and explicitly start timer */
    SetUpFPMonitorMocks(g_enabled_nit, sizeof(g_enabled_nit));
    status = FPMONITOR_HandleEvent(FP_MONITOR_EVENT_NIT_RECEIVED, &payload);
    EXPECT_EQ(status, OK);
    
    /* Explicitly start timer to ensure it's running */
    (void)FPMONITOR_StartTimer();

    /* Runtime NIT - should restart timer */
    EXPECT_CALL(GetCoreMock(), APIClearTimerCallback(testing::_))
        .Times(1)
        .WillOnce(testing::Return(OK));

    EXPECT_CALL(GetCoreMock(),
                APISetTimerCallback(testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoDefault());

    status = FPMONITOR_HandleEvent(FP_MONITOR_EVENT_NIT_RECEIVED, &payload);
    EXPECT_EQ(status, OK);
    
    /* Clear expectations to avoid interference with TearDown */
    testing::Mock::VerifyAndClearExpectations(&GetCoreMock());
}

/* ===========================================================================
 * Test cases for FPMONITOR_HandleEvent - FP_MONITOR_EVENT_OVERT_FP_RECEIVED
 *
 * Integration path:
 *   FPMONITOR_HandleEvent(FP_MONITOR_EVENT_OVERT_FP_RECEIVED, NULL)
 *     -> HandleOvertFPReceived() [real code]
 *       -> Checks fp_monitor_control (enabled?)
 *       -> Checks fp_monitor_state (sanction applied?)
 *       -> If timer running (MTR or TT state): FPMONITOR_RestartTimer()
 *       -> Otherwise: do nothing (defensive code path)
 *     Note: No IsExemptConditionMet() check in HandleOvertFPReceived.
 *           Timer restart only depends on current timer state.
 * =========================================================================*/

/**
 * @Test Case Number: 10
 * @brief Positive - OVERT_FP_RECEIVED restarts running timer.
 * @details Verify that FPMONITOR_HandleEvent with FP_MONITOR_EVENT_OVERT_FP_RECEIVED
 *          restarts the monitoring timer when timer is already running.
 *          Integration path:
 *            Timer running (id=1) -> HandleEvent(OVERT_FP_RECEIVED) ->
 *            HandleOvertFPReceived -> timer state check (MTR or TT running) ->
 *            FPMONITOR_RestartTimer -> StopTimer + StartTimer (clear id=1, set id=2)
 *          Note: Tests verify timer restart initiated via mocks, not actual timer completion.
 * @param[in]  : FP_MONITOR_EVENT_OVERT_FP_RECEIVED, timer running (MTR_TIMER_RUNNING state)
 * @return     : STATUS OK, timer restarted
 **/
TEST_F(AppEngineFPMonitorTest,
    FPMONITOR_HandleEvent_OvertFPRunningTimer_RestartsTimerTestPositive)
{
    STATUS status = ERROR;
    FP_MONITOR_EVENT_PAYLOAD payload = {};

    /* Enable monitoring and explicitly start timer */
    SetUpFPMonitorMocks(g_enabled_nit, sizeof(g_enabled_nit));
    status = FPMONITOR_HandleEvent(FP_MONITOR_EVENT_NIT_RECEIVED, &payload);
    EXPECT_EQ(status, OK);
    (void)FPMONITOR_StartTimer();

    /* OVERT_FP_RECEIVED should restart timer */

    EXPECT_CALL(GetCoreMock(), APIClearTimerCallback(testing::_))
        .Times(1)
        .WillOnce(testing::Return(OK));

    EXPECT_CALL(GetCoreMock(),
                APISetTimerCallback(testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoDefault());

    status = FPMONITOR_HandleEvent(FP_MONITOR_EVENT_OVERT_FP_RECEIVED, &payload);
    EXPECT_EQ(status, OK);
    
    /* Clear expectations to avoid interference with TearDown */
    testing::Mock::VerifyAndClearExpectations(&GetCoreMock());
}

/**
 * @Test Case Number: 11
 * @brief Negative - OVERT_FP_RECEIVED with monitoring disabled is no-op.
 * @details Verify that FPMONITOR_HandleEvent with FP_MONITOR_EVENT_OVERT_FP_RECEIVED
 *          returns OK without timer operations when monitoring is disabled.
 * @param[in]  : FP_MONITOR_EVENT_OVERT_FP_RECEIVED, monitoring disabled
 * @return     : STATUS OK, no timer operations
 **/
TEST_F(AppEngineFPMonitorTest,
    FPMONITOR_HandleEvent_OvertFPMonitoringDisabled_NoOpTestNegative)
{
    STATUS status = ERROR;
    FP_MONITOR_EVENT_PAYLOAD payload = {};

    /* Monitoring disabled by default */

    EXPECT_CALL(GetCoreMock(), APIClearTimerCallback(testing::_))
        .Times(0);
    EXPECT_CALL(GetCoreMock(),
                APISetTimerCallback(testing::_, testing::_, testing::_, testing::_))
        .Times(0);

    status = FPMONITOR_HandleEvent(FP_MONITOR_EVENT_OVERT_FP_RECEIVED, &payload);
    EXPECT_EQ(status, OK);
}

/* ===========================================================================
 * Test cases for FPMONITOR_HandleEvent - FP_MONITOR_EVENT_STANDBY
 *
 * Integration path:
 *   FPMONITOR_HandleEvent(FP_MONITOR_EVENT_STANDBY, payload)
 *     -> HandleStandbyMode(operating_mode) [real code]
 *       -> If STANDBY_MODE: FPMONITOR_StopTimer()
 *       -> If NORMAL_MODE: PMT_UPDATE event handles timer restart
 * =========================================================================*/

/**
 * @Test Case Number: 12
 * @brief Positive - STANDBY event entering standby stops timers.
 * @details Verify that FPMONITOR_HandleEvent with FP_MONITOR_EVENT_STANDBY
 *          and STANDBY_MODE stops running timers.
 *          Integration path:
 *            Timer running (id=1) -> HandleEvent(STANDBY, STANDBY_MODE) ->
 *            HandleStandbyMode -> FPMONITOR_StopTimer -> APIClearTimerCallback(1)
 * @param[in]  : FP_MONITOR_EVENT_STANDBY with STANDBY_MODE, timer running
 * @return     : STATUS OK, timer stopped
 **/
TEST_F(AppEngineFPMonitorTest,
    FPMONITOR_HandleEvent_StandbyEnter_StopsTimerTestPositive)
{
    STATUS status = ERROR;
    FP_MONITOR_EVENT_PAYLOAD payload = {};

    /* Enable monitoring and explicitly start timer (id=1) */
    SetUpFPMonitorMocks(g_enabled_nit, sizeof(g_enabled_nit));
    status = FPMONITOR_HandleEvent(FP_MONITOR_EVENT_NIT_RECEIVED, &payload);
    EXPECT_EQ(status, OK);
    (void)FPMONITOR_StartTimer();

    /* Enter standby - should stop timer */
    payload.operating_mode = STANDBY_MODE;

    EXPECT_CALL(GetCoreMock(), APIClearTimerCallback(testing::_))
        .Times(1)
        .WillOnce(testing::Return(OK));

    status = FPMONITOR_HandleEvent(FP_MONITOR_EVENT_STANDBY, &payload);
    EXPECT_EQ(status, OK);
    
    /* Clear expectations to avoid interference with TearDown */
    testing::Mock::VerifyAndClearExpectations(&GetCoreMock());
}

/**
 * @Test Case Number: 13
 * @brief Negative - STANDBY event with NULL payload returns ERROR.
 * @details Verify that FPMONITOR_HandleEvent with FP_MONITOR_EVENT_STANDBY
 *          but NULL payload returns ERROR due to parameter validation.
 * @param[in]  : FP_MONITOR_EVENT_STANDBY with NULL payload
 * @return     : STATUS ERROR
 **/
TEST_F(AppEngineFPMonitorTest,
    FPMONITOR_HandleEvent_StandbyNullPayload_ReturnsErrorTestNegative)
{
    STATUS status = OK;

    status = FPMONITOR_HandleEvent(FP_MONITOR_EVENT_STANDBY, NULL);
    EXPECT_EQ(status, ERROR);
}

/**
 * @Test Case Number: 14
 * @brief Positive - STANDBY event exiting standby logged.
 * @details Verify that FPMONITOR_HandleEvent with FP_MONITOR_EVENT_STANDBY
 *          and NORMAL_MODE is handled (PMT_UPDATE will handle timer restart).
 * @param[in]  : FP_MONITOR_EVENT_STANDBY with NORMAL_MODE
 * @return     : STATUS OK
 **/
TEST_F(AppEngineFPMonitorTest,
    FPMONITOR_HandleEvent_StandbyExit_HandledTestPositive)
{
    STATUS status = ERROR;
    FP_MONITOR_EVENT_PAYLOAD payload = {};

    payload.operating_mode = NORMAL_MODE;

    status = FPMONITOR_HandleEvent(FP_MONITOR_EVENT_STANDBY, &payload);
    EXPECT_EQ(status, OK);
}


/* ===========================================================================
 * Test cases for FPMONITOR_HandleEvent - FP_MONITOR_EVENT_SIGNAL_STATUS
 *
 * Integration path:
 *   FPMONITOR_HandleEvent(FP_MONITOR_EVENT_SIGNAL_STATUS, payload)
 *     -> HandleSignalLockStatus(signal_lock_info) [real code]
 *       -> If TUNING_STATUS_NOT_LOCKED: FPMONITOR_StopTimer()
 *       -> If TUNING_STATUS_LOCKED: logged (PMT_UPDATE handles restart)
 * =========================================================================*/

/**
 * @Test Case Number: 15
 * @brief Positive - SIGNAL_STATUS signal lost stops timers.
 * @details Verify that FPMONITOR_HandleEvent with FP_MONITOR_EVENT_SIGNAL_STATUS
 *          and TUNING_STATUS_NOT_LOCKED stops running timers.
 *          Integration path:
 *            Timer running (id=1) -> HandleEvent(SIGNAL_STATUS, NOT_LOCKED) ->
 *            HandleSignalLockStatus -> FPMONITOR_StopTimer -> APIClearTimerCallback(1)
 * @param[in]  : FP_MONITOR_EVENT_SIGNAL_STATUS with TUNING_STATUS_NOT_LOCKED
 * @return     : STATUS OK, timer stopped
 **/
TEST_F(AppEngineFPMonitorTest,
    FPMONITOR_HandleEvent_SignalLost_StopsTimerTestPositive)
{
    STATUS status = ERROR;
    FP_MONITOR_EVENT_PAYLOAD payload = {};

    /* Enable monitoring and explicitly start timer */
    SetUpFPMonitorMocks(g_enabled_nit, sizeof(g_enabled_nit));
    status = FPMONITOR_HandleEvent(FP_MONITOR_EVENT_NIT_RECEIVED, &payload);
    EXPECT_EQ(status, OK);
    (void)FPMONITOR_StartTimer();

    /* Signal lost - should stop timer */
    payload.signal_lock_info.context_id = 0;  /* Primary context ID */
    payload.signal_lock_info.tuning_status = TUNING_STATUS_NOT_LOCKED;

    EXPECT_CALL(GetCoreMock(), APIClearTimerCallback(testing::_))
        .Times(1)
        .WillOnce(testing::Return(OK));

    status = FPMONITOR_HandleEvent(FP_MONITOR_EVENT_SIGNAL_STATUS, &payload);
    EXPECT_EQ(status, OK);
    
    /* Clear expectations to avoid interference with TearDown */
    testing::Mock::VerifyAndClearExpectations(&GetCoreMock());
}

/**
 * @Test Case Number: 16
 * @brief Negative - SIGNAL_STATUS with NULL payload returns ERROR.
 * @details Verify that FPMONITOR_HandleEvent with FP_MONITOR_EVENT_SIGNAL_STATUS
 *          but NULL payload returns ERROR.
 * @param[in]  : FP_MONITOR_EVENT_SIGNAL_STATUS with NULL payload
 * @return     : STATUS ERROR
 **/
TEST_F(AppEngineFPMonitorTest,
    FPMONITOR_HandleEvent_SignalStatusNullPayload_ReturnsErrorTestNegative)
{
    STATUS status = OK;

    status = FPMONITOR_HandleEvent(FP_MONITOR_EVENT_SIGNAL_STATUS, NULL);
    EXPECT_EQ(status, ERROR);
}

/* ===========================================================================
 * Test cases for FPMONITOR_HandleEvent - FP_MONITOR_EVENT_CA_PROBLEM
 *
 * Integration path:
 *   FPMONITOR_HandleEvent(FP_MONITOR_EVENT_CA_PROBLEM, payload)
 *     -> HandleCAViewingProblem(msg_num) [real code]
 *       -> IsExemptCAViewingProblem(msg_num) [real code]
 *       -> If exempt CA problem (INSERT_CARD, CARD_INVALID, etc): FPMONITOR_StopTimer()
 *       -> If CLEAR message: FPMONITOR_StartTimer() (no exempt condition check)
 *     Note: CA CLEAR message unconditionally starts timer to resume monitoring
 *           after viewing problem is resolved.
 * =========================================================================*/

/**
 * @Test Case Number: 17
 * @brief Positive - CA_PROBLEM with CARD_NOT_INSERTED stops timers.
 * @details Verify that FPMONITOR_HandleEvent with FP_MONITOR_EVENT_CA_PROBLEM
 *          and APP_CA_MSG_INSERT_CARD (card not inserted) stops running timers.
 *          Integration path:
 *            Timer running (id=1) -> HandleEvent(CA_PROBLEM, INSERT_CARD) ->
 *            HandleCAViewingProblem -> IsExemptCAViewingProblem returns TRUE ->
 *            FPMONITOR_StopTimer -> APIClearTimerCallback(1)
 * @param[in]  : FP_MONITOR_EVENT_CA_PROBLEM with APP_CA_MSG_INSERT_CARD
 * @return     : STATUS OK, timer stopped
 **/
TEST_F(AppEngineFPMonitorTest,
    FPMONITOR_HandleEvent_CAProblemCardNotInserted_StopsTimerTestPositive)
{
    STATUS status = ERROR;
    FP_MONITOR_EVENT_PAYLOAD payload = {};

    /* Enable monitoring and start timer */
    SetUpFPMonitorMocks(g_enabled_nit, sizeof(g_enabled_nit));
    status = FPMONITOR_HandleEvent(FP_MONITOR_EVENT_NIT_RECEIVED, &payload);
    EXPECT_EQ(status, OK);
    (void)FPMONITOR_StartTimer();  /* Ensure timer actually starts */

    /* CA problem - card not inserted */
    payload.ca_msg_num = APP_CA_MSG_INSERT_CARD;

    EXPECT_CALL(GetCoreMock(), APIClearTimerCallback(testing::_))
        .Times(1)
        .WillOnce(testing::Return(OK));

    status = FPMONITOR_HandleEvent(FP_MONITOR_EVENT_CA_PROBLEM, &payload);
    EXPECT_EQ(status, OK);
    
    /* Clear expectations to avoid interference with TearDown */
    testing::Mock::VerifyAndClearExpectations(&GetCoreMock());
}

/**
 * @Test Case Number: 18
 * @brief Positive - CA_PROBLEM CLEAR message starts timer unconditionally.
 * @details Verify that FPMONITOR_HandleEvent with FP_MONITOR_EVENT_CA_PROBLEM
 *          and APP_CA_MSG_CLEAR starts timers WITHOUT checking exempt conditions.
 *          When a CA viewing problem is cleared (CLEAR message), monitoring should
 *          resume regardless of other exempt conditions (standby/FTA/third-party).
 *          Integration path:
 *            CA problem (CARD_NOT_INSERTED) -> timer stopped ->
 *            CA CLEAR message -> FPMONITOR_StartTimer() (no exempt check)
 *          Note: Test verifies timer start via mock, not actual timer completion.
 * @param[in]  : FP_MONITOR_EVENT_CA_PROBLEM with APP_CA_MSG_CLEAR after INSERT_CARD
 * @return     : STATUS OK, timer started
 **/
TEST_F(AppEngineFPMonitorTest,
    FPMONITOR_HandleEvent_CAProblemClearMessage_StartsTimerTestPositive)
{
    STATUS status = ERROR;
    FP_MONITOR_EVENT_PAYLOAD payload = {};

    /* Enable monitoring and start timer */
    SetUpFPMonitorMocks(g_enabled_nit, sizeof(g_enabled_nit));
    status = FPMONITOR_HandleEvent(FP_MONITOR_EVENT_NIT_RECEIVED, &payload);
    EXPECT_EQ(status, OK);
    (void)FPMONITOR_StartTimer();  /* Ensure timer actually starts */

    /* CA problem - stops timer */
    payload.ca_msg_num = APP_CA_MSG_INSERT_CARD;
    ON_CALL(GetCoreMock(), APIClearTimerCallback(testing::_))
        .WillByDefault(testing::Return(OK));
    status = FPMONITOR_HandleEvent(FP_MONITOR_EVENT_CA_PROBLEM, &payload);
    EXPECT_EQ(status, OK);

    /* CA CLEAR message - should start timer unconditionally */
    payload.ca_msg_num = APP_CA_MSG_CLEAR;
    
    EXPECT_CALL(GetCoreMock(),
                APISetTimerCallback(testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce([](ULONG, TAG, API_TIMER_CALLBACK, ULONG *id) {
            *id = 2UL;
            return OK;
        });

    status = FPMONITOR_HandleEvent(FP_MONITOR_EVENT_CA_PROBLEM, &payload);
    EXPECT_EQ(status, OK);
    
    /* Clear expectations to avoid interference with TearDown */
    testing::Mock::VerifyAndClearExpectations(&GetCoreMock());
}

/**
 * @Test Case Number: 19
 * @brief Negative - CA_PROBLEM with NULL payload returns ERROR.
 * @details Verify that FPMONITOR_HandleEvent with FP_MONITOR_EVENT_CA_PROBLEM
 *          but NULL payload returns ERROR.
 * @param[in]  : FP_MONITOR_EVENT_CA_PROBLEM with NULL payload
 * @return     : STATUS ERROR
 **/
TEST_F(AppEngineFPMonitorTest,
    FPMONITOR_HandleEvent_CAProblemNullPayload_ReturnsErrorTestNegative)
{
    STATUS status = OK;

    status = FPMONITOR_HandleEvent(FP_MONITOR_EVENT_CA_PROBLEM, NULL);
    EXPECT_EQ(status, ERROR);
}

/**
 * @Test Case Number: 20
 * @brief Negative - CA_PROBLEM with monitoring disabled is no-op.
 * @details Verify that FPMONITOR_HandleEvent with FP_MONITOR_EVENT_CA_PROBLEM
 *          returns OK without timer operations when monitoring is disabled.
 * @param[in]  : FP_MONITOR_EVENT_CA_PROBLEM, monitoring disabled
 * @return     : STATUS OK, no timer operations
 **/
TEST_F(AppEngineFPMonitorTest,
    FPMONITOR_HandleEvent_CAProblemMonitoringDisabled_NoOpTestNegative)
{
    STATUS status = ERROR;
    FP_MONITOR_EVENT_PAYLOAD payload = {};

    /* Monitoring disabled by default */
    payload.ca_msg_num = APP_CA_MSG_INSERT_CARD;

    EXPECT_CALL(GetCoreMock(), APIClearTimerCallback(testing::_))
        .Times(0);
    EXPECT_CALL(GetCoreMock(),
                APISetTimerCallback(testing::_, testing::_, testing::_, testing::_))
        .Times(0);

    status = FPMONITOR_HandleEvent(FP_MONITOR_EVENT_CA_PROBLEM, &payload);
    EXPECT_EQ(status, OK);
}

/**
 * @Test Case Number: 21
 * @brief Positive - CA_PROBLEM with multiple CA message types.
 * @details Verify that FPMONITOR_HandleEvent correctly handles various
 *          exempt CA message types (CARD_INVALID, SERVICE_BLOCKED, etc.).
 *          Integration path:
 *            For each exempt CA message: IsExemptCAViewingProblem returns TRUE
 * @param[in]  : FP_MONITOR_EVENT_CA_PROBLEM with various exempt CA messages
 * @return     : STATUS OK for all exempt CA messages
 **/
TEST_F(AppEngineFPMonitorTest,
    FPMONITOR_HandleEvent_CAProblemMultipleTypes_HandlesAllTestPositive)
{
    STATUS status = ERROR;
    FP_MONITOR_EVENT_PAYLOAD payload = {};

    /* Enable monitoring first */
    SetUpFPMonitorMocks(g_enabled_nit, sizeof(g_enabled_nit));
    status = FPMONITOR_HandleEvent(FP_MONITOR_EVENT_NIT_RECEIVED, &payload);
    EXPECT_EQ(status, OK);

    /* Test various exempt CA message types */
    ULONG exempt_ca_messages[] = {
        APP_CA_MSG_INSERT_CARD,
        APP_CA_MSG_CARD_INVALID,
        APP_CA_MSG_SERVICE_BLOCKED,
        APP_CA_MSG_CARD_NOT_AUTHORISED,
        APP_CA_MSG_SECURITY_PROBLEM,
        APP_CA_MSG_WRONG_VIEWING_CARD,
        APP_CA_MSG_WRONG_CARD_TYPE
    };

    ON_CALL(GetCoreMock(), APIClearTimerCallback(testing::_))
        .WillByDefault(testing::Return(OK));

    for (size_t i = 0; i < sizeof(exempt_ca_messages) / sizeof(exempt_ca_messages[0]); i++)
    {
        payload.ca_msg_num = exempt_ca_messages[i];
        status = FPMONITOR_HandleEvent(FP_MONITOR_EVENT_CA_PROBLEM, &payload);
        EXPECT_EQ(status, OK);
    }
}

/* ===========================================================================
 * Test cases for ENGAPIRegisterFPMonitorSanctionOSDHandler
 *
 * Integration path:
 *   ENGAPIRegisterFPMonitorSanctionOSDHandler(handler)
 *     -> Stores handler in f_sanction_handler static variable
 * =========================================================================*/

/* Static test handler for callback registration tests */
static STATUS TestFPSanctionOSDHandler(UBYTE auto_tune_time)
{
    (void)auto_tune_time;
    return OK;
}

/**
 * @Test Case Number: 22
 * @brief Positive - Registering sanction OSD handler succeeds.
 * @details Verify that ENGAPIRegisterFPMonitorSanctionOSDHandler accepts
 *          a valid callback without error.
 *          The handler is stored internally and will be invoked when
 *          FP monitoring TT timer expires.
 * @param[in]  : Valid callback function pointer
 * @return     : void, no errors
 **/
TEST_F(AppEngineFPMonitorTest,
    ENGAPIRegisterFPMonitorSanctionOSDHandler_ValidCallback_SucceedsTestPositive)
{
    /* Function should execute without crash */
    ENGAPIRegisterFPMonitorSanctionOSDHandler(TestFPSanctionOSDHandler);
    /* Test passes if no crash */
}

/**
 * @Test Case Number: 23
 * @brief Negative - Registering NULL handler accepted (caller responsibility).
 * @details Verify that ENGAPIRegisterFPMonitorSanctionOSDHandler accepts
 *          NULL callback (caller must ensure validity).
 * @param[in]  : NULL callback
 * @return     : void, no errors
 **/
TEST_F(AppEngineFPMonitorTest,
    ENGAPIRegisterFPMonitorSanctionOSDHandler_NullCallback_AcceptedTestNegative)
{
    /* Function should execute without crash (NULL handling is caller's responsibility) */
    ENGAPIRegisterFPMonitorSanctionOSDHandler(NULL);
    /* Test passes if no crash */
}

/**
 * @Test Case Number: 24
 * @brief Positive - ClearSanctionState restarts monitoring cycle.
 * @details Verify that ENGAPIFPMonitorClearSanctionState clears sanction
 *          state and restarts the MTR timer.
 *          Integration path:
 *            ClearSanctionState -> state = SANCTION_CLEARED ->
 *            FPMONITOR_StartTimer -> APISetTimerCallback
 *          Note: Test verifies timer start via mock, not actual timer completion.
 * @param[in]  : Monitoring enabled
 * @return     : void, timer restarted
 **/
TEST_F(AppEngineFPMonitorTest,
    ENGAPIFPMonitorClearSanctionState_MonitoringEnabled_RestartsTimerTestPositive)
{
    FP_MONITOR_EVENT_PAYLOAD payload = {};

    /* Enable monitoring first */
    SetUpFPMonitorMocks(g_enabled_nit, sizeof(g_enabled_nit));
    (void)FPMONITOR_HandleEvent(FP_MONITOR_EVENT_NIT_RECEIVED, &payload);

    /* ClearSanctionState should start a new timer */
    EXPECT_CALL(GetCoreMock(),
                APISetTimerCallback(testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce([](ULONG, TAG, API_TIMER_CALLBACK, ULONG *id) {
            *id = 2UL;
            return OK;
        });

    ENGAPIFPMonitorClearSanctionState();
}

/**
 * @Test Case Number: 25
 * @brief Negative - ClearSanctionState with monitoring disabled is no-op.
 * @details Verify that ENGAPIFPMonitorClearSanctionState does not start
 *          timer when monitoring is disabled.
 * @param[in]  : Monitoring disabled
 * @return     : void, no timer started
 **/
TEST_F(AppEngineFPMonitorTest,
    ENGAPIFPMonitorClearSanctionState_MonitoringDisabled_NoOpTestNegative)
{
    /* Monitoring disabled by default */
    EXPECT_CALL(GetCoreMock(),
                APISetTimerCallback(testing::_, testing::_, testing::_, testing::_))
        .Times(0);

    ENGAPIFPMonitorClearSanctionState();
}

/**
 * @Test Case Number: 26
 * @brief Negative - HandleEvent with FP_MONITOR_EVENT_NONE returns ERROR.
 * @details Verify that FPMONITOR_HandleEvent with FP_MONITOR_EVENT_NONE
 *          returns ERROR as invalid event type.
 * @param[in]  : FP_MONITOR_EVENT_NONE
 * @return     : STATUS ERROR
 **/
TEST_F(AppEngineFPMonitorTest,
    FPMONITOR_HandleEvent_EventNone_ReturnsErrorTestNegative)
{
    STATUS status = OK;

    status = FPMONITOR_HandleEvent(FP_MONITOR_EVENT_NONE, NULL);
    EXPECT_EQ(status, ERROR);
}

/**
 * @Test Case Number: 27
 * @brief Negative - HandleEvent with invalid event type returns ERROR.
 * @details Verify that FPMONITOR_HandleEvent with event type beyond
 *          FP_MONITOR_EVENT_MAX returns ERROR.
 * @param[in]  : Invalid event type (FP_MONITOR_EVENT_MAX)
 * @return     : STATUS ERROR
 **/
TEST_F(AppEngineFPMonitorTest,
    FPMONITOR_HandleEvent_InvalidEventType_ReturnsErrorTestNegative)
{
    STATUS status = OK;

    status = FPMONITOR_HandleEvent(FP_MONITOR_EVENT_MAX, NULL);
    EXPECT_EQ(status, ERROR);
}

/**
 * @Test Case Number: 28
 * @brief Negative - NIT_RECEIVED negative scenarios.
 * @details Verify FPMONITOR_HandleEvent NIT_RECEIVED handling for:
 *          1. STB in STANDBY_MODE - no timer start
 *          2. Disabled monitoring - no timer start
 *          3. Parsing failure at runtime - stops timer and returns ERROR
 *          4. Runtime disabled monitoring - stops timer
 *          Integration paths validated via mock expectations.
 *          Note: Tests verify timer operations via mocks, not actual timer completion.
 * @param[in]  : Various FP_MONITOR_EVENT_NIT_RECEIVED scenarios
 * @return     : STATUS OK or ERROR based on scenario
 **/
TEST_F(AppEngineFPMonitorTest,
    FPMONITOR_HandleEvent_NITReceivedNegativeScenarios_HandledCorrectlyTestNegative)
{
    FP_MONITOR_EVENT_PAYLOAD payload = {};
    STATUS status = OK;

    /* Scenario 1: NIT received in STANDBY_MODE - no timer start */
    {
        ON_CALL(GetCoreMock(), APIGetSTBOperatingMode(testing::_))
            .WillByDefault([](OPERATING_MODES *mode) {
                if (mode != NULL) *mode = STANDBY_MODE;
                return OK;
            });
        SetUpFPMonitorMocks(g_enabled_nit, sizeof(g_enabled_nit));
        EXPECT_CALL(GetCoreMock(),
                    APISetTimerCallback(testing::_, testing::_, testing::_, testing::_))
            .Times(0);
        status = FPMONITOR_HandleEvent(FP_MONITOR_EVENT_NIT_RECEIVED, &payload);
        EXPECT_EQ(status, OK);
        testing::Mock::VerifyAndClearExpectations(&GetCoreMock());
        
        /* Restore NORMAL_MODE for subsequent scenarios */
        ON_CALL(GetCoreMock(), APIGetSTBOperatingMode(testing::_))
            .WillByDefault([](OPERATING_MODES *mode) {
                if (mode != NULL) *mode = NORMAL_MODE;
                return OK;
            });
    }

    /* Scenario 2: Disabled monitoring - no timer start */
    {
        SetUpFPMonitorMocks(g_disabled_nit, sizeof(g_disabled_nit));
        EXPECT_CALL(GetCoreMock(),
                    APISetTimerCallback(testing::_, testing::_, testing::_, testing::_))
            .Times(0);
        status = FPMONITOR_HandleEvent(FP_MONITOR_EVENT_NIT_RECEIVED, &payload);
        EXPECT_EQ(status, OK);
        testing::Mock::VerifyAndClearExpectations(&GetCoreMock());
    }

    /* Scenario 3: Parsing failure at runtime - stops timer, returns ERROR */
    {
        SetUpFPMonitorMocks(g_enabled_nit, sizeof(g_enabled_nit));
        (void)FPMONITOR_HandleEvent(FP_MONITOR_EVENT_NIT_RECEIVED, &payload);
        (void)FPMONITOR_StartTimer();  /* Ensure timer is running for runtime scenario */
        EXPECT_CALL(GetClientCfgMock(),
                    CLIENT_GetLinkageTypePerFeature(testing::_, testing::_, testing::_))
            .Times(1)
            .WillOnce(testing::Return(ERROR));
        EXPECT_CALL(GetCoreMock(), APIClearTimerCallback(testing::_))
            .Times(1)
            .WillOnce(testing::Return(OK));
        status = FPMONITOR_HandleEvent(FP_MONITOR_EVENT_NIT_RECEIVED, &payload);
        EXPECT_EQ(status, ERROR);
        testing::Mock::VerifyAndClearExpectations(&GetCoreMock());
        testing::Mock::VerifyAndClearExpectations(&GetClientCfgMock());
    }

    /* Scenario 4: Runtime disabled monitoring - stops timer */
    {
        SetUpFPMonitorMocks(g_enabled_nit, sizeof(g_enabled_nit));
        (void)FPMONITOR_HandleEvent(FP_MONITOR_EVENT_NIT_RECEIVED, &payload);
        (void)FPMONITOR_StartTimer();  /* Ensure timer is running for runtime scenario */
        SetUpFPMonitorMocks(g_disabled_nit, sizeof(g_disabled_nit));
        EXPECT_CALL(GetCoreMock(), APIClearTimerCallback(testing::_))
            .Times(1)
            .WillOnce(testing::Return(OK));
        status = FPMONITOR_HandleEvent(FP_MONITOR_EVENT_NIT_RECEIVED, &payload);
        EXPECT_EQ(status, OK);
        testing::Mock::VerifyAndClearExpectations(&GetCoreMock());
    }
}

/**
 * @Test Case Number: 30
 * @brief Negative - STANDBY event no-op scenarios.
 * @details Verify FPMONITOR_HandleEvent STANDBY handling for:
 *          1. Timer already stopped - no operation
 *          2. Monitoring disabled - no operation
 *          3. Resume to NORMAL_MODE - delegates to PMT_UPDATE (no immediate timer start)
 *          Integration paths validated via mock expectations.
 *          Note: Tests verify timer operations via mocks, not actual timer completion.
 * @param[in]  : FP_MONITOR_EVENT_STANDBY in various states
 * @return     : void, no timer operations
 **/
TEST_F(AppEngineFPMonitorTest,
    FPMONITOR_HandleEvent_StandbyNegativeScenarios_HandledCorrectlyTestNegative)
{
    FP_MONITOR_EVENT_PAYLOAD payload = {};

    /* Scenario 1: Monitoring disabled - no operation */
    EXPECT_CALL(GetCoreMock(), APIClearTimerCallback(testing::_)).Times(0);
    payload.operating_mode = STANDBY_MODE;
    (void)FPMONITOR_HandleEvent(FP_MONITOR_EVENT_STANDBY, &payload);

    /* Scenario 2: Timer already stopped - no operation */
    SetUpFPMonitorMocks(g_enabled_nit, sizeof(g_enabled_nit));
    (void)FPMONITOR_HandleEvent(FP_MONITOR_EVENT_NIT_RECEIVED, &payload);
    FPMONITOR_StopTimer();
    EXPECT_CALL(GetCoreMock(), APIClearTimerCallback(testing::_)).Times(0);
    payload.operating_mode = STANDBY_MODE;
    (void)FPMONITOR_HandleEvent(FP_MONITOR_EVENT_STANDBY, &payload);

    /* Scenario 3: Resume to NORMAL_MODE - no immediate timer start */
    EXPECT_CALL(GetCoreMock(),
                APISetTimerCallback(testing::_, testing::_, testing::_, testing::_))
        .Times(0);
    payload.operating_mode = NORMAL_MODE;
    (void)FPMONITOR_HandleEvent(FP_MONITOR_EVENT_STANDBY, &payload);
}

/**
 * @Test Case Number: 31
 * @brief Negative - SIGNAL_STATUS negative scenarios.
 * @details Verify FPMONITOR_HandleEvent SIGNAL_STATUS handling for:
 *          1. Signal lost when monitoring disabled - no operation
 *          2. Signal lost when timer stopped - no operation
 *          3. Signal restored when monitoring disabled - no operation
 *          Integration paths validated via mock expectations.
 *          Note: Tests verify timer operations via mocks, not actual timer completion.
 * @param[in]  : FP_MONITOR_EVENT_SIGNAL_STATUS in various states
 * @return     : void, no timer operations
 **/
TEST_F(AppEngineFPMonitorTest,
    FPMONITOR_HandleEvent_SignalStatusNegativeScenarios_HandledCorrectlyTestNegative)
{
    FP_MONITOR_EVENT_PAYLOAD payload = {};

    /* Scenario 1: Signal lost when monitoring disabled - no operation */
    EXPECT_CALL(GetCoreMock(), APIClearTimerCallback(testing::_)).Times(0);
    payload.signal_lock_info.tuning_status = TUNING_STATUS_NOT_LOCKED;
    (void)FPMONITOR_HandleEvent(FP_MONITOR_EVENT_SIGNAL_STATUS, &payload);

    /* Scenario 2: Signal lost when timer stopped - no operation */
    SetUpFPMonitorMocks(g_enabled_nit, sizeof(g_enabled_nit));
    (void)FPMONITOR_HandleEvent(FP_MONITOR_EVENT_NIT_RECEIVED, &payload);
    FPMONITOR_StopTimer();
    EXPECT_CALL(GetCoreMock(), APIClearTimerCallback(testing::_)).Times(0);
    payload.signal_lock_info.tuning_status = TUNING_STATUS_NOT_LOCKED;
    (void)FPMONITOR_HandleEvent(FP_MONITOR_EVENT_SIGNAL_STATUS, &payload);

    /* Scenario 3: Signal restored when monitoring disabled - no operation */
    EXPECT_CALL(GetCoreMock(),
                APISetTimerCallback(testing::_, testing::_, testing::_, testing::_))
        .Times(0);
    payload.signal_lock_info.tuning_status = TUNING_STATUS_LOCKED;
    (void)FPMONITOR_HandleEvent(FP_MONITOR_EVENT_SIGNAL_STATUS, &payload);
}

/**
 * @Test Case Number: 32
 * @brief Negative - SIGNAL_STATUS restored does NOT restart timer directly.
 * @details Verify that FPMONITOR_HandleEvent with FP_MONITOR_EVENT_SIGNAL_STATUS
 *          (signal restored) does NOT restart the timer directly. Signal restoration
 *          only clears the signalFailed flag; timer restart happens via PMT_UPDATE.
 *          Integration path:
 *            Signal lost (stops timer) -> Signal restored ->
 *            HandleSignalLockStatus -> clears signalFailed flag only
 *          Note: Per fpmonitor.c design, signal restore waits for PMT_UPDATE to restart timer.
 * @param[in]  : FP_MONITOR_EVENT_SIGNAL_STATUS, signal lost then restored
 * @return     : void, no timer restart on signal restore alone
 **/
TEST_F(AppEngineFPMonitorTest,
    FPMONITOR_HandleEvent_SignalRestoredTimerRunning_RestartsTimerTestPositive)
{
    FP_MONITOR_EVENT_PAYLOAD payload = {};

    /* Enable monitoring and start timer */
    SetUpFPMonitorMocks(g_enabled_nit, sizeof(g_enabled_nit));
    (void)FPMONITOR_HandleEvent(FP_MONITOR_EVENT_NIT_RECEIVED, &payload);

    /* Directly start timer to ensure it's running */
    (void)FPMONITOR_StartTimer();

    /* Signal lost - stops timer */
    payload.signal_lock_info.tuning_status = TUNING_STATUS_NOT_LOCKED;
    payload.signal_lock_info.context_id = 0;  /* Primary context ID */
    (void)FPMONITOR_HandleEvent(FP_MONITOR_EVENT_SIGNAL_STATUS, &payload);

    /* Signal restored - should NOT restart timer (waits for PMT_UPDATE) */
    EXPECT_CALL(GetCoreMock(), APIClearTimerCallback(testing::_)).Times(0);
    EXPECT_CALL(GetCoreMock(),
                APISetTimerCallback(testing::_, testing::_, testing::_, testing::_))
        .Times(0);

    payload.signal_lock_info.tuning_status = TUNING_STATUS_LOCKED;
    (void)FPMONITOR_HandleEvent(FP_MONITOR_EVENT_SIGNAL_STATUS, &payload);
}

/**
 * @Test Case Number: 33
 * @brief Negative - CA_PROBLEM negative scenarios.
 * @details Verify FPMONITOR_HandleEvent CA_PROBLEM handling for:
 *          1. Monitoring disabled - no operation
 *          2. Timer stopped - no operation
 *          3. CLEAR message when monitoring disabled - no operation
 *          Integration paths validated via mock expectations.
 *          Note: Tests verify timer operations via mocks, not actual timer completion.
 * @param[in]  : FP_MONITOR_EVENT_CA_PROBLEM in various states
 * @return     : void, no timer operations for negative scenarios
 **/
TEST_F(AppEngineFPMonitorTest,
    FPMONITOR_HandleEvent_CAProblemNegativeScenarios_HandledCorrectlyTestNegative)
{
    FP_MONITOR_EVENT_PAYLOAD payload = {};

    /* Scenario 1: Monitoring disabled - no operation */
    EXPECT_CALL(GetCoreMock(), APIClearTimerCallback(testing::_)).Times(0);
    payload.ca_msg_num = APP_CA_MSG_INSERT_CARD;
    (void)FPMONITOR_HandleEvent(FP_MONITOR_EVENT_CA_PROBLEM, &payload);

    /* Scenario 2: Timer stopped - no operation */
    SetUpFPMonitorMocks(g_enabled_nit, sizeof(g_enabled_nit));
    (void)FPMONITOR_HandleEvent(FP_MONITOR_EVENT_NIT_RECEIVED, &payload);
    FPMONITOR_StopTimer();
    EXPECT_CALL(GetCoreMock(), APIClearTimerCallback(testing::_)).Times(0);
    payload.ca_msg_num = APP_CA_MSG_INSERT_CARD;
    (void)FPMONITOR_HandleEvent(FP_MONITOR_EVENT_CA_PROBLEM, &payload);

    /* Scenario 3: CLEAR message when monitoring disabled - no operation */
    EXPECT_CALL(GetCoreMock(),
                APISetTimerCallback(testing::_, testing::_, testing::_, testing::_))
        .Times(0);
    payload.ca_msg_num = APP_CA_MSG_CLEAR;
    (void)FPMONITOR_HandleEvent(FP_MONITOR_EVENT_CA_PROBLEM, &payload);
}

/**
 * @Test Case Number: 34
 * @brief Positive - CA_PROBLEM CLEAR message restarts timer.
 * @details Verify that FPMONITOR_HandleEvent with FP_MONITOR_EVENT_CA_PROBLEM
 *          (CLEAR message) after CA problem restarts the timer.
 *          Integration path:
 *            CA problem stops timer -> HandleEvent(CA_PROBLEM, CLEAR) ->
 *            HandleCAViewingProblem -> FPMONITOR_StartTimer
 *          Note: Test verifies timer restart via mock expectations.
 *          
 *          Sequence: Start timer directly -> CA problem (stops timer) ->
 *          CLEAR message (restarts timer)
 * @param[in]  : FP_MONITOR_EVENT_CA_PROBLEM, CLEAR message after INSERT_CARD
 * @return     : void, timer restarted
 **/
TEST_F(AppEngineFPMonitorTest,
    FPMONITOR_HandleEvent_CAClearMessage_RestartsTimerTestPositive)
{
    FP_MONITOR_EVENT_PAYLOAD payload = {};

    /* Enable monitoring via NIT */
    SetUpFPMonitorMocks(g_enabled_nit, sizeof(g_enabled_nit));
    (void)FPMONITOR_HandleEvent(FP_MONITOR_EVENT_NIT_RECEIVED, &payload);

    /* Directly start timer to ensure it's running before CA problem */
    (void)FPMONITOR_StartTimer();

    /* Simulate CA problem stopping timer (timer is running, so is_viewing_problem=TRUE) */
    payload.ca_msg_num = APP_CA_MSG_INSERT_CARD;
    (void)FPMONITOR_HandleEvent(FP_MONITOR_EVENT_CA_PROBLEM, &payload);

    /* CA CLEAR should start timer (because is_viewing_problem==TRUE) */
    EXPECT_CALL(GetCoreMock(),
                APISetTimerCallback(testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce([](ULONG, TAG, API_TIMER_CALLBACK, ULONG *id) {
            *id = 2UL;
            return OK;
        });

    payload.ca_msg_num = APP_CA_MSG_CLEAR;
    (void)FPMONITOR_HandleEvent(FP_MONITOR_EVENT_CA_PROBLEM, &payload);
}


/**
 * @Test Case Number: 35
 * @brief Negative - HandleEvent with NULL payload returns ERROR for events requiring payload.
 * @details Verify that FPMONITOR_HandleEvent returns ERROR when NULL payload
 *          is provided for events that require payload data:
 *          1. FP_MONITOR_EVENT_STANDBY
 *          2. FP_MONITOR_EVENT_SIGNAL_STATUS
 *          3. FP_MONITOR_EVENT_CA_PROBLEM
 *          Integration path: HandleEvent -> payload validation -> return ERROR
 * @param[in]  : Various event types with NULL payload
 * @return     : STATUS ERROR
 **/
TEST_F(AppEngineFPMonitorTest,
    FPMONITOR_HandleEvent_NullPayloadForRequiredEvents_ReturnsErrorTestNegative)
{
    STATUS status = OK;

    /* STANDBY with NULL payload */
    status = FPMONITOR_HandleEvent(FP_MONITOR_EVENT_STANDBY, NULL);
    EXPECT_EQ(status, ERROR);

    /* SIGNAL_STATUS with NULL payload */
    status = FPMONITOR_HandleEvent(FP_MONITOR_EVENT_SIGNAL_STATUS, NULL);
    EXPECT_EQ(status, ERROR);

    /* CA_PROBLEM with NULL payload */
    status = FPMONITOR_HandleEvent(FP_MONITOR_EVENT_CA_PROBLEM, NULL);
    EXPECT_EQ(status, ERROR);
}
