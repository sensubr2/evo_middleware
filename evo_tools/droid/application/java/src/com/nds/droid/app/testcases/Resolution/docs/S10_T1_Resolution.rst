.. _s10-t1-resolution-test-details:

S10_T1_Resolution Test Case Details
====================================

This document provides a comprehensive overview of the ``S10_T1_Resolution`` test case, including its scope, test steps, and detailed descriptions.

Test Case: S10_T1_Resolution
-----------------------------

Test Scope
----------

.. list-table::
   :widths: 25 75
   :header-rows: 1

   * - Attribute
     - Description
   * - Test Objectives
     - * To test HD Port related tests by setting different resolutions for HDMI_AV_PORT.
       * Validate resolution setting to 576i for HDMI_AV_PORT.
       * Validate resolution setting to 576p for HDMI_AV_PORT.
       * Validate resolution setting to 720p for HDMI_AV_PORT.
       * Validate resolution setting to 1080i for HDMI_AV_PORT.
   * - Service Types Covered
     - * HDMI_AV_PORT resolution configurations
   * - Dependencies
     - * ``NativeTestCaseExecutor``
       * ``NativeTestCaseStatusListener``
       * ``ParameterExtractor``
       * ``ServiceSelector``
       * ``TestCaseParam``
   * - Assumptions
     - * The system has a functional HDMI_AV_PORT that can be enabled/disabled.
       * The native test case executor can handle the specified resolution test case IDs.
       * The system supports the required display resolutions (576i, 576p, 720p, 1080i).
       * Test case parameters are properly configured with valid test case IDs.
   * - Pass/Fail Criteria
     - * **Pass:** All resolution test cases complete successfully. Each test case enables HDMI_AV_PORT, gets its status, sets the specified resolution, and validates the operation through NativeTestCaseListener with test status as PASS.
       * **Fail:** Any test case fails, an exception is caught during execution, or the native test case executor returns a failure status for any resolution setting.

Test Steps and Descriptions
---------------------------

.. list-table::
   :widths: 23 77
   :header-rows: 1

   * - Test Step
     - Description
   * - Initialization
     - 1. Initialize the ``NativeTestCaseExecutor`` instance.
       2. Register the ``NativeTestCaseStatusListener`` to handle asynchronous test case callbacks.
       3. Extract the number of HD resolution tests from the test case parameters (``noOfHDResolutionTests``).
       4. Initialize counters for pass/fail tracking and exception handling.
   * - Test Case 1: 576i Resolution
     - 1. Enable the HDMI_AV_PORT.
       2. Get the status of the HDMI_AV_PORT.
       3. Set the resolution as DR_720X576I.
       4. Validate NativeTestCaseListener with currentTestCaseId and test status as PASS.
   * - Test Case 2: 576p Resolution
     - 1. Enable the HDMI_AV_PORT.
       2. Get the status of the HDMI_AV_PORT.
       3. Set the resolution as DR_720X576P.
       4. Validate NativeTestCaseListener with currentTestCaseId and test status as PASS.
   * - Test Case 3: 720p Resolution
     - 1. Enable the HDMI_AV_PORT.
       2. Get the status of the HDMI_AV_PORT.
       3. Set the resolution as DR_1280X720P.
       4. Validate NativeTestCaseListener with currentTestCaseId and test status as PASS.
   * - Test Case 4: 1080i Resolution
     - 1. Enable the HDMI_AV_PORT.
       2. Get the status of the HDMI_AV_PORT.
       3. Set the resolution as DR_1920X1080I.
       4. Validate NativeTestCaseListener with currentTestCaseId and test status as PASS.
   * - Execution Flow
     - 1. Execute test cases sequentially using ``executeNextTestCase()`` method.
       2. For each test case, extract the test case ID from parameters (``TESTCASE_ID`` + index).
       3. Execute the native test case using ``NativeTestCaseExecutor.executeNativeTestCase()``.
       4. Handle synchronous results (PASS/FAIL) or wait for asynchronous callbacks.
       5. Track pass/fail counts and continue to the next test case.
   * - Callback Handling
     - 1. The ``NativeTestCaseListener.nativeTestCaseStatus()`` method handles asynchronous test case results.
       2. Validate that the callback corresponds to the current test case ID.
       3. Update pass/fail counters based on the test case status.
       4. Continue execution with the next test case.
   * - Uninitialization
     - 1. Evaluate final results based on pass/fail counts and exception status.
       2. Set overall test result to ``PASS`` if all test cases passed and no exceptions occurred.
       3. Set overall test result to ``FAIL`` if any test case failed or exceptions were caught.
       4. Deregister the ``NativeTestCaseStatusListener`` from the executor.
       5. Clean up all objects by setting them to ``null``.

Test Parameters
---------------

.. list-table::
   :widths: 30 70
   :header-rows: 1

   * - Parameter Name
     - Description
   * - ``noOfHDResolutionTests``
     - The total number of HD resolution test cases to execute (typically 4).
   * - ``TESTCASE_ID1``
     - Native test case ID for 576i resolution test.
   * - ``TESTCASE_ID2``
     - Native test case ID for 576p resolution test.
   * - ``TESTCASE_ID3``
     - Native test case ID for 720p resolution test.
   * - ``TESTCASE_ID4``
     - Native test case ID for 1080i resolution test.

Resolution Specifications
-------------------------

.. list-table::
   :widths: 20 40 40
   :header-rows: 1

   * - Test Case
     - Resolution Format
     - Display Resolution
   * - Test Case 1
     - DR_720X576I
     - 720x576 interlaced (PAL standard definition)
   * - Test Case 2
     - DR_720X576P
     - 720x576 progressive (PAL enhanced definition)
   * - Test Case 3
     - DR_1280X720P
     - 1280x720 progressive (HD 720p)
   * - Test Case 4
     - DR_1920X1080I
     - 1920x1080 interlaced (Full HD 1080i)

Error Handling
--------------

The test case implements comprehensive error handling:

* **Exception Handling:** All major operations are wrapped in try-catch blocks to handle general exceptions.
* **Asynchronous Callback Validation:** The callback handler validates that received test case IDs match the expected current test case ID.
* **Graceful Failure:** Failed test cases are counted and logged, but execution continues with remaining test cases.
* **Resource Cleanup:** Proper deregistration of listeners and null assignment of objects in the unInit() method.
