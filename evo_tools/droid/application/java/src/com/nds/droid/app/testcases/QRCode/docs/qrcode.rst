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
* Start signal quality monitoring on signal lock
* Collect signal quality metrics (BER, Signal Strength, Signal Quality, CNR)
* Build QR data string with STB configuration and signal quality metrics
* Trigger QR code generation with collected data
* Validate QR code canvas creation
* Verify native layer integration (JNI.OK validation)
* Validate canvas dimensions

Test Steps
~~~~~~~~~~

1. Initialize TransportStreamManager
2. Initialize QRCodeRequestProcessor
3. Get transport stream list
4. Select default transport stream (CLIENT_DEFAULT_STARTUP_ENTRY_POINT_INDEX)
5. Register signal quality listener (SignalQualityExListener)
6. Register signal lock listener (SignalLockStatusListener)
7. Tune to transport stream
8. Wait for signal lock notification
9. On signal lock:
   
   * Start signal quality extended monitoring using startSignalQualityExMonitoring()
   * Wait for SignalQualityExListener callback

10. On signal quality callback (first callback only):
   
   * Collect signal quality metrics (BER, Signal Strength, Signal Quality, CNR)
   * Stop signal quality monitoring using stopSignalQualityExMonitoring()
   * Build QR data string with STB configuration and signal metrics:
     
     - Orbital position (ORB): 0 (default)
     - LNB type (LNB): 'U' (Universal)
     - User band (UB): "00"
     - Tuner count (TC): from getActiveNumOfLnbs()
     - Bit Error Rate (BER): from signal quality callback
     - Signal Strength (SS): from signal quality callback
     - Signal Quality (SQ): from signal quality callback
     - Carrier-to-Noise Ratio (CNR): from signal quality callback
     - Tuner status (T0): 1 if locked, 0 if not locked
   
   * Call ENGAPIRequestQRCode with EPG data format

11. Wait for QRCodeResponseListener callback
12. Validate response status == SUCCESS
13. Validate canvas is not null (confirms natGetNativeCanvasReference() returned JNI.OK)
14. Validate canvas dimensions (width > 0, height > 0)

QR Data Format
~~~~~~~~~~~~~~

The QR code data follows EPG format specification with signal quality metrics:

.. code-block:: text

   ORB:<orbital>|LNB:<type>|UB:<userband>|TC:<tunercount>|BER:<bit_error_rate>|SS:<signal_strength>|SQ:<signal_quality>|CNR:<carrier_noise_ratio>|T0:<status>|

Example:

.. code-block:: text

   ORB:0|LNB:U|UB:00|TC:1|BER:10|SS:192|SQ:62|CNR:100|T0:1|

Where:
   * ORB: Orbital position (integer, default: 0)
   * LNB: LNB type ('U' for Universal/North/South)
   * UB: User band info ("00" for Universal/North/South)
   * TC: Active tuner count
   * BER: Bit Error Rate (errors per 10 million bits, from signal quality monitoring)
   * SS: Signal Strength (0-255 range, from signal quality monitoring)
   * SQ: Signal Quality (0-63 range, from signal quality monitoring)
   * CNR: Carrier-to-Noise Ratio (dB units, from signal quality monitoring)
   * T0: Tuner 0 status (1=LOCKED, 0=NOT_LOCKED)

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
   * Signal quality listener registered successfully
   * Signal quality monitoring started successfully
   * Signal quality callback received with valid metrics
   * Signal quality monitoring stopped successfully
   * QR code request initiated successfully with signal metrics
   * QRCodeResponseListener callback received
   * Response status == SUCCESS (0x00)
   * Canvas object is not null (natGetNativeCanvasReference() returned JNI.OK)
   * Canvas dimensions are valid (width > 0, height > 0)
   * QR data string formatted correctly with signal quality data

Fail Criteria
~~~~~~~~~~~~~

.. warning::
   * Transport stream list is empty
   * Failed to get transport stream
   * Signal lock not detected (status != LOCKED)
   * Signal quality listener registration fails
   * Signal quality monitoring failed to start
   * Signal quality callback timeout (no data received)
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
* ``TransportStreamManager.registerSignalListener(tunerID, SignalLockStatusListener)``
* ``TransportStreamManager.registerSignalListener(tunerID, SignalQualityExListener)``
* ``TransportStreamManager.selectTransportStream()``
* ``TransportStreamManager.startSignalQualityExMonitoring()``
* ``TransportStreamManager.stopSignalQualityExMonitoring()``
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
* Signal Quality Extended Monitoring APIs
* QR Code Generation APIs  
* Canvas APIs
* Signal Lock Listener APIs
* Signal Quality Extended Listener APIs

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

5. References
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

Revision History
----------------

+----------+------------+------------------+-----------------------------------------------+
| Version  | Date       | Author           | Description                                   |
+==========+============+==================+===============================================+
| 1.0      | 2025-11-12 | vgokulms         | Initial version - S23_T1_QRCode test case    |
+----------+------------+------------------+-----------------------------------------------+
