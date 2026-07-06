========================================
ChannelZapping Test Cases (Redesigned)
========================================

.. contents:: Table of Contents
   :depth: 3
   :local:

1. Overview
===========

This document describes the ChannelZapping module test cases with structured details for scope, use cases, steps, and criteria.

2. Test Suite Details
======================

Test Suite Overview
--------------------

Comprehensive test suite for ChannelZapping functionality covering FTA channel tuning, channel switching within transport streams, and cross-transport stream navigation capabilities.

Suite Configuration
--------------------

+-------------------+-------------------------+------------------------------------------------------------------+
| Parameter         | Value                   | Description                                                      |
+===================+=========================+==================================================================+
| Suite Title       | ChannelZappingSuite     |                                                                  |
+-------------------+-------------------------+------------------------------------------------------------------+
| Suite Number      | 7                       |                                                                  |
+-------------------+-------------------------+------------------------------------------------------------------+
| Test Services     | Multiple Services       | FTA channels, Home TS channels, Cross TS channels               |
+-------------------+-------------------------+------------------------------------------------------------------+
| Channel Types     | FTA, Encrypted          | Support for both Free-to-Air and encrypted channels             |
+-------------------+-------------------------+------------------------------------------------------------------+
| Transport Streams | Home TS, Cross TS       | Testing within and across transport streams                     |
+-------------------+-------------------------+------------------------------------------------------------------+
| Zapping Mode      | Enabled                 | Channel switching and navigation capabilities                    |
+-------------------+-------------------------+------------------------------------------------------------------+
| Configuration File| droid.cfg               | Contains channel parameters and zapping settings                |
+-------------------+-------------------------+------------------------------------------------------------------+
| Tuning Support    | Required                | Channel tuning and frequency management                         |
+-------------------+-------------------------+------------------------------------------------------------------+

3. Test Cases Summary
=====================

+---------------------------------------------------------------+--------------------------------------------------+---------------------------------------------------------------+
| Test Case Name                                                | File Name                                        | Description                                                   |
+===============================================================+==================================================+===============================================================+
| TC-001: TuneToFTAChannelInHomeTS                              | TuneToFTAChannelInHomeTS.java                    | Tune to Free-to-Air channel within home transport stream.    |
+---------------------------------------------------------------+--------------------------------------------------+---------------------------------------------------------------+
| TC-002: ZapFromOneChannelToAnotherChannelAcrossTS            | ZapFromOneChannelToAnotherChannelAcrossTS.java  | Channel zapping across different transport streams.          |
+---------------------------------------------------------------+--------------------------------------------------+---------------------------------------------------------------+
| TC-003: ZapFromOneChannelToAnotherChannelInHomeTS            | ZapFromOneChannelToAnotherChannelInHomeTS.java  | Channel zapping within the same transport stream.            |
+---------------------------------------------------------------+--------------------------------------------------+---------------------------------------------------------------+
| TC-004: S0_T4_SDHDHEVCZap                                    | S0_T4_SDHDHEVCZap.java                          | Channel zapping across SD, HD, and HEVC formats.            |
+---------------------------------------------------------------+--------------------------------------------------+---------------------------------------------------------------+

4. Detailed Test Cases
======================

4.1 TC-001: TuneToFTAChannelInHomeTS
------------------------------------

Scope
~~~~~

Tune to a Free-to-Air channel within the home transport stream and validate successful tuning.

Test Use Cases
~~~~~~~~~~~~~~

* Tune to FTA channel
* Validate channel reception
* Verify audio and video playback
* Check channel information

Test Steps
~~~~~~~~~~

1. Initialize tuning system
2. Select FTA channel in home TS
3. Execute tuning command
4. Wait for tuning completion
5. Validate channel lock
6. Verify signal quality
7. Check audio/video playback

Pass Criteria
~~~~~~~~~~~~~

.. note::
   * Channel tuning successful
   * Signal lock achieved
   * Audio/video playback working
   * Channel information displayed correctly

Fail Criteria
~~~~~~~~~~~~~

.. warning::
   * Tuning fails
   * No signal lock
   * Audio/video issues
   * Channel information unavailable

4.2 TC-002: ZapFromOneChannelToAnotherChannelAcrossTS
-----------------------------------------------------

Scope
~~~~~

Perform channel zapping from one channel to another channel located in a different transport stream.

Test Use Cases
~~~~~~~~~~~~~~

* Navigate from source channel
* Switch to target transport stream
* Tune to destination channel
* Validate cross-TS zapping

Test Steps
~~~~~~~~~~

1. Tune to initial channel
2. Identify target channel in different TS
3. Initiate zapping operation
4. Switch transport streams
5. Complete channel change
6. Validate successful zapping
7. Verify channel stability

Pass Criteria
~~~~~~~~~~~~~

.. note::
   * Cross-TS zapping successful
   * Channel change completed
   * Target channel tuned correctly
   * No signal interruption

Fail Criteria
~~~~~~~~~~~~~

.. warning::
   * Zapping operation fails
   * Transport stream switch issues
   * Target channel not accessible
   * Signal quality degradation

4.3 TC-003: ZapFromOneChannelToAnotherChannelInHomeTS
-----------------------------------------------------

Scope
~~~~~

Perform channel zapping between channels within the same home transport stream.

Test Use Cases
~~~~~~~~~~~~~~

* Navigate between channels
* Switch within home TS
* Validate fast zapping
* Check channel consistency

Test Steps
~~~~~~~~~~

1. Tune to source channel in home TS
2. Select target channel in same TS
3. Execute zapping command
4. Monitor zapping speed
5. Validate target channel
6. Check signal continuity
7. Verify channel information

Pass Criteria
~~~~~~~~~~~~~

.. note::
   * Fast zapping achieved
   * Channel switch successful
   * Signal continuity maintained
   * Channel information accurate

Fail Criteria
~~~~~~~~~~~~~

.. warning::
   * Slow zapping performance
   * Channel switch fails
   * Signal interruption occurs
   * Channel information incorrect

4.4 TC-004: S0_T4_SDHDHEVCZap
-----------------------------

Scope
~~~~~

Test channel zapping across different video formats, switching between SD, HD, SD, and HEVC channels sequentially with stream state monitoring.

Test Use Cases
~~~~~~~~~~~~~~

* Tune to SD format channels
* Switch to HD format channels
* Switch to HEVC format channels
* Monitor stream state changes during zapping
* Validate channel switching order and timing

Test Steps
~~~~~~~~~~

1. Initialize StreamManager and register stream state listener
2. Read channel numbers from droid.cfg for SD, HD, SD, and HEVC channels
3. Tune to first SD channel
4. Wait for stream started event (20 seconds)
5. Tune to HD channel
6. Wait for stream started event (20 seconds)
7. Tune to second SD channel
8. Wait for stream started event (20 seconds)
9. Tune to HEVC channel
10. Wait for stream started event (20 seconds)
11. Deregister stream state listener and clean up resources

Pass Criteria
~~~~~~~~~~~~~

.. note::
   * All four channels tuned successfully
   * Stream state changes detected correctly
   * All tuning steps completed in sequence
   * No tuning failures reported
   * Stream manager events fired appropriately

Fail Criteria
~~~~~~~~~~~~~

.. warning::
   * Any tuning step fails
   * Stream state listener not triggered
   * Tuning sequence does not complete
   * Channel not accessible
   * Stream errors occur during zapping

5. Channel Zapping Configuration
================================

Channel Types
-------------

+----------------+------------------+-------------------------+
| Channel Type   | Location         | Description             |
+================+==================+=========================+
| FTA Channels   | Home TS          | Free-to-Air channels    |
+----------------+------------------+-------------------------+
| Encrypted      | Home TS          | Subscription channels   |
+----------------+------------------+-------------------------+
| Cross TS       | External TS      | Remote transport stream |
+----------------+------------------+-------------------------+

Zapping Parameters
------------------

+-------------------+-------------------------+------------------------------------------------------------------+
| Parameter         | Description             | Usage                                                            |
+===================+=========================+==================================================================+
| Zapping_Speed     | Channel switch timing   | Used to measure zapping performance                              |
+-------------------+-------------------------+------------------------------------------------------------------+
| TS_Switch_Time    | Transport stream switch | Time required for cross-TS operations                           |
+-------------------+-------------------------+------------------------------------------------------------------+
| Signal_Quality    | Reception strength      | Validation of signal after zapping                              |
+-------------------+-------------------------+------------------------------------------------------------------+
| Channel_Lock      | Tuning confirmation     | Verification of successful channel acquisition                   |
+-------------------+-------------------------+------------------------------------------------------------------+

6. Error Handling
=================

The test suite handles the following scenarios:

* **Tuning Failures**: Channel not accessible or signal issues
* **Transport Stream Errors**: Cross-TS navigation problems  
* **Signal Quality Issues**: Poor reception or interference
* **Zapping Timeouts**: Slow channel switching performance
