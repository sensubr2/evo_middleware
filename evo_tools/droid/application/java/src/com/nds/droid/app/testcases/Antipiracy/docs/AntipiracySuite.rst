==================================
Antipiracy Test Suite
==================================

.. contents:: Table of Contents
   :depth: 3
   :local:

1. Overview
===========

This document describes the Antipiracy L3 test suite. The suite checks Finger Print (FP) monitoring configuration and validates the sanction on-screen-display notification raised when the configured monitoring timeouts are reached.

2. Test Suite Details
=====================

Test Suite Overview
-------------------

The suite initializer does not tune a service. Each test selects its own configured service: T1 tunes to the SD clear service before reading FP monitoring diagnostics, and T2 tunes to the SD scrambled service before validating the sanction notification.

Key functionality tested:

* FP monitoring enable/disable status
* FP reception and auto-tune timeout configuration
* FP sanction OSD notification delivery and reported auto-tune timeout

Suite Configuration
-------------------

+-------------------+----------------------------------------------+--------------------------------------------------------------+
| Parameter         | Value                                        | Description                                                  |
+===================+==============================================+==============================================================+
| Suite Title       | Antipiracy                                   | FP monitoring and sanction notification test suite           |
+-------------------+----------------------------------------------+--------------------------------------------------------------+
| Suite Number      | S27                                          | Antipiracy test suite identifier                             |
+-------------------+----------------------------------------------+--------------------------------------------------------------+
| Test Components   | 2 test cases                                 | Enable/configuration and notification validation             |
+-------------------+----------------------------------------------+--------------------------------------------------------------+
| Service           | Clear service-ACT_TS_SD_CLR_SERVICE          | Service selected by the tests before run                     |
|                   | configured in droid cfg,                     |                                                              |
|                   | scrambled service-ACT_TS_SD_SCR_SERVICE      |                                                              |
|                   | configured in droid cfg                      |                                                              |
+-------------------+----------------------------------------------+--------------------------------------------------------------+
| Feature           | FEATURE_FP_MONITORING                        | Suite is built and linked when FP monitoring is enabled      |
+-------------------+----------------------------------------------+--------------------------------------------------------------+
| Diagnostics       | FP monitoring diagnostics                    | Provides monitoring control and timeout values               |
+-------------------+----------------------------------------------+--------------------------------------------------------------+

3. Test Cases Summary
=====================

+-----------------------------------------+---------------------------------------+------------------------------------------------------+
| Test Case Name                          | File Name                             | Description                                          |
+=========================================+=======================================+======================================================+
| TC-001: S27_T1_AntipiracyEnable         | S27_T1_AntipiracyEnable.java          | Validates monitoring state and configured timeouts   |
+-----------------------------------------+---------------------------------------+------------------------------------------------------+
| TC-002: S27_T2_AntipiracyNotification   | S27_T2_AntipiracyNotification.java    | Validates the FP sanction OSD notification           |
+-----------------------------------------+---------------------------------------+------------------------------------------------------+

4. Detailed Test Cases
======================

4.1 TC-001: S27_T1_AntipiracyEnable
-----------------------------------

Scope
~~~~~

Reads the FP monitoring diagnostics. If monitoring is disabled from NIT, the test passes. If enabled from NIT, it requires positive FP reception and auto-tune timeout values.

Test Steps
~~~~~~~~~~

1. Obtain the diagnostics manager and read FP monitoring diagnostics.
2. Read the monitoring enable state, reception timeout, threshold timeout, and auto-tune timeout.
3. Pass if monitoring is disabled.
4. If monitoring is enabled, fail if the reception or auto-tune timeout is not positive; otherwise pass.

Pass Criteria
~~~~~~~~~~~~~

* FP monitoring diagnostics are available.
* Monitoring is disabled, or monitoring is enabled with positive reception and auto-tune timeouts.

Fail Criteria
~~~~~~~~~~~~~

* Diagnostics cannot be obtained or an exception occurs.
* Monitoring is enabled but either the reception or auto-tune timeout is not positive.

4.2 TC-002: S27_T2_AntipiracyNotification
------------------------------------------

Scope
~~~~~

Registers an ``FPSanctionOSDListener`` while FP monitoring is enabled and waits for the expected sanction notification. The callback must report the configured auto-tune timeout for the test to pass. If monitoring is disabled, the test passes without waiting for a notification.

Test Steps
~~~~~~~~~~

1. Tune the suite to the configured scrambled service and allow the service to stabilize.
2. Read the FP monitoring diagnostics, including reception, threshold, and auto-tune timeout values.
3. If monitoring is disabled, mark the test as passed.
4. If monitoring is enabled, verify the reception and auto-tune timeout values are positive.
5. Register an FP sanction OSD listener.
6. Wait for ``(reception timeout + threshold timeout + 1) * 60 * 1000`` milliseconds.
7. In the callback, compare the reported auto-tune timeout with the configured value.
8. Deregister the listener during test cleanup and report the result.

Pass Criteria
~~~~~~~~~~~~~

* FP monitoring is disabled; or
* Monitoring is enabled and the sanction OSD callback reports the configured auto-tune timeout.

Fail Criteria
~~~~~~~~~~~~~

* FP monitoring diagnostics are unavailable or an exception occurs.
* Monitoring is enabled but the reception or auto-tune timeout is not positive.
* The expected sanction notification is not received during the wait, or its auto-tune timeout does not match the configured value.

5. Dependencies and Requirements
=================================

* The build must enable ``FEATURE_FP_MONITORING`` for the Antipiracy test classes and run link to be included.
* The platform must provide FP monitoring diagnostics through ``DiagnosticsManager``.
* The configuration must provide an SD clear and scrambled service for the respective test cases.
* The service selection, VideoGuard, and diagnostics APIs must be available.

6. Test Execution Flow
======================

.. code-block:: text

   Initialize suite
          ↓
   T1: Tune to configured SD clear service → Read FP diagnostics
                                               ↓
                         Monitoring disabled? — Yes → Pass
                                |
                                No
                                ↓
                      Validate timeout values → Result
                                ↓
   T2: Tune to configured SD scrambled service → Read FP diagnostics
                                                 ↓
                           Monitoring disabled? — Yes → Pass
                                  |
                                  No
                                  ↓
                        Validate timeout values
                                  ↓
                     Register sanction OSD listener
                                  ↓
                     Wait for expected notification
                                  ↓
                 Compare callback and configured timeout
                                  ↓
                       Deregister listener → Result

7. Usage Notes
==============

* The suite and its run link are included only when ``FEATURE_FP_MONITORING`` is enabled.
* The tests treat disabled FP monitoring as a passing configuration.
* For the notification test, the notification callback must arrive within the calculated wait period and report the configured auto-tune timeout.
