.. _s20_t8_audiovolumemuteonitvservicetest:

S20_T8_AudioVolumeMuteOniTVServiceTest
======================================

Test Scope
----------

This test case verifies the volume increase/decrease and mute/unmute functionality of the AudioControl API on an iTV service. It ensures that audio volume can be adjusted up and down, and that mute/unmute operations work correctly, with all states accurately reported by the system.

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
       - Channel is tuned successfully and ready for audio control tests.
       - Ensures the test environment is set up with the correct channel and parameters.
   *   - **TestCase 1: Volume Increase**
       -   - Get current audio output level.
           - Increase volume by 20 (up to max 100).
           - Set new volume.
           - Wait for 1 second.
           - Get and verify new audio output level.
       - Volume is increased successfully; new volume matches expected value.
       - Validates that the audio volume increase operation works as expected.
   *   - **TestCase 2: Volume Decrease**
       -   - Decrease volume by 30 (down to min 0).
           - Set new volume.
           - Wait for 1 second.
           - Get and verify new audio output level.
       - Volume is decreased successfully; new volume matches expected value.
       - Validates that the audio volume decrease operation works as expected.
   *   - **TestCase 3: Enable Mute**
       -   - Call AudioControl.mute(true) to enable mute.
           - Wait for 1 second.
           - Call AudioControl.isMuteEnabled() to verify mute state.
       - Mute is enabled successfully; isMuteEnabled returns true.
       - Validates that the audio mute operation works as expected.
   *   - **TestCase 4: Disable Mute**
       -   - Call AudioControl.mute(false) to disable mute.
           - Wait for 1 second.
           - Call AudioControl.isMuteEnabled() to verify mute state.
       - Mute is disabled successfully; isMuteEnabled returns false.
       - Validates that the audio unmute operation works as expected.
   *   - **Exception Handling**
       -   - If exceptions occur during initialization or execution.
       - Test fails and logs the error.
       - Ensures robust error handling for invalid parameters or unexpected failures.
   *   - **Uninitialization**
       -   - Release ServiceSelector and other resources.
       - Test result set to PASS if all operations succeed; else FAIL.
       - Cleans up resources after test execution.

Implementation Notes
--------------------

- Uses ServiceSelector for channel tuning and AudioControl API for volume/mute operations.
- Defensive exception handling is implemented for service selection, parameter extraction, and test execution.
- Result is set to PASS only if all volume and mute/unmute operations succeed; otherwise, it is set to FAIL.