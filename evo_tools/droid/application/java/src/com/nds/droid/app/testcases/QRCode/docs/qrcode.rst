========================================
QRCode Test Cases
========================================

.. contents:: Table of Contents
   :depth: 3
   :local:

1. Overview
===========

This document describes the QRCode module test cases with structured details for scope, use cases, steps, and criteria.

2. Test Suite Details
======================

Test Suite Overview
--------------------

Comprehensive test suite for QR Code generation functionality covering signal lock triggered QR code generation, canvas validation, and native layer integration verification.

Suite Configuration
--------------------

+-------------------+-------------------------+------------------------------------------------------------------+
| Parameter         | Value                   | Description                                                      |
+===================+=========================+==================================================================+
| Suite Title       | QRCodeSuite             |                                                                  |
+-------------------+-------------------------+------------------------------------------------------------------+
| Suite Number      | 23                      |                                                                  |
+-------------------+-------------------------+------------------------------------------------------------------+
| Test Components   | 1                       | QR code generation and validation                                |
+-------------------+-------------------------+------------------------------------------------------------------+
| QR Code Support   | Required                | Generic QR code generation capability                           |
+-------------------+-------------------------+------------------------------------------------------------------+
| Configuration File| None                    | No external configuration dependencies                          |
+-------------------+-------------------------+------------------------------------------------------------------+
| Signal Support    | Required                | Signal lock detection for QR code trigger                       |
+-------------------+-------------------------+------------------------------------------------------------------+
| Canvas Support    | Required                | Canvas API for QR code rendering validation                     |
+-------------------+-------------------------+------------------------------------------------------------------+

3. Test Cases Summary
=====================

+---------------------------------------------------------------+--------------------------------------------------+---------------------------------------------------------------+
| Test Case Name                                                | File Name                                        | Description                                                   |
+===============================================================+==================================================+===============================================================+
| TC-001: S23_T1_QRCode                                        | S23_T1_QRCode.java                               | Validate QR code generation triggered by signal lock.        |
+---------------------------------------------------------------+--------------------------------------------------+---------------------------------------------------------------+

4. Detailed Test Cases
======================

4.1 TC-001: S23_T1_QRCode
-------------------------

Scope
~~~~~

Validate QR code generation functionality triggered by satellite signal lock, including native canvas creation and validation.

Test Use Cases
~~~~~~~~~~~~~~

* Tune to transport stream
* Detect signal lock
* Trigger QR code generation on signal lock
* Validate QR code canvas creation
* Verify native layer integration (JNI.OK validation)
* Validate canvas dimensions

Test Steps
~~~~~~~~~~

1. Initialize TransportStreamManager
2. Initialize QRCodeRequestProcessor
3. Get transport stream list
4. Select default transport stream (CLIENT_DEFAULT_STARTUP_ENTRY_POINT_INDEX)
5. Register signal lock listener
6. Tune to transport stream
7. Wait for signal lock notification
8. On signal lock, build QR data string with STB configuration:
   
   * Orbital position (ORB)
   * LNB type (LNB)
   * User band info (UB)
   * Tuner count (TC)
   * Tuner status for each tuner (T0, T1, ...)

9. Call ENGAPIRequestQRCode with EPG data format
10. Wait for QRCodeResponseListener callback
11. Validate response status == SUCCESS
12. Validate canvas is not null (confirms natGetNativeCanvasReference() returned JNI.OK)
13. Validate canvas dimensions (width > 0, height > 0)

QR Data Format
~~~~~~~~~~~~~~

The QR code data follows EPG format specification:

.. code-block:: text

   ORB:<orbital>|LNB:<type>|UB:<userband>|TC:<tunercount>|T0:<status>|T1:<status>|...

Example:

.. code-block:: text

   ORB:0|LNB:U|UB:00|TC:2|T0:1|T1:0|

Where:
   * ORB: Orbital position (integer)
   * LNB: LNB type ('U' for Universal/North/South)
   * UB: User band info ("00" for Universal/North/South)
   * TC: Active tuner count
   * T0, T1, ...: Tuner status (1=LOCKED, 0=NOT_LOCKED)

Native Layer Integration
~~~~~~~~~~~~~~~~~~~~~~~~

The test validates native layer QR code generation:

1. **Request Flow:**
   
   * Java calls ``QRCodeRequestProcessor.requestQRCode()``
   * Middleware calls native ``natRequestQRCode()``
   * Native layer generates QR code bitmap
   * Native calls back ``qrCodeResponse()`` with status

2. **Canvas Population:**
   
   * Java creates Canvas object with DYNAMIC_MEMORY
   * Calls native ``natGetNativeCanvasReference()``
   * If returns ``JNI.OK``: Canvas populated with QR bitmap
   * If returns ``JNI.ERROR``: Canvas remains null, status = FAILURE

3. **Validation:**
   
   * Test verifies Canvas != null (JNI.OK received)
   * Test verifies Canvas dimensions > 0 (bitmap created)

Pass Criteria
~~~~~~~~~~~~~

.. note::
   * Transport stream tuned successfully
   * Signal lock detected (status = LOCKED)
   * QR code request initiated successfully
   * QRCodeResponseListener callback received
   * Response status == SUCCESS (0x00)
   * Canvas object is not null (natGetNativeCanvasReference() returned JNI.OK)
   * Canvas dimensions are valid (width > 0, height > 0)
   * QR data string formatted correctly

Fail Criteria
~~~~~~~~~~~~~

.. warning::
   * Transport stream list is empty
   * Failed to get transport stream
   * Signal lock not detected (status != LOCKED)
   * QRCodeException thrown during request
   * Response status == FAILURE (0x01)
   * Canvas object is null (natGetNativeCanvasReference() returned JNI.ERROR)
   * Canvas dimensions invalid (width <= 0 or height <= 0)
   * Exception during canvas validation

Technical Details
~~~~~~~~~~~~~~~~~

**APIs Used:**

* ``TransportStreamManager.getInstance()``
* ``TransportStreamManager.getTransportStreamList()``
* ``TransportStreamManager.getDefaultTransportStreamIndex()``
* ``TransportStreamManager.registerSignalListener()``
* ``TransportStreamManager.selectTransportStream()``
* ``TransportStreamManager.getActiveNumOfLnbs()``
* ``QRCodeRequestProcessor.requestQRCode()``
* ``QRCodeEvent.getStatus()``
* ``QRCodeEvent.getCanvas()``
* ``Canvas.getAbsoluteWidth()``
* ``Canvas.getAbsoluteHeight()``

**Constants:**

* ``QRCodeRequestProcessor.QR_CODE_MW_REQ_TYPE_EPG_DATA`` = 0x03
* ``QRCodeEvent.SUCCESS`` = 0x00
* ``QRCodeEvent.FAILURE`` = 0x01
* ``TunerStatus.LOCKED`` = 1
* ``TunerStatus.NOT_LOCKED`` = 0
* ``JNI.OK`` = 0
* ``JNI.ERROR`` = -1

**Timeouts:**

* Signal lock wait: 5000 ms (stall duration)

Dependencies
~~~~~~~~~~~~

**Required Features:**

* ``FEATURE_GENERIC_QR_CODE_SUPPORT`` - Must be enabled

**Required APIs:**

* Transport Stream Management APIs
* QR Code Generation APIs  
* Canvas APIs
* Signal Lock Listener APIs

**No Configuration Dependencies:**

* Test does not read from droid.cfg
* Test does not use DroidConfig class
* All data collected dynamically from APIs

Known Limitations
~~~~~~~~~~~~~~~~~

* Test currently uses hardcoded values for orbital position (0), LNB type ('U'), and user band ("00")
* Satellite delivery descriptor support commented out
* Test uses TUNER_1 (Tuner ID 0) only
* Canvas rendering to screen not implemented (only generation validated)

5. Future Enhancements
======================

Potential Test Case Extensions
-------------------------------

* **S23_T2_QRCode_SatCR**: Test QR code generation with SatCR LNB configuration
* **S23_T3_QRCode_TunerStatus**: Test QR code generation with multiple tuner status combinations
* **S23_T4_QRCode_EntryPoints**: Test QR code generation with different transport stream entry points
* **S23_T5_QRCode_Display**: Test QR code rendering to TV screen
* **S23_T6_QRCode_Decode**: Test QR code decoding and data validation

Feature Improvements
--------------------

* Add support for real orbital position from satellite delivery descriptor
* Add support for different LNB types (SatCR, Custom)
* Add dynamic user band calculation
* Add QR code display on screen functionality
* Add QR code decoding validation
* Add performance metrics (generation time)

6. References
=============

Related Documentation
---------------------

* QR Code Middleware Architecture Document
* EPG Data Format Specification
* Transport Stream Management API Guide
* Canvas API Reference
* Signal Lock Test Cases (Suite 22)

Code Files
----------

* ``QRCodeSuite.java`` - Test suite orchestrator
* ``S23_T1_QRCode.java`` - Signal lock QR code test case
* ``QRCodeRequestProcessor.java`` - QR code request API
* ``QRCodeEvent.java`` - QR code event interface
* ``QRCodeRequestEvent.java`` - QR code event implementation

7. Revision History
===================

+----------+------------+------------------+-----------------------------------------------+
| Version  | Date       | Author           | Description                                   |
+==========+============+==================+===============================================+
| 1.0      | 2025-11-12 | vgokulms         | Initial version - S23_T1_QRCode test case    |
+----------+------------+------------------+-----------------------------------------------+
