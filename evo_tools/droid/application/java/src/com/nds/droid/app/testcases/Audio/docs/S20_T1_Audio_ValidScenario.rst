.. _s20_t1_audio_validscenario:

S20_T1_Audio_ValidScenario
==========================

Test Scope
----------

This test case verifies valid scenarios for Audio functionality, specifically covering the following native test cases:

*   AUDIO_TESTCASE_152
*   AUDIO_TESTCASE_155
*   AUDIO_TESTCASE_158

It ensures correct channel tuning and execution of the corresponding native audio test cases.

Test Steps and Expected Results
------------------------------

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
       - Channel is tuned successfully and ready for audio test execution.
       - Ensures the test environment is set up with the correct channel and parameters.
   *   - **TestCase 1: AUDIO_TESTCASE_152**
       -   - Execute native test case with TESTCASE_ID corresponding to AUDIO_TESTCASE_152.
       - Test passes if native execution returns PASS; fails otherwise.
       - Validates the scenario for AUDIO_TESTCASE_152.
   *   - **TestCase 2: AUDIO_TESTCASE_155**
       -   - Execute native test case with TESTCASE_ID corresponding to AUDIO_TESTCASE_155.
       - Test passes if native execution returns PASS; fails otherwise.
       - Validates the scenario for AUDIO_TESTCASE_155.
   *   - **TestCase 3: AUDIO_TESTCASE_158**
       -   - Execute native test case with TESTCASE_ID corresponding to AUDIO_TESTCASE_158.
       - Test passes if native execution returns PASS; fails otherwise.
       - Validates the scenario for AUDIO_TESTCASE_158.
   *   - **Error Handling**
       -   - If sequenceId is unknown or null, or if exceptions occur during initialization or execution.
       - Test fails and logs the error.
       - Ensures robust error handling for invalid parameters or unexpected failures.
   *   - **Uninitialization**
       -   - Release ServiceSelector, NativeTestCaseExecutor, and parameters.
       - 
       - Cleans up resources after test execution.

Implementation Notes
--------------------

- Uses ServiceSelector for channel tuning and NativeTestCaseExecutor for executing native audio test cases.
- Defensive exception handling is implemented for service selection, parameter extraction, and test execution.
- Result is set to PASS only if the native test case returns PASS; otherwise, it is set to FAIL.