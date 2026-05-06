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
*   ``HDISHIM_GetHDMICecDiagInfo`` — public API for retrieving CEC diagnostic
    information (opcode and write status) via ``UBYTE*`` output parameters.
    Tests cover null-parameter validation, TIMEOUT and HOSTUNREACHABLE error
    paths triggered through ``SHIM_hdmiCECOneTouchPlay``, and partial
    (single-parameter) output retrieval.

The CEC functions are exercised through mock objects for ``ioctl`` (via the
``--wrap=ioctl`` linker option) and ``OSQPostToCore``.  ``SHIM_HDMI_t`` device
state is managed via the ``SHIM_HDMI_L1_TEST`` helper functions compiled into
the production source (``SHIM_hdmi_TestSetupCEC``,
``SHIM_hdmi_TestSetupStreamPathCEC``, ``SHIM_hdmiCEC_set_stream_path_L1Test``).

Test Case Details
-----------------

The following table provides a detailed breakdown of all 24 test cases.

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
     - CEC enabled, value=TRUE.  Both IMAGE_VIEW_ON and ACTIVE_SOURCE ioctl
       writes succeed (return 0).
     - Returns ``OK``
     - Standard
   * - 2
     - ``SHIM_hdmiCECOneTouchPlay_TrueFirstWriteFailsTestNegative``
     - CEC enabled, value=TRUE.  IMAGE_VIEW_ON write fails (-1); ACTIVE_SOURCE
       write succeeds (0).  Status reflects the last write (OK).
     - Returns ``OK``
     - Standard
   * - 3
     - ``SHIM_hdmiCECOneTouchPlay_TrueBothWritesFailTestNegative``
     - CEC enabled, value=TRUE.  Both IMAGE_VIEW_ON and ACTIVE_SOURCE writes
       fail (-1).  Status remains NOT_OK.
     - Returns ``NOT_OK``
     - Standard
   * - 4
     - ``SHIM_hdmiCECOneTouchPlay_FalseBothWritesSucceedTestPositive``
     - CEC enabled, value=FALSE.  INACTIVE_SOURCE and STANDBY writes both
       succeed (0).
     - Returns ``OK``
     - Standard
   * - 5
     - ``SHIM_hdmiCECOneTouchPlay_FalseStandbyWriteFailsReturnsNotOkTestNegative``
     - CEC enabled, value=FALSE.  INACTIVE_SOURCE succeeds (0); STANDBY write
       fails (-1).  Validates the PR #1644 fix: failed STANDBY write must set
       status=NOT_OK.
     - Returns ``NOT_OK``
     - Standard
   * - 6
     - ``SHIM_hdmiCECOneTouchPlay_FalseBothWritesFailTestNegative``
     - CEC enabled, value=FALSE.  Both INACTIVE_SOURCE and STANDBY writes fail
       (-1).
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
     - val=TRUE, CEC enabled.  Calls OneTouchPlay(FALSE); both INACTIVE_SOURCE
       and STANDBY writes succeed.  standby() always returns NOT_OK.
     - Returns ``NOT_OK``
     - Standard
   * - 9
     - ``SHIM_hdmiCEC_standby_ExitStandbyCecEnabledTestPositive``
     - val=FALSE, CEC enabled.  Calls OneTouchPlay(TRUE); both IMAGE_VIEW_ON
       and ACTIVE_SOURCE writes succeed.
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
     - ``HDISHIM_GetHDMICecDiagInfo_NullParamsReturnsParameterErrorTestNegative``
     - Both ``cec_opcode`` and ``cec_write_status`` are NULL.  Null-parameter
       validation path inside ``HDISHIM_GetHDMICecDiagInfo``.
     - Returns ``PARAMETER_ERROR``
     - Standard
   * - 20
     - ``HDISHIM_GetHDMICecDiagInfo_AfterImageViewOnTimeoutTestNegative``
     - OneTouchPlay(TRUE) with both ioctls returning -1 and errno=ETIMEDOUT.
       ``StoreDiagInfo`` stores ACTIVE_SOURCE/TIMEOUT as the last failed write.
       Then ``HDISHIM_GetHDMICecDiagInfo`` is called with valid output pointers.
     - Returns ``OK``; ``cec_write_status`` ==
       ``HDMI_CEC_DIAG_WRITE_STATUS_TIMEOUT``
     - Standard
   * - 21
     - ``HDISHIM_GetHDMICecDiagInfo_AfterStandbyHostUnreachableTestNegative``
     - OneTouchPlay(FALSE) with both INACTIVE_SOURCE and STANDBY ioctls
       returning -1 and errno=EHOSTUNREACH.  Last stored diagnostic entry is
       STANDBY/HOSTUNREACHABLE.
     - Returns ``OK``; ``cec_opcode`` ==
       ``HDMI_CEC_DIAG_OPCODE_STANDBY``; ``cec_write_status`` ==
       ``HDMI_CEC_DIAG_WRITE_STATUS_HOSTUNREACHABLE``
     - Standard
   * - 22
     - ``HDISHIM_GetHDMICecDiagInfo_OnlyOpcodeParamTestPositive``
     - OneTouchPlay(TRUE) fails with ETIMEDOUT.  ``HDISHIM_GetHDMICecDiagInfo``
       called with valid ``cec_opcode`` but NULL ``cec_write_status``.
       Function must skip the NULL status pointer and return OK.
     - Returns ``OK``
     - Standard
   * - 23
     - ``HDISHIM_GetHDMICecDiagInfo_OnlyStatusParamTestPositive``
     - OneTouchPlay(TRUE) fails with ETIMEDOUT.  ``HDISHIM_GetHDMICecDiagInfo``
       called with NULL ``cec_opcode`` but valid ``cec_write_status``.
       Function must skip the NULL opcode pointer and return OK.
     - Returns ``OK``
     - Standard
   * - 24
     - ``HDISHIM_GetHDMICecDiagInfo_AfterOneTouchPlayHostUnreachableTestNegative``
     - OneTouchPlay(TRUE) with both IMAGE_VIEW_ON and ACTIVE_SOURCE ioctls
       returning -1 and errno=EHOSTUNREACH.  Verifies HOSTUNREACHABLE status
       is stored and retrieved correctly.
     - Returns ``OK``; ``cec_write_status`` ==
       ``HDMI_CEC_DIAG_WRITE_STATUS_HOSTUNREACHABLE``
     - Standard

**Total test cases: 24**

