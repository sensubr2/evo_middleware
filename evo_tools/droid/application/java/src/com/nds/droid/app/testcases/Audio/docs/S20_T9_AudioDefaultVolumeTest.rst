.. _s20_t9_audiodefaultvolumetest:

S20_T9_AudioDefaultVolumeTest
=============================

Test Scope
----------

This test case verifies the default audio output level using the AudioControl API. It ensures that the system reports a valid default volume level after tuning to a specified channel.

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
           - Extract CHANNEL_NUMBER from parameters.
           - Tune to the specified channel.
           - Wait for 5 seconds to stabilize.
           - Initialize AudioControl implementation.
       - Channel is tuned successfully and AudioControl is ready.
       - Ensures the test environment is set up with the correct channel and parameters.
   *   - **TestCase 1: Get Default Volume**
       -   - Call audioControl.getDefaultAudioOutputLevel().
           - Log the returned default volume.
           - Verify the default volume is within the valid range (0 to 100).
       - Default volume is reported and is within the valid range.
       - Validates that the system provides a valid default audio output level.
   *   - **Exception Handling**
       -   - If exceptions occur during initialization or execution.
       - Test fails and logs the error.
       - Ensures robust error handling for invalid parameters or unexpected failures.
   *   - **Uninitialization**
       -   - Release ServiceSelector and other resources.
       - Test result set to PASS if default volume is valid; else FAIL.
       - Cleans up resources after test execution.

Implementation Notes
--------------------

- Uses ServiceSelector for channel tuning and AudioControl API for querying the default volume.
- Defensive exception handling is implemented for service selection, parameter extraction, and test execution.
- Result is set to PASS only if the default volume is within the valid range; otherwise, it is set to FAIL.