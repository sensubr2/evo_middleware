.. _s21_t5_reminderpopupsettings:

S21_T5_ReminderPopUpSettingsTest
================================

Test Scope
----------

This test case verifies valid scenarios for Auto Tune Option and Event Reminder Notification Time functionality using VideoControl and DisplayControl APIs.  
It covers all auto tune time values configured in `droid.cfg` under the section `BANNER_SETTINGS` as `AUTO_TUNE_TIME_X`.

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
           - Read configuration from droid.cfg for service number and auto tune time values.
           - Tune to the specified HD service number.
           - Initialize DisplayControl and VideoControl.
       - Channel is tuned successfully and DisplayControl/VideoControl are ready for test execution.
       - Ensures the test environment is set up with the correct service and control APIs.
   *   - **Pre-Test Logging**
       -   - Log current auto tune option and event reminder notification time before running test values.
       - Logs the initial values for debug and validation.
       - Provides debug information for hardware and configuration state.
   *   - **TestCase: Auto Tune Option & Event Reminder Notification Time Values**
       -   - For each auto tune time value from configuration:
               - Set auto tune option to enabled (if not already).
               - Set event reminder notification time using DisplayControl.
               - Validate that both values are set correctly.
               - Restore the original auto tune option and event reminder notification time after each test.
       - Test passes if all auto tune time values are applied and validated successfully.
       - Validates each configured auto tune and event reminder scenario.
   *   - **Error Handling**
       -   - If service tuning fails, DisplayControl/VideoControl is null, or values cannot be applied/validated.
       - Test fails and logs the error.
       - Ensures robust error handling for invalid parameters or unexpected failures.
   *   - **Uninitialization**
       -   - Release ServiceSelector, DisplayControl, VideoControl, and parameters.
       - 
       - Cleans up resources after test execution.

Implementation Notes
--------------------

- Uses ServiceSelector for channel tuning and DisplayControl/VideoControl APIs for auto tune and event reminder settings.
- Defensive exception handling is implemented for service selection, configuration reading, and test execution.
- Result is set to PASS only if all steps are validated successfully; otherwise, it is set to FAIL.
- Configuration for auto tune time values is managed via droid.cfg with keys `AUTO_TUNE_TIME_1` to `AUTO_TUNE_TIME_6`.