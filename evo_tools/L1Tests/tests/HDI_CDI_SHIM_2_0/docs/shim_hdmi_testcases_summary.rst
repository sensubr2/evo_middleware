shim_hdmiTest.cpp Test Documentation
=====================================

This document provides detailed documentation for the test cases implemented
in ``shim_hdmiTest.cpp``.  It includes descriptions of the test scenarios, use
cases, and the expected results for each test case.

Component Under Test
--------------------

*   **Component:** HDI_CDI_SHIM_2_0 — HDMI CEC module
*   **Source File:** ``HAL/HDI_CDI_SHIM_2_0/code/outputs/digital/hdmi/src/shim_hdmi.c``
*   **Test File:**   ``shim_hdmiTest.cpp``

Test Suite Overview
-------------------

The test suite for ``shim_hdmiTest.cpp`` focuses on verifying the HDMI CEC
functions modified or introduced in the macro-guard feature branch.  In
particular it covers:

*   ``SHIM_hdmiCECOneTouchPlay`` — CEC ON/OFF paths and STANDBY write
    success/failure (including the PR #1644 fix where a failed STANDBY write
    must propagate NOT_OK).
*   ``SHIM_hdmiCEC_standby`` — entering and exiting standby with CEC
    enabled/disabled.
*   ``SHIM_hdmiCEC_reportStandbyKeytoCore`` — ``OSQPostToCore`` success and
    failure paths under the ``#ifndef SHIM_HDMI_CEC_DISABLE_TV_STANDBY_KEY``
    guard.  When the macro *is* defined the entire body is skipped and ``OK``
    is returned immediately (compile-time invariant, covered by documentation).
*   ``SHIM_hdmiCEC_set_stream_path`` — ``cecWriteIoctl`` success/failure with
    CEC enabled, and the CEC-disabled short-circuit path (equivalent observable
    behaviour to the ``#ifndef SHIM_HDMI_CEC_DISABLE_STREAM_PATH`` macro guard
    being active).
*   ``SHIM_CECSendBroadcastPowerOnCommand`` — ``ioctl`` success and failure.
*   ``HDISHIM_HDMICEC_Control`` — routes on ``HDMI_CEC_CONTROL_TYPE`` enum to set
    ``user_cec_enable`` (``SHIM_HDMI_CEC_ENABLE``, test 19) or
    ``user_one_touch_play_enable`` (``SHIM_HDMI_CEC_ONE_TOUCH_ENABLE``, test 22).
*   ``SHIM_hdmiCEC_standby`` dual-gate — ``user_cec_enable=FALSE`` skips all CEC
    on both standby entry and exit (tests 20–21).
*   ``SHIM_hdmiCECOneTouchPlay`` — ``user_one_touch_play_enable`` policy gate:
    when the flag is ``FALSE``, value=TRUE sends IMAGE_VIEW_ON and skips
    ACTIVE_SOURCE (test 23); when the flag is ``FALSE``, value=FALSE skips
    INACTIVE_SOURCE and sends STANDBY (test 25).
*   ``SHIM_hdmiCEC_standby`` OTP gate — ``user_one_touch_play_enable=FALSE``
    keeps IMAGE_VIEW_ON but skips ACTIVE_SOURCE on standby exit (test 24).
*   ``SHIM_hdmiCECOneTouchPlay`` TV active source tracking — when value=TRUE
    successfully sends ACTIVE_SOURCE, it clears ``f_hdmi_cec_tv_active_source_is_not_stb``
    to FALSE (STB is active source). Test 26 validates the three-step sequence:
    FALSE with flag=TRUE → skips STANDBY; TRUE → clears flag; FALSE with flag=FALSE
    → sends both INACTIVE_SOURCE and STANDBY.
*   ``SHIM_hdmiCEC_UpdateTvActiveSourceStatus`` — handles ROUTING_CHANGE (0x80)
    and SET_STREAM_PATH (0x86) opcodes from TV by comparing physical addresses to update
    the ``f_hdmi_cec_tv_active_source_is_not_stb`` flag. When flag=TRUE, INACTIVE_SOURCE/STANDBY
    are suppressed to avoid interrupting other devices when STB is not the TV's active input.
*   TV source validation — CEC message parsing includes initiator address check; only
    messages from TV (logical address 0) are processed for routing opcodes.
*   ``SHIM_hdmiCEC_HandleRoutingOpcodeFromTv_L1Test`` helper coverage for
    ROUTING_CHANGE and SET_STREAM_PATH tracking (tests 27, 32), plus unhandled
    / invalid-length opcode behavior validation (tests 28–31).
*   ``SHIM_hdmiCEC_request_active_source`` — new function that responds to
    ``HDMI_CEC_OPCODE_REQUEST_ACTIVE_SOURCE`` by broadcasting an ACTIVE_SOURCE
    message to the TV. Guarded by ``user_one_touch_play_enable`` (tests 33–35).
    Test 36 verifies that when ``user_one_touch_play_enable=FALSE`` and
    ``OneTouchPlay(TRUE)`` is called, ``f_hdmi_cec_tv_active_source_is_not_stb``
    is NOT cleared (remains ``TRUE``) because the flag is only reset inside the
    ``user_one_touch_play_enable=TRUE`` branch.

The CEC functions are exercised through mock objects for ``ioctl`` (via the
``--wrap=ioctl`` linker option) and ``OSQPostToCore``.  ``SHIM_HDMI_t`` device
state is managed via the ``SHIM_HDMI_L1_TEST`` helper functions compiled into
the production source (``SHIM_hdmi_TestSetupCEC``,
``SHIM_hdmi_TestSetupStreamPathCEC``, ``SHIM_hdmiCEC_set_stream_path_L1Test``,
``SHIM_hdmiCEC_request_active_source_L1Test``).

Test Case Details
-----------------

The following table provides a detailed breakdown of all 36 test cases.

.. list-table::
   :widths: 5 45 30 15 5
   :header-rows: 1

   * - No.
     - Test Case Name
     - Scenarios Covered
     - Expected Result
     - Type
   * - 1
     - ``SHIM_hdmiCECOneTouchPlay_TrueAllWritesSucceedTestPositive``
     - CEC enabled, value=TRUE, user_one_touch_play_enable=TRUE.  Both
       IMAGE_VIEW_ON and ACTIVE_SOURCE writes succeed (0).
     - Returns ``OK``
     - Standard
   * - 2
     - ``SHIM_hdmiCECOneTouchPlay_TrueFirstWriteFailsSecondSucceedsTestPositive``
     - CEC enabled, value=TRUE, user_one_touch_play_enable=TRUE.  IMAGE_VIEW_ON
       write fails (-1); ACTIVE_SOURCE write succeeds (0).  Final status is OK.
     - Returns ``OK``
     - Standard
   * - 3
     - ``SHIM_hdmiCECOneTouchPlay_TrueBothWritesFailTestNegative``
     - CEC enabled, value=TRUE, user_one_touch_play_enable=TRUE.  IMAGE_VIEW_ON
       and ACTIVE_SOURCE writes both fail (-1).  Status remains NOT_OK.
     - Returns ``NOT_OK``
     - Standard
   * - 4
     - ``SHIM_hdmiCECOneTouchPlay_FalseBothWritesSucceedTestPositive``
     - CEC enabled, value=FALSE, user_one_touch_play_enable=TRUE.
       INACTIVE_SOURCE and STANDBY writes both succeed (0).
     - Returns ``OK``
     - Standard
   * - 5
     - ``SHIM_hdmiCECOneTouchPlay_FalseStandbyWriteFailsReturnsNotOkTestNegative``
     - CEC enabled, value=FALSE, user_one_touch_play_enable=TRUE.
       INACTIVE_SOURCE succeeds (0); STANDBY write fails (-1).  Validates the
       PR #1644 fix: failed STANDBY write must set status=NOT_OK.
     - Returns ``NOT_OK``
     - Standard
   * - 6
     - ``SHIM_hdmiCECOneTouchPlay_FalseBothWritesFailTestNegative``
     - CEC enabled, value=FALSE, user_one_touch_play_enable=TRUE.
       INACTIVE_SOURCE and STANDBY writes both fail (-1).
     - Returns ``NOT_OK``
     - Standard
   * - 7
     - ``SHIM_hdmiCECOneTouchPlay_CecDisabledTestNegative``
     - cecEnable=FALSE.  No ioctl calls expected.  Function returns NOT_OK
       immediately.
     - Returns ``NOT_OK``; zero ioctl calls
     - Standard
   * - 8
     - ``SHIM_hdmiCEC_standby_EnterStandbyCecEnabledTestPositive``
     - val=TRUE, CEC enabled, user_one_touch_play_enable=TRUE.  Calls
       OneTouchPlay(FALSE); both INACTIVE_SOURCE and STANDBY writes succeed.
       standby() always returns NOT_OK.
     - Returns ``NOT_OK``
     - Standard
   * - 9
     - ``SHIM_hdmiCEC_standby_ExitStandbyCecEnabledTestPositive``
     - val=FALSE, CEC enabled, user_one_touch_play_enable=TRUE.  Calls
       OneTouchPlay(TRUE); IMAGE_VIEW_ON and ACTIVE_SOURCE writes succeed.
     - Returns ``NOT_OK``
     - Standard
   * - 10
     - ``SHIM_hdmiCEC_standby_ExitStandbyCecDisabledBroadcastPowerOnTestPositive``
     - val=FALSE, cecEnable=FALSE.  Calls SHIM_CECSendBroadcastPowerOnCommand;
       at least one ioctl call expected and all succeed.
     - Returns ``NOT_OK``
     - Standard
   * - 11
     - ``SHIM_hdmiCEC_standby_EnterStandbyCecDisabledNoIoctlTestNegative``
     - val=TRUE, cecEnable=FALSE.  No ioctl calls and no broadcast command.
     - Returns ``NOT_OK``; zero ioctl calls
     - Standard
   * - 12
     - ``SHIM_hdmiCEC_reportStandbyKeytoCore_SuccessTestPositive``
     - ``OSQPostToCore`` returns ``OK`` (``SHIM_HDMI_CEC_DISABLE_TV_STANDBY_KEY``
       not defined — full body executes).  Verifies status propagates as
       ``OK``.
     - Returns ``OK``; ``OSQPostToCore`` called once
     - Standard
   * - 13
     - ``SHIM_hdmiCEC_reportStandbyKeytoCore_FailureTestNegative``
     - ``OSQPostToCore`` returns ``NOT_OK``.  Verifies the ``if(os_status != OK)``
       branch sets ``status = NOT_OK``.
     - Returns ``NOT_OK``; ``OSQPostToCore`` called once
     - Standard
   * - 14
     - ``SHIM_CECSendBroadcastPowerOnCommand_AllIoctlSucceedTestPositive``
     - Both SET_LOGICAL_ADDRESSES ioctl and IMAGE_VIEW_ON CEC write succeed
       (return 0).
     - Two ioctl calls made, both succeed; no crash
     - Standard
   * - 15
     - ``SHIM_CECSendBroadcastPowerOnCommand_WriteIoctlFailsTestNegative``
     - SET_LOGICAL_ADDRESSES succeeds; CEC write via cecWriteIoctl fails (-1).
     - Error logged internally; two ioctl calls; no crash
     - Standard
   * - 16
     - ``SHIM_hdmiCEC_set_stream_path_CecEnabledWriteSucceedsTestPositive``
     - cecEnable=TRUE, g_Hdmi[0].cec_logical_address=3.  ``cecWriteIoctl``
       (ioctl) returns 0.  Status initialised to OK, write succeeds, OK
       returned.  (``SHIM_HDMI_CEC_DISABLE_STREAM_PATH`` not defined.)
     - Returns ``OK``; one ioctl call
     - Standard
   * - 17
     - ``SHIM_hdmiCEC_set_stream_path_CecEnabledWriteFailsTestNegative``
     - cecEnable=TRUE, g_Hdmi[0].cec_logical_address=3.  ``cecWriteIoctl``
       returns -1.  Status set to NOT_OK in the ``if (rv < 0)`` branch.
     - Returns ``NOT_OK``; one ioctl call
     - Standard
   * - 18
     - ``SHIM_hdmiCEC_set_stream_path_CecDisabledReturnsOkTestPositive``
     - cecEnable=FALSE.  The ``if(g_hdmicec.cecEnable)`` block is skipped;
       no ioctl calls made.  Status retains its initial value of OK.
       Covers the same observable behaviour as when
       ``SHIM_HDMI_CEC_DISABLE_STREAM_PATH`` is defined (compile-time guard).
     - Returns ``OK``; zero ioctl calls
     - Standard
   * - 19
     - ``HDISHIM_HDMICEC_Control_CecEnable_UpdatesUserCecEnableFieldTestPositive``
     - Calls HDISHIM_HDMICEC_Control(SHIM_HDMI_CEC_ENABLE, FALSE).  Verifies
       g_hdmicec.user_cec_enable is set to FALSE and function returns OK.
     - Returns ``OK``; ``g_hdmicec.user_cec_enable == FALSE``
     - Standard
   * - 20
     - ``SHIM_hdmiCEC_standby_EnterStandby_UserDisabled_SkipsCecPositive``
     - user_cec_enable=FALSE, val=TRUE.  Function returns NOT_OK immediately;
       no ioctl calls made (all CEC skipped by user policy gate).
     - Returns ``NOT_OK``; zero ioctl calls
     - Standard
   * - 21
     - ``SHIM_hdmiCEC_standby_ExitStandby_UserDisabled_SkipsCecPositive``
     - user_cec_enable=FALSE, val=FALSE.  Function returns NOT_OK immediately;
       no ioctl calls made (broadcast-power-on fallback also skipped).
     - Returns ``NOT_OK``; zero ioctl calls
     - Standard
   * - 22
     - ``HDISHIM_HDMICEC_Control_OneTouchEnable_UpdatesUserOtpFieldTestPositive``
     - Calls HDISHIM_HDMICEC_Control(SHIM_HDMI_CEC_ONE_TOUCH_ENABLE, FALSE).  Verifies
       g_hdmicec.user_one_touch_play_enable is set to FALSE and function
       returns OK.
     - Returns ``OK``; ``g_hdmicec.user_one_touch_play_enable == FALSE``
     - Standard
   * - 23
     - ``SHIM_hdmiCECOneTouchPlay_TrueUserOtpDisabled_SkipsIoctlTestNegative``
     - user_one_touch_play_enable=FALSE, value=TRUE.  IMAGE_VIEW_ON is sent and
       ACTIVE_SOURCE is skipped.
     - Returns ``OK``; one ioctl call
     - Standard
   * - 24
     - ``SHIM_hdmiCEC_standby_ExitStandby_UserOtpDisabled_SkipsOtpCommandsTestNegative``
     - user_one_touch_play_enable=FALSE, val=FALSE (exit standby).  Internally
       calls SHIM_hdmiCECOneTouchPlay(TRUE) which sends IMAGE_VIEW_ON and skips
       ACTIVE_SOURCE.  One ioctl call made.
     - Returns ``NOT_OK``; one ioctl call
     - Standard
   * - 25
     - ``SHIM_hdmiCECOneTouchPlay_FalseUserOtpDisabled_BothOpcodesSentTestPositive``
     - user_one_touch_play_enable=FALSE, value=FALSE.  INACTIVE_SOURCE is
       skipped and STANDBY is sent.
     - Returns ``OK``; one ioctl call
     - Standard
   * - 26
     - ``SHIM_hdmiCECOneTouchPlay_FalseTvActiveSourceNotStb_SkipsInactiveAndStandbyTestPositive``
     - Three-step sequence testing TV active source flag lifecycle:
       (1) FALSE with flag=TRUE → sends INACTIVE_SOURCE, skips STANDBY (1 ioctl);
       (2) TRUE → sends IMAGE_VIEW_ON + ACTIVE_SOURCE, clears flag to FALSE (2 ioctls);
       (3) FALSE with flag=FALSE → sends INACTIVE_SOURCE + STANDBY (2 ioctls).
       Validates that ACTIVE_SOURCE transmission clears the suppression state.
     - All calls return ``OK``; ioctl counts: 1, 2, 2
     - Standard
   * - 27
     - ``SHIM_hdmiCEC_HandleRoutingOpcodeFromTv_RoutingChangeToStb_ClearsSuppressionTestPositive``
     - SHIM_hdmiCEC_UpdateTvActiveSourceNotStbState handles ROUTING_CHANGE (0x80)
       with new routing path (bytes [3:4]) matching STB physical address (0x10, 0x00).
       Function compares addresses and sets flag to FALSE (STB IS active source).
     - ``f_hdmi_cec_tv_active_source_is_not_stb`` becomes ``FALSE``
     - Standard
   * - 28
     - ``SHIM_hdmiCEC_HandleRoutingOpcodeFromTv_UnhandledOpcode_LeavesStateUnchangedTestPositive``
     - SHIM_hdmiCEC_UpdateTvActiveSourceNotStbState called with INACTIVE_SOURCE
       opcode (not handled by the function). Only ROUTING_CHANGE and SET_STREAM_PATH
       are processed; other opcodes leave the flag unchanged. Validates that unhandled
       opcodes don't modify state.
     - ``f_hdmi_cec_tv_active_source_is_not_stb`` remains ``FALSE`` (unchanged)
     - Standard
   * - 29
     - ``SHIM_hdmiCEC_HandleRoutingOpcodeFromTv_ActiveSourceOpcode_NoLongerHandledTestPositive``
     - HDMI_CEC_OPCODE_ACTIVE_SOURCE (0x82) is no longer processed by
       SHIM_hdmiCEC_UpdateTvActiveSourceNotStbState. Calling it with
       ACTIVE_SOURCE (length 3, path 0x20, 0x00) must leave the TV active
       source tracking flag unchanged (FALSE), identical to any other
       unhandled opcode.
     - ``f_hdmi_cec_tv_active_source_is_not_stb`` remains ``FALSE`` (unchanged)
     - Standard
   * - 30
     - ``SHIM_hdmiCEC_HandleRoutingOpcodeFromTv_RoutingChangeInvalidLength_LeavesStateUnchangedTestPositive``
     - ROUTING_CHANGE tracking requires exact payload length 5 bytes.
      Any other length is ignored and must not modify suppression state.
     - ``f_hdmi_cec_tv_active_source_is_not_stb`` remains ``FALSE`` (unchanged)
     - Standard
   * - 31
     - ``SHIM_hdmiCEC_HandleRoutingOpcodeFromTv_RequestActiveSource_NotHandledByUpdateTestPositive``
     - ``HDMI_CEC_OPCODE_REQUEST_ACTIVE_SOURCE`` (0x85) is handled in
      ``SHIM_HDMI_EventHandlerTask`` by calling
      ``SHIM_hdmiCEC_request_active_source``; it is not processed by
      ``SHIM_hdmiCEC_UpdateTvActiveSourceStatus``. Passing it to that
      function must not modify the tracking flag.
     - ``f_hdmi_cec_tv_active_source_is_not_stb`` remains ``FALSE`` (unchanged)
     - Standard
   * - 32
     - ``SHIM_hdmiCEC_HandleRoutingOpcodeFromTv_SetStreamPathAwayFromStb_SetsSuppressionTestPositive``
     - SET_STREAM_PATH (0x86) with a physical address different from the STB
      address triggers the suppression flag to be set to TRUE (STB is not the
      active input).
     - ``f_hdmi_cec_tv_active_source_is_not_stb`` becomes ``TRUE``
     - Standard
   * - 33
     - ``SHIM_hdmiCEC_request_active_source_CecEnabledWriteSucceedsTestPositive``
     - user_one_touch_play_enable=TRUE, cec_logical_address=3.
      ``cecWriteIoctl`` (ioctl) returns 0. The function builds the
      ACTIVE_SOURCE CEC message and calls cecWriteIoctl once; returns OK.
     - Returns ``OK``; one ioctl call
     - Standard
   * - 34
     - ``SHIM_hdmiCEC_request_active_source_CecEnabledWriteFailsTestNegative``
     - user_one_touch_play_enable=TRUE, cec_logical_address=3.
      ``cecWriteIoctl`` returns -1. Status is set to NOT_OK in the
      ``if (rv < 0)`` branch.
     - Returns ``NOT_OK``; one ioctl call
     - Standard
   * - 35
     - ``SHIM_hdmiCEC_request_active_source_OtpDisabledReturnsOkTestPositive``
     - user_one_touch_play_enable=FALSE. The
      ``if(g_hdmicec.user_one_touch_play_enable)`` block is skipped; no ioctl
      calls made. Status retains its initial value of OK.
     - Returns ``OK``; zero ioctl calls
     - Standard
   * - 36
     - ``SHIM_hdmiCECOneTouchPlay_TrueUserOtpDisabled_DoesNotClearSuppressionFlagTestPositive``
     - user_one_touch_play_enable=FALSE, flag initially TRUE. Calls
      SHIM_hdmiCECOneTouchPlay(TRUE); IMAGE_VIEW_ON ioctl is sent (1 call)
      but the ACTIVE_SOURCE branch is skipped (else-branch). The flag
      f_hdmi_cec_tv_active_source_is_not_stb must remain TRUE because it is
      only cleared inside the user_one_touch_play_enable=TRUE branch.
     - Returns ``OK``; one ioctl call; flag stays ``TRUE``
     - Standard

**Total test cases: 36**
