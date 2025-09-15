.. _s20_t2_audio_errorscenario:

S20_T2_Audio_ErrorScenario
==========================

Test Scope
----------

This test case verifies error scenarios for Audio functionality, specifically covering the following native test cases:

*   AUDIO_TESTCASE_163
*   AUDIO_TESTCASE_165
*   AUDIO_TESTCASE_166

It ensures correct handling of invalid or error conditions during audio operations, including proper error reporting and robustness against unexpected parameters.

Test Steps and Expected Results
-------------------------------

.. list-table::
   :widths: 10 20 20 50
   :header-rows: 1

   *   - Use Case
       - Steps
       - Expected Result
       - Description
   *   - **Initialization**
       -   - Initialize ServiceSelector.
           - Extract TESTCASE_ID and CHANNEL_NUMBER from parameters.
           - Tune to the specified channel.
           - Wait for 10 seconds to stabilize.
       - Channel is tuned successfully and ready for audio error scenario execution.
       - Ensures the test environment is set up with the correct channel and parameters.
   *   - **TestCase 1: AUDIO_TESTCASE_163**
       -   - Execute native test case with TESTCASE_ID corresponding to AUDIO_TESTCASE_163.
       - Test passes if native execution returns PASS; fails otherwise.
       - Validates error handling for AUDIO_TESTCASE_163.
   *   - **TestCase 2: AUDIO_TESTCASE_165**
       -   - Execute native test case with TESTCASE_ID corresponding to AUDIO_TESTCASE_165.
       - Test passes if native execution returns PASS; fails otherwise.
       - Validates error handling for AUDIO_TESTCASE_165.
   *   - **TestCase 3: AUDIO_TESTCASE_166**
       -   - Execute native test case with TESTCASE_ID corresponding to AUDIO_TESTCASE_166.
       - Test passes if native execution returns PASS; fails otherwise.
       - Validates error handling for AUDIO_TESTCASE_166.
   *   - **Exception Handling**
       -   - If sequenceId is unknown or null, or if exceptions occur during initialization or execution.
       - Test fails and logs the error.
       - Ensures robust error handling for invalid parameters or unexpected failures.
   *   - **Uninitialization**
       -   - Release NativeTestCaseExecutor, ServiceSelector, and parameters.
       - 
       - Cleans up resources after test execution.

Implementation Notes
--------------------

- Uses ServiceSelector for channel tuning and NativeTestCaseExecutor for executing native audio test cases.
- Defensive exception handling is implemented for service selection, parameter extraction, and test execution.
- Result is set to PASS only if the native test case returns PASS; otherwise, it is set to FAIL.