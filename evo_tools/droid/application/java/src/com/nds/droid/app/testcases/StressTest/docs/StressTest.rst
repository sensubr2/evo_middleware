========================================
StressTest Test Cases
========================================

.. contents:: Table of Contents
   :depth: 3
   :local:

1. Overview
===========

This document describes the StressTest module test cases with structured details for scope, use cases, steps, and criteria.

2. Test Suite Details
======================

Test Suite Overview
--------------------

Comprehensive test suite for stress testing functionality covering rapid channel switching (zapping) and favorite channel zapping to validate system stability under intensive load conditions.

Suite Configuration
--------------------

+-------------------+-------------------------+------------------------------------------------------------------+
| Parameter         | Value                   | Description                                                      |
+===================+=========================+==================================================================+
| Suite Title       | StressTestSuite         |                                                                  |
+-------------------+-------------------------+------------------------------------------------------------------+
| Suite Number      | 100                     |                                                                  |
+-------------------+-------------------------+------------------------------------------------------------------+
| Configuration File| droid.cfg               | Contains wait times and service parameters                      |
+-------------------+-------------------------+------------------------------------------------------------------+
| Service Types     | All DVB Service Types   | SD Clear, HD Clear, SD Scrambled, HD Scrambled                 |
+-------------------+-------------------------+------------------------------------------------------------------+
| Timer Control     | Enabled                 | Automated timing control for channel switching                  |
+-------------------+-------------------------+------------------------------------------------------------------+
| Memory Management | Comprehensive           | Proper cleanup and memory leak prevention                       |
+-------------------+-------------------------+------------------------------------------------------------------+
| Test Iterations   | Configurable            | Multiple iterations to stress test the system                   |
+-------------------+-------------------------+------------------------------------------------------------------+

3. Test Cases Summary
=====================

+---------------------------------------------------------------+--------------------------------------------------+---------------------------------------------------------------+
| Test Case Name                                                | File Name                                        | Description                                                   |
+===============================================================+==================================================+===============================================================+
| TC-001: S100_T01_ChannelZapTest                              | S100_T01_ChannelZapTest.java                    | Rapid channel switching across all available services.       |
+---------------------------------------------------------------+--------------------------------------------------+---------------------------------------------------------------+
| TC-002: S100_T02_FavouriteZapTest                            | S100_T02_FavouriteZapTest.java                  | Stress test favorite channel zapping functionality.          |
+---------------------------------------------------------------+--------------------------------------------------+---------------------------------------------------------------+

4. Detailed Test Cases
======================

4.1 TC-001: S100_T01_ChannelZapTest
------------------------------------

Scope
~~~~~

Perform continuous channel zapping operations across multiple DVB services to validate system stability and performance under stress conditions.

Test Use Cases
~~~~~~~~~~~~~~

* Configure stress test parameters from droid.cfg
* Create service list with all DVB service types
* Perform iterative channel tuning operations
* Monitor stream state changes and validate successful tuning
* Measure and track tuning performance metrics

Test Steps
~~~~~~~~~~

1. Initialize StreamManager and register stream state listener
2. Read configuration parameters from [STRESS_TEST_TUNE] section:
   - CHANNEL_ZAP_ITERATION_COUNT
   - CHANNEL_NUMBER_COUNT  
   - CHANNEL_ZAP_WAIT_TIME
   - SERVICE_NUMBER configurations (SD_CL, HD_CL, SD_SC, HD_SC)
3. Create service list using DVBServiceFilter.SVC_TYPE_ALL_MASK
4. Validate configuration parameters and service availability
5. Calculate total target tune count (iterations × channel count)
6. Start iterative tuning process with first configured service
7. For each tune operation:
   - Tune to next service in configured sequence
   - Wait for STREAM_STARTED state notification
   - Apply configured wait time before next tune
   - Increment tune counter and proceed to next service
8. Continue until target tune count is reached
9. Validate all tuning operations completed successfully

Pass Criteria
~~~~~~~~~~~~~

.. note::
   * All configured services successfully tuned
   * Target tune count reached without errors
   * Stream state changes received for all tune operations
   * No service exceptions or invalid locator errors
   * Proper cleanup and resource deallocation completed

Fail Criteria
~~~~~~~~~~~~~

.. warning::
   * Service list creation fails or returns empty
   * Invalid configuration parameters detected
   * Service tuning exceptions occur repeatedly
   * Target tune count not achieved within timeout
   * Stream state notifications not received
   * Memory leaks or improper resource cleanup detected

Configuration Parameters
~~~~~~~~~~~~~~~~~~~~~~~~

The test reads the following parameters from droid.cfg [STRESS_TEST_TUNE] section:

* **CHANNEL_ZAP_ITERATION_COUNT**: Number of complete iterations through all configured services
* **CHANNEL_NUMBER_COUNT**: Total number of different services to test (max 100)
* **CHANNEL_ZAP_WAIT_TIME**: Wait time in milliseconds between tune operations (default 5000ms)
* **SERVICE_NUMBER_X_SD_CL**: Service numbers for SD Clear services
* **SERVICE_NUMBER_X_HD_CL**: Service numbers for HD Clear services  
* **SERVICE_NUMBER_X_SD_SC**: Service numbers for SD Scrambled services
* **SERVICE_NUMBER_X_HD_SC**: Service numbers for HD Scrambled services

Service Selection Priority
~~~~~~~~~~~~~~~~~~~~~~~~~~

The test attempts to read service numbers in the following priority order:
1. SD Clear services (*_SD_CL)
2. HD Clear services (*_HD_CL)
3. SD Scrambled services (*_SD_SC)
4. HD Scrambled services (*_HD_SC)

Performance Metrics
~~~~~~~~~~~~~~~~~~~

* Total tune operations completed
* Average tuning time per service
* Success rate of tuning operations
* Stream state notification response time
* Resource utilization during stress operations

4.2 TC-002: S100_T02_FavouriteZapTest
-------------------------------------

Scope
~~~~~

Stress test favorite channel zapping functionality by rapidly switching between favorite channels.

Test Use Cases
~~~~~~~~~~~~~~

* Favorite service list creation
* Rapid favorite channel switching
* User profile management
* Service locator validation
* Stream monitoring

Test Steps
~~~~~~~~~~

1. Read configuration parameters from droid.cfg [STRESS_TEST_FAVOURITE_ZAP] section
2. Remove all existing favorite services
3. Create service list and add configured services as favorites
4. Initialize StreamManager and register listeners
5. Start rapid switching between favorite channels
6. Monitor stream state changes and validate tuning
7. Continue iterations based on configuration
8. Validate completion and cleanup resources

Pass Criteria
~~~~~~~~~~~~~

.. note::
   * Favorite service list created successfully
   * All configured iterations completed
   * No memory leaks detected
   * Stream state changes properly handled
   * Favorite channels tune successfully
   * User profile operations successful

Fail Criteria
~~~~~~~~~~~~~

.. warning::
   * Favorite service list creation fails
   * Channel tuning failures exceed threshold
   * Memory leaks detected during cleanup
   * User profile operations fail
   * Stream exceptions not handled properly
   * Service locator errors occur
