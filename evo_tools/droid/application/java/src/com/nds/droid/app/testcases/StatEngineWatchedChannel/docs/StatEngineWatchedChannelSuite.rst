.. _statengine_watched_channel_suite:

====================================================
StatEngine Watched-Channel L3 Integration Test Suite
====================================================

.. note::
   **Current L3 Suite State**

   This document includes the original integration-path mapping plus the
   current L3 testcase expectations now implemented in the StatEngine
   watched-channel suite.

.. contents:: Table of Contents
   :depth: 3
   :local:

1. Overview
===========

This document describes the L3 integration test suite that validates
the complete end-to-end path from the public Java API
``MostViewedUserData.getChannels()`` down through JNI, AppEngine, and StatEngine
to the underlying database query.

The suite exercises focused smoke/contract scenarios against a live
device running the full middleware stack. It does **not** duplicate the detailed
guard, ranking, timestamp, and database corner-case coverage that already exists
in the StatEngine L2 test suite
(``evo_tools/L2Tests/tests/StatEngine/``).

Current executable L3 expectations:

* ``S26_T0_StatEngineChannelListIntegrationHarness``: Java API reachability.
* ``S26_T1_MostWatchedOrderingAndSizeLimit``: verify ``ACT_TS_HD_CLR_SERVICE`` is present in the requested most watched list.
* ``S26_T2_RecentWatchedOrderingAndSizeLimit``: verify ``ACT_TS_HD_CLR_SERVICE`` is present in the requested recent watched list.
* ``S26_T3_NoDataAndBackendErrorContract``: no-data and backend-error contract validation.

Shared precondition for T1 and T2:

1. Tune to ``SERVICE_NUMBER.ACT_TS_HD_CLR_SERVICE`` from ``droid.cfg``.
2. Wait 6 minutes.
3. Tune to ``SERVICE_NUMBER.ACT_TS_SD_CLR_SERVICE`` from ``droid.cfg``.

2. Call-Chain Analysis
======================

The following call chain has been verified from repository source files.

2.1 Java Public API
-------------------

**File:** ``engine/epgengine/Java/code/com/nds/core/MostViewedUserData.java``

.. code-block:: java

   public int[] getChannels(int type, int size) throws IllegalArgumentException

* Validates ``size > 0``; throws ``IllegalArgumentException`` otherwise.
* Validates ``type`` is ``CHANNEL_LIST_TYPE_MOST_WATCHED`` (0) or
  ``CHANNEL_LIST_TYPE_RECENT_WATCHED`` (1); throws ``IllegalArgumentException``
  for any other value.
* Caps ``size`` to ``MAX_MOST_WATCHED_CHANNELS`` (20) for type 0.
* Caps ``size`` to ``MAX_RECENT_WATCHED_CHANNELS`` (10) for type 1.
* Delegates to ``natGetChannelList(type, size)``.

Public constants (declared in ``MostViewedUserData.java``):

+-------------------------------------------+-------+
| Constant                                  | Value |
+===========================================+=======+
| ``CHANNEL_LIST_TYPE_MOST_WATCHED``        | 0     |
+-------------------------------------------+-------+
| ``CHANNEL_LIST_TYPE_RECENT_WATCHED``      | 1     |
+-------------------------------------------+-------+
| ``MAX_MOST_WATCHED_CHANNELS`` (private)   | 20    |
+-------------------------------------------+-------+
| ``MAX_RECENT_WATCHED_CHANNELS`` (private) | 10    |
+-------------------------------------------+-------+

2.2 JNI Bridge
--------------

**File:** ``engine/epgengine/Native/code/com/nds/core/mostvieweduserdata.c``

.. code-block:: c

   NATEXPORT jintArray NATCALL
   Java_com_nds_core_MostViewedUserData_natGetChannelList(
       NatEnv *env, jclass thisClass, jint jRequestType, jint jSize)

Key behaviour verified from source:

* Input validation is deliberately **not** repeated here; the Java layer
  validates and caps before calling JNI.
* Allocates a ``USHORT`` buffer of ``jSize`` elements via ``APIMalloc``.
* Calls ``ENGAPIStatisticsEngineGetChannelLcnList((SE_CHANNEL_LIST_TYPE)jRequestType,
  &channelCount, channelList)``.
* On ``status == OK`` **and** ``channelCount > 0``: converts the buffer to a
  Java ``int[]`` via ``JavaIntArrayFromCShortArray`` and returns it.
* On ``status != OK`` **or** ``channelCount == 0``: returns ``NULL`` (no crash,
  no invalid array).
* Frees the native buffer unconditionally in the ``cleanup`` label.

2.3 AppEngine API
-----------------

**Files:**
``engine/AppEngine/code/statengineinit.c``,
``engine/AppEngine/include/statengineinit.h``

.. code-block:: c

   STATUS ENGAPIStatisticsEngineGetChannelLcnList(
       SE_CHANNEL_LIST_TYPE  list_type,
       USHORT               *count,
       USHORT               *lcn_list)

``SE_CHANNEL_LIST_TYPE`` (declared in ``statengineinit.h``):

+--------------------------------------------+-------+
| Enum value                                 | Value |
+============================================+=======+
| ``SE_CHANNEL_LIST_TYPE_MOST_WATCHED``      | 0     |
+--------------------------------------------+-------+
| ``SE_CHANNEL_LIST_TYPE_RECENT_WATCHED``    | 1     |
+--------------------------------------------+-------+

Key behaviour verified from source:

* Validates non-NULL ``lcn_list`` and ``count``; returns ``ERROR`` if either
  is NULL.
* Validates ``*count > 0``; returns ``ERROR`` if zero.
* Calls ``PopulateSEListParamFromChannelType`` to map the AppEngine list type
  to a ``SE_LIST_PARAM`` structure and obtain ``capped_max``.
* Calls ``SEQUERYAPI_GetList(&se_list_param, 0, &num_items, (void *)lcn_list)``
  where start index is always 0.
* On ``SESTATUS_OK``: writes ``(USHORT)num_items`` back to ``*count`` and
  returns ``OK``.
* On any other ``SESTATUS``: logs and returns ``ERROR``.

2.4 StatEngine Query API
------------------------

**Files:**
``engine/StatEngine/code/seservices/src/sequery.c``,
``engine/StatEngine/inc/sequery.h``

.. code-block:: c

   SESTATUS SEQUERYAPI_GetList(
       SE_LIST_PARAM *param,
       SEUSHORT       start_index,
       SEUSHORT      *num_items,
       void          *output_list)

Internally delegates to ``SEDBM_GetList``.

2.5 StatEngine Database Module
------------------------------

**Files:**
``engine/StatEngine/code/seservices/src/sedbm.c``,
``engine/StatEngine/code/seservices/inc/sedbm.h``

.. code-block:: c

   SESTATUS SEDBM_GetList(
       SE_LIST_PARAM *param,
       SEUSHORT       start_index,
       SEUSHORT      *num_items,
       void          *output_list)

This is the lowest layer examined; it reads the StatEngine in-memory database
and writes LCN values (pseudo-channel numbers) directly into ``output_list``.

2.6 Complete Call Chain (Summary)
----------------------------------

.. code-block:: text

   Java: MostViewedUserData.getChannels(type, size)
     ├─ [validate size > 0, cap to max]
     └─ JNI: Java_com_nds_core_MostViewedUserData_natGetChannelList()
          ├─ APIMalloc(channelCount * sizeof(USHORT))
          └─ AppEngine: ENGAPIStatisticsEngineGetChannelLcnList()
               ├─ PopulateSEListParamFromChannelType()
               └─ StatEngine: SEQUERYAPI_GetList()
                    └─ SEDBM_GetList()
                         └─ [reads SE in-memory DB, writes LCNs]

3. Repository Mapping
=====================

3.1 L3 Test Directory
---------------------

Confirmed location for all L3 Java test suites:

.. code-block:: text

   evo_tools/droid/application/java/src/com/nds/droid/app/testcases/

The suite is located at:

.. code-block:: text

   evo_tools/droid/application/java/src/com/nds/droid/app/testcases/StatEngineWatchedChannel/

3.2 Existing Suite Naming Convention
-------------------------------------

Each suite directory contains:

* A ``<SuiteName>Suite.java`` base class extending
  ``com.nds.droid.framework.testapp.Suite``.
* Individual test files named ``S<suiteNum>_T<testNum>_<TestName>.java``
  extending ``com.nds.droid.framework.testapp.TestCase``.
* A ``docs/`` sub-directory with one RST file per test case and a
  ``<SuiteName>Suite.rst`` overview document.
* A ``docs/index.rst`` Sphinx entry point.

Suite numbers in the repository are not strictly sequential (for example,
HdmiCec uses **25** while StressTest uses **100**). Suite number **26** does not
appear to be in use and will be used for this new suite.

Examples of existing suites and their numbers:

+-----------------------------------+--------+
| Suite                             | Number |
+===================================+========+
| liveView                          | 1      |
+-----------------------------------+--------+
| ChannelZapping                    | 0      |
+-----------------------------------+--------+
| AspectRatio                       | 17     |
+-----------------------------------+--------+
| Audio                             | 20     |
+-----------------------------------+--------+
| Settings                          | 21     |
+-----------------------------------+--------+
| favouriteService                  | 15     |
+-----------------------------------+--------+
| StressTest / SignalLock           | 25     |
+-----------------------------------+--------+
| **StatEngineWatchedChannel (new)**| **26** |
+-----------------------------------+--------+

3.3 L3 Test Base Classes and Runner
-------------------------------------

**Base class for suite:** ``com.nds.droid.framework.testapp.Suite``

.. code-block:: text

   evo_tools/droid/framework/src/com/nds/droid/framework/testapp/Suite.java

Key abstract methods each suite must implement:

.. code-block:: java

   public abstract void init(TestCaseParam param);
   public abstract void unInit();

**Base class for individual test cases:** ``com.nds.droid.framework.testapp.TestCase``

Individual test classes extend ``TestCase`` and implement the test logic.

**Runner/test application:** ``com.nds.droid.app``
Entry points are ``TestApp.java`` and ``Android_TestApp.java`` under:

.. code-block:: text

   evo_tools/droid/application/java/

**Test invocation:** Tests are triggered through the L3 workflow jobs
(``L3_tataplay.yml``, ``L3_bein.yml``, ``L3_airtel.yml``) which deploy the
APK to the target device and run the test suite via the framework's test runner.

3.4 RST Documentation Location and Format
------------------------------------------

Confirmed pattern from existing suites:

.. code-block:: text

   evo_tools/droid/application/java/src/com/nds/droid/app/testcases/<Suite>/docs/
   ├── index.rst                  # Sphinx toctree entry point
   ├── <SuiteName>Suite.rst       # Suite overview (this file's pattern)
   └── S<N>_T<M>_<TestName>.rst   # Per-test-case documentation

This document (``StatEngineWatchedChannelSuite.rst``) follows the pattern
established by ``AspectRatioSuite.rst`` and ``favouriteServiceSuite.rst``.

3.5 L3 Suite Index Registration
---------------------------------

The master suite list is maintained in:

.. code-block:: text

   evo_tools/droid/application/java/src/com/nds/droid/app/testcases/
       L3_Suites_and_TestList/L3_Suites_and_TestList.html

A new suite is registered by:

1. Adding the suite directory and Java files (Commit 2).
2. Updating ``L3_Suites_and_TestList.html`` (or the corresponding RST source
   if one exists) to include the new suite title, number, and test list.
3. Ensuring the suite's ``docs/index.rst`` is reachable from the documentation
   build.

.. note::
   The suite documentation is maintained locally under the suite's own
   ``docs/`` directory and updated alongside testcase/config changes.

3.6 Relevant Workflows
-----------------------

+---------------------------------------------------+--------------------------------------+
| Workflow file                                     | Purpose                              |
+===================================================+======================================+
| ``.github/workflows/pull_request_workflow.yml``   | PR gating; detects L3 changes via    |
|                                                   | ``evo_tools/droid`` path filter and  |
|                                                   | sets ``run_mode=l3_only`` or         |
|                                                   | ``run_mode=full``.                   |
+---------------------------------------------------+--------------------------------------+
| ``.github/workflows/L3_tataplay.yml``             | Runs L3 suite on Tataplay device.    |
+---------------------------------------------------+--------------------------------------+
| ``.github/workflows/L3_bein.yml``                 | Runs L3 suite on beIN device.        |
+---------------------------------------------------+--------------------------------------+
| ``.github/workflows/L3_airtel.yml``               | Runs L3 suite on Airtel device.      |
+---------------------------------------------------+--------------------------------------+
| ``.github/workflows/L3_DailyRun.yml``             | Nightly L3 execution across all      |
|                                                   | platforms.                           |
+---------------------------------------------------+--------------------------------------+

**L3 change detection in ``pull_request_workflow.yml``:**

The workflow counts files matching the path pattern:

.. code-block:: text

   evo_tools/droid

Any change under ``evo_tools/droid/`` (including suite code, XML, and
documentation files) sets ``has_l3_changes=true`` and triggers the L3 jobs.
No workflow modification is required for the current suite updates.

3.7 Native Library / JNI Loading
---------------------------------

The JNI symbol ``Java_com_nds_core_MostViewedUserData_natGetChannelList`` is
defined in:

.. code-block:: text

   engine/epgengine/Native/code/com/nds/core/mostvieweduserdata.c

Required helper functions (must be linked into the native library):

+----------------------------------+--------------------------------------------------+
| Function                         | Purpose                                          |
+==================================+==================================================+
| ``APIMalloc``                    | Native heap allocation                           |
+----------------------------------+--------------------------------------------------+
| ``APIFree``                      | Native heap deallocation                         |
+----------------------------------+--------------------------------------------------+
| ``JavaIntArrayFromCShortArray``  | Converts ``USHORT[]`` to Java ``int[]``          |
+----------------------------------+--------------------------------------------------+
| ``ENGAPIStatisticsEngineGetChannelLcnList`` | AppEngine entry point              |
+----------------------------------+--------------------------------------------------+

The native library containing these symbols is loaded by the EPGEngine runtime
at application startup. The L3 tests exercise the path through the already-loaded
library rather than loading a separate test-only binary.

Additional required source components for the full integration path:

.. code-block:: text

   engine/AppEngine/code/statengineinit.c
   engine/StatEngine/code/seservices/src/sequery.c
   engine/StatEngine/code/seservices/src/sedbm.c

These are compiled into the production middleware build and are present on the
target device when L3 tests execute.

4. Current Test Suite Configuration
====================================

4.1 Suite Configuration Table
-------------------------------

+------------------------+-----------------------------+-----------------------------------------------------+
| Parameter              | Value                       | Description                                         |
+========================+=============================+=====================================================+
| Suite Title            | StatEngineWatchedChannel    | StatEngine watched-channel integration test suite   |
+------------------------+-----------------------------+-----------------------------------------------------+
| Suite Number           | 26                          | Next available suite number after suite 25          |
+------------------------+-----------------------------+-----------------------------------------------------+
| Active Test Components | 4                           | T0, T1, T2, and T3                                 |
+------------------------+-----------------------------+-----------------------------------------------------+
| Java API under test    | MostViewedUserData          | ``com.nds.core.MostViewedUserData#getChannels``     |
+------------------------+-----------------------------+-----------------------------------------------------+
| JNI function           | natGetChannelList           | ``mostvieweduserdata.c``                            |
+------------------------+-----------------------------+-----------------------------------------------------+
| AppEngine function     | ENGAPIStatisticsEngineGetChannelLcnList | ``statengineinit.c``                    |
+------------------------+-----------------------------+-----------------------------------------------------+
| StatEngine functions   | SEQUERYAPI_GetList /        | ``sequery.c`` / ``sedbm.c``                         |
|                        | SEDBM_GetList               |                                                     |
+------------------------+-----------------------------+-----------------------------------------------------+
| Channel data required  | Yes                         | T1/T2 require watched-channel history               |
+------------------------+-----------------------------+-----------------------------------------------------+
| User/profile setup     | Runtime dependent           | Active environment must expose watched-channel data |
+------------------------+-----------------------------+-----------------------------------------------------+
| Shared T1/T2 setup     | ACT_TS_HD_CLR_SERVICE ->   | Deterministic precondition from droid.cfg values    |
|                        | wait 6m ->                 |                                                     |
|                        | ACT_TS_SD_CLR_SERVICE      |                                                     |
+------------------------+-----------------------------+-----------------------------------------------------+

4.2 Shared Runtime Parameters
-----------------------------

Suite-level parameters from ``StatEngineWatchedChannelSuite.xml``:

* ``TUNE_SETTLE_MS = 1000``
* ``WAIT_BETWEEN_TUNES_MINUTES = 6``

Primary/secondary seed channels are resolved from ``droid.cfg``:

* ``SERVICE_NUMBER.ACT_TS_HD_CLR_SERVICE`` -> primary seed channel
* ``SERVICE_NUMBER.ACT_TS_SD_CLR_SERVICE`` -> secondary seed channel

Testcase-level parameters currently in use:

* T0:
  * ``REQUEST_SIZE = 3``
  * ``UNSUPPORTED_TYPE = 9999``
* T1:
  * ``REQUEST_SIZE = 20``
* T2:
  * ``REQUEST_SIZE = 10``
* T3:
  * ``REQUEST_SIZE = 5``
  * ``STABILITY_LOOPS = 20``
  * ``REQUIRE_NULL_OR_EMPTY = false``

4.3 Shared T1/T2 Precondition Handling
--------------------------------------

The helper ``StatEngineWatchedChannelSetup`` implements a short deterministic
precondition sequence shared by T1 and T2:

1. Tune to ``ACT_TS_HD_CLR_SERVICE`` from ``droid.cfg``.
2. Wait 6 minutes.
3. Tune to ``ACT_TS_SD_CLR_SERVICE`` from ``droid.cfg``.

This reduced the previous long seeding flow and makes the suite faster and
easier to reason about on live devices.

5. Current Test Cases Summary
=============================

+---------------------------------------------------------------+--------------------------------------------------------------+--------------------------------------------------------------+
| Test Case Name                                                | File Name                                                    | Current Handling                                             |
+===============================================================+==============================================================+==============================================================+
| T0: S26_T0_StatEngineChannelListIntegrationHarness            | S26_T0_StatEngineChannelListIntegrationHarness.java          | Valid API reachability, invalid-size, invalid-type, guard    |
+---------------------------------------------------------------+--------------------------------------------------------------+--------------------------------------------------------------+
| T1: S26_T1_MostWatchedOrderingAndSizeLimit                    | S26_T1_MostWatchedOrderingAndSizeLimit.java                  | Verify ACT_TS_HD_CLR_SERVICE is present in most watched list |
+---------------------------------------------------------------+--------------------------------------------------------------+--------------------------------------------------------------+
| T2: S26_T2_RecentWatchedOrderingAndSizeLimit                  | S26_T2_RecentWatchedOrderingAndSizeLimit.java                | Verify ACT_TS_HD_CLR_SERVICE is present in recent watched list |
+---------------------------------------------------------------+--------------------------------------------------------------+--------------------------------------------------------------+
| T3: S26_T3_NoDataAndBackendErrorContract                      | S26_T3_NoDataAndBackendErrorContract.java                    | Validate null/empty-safe contract and repeated-call stability|
+---------------------------------------------------------------+--------------------------------------------------------------+--------------------------------------------------------------+

6. Detailed Current Test Handling
=================================

6.1 T0: Java API Reachability and Boundary Checks
-------------------------------------------------

Scope
~~~~~

T0 validates the Java API entry point for both supported list types and checks
that invalid request sizes and unsupported type values are rejected cleanly.

Test Use Cases
~~~~~~~~~~~~~~

* Valid request to ``CHANNEL_LIST_TYPE_MOST_WATCHED``.
* Valid request to ``CHANNEL_LIST_TYPE_RECENT_WATCHED``.
* Invalid-size checks for ``size = 0`` and ``size = -1`` for both types.
* Unsupported-type check using configured ``UNSUPPORTED_TYPE``.
* Post-invalid boundary guard to confirm valid API path still works.

Test Steps
~~~~~~~~~~

1. Call ``getChannels(MOST_WATCHED, REQUEST_SIZE)``.
2. Call ``getChannels(RECENT_WATCHED, REQUEST_SIZE)``.
3. Verify both valid requests complete without unexpected exception.
4. Verify invalid-size requests throw ``IllegalArgumentException``:
   * ``type=0, size=0``
   * ``type=0, size=-1``
   * ``type=1, size=0``
   * ``type=1, size=-1``
5. Verify unsupported type throws ``IllegalArgumentException``.
6. Re-run a valid most-watched request after invalid calls and verify the valid
   path is still intact.

Pass Criteria
~~~~~~~~~~~~~

.. note::
   * Valid requests complete without unexpected exception.
   * Invalid-size requests throw ``IllegalArgumentException``.
   * Unsupported type throws ``IllegalArgumentException``.
   * Valid request path remains callable after invalid input checks.

Fail Criteria
~~~~~~~~~~~~~

.. warning::
   * Any invalid-size request does not throw the expected exception.
   * Unsupported type does not throw the expected exception.
   * A valid request throws unexpected exception.

6.2 T1: Most Watched Presence Check
-----------------------------------

Scope
~~~~~

T1 uses the shared precondition flow and verifies that the configured
``ACT_TS_HD_CLR_SERVICE`` is present in
the requested most watched result list.

The platform may retain channels ranked by previous history or other feature
test executions. Exact ordering is therefore not deterministic. T1 verifies
only that the channel tuned by this test is stored in the most viewed data.
Clearing NVRAM would affect expected data used by other test cases, so NVRAM
cleanup is intended for manual testing only.

Test Use Cases
~~~~~~~~~~~~~~

* Execute shared setup: ``ACT_TS_HD_CLR_SERVICE -> wait 6 minutes -> ACT_TS_SD_CLR_SERVICE``.
* Call ``getChannels(CHANNEL_LIST_TYPE_MOST_WATCHED, REQUEST_SIZE)``.
* Verify that the configured primary seed channel appears somewhere in the returned list.

Test Steps
~~~~~~~~~~

1. Run the suite precondition flow from ``StatEngineWatchedChannelSetup``.
2. Request most watched list using configured request size.
3. Fail if result is null or empty.
4. Pass only if the configured primary seed channel is present in the list.

Pass Criteria
~~~~~~~~~~~~~

.. note::
   * Shared precondition completes successfully.
   * Most watched list is non-null and non-empty.
   * The configured primary seed channel is present in the returned list.

Fail Criteria
~~~~~~~~~~~~~

.. warning::
   * Precondition tune flow fails.
   * Result is null or empty.
   * The configured primary seed channel is missing from the list.

6.3 T2: Recent Watched Presence Check
-------------------------------------

Scope
~~~~~

T2 uses the same shared precondition flow and verifies that the configured
``ACT_TS_HD_CLR_SERVICE`` is present in the requested recent watched list.

The platform may retain a different timeline from previous runs and
streamed-input test executions. Exact recent-watched ordering is not
deterministic. T2 verifies only that the channel tuned by this test is stored
in the recent watched data. Clearing NVRAM would affect expected data used by
other test cases, so NVRAM cleanup is intended for manual testing only.

Test Use Cases
~~~~~~~~~~~~~~

* Execute shared setup: ``ACT_TS_HD_CLR_SERVICE -> wait 6 minutes -> ACT_TS_SD_CLR_SERVICE``.
* Call ``getChannels(CHANNEL_LIST_TYPE_RECENT_WATCHED, REQUEST_SIZE)``.
* Verify the configured primary seed channel appears somewhere in the returned list.

Test Steps
~~~~~~~~~~

1. Run the suite precondition flow from ``StatEngineWatchedChannelSetup``.
2. Request recent watched list using configured request size.
3. Fail if result is null or empty.
4. Fail if the configured primary seed channel is missing from the returned list.

Pass Criteria
~~~~~~~~~~~~~

.. note::
   * Shared precondition completes successfully.
   * Recent watched list is non-null and non-empty.
   * The configured primary seed channel is present in the returned list.

Fail Criteria
~~~~~~~~~~~~~

.. warning::
   * Precondition tune flow fails.
   * Result is null or empty.
   * The configured primary seed channel is missing from the list.

6.4 T3: No-Data and Backend-Error Contract
------------------------------------------

Scope
~~~~~

T3 validates source-backed safe behavior for no-data or backend-error-like
responses and adds repeated-call stability checks.

``REQUIRE_NULL_OR_EMPTY`` is intentionally set to ``false`` for automated
runs. The platform may retain data in NVRAM from earlier tests, and clearing
that data could affect expected results for other feature tests. In the
default mode, T3 accepts persisted ``null`` or non-empty data and validates
that non-empty responses are bounded and contain valid channel values. Set
``REQUIRE_NULL_OR_EMPTY=true`` only during manual no-data validation.

Test Use Cases
~~~~~~~~~~~~~~

* Call both list types with configured request size.
* Accept ``null`` return as allowed contract.
* Accept empty lists in both modes; ``REQUIRE_NULL_OR_EMPTY=true`` additionally
   requires the result to be null or empty.
* Repeat calls in a loop to catch stability regressions.

Test Steps
~~~~~~~~~~

1. Call both watched-channel list types with configured request size.
2. If ``REQUIRE_NULL_OR_EMPTY=true``, enforce null-or-empty behavior.
3. Otherwise accept ``null`` as allowed contract and validate non-null arrays
   for positive entries and bounded length.
4. Repeat the same checks for ``STABILITY_LOOPS`` iterations.

Pass Criteria
~~~~~~~~~~~~~

.. note::
   * No unexpected exception is thrown.
   * ``null`` return is accepted when backend/no-data path is encountered.
   * Non-null arrays do not exceed request size and do not contain non-positive elements.
   * Stability loop completes successfully.

Fail Criteria
~~~~~~~~~~~~~

.. warning::
   * Any unexpected exception is thrown.
   * Non-null result violates basic contract validation.
   * Stability loop detects inconsistent or crashing behavior.

7. Dependencies
===============

7.1 Build/Compilation Dependencies
------------------------------------

+------------------------------------------------------+------------------------------------------+
| Component                                            | Role in test path                        |
+======================================================+==========================================+
| ``engine/epgengine/Java/code/com/nds/core/           | Public Java API under test               |
| MostViewedUserData.java``                            |                                          |
+------------------------------------------------------+------------------------------------------+
| ``engine/epgengine/Native/code/com/nds/core/         | JNI bridge; natGetChannelList            |
| mostvieweduserdata.c``                               |                                          |
+------------------------------------------------------+------------------------------------------+
| ``engine/AppEngine/code/statengineinit.c``           | ENGAPIStatisticsEngineGetChannelLcnList  |
+------------------------------------------------------+------------------------------------------+
| ``engine/AppEngine/include/statengineinit.h``        | SE_CHANNEL_LIST_TYPE typedef             |
+------------------------------------------------------+------------------------------------------+
| ``engine/StatEngine/code/seservices/src/sequery.c``  | SEQUERYAPI_GetList                       |
+------------------------------------------------------+------------------------------------------+
| ``engine/StatEngine/code/seservices/src/sedbm.c``    | SEDBM_GetList                            |
+------------------------------------------------------+------------------------------------------+

7.2 Runtime / Device Dependencies
-----------------------------------

* Full middleware stack deployed on target device (Tataplay).
* StatEngine initialised by the running middleware stack.
* For T1/T2, channels ACT_TS_HD_CLR_SERVICE and ACT_TS_SD_CLR_SERVICE must be valid tuneable services on the target.
* Runtime watched-channel data path must be available through ``MostViewedUserData``.

7.3 Test Framework Dependencies
---------------------------------

* ``com.nds.droid.framework.testapp.Suite`` (base class for suite).
* ``com.nds.droid.framework.testapp.TestCase`` (base class for each test).
* ``com.nds.droid.framework.testapp.TestCaseParam`` (parameter passing).
* ``com.nds.droid.framework.util.TestLog`` (logging).
* ``com.nds.droid.app.helper.ServiceSelector`` (used by shared T1/T2 precondition tuning).

8. Assumptions
==============

1. The L3 test framework provides a working ``ServiceSelector`` capable of
   tuning the configured LCNs.
2. The StatEngine in the L3 device environment is initialised by the middleware
   stack before the test runner executes suite 26.
3. The two-step tune flow using ``ACT_TS_HD_CLR_SERVICE`` and
   ``ACT_TS_SD_CLR_SERVICE`` from ``droid.cfg`` is sufficient for the current
   T1/T2 watched-channel expectations.
4. The native library containing ``natGetChannelList`` is loaded by the
   EPGEngine runtime at application startup; no explicit ``System.loadLibrary``
   call is required from the test suite.
5. Suite number 26 remains valid for this suite in the current repository.

9. Current Notes
================

* The suite document is maintained against implemented behavior rather than
   original commit-plan staging.

10. Validation Checklist for Current Suite State
===============================================

.. note::
   Items confirmed for the current suite state:

* [x] Call chain traced and documented from repository source files (sections
  2.1–2.6).
* [x] L3 Java test directory confirmed:
  ``evo_tools/droid/application/java/src/com/nds/droid/app/testcases/``.
* [x] L3 base class ``Suite.java`` and ``TestCase`` pattern confirmed.
* [x] Naming convention ``S<N>_T<M>_<TestName>.java`` confirmed from existing
  suites.
* [x] RST documentation location ``<Suite>/docs/<SuiteName>Suite.rst`` confirmed.
* [x] Suite index ``L3_Suites_and_TestList/L3_Suites_and_TestList.html``
  identified.
* [x] Relevant workflows identified:
  ``pull_request_workflow.yml``, ``L3_tataplay.yml``, ``L3_bein.yml``,
  ``L3_airtel.yml``.
* [x] L3 change detection path confirmed: files under ``evo_tools/droid/``
  trigger ``has_l3_changes=true``.
* [x] JNI symbol and source file confirmed:
  ``Java_com_nds_core_MostViewedUserData_natGetChannelList`` in
  ``mostvieweduserdata.c``.
* [x] T0 currently validates valid API reachability, invalid-size handling,
   unsupported-type handling, and post-invalid boundary guard.
* [x] T1 currently validates presence of ``ACT_TS_HD_CLR_SERVICE`` in most watched list.
* [x] T2 currently validates presence of ``ACT_TS_HD_CLR_SERVICE`` in recent watched list.
* [x] T3 currently validates no-data/backend-safe contract and repeated-call stability.
* [x] Shared T1/T2 setup is documented using ``ACT_TS_HD_CLR_SERVICE`` and
   ``ACT_TS_SD_CLR_SERVICE`` from ``droid.cfg``.
