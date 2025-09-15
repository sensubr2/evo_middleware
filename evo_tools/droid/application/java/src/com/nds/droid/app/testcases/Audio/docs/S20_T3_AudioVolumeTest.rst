.. _s20_t3_audiovolumetest:

S20_T3_AudioVolumeTest
======================

Test Scope
----------

This test case verifies the Audio volume control functionality using the AudioControl API. It covers:

*   Increasing the audio output volume by a defined step.
*   Decreasing the audio output volume by a defined step.
*   Validating that the volume changes are correctly applied and within expected tolerance.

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
       - Channel is tuned successfully and ready for volume control tests.
       - Ensures the test environment is set up with the correct channel and parameters.
   *   - **TestCase 1: Increase Volume**
       -   - Get the initial audio output level.
           - Increase the volume by 20 units (up to a maximum of 100).
           - Set the new volume using AudioControl.setAudioOutputLevel().
           - Wait for 1 second.
           - Get the new audio output level.
       - Volume is increased to the expected level within a tolerance of 1 unit.
       - Validates that the volume increase operation works as expected.
   *   - **TestCase 2: Decrease Volume**
       -   - Decrease the volume by 30 units (not below 0).
           - Set the new volume using AudioControl.setAudioOutputLevel().
           - Wait for 1 second.
           - Get the new audio output level.
       - Volume is decreased to the expected level within a tolerance of 1 unit.
       - Validates that the volume decrease operation works as expected.
   *   - **Exception Handling**
       -   - If exceptions occur during initialization or execution.
       - Test fails and logs the error.
       - Ensures robust error handling for invalid parameters or unexpected failures.
   *   - **Uninitialization**
       -   - Release ServiceSelector and other resources.
       - Test result set to PASS if all volume operations succeed; else FAIL.
       - Cleans up resources after test execution.

Implementation Notes
--------------------

- Uses ServiceSelector for channel tuning and AudioControl API for volume operations.
- Defensive exception handling is implemented for service selection, parameter extraction, and test execution.
- Result is set to PASS only if all volume operations succeed within the defined tolerance; otherwise, it is set to FAIL.