========================================================
HDMI CEC Standby Handling — L3 Test Cases Summary
========================================================

.. contents:: Table of Contents
   :depth: 3
   :local:

1. Overview
===========

This document describes the HDMI CEC standby handling L3 test cases
introduced for EVOLUTION-53 / CR832 Story 9. It provides structured
details covering scope, use cases, test steps, and pass/fail criteria
for the two new test cases added to Suite 25 (``HdmiCecSuite``).

At the L3 level the Droid framework cannot directly trigger an OS
standby transition, so these tests verify the API-layer behaviour that
underpins standby policy propagation.  Direct kernel ``ioctl``
verification (``cecWriteIoctl``, ``INACTIVE_SOURCE``, ``STANDBY``
opcodes) is performed at the L1 / C++ unit-test layer.  The L3 tests
focus on:

* **Policy persistence** — ``setEnabled`` writes to NVRAM and
  ``isEnabled`` reads it back correctly within the same session.
* **Policy stability** — the stored value does not become corrupted
  across state transitions (enabled → disabled).
* **Runtime toggle** — changing ``setEnabled`` mid-session is
  immediately reflected by ``isEnabled`` without a reboot, satisfying
  the EVOLUTION-53 requirement that user CEC preference changes take
  effect at the next standby/wake transition.

2. Test Suite Details
======================

Test Suite Overview
--------------------

The suite validates HDMI CEC standby policy propagation behaviour
exposed through the ``HdmiCec`` class (accessed via
``HdmiCec.getInstance()``).  The two test cases complement the
existing ``S25_T1_CecEnable`` (basic put/get) and
``S25_T2_OneTouchPlayEnable`` tests by adding scenario-specific
coverage for:

* Pre-standby CEC policy state (enabled vs. disabled) and what each
  state means for SHIM-layer CEC ioctl gating.
* Bidirectional runtime policy changes within a single session (no
  reboot required).

Suite Configuration
--------------------

+-------------------+----------------------------------------------+--------------------------------------------------------------+
| Parameter         | Value                                        | Description                                                  |
+===================+==============================================+==============================================================+
| Suite Title       | HdmiCecSuite                                 | HDMI CEC test suite (Suite 25)                               |
+-------------------+----------------------------------------------+--------------------------------------------------------------+
| Suite Number      | 25                                           | Suite identifier for HDMI CEC testing                        |
+-------------------+----------------------------------------------+--------------------------------------------------------------+
| Test Components   | 4                                            | T1 CEC enable, T2 OTP enable, T3 standby policy,             |
|                   |                                              | T4 runtime policy change                                     |
+-------------------+----------------------------------------------+--------------------------------------------------------------+
| Story Reference   | EVOLUTION-53 / CR832 Story 9                 | Standby handling CEC policy propagation requirement          |
+-------------------+----------------------------------------------+--------------------------------------------------------------+
| Feature Flag      | FEATURE_HDMI_CEC_SUPPORT /                   | All files in this suite are guarded by these build/test-run  |
|                   | FEATURE_HDMI_CEC_SUPPORT_ON                  | feature flags                                                |
+-------------------+----------------------------------------------+--------------------------------------------------------------+
| HdmiCec Interface | Required                                     | ``com.nds.epg.hdmicec.HdmiCec`` via ``HdmiCec.getInstance()``|
+-------------------+----------------------------------------------+--------------------------------------------------------------+
| Configuration File| droid.cfg                                    | Standard Droid configuration file                            |
+-------------------+----------------------------------------------+--------------------------------------------------------------+

3. Test Cases Summary
=====================

+-----------------------------------------------------------------------+----------------------------------------------+--------------------------------------------------------------------+
| Test Case Name                                                        | File Name                                    | Description                                                        |
+=======================================================================+==============================================+====================================================================+
| TC-003: S25_T3_CecStandbyPolicyPropagation                           | S25_T3_CecStandbyPolicyPropagation.java      | Validate CEC enable policy persists correctly for standby entry    |
|                                                                       |                                              | and exit scenarios; confirm no state corruption across transitions. |
+-----------------------------------------------------------------------+----------------------------------------------+--------------------------------------------------------------------+
| TC-004: S25_T4_CecRuntimePolicyChange                                | S25_T4_CecRuntimePolicyChange.java           | Validate that a runtime change to CEC enable policy is immediately |
|                                                                       |                                              | reflected without a reboot (bidirectional toggle).                 |
+-----------------------------------------------------------------------+----------------------------------------------+--------------------------------------------------------------------+

4. Detailed Test Cases
======================

4.1 TC-003: S25_T3_CecStandbyPolicyPropagation
-----------------------------------------------

Scope
~~~~~

Validates that the CEC enable policy is correctly written to and read
from persistent storage in the context of standby entry and exit
scenarios.  The test exercises three phases:

1. **Phase 1 — Standby entry with CEC enabled:** sets
   ``cec_enable=true`` and verifies it reads back ``true``.  This
   represents the pre-standby policy state in which the SHIM layer
   would issue ``INACTIVE_SOURCE`` and ``STANDBY`` CEC ioctls.

2. **Phase 2 — Standby entry with CEC disabled:** sets
   ``cec_enable=false`` and verifies it reads back ``false``.  This
   represents the pre-standby policy state in which the SHIM gate
   (``user_cec_enable=FALSE``) suppresses all CEC ioctls even though
   ``SHIM_hdmiCEC_standby(TRUE)`` is still called.

3. **Phase 3 — Post-transition consistency:** reads ``isEnabled()``
   without any intervening write to confirm the disabled policy
   persists and has not been corrupted by the enabled → disabled
   transition.

Test Use Cases
~~~~~~~~~~~~~~

* Obtain the ``HdmiCec`` singleton instance via ``HdmiCec.getInstance()``
* Save the original ``cec_enable`` value for later restoration
* Simulate pre-standby CEC-enabled policy: set ``true``, verify read-back
* Simulate pre-standby CEC-disabled policy: set ``false``, verify read-back
* Confirm policy stability: read ``isEnabled()`` without a write and verify
  value is still ``false`` (no state corruption after transition)
* Restore original ``cec_enable`` state on cleanup

Test Steps
~~~~~~~~~~

1. Call ``HdmiCec.getInstance()`` to obtain the ``HdmiCec`` instance
2. Call ``isEnabled()`` to read and store the original value
3. **(Phase 1)** Call ``setEnabled(true)``; verify return value is 0 (success)
4. Call ``isEnabled()`` and verify the returned value is ``true``
   (standby policy active — SHIM would fire CEC ioctls)
5. **(Phase 2)** Call ``setEnabled(false)``; verify return value is 0 (success)
6. Call ``isEnabled()`` and verify the returned value is ``false``
   (standby policy inactive — SHIM suppresses CEC ioctls)
7. **(Phase 3)** Call ``isEnabled()`` again without any write; verify the
   returned value is still ``false`` (consistency — no state corruption)
8. On cleanup (``unInit``), restore the original value via ``setEnabled(originalValue)``

Pass Criteria
~~~~~~~~~~~~~

.. note::
   * ``HdmiCec.getInstance()`` returns a non-null ``HdmiCec`` instance
   * Phase 1: after ``setEnabled(true)``, ``isEnabled()`` returns ``true``
   * Phase 1: ``setEnabled(true)`` returns 0 (success)
   * Phase 2: after ``setEnabled(false)``, ``isEnabled()`` returns ``false``
   * Phase 2: ``setEnabled(false)`` returns 0 (success)
   * Phase 3: a subsequent ``isEnabled()`` (no intervening write) still returns ``false``
     — confirming no state corruption across the enabled → disabled transition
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

4.2 TC-004: S25_T4_CecRuntimePolicyChange
------------------------------------------

Scope
~~~~~

Validates that a runtime change to the CEC enable policy via
``setEnabled`` is immediately and consistently reflected by subsequent
``isEnabled`` reads within the same session, without requiring a reboot
or session restart.

This directly validates the EVOLUTION-53 / CR832 Story 9 requirement:
user-facing EPG changes to ``user_cec_enable`` must take effect at the
next standby/wake transition without a device reboot.  The test
exercises a full three-step toggle sequence (``true`` → ``false`` →
``true``) to confirm both directions of the runtime change are honoured
and that no one-shot latch or caching defect prevents repeated changes.

Test Use Cases
~~~~~~~~~~~~~~

* Obtain the ``HdmiCec`` singleton instance via ``HdmiCec.getInstance()``
* Save the original ``cec_enable`` value for later restoration
* Runtime enable: set ``true`` mid-session, verify immediately reads back ``true``
* Runtime disable (no reboot): set ``false``, verify immediately reads back ``false``
* Runtime re-enable: toggle back to ``true``, verify immediately reads back ``true``
* Confirm bidirectional toggle works without reboot or session restart
* Restore original ``cec_enable`` state on cleanup

Test Steps
~~~~~~~~~~

1. Call ``HdmiCec.getInstance()`` to obtain the ``HdmiCec`` instance
2. Call ``isEnabled()`` to read and store the original value
3. **(Step 1 — runtime enable)** Call ``setEnabled(true)``; verify return value is 0
4. Call ``isEnabled()`` and verify the returned value is ``true``
   (runtime enable immediately propagated)
5. **(Step 2 — runtime disable)** Call ``setEnabled(false)``; verify return value is 0
6. Call ``isEnabled()`` and verify the returned value is ``false``
   (runtime disable immediately propagated — no reboot required)
7. **(Step 3 — runtime re-enable)** Call ``setEnabled(true)``; verify return value is 0
8. Call ``isEnabled()`` and verify the returned value is ``true``
   (toggle back immediately propagated — bidirectional runtime change confirmed)
9. On cleanup (``unInit``), restore the original value via ``setEnabled(originalValue)``

Pass Criteria
~~~~~~~~~~~~~

.. note::
   * ``HdmiCec.getInstance()`` returns a non-null ``HdmiCec`` instance
   * Step 1: after ``setEnabled(true)``, ``isEnabled()`` returns ``true``
   * Step 1: ``setEnabled(true)`` returns 0 (success)
   * Step 2: after ``setEnabled(false)`` (no reboot), ``isEnabled()`` returns ``false``
   * Step 2: ``setEnabled(false)`` returns 0 (success)
   * Step 3: after ``setEnabled(true)`` again, ``isEnabled()`` returns ``true``
   * Step 3: second ``setEnabled(true)`` returns 0 (success)
   * All three runtime toggle steps pass in a single uninterrupted session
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
     (bidirectional runtime change not supported)
   * Any ``PersistentStoreException`` is thrown during set or get
