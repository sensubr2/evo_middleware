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
       -   - Read configuration from droid.cfg for service number and banner time values.
           - Initialize DisplayControl.
       - DisplayControl is ready for test execution.
       - Ensures the test environment is set up with the correct display control and configuration.
   *   - **Pre-Test Logging**
       -   - Log current banner time before running test values.
       - Logs the initial banner time for debug and validation.
       - Provides debug information for hardware and configuration state.
   *   - **TestCase: Banner Time Values**
       -   - For each banner time value from configuration:
               - Set banner time using DisplayControl.
               - Validate that the banner time is set correctly.
       - Test passes if all banner time values are applied and validated successfully.
       - Validates each configured banner time scenario.
   *   - **Cleanup**
       -   - Restore the original banner time after all tests.
       - Original banner time is restored.
       - Ensures system returns to initial state after test execution.
   *   - **Error Handling**
       -   - If DisplayControl is null, or banner time cannot be applied/validated.
       - Test fails and logs the error.
       - Ensures robust error handling for invalid parameters or unexpected failures.
   *   - **Uninitialization**
       -   - Release DisplayControl and parameters.
       - 
       - Cleans up resources after test execution.

Implementation Notes
--------------------

- Uses DisplayControl API for banner time settings.
- Defensive exception handling is implemented for configuration reading and test execution.
- Result is set to PASS only if all steps are validated successfully; otherwise, it is set to FAIL.
- Configuration for banner time values is managed via droid.cfg with keys `BANNER_TIME_1` to `BANNER_TIME_10`.