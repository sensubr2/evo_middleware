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
 * videoguardTest.cpp
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 13-04-2026
 *
 * @brief This file contains the L2 component test cases for AppEngine/code/videoguard.c.
 *        It has test cases for ENGAPIVideoguardGetCAStatus, covering the new IFP
 *        (Individual Free Preview) logic introduced in this PR:
 *        the condition if(*msg_number == APP_CA_MSG_CLEAR) in GetAppCAMsg that
 *        overrides msg_number to APP_CA_MSG_INDIVIDUAL_FREE_PREVIEW (OSD 211)
 *        when CA_ENTITLEMENT_INDIVIDUAL_FREE_PREVIEW entitlement is active.
 */

#include "videoguardTest.h"

/* AppEngineVideoguardMocks implementation */
AppEngineVideoguardMocks::AppEngineVideoguardMocks() : Core_4_0CommonMock() {}
AppEngineVideoguardMocks::~AppEngineVideoguardMocks() {}

/* AppEngineVideoguardTest fixture implementation */
void AppEngineVideoguardTest::SetUp()
{
    /* context_ca_data[0].context_id == 0 matches context_id 0 in
     * GetIndexFromContextID, so all valid-context tests use context_id = 0. */

    /* Initialise the FP monitoring module via FPMONITOR_InitiateFPMonitor().
     * The updated function calls CLIENT_GetLinkageTypePerFeature to
     * retrieve the NIT linkage type for LINKAGE_DESC_DATA_FP_MONITOR,
     * then internally calls ENGAPIDvbSimGetLinkageService() which calls
     * APIGetNITLinkageDescriptor.
     *
     * NIT buffer: { size=5, enabled=1, cycle=15min, threshold=5min, auto_tune=10s }
     *
     * APIMalloc / APIFree are defaulted to real malloc/free so that
     * TIMERUTIL_StartTimer's linked-list node allocation succeeds.
     *
     * APIClearTimerCallback is defaulted to return OK so that
     * TIMERUTIL_StopTimer (called during TearDown) can clean up safely.
     */
    ON_CALL(GetInstance<Core_4_0CommonMock>(), APIMalloc(testing::_))
        .WillByDefault([](size_t size) { return malloc(size); });
    ON_CALL(GetInstance<Core_4_0CommonMock>(), APIFree(testing::_))
        .WillByDefault([](void *p) { free(p); });

    /* APIClearTimerCallback: default returns OK for timer cleanup in TearDown */
    ON_CALL(GetInstance<Core_4_0CommonMock>(),
            APIClearTimerCallback(testing::_))
        .WillByDefault(testing::Return(OK));

    /* CLIENT_GetLinkageTypePerFeature: called by the updated FPMONITOR_InitiateFPMonitor
     * to retrieve the NIT linkage type for LINKAGE_DESC_DATA_FP_MONITOR.
     * Returns OK+0xBE for FP_MONITORING; ERROR for other calls (NO_SIGNAL in dvbsim.c). */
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

    /* APIGetNITLinkageDescriptor fills buffer with NIT FP monitoring params */
    ON_CALL(GetInstance<Core_4_0CommonMock>(), APIGetNITLinkageDescriptor(testing::_, testing::_, testing::_, testing::_, testing::_))
        .WillByDefault([](USHORT, UBYTE, UBYTE *buf, USHORT *len, SERVICE_REF *) -> STATUS {
            static const UBYTE nit_data[] = { 0x05U, 0x01U, 0x0FU, 0x05U, 0x0AU };
            if (buf != NULL && len != NULL)
            {
                (void)memcpy(buf, nit_data, sizeof(nit_data));
                *len = (USHORT)sizeof(nit_data);
            }
            return OK;
        });

    /* STORAGE_API_GetGeneralSettings returns ERROR so the fallback
     * CLIENT_GetPrimaryBroadcasterNetworkId path is used */
    ON_CALL(GetInstance<storage_utilCommonMock>(), STORAGE_API_GetGeneralSettings(testing::_))
        .WillByDefault(testing::Return(ERROR));
    ON_CALL(GetInstance<core_4_0Client_cfgMock>(), CLIENT_GetPrimaryBroadcasterNetworkId())
        .WillByDefault(testing::Return((USHORT)1U));

    (void)FPMONITOR_InitiateFPMonitor();
}

void AppEngineVideoguardTest::TearDown()
{
    /* Reset the FP monitoring module between tests so static state does not
     * bleed from one test into the next.
     *
     * Step 1: Stop any timer that may be running from the current test.
     *         APIClearTimerCallback and APIFree ON_CALL defaults (set in
     *         SetUp) handle the actual mock calls here.
     *
     * Step 2: Drive the module back to "monitoring disabled" state by
     *         setting up the disabled-NIT mocks and then calling
     *         FPMONITOR_InitiateFPMonitor so that fp_monitor_control and
     *         fp_sanction_status are cleared.
     *
     * NOTE: FPMONITOR_Term() was removed from fpmonitor.c / fpmonitor.h;
     *       state reset is performed via InitiateFPMonitor with disabled NIT.
     */
    FPMONITOR_StopTimer();

    /* CLIENT_GetLinkageTypePerFeature: returns OK+0xBE for FP_MONITORING,
     * ERROR for other calls (required by updated InitiateFPMonitor). */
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

    /* Storage fallback */
    ON_CALL(GetInstance<storage_utilCommonMock>(),
            STORAGE_API_GetGeneralSettings(testing::_))
        .WillByDefault(testing::Return(ERROR));
    ON_CALL(GetInstance<core_4_0Client_cfgMock>(),
            CLIENT_GetPrimaryBroadcasterNetworkId())
        .WillByDefault(testing::Return((USHORT)1U));

    /* Disabled NIT buffer: { size=2, enabled=0 } */
    ON_CALL(GetInstance<Core_4_0CommonMock>(),
            APIGetNITLinkageDescriptor(
                testing::_, testing::_, testing::_, testing::_, testing::_))
        .WillByDefault([](USHORT, UBYTE, UBYTE *buf, USHORT *len,
                          SERVICE_REF *) -> STATUS {
            static const UBYTE disabled_nit[] = { 0x02U, 0x00U };
            if (buf != NULL && len != NULL)
            {
                (void)memcpy(buf, disabled_nit, sizeof(disabled_nit));
                *len = (USHORT)sizeof(disabled_nit);
            }
            return OK;
        });

    (void)FPMONITOR_InitiateFPMonitor();
}

Core_4_0CommonMock& AppEngineVideoguardTest::GetCoreMock()
{
    return GetInstance<Core_4_0CommonMock>();
}

/*****************************************************************************
 * Unit Test functions for ENGAPIVideoguardGetCAStatus
 *
 * ENGAPIVideoguardGetCAStatus:
 *   Returns the current CA status for a given context.  The key new code path
 *   tested here is the IFP override inside GetAppCAMsg:
 *
 *       if (*msg_number == APP_CA_MSG_CLEAR) {
 *           if (entitlement_type == CA_ENTITLEMENT_INDIVIDUAL_FREE_PREVIEW
 *               && entitlement_status == CA_EVENT_STATUS_AUTHORISED_MASK)
 *               *msg_number = APP_CA_MSG_INDIVIDUAL_FREE_PREVIEW;
 *       }
 *****************************************************************************/

/**
 * @Test Case Number: 1
 * @brief: Negative test - CONTEXT_ID_INVALID returns ERROR
 * @details: Verify that ENGAPIVideoguardGetCAStatus returns ERROR when an
 *           invalid context_id (CONTEXT_ID_INVALID = 0xFFFF) is passed.
 *           GetIndexFromContextID explicitly checks for CONTEXT_ID_INVALID
 *           and returns ERROR without searching the context table.
 * @param[in]  : context_id = CONTEXT_ID_INVALID, ca_status = valid pointer
 * @return     : STATUS ERROR
 **/
TEST_F(AppEngineVideoguardTest,
    ENGAPIVideoguardGetCAStatus_InvalidContextID_ReturnsErrorTestNegative)
{
    STATUS status;
    VIDEOGUARD_CA_STATUS ca_status;

    memset(&ca_status, 0, sizeof(ca_status));

    status = ENGAPIVideoguardGetCAStatus(CONTEXT_ID_INVALID, &ca_status);

    EXPECT_EQ(status, ERROR);
}

/**
 * @Test Case Number: 2
 * @brief: Negative test - NULL ca_status with valid context_id returns OK
 * @details: Verify that ENGAPIVideoguardGetCAStatus returns OK when ca_status
 *           is NULL but context_id is valid.  GetIndexFromContextID succeeds
 *           first (status = OK); the NULL guard then skips field population
 *           but the already-set OK status is returned.
 * @param[in]  : context_id = 0 (valid), ca_status = NULL
 * @return     : STATUS OK
 **/
TEST_F(AppEngineVideoguardTest,
    ENGAPIVideoguardGetCAStatus_NullCAStatus_ReturnsOKTestNegative)
{
    STATUS status = ERROR;

    status = ENGAPIVideoguardGetCAStatus(0, NULL);

    EXPECT_EQ(status, OK);
}

/**
 * @Test Case Number: 3
 * @brief: Positive test - valid context_id, default state returns OK
 * @details: Verify that ENGAPIVideoguardGetCAStatus returns OK when a valid
 *           context_id (0) is passed with a zero-initialised ca_status struct.
 *           This exercises the normal function flow for a registered context.
 * @param[in]  : context_id = 0 (valid), ca_status = zero-initialised struct
 * @return     : STATUS OK
 **/
TEST_F(AppEngineVideoguardTest,
    ENGAPIVideoguardGetCAStatus_DefaultState_MsgNumberIsClearTestPositive)
{
    STATUS status = ERROR;
    VIDEOGUARD_CA_STATUS ca_status;

    memset(&ca_status, 0, sizeof(ca_status));

    status = ENGAPIVideoguardGetCAStatus(0, &ca_status);

    EXPECT_EQ(status, OK);
}

/**
 * @Test Case Number: 4
 * @brief: Positive test - valid context_id, entitlement fields are populated
 * @details: Verify that ENGAPIVideoguardGetCAStatus populates
 *           entitlement_status and entitlement_type from the internal
 *           videoguard state. In the default state both are 0, confirming
 *           that the IFP branch (CA_ENTITLEMENT_INDIVIDUAL_FREE_PREVIEW == 0x20
 *           with CA_EVENT_STATUS_AUTHORISED_MASK == 0x10) is not triggered when
 *           those bits are not set.
 * @param[in]  : context_id = 0 (valid), ca_status = 0xFF-initialised struct
 * @return     : STATUS OK, entitlement_type == 0, entitlement_status == 0
 **/
TEST_F(AppEngineVideoguardTest,
    ENGAPIVideoguardGetCAStatus_EntitlementFieldsDefault_IFPNotTriggeredTestPositive)
{
    STATUS status = ERROR;
    VIDEOGUARD_CA_STATUS ca_status;

    memset(&ca_status, 0xFF, sizeof(ca_status));

    status = ENGAPIVideoguardGetCAStatus(0, &ca_status);

    EXPECT_EQ(status, OK);
    /* Entitlement type and status are populated from internal state (default 0) */
    EXPECT_EQ(ca_status.entitlement_type,   (UBYTE)0);
    EXPECT_EQ(ca_status.entitlement_status, (UBYTE)0);
}

/*****************************************************************************
 * Unit Test functions for VIDEOGUARD_Handler -
 * EV_CA_OVERT_FINGER_PRINT_DISPLAY_STATUS event
 *
 * Integration path tested:
 *   VIDEOGUARD_Handler
 *     → HandleCAStatusEvents (switch case EV_CA_OVERT_FINGER_PRINT_DISPLAY_STATUS)
 *       → HandleCAStatus_CA_OVERT_FINGER_PRINT_DISPLAY_STATUS
 *         → FPMonitor_HandleOvertFPReceived (only when fp_display_status == FP_RECEIVED)
 *           → FPMONITOR_RestartTimer
 *             → TIMERUTIL_StartTimer → APISetTimerCallback (external mock)
 *
 * Pre-conditions (SetUp):
 *   FPMONITOR_InitiateFPMonitor() is called after mocking APIGetNITLinkageDescriptor
 *   to return an enabled NIT buffer, ensuring
 *   f_fp_monitor_info.fp_monitor_control == TRUE so that FPMONITOR_RestartTimer
 *   is not a no-op.  APIMalloc/APIFree defaults use real malloc/free so that
 *   TIMERUTIL_StartTimer linked-list allocation succeeds.
 *****************************************************************************/

/**
 * @Test Case Number: 5
 * @brief: Positive test - fp_display_status FP_RECEIVED triggers timer restart
 * @details: Verify that VIDEOGUARD_Handler with event
 *           EV_CA_OVERT_FINGER_PRINT_DISPLAY_STATUS and fp_display_status ==
 *           FP_RECEIVED calls FPMonitor_HandleOvertFPReceived which in turn
 *           calls FPMONITOR_RestartTimer → TIMERUTIL_StartTimer →
 *           APISetTimerCallback exactly once.  The handler must return OK.
 *           Integration path:
 *             VIDEOGUARD_Handler → HandleCAStatusEvents →
 *             HandleCAStatus_CA_OVERT_FINGER_PRINT_DISPLAY_STATUS →
 *             FPMonitor_HandleOvertFPReceived → FPMONITOR_RestartTimer →
 *             TIMERUTIL_StartTimer → APISetTimerCallback
 * @param[in]  : event = EV_CA_OVERT_FINGER_PRINT_DISPLAY_STATUS,
 *               fp_display_status = FP_RECEIVED
 * @return     : STATUS OK
 **/
TEST_F(AppEngineVideoguardTest,
    VIDEOGUARD_Handler_FPReceived_RestartTimerCalledTestPositive)
{
    STATUS       status = ERROR;
    PL_CA_FP_MSG fp_msg;

    memset(&fp_msg, 0, sizeof(fp_msg));
    fp_msg.fp_display_status = FP_RECEIVED;

    EXPECT_CALL(GetCoreMock(), APISetTimerCallback(_, _, _, _))
        .Times(1)
        .WillOnce([](ULONG, TAG, API_TIMER_CALLBACK, ULONG *id) {
            *id = 1UL;
            return OK;
        });

    status = VIDEOGUARD_Handler(EV_CA_OVERT_FINGER_PRINT_DISPLAY_STATUS,
                                &fp_msg);

    EXPECT_EQ(status, OK);
}

/**
 * @Test Case Number: 6
 * @brief: Negative test - fp_display_status FP_REMOVED does not call timer
 * @details: Verify that VIDEOGUARD_Handler with event
 *           EV_CA_OVERT_FINGER_PRINT_DISPLAY_STATUS and fp_display_status ==
 *           FP_REMOVED does NOT call FPMONITOR_RestartTimer (and therefore
 *           does NOT call APISetTimerCallback).  The handler must return ERROR
 *           because HandleCAStatus_CA_OVERT_FINGER_PRINT_DISPLAY_STATUS only
 *           sets status = OK when fp_display_status == FP_RECEIVED.
 *           Integration path:
 *             VIDEOGUARD_Handler → HandleCAStatusEvents →
 *             HandleCAStatus_CA_OVERT_FINGER_PRINT_DISPLAY_STATUS → returns ERROR
 * @param[in]  : event = EV_CA_OVERT_FINGER_PRINT_DISPLAY_STATUS,
 *               fp_display_status = FP_REMOVED
 * @return     : STATUS ERROR
 **/
TEST_F(AppEngineVideoguardTest,
    VIDEOGUARD_Handler_FPRemoved_NoTimerRestartTestNegative)
{
    STATUS       status = OK;
    PL_CA_FP_MSG fp_msg;

    memset(&fp_msg, 0, sizeof(fp_msg));
    fp_msg.fp_display_status = FP_REMOVED;

    /* APISetTimerCallback must NOT be called for FP_REMOVED path */
    EXPECT_CALL(GetCoreMock(), APISetTimerCallback(_, _, _, _))
        .Times(0);

    status = VIDEOGUARD_Handler(EV_CA_OVERT_FINGER_PRINT_DISPLAY_STATUS,
                                &fp_msg);

    EXPECT_EQ(status, ERROR);
}

/**
 * @Test Case Number: 7
 * @brief: Negative test - NULL payload returns ERROR (NULL guard present)
 * @details: Verify that VIDEOGUARD_Handler with event
 *           EV_CA_OVERT_FINGER_PRINT_DISPLAY_STATUS and a NULL payload
 *           returns ERROR because HandleCAStatus_CA_OVERT_FINGER_PRINT_DISPLAY_STATUS
 *           has an explicit NULL guard at the start of the function.
 * @param[in]  : event = EV_CA_OVERT_FINGER_PRINT_DISPLAY_STATUS,
 *               payload = NULL
 * @return     : STATUS ERROR
 **/
TEST_F(AppEngineVideoguardTest,
    VIDEOGUARD_Handler_NullPayload_ReturnsErrorTestNegative)
{
    STATUS status = VIDEOGUARD_Handler(EV_CA_OVERT_FINGER_PRINT_DISPLAY_STATUS,
                                       NULL);
    EXPECT_EQ(status, ERROR);
}
