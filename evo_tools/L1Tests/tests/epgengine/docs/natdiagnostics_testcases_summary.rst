EpgEngine Diagnostics L1 Test Cases
====================================

This document describes the L1 tests for ``natdiagnostics.c`` in
``natdiagnosticsTest.cpp``.

Component Under Test
--------------------

* **Component:** EpgEngine native diagnostics JNI bridge
* **Source file:** ``engine/epgengine/Native/code/com/nds/epg/diagnostics/natdiagnostics.c``
* **Test file:** ``evo_tools/L1Tests/tests/epgengine/diagnostics/natdiagnosticsTest.cpp``

Test Suite Overview
-------------------

The suite contains 22 tests: 21 enabled and one disabled. It covers HDMI CEC
diagnostics, FP monitor diagnostics, subscriber-management network status
retrieval, and channel-segmentation diagnostics. Coverage includes null inputs,
API errors, null Java object references, field propagation, report states,
error-code conversion, and persistent-string cleanup. The channel-segmentation
success test is disabled because its required string/array helpers are bound to
a separate mock whose headers conflict with this test's stubs.
Subscriber result tests check the JNI bridge arguments through mocks; they do
not exercise Java VM field conversion.

Test Case Details
-----------------

.. list-table::
   :widths: 5 44 29 12 10
   :header-rows: 1

   * - No.
     - Test case
     - Scenario
     - Expected result
     - Type
   * - 1
     - ``NATDIAGNOSTICS_natGetHDMICECDiagInfo_NullEnv_TestNegative``
     - Null JNI environment; native API and JNI helpers are not called.
     - ``JNI_ERROR``
     - Negative
   * - 2
     - ``NATDIAGNOSTICS_natGetHDMICECDiagInfo_NullJavaObj_TestNegative``
     - Null Java diagnostics object; native API is not called.
     - ``JNI_ERROR``
     - Negative
   * - 3
     - ``NATDIAGNOSTICS_natGetHDMICECDiagInfo_EngApiReturnsError_TestNegative``
     - HDMI CEC diagnostics API returns ``ERROR``.
     - ``JNI_ERROR``
     - Negative
   * - 4
     - ``NATDIAGNOSTICS_natGetHDMICECDiagInfo_NullObjRef_TestNegative``
     - Native API succeeds, but Java object reference lookup returns null.
     - ``JNI_ERROR``
     - Negative
   * - 5
     - ``NATDIAGNOSTICS_natGetHDMICECDiagInfo_SuccessPath_TestPositive``
     - Propagates CEC opcode and write-error status to the Java long setters.
     - ``JNI_OK``
     - Positive
   * - 6
     - ``NATDIAGNOSTICS_natGetFPMonitorDiagInfo_NullEnv_TestNegative``
     - Null JNI environment; FP monitor API and JNI helpers are not called.
     - ``JNI_ERROR``
     - Negative
   * - 7
     - ``NATDIAGNOSTICS_natGetFPMonitorDiagInfo_NullJavaObj_TestNegative``
     - Null Java FP monitor object; native API is not called.
     - ``JNI_ERROR``
     - Negative
   * - 8
     - ``NATDIAGNOSTICS_natGetFPMonitorDiagInfo_EngApiReturnsError_TestNegative``
     - FP monitor API returns ``ERROR``.
     - ``JNI_ERROR``
     - Negative
   * - 9
     - ``NATDIAGNOSTICS_natGetFPMonitorDiagInfo_NullObjRef_TestNegative``
     - FP monitor API succeeds, but Java object reference lookup returns null.
     - ``JNI_ERROR``
     - Negative
   * - 10
     - ``NATDIAGNOSTICS_natGetFPMonitorDiagInfo_SuccessPath_TestPositive``
     - FP monitor API succeeds and populates the diagnostics result.
     - ``JNI_OK``
     - Positive
   * - 11
     - ``NATDIAGNOSTICS_natGetSubscriberMgmtNWStatus_NullEnv_TestNegative``
     - Null JNI environment; report retrieval, conversion, reference operations, and field writes are not called.
     - ``JNI_ERROR``
     - Negative
   * - 12
     - ``NATDIAGNOSTICS_natGetSubscriberMgmtNWStatus_NullJavaObj_TestNegative``
     - Null Java result object; report retrieval and JNI helpers are not called.
     - ``JNI_ERROR``
     - Negative
   * - 13
     - ``NATDIAGNOSTICS_natGetSubscriberMgmtNWStatus_NullObjRef_TestNegative``
     - Verifies report retrieval, string conversion, persistent registration, null object lookup, and cleanup order; no fields are written.
     - ``JNI_ERROR``
     - Negative
   * - 14
     - ``NATDIAGNOSTICS_natGetSubscriberMgmtNWStatus_NotAvailable_TestPositive``
     - Timestamp zero, ``SBS_STATUS_INVALID``, and an empty error code are passed to the Java field setters.
     - ``JNI_OK``
     - Positive
   * - 15
     - ``NATDIAGNOSTICS_natGetSubscriberMgmtNWStatus_Success_TestPositive``
     - Timestamp ``1720000000``, ``SBS_STATUS_SUCCESS``, and error code ``200`` are passed to the Java field setters.
     - ``JNI_OK``
     - Positive
   * - 16
     - ``NATDIAGNOSTICS_natGetSubscriberMgmtNWStatus_Failure_TestPositive``
     - Timestamp ``1720000100``, ``SBS_STATUS_FAILED``, and error code ``500`` are passed to the Java field setters.
     - ``JNI_OK``
     - Positive
   * - 17
     - ``NATDIAGNOSTICS_natGetSubscriberMgmtNWStatus_BoundaryValues_TestPositive``
     - Checks the 32-bit ``ULONG`` contract maximum and a 63-character null-terminated error code in the 64-byte native buffer. The converter receives ``sizeof(error_code)``; mocked setters verify forwarded arguments only.
     - ``JNI_OK``
     - Boundary
   * - 18
     - ``NATDIAGNOSTICS_natGetChannelSegmentationDiagnosticsInfo_NullEnv_TestNegative``
     - Null JNI environment; diagnostics query and JNI setters are not called.
     - ``JNI_ERROR``
     - Negative
   * - 19
     - ``NATDIAGNOSTICS_natGetChannelSegmentationDiagnosticsInfo_NullJavaObj_TestNegative``
     - Null Java result object; diagnostics query and JNI setters are not called.
     - ``JNI_ERROR``
     - Negative
   * - 20
     - ``NATDIAGNOSTICS_natGetChannelSegmentationDiagnosticsInfo_QueryFails_TestNegative``
     - Diagnostics query returns ``ERROR``.
     - ``JNI_ERROR``
     - Negative
   * - 21
     - ``NATDIAGNOSTICS_natGetChannelSegmentationDiagnosticsInfo_ObjRefNull_TestNegative``
     - Diagnostics query succeeds, but Java object reference lookup returns null.
     - ``JNI_ERROR``
     - Negative
   * - 22
     - ``DISABLED_NATDIAGNOSTICS_natGetChannelSegmentationDiagnosticsInfo_Success_TestPositive``
     - Successful query and object lookup verify numeric field setters; execution stops at the shared string-helper mock boundary.
     - Not run
     - Disabled
