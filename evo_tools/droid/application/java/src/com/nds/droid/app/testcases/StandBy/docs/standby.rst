========================================
StandBy Test Cases
========================================

.. contents:: Table of Contents
   :depth: 3
   :local:

1. Overview
===========

This document describes the StandBy module test cases with structured details for scope, use cases, steps, and criteria.

2. Test Suite Details
======================

Test Suite Overview
--------------------

Comprehensive test suite for StandBy functionality covering standby mode transitions, power management, wake-up mechanisms, standby state validation, and system recovery operations.

Suite Configuration
--------------------

+-------------------+-------------------------+------------------------------------------------------------------+
| Parameter         | Value                   | Description                                                      |
+===================+=========================+==================================================================+
| Suite Title       | StandBySuite            |                                                                  |
+-------------------+-------------------------+------------------------------------------------------------------+
| Suite Number      | 8                       |                                                                  |
+-------------------+-------------------------+------------------------------------------------------------------+
| Test Components   | 1                       | Standby mode testing and validation                             |
+-------------------+-------------------------+------------------------------------------------------------------+
| StandBy Mode      | Enabled                 | Power management and standby operations                         |
+-------------------+-------------------------+------------------------------------------------------------------+
| Configuration File| droid.cfg               | Contains standby parameters and power settings                  |
+-------------------+-------------------------+------------------------------------------------------------------+
| Power Support     | Required                | Power management and standby transition capabilities            |
+-------------------+-------------------------+------------------------------------------------------------------+
| Wake Mechanisms   | Multiple Types          | Support for various wake-up triggers and methods               |
+-------------------+-------------------------+------------------------------------------------------------------+

3. Test Cases Summary
=====================

+---------------------------------------------------------------+--------------------------------------------------+---------------------------------------------------------------+
| Test Case Name                                                | File Name                                        | Description                                                   |
+===============================================================+==================================================+===============================================================+
| TC-001: S8_T1_StandByTests                                   | S8_T1_StandByTests.java                         | Validate standby mode operations and power management.       |
+---------------------------------------------------------------+--------------------------------------------------+---------------------------------------------------------------+
| TC-002: S8_T2_StandByTests                                   | S8_T2_StandByTests.java                         | Validate Auto Standby functionality using AutoStandbyControl API.            |
+---------------------------------------------------------------+--------------------------------------------------+---------------------------------------------------------------+

4. Detailed Test Cases
======================

4.1 TC-001: S8_T1_StandByTests
-------------------------------

Scope
~~~~~

Validate standby mode operations and power management functionality.

Test Use Cases
~~~~~~~~~~~~~~

* Enter standby mode
* Validate power states
* Test wake-up mechanisms
* Verify system recovery

Test Steps
~~~~~~~~~~

1. Initialize standby system
2. Enter standby mode
3. Validate power state transition
4. Test wake-up triggers
5. Verify system recovery
6. Validate standby operations

Pass Criteria
~~~~~~~~~~~~~

.. note::
   * Standby mode entered successfully
   * Power state transitions correct
   * Wake-up mechanisms functional
   * System recovery complete

Fail Criteria
~~~~~~~~~~~~~

.. warning::
   * Standby mode entry fails
   * Power state transition errors
   * Wake-up mechanism failures
   * System recovery issues

4.2 TC-002: S8_T2_StandByTests
-------------------------------

Scope
~~~~~

Validate Auto Standby functionality using AutoStandbyControl API.

Test Use Cases
~~~~~~~~~~~~~~

* Configure automatic standby using AutoStandbyControl
* Set operating and inactivity periods
* Trigger standby via inactivity
* Validate standby transition callback
* Restore previous standby configuration

Test Steps
~~~~~~~~~~

1. Initialize test environment and original standby config
2. Set AutoStandbyControl operating period (00:00 am - 11:59 pm)
3. Set inactivity and warning periods
4. Register AutoStandbyListener
5. Configure and enable AutoStandby
6. Wait for inactivity and warning timeout
7. Validate standby transition via callback
8. Restore original AutoStandby configuration

Pass Criteria
~~~~~~~~~~~~~

.. note::
   * Standby triggered via inactivity and callback received
   * STB enters standby mode successfully
   * AutoStandby configuration restored correctly

Fail Criteria
~~~~~~~~~~~~~

.. warning::
   * Failure to set or restore AutoStandby configuration
   * No callback for standby transition
   * STB does not enter standby mode as expected

