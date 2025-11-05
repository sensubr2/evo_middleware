========================================
TC-002: S17_T2_AspectRatio
========================================

Scope
=====

Negative test for error handling when applying invalid aspect ratio and display format parameters to the middleware.

Test Use Cases
==============

* Attempt to apply invalid aspect ratio settings
* Attempt to apply invalid display format settings
* Verify proper exception handling
* Validate middleware error responses

Test Steps
==========

1. Initialize with input video channel, aspect ratio, and display format
2. Set preferred aspect ratio and display format in local cache
3. Attempt to apply invalid settings to middleware
4. Verify UnableToSetParameterException is thrown
5. Validate error handling for both SD and HD video output groups

Pass Criteria
=============

.. note::
   * UnableToSetParameterException is thrown as expected
   * Error handling works correctly for invalid parameters
   * Both SD and HD groups handle errors appropriately
   * Test correctly validates negative scenario

Fail Criteria
=============

.. warning::
   * Exception is not thrown when expected
   * Invalid parameters are accepted
   * Error handling fails or crashes
   * Incorrect exception type thrown

