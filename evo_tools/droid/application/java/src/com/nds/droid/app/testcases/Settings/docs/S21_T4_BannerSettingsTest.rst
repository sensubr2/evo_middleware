.. _s21_t4_bannersettings:

S21_T4_BannerSettingsTest
=========================

Test Scope
----------

This test case verifies valid scenarios for Banner Time functionality using the DisplayControl API.  
It covers all banner time values configured in `droid.cfg` under the section `BANNER_SETTINGS` as `BANNER_TIME_X`.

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
           - Read configuration from droid.cfg for service number and banner time values.
           - Tune to the specified HD service number.
           - Initialize DisplayControl.
       - Channel is tuned successfully and DisplayControl is ready for test execution.
       - Ensures the test environment is set up with the correct service and display control.
   *   - **Pre-Test Logging**
       -   - Log current banner time before running test values.
       - Logs the initial banner time for debug and validation.
       - Provides debug information for hardware and configuration state.
   *   - **TestCase: Banner Time Values**
       -   - For each banner time value from configuration:
               - Set banner time using DisplayControl.
               - Validate that the banner time is set correctly.
               - Restore the original banner time after each test.
       - Test passes if all banner time values are applied and validated successfully.
       - Validates each configured banner time scenario.
   *   - **Error Handling**
       -   - If service tuning fails, DisplayControl is null, or banner time cannot be applied/validated.
       - Test fails and logs the error.
       - Ensures robust error handling for invalid parameters or unexpected failures.
   *   - **Uninitialization**
       -   - Release ServiceSelector, DisplayControl, and parameters.
       - 
       - Cleans up resources after test execution.

Implementation Notes
--------------------

- Uses ServiceSelector for channel tuning and DisplayControl API for banner time settings.
- Defensive exception handling is implemented for service selection, configuration reading, and test execution.
- Result is set to PASS only if all steps are validated successfully; otherwise, it is set to FAIL.
- Configuration for banner time values is managed via droid.cfg with keys `BANNER_TIME_1` to `BANNER_TIME_10`.