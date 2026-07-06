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
| TC-003: TestCase2                                             | TestCase2.java                                   | Check last viewed channel on Digital Radio after standby mode cycle.         |
+---------------------------------------------------------------+--------------------------------------------------+---------------------------------------------------------------+
| TC-004: TestCase3                                             | TestCase3.java                                   | Standby transition validation with service state monitoring. |
+---------------------------------------------------------------+--------------------------------------------------+---------------------------------------------------------------+
| TC-005: TestCase4                                             | TestCase4.java                                   | Validate standby power state transitions and system recovery.|
+---------------------------------------------------------------+--------------------------------------------------+---------------------------------------------------------------+
| TC-006: TestCase5                                             | TestCase5.java                                   | Validate extended standby scenarios with multiple services.  |
+---------------------------------------------------------------+--------------------------------------------------+---------------------------------------------------------------+
| TC-007: TestCase6                                             | TestCase6.java                                   | Extended standby state monitoring and stability validation.  |
+---------------------------------------------------------------+--------------------------------------------------+---------------------------------------------------------------+
| TC-008: TestCase7                                             | TestCase7.java                                   | Final standby validation with system cleanup and resources.  |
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

4.3 TC-003: TestCase2
---------------------

Scope
~~~~~

Verify the STB maintains the correct last viewed channel when tuned to a Digital Radio service, enters standby mode, and then exits standby mode.

Test Use Cases
~~~~~~~~~~~~~~

* Tune to Digital Radio service
* Enter standby mode
* Exit standby mode
* Validate last viewed channel is maintained

Test Steps
~~~~~~~~~~

1. Initialize ServiceSelector and StreamManager
2. Get available services with DVBServiceFilter
3. Tune to a Digital Radio service
4. Enter standby mode
5. Wait for timeout period
6. Exit standby mode
7. Verify last viewed channel matches the tuned radio service

Pass Criteria
~~~~~~~~~~~~~

.. note::
   * Digital Radio service tuned successfully
   * Standby mode entered and exited correctly
   * Last viewed channel matches the tuned radio service

Fail Criteria
~~~~~~~~~~~~~

.. warning::
   * Digital Radio service not available
   * Standby transition fails
   * Last viewed channel does not match tuned service

4.4 TC-004: TestCase3
---------------------

Scope
~~~~~

Additional standby mode transition validation with service state monitoring.

Test Use Cases
~~~~~~~~~~~~~~

* Monitor service during standby transition
* Validate stream state changes
* Verify service availability after standby

Test Steps
~~~~~~~~~~

1. Initialize test environment
2. Select and tune to a service
3. Register stream state listener
4. Initiate standby transition
5. Monitor stream state changes
6. Exit standby mode
7. Validate service and stream state

Pass Criteria
~~~~~~~~~~~~~

.. note::
   * Service selected and tuned successfully
   * Stream state changes monitored correctly
   * Service available after standby exit

Fail Criteria
~~~~~~~~~~~~~

.. warning::
   * Stream state listener not triggered
   * Service not available after standby
   * Stream state changes unexpected

4.5 TC-005: TestCase4
---------------------

Scope
~~~~~

Additional standby mode transition validation.

Test Use Cases
~~~~~~~~~~~~~~

* Validate standby power state transitions
* Verify system recovery from standby
* Check service recovery mechanisms

Test Steps
~~~~~~~~~~

1. Initialize system and service selectors
2. Prepare standby environment
3. Trigger standby mode
4. Validate power state transition
5. Restore from standby mode
6. Verify system recovery

Pass Criteria
~~~~~~~~~~~~~

.. note::
   * Power state transitions correct
   * System recovery complete
   * Services restored after standby

Fail Criteria
~~~~~~~~~~~~~

.. warning::
   * Power state transition fails
   * System recovery incomplete
   * Services not available after recovery

4.6 TC-006: TestCase5
---------------------

Scope
~~~~~

Additional standby mode transition validation.

Test Use Cases
~~~~~~~~~~~~~~

* Validate extended standby scenarios
* Verify multiple service recovery
* Check edge cases in standby handling

Test Steps
~~~~~~~~~~

1. Initialize multiple services
2. Prepare standby environment
3. Trigger standby mode
4. Wait for recovery timeout
5. Exit standby mode
6. Validate all services recovered

Pass Criteria
~~~~~~~~~~~~~

.. note::
   * Multiple services tuned successfully
   * Standby transition correct
   * All services recovered after standby

Fail Criteria
~~~~~~~~~~~~~

.. warning::
   * Service tuning fails
   * Standby transition incomplete
   * Services not recovered

4.7 TC-007: TestCase6
---------------------

Scope
~~~~~

Additional standby mode transition validation.

Test Use Cases
~~~~~~~~~~~~~~

* Extended standby state monitoring
* Verify system stability during transitions
* Check error handling in standby

Test Steps
~~~~~~~~~~

1. Initialize test environment
2. Prepare services and listeners
3. Enter standby mode
4. Monitor system state
5. Handle any errors during transition
6. Exit standby mode

Pass Criteria
~~~~~~~~~~~~~

.. note::
   * System stable during standby transition
   * Error handling correct
   * Clean exit from standby mode

Fail Criteria
~~~~~~~~~~~~~

.. warning::
   * System instability detected
   * Error handling fails
   * Standby exit fails or hangs

4.8 TC-008: TestCase7
---------------------

Scope
~~~~~

Additional standby mode transition validation.

Test Use Cases
~~~~~~~~~~~~~~

* Final validation of standby functionality
* Verify all standby features working
* Check system cleanup and resource management

Test Steps
~~~~~~~~~~

1. Initialize complete test environment
2. Execute comprehensive standby scenario
3. Monitor all system components
4. Trigger standby mode
5. Perform full recovery
6. Verify resource cleanup

Pass Criteria
~~~~~~~~~~~~~

.. note::
   * All standby features functional
   * System cleanup complete
   * Resources properly released

Fail Criteria
~~~~~~~~~~~~~

.. warning::
   * Standby features not working
   * Resource leaks detected
   * System cleanup incomplete
