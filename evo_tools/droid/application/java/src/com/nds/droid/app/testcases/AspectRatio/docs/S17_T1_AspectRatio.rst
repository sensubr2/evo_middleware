S17_T1_AspectRatio Test Case
===========================

Test Scope
----------
Comprehensive test for setting and verifying preferred AspectRatio and DisplayFormat, including standby/normal mode cycle.

Test Steps and Expected Results
------------------------------
.. list-table::
   :widths: 10 40 30 20
   :header-rows: 1
   * - Step
     - Action
     - Expected Result
     - Notes
   * - 1
     - Initialize with input video channel, aspect ratio, and display format.
     - Initialization succeeds, parameters are extracted.
     - 
   * - 2
     - Set preferred aspect ratio and display format.
     - No exception thrown.
     - 
   * - 3
     - Tune to the specified channel.
     - Channel tuned successfully.
     - 
   * - 4
     - Verify current aspect ratio and display format.
     - Values match expected.
     - 
   * - 5
     - Cycle STB through standby and normal mode.
     - STB returns to normal mode.
     - 
   * - 6
     - Re-tune and verify parameters again.
     - Values match expected after cycle.
     - Test passes if all checks succeed.

