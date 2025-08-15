S17_T2_AspectRatio Test Case
===========================

Test Scope
----------
Negative test for error handling when applying invalid aspect ratio/display format.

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
     - Attempt to apply settings to middleware.
     - UnableToSetParameterException is thrown.
     - Test passes if exception is thrown as expected.

