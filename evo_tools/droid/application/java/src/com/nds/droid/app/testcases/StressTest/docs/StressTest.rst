========================================
StressTest Test Cases
========================================

.. contents:: Table of Contents
   :depth: 3
   :local:

1. Overview
===========

This document describes the StressTest module test cases designed to validate system performance and stability under continuous channel zapping operations across multiple service types and configurations.

2. Test Suite Details
======================

Test Suite Overview
--------------------

Comprehensive stress test suite for channel zapping functionality covering continuous tuning operations across multiple DVB services with configurable iteration counts and timing parameters.

Suite Configuration
--------------------

+-------------------+-------------------------+------------------------------------------------------------------+
| Parameter         | Value                   | Description                                                      |
+===================+=========================+==================================================================+
| Suite Title       | StressTestSuite         |                                                                  |
+-------------------+-------------------------+------------------------------------------------------------------+
| Suite Number      | 100                     |                                                                  |
+-------------------+-------------------------+------------------------------------------------------------------+
| Service Types     | All DVB Service Types   | SD Clear, HD Clear, SD Scrambled, HD Scrambled                 |
+-------------------+-------------------------+------------------------------------------------------------------+
| Configuration File| droid.cfg               | Contains stress test parameters and service configurations      |
+-------------------+-------------------------+------------------------------------------------------------------+
| Config Section    | STRESS_TEST_TUNE        | Configuration section for stress test parameters               |
+-------------------+-------------------------+------------------------------------------------------------------+
| Max Channels      | 100                     | Maximum number of channels supported in configuration           |
+-------------------+-------------------------+------------------------------------------------------------------+
| Stream Types      | LIVE                    | Live stream tuning and validation                              |
+-------------------+-------------------------+------------------------------------------------------------------+

3. Test Cases Summary
=====================

+---------------------------------------------------------------+--------------------------------------------------+---------------------------------------------------------------+
| Test Case Name                                                | File Name                                        | Description                                                   |
+===============================================================+==================================================+===============================================================+
| TC-001: S100_T01_ChannelZapTest                              | S100_T01_ChannelZapTest.java                    | Continuous channel zapping across multiple services with     |
|                                                               |                                                  | configurable iterations and timing parameters.               |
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
