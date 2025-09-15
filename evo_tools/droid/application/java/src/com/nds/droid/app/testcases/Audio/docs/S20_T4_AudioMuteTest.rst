.. _s20_t4_audiomutetest:

S20_T4_AudioMuteTest
====================

Test Scope
----------

This test case verifies the mute and unmute functionality of the AudioControl API. It ensures that audio can be muted and unmuted correctly, and that the mute state is accurately reported by the system.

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
       - Channel is tuned successfully and ready for mute/unmute tests.
       - Ensures the test environment is set up with the correct channel and parameters.
   *   - **TestCase 1: Enable Mute**
       -   - Call AudioControl.mute(true) to enable mute.
           - Wait for 1 second.
           - Call AudioControl.isMuteEnabled() to verify mute state.
       - Mute is enabled successfully; isMuteEnabled returns true.
       - Validates that the audio mute operation works as expected.
   *   - **TestCase 2: Disable Mute**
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
       - Test result set to PASS if mute/unmute operations succeed; else FAIL.
       - Cleans up resources after test execution.

Implementation Notes
--------------------

- Uses ServiceSelector for channel tuning and AudioControl API for mute/unmute operations.
- Defensive exception handling is implemented for service selection, parameter extraction, and test execution.
- Result is set to PASS only if both mute and unmute operations succeed; otherwise, it is set to FAIL.