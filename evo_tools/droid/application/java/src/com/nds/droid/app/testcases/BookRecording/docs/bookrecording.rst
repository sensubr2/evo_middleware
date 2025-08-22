========================================
BookRecording Test Cases
========================================

.. contents:: Table of Contents
   :depth: 3
   :local:

1. Overview
===========

This document describes the BookRecording module test cases with structured details for scope, use cases, steps, and criteria.

2. Test Suite Details
======================

Test Suite Overview
--------------------

Comprehensive test suite for BookRecording functionality covering current event recording, non-tuned service recording, FTA services, event filtering, and series booking capabilities.

Suite Configuration
--------------------

+-------------------+-------------------------+------------------------------------------------------------------+
| Parameter         | Value                   | Description                                                      |
+===================+=========================+==================================================================+
| Suite Title       | BookRecordingSuite      |                                                                  |
+-------------------+-------------------------+------------------------------------------------------------------+
| Suite Number      | 4                       |                                                                  |
+-------------------+-------------------------+------------------------------------------------------------------+
| Test Services     | 4 Services              | pseudoNumberService1, pseudoNumberService2,                     |
|                   |                         | pseudoNumberService3, pseudoNumberService4                      |
+-------------------+-------------------------+------------------------------------------------------------------+
| PVR Mode          | Enabled                 | Two-step PVR initialization required                            |
+-------------------+-------------------------+------------------------------------------------------------------+
| Configuration File| droid.cfg               | Contains wait times and service parameters                      |
+-------------------+-------------------------+------------------------------------------------------------------+
| EIT-PF Support    | Required                | Event Information Table - Present/Following                     |
+-------------------+-------------------------+------------------------------------------------------------------+
| Recording Types   | Single, Series          | Support for both individual and series recordings               |
+-------------------+-------------------------+------------------------------------------------------------------+

3. Test Cases Summary
=====================

+---------------------------------------------------------------+--------------------------------------------------+---------------------------------------------------------------+
| Test Case Name                                                | File Name                                        | Description                                                   |
+===============================================================+==================================================+===============================================================+
| TC-001: S4_T1_CurrentEventBookRecordAndStop                  | S4_T1_CurrentEventBookRecordAndStop.java        | Book current event, start recording, then stop and validate. |
+---------------------------------------------------------------+--------------------------------------------------+---------------------------------------------------------------+
| TC-002: S4_T2_CurrentEventBookRecordForNonTunedService       | S4_T2_CurrentEventBookRecordForNonTunedService  | Book and record across tuned and non-tuned services.         |
|                                                               | .java                                            |                                                               |
+---------------------------------------------------------------+--------------------------------------------------+---------------------------------------------------------------+
| TC-031: S4_T31_CurrentEventBookRecordForFtaTunedService      | S4_T31_CurrentEventBookRecordForFtaTunedService | Verify recording functionality for Free-to-Air services.     |
|                                                               | .java                                            |                                                               |
+---------------------------------------------------------------+--------------------------------------------------+---------------------------------------------------------------+
| TC-004: S4_T4_BookedEventListFilterTypes                     | S4_T4_BookedEventListFilterTypes.java           | Test various filter types for booked events.                 |
+---------------------------------------------------------------+--------------------------------------------------+---------------------------------------------------------------+
| TC-006: S4_T6_Seriesbooking                                  | S4_T6_Seriesbooking.java                        | Test series recording booking and management.                 |
+---------------------------------------------------------------+--------------------------------------------------+---------------------------------------------------------------+

4. Detailed Test Cases
======================

4.1 TC-001: S4_T1_CurrentEventBookRecordAndStop
------------------------------------------------

Scope
~~~~~

Book current event, start recording, then stop recording and validate event information.

Test Use Cases
~~~~~~~~~~~~~~

* Book current event
* Start recording
* Stop recording
* Validate recorded data

Test Steps
~~~~~~~~~~

1. Wait for EIT-PF table acquisition
2. Book current event (event1)
3. Start recording
4. Book second current event (event2)
5. Stop recording of first event
6. Validate name, time, and channel

Pass Criteria
~~~~~~~~~~~~~

.. note::
   * Recording notifications received
   * Events recorded successfully
   * Event data matches

Fail Criteria
~~~~~~~~~~~~~

.. warning::
   * Recording fails
   * Event data mismatch

4.2 TC-002: S4_T2_CurrentEventBookRecordForNonTunedService
----------------------------------------------------------

Scope
~~~~~

Validate recording across tuned and non-tuned services with dynamic switching.

Test Use Cases
~~~~~~~~~~~~~~

* Book current event on non-tuned service
* Book future events
* Switch services
* Validate recordings

Test Steps
~~~~~~~~~~

1. Tune to service2
2. Book current event on service1
3. Book future events
4. Switch to service1
5. Validate recordings

Pass Criteria
~~~~~~~~~~~~~

.. note::
   * Recordings start correctly
   * Cross-service booking works

Fail Criteria
~~~~~~~~~~~~~

.. warning::
   * Booking fails
   * Recordings not triggered

4.3 TC-031: S4_T31_CurrentEventBookRecordForFtaTunedService
-----------------------------------------------------------

Scope
~~~~~

Verify Free-to-Air service recording functionality.

Test Use Cases
~~~~~~~~~~~~~~

* Tune to FTA service
* Book current event
* Validate recording

Test Steps
~~~~~~~~~~

1. Tune to FTA service
2. Acquire EIT-PF data
3. Book event
4. Validate recording

Pass Criteria
~~~~~~~~~~~~~

.. note::
   * FTA service identified
   * Recording successful without DRM issues

Fail Criteria
~~~~~~~~~~~~~

.. warning::
   * FTA event not recorded
   * Errors encountered

4.4 TC-004: S4_T4_BookedEventListFilterTypes
---------------------------------------------

Scope
~~~~~

Validate filter functionality for booked events.

Test Use Cases
~~~~~~~~~~~~~~

* Apply filters
* Retrieve lists
* Validate results

Test Steps
~~~~~~~~~~

1. Book multiple events
2. Apply filter types
3. Retrieve results
4. Validate filter accuracy

Pass Criteria
~~~~~~~~~~~~~

.. note::
   * Correct results returned
   * Empty cases handled

Fail Criteria
~~~~~~~~~~~~~

.. warning::
   * Incorrect filter results
   * Errors during filtering

4.5 TC-006: S4_T6_Seriesbooking
--------------------------------

Scope
~~~~~

Test series recording booking and management.

Test Use Cases
~~~~~~~~~~~~~~

* Identify series
* Book series
* Manage individual episodes

Test Steps
~~~~~~~~~~

1. Identify series events
2. Book series
3. Modify and cancel series
4. Validate parameters

Pass Criteria
~~~~~~~~~~~~~

.. note::
   * Series identified correctly
   * Episodes booked
   * Cancellation works

Fail Criteria
~~~~~~~~~~~~~

.. warning::
   * Series booking fails
   * Episodes missing