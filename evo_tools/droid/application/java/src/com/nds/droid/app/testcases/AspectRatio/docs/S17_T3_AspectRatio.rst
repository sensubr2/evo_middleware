========================================
TC-003: S17_T3_AspectRatio
========================================

Scope
=====

Negative test for error handling when setting invalid aspect ratio and display format parameters in the local cache.

Test Use Cases
==============

* Attempt to set invalid aspect ratio in local cache
* Attempt to set invalid display format in local cache
* Verify proper exception handling at cache level
* Validate parameter validation mechanisms

Test Steps
==========

1. Initialize with input video channel, aspect ratio, and display format
2. Attempt to set invalid preferred aspect ratio and display format in local cache
3. Verify IllegalArgumentException is thrown
4. Validate error handling for both SD and HD video output groups

Pass Criteria
=============

.. note::
   * IllegalArgumentException is thrown as expected
   * Parameter validation works at cache level
   * Both SD and HD groups handle errors appropriately
   * Test correctly validates negative scenario

Fail Criteria
=============

.. warning::
   * Exception is not thrown when expected
   * Invalid parameters are accepted in cache
   * Error handling fails or crashes
   * Incorrect exception type thrown

