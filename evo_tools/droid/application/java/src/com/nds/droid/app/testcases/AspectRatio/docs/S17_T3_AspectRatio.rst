S17_T3_AspectRatio Test Case
===========================

Test Scope
----------
Negative test for error handling when setting invalid aspect ratio/display format in local cache.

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
     - Attempt to set preferred aspect ratio and display format in local cache.
     - IllegalArgumentException is thrown.
     - Test passes if exception is thrown as expected.

