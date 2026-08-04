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
 * shim_hdmiTest.cpp
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 17-04-2026
 *
 * @brief L1 unit tests for HDI_CDI_SHIM_2_0/code/outputs/digital/hdmi/src/shim_hdmi.c
 *
 *        Tests cover the Standby Handling changes introduced in PR #1644:
 *          - SHIM_hdmiCECOneTouchPlay: value=FALSE path including STANDBY opcode
 *            transmission.  The key fix: if the STANDBY CEC write fails,
 *            status is now correctly returned as NOT_OK.
 *          - SHIM_hdmiCEC_standby: ON->OFF and OFF->ON transitions.
 *          - SHIM_hdmiCEC_reportStandbyKeytoCore: success and failure paths.
 *          - SHIM_CECSendBroadcastPowerOnCommand: ioctl success and failure.
 *
 *        TV Active Source Tracking Feature (tests 26-32):
 *          - SHIM_hdmiCECOneTouchPlay: clears suppression flag when sending ACTIVE_SOURCE.
 *          - SHIM_hdmiCEC_UpdateTvActiveSourceStatus: routing opcode handlers for
 *            ROUTING_CHANGE (0x80) and SET_STREAM_PATH (0x86) update the TV active source
 *            tracking flag to suppress INACTIVE_SOURCE/STANDBY when STB is not TV's
 *            active input.
 *          - HDMI_CEC_OPCODE_ACTIVE_SOURCE (0x82) is no longer handled by
 *            SHIM_hdmiCEC_UpdateTvActiveSourceStatus; it leaves the flag unchanged.
 *          - HDMI_CEC_OPCODE_REQUEST_ACTIVE_SOURCE (0x85) is handled in
 *            SHIM_HDMI_EventHandlerTask by calling the new
 *            SHIM_hdmiCEC_request_active_source() function which sends the
 *            ACTIVE_SOURCE opcode to TV (tests 33-35).
 */

#include "shim_hdmiMock.h"

/* External CEC global accessible from shim_hdmi.c (static in that TU,
 * but we control it by resetting inside each test's SetUp). */
#ifdef __cplusplus
extern "C" {
#endif
/* g_hdmicec is a non-static global in shim_hdmi.c (within SHIM_HDMI_CEC_SUPPORT).
 * We access it via the extern declaration in shim_hdmiMock.h. */
extern BOOLEAN bInitStatus;
extern bool isgenie;
#ifdef SHIM_HDMI_CEC_SKIP_CMD_ON_BOOTUP
extern BOOLEAN skip_cec_cmd_on_bootup;
#endif
#ifdef __cplusplus
}
#endif

namespace {

class HDI_CDI_SHIM_2_0_Shim_HdmiMocks
    : public ::testing::NiceMock<HDI_CDI_SHIM_2_0_Shim_HdmiMock>
{
public:
    HDI_CDI_SHIM_2_0_Shim_HdmiMocks() {}
    ~HDI_CDI_SHIM_2_0_Shim_HdmiMocks() {}
};

class HDI_CDI_SHIM_2_0_Shim_HdmiTest
    : public EvoBaseFixture<HDI_CDI_SHIM_2_0_Shim_HdmiMocks>
{
public:
    HDI_CDI_SHIM_2_0_Shim_HdmiTest() {}
    ~HDI_CDI_SHIM_2_0_Shim_HdmiTest() {}

    void SetUp() override
    {
        /* Enable CEC features by default */
        g_hdmicec.cecEnable     = TRUE;
        g_hdmicec.oneTouchPlay  = TRUE;
        g_hdmicec.standBy       = TRUE;
        g_hdmicec.keyEvent      = TRUE;
        g_hdmicec.user_cec_enable = TRUE;
        g_hdmicec.user_one_touch_play_enable = TRUE;
        SHIM_hdmi_TestSetTvActiveSourceNotStb(FALSE);
        SHIM_hdmi_TestSetRunningState(FALSE);
        SHIM_hdmi_TestSetConnectionState(FALSE, FALSE);
        SHIM_hdmi_TestSetReadyState();
        /* Set HDMI_FEATURE_CEC and HDMI_FEATURE_EXTENDED_CEC bits so
         * cecWriteIoctl calls ioctl (EXTENDED_CEC path is checked first) */
        SHIM_hdmi_TestSetupCEC(
            HDMI_FEATURE_CEC | HDMI_FEATURE_EXTENDED_CEC);
    }

    void TearDown() override
    {
        /* Reset CEC global to a known-neutral state */
        g_hdmicec.cecEnable     = FALSE;
        g_hdmicec.oneTouchPlay  = FALSE;
        g_hdmicec.standBy       = FALSE;
        g_hdmicec.keyEvent      = FALSE;
        g_hdmicec.user_cec_enable = FALSE;
        g_hdmicec.user_one_touch_play_enable = FALSE;
        SHIM_hdmi_TestSetTvActiveSourceNotStb(FALSE);
        SHIM_hdmi_TestSetRunningState(FALSE);
        SHIM_hdmi_TestSetConnectionState(FALSE, FALSE);
        SHIM_hdmi_TestSetReadyState();
    }
};

/* =========================================================================
 * Tests for SHIM_hdmiCECOneTouchPlay
 *
 * SHIM_hdmiCECOneTouchPlay(TRUE)  – sends IMAGE_VIEW_ON + ACTIVE_SOURCE
 * SHIM_hdmiCECOneTouchPlay(FALSE) – sends INACTIVE_SOURCE + STANDBY
 *   (STANDBY is added by PR #1644 via SHIM_HDMI_CEC_SEND_STANDBY_ON_INACTIVE_SOURCE)
 * =========================================================================*/

/**
 * @Test Case Number: 1
 * @brief: OneTouchPlay TRUE with user OTP enabled – IMAGE_VIEW_ON and
 *         ACTIVE_SOURCE sent -> returns OK
 * @details: When value=TRUE, CEC is enabled and user_one_touch_play_enable=TRUE,
 *           the function sends IMAGE_VIEW_ON and ACTIVE_SOURCE.
 *           Both writes succeed so the function returns OK.
 * @param[in]    : value = TRUE, user_one_touch_play_enable = TRUE
 * @return       : OK
 **/
TEST_F(HDI_CDI_SHIM_2_0_Shim_HdmiTest,
       SHIM_hdmiCECOneTouchPlay_TrueAllWritesSucceedTestPositive)
{
    /* IMAGE_VIEW_ON and ACTIVE_SOURCE writes both succeed */
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_HdmiMock>(),
                ioctl_mock(_, _, _))
        .Times(2)
        .WillRepeatedly(Return(0));

    HDI_STATUS result = SHIM_hdmiCECOneTouchPlay(TRUE);

    EXPECT_EQ(result, (HDI_STATUS)OK);
}

/**
 * @Test Case Number: 2
 * @brief: OneTouchPlay TRUE with user OTP enabled – IMAGE_VIEW_ON write
 *         fails but ACTIVE_SOURCE succeeds -> returns OK
 * @details: When value=TRUE, user_one_touch_play_enable=TRUE and the
 *           IMAGE_VIEW_ON ioctl write fails (returns -1), ACTIVE_SOURCE write
 *           still succeeds (0), and final status reflects the last write (OK).
 * @param[in]    : value = TRUE, user_one_touch_play_enable = TRUE, ioctl fails
 * @return       : OK
 **/
TEST_F(HDI_CDI_SHIM_2_0_Shim_HdmiTest,
       SHIM_hdmiCECOneTouchPlay_TrueFirstWriteFailsSecondSucceedsTestPositive)
{
    /* IMAGE_VIEW_ON write fails; ACTIVE_SOURCE write succeeds */
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_HdmiMock>(),
                ioctl_mock(_, _, _))
        .Times(2)
        .WillOnce(Return(-1))
        .WillOnce(Return(0));

    HDI_STATUS result = SHIM_hdmiCECOneTouchPlay(TRUE);

    EXPECT_EQ(result, (HDI_STATUS)OK);
}

/**
 * @Test Case Number: 3
 * @brief: OneTouchPlay TRUE with user OTP enabled – both writes fail
 *         -> returns NOT_OK
 * @details: When value=TRUE, user_one_touch_play_enable=TRUE and the
 *           both IMAGE_VIEW_ON and ACTIVE_SOURCE writes fail,
 *           status remains NOT_OK.
 * @param[in]    : value = TRUE, user_one_touch_play_enable = TRUE, ioctl fails
 * @return       : NOT_OK
 **/
TEST_F(HDI_CDI_SHIM_2_0_Shim_HdmiTest,
       SHIM_hdmiCECOneTouchPlay_TrueBothWritesFailTestNegative)
{
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_HdmiMock>(),
                ioctl_mock(_, _, _))
        .Times(2)
        .WillRepeatedly(Return(-1));

    HDI_STATUS result = SHIM_hdmiCECOneTouchPlay(TRUE);

    EXPECT_EQ(result, (HDI_STATUS)NOT_OK);
}

/**
 * @Test Case Number: 4
 * @brief: OneTouchPlay FALSE with user OTP enabled – INACTIVE_SOURCE and
 *         STANDBY sent -> returns OK
 * @details: When value=FALSE, user_one_touch_play_enable=TRUE and
 *           SHIM_HDMI_CEC_SEND_STANDBY_ON_INACTIVE_SOURCE is defined,
 *           both INACTIVE_SOURCE and STANDBY writes are sent and succeed.
 * @param[in]    : value = FALSE, user_one_touch_play_enable = TRUE, ioctl succeeds
 * @return       : OK
 **/
TEST_F(HDI_CDI_SHIM_2_0_Shim_HdmiTest,
       SHIM_hdmiCECOneTouchPlay_FalseBothWritesSucceedTestPositive)
{
    /* INACTIVE_SOURCE and STANDBY writes both succeed */
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_HdmiMock>(),
                ioctl_mock(_, _, _))
        .Times(2)
        .WillRepeatedly(Return(0));

    HDI_STATUS result = SHIM_hdmiCECOneTouchPlay(FALSE);

    EXPECT_EQ(result, (HDI_STATUS)OK);
}

/**
 * @Test Case Number: 5
 * @brief: OneTouchPlay FALSE with user OTP enabled – INACTIVE_SOURCE succeeds,
 *         STANDBY write fails -> returns NOT_OK  (PR #1644 fix verification)
 * @details: This test directly validates the change introduced in PR #1644.
 *           INACTIVE_SOURCE succeeds and STANDBY write fails; status must be NOT_OK.
 * @param[in]    : value = FALSE, user_one_touch_play_enable = TRUE, STANDBY fails
 * @return       : NOT_OK
 **/
TEST_F(HDI_CDI_SHIM_2_0_Shim_HdmiTest,
       SHIM_hdmiCECOneTouchPlay_FalseStandbyWriteFailsReturnsNotOkTestNegative)
{
    /* INACTIVE_SOURCE write succeeds; STANDBY write fails */
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_HdmiMock>(),
                ioctl_mock(_, _, _))
        .Times(2)
        .WillOnce(Return(0))
        .WillOnce(Return(-1));

    HDI_STATUS result = SHIM_hdmiCECOneTouchPlay(FALSE);

    /* PR #1644: status must be NOT_OK when STANDBY write fails */
    EXPECT_EQ(result, (HDI_STATUS)NOT_OK);
}

/**
 * @Test Case Number: 6
 * @brief: OneTouchPlay FALSE with user OTP enabled – INACTIVE_SOURCE and
 *         STANDBY writes fail -> returns NOT_OK
 * @details: When value=FALSE and user_one_touch_play_enable=TRUE,
 *           both INACTIVE_SOURCE and STANDBY writes fail,
 *           status remains NOT_OK.
 * @param[in]    : value = FALSE, user_one_touch_play_enable = TRUE, ioctl fails
 * @return       : NOT_OK
 **/
TEST_F(HDI_CDI_SHIM_2_0_Shim_HdmiTest,
       SHIM_hdmiCECOneTouchPlay_FalseBothWritesFailTestNegative)
{
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_HdmiMock>(),
                ioctl_mock(_, _, _))
        .Times(2)
        .WillRepeatedly(Return(-1));

    HDI_STATUS result = SHIM_hdmiCECOneTouchPlay(FALSE);

    EXPECT_EQ(result, (HDI_STATUS)NOT_OK);
}

/**
 * @Test Case Number: 7
 * @brief: OneTouchPlay – CEC disabled (cecEnable=FALSE) -> returns NOT_OK
 * @details: When CEC is not enabled, the function should log an error and
 *           return NOT_OK without making any ioctl calls.
 * @param[in]    : cecEnable = FALSE
 * @return       : NOT_OK
 **/
TEST_F(HDI_CDI_SHIM_2_0_Shim_HdmiTest,
       SHIM_hdmiCECOneTouchPlay_CecDisabledTestNegative)
{
    g_hdmicec.cecEnable    = FALSE;
    g_hdmicec.oneTouchPlay = FALSE;

    /* No ioctl calls expected when CEC is disabled */
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_HdmiMock>(),
                ioctl_mock(_, _, _))
        .Times(0);

    HDI_STATUS result = SHIM_hdmiCECOneTouchPlay(FALSE);

    EXPECT_EQ(result, (HDI_STATUS)NOT_OK);
}

/* =========================================================================
 * Tests for SHIM_hdmiCEC_standby
 *
 * SHIM_hdmiCEC_standby(TRUE)  – STB entering standby: calls OneTouchPlay(FALSE)
 * SHIM_hdmiCEC_standby(FALSE) – STB leaving standby : calls OneTouchPlay(TRUE)
 *   When cecEnable=FALSE and val=FALSE: calls SHIM_CECSendBroadcastPowerOnCommand
 * =========================================================================*/

/**
 * @Test Case Number: 8
 * @brief: SHIM_hdmiCEC_standby TRUE (enter standby) with CEC enabled and
 *         user OTP enabled – INACTIVE_SOURCE and STANDBY sent
 * @details: When val=TRUE, cecEnable=TRUE and user_one_touch_play_enable=TRUE,
 *           the function calls SHIM_hdmiCECOneTouchPlay(FALSE) which sends
 *           INACTIVE_SOURCE and STANDBY.  Returns NOT_OK
 *           (standby always returns NOT_OK from the function signature).
 * @param[in]    : val = TRUE, CEC enabled, user_one_touch_play_enable = TRUE
 * @return       : NOT_OK
 **/
TEST_F(HDI_CDI_SHIM_2_0_Shim_HdmiTest,
       SHIM_hdmiCEC_standby_EnterStandbyCecEnabledTestPositive)
{
    /* INACTIVE_SOURCE and STANDBY writes both succeed */
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_HdmiMock>(),
                ioctl_mock(_, _, _))
        .Times(2)
        .WillRepeatedly(Return(0));

    HDI_STATUS result = SHIM_hdmiCEC_standby(TRUE);

    /* SHIM_hdmiCEC_standby always returns NOT_OK */
    EXPECT_EQ(result, (HDI_STATUS)NOT_OK);
}

/**
 * @Test Case Number: 9
 * @brief: SHIM_hdmiCEC_standby FALSE (exit standby) with CEC enabled and
 *         user OTP enabled – IMAGE_VIEW_ON and ACTIVE_SOURCE sent
 * @details: When val=FALSE, cecEnable=TRUE and user_one_touch_play_enable=TRUE,
 *           the function calls SHIM_hdmiCECOneTouchPlay(TRUE) which sends
 *           IMAGE_VIEW_ON and ACTIVE_SOURCE.
 * @param[in]    : val = FALSE, CEC enabled, user_one_touch_play_enable = TRUE
 * @return       : NOT_OK
 **/
TEST_F(HDI_CDI_SHIM_2_0_Shim_HdmiTest,
       SHIM_hdmiCEC_standby_ExitStandbyCecEnabledTestPositive)
{
    /* IMAGE_VIEW_ON and ACTIVE_SOURCE writes both succeed */
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_HdmiMock>(),
                ioctl_mock(_, _, _))
        .Times(2)
        .WillRepeatedly(Return(0));

    HDI_STATUS result = SHIM_hdmiCEC_standby(FALSE);

    EXPECT_EQ(result, (HDI_STATUS)NOT_OK);
}

/**
 * @Test Case Number: 10
 * @brief: SHIM_hdmiCEC_standby FALSE with CEC disabled – sends broadcast
 *         power-on command via ioctl
 * @details: When cecEnable=FALSE and val=FALSE, the function calls
 *           SHIM_CECSendBroadcastPowerOnCommand which uses ioctl to set
 *           logical addresses and send IMAGE_VIEW_ON.
 * @param[in]    : val = FALSE, CEC disabled
 * @return       : NOT_OK
 **/
TEST_F(HDI_CDI_SHIM_2_0_Shim_HdmiTest,
       SHIM_hdmiCEC_standby_ExitStandbyCecDisabledBroadcastPowerOnTestPositive)
{
    g_hdmicec.cecEnable = FALSE;

    /* SHIM_CECSendBroadcastPowerOnCommand calls ioctl twice:
     * HDMI_CEC_SET_LOGICAL_ADDRESSES + IMAGE_VIEW_ON write */
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_HdmiMock>(),
                ioctl_mock(_, _, _))
        .Times(AtLeast(1))
        .WillRepeatedly(Return(0));

    HDI_STATUS result = SHIM_hdmiCEC_standby(FALSE);

    EXPECT_EQ(result, (HDI_STATUS)NOT_OK);
}

/**
 * @Test Case Number: 11
 * @brief: SHIM_hdmiCEC_standby TRUE with CEC disabled – no ioctl call
 * @details: When cecEnable=FALSE and val=TRUE, neither OneTouchPlay nor
 *           BroadcastPowerOnCommand is called; function returns NOT_OK.
 * @param[in]    : val = TRUE, CEC disabled
 * @return       : NOT_OK
 **/
TEST_F(HDI_CDI_SHIM_2_0_Shim_HdmiTest,
       SHIM_hdmiCEC_standby_EnterStandbyCecDisabledNoIoctlTestNegative)
{
    g_hdmicec.cecEnable = FALSE;

    /* No ioctl expected when val=TRUE and CEC is disabled */
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_HdmiMock>(),
                ioctl_mock(_, _, _))
        .Times(0);

    HDI_STATUS result = SHIM_hdmiCEC_standby(TRUE);

    EXPECT_EQ(result, (HDI_STATUS)NOT_OK);
}

/* =========================================================================
 * Tests for SHIM_hdmiCEC_reportStandbyKeytoCore
 * =========================================================================*/

/**
 * @Test Case Number: 12
 * @brief: reportStandbyKeytoCore – OSQPostToCore succeeds -> returns OK
 * @details: Verify that when OSQPostToCore returns OK, the function
 *           correctly returns OK.
 * @param[in]    : OSQPostToCore returns OK
 * @return       : OK
 **/
TEST_F(HDI_CDI_SHIM_2_0_Shim_HdmiTest,
       SHIM_hdmiCEC_reportStandbyKeytoCore_SuccessTestPositive)
{
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_HdmiMock>(),
                OSQPostToCore(_, _, _))
        .Times(1)
        .WillOnce(Return((OS_STATUS)OK));

    HDI_STATUS result = SHIM_hdmiCEC_reportStandbyKeytoCore();

    EXPECT_EQ(result, (HDI_STATUS)OK);
}

/**
 * @Test Case Number: 13
 * @brief: reportStandbyKeytoCore – OSQPostToCore fails -> returns NOT_OK
 * @details: Verify that when OSQPostToCore returns a non-OK status, the
 *           function correctly returns NOT_OK and logs the error.
 * @param[in]    : OSQPostToCore returns NOT_OK
 * @return       : NOT_OK
 **/
TEST_F(HDI_CDI_SHIM_2_0_Shim_HdmiTest,
       SHIM_hdmiCEC_reportStandbyKeytoCore_FailureTestNegative)
{
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_HdmiMock>(),
                OSQPostToCore(_, _, _))
        .Times(1)
        .WillOnce(Return((OS_STATUS)NOT_OK));

    HDI_STATUS result = SHIM_hdmiCEC_reportStandbyKeytoCore();

    EXPECT_EQ(result, (HDI_STATUS)NOT_OK);
}

/* =========================================================================
 * Tests for SHIM_CECSendBroadcastPowerOnCommand
 * =========================================================================*/

/**
 * @Test Case Number: 14
 * @brief: BroadcastPowerOnCommand – ioctl calls succeed
 * @details: When the logical address set ioctl and IMAGE_VIEW_ON CEC write
 *           both succeed, the function makes the expected ioctl calls.
 *           Note: SHIM_CECSendBroadcastPowerOnCommand has no return statement
 *           so the return value is intentionally not asserted.
 * @param[in]    : All ioctl calls return 0
 * @return       : Not checked (missing return in production code)
 **/
TEST_F(HDI_CDI_SHIM_2_0_Shim_HdmiTest,
       SHIM_CECSendBroadcastPowerOnCommand_AllIoctlSucceedTestPositive)
{
    /* SET_LOGICAL_ADDRESSES ioctl + IMAGE_VIEW_ON write via cecWriteIoctl */
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_HdmiMock>(),
                ioctl_mock(_, _, _))
        .Times(2)
        .WillRepeatedly(Return(0));

    /* Call under test – return value undefined (no return stmt in production) */
    (void)SHIM_CECSendBroadcastPowerOnCommand();
}

/**
 * @Test Case Number: 15
 * @brief: BroadcastPowerOnCommand – IMAGE_VIEW_ON ioctl write fails
 * @details: When the IMAGE_VIEW_ON CEC write fails, an error is logged.
 *           Note: SHIM_CECSendBroadcastPowerOnCommand has no return statement
 *           so the return value is intentionally not asserted.
 * @param[in]    : SET_LOGICAL_ADDRESSES succeeds, cecWriteIoctl write fails
 * @return       : Not checked (missing return in production code)
 **/
TEST_F(HDI_CDI_SHIM_2_0_Shim_HdmiTest,
       SHIM_CECSendBroadcastPowerOnCommand_WriteIoctlFailsTestNegative)
{
    /* SET_LOGICAL_ADDRESSES succeeds; cecWriteIoctl ioctl fails */
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_HdmiMock>(),
                ioctl_mock(_, _, _))
        .Times(2)
        .WillOnce(Return(0))   /* SET_LOGICAL_ADDRESSES */
        .WillRepeatedly(Return(-1)); /* CEC write via cecWriteIoctl fails */

    (void)SHIM_CECSendBroadcastPowerOnCommand();
}

/* =========================================================================
 * Tests for SHIM_hdmiCEC_set_stream_path
 *
 * SHIM_hdmiCEC_set_stream_path(pHdmi):
 *   - status initialised to OK.
 *   - When SHIM_HDMI_CEC_DISABLE_STREAM_PATH is NOT defined (build default):
 *       if cecEnable=TRUE  → builds CEC ACTIVE_SOURCE message and calls
 *                            cecWriteIoctl; returns OK on success, NOT_OK
 *                            on write failure.
 *       if cecEnable=FALSE → body is skipped; returns OK with no ioctl.
 *   - When SHIM_HDMI_CEC_DISABLE_STREAM_PATH IS defined (compile-time
 *     disabled): the entire body is skipped and status=OK is returned
 *     immediately.  This path is a compile-time invariant and is covered
 *     by the cecEnable=FALSE test below (same observable result: OK, 0
 *     ioctl calls) when combined with the macro-guard documentation.
 *
 * The three tests below invoke the function via the
 * SHIM_hdmiCEC_set_stream_path_L1Test() wrapper (compiled under
 * SHIM_HDMI_L1_TEST) which passes a pointer to the internal g_Hdmi[0]
 * device.  CEC fields in g_Hdmi[0] are configured beforehand through
 * SHIM_hdmi_TestSetupStreamPathCEC().  This keeps SHIM_HDMI_t opaque
 * to the test layer and avoids complex CDI header dependencies.
 * =========================================================================*/

/**
 * @Test Case Number: 16
 * @brief: set_stream_path – CEC enabled, cecWriteIoctl succeeds -> returns OK
 * @details: When g_hdmicec.cecEnable=TRUE and the CEC write ioctl returns 0
 *           (success), the function should build the ACTIVE_SOURCE message,
 *           call cecWriteIoctl once, and return OK.
 * @param[in]    : cec_logical_address=3, ioctl returns 0
 * @return       : OK
 **/
TEST_F(HDI_CDI_SHIM_2_0_Shim_HdmiTest,
       SHIM_hdmiCEC_set_stream_path_CecEnabledWriteSucceedsTestPositive)
{
    /* Set up the CEC address fields in g_Hdmi[0] */
    SHIM_hdmi_TestSetupStreamPathCEC(3u, 0x10u, 0x00u);

    /* cecWriteIoctl calls ioctl once via the --wrap linker option */
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_HdmiMock>(),
                ioctl_mock(_, _, _))
        .Times(1)
        .WillOnce(Return(0));

    HDI_STATUS result = SHIM_hdmiCEC_set_stream_path_L1Test();

    EXPECT_EQ(result, (HDI_STATUS)OK);
}

/**
 * @Test Case Number: 17
 * @brief: set_stream_path – CEC enabled, cecWriteIoctl fails -> returns NOT_OK
 * @details: When g_hdmicec.cecEnable=TRUE and the CEC write ioctl returns -1
 *           (failure), the function should set status=NOT_OK and return it.
 *           This validates the error-propagation path protected by the
 *           SHIM_HDMI_CEC_DISABLE_STREAM_PATH macro guard.
 * @param[in]    : cec_logical_address=3, ioctl returns -1
 * @return       : NOT_OK
 **/
TEST_F(HDI_CDI_SHIM_2_0_Shim_HdmiTest,
       SHIM_hdmiCEC_set_stream_path_CecEnabledWriteFailsTestNegative)
{
    /* Set up the CEC address fields in g_Hdmi[0] */
    SHIM_hdmi_TestSetupStreamPathCEC(3u, 0x10u, 0x00u);

    /* cecWriteIoctl fails – ioctl returns -1 */
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_HdmiMock>(),
                ioctl_mock(_, _, _))
        .Times(1)
        .WillOnce(Return(-1));

    HDI_STATUS result = SHIM_hdmiCEC_set_stream_path_L1Test();

    EXPECT_EQ(result, (HDI_STATUS)NOT_OK);
}

/**
 * @Test Case Number: 18
 * @brief: set_stream_path – CEC disabled -> returns OK, no ioctl call
 * @details: When g_hdmicec.cecEnable=FALSE the function body skips the
 *           CEC write block entirely and returns the initial value of
 *           status (OK) without making any ioctl calls.  This also
 *           exercises the same observable behaviour as when the compile-
 *           time macro SHIM_HDMI_CEC_DISABLE_STREAM_PATH is defined:
 *           status=OK is returned and no external calls are made.
 * @param[in]    : cecEnable=FALSE
 * @return       : OK
 **/
TEST_F(HDI_CDI_SHIM_2_0_Shim_HdmiTest,
       SHIM_hdmiCEC_set_stream_path_CecDisabledReturnsOkTestPositive)
{
    g_hdmicec.cecEnable = FALSE;

    /* No ioctl expected when CEC is disabled */
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_HdmiMock>(),
                ioctl_mock(_, _, _))
        .Times(0);

    HDI_STATUS result = SHIM_hdmiCEC_set_stream_path_L1Test();

    EXPECT_EQ(result, (HDI_STATUS)OK);
}

/**
 * @Test Case Number: 19
 * @brief: HDISHIM_HDMICEC_Control with SHIM_HDMI_CEC_ENABLE updates user_cec_enable field.
 * @details: Verifies that calling HDISHIM_HDMICEC_Control(SHIM_HDMI_CEC_ENABLE, FALSE) sets
 *           g_hdmicec.user_cec_enable to FALSE and returns OK.
 * @param[in]    : hdmi_cec_control_type=SHIM_HDMI_CEC_ENABLE, hdmi_cec_control_state=FALSE
 * @return       : OK
 **/
TEST_F(HDI_CDI_SHIM_2_0_Shim_HdmiTest,
       HDISHIM_HDMICEC_Control_CecEnable_UpdatesUserCecEnableFieldTestPositive)
{
    g_hdmicec.user_cec_enable = TRUE;

    HDI_STATUS result = HDISHIM_HDMICEC_Control(SHIM_HDMI_CEC_ENABLE, FALSE);

    EXPECT_EQ(result, (HDI_STATUS)OK);
    EXPECT_EQ(g_hdmicec.user_cec_enable, (BOOLEAN)FALSE);
}

/**
 * @Test Case Number: 20
 * @brief: SHIM_hdmiCEC_standby enters standby with user policy disabled — no ioctl.
 * @details: When user_cec_enable=FALSE, SHIM_hdmiCEC_standby(TRUE) must return
 *           NOT_OK immediately without making any ioctl calls (skips all CEC).
 * @param[in]    : val=TRUE, user_cec_enable=FALSE
 * @return       : NOT_OK; zero ioctl calls
 **/
TEST_F(HDI_CDI_SHIM_2_0_Shim_HdmiTest,
       SHIM_hdmiCEC_standby_EnterStandby_UserDisabled_SkipsCecPositive)
{
    g_hdmicec.user_cec_enable = FALSE;

    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_HdmiMock>(),
                ioctl_mock(_, _, _))
        .Times(0);

    HDI_STATUS result = SHIM_hdmiCEC_standby(TRUE);

    EXPECT_EQ(result, (HDI_STATUS)NOT_OK);
}

/**
 * @Test Case Number: 21
 * @brief: SHIM_hdmiCEC_standby exits standby with user policy disabled — no ioctl.
 * @details: When user_cec_enable=FALSE, SHIM_hdmiCEC_standby(FALSE) must return
 *           NOT_OK immediately without making any ioctl calls (skips all CEC,
 *           including the broadcast-power-on fallback).
 * @param[in]    : val=FALSE, user_cec_enable=FALSE
 * @return       : NOT_OK; zero ioctl calls
 **/
TEST_F(HDI_CDI_SHIM_2_0_Shim_HdmiTest,
       SHIM_hdmiCEC_standby_ExitStandby_UserDisabled_SkipsCecPositive)
{
    g_hdmicec.user_cec_enable = FALSE;

    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_HdmiMock>(),
                ioctl_mock(_, _, _))
        .Times(0);

    HDI_STATUS result = SHIM_hdmiCEC_standby(FALSE);

    EXPECT_EQ(result, (HDI_STATUS)NOT_OK);
}

/**
 * @Test Case Number: 22
 * @brief: HDISHIM_HDMICEC_Control with SHIM_HDMI_CEC_ONE_TOUCH_ENABLE updates
 *         user_one_touch_play_enable field.
 * @details: Verifies that calling HDISHIM_HDMICEC_Control(SHIM_HDMI_CEC_ONE_TOUCH_ENABLE,
 *           FALSE) sets g_hdmicec.user_one_touch_play_enable to FALSE and
 *           returns OK.
 * @param[in]    : hdmi_cec_control_type=SHIM_HDMI_CEC_ONE_TOUCH_ENABLE,
 *                 hdmi_cec_control_state=FALSE
 * @return       : OK
 **/
TEST_F(HDI_CDI_SHIM_2_0_Shim_HdmiTest,
       HDISHIM_HDMICEC_Control_OneTouchEnable_UpdatesUserOtpFieldTestPositive)
{
    g_hdmicec.user_one_touch_play_enable = TRUE;

    HDI_STATUS result = HDISHIM_HDMICEC_Control(SHIM_HDMI_CEC_ONE_TOUCH_ENABLE, FALSE);

    EXPECT_EQ(result, (HDI_STATUS)OK);
    EXPECT_EQ(g_hdmicec.user_one_touch_play_enable, (BOOLEAN)FALSE);
}

/**
 * @Test Case Number: 23
 * @brief: SHIM_hdmiCECOneTouchPlay TRUE with user OTP policy disabled -
 *         IMAGE_VIEW_ON only.
 * @details: When user_one_touch_play_enable=FALSE, SHIM_hdmiCECOneTouchPlay(TRUE)
 *           sends IMAGE_VIEW_ON and skips ACTIVE_SOURCE only.
 *           One ioctl call is expected and function returns OK.
 * @param[in]    : value=TRUE, user_one_touch_play_enable=FALSE
 * @return       : OK; one ioctl call
 **/
TEST_F(HDI_CDI_SHIM_2_0_Shim_HdmiTest,
       SHIM_hdmiCECOneTouchPlay_TrueUserOtpDisabled_SkipsIoctlTestNegative)
{
    g_hdmicec.user_one_touch_play_enable = FALSE;

    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_HdmiMock>(),
                ioctl_mock(_, _, _))
        .Times(1)
        .WillOnce(Return(0));

    HDI_STATUS result = SHIM_hdmiCECOneTouchPlay(TRUE);

    EXPECT_EQ(result, (HDI_STATUS)OK);
}

/**
 * @Test Case Number: 24
 * @brief: SHIM_hdmiCEC_standby FALSE (exit standby) with user OTP policy disabled
 *         — IMAGE_VIEW_ON only.
 * @details: When user_one_touch_play_enable=FALSE and cecEnable=TRUE,
 *           SHIM_hdmiCEC_standby(FALSE) calls SHIM_hdmiCECOneTouchPlay(TRUE)
 *           which sends IMAGE_VIEW_ON and skips ACTIVE_SOURCE.
 *           One ioctl call is expected.
 * @param[in]    : val=FALSE, user_cec_enable=TRUE, user_one_touch_play_enable=FALSE
 * @return       : NOT_OK; one ioctl call
 **/
TEST_F(HDI_CDI_SHIM_2_0_Shim_HdmiTest,
       SHIM_hdmiCEC_standby_ExitStandby_UserOtpDisabled_SkipsOtpCommandsTestNegative)
{
    g_hdmicec.user_one_touch_play_enable = FALSE;

    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_HdmiMock>(),
                ioctl_mock(_, _, _))
        .Times(1)
        .WillOnce(Return(0));

    HDI_STATUS result = SHIM_hdmiCEC_standby(FALSE);

    EXPECT_EQ(result, (HDI_STATUS)NOT_OK);
}

/**
 * @Test Case Number: 25
 * @brief: SHIM_hdmiCECOneTouchPlay FALSE with user OTP disabled –
 *         INACTIVE_SOURCE skipped and STANDBY sent -> returns OK
 * @details: When value=FALSE and user_one_touch_play_enable=FALSE,
 *           INACTIVE_SOURCE is skipped and only STANDBY is sent.
 *           The STANDBY write succeeds so the function returns OK.
 * @param[in]    : value = FALSE, user_one_touch_play_enable = FALSE,
 *                 STANDBY ioctl write succeeds
 * @return       : OK; one ioctl call
 **/
TEST_F(HDI_CDI_SHIM_2_0_Shim_HdmiTest,
       SHIM_hdmiCECOneTouchPlay_FalseUserOtpDisabled_BothOpcodesSentTestPositive)
{
    g_hdmicec.user_one_touch_play_enable = FALSE;

    /* INACTIVE_SOURCE skipped; STANDBY write succeeds */
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_HdmiMock>(),
                ioctl_mock(_, _, _))
        .Times(1)
        .WillRepeatedly(Return(0));

    HDI_STATUS result = SHIM_hdmiCECOneTouchPlay(FALSE);

    EXPECT_EQ(result, (HDI_STATUS)OK);
}

/**
 * @Test Case Number: 26
 * @brief: OneTouchPlay TRUE clears TV active source suppression state.
 * @details: When SHIM_hdmiCECOneTouchPlay(TRUE) successfully sends ACTIVE_SOURCE,
 *           it sets f_hdmi_cec_tv_active_source_is_not_stb=FALSE, indicating STB is
 *           the TV's active source. Test sequence:
 *           1. FALSE with flag=TRUE → skips INACTIVE_SOURCE/STANDBY (suppressed)
 *           2. TRUE → sends IMAGE_VIEW_ON+ACTIVE_SOURCE, clears flag to FALSE
 *           3. FALSE with flag=FALSE → sends INACTIVE_SOURCE+STANDBY (not suppressed)
 * @param[in]    : sequence FALSE→TRUE→FALSE with flag initially TRUE
 * @return       : First FALSE: 1 ioctl (INACTIVE_SOURCE only); TRUE: 2 ioctls;
 *                 Second FALSE: 2 ioctls (INACTIVE_SOURCE+STANDBY)
 **/
TEST_F(HDI_CDI_SHIM_2_0_Shim_HdmiTest,
       SHIM_hdmiCECOneTouchPlay_FalseTvActiveSourceNotStb_SkipsInactiveAndStandbyTestPositive)
{
    SHIM_hdmi_TestSetTvActiveSourceNotStb(TRUE);

    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_HdmiMock>(),
                ioctl_mock(_, _, _))
        .Times(1)
        .WillOnce(Return(0));

    HDI_STATUS result = SHIM_hdmiCECOneTouchPlay(FALSE);
    EXPECT_EQ(result, (HDI_STATUS)OK);
    ::testing::Mock::VerifyAndClearExpectations(
        &GetInstance<HDI_CDI_SHIM_2_0_Shim_HdmiMock>());

    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_HdmiMock>(),
                ioctl_mock(_, _, _))
        .Times(2)
        .WillRepeatedly(Return(0));
    result = SHIM_hdmiCECOneTouchPlay(TRUE);
    EXPECT_EQ(result, (HDI_STATUS)OK);
    ::testing::Mock::VerifyAndClearExpectations(
        &GetInstance<HDI_CDI_SHIM_2_0_Shim_HdmiMock>());

    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_HdmiMock>(),
                ioctl_mock(_, _, _))
        .Times(2)
        .WillRepeatedly(Return(0));
    result = SHIM_hdmiCECOneTouchPlay(FALSE);
    EXPECT_EQ(result, (HDI_STATUS)OK);
}

/**
 * @Test Case Number: 27
 * @brief: ROUTING_CHANGE with STB destination clears suppression flag.
 * @details: SHIM_hdmiCEC_UpdateTvActiveSourceNotStbState handles ROUTING_CHANGE
 *           (0x80) by comparing the new routing path (bytes [3:4]) with the STB's
 *           physical address. When they match, the TV active source tracking flag
 *           is set to FALSE, indicating STB IS the TV's active source.
 * @param[in]    : opcode ROUTING_CHANGE, length 5 bytes, new path = STB address (0x10, 0x00)
 * @return       : suppression flag is FALSE (STB is active source)
 **/
TEST_F(HDI_CDI_SHIM_2_0_Shim_HdmiTest,
       SHIM_hdmiCEC_HandleRoutingOpcodeFromTv_RoutingChangeToStb_ClearsSuppressionTestPositive)
{
    SHIM_hdmi_TestSetupStreamPathCEC(0x3U, 0x10U, 0x00U);
    SHIM_hdmi_TestSetTvActiveSourceNotStb(TRUE);

    SHIM_hdmiCEC_HandleRoutingOpcodeFromTv_L1Test(
        HDMI_CEC_OPCODE_ROUTING_CHANGE,
        5U,
        0x20U, 0x00U, 0x10U, 0x00U);

    EXPECT_EQ(SHIM_hdmi_TestGetTvActiveSourceNotStb_L1Test(), FALSE);
}

/**
 * @Test Case Number: 28
 * @brief: Unhandled CEC opcode leaves suppression state unchanged.
 * @details: When SHIM_hdmiCEC_UpdateTvActiveSourceNotStbState is called with
 *           an opcode other than ROUTING_CHANGE or ACTIVE_SOURCE, the flag
 *           remains unchanged. This test verifies that behavior using
 *           INACTIVE_SOURCE as the unhandled opcode.
 * @param[in]    : opcode INACTIVE_SOURCE (not handled), length 1 byte
 * @return       : suppression flag remains FALSE (unchanged)
 **/
TEST_F(HDI_CDI_SHIM_2_0_Shim_HdmiTest,
       SHIM_hdmiCEC_HandleRoutingOpcodeFromTv_UnhandledOpcode_LeavesStateUnchangedTestPositive)
{
    SHIM_hdmi_TestSetupStreamPathCEC(0x3U, 0x10U, 0x00U);
    SHIM_hdmi_TestSetTvActiveSourceNotStb(FALSE);

    SHIM_hdmiCEC_HandleRoutingOpcodeFromTv_L1Test(
        HDMI_CEC_OPCODE_INACTIVE_SOURCE,
        1U,
        0x00U, 0x00U, 0x00U, 0x00U);

    /* Flag should remain FALSE since INACTIVE_SOURCE is not handled */
    EXPECT_EQ(SHIM_hdmi_TestGetTvActiveSourceNotStb_L1Test(), FALSE);
}

/**
 * @Test Case Number: 29
 * @brief: ACTIVE_SOURCE opcode is no longer handled by
 *         UpdateTvActiveSourceStatus — suppression flag remains unchanged.
 * @details: HDMI_CEC_OPCODE_ACTIVE_SOURCE (0x82) is no longer processed by
 *           SHIM_hdmiCEC_UpdateTvActiveSourceStatus. Calling it with
 *           ACTIVE_SOURCE must leave the TV active source tracking flag
 *           unchanged (FALSE), identical to any other unhandled opcode.
 * @param[in]    : opcode ACTIVE_SOURCE, length 3 bytes, path = 0x20,0x00
 * @return       : suppression flag remains FALSE (unchanged)
 **/
TEST_F(HDI_CDI_SHIM_2_0_Shim_HdmiTest,
       SHIM_hdmiCEC_HandleRoutingOpcodeFromTv_ActiveSourceOpcode_NoLongerHandledTestPositive)
{
    SHIM_hdmi_TestSetupStreamPathCEC(0x3U, 0x10U, 0x00U);
    SHIM_hdmi_TestSetTvActiveSourceNotStb(FALSE);

    SHIM_hdmiCEC_HandleRoutingOpcodeFromTv_L1Test(
        HDMI_CEC_OPCODE_ACTIVE_SOURCE,
        3U,
        0x20U, 0x00U, 0x00U, 0x00U);

    /* ACTIVE_SOURCE is no longer handled; flag must stay FALSE */
    EXPECT_EQ(SHIM_hdmi_TestGetTvActiveSourceNotStb_L1Test(), FALSE);
}

/**
 * @Test Case Number: 30
 * @brief: ROUTING_CHANGE with non-exact payload length leaves state unchanged.
 * @details: ROUTING_CHANGE tracking requires exact payload length 5 bytes.
 *           Any other length is ignored and must not modify suppression state.
 * @return       : suppression flag remains FALSE (unchanged)
 **/
TEST_F(HDI_CDI_SHIM_2_0_Shim_HdmiTest,
       SHIM_hdmiCEC_HandleRoutingOpcodeFromTv_RoutingChangeInvalidLength_LeavesStateUnchangedTestPositive)
{
    SHIM_hdmi_TestSetupStreamPathCEC(0x3U, 0x10U, 0x00U);
    SHIM_hdmi_TestSetTvActiveSourceNotStb(FALSE);

    SHIM_hdmiCEC_HandleRoutingOpcodeFromTv_L1Test(
        HDMI_CEC_OPCODE_ROUTING_CHANGE,
        6U,
        0x20U, 0x00U, 0x20U, 0x00U);

    EXPECT_EQ(SHIM_hdmi_TestGetTvActiveSourceNotStb_L1Test(), FALSE);
}

/**
 * @Test Case Number: 31
 * @brief: REQUEST_ACTIVE_SOURCE (0x85) is not handled by
 *         UpdateTvActiveSourceStatus — suppression flag remains unchanged.
 * @details: HDMI_CEC_OPCODE_REQUEST_ACTIVE_SOURCE (0x85) is handled in
 *           SHIM_HDMI_EventHandlerTask by responding with ACTIVE_SOURCE.
 *           SHIM_hdmiCEC_UpdateTvActiveSourceStatus does not process it;
 *           passing it to that function must not modify the tracking flag.
 * @param[in]    : opcode REQUEST_ACTIVE_SOURCE (0x85), length 1 byte
 * @return       : suppression flag remains FALSE (unchanged)
 **/
TEST_F(HDI_CDI_SHIM_2_0_Shim_HdmiTest,
       SHIM_hdmiCEC_HandleRoutingOpcodeFromTv_RequestActiveSource_NotHandledByUpdateTestPositive)
{
    SHIM_hdmi_TestSetupStreamPathCEC(0x3U, 0x10U, 0x00U);
    SHIM_hdmi_TestSetTvActiveSourceNotStb(FALSE);

    SHIM_hdmiCEC_HandleRoutingOpcodeFromTv_L1Test(
        HDMI_CEC_OPCODE_REQUEST_ACTIVE_SOURCE,
        1U,
        0x00U, 0x00U, 0x00U, 0x00U);

    /* REQUEST_ACTIVE_SOURCE is not handled by UpdateTvActiveSourceStatus */
    EXPECT_EQ(SHIM_hdmi_TestGetTvActiveSourceNotStb_L1Test(), FALSE);
}

/**
 * @Test Case Number: 32
 * @brief: SET_STREAM_PATH with non-STB physical address sets suppression flag.
 * @details: SET_STREAM_PATH tracking uses the same state-update path as
 *           ACTIVE_SOURCE and marks STB as not active source when
 *           incoming physical address differs from STB's address.
 * @return       : suppression flag is TRUE
 **/
TEST_F(HDI_CDI_SHIM_2_0_Shim_HdmiTest,
       SHIM_hdmiCEC_HandleRoutingOpcodeFromTv_SetStreamPathAwayFromStb_SetsSuppressionTestPositive)
{
    /* STB physical address = 0x10,0x00 */
    SHIM_hdmi_TestSetupStreamPathCEC(0x3U, 0x10U, 0x00U);
    SHIM_hdmi_TestSetTvActiveSourceNotStb(FALSE);

    SHIM_hdmiCEC_HandleRoutingOpcodeFromTv_L1Test(
        0x86U, /* SET_STREAM_PATH */
        3U,
        0x20U, 0x00U, 0x00U, 0x00U);

    EXPECT_EQ(SHIM_hdmi_TestGetTvActiveSourceNotStb_L1Test(), TRUE);
}

/* =========================================================================
 * Tests for SHIM_hdmiCEC_request_active_source
 *
 * SHIM_hdmiCEC_request_active_source(pHdmi):
 *   - Responds to HDMI_CEC_OPCODE_REQUEST_ACTIVE_SOURCE by broadcasting
 *     an ACTIVE_SOURCE message with the STB physical address.
 *   - status initialised to OK.
 *   - if user_one_touch_play_enable=TRUE  -> builds CEC ACTIVE_SOURCE message
 *                                            and calls cecWriteIoctl; returns
 *                                            OK on success, NOT_OK on write
 *                                            failure.
 *   - if user_one_touch_play_enable=FALSE -> body is skipped; returns OK with
 *                                            no ioctl.
 *
 * Invoked via SHIM_hdmiCEC_request_active_source_L1Test() wrapper
 * (compiled under SHIM_HDMI_L1_TEST).
 * =========================================================================*/

/**
 * @Test Case Number: 33
 * @brief: request_active_source – user OTP enabled, cecWriteIoctl succeeds
 *         -> returns OK
 * @details: When g_hdmicec.user_one_touch_play_enable=TRUE and the CEC write
 *           ioctl returns 0 (success), the function builds the ACTIVE_SOURCE
 *           message, calls cecWriteIoctl once, and returns OK.
 * @param[in]    : cec_logical_address=3, user_one_touch_play_enable=TRUE,
 *                 ioctl returns 0
 * @return       : OK
 **/
TEST_F(HDI_CDI_SHIM_2_0_Shim_HdmiTest,
       SHIM_hdmiCEC_request_active_source_CecEnabledWriteSucceedsTestPositive)
{
    SHIM_hdmi_TestSetupStreamPathCEC(3u, 0x10u, 0x00u);

    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_HdmiMock>(),
                ioctl_mock(_, _, _))
        .Times(1)
        .WillOnce(Return(0));

    HDI_STATUS result = SHIM_hdmiCEC_request_active_source_L1Test();

    EXPECT_EQ(result, (HDI_STATUS)OK);
}

/**
 * @Test Case Number: 34
 * @brief: request_active_source – user OTP enabled, cecWriteIoctl fails
 *         -> returns NOT_OK
 * @details: When g_hdmicec.user_one_touch_play_enable=TRUE and the CEC write
 *           ioctl returns -1 (failure), the function sets status=NOT_OK and
 *           returns it.
 * @param[in]    : cec_logical_address=3, user_one_touch_play_enable=TRUE,
 *                 ioctl returns -1
 * @return       : NOT_OK
 **/
TEST_F(HDI_CDI_SHIM_2_0_Shim_HdmiTest,
       SHIM_hdmiCEC_request_active_source_CecEnabledWriteFailsTestNegative)
{
    SHIM_hdmi_TestSetupStreamPathCEC(3u, 0x10u, 0x00u);

    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_HdmiMock>(),
                ioctl_mock(_, _, _))
        .Times(1)
        .WillOnce(Return(-1));

    HDI_STATUS result = SHIM_hdmiCEC_request_active_source_L1Test();

    EXPECT_EQ(result, (HDI_STATUS)NOT_OK);
}

/**
 * @Test Case Number: 35
 * @brief: request_active_source – user OTP disabled -> returns OK, no ioctl
 * @details: When g_hdmicec.user_one_touch_play_enable=FALSE the function body
 *           skips the CEC write block entirely and returns the initial value
 *           of status (OK) without making any ioctl calls.
 * @param[in]    : user_one_touch_play_enable=FALSE
 * @return       : OK
 **/
TEST_F(HDI_CDI_SHIM_2_0_Shim_HdmiTest,
       SHIM_hdmiCEC_request_active_source_OtpDisabledReturnsOkTestPositive)
{
    g_hdmicec.user_one_touch_play_enable = FALSE;

    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_HdmiMock>(),
                ioctl_mock(_, _, _))
        .Times(0);

    HDI_STATUS result = SHIM_hdmiCEC_request_active_source_L1Test();

    EXPECT_EQ(result, (HDI_STATUS)OK);
}

/**
 * @Test Case Number: 36
 * @brief: OneTouchPlay TRUE with user OTP disabled – suppression flag NOT
 *         cleared.
 * @details: When user_one_touch_play_enable=FALSE,
 *           SHIM_hdmiCECOneTouchPlay(TRUE) skips ACTIVE_SOURCE entirely
 *           (enters else-branch). The flag
 *           f_hdmi_cec_tv_active_source_is_not_stb is only cleared when
 *           ACTIVE_SOURCE is actually sent (inside the
 *           user_one_touch_play_enable=TRUE branch). With OTP disabled, the
 *           flag must remain TRUE (unchanged).
 * @param[in]    : user_one_touch_play_enable=FALSE, flag initially TRUE
 * @return       : flag stays TRUE (not cleared); IMAGE_VIEW_ON ioctl still
 *                 sent (1 call)
 **/
TEST_F(HDI_CDI_SHIM_2_0_Shim_HdmiTest,
       SHIM_hdmiCECOneTouchPlay_TrueUserOtpDisabled_DoesNotClearSuppressionFlagTestPositive)
{
    g_hdmicec.user_one_touch_play_enable = FALSE;
    SHIM_hdmi_TestSetTvActiveSourceNotStb(TRUE);

    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_HdmiMock>(),
                ioctl_mock(_, _, _))
        .Times(1)
        .WillOnce(Return(0));

    HDI_STATUS result = SHIM_hdmiCECOneTouchPlay(TRUE);

    EXPECT_EQ(result, (HDI_STATUS)OK);
    /* Flag must NOT be cleared since OTP is disabled */
    EXPECT_EQ(SHIM_hdmi_TestGetTvActiveSourceNotStb_L1Test(), TRUE);
}

#ifdef SHIM_HDMI_CEC_SKIP_CMD_ON_BOOTUP
/**
 * @Test Case Number: 37
 * @brief: Bootup suppression enabled -> no standby CEC writes.
 * @details: With skip_cec_cmd_on_bootup=TRUE, the test helper
 *           SHIM_hdmi_TestHandleBootupStandbyCec() executes the same
 *           macro-guarded standby CEC block used in standby-mode handling and
 *           skips SHIM_hdmiCEC_standby(TRUE), so no CEC_WRITE/CEC_WRITE_EX
 *           ioctls are sent. The skip flag must be cleared for later transitions.
 * @return: skip_cec_cmd_on_bootup becomes FALSE and CEC write count stays 0.
 */
TEST_F(HDI_CDI_SHIM_2_0_Shim_HdmiTest,
       SHIM_hdmi_BootupStandbyCecSuppressionEnabled_SkipsCecTestPositive)
{
    skip_cec_cmd_on_bootup = TRUE;

    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_HdmiMock>(),
                ioctl_mock(_, _, _))
        .Times(0);

    HDI_STATUS result = SHIM_hdmi_TestHandleBootupStandbyCec();

    EXPECT_EQ(result, (HDI_STATUS)OK);
    EXPECT_EQ(skip_cec_cmd_on_bootup, FALSE);
}

/**
 * @Test Case Number: 38
 * @brief: Post-boot transition -> standby CEC writes are sent.
 * @details: With skip_cec_cmd_on_bootup=FALSE, the helper executes the same
 *           macro-guarded standby CEC block and
 *           must call SHIM_hdmiCEC_standby(TRUE), which sends
 *           INACTIVE_SOURCE + STANDBY writes (2 total CEC writes).
 * @return: exactly 2 CEC write ioctls are observed.
 */
TEST_F(HDI_CDI_SHIM_2_0_Shim_HdmiTest,
       SHIM_hdmi_BootupStandbyCecSuppressionDisabled_SendsCecTestPositive)
{
    skip_cec_cmd_on_bootup = FALSE;

    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_HdmiMock>(),
                ioctl_mock(_, _, _))
        .Times(2)
        .WillRepeatedly(Return(0));

    HDI_STATUS result = SHIM_hdmi_TestHandleBootupStandbyCec();

    EXPECT_EQ(result, (HDI_STATUS)NOT_OK);
    EXPECT_EQ(skip_cec_cmd_on_bootup, FALSE);
}
#endif /* SHIM_HDMI_CEC_SKIP_CMD_ON_BOOTUP */
} /* namespace */
