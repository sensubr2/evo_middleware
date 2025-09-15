.. _s20_t6_audiopreferredlanguagerftest:

S20_T6_AudioPreferredLanguageRFTest
===================================

Test Scope
----------

This test case verifies the functionality of setting and validating the preferred audio language and device output mode (RF) using the AudioControl API. It covers:

*   Setting the preferred audio language to "hin" and "eng".
*   Setting and validating the audio device output mode to DOLBYDIGITAL_OUTPUT_UNDECODED_AC3_PLUS.
*   Validating input audio preference and Dolby Digital output mode (RF).
*   Ensuring correct restoration of original settings after test execution.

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
           - Extract CHANNEL_NUMBER from parameters.
           - Tune to the specified channel.
           - Wait for 5 seconds to stabilize.
           - Obtain SystemManager and AudioControl instances.
           - Save the original preferred audio language.
           - Set preferred audio language to "hin".
           - Set input audio preference and device output mode (RF).
       - Channel is tuned and audio control is ready for language preference RF tests.
       - Ensures the test environment is set up with the correct channel and audio control objects.
   *   - **TestCase 1: Set and Validate Preferred Language "hin"**
       -   - Set preferred audio language to "hin".
           - Set input audio preference and device output mode.
           - Validate the preferred audio language is set to "hin".
           - Validate the audio device output mode and input audio preference.
           - Validate Dolby Digital output mode is set to RF.
       - Preferred audio language, output mode, and Dolby Digital mode are set and validated as expected.
       - Verifies that the system correctly applies and reports the "hin" language preference with RF output.
   *   - **TestCase 2: Set and Validate Preferred Language "eng"**
       -   - Set preferred audio language to "eng".
           - Set input audio preference and device output mode.
           - Validate the preferred audio language is set to "eng".
           - Validate the audio device output mode and input audio preference.
           - Validate Dolby Digital output mode is set to RF.
       - Preferred audio language, output mode, and Dolby Digital mode are set and validated as expected.
       - Verifies that the system correctly applies and reports the "eng" language preference with RF output.
   *   - **Exception Handling**
       -   - If exceptions occur during initialization or execution.
       - Test fails and logs the error.
       - Ensures robust error handling for invalid parameters or unexpected failures.
   *   - **Uninitialization**
       -   - Restore the original preferred audio language.
           - Release ServiceSelector and other resources.
       - Test result set to PASS if all language and mode operations succeed; else FAIL.
       - Cleans up resources and restores original settings after test execution.

Implementation Notes
--------------------

- Uses ServiceSelector for channel tuning and AudioControl/SystemManager APIs for language and mode operations.
- Defensive exception handling is implemented for service selection, parameter extraction, and test execution.
- Result is set to PASS only if all language and mode operations succeed; otherwise, it is set to FAIL.