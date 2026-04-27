NATHDMICEC Test Cases Documentation
===================================

This document describes L1 tests implemented in ``nathdmicecTest.cpp`` for the
native HDMI CEC JNI bridge.

Component Under Test
--------------------

* **Component:** EpgEngine Native HDMI CEC JNI bridge
* **Source File:** ``nathdmicec.c``
* **Test File:** ``nathdmicecTest.cpp``

Test Suite Overview
-------------------

This test suite validates JNI-to-ENGAPI mapping for HDMI CEC enable and
One-Touch-Play controls, including boolean conversion behavior and API failure
propagation. CEC and OTP JNI bridge functions share the same mapping logic;
each pair is validated together to avoid duplication.

Test Case Details
-----------------

.. list-table::
   :widths: 5 35 40 20
   :header-rows: 1

   * - Sr.No.
     - Test Case/Test Suite Name
     - Scenarios covered
     - Expected Result
   * - 1
     - ``NATHDMICEC_nativeIsGetters_JniTrueWhenEnabled_positive``
     - Both IsEnabled and IsOTP map enabled state to JNI_TRUE.
     - ``JNI_TRUE``
   * - 2
     - ``NATHDMICEC_nativeIsGetters_JniFalseWhenDisabled_positive``
     - Both IsEnabled and IsOTP map disabled state to JNI_FALSE.
     - ``JNI_FALSE``
   * - 3
     - ``NATHDMICEC_nativeIsGetters_JniErrorOnApiFailure_negative``
     - Both IsEnabled and IsOTP propagate JNI_ERROR on ENGAPI failure.
     - ``JNI_ERROR``
   * - 4
     - ``NATHDMICEC_nativeSetters_JniTrueMapsToTrue_positive``
     - Both SetEnabled and SetOTP forward JNI_TRUE as TRUE to ENGAPI.
     - ``JNI_OK``
   * - 5
     - ``NATHDMICEC_nativeSetters_NonTrueMapsToFalse_positive``
     - Both SetEnabled and SetOTP forward JNI_FALSE as FALSE to ENGAPI.
     - ``JNI_OK``
   * - 6
     - ``NATHDMICEC_nativeSetters_JniErrorOnApiFailure_negative``
     - Both SetEnabled and SetOTP propagate JNI_ERROR on ENGAPI failure.
     - ``JNI_ERROR``
