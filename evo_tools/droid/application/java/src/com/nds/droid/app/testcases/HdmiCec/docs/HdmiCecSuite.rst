====================================
HdmiCec Test Cases
====================================

.. contents:: Table of Contents
   :depth: 3
   :local:

1. Overview
===========

This document describes the HdmiCec module test cases with structured details for scope, use cases, steps, and criteria.

2. Test Suite Details
======================

Test Suite Overview
--------------------

Comprehensive test suite for HDMI CEC (Consumer Electronics Control) functionality. The suite validates put and get operations for CEC enable and One Touch Play enable settings exposed through the ``HdmiCec`` class (accessed via ``HdmiCec.getInstance()``). Each test case writes a value and reads it back to confirm the value is stored and retrieved correctly.

Suite Configuration
--------------------

+-------------------+----------------------------------------------+--------------------------------------------------------------+
| Parameter         | Value                                        | Description                                                  |
+===================+==============================================+==============================================================+
| Suite Title       | HdmiCecSuite                                 | HDMI CEC test suite                                          |
+-------------------+----------------------------------------------+--------------------------------------------------------------+
| Suite Number      | 25                                           | Suite identifier for HDMI CEC testing                        |
+-------------------+----------------------------------------------+--------------------------------------------------------------+
| Test Components   | 2                                            | CEC enable and One Touch Play enable put/get validation      |
+-------------------+----------------------------------------------+--------------------------------------------------------------+
| Feature Flag      | FEATURE_HDMI_CEC_SUPPORT /                   | All files in this suite are guarded by these build/test-run  |
|                   | FEATURE_HDMI_CEC_SUPPORT_ON                  | feature flags                                                |
+-------------------+----------------------------------------------+--------------------------------------------------------------+
| HdmiCec Interface | Required                                     | com.nds.epg.hdmicec.HdmiCec accessed via HdmiCec.getInstance() |
+-------------------+----------------------------------------------+--------------------------------------------------------------+
| Configuration File| droid.cfg                                    | Standard droid configuration file                            |
+-------------------+----------------------------------------------+--------------------------------------------------------------+

3. Test Cases Summary
=====================

+---------------------------------------------------------------+--------------------------------------------------+---------------------------------------------------------------+
| Test Case Name                                                | File Name                                        | Description                                                   |
+===============================================================+==================================================+===============================================================+
| TC-001: S25_T1_CecEnable                                     | S25_T1_CecEnable.java                           | Validate setEnabled (put) and isEnabled (get) functions.      |
+---------------------------------------------------------------+--------------------------------------------------+---------------------------------------------------------------+
| TC-002: S25_T2_OneTouchPlayEnable                            | S25_T2_OneTouchPlayEnable.java                  | Validate setOneTouchPlayEnabled (put) and isOneTouchPlayEnabled (get) functions. |
+---------------------------------------------------------------+--------------------------------------------------+---------------------------------------------------------------+

4. Detailed Test Cases
======================

4.1 TC-001: S25_T1_CecEnable
------------------------------

Scope
~~~~~

Validates the ``setEnabled`` (put) and ``isEnabled`` (get) functions of the ``HdmiCec`` class. The test writes both ``true`` and ``false`` values and confirms that each read-back value matches the written value. The original setting is restored after the test.

Test Use Cases
~~~~~~~~~~~~~~

* Obtain the HdmiCec singleton instance via ``HdmiCec.getInstance()``
* Read and save the current CEC enable state
* Set CEC enable to ``true`` and verify the stored value
* Set CEC enable to ``false`` and verify the stored value
* Restore the original CEC enable state on cleanup

Test Steps
~~~~~~~~~~

1. Call ``HdmiCec.getInstance()`` to obtain the ``HdmiCec`` instance
2. Call ``isEnabled()`` to read and store the current (original) value
3. Call ``setEnabled(true)`` to enable CEC; verify return value is 0 (success)
4. Call ``isEnabled()`` and verify the returned value is ``true``
5. Call ``setEnabled(false)`` to disable CEC; verify return value is 0 (success)
6. Call ``isEnabled()`` and verify the returned value is ``false``
7. On cleanup (unInit), restore the original value via ``setEnabled(originalValue)``

Pass Criteria
~~~~~~~~~~~~~

.. note::
   * ``HdmiCec.getInstance()`` returns a non-null ``HdmiCec`` instance
   * ``isEnabled()`` returns the original value
   * After ``setEnabled(true)``, ``isEnabled()`` returns ``true``
   * After ``setEnabled(false)``, ``isEnabled()`` returns ``false``
   * ``setEnabled()`` returns 0 (success) for both calls
   * Original CEC enable state is restored successfully in unInit

Fail Criteria
~~~~~~~~~~~~~

.. warning::
   * ``HdmiCec.getInstance()`` returns ``null``
   * ``setEnabled()`` returns a non-zero error code
   * Read-back value does not match the written value (``true`` or ``false``)

4.2 TC-002: S25_T2_OneTouchPlayEnable
---------------------------------------

Scope
~~~~~

Validates the ``setOneTouchPlayEnabled`` (put) and ``isOneTouchPlayEnabled`` (get) functions of the ``HdmiCec`` class. The test writes both ``true`` and ``false`` values and confirms that each read-back value matches the written value. The original setting is restored after the test.

Test Use Cases
~~~~~~~~~~~~~~

* Obtain the HdmiCec singleton instance via ``HdmiCec.getInstance()``
* Read and save the current One Touch Play enable state
* Set One Touch Play enable to ``true`` and verify the stored value
* Set One Touch Play enable to ``false`` and verify the stored value
* Restore the original One Touch Play enable state on cleanup

Test Steps
~~~~~~~~~~

1. Call ``HdmiCec.getInstance()`` to obtain the ``HdmiCec`` instance
2. Call ``isOneTouchPlayEnabled()`` to read and store the current (original) value
3. Call ``setOneTouchPlayEnabled(true)`` to enable One Touch Play; verify return value is 0 (success)
4. Call ``isOneTouchPlayEnabled()`` and verify the returned value is ``true``
5. Call ``setOneTouchPlayEnabled(false)`` to disable One Touch Play; verify return value is 0 (success)
6. Call ``isOneTouchPlayEnabled()`` and verify the returned value is ``false``
7. On cleanup (unInit), restore the original value via ``setOneTouchPlayEnabled(originalValue)``

Pass Criteria
~~~~~~~~~~~~~

.. note::
   * ``HdmiCec.getInstance()`` returns a non-null ``HdmiCec`` instance
   * ``isOneTouchPlayEnabled()`` returns the original value
   * After ``setOneTouchPlayEnabled(true)``, ``isOneTouchPlayEnabled()`` returns ``true``
   * After ``setOneTouchPlayEnabled(false)``, ``isOneTouchPlayEnabled()`` returns ``false``
   * ``setOneTouchPlayEnabled()`` returns 0 (success) for both calls
   * Original One Touch Play enable state is restored successfully in unInit

Fail Criteria
~~~~~~~~~~~~~

.. warning::
   * ``HdmiCec.getInstance()`` returns ``null``
   * ``setOneTouchPlayEnabled()`` returns a non-zero error code
   * Read-back value does not match the written value (``true`` or ``false``)
