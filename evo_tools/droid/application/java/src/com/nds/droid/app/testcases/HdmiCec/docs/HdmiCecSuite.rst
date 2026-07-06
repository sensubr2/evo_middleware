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

Comprehensive test suite for HDMI CEC (Consumer Electronics Control) functionality. The suite validates put and get operations for CEC enable and One Touch Play enable settings exposed through the ``HdmiCec`` class (accessed via ``HdmiCec.getInstance()``), and the standby-related policy propagation behaviour introduced by EVOLUTION-53 / CR832 Story 9. Each test case writes a value and reads it back to confirm the value is stored and retrieved correctly. Two additional test cases verify that the CEC enable policy is correctly persisted for standby entry/exit scenarios and that runtime policy changes are immediately reflected without a reboot.

Suite Configuration
--------------------

+-------------------+----------------------------------------------+--------------------------------------------------------------+
| Parameter         | Value                                        | Description                                                  |
+===================+==============================================+==============================================================+
| Suite Title       | HdmiCecSuite                                 | HDMI CEC test suite                                          |
+-------------------+----------------------------------------------+--------------------------------------------------------------+
| Suite Number      | 25                                           | Suite identifier for HDMI CEC testing                        |
+-------------------+----------------------------------------------+--------------------------------------------------------------+
| Test Components   | 4                                            | CEC enable, One Touch Play enable, CEC standby policy, and   |
|                   |                                              | CEC runtime policy change put/get validation                 |
+-------------------+----------------------------------------------+--------------------------------------------------------------+
| Feature Flag      | FEATURE_HDMI_CEC_SUPPORT /                   | All files in this suite are guarded by these build/test-run  |
|                   | FEATURE_HDMI_CEC_SUPPORT_ON                  | feature flags                                                |
+-------------------+----------------------------------------------+--------------------------------------------------------------+
| HdmiCec Interface | Required                                     | com.nds.epg.hdmicec.HdmiCec accessed via HdmiCec.getInstance() |
+-------------------+----------------------------------------------+--------------------------------------------------------------+
| Story Reference   | EVOLUTION-53 / CR832 Story 9                 | Standby handling CEC policy propagation requirement          |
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
| TC-003: S25_T3_CecStandbyPolicyPropagation                   | S25_T3_CecStandbyPolicyPropagation.java         | Validate CEC enable policy persists correctly for standby     |
|                                                               |                                                  | entry/exit scenarios; confirm no state corruption.            |
+---------------------------------------------------------------+--------------------------------------------------+---------------------------------------------------------------+
| TC-004: S25_T4_CecRuntimePolicyChange                        | S25_T4_CecRuntimePolicyChange.java              | Validate runtime CEC enable policy change is immediately      |
|                                                               |                                                  | reflected without a reboot (bidirectional toggle).            |
+---------------------------------------------------------------+--------------------------------------------------+---------------------------------------------------------------+

Related Test Case Documents
---------------------------

- `hdmicec_standby_l3_testcases_summary.rst <hdmicec_standby_l3_testcases_summary.rst>`_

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

4.3 TC-003: S25_T3_CecStandbyPolicyPropagation
------------------------------------------------

Scope
~~~~~

Validates that the CEC enable policy is correctly written to and read from
persistent storage in the context of standby entry and exit scenarios
(EVOLUTION-53 / CR832 Story 9).  The test exercises three phases:

* **Phase 1:** sets ``cec_enable=true`` and verifies read-back is ``true``.
  Represents the pre-standby state where the SHIM layer would issue
  ``INACTIVE_SOURCE`` and ``STANDBY`` CEC ioctls on the next standby entry.
* **Phase 2:** sets ``cec_enable=false`` and verifies read-back is ``false``.
  Represents the pre-standby state where the SHIM gate
  (``user_cec_enable=FALSE``) suppresses all CEC ioctls.
* **Phase 3:** reads ``isEnabled()`` without any intervening write to confirm
  the disabled policy persists after the enabled → disabled transition
  (no state corruption).

Test Use Cases
~~~~~~~~~~~~~~

* Obtain the ``HdmiCec`` singleton via ``HdmiCec.getInstance()``
* Save the original ``cec_enable`` value for later restoration
* Phase 1: set ``cec_enable=true`` and verify (pre-standby CEC active policy)
* Phase 2: set ``cec_enable=false`` and verify (pre-standby CEC blocked policy)
* Phase 3: read ``isEnabled()`` without a write; verify still ``false``
* Restore original ``cec_enable`` state on cleanup

Test Steps
~~~~~~~~~~

1. Call ``HdmiCec.getInstance()`` to obtain the ``HdmiCec`` instance
2. Call ``isEnabled()`` to read and store the original value
3. (Phase 1) Call ``setEnabled(true)``; verify return value is 0 (success)
4. Call ``isEnabled()`` and verify the returned value is ``true``
5. (Phase 2) Call ``setEnabled(false)``; verify return value is 0 (success)
6. Call ``isEnabled()`` and verify the returned value is ``false``
7. (Phase 3) Call ``isEnabled()`` again with no intervening write; verify ``false``
8. On cleanup (``unInit``), restore the original value via ``setEnabled(originalValue)``

Pass Criteria
~~~~~~~~~~~~~

.. note::
   * ``HdmiCec.getInstance()`` returns a non-null ``HdmiCec`` instance
   * Phase 1: ``setEnabled(true)`` returns 0; ``isEnabled()`` returns ``true``
   * Phase 2: ``setEnabled(false)`` returns 0; ``isEnabled()`` returns ``false``
   * Phase 3: ``isEnabled()`` (no write) still returns ``false`` — no state corruption
   * Original ``cec_enable`` state is restored successfully in ``unInit``

Fail Criteria
~~~~~~~~~~~~~

.. warning::
   * ``HdmiCec.getInstance()`` returns ``null``
   * Any ``setEnabled()`` call returns a non-zero error code
   * Phase 1 read-back does not return ``true``
   * Phase 2 read-back does not return ``false``
   * Phase 3 consistency read does not return ``false`` (state corruption detected)
   * Any ``PersistentStoreException`` is thrown during set or get

4.4 TC-004: S25_T4_CecRuntimePolicyChange
------------------------------------------

Scope
~~~~~

Validates that a runtime change to the CEC enable policy via ``setEnabled``
is immediately and consistently reflected by subsequent ``isEnabled`` reads
within the same session, without requiring a reboot or session restart.

This directly validates the EVOLUTION-53 / CR832 Story 9 requirement that
user-facing EPG changes to ``user_cec_enable`` must take effect at the next
standby/wake transition without a device reboot.  The test exercises a full
three-step toggle sequence (``true`` → ``false`` → ``true``) to confirm both
directions of the runtime change are honoured and that no one-shot latch or
caching defect prevents repeated changes.

Test Use Cases
~~~~~~~~~~~~~~

* Obtain the ``HdmiCec`` singleton via ``HdmiCec.getInstance()``
* Save the original ``cec_enable`` value for later restoration
* Step 1: runtime enable — set ``true`` mid-session; verify immediate read-back
* Step 2: runtime disable without reboot — set ``false``; verify immediate read-back
* Step 3: runtime re-enable — toggle back to ``true``; verify immediate read-back
* Confirm bidirectional runtime toggle works without reboot or session restart
* Restore original ``cec_enable`` state on cleanup

Test Steps
~~~~~~~~~~

1. Call ``HdmiCec.getInstance()`` to obtain the ``HdmiCec`` instance
2. Call ``isEnabled()`` to read and store the original value
3. (Step 1) Call ``setEnabled(true)``; verify return value is 0 (success)
4. Call ``isEnabled()`` and verify the returned value is ``true``
5. (Step 2) Call ``setEnabled(false)``; verify return value is 0 (success)
6. Call ``isEnabled()`` and verify the returned value is ``false``
7. (Step 3) Call ``setEnabled(true)``; verify return value is 0 (success)
8. Call ``isEnabled()`` and verify the returned value is ``true``
9. On cleanup (``unInit``), restore the original value via ``setEnabled(originalValue)``

Pass Criteria
~~~~~~~~~~~~~

.. note::
   * ``HdmiCec.getInstance()`` returns a non-null ``HdmiCec`` instance
   * Step 1: ``setEnabled(true)`` returns 0; ``isEnabled()`` returns ``true``
   * Step 2: ``setEnabled(false)`` returns 0; ``isEnabled()`` returns ``false`` (no reboot)
   * Step 3: second ``setEnabled(true)`` returns 0; ``isEnabled()`` returns ``true``
   * All three toggle steps pass in a single uninterrupted session
   * Original ``cec_enable`` state is restored successfully in ``unInit``

Fail Criteria
~~~~~~~~~~~~~

.. warning::
   * ``HdmiCec.getInstance()`` returns ``null``
   * Any ``setEnabled()`` call returns a non-zero error code
   * Step 1 read-back does not return ``true`` — runtime enable not propagated
   * Step 2 read-back does not return ``false`` — runtime disable not propagated
     (possible stale cache or one-shot latch defect)
   * Step 3 read-back does not return ``true`` — toggle-back not propagated
   * Any ``PersistentStoreException`` is thrown during set or get
