========================================
AspectRatio Test Cases
========================================

.. contents:: Table of Contents
   :depth: 3
   :local:

1. Overview
===========

This document describes the AspectRatio module test cases with structured details for scope, use cases, steps, and criteria.

2. Test Suite Details
======================

Test Suite Overview
--------------------

Comprehensive test suite for AspectRatio functionality covering aspect ratio settings, display format configuration, parameter validation, standby mode persistence, and error handling for invalid parameters.

Suite Configuration
--------------------

+-------------------+-------------------------+------------------------------------------------------------------+
| Parameter         | Value                   | Description                                                      |
+===================+=========================+==================================================================+
| Suite Title       | AspectRatioSuite        |                                                                  |
+-------------------+-------------------------+------------------------------------------------------------------+
| Suite Number      | 17                      |                                                                  |
+-------------------+-------------------------+------------------------------------------------------------------+
| Test Components   | 3                       | Aspect ratio and display format testing and validation          |
+-------------------+-------------------------+------------------------------------------------------------------+
| Video Control     | Required                | Video output control and aspect ratio management                |
+-------------------+-------------------------+------------------------------------------------------------------+
| Configuration File| droid.cfg               | Contains video output and aspect ratio parameters               |
+-------------------+-------------------------+------------------------------------------------------------------+
| HD/SD Support     | Both                    | Support for both HD and SD video output groups                  |
+-------------------+-------------------------+------------------------------------------------------------------+
| Standby Support   | Required                | Persistence of settings through standby/normal mode cycles      |
+-------------------+-------------------------+------------------------------------------------------------------+

3. Test Cases Summary
=====================

+---------------------------------------------------------------+--------------------------------------------------+---------------------------------------------------------------+
| Test Case Name                                                | File Name                                        | Description                                                   |
+===============================================================+==================================================+===============================================================+
| TC-001: S17_T1_AspectRatio                                   | S17_T1_AspectRatio.java                         | Validate aspect ratio and display format settings with standby persistence. |
+---------------------------------------------------------------+--------------------------------------------------+---------------------------------------------------------------+
| TC-002: S17_T2_AspectRatio                                   | S17_T2_AspectRatio.java                         | Negative test for error handling with invalid aspect ratio/display format. |
+---------------------------------------------------------------+--------------------------------------------------+---------------------------------------------------------------+
| TC-003: S17_T3_AspectRatio                                   | S17_T3_AspectRatio.java                         | Negative test for error handling when setting invalid parameters in cache. |
+---------------------------------------------------------------+--------------------------------------------------+---------------------------------------------------------------+

4. Detailed Test Cases
======================

4.1 TC-001: S17_T1_AspectRatio
-------------------------------

Scope
~~~~~

Comprehensive test for setting and verifying preferred AspectRatio and DisplayFormat, including standby/normal mode cycle to ensure persistence.

Test Use Cases
~~~~~~~~~~~~~~

* Set preferred aspect ratio and display format
* Validate current video parameters
* Test parameter persistence through standby mode
* Verify settings after standby/normal mode cycle

Test Steps
~~~~~~~~~~

1. Initialize with input video channel, aspect ratio, and display format
2. Set preferred aspect ratio and display format
3. Tune to the specified channel
4. Verify current aspect ratio and display format match expected values
5. Cycle STB through standby and normal mode
6. Re-tune to channel and verify parameters persist after cycle

Pass Criteria
~~~~~~~~~~~~~

.. note::
   * Aspect ratio and display format set successfully
   * Current video parameters match expected values
   * STB successfully cycles through standby/normal mode
   * Settings persist after standby mode cycle
   * All parameter validations pass

Fail Criteria
~~~~~~~~~~~~~

.. warning::
   * Failed to set aspect ratio or display format
   * Current video parameters do not match expected values
   * Standby mode cycle fails
   * Settings do not persist after standby mode
   * Parameter validation failures

4.2 TC-002: S17_T2_AspectRatio
-------------------------------

Scope
~~~~~

Negative test for error handling when applying invalid aspect ratio and display format parameters to the middleware.

Test Use Cases
~~~~~~~~~~~~~~

* Attempt to apply invalid aspect ratio settings
* Attempt to apply invalid display format settings
* Verify proper exception handling
* Validate middleware error responses

Test Steps
~~~~~~~~~~

1. Initialize with input video channel, aspect ratio, and display format
2. Set preferred aspect ratio and display format in local cache
3. Attempt to apply invalid settings to middleware
4. Verify UnableToSetParameterException is thrown
5. Validate error handling for both SD and HD video output groups

Pass Criteria
~~~~~~~~~~~~~

.. note::
   * UnableToSetParameterException is thrown as expected
   * Error handling works correctly for invalid parameters
   * Both SD and HD groups handle errors appropriately
   * Test correctly validates negative scenario

Fail Criteria
~~~~~~~~~~~~~

.. warning::
   * Exception is not thrown when expected
   * Invalid parameters are accepted
   * Error handling fails or crashes
   * Incorrect exception type thrown

4.3 TC-003: S17_T3_AspectRatio
-------------------------------

Scope
~~~~~

Negative test for error handling when setting invalid aspect ratio and display format parameters in the local cache.

Test Use Cases
~~~~~~~~~~~~~~

* Attempt to set invalid aspect ratio in local cache
* Attempt to set invalid display format in local cache
* Verify proper exception handling at cache level
* Validate parameter validation mechanisms

Test Steps
~~~~~~~~~~

1. Initialize with input video channel, aspect ratio, and display format
2. Attempt to set invalid preferred aspect ratio and display format in local cache
3. Verify IllegalArgumentException is thrown
4. Validate error handling for both SD and HD video output groups

Pass Criteria
~~~~~~~~~~~~~

.. note::
   * IllegalArgumentException is thrown as expected
   * Parameter validation works at cache level
   * Both SD and HD groups handle errors appropriately
   * Test correctly validates negative scenario

Fail Criteria
~~~~~~~~~~~~~

.. warning::
   * Exception is not thrown when expected
   * Invalid parameters are accepted in cache
   * Error handling fails or crashes
   * Incorrect exception type thrown
