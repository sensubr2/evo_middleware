.. _s20_t5_audiopreferredlanguagetest:

S20_T5_AudioPreferredLanguageTest
=================================

Test Scope
----------

This test case verifies the functionality of setting and validating the preferred audio language and device output mode using the AudioControl API. It covers:

*   Changing the preferred audio language between "hin" and "eng".
*   Setting and validating the audio device output mode.
*   Validating input audio preference and Dolby Digital output mode.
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
           - Decide two languages to set (e.g., "hin" and "eng").
           - Set preferred audio language to langToSet1.
           - Set input audio preference and device output mode.
       - Channel is tuned and audio control is ready for language preference tests.
       - Ensures the test environment is set up with the correct channel and audio control objects.
   *   - **TestCase 1: Set and Validate Preferred Language 1**
       -   - Set preferred audio language to langToSet1 (e.g., "hin").
           - Set input audio preference and device output mode.
           - Validate the preferred audio language is set correctly.
           - Validate the audio device output mode and input audio preference.
           - Validate Dolby Digital output mode.
       - Preferred audio language, output mode, and Dolby Digital mode are set and validated as expected.
       - Verifies that the system correctly applies and reports the first language preference.
   *   - **TestCase 2: Set and Validate Preferred Language 2**
       -   - Set preferred audio language to langToSet2 (e.g., "eng").
           - Set input audio preference and device output mode.
           - Validate the preferred audio language is set correctly.
           - Validate the audio device output mode and input audio preference.
           - Validate Dolby Digital output mode.
       - Preferred audio language, output mode, and Dolby Digital mode are set and validated as expected.
       - Verifies that the system correctly applies and reports the second language preference.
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