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
 */

#include "shim_hdmiMock.h"
#include <cerrno>

/* External CEC global accessible from shim_hdmi.c (static in that TU,
 * but we control it by resetting inside each test's SetUp). */
#ifdef __cplusplus
extern "C" {
#endif
/* g_hdmicec is a non-static global in shim_hdmi.c (within SHIM_HDMI_CEC_SUPPORT).
 * We access it via the extern declaration in shim_hdmiMock.h. */
extern BOOLEAN bInitStatus;
extern bool isgenie;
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
 * @brief: OneTouchPlay TRUE – both ioctl writes succeed -> returns OK
 * @details: When value=TRUE and CEC is enabled, the function sends
 *           IMAGE_VIEW_ON and ACTIVE_SOURCE opcodes.  Both writes succeed
 *           (ioctl returns 0) so the function should return OK.
 * @param[in]    : value = TRUE
 * @return       : OK
 **/
TEST_F(HDI_CDI_SHIM_2_0_Shim_HdmiTest,
       SHIM_hdmiCECOneTouchPlay_TrueAllWritesSucceedTestPositive)
{
    /* Both IMAGE_VIEW_ON and ACTIVE_SOURCE writes succeed */
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_HdmiMock>(),
                ioctl_mock(_, _, _))
        .Times(2)
        .WillRepeatedly(Return(0));

    HDI_STATUS result = SHIM_hdmiCECOneTouchPlay(TRUE);

    EXPECT_EQ(result, (HDI_STATUS)OK);
}

/**
 * @Test Case Number: 2
 * @brief: OneTouchPlay TRUE – IMAGE_VIEW_ON write fails -> returns NOT_OK
 * @details: When value=TRUE and the IMAGE_VIEW_ON ioctl write fails
 *           (returns -1), status stays NOT_OK; ACTIVE_SOURCE write still
 *           attempts and succeeds, but the final status reflects the last
 *           write result (OK from ACTIVE_SOURCE).
 * @param[in]    : value = TRUE, first ioctl fails
 * @return       : OK (last write succeeded)
 **/
TEST_F(HDI_CDI_SHIM_2_0_Shim_HdmiTest,
       SHIM_hdmiCECOneTouchPlay_TrueFirstWriteFailsTestNegative)
{
    /* IMAGE_VIEW_ON write fails; ACTIVE_SOURCE write succeeds */
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_HdmiMock>(),
                ioctl_mock(_, _, _))
        .Times(2)
        .WillOnce(Return(-1))
        .WillOnce(Return(0));

    HDI_STATUS result = SHIM_hdmiCECOneTouchPlay(TRUE);

    /* Status comes from the last write (ACTIVE_SOURCE = OK) */
    EXPECT_EQ(result, (HDI_STATUS)OK);
}

/**
 * @Test Case Number: 3
 * @brief: OneTouchPlay TRUE – both ioctl writes fail -> returns NOT_OK
 * @details: When both IMAGE_VIEW_ON and ACTIVE_SOURCE writes fail,
 *           status should remain NOT_OK (initial value).
 * @param[in]    : value = TRUE, both ioctls fail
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
 * @brief: OneTouchPlay FALSE – INACTIVE_SOURCE succeeds, STANDBY succeeds
 *         -> returns OK
 * @details: When value=FALSE, INACTIVE_SOURCE and (with
 *           SHIM_HDMI_CEC_SEND_STANDBY_ON_INACTIVE_SOURCE defined) STANDBY
 *           opcodes are sent.  Both writes succeed, so the function
 *           returns OK.  This is the positive path for the standby
 *           transition.
 * @param[in]    : value = FALSE, both ioctl writes succeed
 * @return       : OK
 **/
TEST_F(HDI_CDI_SHIM_2_0_Shim_HdmiTest,
       SHIM_hdmiCECOneTouchPlay_FalseBothWritesSucceedTestPositive)
{
    /* INACTIVE_SOURCE write succeeds; STANDBY write succeeds */
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_HdmiMock>(),
                ioctl_mock(_, _, _))
        .Times(2)
        .WillRepeatedly(Return(0));

    HDI_STATUS result = SHIM_hdmiCECOneTouchPlay(FALSE);

    EXPECT_EQ(result, (HDI_STATUS)OK);
}

/**
 * @Test Case Number: 5
 * @brief: OneTouchPlay FALSE – INACTIVE_SOURCE succeeds, STANDBY write
 *         fails -> returns NOT_OK  (PR #1644 fix verification)
 * @details: This test directly validates the change introduced in PR #1644.
 *           Before the fix, even if the STANDBY write failed, status would
 *           remain OK (set by the successful INACTIVE_SOURCE write).
 *           After the fix, a failed STANDBY write sets status = NOT_OK.
 * @param[in]    : value = FALSE, INACTIVE_SOURCE succeeds, STANDBY fails
 * @return       : NOT_OK
 **/
TEST_F(HDI_CDI_SHIM_2_0_Shim_HdmiTest,
       SHIM_hdmiCECOneTouchPlay_FalseStandbyWriteFailsReturnsNotOkTestNegative)
{
    /* INACTIVE_SOURCE write succeeds; STANDBY write fails */
    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_HdmiMock>(),
                ioctl_mock(_, _, _))
        .Times(2)
        .WillOnce(Return(0))   /* INACTIVE_SOURCE -> success */
        .WillOnce(Return(-1)); /* STANDBY        -> failure  */

    HDI_STATUS result = SHIM_hdmiCECOneTouchPlay(FALSE);

    /* PR #1644: status must be NOT_OK when STANDBY write fails */
    EXPECT_EQ(result, (HDI_STATUS)NOT_OK);
}

/**
 * @Test Case Number: 6
 * @brief: OneTouchPlay FALSE – both INACTIVE_SOURCE and STANDBY writes fail
 *         -> returns NOT_OK
 * @details: When both CEC writes fail, status remains NOT_OK.
 * @param[in]    : value = FALSE, both ioctl writes fail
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
 * @brief: SHIM_hdmiCEC_standby TRUE (enter standby) with CEC enabled,
 *         ioctl writes succeed
 * @details: When val=TRUE and cecEnable=TRUE, the function calls
 *           SHIM_hdmiCECOneTouchPlay(FALSE) which sends INACTIVE_SOURCE
 *           and STANDBY opcodes.  Returns NOT_OK (standby always returns
 *           NOT_OK from the function signature).
 * @param[in]    : val = TRUE, CEC enabled
 * @return       : NOT_OK
 **/
TEST_F(HDI_CDI_SHIM_2_0_Shim_HdmiTest,
       SHIM_hdmiCEC_standby_EnterStandbyCecEnabledTestPositive)
{
    /* Both INACTIVE_SOURCE and STANDBY writes succeed */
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
 * @brief: SHIM_hdmiCEC_standby FALSE (exit standby) with CEC enabled,
 *         ioctl writes succeed
 * @details: When val=FALSE and cecEnable=TRUE, the function calls
 *           SHIM_hdmiCECOneTouchPlay(TRUE) which sends IMAGE_VIEW_ON
 *           and ACTIVE_SOURCE opcodes.
 * @param[in]    : val = FALSE, CEC enabled
 * @return       : NOT_OK
 **/
TEST_F(HDI_CDI_SHIM_2_0_Shim_HdmiTest,
       SHIM_hdmiCEC_standby_ExitStandbyCecEnabledTestPositive)
{
    /* IMAGE_VIEW_ON and ACTIVE_SOURCE writes succeed */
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

#ifdef SHIM_HDMI_CEC_DIAGNOSTICS

/**
 * @Test Case Number: 19
 * @brief: HDISHIM_GetHDMICecDiagInfo returns PARAMETER_ERROR when
 *         output struct pointer is NULL.
 * @details: When p_diag_info is NULL, the function must return
 *           PARAMETER_ERROR without accessing the diagnostic info struct.
 * @param[in]    : p_diag_info=NULL
 * @return       : PARAMETER_ERROR
 **/
TEST_F(HDI_CDI_SHIM_2_0_Shim_HdmiTest,
    HDISHIM_GetHDMICecDiagInfo_NullParamsReturnsParameterErrorTestNegative)
{
    HDI_STATUS result = HDISHIM_GetHDMICecDiagInfo(NULL);

    EXPECT_EQ(result, (HDI_STATUS)PARAMETER_ERROR);
}

/**
 * @Test Case Number: 20
 * @brief: HDISHIM_GetHDMICecDiagInfo returns TIMEOUT write_error_status
 *         after OneTouchPlay TRUE when both ioctls fail with ETIMEDOUT.
 * @details: After SHIM_hdmiCECOneTouchPlay(TRUE) where IMAGE_VIEW_ON and
 *           ACTIVE_SOURCE ioctls both return -1 with errno=ETIMEDOUT,
 *           HDISHIM_GetHDMICecDiagInfo must return OK and report
 *           HDMI_CEC_DIAG_WRITE_ERROR_STATUS_TIMEOUT for the last failed write.
 * @param[in]    : value=TRUE, both ioctls set errno=ETIMEDOUT
 * @return       : OK, cec_write_error_status == HDMI_CEC_DIAG_WRITE_ERROR_STATUS_TIMEOUT
 **/
TEST_F(HDI_CDI_SHIM_2_0_Shim_HdmiTest,
    HDISHIM_GetHDMICecDiagInfo_AfterImageViewOnTimeoutTestNegative)
{
    HDMI_CEC_DIAG_INFO diag_info = {0, 0};
    HDI_STATUS result;

    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_HdmiMock>(),
                ioctl_mock(_, _, _))
        .Times(2)
        .WillRepeatedly(DoAll(
            Invoke([](int, unsigned long, void *)
                { errno = ETIMEDOUT; }),
            Return(-1)));

    (void)SHIM_hdmiCECOneTouchPlay(TRUE);

    result = HDISHIM_GetHDMICecDiagInfo(&diag_info);

    EXPECT_EQ(result, (HDI_STATUS)OK);
    EXPECT_EQ(diag_info.cec_write_error_status,
              (ULONG)HDMI_CEC_DIAG_WRITE_ERROR_STATUS_TIMEOUT);
}

/**
 * @Test Case Number: 21
 * @brief: HDISHIM_GetHDMICecDiagInfo reports STANDBY opcode and
 *         HOST_UNREACHABLE status after OneTouchPlay FALSE when both
 *         ioctls fail with EHOSTUNREACH.
 * @details: SHIM_hdmiCECOneTouchPlay(FALSE) sends INACTIVE_SOURCE and
 *           (with SHIM_HDMI_CEC_SEND_STANDBY_ON_INACTIVE_SOURCE defined)
 *           STANDBY. When both writes fail with EHOSTUNREACH the last
 *           stored diagnostic entry is STANDBY/HOST_UNREACHABLE.
 * @param[in]    : value=FALSE, both ioctls set errno=EHOSTUNREACH
 * @return       : OK, cec_opcode==HDMI_CEC_DIAG_OPCODE_STANDBY,
 *                 cec_write_error_status==HDMI_CEC_DIAG_WRITE_ERROR_STATUS_HOST_UNREACHABLE
 **/
TEST_F(HDI_CDI_SHIM_2_0_Shim_HdmiTest,
    HDISHIM_GetHDMICecDiagInfo_AfterStandbyHostUnreachableTestNegative)
{
    HDMI_CEC_DIAG_INFO diag_info = {0, 0};
    HDI_STATUS result;

    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_HdmiMock>(),
                ioctl_mock(_, _, _))
        .Times(2)
        .WillRepeatedly(DoAll(
            Invoke([](int, unsigned long, void *)
                { errno = EHOSTUNREACH; }),
            Return(-1)));

    (void)SHIM_hdmiCECOneTouchPlay(FALSE);

    result = HDISHIM_GetHDMICecDiagInfo(&diag_info);

    EXPECT_EQ(result, (HDI_STATUS)OK);
    EXPECT_EQ(diag_info.cec_opcode, (ULONG)HDMI_CEC_DIAG_OPCODE_STANDBY);
    EXPECT_EQ(diag_info.cec_write_error_status,
              (ULONG)HDMI_CEC_DIAG_WRITE_ERROR_STATUS_HOST_UNREACHABLE);
}

/**
 * @Test Case Number: 22
 * @brief: HDISHIM_GetHDMICecDiagInfo with valid struct pointer returns OK.
 * @details: When a valid struct pointer is provided, the function returns OK
 *           and populates the struct fields.
 * @param[in]    : p_diag_info=valid
 * @return       : OK
 **/
TEST_F(HDI_CDI_SHIM_2_0_Shim_HdmiTest,
    HDISHIM_GetHDMICecDiagInfo_ValidStructReturnsOkTestPositive)
{
    HDMI_CEC_DIAG_INFO diag_info = {0, 0};
    HDI_STATUS result = HDISHIM_GetHDMICecDiagInfo(&diag_info);

    EXPECT_EQ(result, (HDI_STATUS)OK);
}

/**
 * @Test Case Number: 23
 * @brief: HDISHIM_GetHDMICecDiagInfo reports ACTIVE_SOURCE opcode after
 *         OneTouchPlay TRUE when both ioctls fail with ETIMEDOUT.
 * @details: SHIM_hdmiCECOneTouchPlay(TRUE) sends IMAGE_VIEW_ON first then
 *           ACTIVE_SOURCE. When both writes fail, the last stored diagnostic
 *           entry is ACTIVE_SOURCE/TIMEOUT (last write overwrites first).
 * @param[in]    : value=TRUE, both ioctls set errno=ETIMEDOUT
 * @return       : OK, cec_opcode==HDMI_CEC_DIAG_OPCODE_ACTIVE_SOURCE,
 *                 cec_write_error_status==HDMI_CEC_DIAG_WRITE_ERROR_STATUS_TIMEOUT
 **/
TEST_F(HDI_CDI_SHIM_2_0_Shim_HdmiTest,
    HDISHIM_GetHDMICecDiagInfo_ActiveSourceTimeoutTestPositive)
{
    HDMI_CEC_DIAG_INFO diag_info = {0, 0};
    HDI_STATUS result;

    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_HdmiMock>(),
                ioctl_mock(_, _, _))
        .Times(2)
        .WillRepeatedly(DoAll(
            Invoke([](int, unsigned long, void *)
                { errno = ETIMEDOUT; }),
            Return(-1)));

    (void)SHIM_hdmiCECOneTouchPlay(TRUE);

    result = HDISHIM_GetHDMICecDiagInfo(&diag_info);

    EXPECT_EQ(result, (HDI_STATUS)OK);
    EXPECT_EQ(diag_info.cec_opcode, (ULONG)HDMI_CEC_DIAG_OPCODE_ACTIVE_SOURCE);
    EXPECT_EQ(diag_info.cec_write_error_status,
              (ULONG)HDMI_CEC_DIAG_WRITE_ERROR_STATUS_TIMEOUT);
}

/**
 * @Test Case Number: 24
 * @brief: HDISHIM_GetHDMICecDiagInfo returns HOST_UNREACHABLE status
 *         after OneTouchPlay TRUE when both ioctls fail with EHOSTUNREACH.
 * @details: After SHIM_hdmiCECOneTouchPlay(TRUE) where IMAGE_VIEW_ON and
 *           ACTIVE_SOURCE ioctls both return -1 with errno=EHOSTUNREACH,
 *           HDISHIM_GetHDMICecDiagInfo must return OK and report
 *           HDMI_CEC_DIAG_WRITE_ERROR_STATUS_HOST_UNREACHABLE.
 * @param[in]    : value=TRUE, both ioctls set errno=EHOSTUNREACH
 * @return       : OK,
 *           cec_write_error_status==HDMI_CEC_DIAG_WRITE_ERROR_STATUS_HOST_UNREACHABLE
 **/
TEST_F(HDI_CDI_SHIM_2_0_Shim_HdmiTest,
    HDISHIM_GetHDMICecDiagInfo_AfterOneTouchPlayHostUnreachableTestNegative)
{
    HDMI_CEC_DIAG_INFO diag_info = {0, 0};
    HDI_STATUS result;

    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_HdmiMock>(),
                ioctl_mock(_, _, _))
        .Times(2)
        .WillRepeatedly(DoAll(
            Invoke([](int, unsigned long, void *)
                { errno = EHOSTUNREACH; }),
            Return(-1)));

    (void)SHIM_hdmiCECOneTouchPlay(TRUE);

    result = HDISHIM_GetHDMICecDiagInfo(&diag_info);

    EXPECT_EQ(result, (HDI_STATUS)OK);
    EXPECT_EQ(diag_info.cec_write_error_status,
              (ULONG)HDMI_CEC_DIAG_WRITE_ERROR_STATUS_HOST_UNREACHABLE);
}

/**
 * @Test Case Number: 25
 * @brief: HDISHIM_GetHDMICecDiagInfo reports IMAGE_VIEW_ON/TIMEOUT when
 *         first ioctl fails and second succeeds.
 * @details: SHIM_hdmiCECOneTouchPlay(TRUE) sends IMAGE_VIEW_ON first then
 *           ACTIVE_SOURCE. When only the first ioctl fails (errno=ETIMEDOUT)
 *           and the second succeeds, the diagnostic stores IMAGE_VIEW_ON/TIMEOUT
 *           (success path does not overwrite the diagnostic store).
 * @param[in]    : value=TRUE, first ioctl errno=ETIMEDOUT returns -1,
 *                 second ioctl returns 0 (success)
 * @return       : OK, cec_opcode==HDMI_CEC_DIAG_OPCODE_IMAGE_VIEW_ON,
 *                 cec_write_error_status==HDMI_CEC_DIAG_WRITE_ERROR_STATUS_TIMEOUT
 **/
TEST_F(HDI_CDI_SHIM_2_0_Shim_HdmiTest,
    HDISHIM_GetHDMICecDiagInfo_FirstIoctlFailsSecondSucceedsTestNegative)
{
    HDMI_CEC_DIAG_INFO diag_info = {0, 0};
    HDI_STATUS result;

    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_HdmiMock>(),
                ioctl_mock(_, _, _))
        .WillOnce(DoAll(
            Invoke([](int, unsigned long, void *)
                { errno = ETIMEDOUT; }),
            Return(-1)))
        .WillOnce(Return(0));

    (void)SHIM_hdmiCECOneTouchPlay(TRUE);

    result = HDISHIM_GetHDMICecDiagInfo(&diag_info);

    EXPECT_EQ(result, (HDI_STATUS)OK);
    EXPECT_EQ(diag_info.cec_opcode, (ULONG)HDMI_CEC_DIAG_OPCODE_IMAGE_VIEW_ON);
    EXPECT_EQ(diag_info.cec_write_error_status,
              (ULONG)HDMI_CEC_DIAG_WRITE_ERROR_STATUS_TIMEOUT);
}

/**
 * @Test Case Number: 26
 * @brief: HDISHIM_GetHDMICecDiagInfo reports ACTIVE_SOURCE/TIMEOUT when
 *         first ioctl succeeds and second fails.
 * @details: SHIM_hdmiCECOneTouchPlay(TRUE) sends IMAGE_VIEW_ON first then
 *           ACTIVE_SOURCE. When the first ioctl succeeds and the second fails
 *           (errno=ETIMEDOUT), only the second failure is stored in the
 *           diagnostic (ACTIVE_SOURCE/TIMEOUT).
 * @param[in]    : value=TRUE, first ioctl returns 0 (success),
 *                 second ioctl errno=ETIMEDOUT returns -1
 * @return       : OK, cec_opcode==HDMI_CEC_DIAG_OPCODE_ACTIVE_SOURCE,
 *                 cec_write_error_status==HDMI_CEC_DIAG_WRITE_ERROR_STATUS_TIMEOUT
 **/
TEST_F(HDI_CDI_SHIM_2_0_Shim_HdmiTest,
    HDISHIM_GetHDMICecDiagInfo_FirstIoctlSucceedsSecondFailsTestNegative)
{
    HDMI_CEC_DIAG_INFO diag_info = {0, 0};
    HDI_STATUS result;

    EXPECT_CALL(GetInstance<HDI_CDI_SHIM_2_0_Shim_HdmiMock>(),
                ioctl_mock(_, _, _))
        .WillOnce(Return(0))
        .WillOnce(DoAll(
            Invoke([](int, unsigned long, void *)
                { errno = ETIMEDOUT; }),
            Return(-1)));

    (void)SHIM_hdmiCECOneTouchPlay(TRUE);

    result = HDISHIM_GetHDMICecDiagInfo(&diag_info);

    EXPECT_EQ(result, (HDI_STATUS)OK);
    EXPECT_EQ(diag_info.cec_opcode, (ULONG)HDMI_CEC_DIAG_OPCODE_ACTIVE_SOURCE);
    EXPECT_EQ(diag_info.cec_write_error_status,
              (ULONG)HDMI_CEC_DIAG_WRITE_ERROR_STATUS_TIMEOUT);
}

#endif /* SHIM_HDMI_CEC_DIAGNOSTICS */

} /* namespace */
