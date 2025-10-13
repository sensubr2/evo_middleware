.. _s21_t2_picturesettings:

S21_T2_PictureSettings
======================

Test Scope
----------

This test case verifies valid scenarios for Picture Settings functionality using VideoOutputGroup APIs.  
It covers the following aspect ratio and display format combinations as per HDMI/Composite output, input video aspect ratio, and TV type:

*   HDMI HD 4:3 Pillar Box
*   HDMI HD 4:3 Fit To Screen
*   HDMI HD 4:3 Center Cut
*   HDMI HD 16:9 Fit To Screen
*   Composite SD 4:3 Fit To Screen
*   Composite SD 4:3 Center Cut
*   Composite SD 4:3 Letter Box
*   Composite SD 16:9 Pillar Box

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
           - Read configuration from droid.cfg for service numbers and aspect ratio/display format combinations.
           - Tune to the specified SD or HD service number.
           - Initialize VideoControl and VideoOutputGroup.
       - Channel is tuned successfully and VideoOutputGroup is ready for test execution.
       - Ensures the test environment is set up with the correct service and video output group.
   *   - **Pre-Test Logging**
       -   - Log VideoOutputGroup type, available groups, connected ports, current aspect ratio, and display format.
       - Logs all relevant video output information before running combinations.
       - Provides debug information for hardware and configuration state.
   *   - **TestCase: Preferred Aspect Ratio & Display Format**
       -   - Set preferred aspect ratio and display format from configuration.
           - Apply and commit settings.
           - Validate that current aspect ratio and display format match expected values.
       - Test passes if the settings are applied and validated successfully.
       - Validates preferred aspect ratio and display format scenario.
   *   - **TestCase: Alternate Preferred Aspect Ratio & Display Format**
       -   - Set alternate preferred aspect ratio and display format from configuration.
           - Apply and commit settings.
           - Validate that current aspect ratio and display format match expected values.
       - Test passes if the settings are applied and validated successfully.
       - Validates alternate preferred aspect ratio and display format scenario.
   *   - **TestCase: Transient Aspect Ratio & Display Format**
       -   - Set transient aspect ratio and display format from configuration.
           - Apply and commit settings.
           - Validate that current aspect ratio and display format match expected values.
       - Test passes if the settings are applied and validated successfully.
       - Validates transient aspect ratio and display format scenario.
   *   - **TestCase: Alternate Transient Aspect Ratio & Display Format**
       -   - Set alternate transient aspect ratio and display format from configuration.
           - Apply and commit settings.
           - Validate that current aspect ratio and display format match expected values.
       - Test passes if the settings are applied and validated successfully.
       - Validates alternate transient aspect ratio and display format scenario.
   *   - **Error Handling**
       -   - If service tuning fails, VideoControl/VideoOutputGroup is null, or settings cannot be applied/validated.
       - Test fails and logs the error.
       - Ensures robust error handling for invalid parameters or unexpected failures.
   *   - **Uninitialization**
       -   - Release ServiceSelector, VideoControl, VideoOutputGroup, and parameters.
       - 
       - Cleans up resources after test execution.

Implementation Notes
--------------------

- Uses ServiceSelector for channel tuning and VideoOutputGroup APIs for aspect ratio and display format settings.
- Defensive exception handling is implemented for service selection, configuration reading, and test execution.
- Result is set to PASS only if all steps are validated successfully; otherwise, it is set to FAIL.
- Configuration for combinations is managed via droid.cfg with unique keys for each scenario.