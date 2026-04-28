==================================================
Global Search History Test Cases
==================================================

.. contents:: Table of Contents
   :depth: 3
   :local:

1. Overview
===========

This document describes the Global Search History (GSA History) module test cases with structured
details for scope, use cases, steps, and criteria. The test suite validates the GlobalSearch History
API by retrieving the search history list from ``GlobalSearchManager`` and verifying that it is empty
on the first-time launch of the search screen.

2. Test Suite Details
======================

Suite Configuration
--------------------

+-----------------------------+-----------------------------------+----------------------------------------------------------------------+
| Parameter                   | Value                             | Description                                                          |
+=============================+===================================+======================================================================+
| Suite Title                 | GlobalSearchHistorySuite          | Name of the test suite                                               |
+-----------------------------+-----------------------------------+----------------------------------------------------------------------+
| Suite Number                | 24                                | Suite identifier                                                     |
+-----------------------------+-----------------------------------+----------------------------------------------------------------------+
| Test Components             | 2 Components                      | First-launch empty history and advanced history flow validation       |
+-----------------------------+-----------------------------------+----------------------------------------------------------------------+
| GSA Feature Flag            | FEATURE_GSA                       | Global Search API must be enabled in the build                       |
+-----------------------------+-----------------------------------+----------------------------------------------------------------------+
| Configuration File          | droid.cfg                         | Sections: SEARCH_HISTORY_DATA, GLOBAL_SEARCH_HISTORY_ADVANCED        |
+-----------------------------+-----------------------------------+----------------------------------------------------------------------+
| Config Parameters (T01)     | SEARCH_TIMEOUT, MAX_RESULTS       | Parameters used to configure the history retrieval test              |
+-----------------------------+-----------------------------------+----------------------------------------------------------------------+
| Config Parameters (T02)     | SEARCH_STRING_1..6,               | Parameters used for sequential history update, ordering,             |
|                             | SEARCH_STRING_DUPLICATE,          | deduplication and eviction checks                                    |
|                             | INVALID_SEARCH_STRING,            |                                                                      |
|                             | SEARCH_SOURCE, SEARCH_FIELD,      |                                                                      |
|                             | SEARCH_LANGUAGE, SEARCH_TIMEOUT,  |                                                                      |
|                             | SEARCH_MAX_RESULTS, MAX_HISTORY_ITEMS |                                                                  |
+-----------------------------+-----------------------------------+----------------------------------------------------------------------+
| GSA Context Wait            | 5 000 ms + up to 10 s retry       | Initial wait + 10-attempt context verification (1 s apart)           |
+-----------------------------+-----------------------------------+----------------------------------------------------------------------+
| Cleanup Stall Time          | CLEANUP_STALL_TIME = 500 ms       | Stall after TimerManager deregistration                              |
+-----------------------------+-----------------------------------+----------------------------------------------------------------------+

3. Test Cases Summary
======================

+-------------------------------------------------------+-------------------------------------+--------------------------------------------------------------+
| Test Case Name                                        | File Name                           | Description                                                  |
+=======================================================+=====================================+==============================================================+
| TC-001: S24_T01_BasicSearchHistoryTest                | S24_T01_BasicSearchHistoryTest.java | Verify search history is empty on first-time launch          |
+-------------------------------------------------------+-------------------------------------+--------------------------------------------------------------+
| TC-002: S24_T02_GlobalSearchHistoryTest               | S24_T02_GlobalSearchHistoryTest.java | Verify history update, ordering, cap and eviction behavior  |
+-------------------------------------------------------+-------------------------------------+--------------------------------------------------------------+

4. Detailed Test Cases
=======================

4.1 TC-001: S24_T01_BasicSearchHistoryTest
-------------------------------------------

Scope
^^^^^

Validate that the Global Search History is empty when the search screen is launched for the
first time. The test obtains a ``GlobalSearchManager`` instance, waits for the GSA context to
initialise (up to 5 s initial wait + 10 retry attempts at 1 s intervals), and then calls
``gsManager.getSearchHistory()`` in ``execute()``. The test passes if and only if the returned
``SearchHistoryList`` is non-null and its ``size()`` equals ``EMPTY_HISTORY_COUNT`` (0).

Test Use Cases
^^^^^^^^^^^^^^

* Read ``SEARCH_TIMEOUT`` and ``MAX_RESULTS`` from ``droid.cfg`` section ``SEARCH_HISTORY_DATA``
* Obtain ``GlobalSearchManager`` instance and wait 5 s for GSA context
* Verify GSA context readiness by calling ``gsManager.getSearchHistory()`` — retry up to 10 times
  (1 s apart) until a non-null list is returned
* In ``execute()``, retrieve ``SearchHistoryList`` synchronously via ``getSearchHistory()``
* Assert ``SearchHistoryList.size() == 0`` (PASS on first-time launch)
* Assert ``SearchHistoryList != null`` (FAIL if null — GSA context not ready)
* Assert history is not unexpectedly populated (FAIL if ``size() > 0``)
* Handle ``GlobalSearchException`` gracefully (FAIL with error code ``ERROR_HISTORY_RETRIEVAL``)

Test Steps
^^^^^^^^^^

**init():**

1. Open ``droid.cfg`` and read ``SEARCH_HISTORY_DATA`` section: ``SEARCH_TIMEOUT``, ``MAX_RESULTS``
2. Fail with ``return false`` if ``droid.cfg`` cannot be opened or parameters are missing
3. Obtain ``GlobalSearchManager`` instance via ``GlobalSearchManager.getInstance()``
4. Return ``false`` if ``GlobalSearchManager`` is null
5. Wait 5 000 ms (``stall(5000)``) for GSA context initialisation
6. Call ``verifyGSAContextInitialized()``:

   * Attempt ``gsManager.getSearchHistory()`` up to 10 times (1 s apart)
   * Return ``true`` on first non-null ``SearchHistoryList``
   * Return ``false`` if all 10 attempts fail

7. Return ``false`` from ``init()`` if context verification fails

**execute():**

8. Call ``gsManager.getSearchHistory()``
9. If ``SearchHistoryList`` is non-null and ``size() == 0``:

   * Log ``PASS`` with reason "Search history is empty as expected on first time launch"
   * Set ``testPassed = true``, ``historyVerified = true``
   * Call ``setResult(PASS)``

10. If ``SearchHistoryList`` is non-null but ``size() > 0``:

    * Log ``FAIL`` with count and up to 10 history items via
      ``GlobalSearchHistoryHelper.printSearchHistoryItem()``
    * Set ``testPassed = false``, ``historyVerified = true``
    * Call ``setResult(FAIL)``

11. If ``SearchHistoryList`` is null:

    * Log error with code ``ERROR_HISTORY_NULL``
    * Call ``GlobalSearchHistoryHelper.printSearchHistoryErrorStatus(ERROR_HISTORY_NULL)``
    * Call ``setResult(FAIL)``

12. On ``GlobalSearchException``:

    * Log error code and message
    * Call ``GlobalSearchHistoryHelper.printSearchHistoryErrorStatus(ERROR_HISTORY_RETRIEVAL)``
    * Call ``setResult(FAIL)``

**unInit():**

13. Deregister ``TimerManager`` listener via ``timerManager.deRegisterTimerListener(this)``
14. Null all object references (``gsManager``, ``droidConfig``)
15. Log cleanup summary (``historyVerified``, ``testPassed``, ``historyCount``, ``verificationReason``)

Pass Criteria
^^^^^^^^^^^^^

.. note::

   * ``droid.cfg`` ``SEARCH_HISTORY_DATA`` section read successfully
   * ``GlobalSearchManager`` obtained (non-null)
   * GSA context verified (at least one successful ``getSearchHistory()`` call returns non-null)
   * ``SearchHistoryList`` retrieved in ``execute()`` is non-null
   * ``SearchHistoryList.size() == 0`` (empty history on first-time launch)
   * ``testPassed == true`` and ``historyVerified == true``
   * Test result set to PASS

Fail Criteria
^^^^^^^^^^^^^

.. warning::

   * ``droid.cfg`` cannot be opened or ``SEARCH_HISTORY_DATA`` section is missing
   * ``GlobalSearchManager.getInstance()`` returns null
   * All 10 GSA context verification attempts fail (``getSearchHistory()`` always null)
   * ``SearchHistoryList`` returned from ``execute()`` is null (error code ``ERROR_HISTORY_NULL``)
   * ``SearchHistoryList.size() > 0`` (history not empty — unexpected on first launch;
     error code ``ERROR_HISTORY_NOT_EMPTY``)
   * ``GlobalSearchException`` during history retrieval (error code ``ERROR_HISTORY_RETRIEVAL``)
   * Any unexpected exception during ``init()`` or ``execute()``
   * Test result set to FAIL

Technical Details
^^^^^^^^^^^^^^^^^

**APIs Used:**

* ``GlobalSearchManager.getInstance()``
* ``GlobalSearchManager.getSearchHistory()`` → returns ``SearchHistoryList``
* ``SearchHistoryList.size()``
* ``SearchHistoryList.elementAt(int index)``
* ``TimerManager.deRegisterTimerListener(TimerListener)``

**Constants (GlobalSearchHistoryConstants):**

* ``CLEANUP_STALL_TIME`` = 500 ms — stall after TimerManager deregistration
* ``HISTORY_RETRIEVE_STALL_TIME`` = 100 ms — defined but reserved for future polling
* ``MAX_HISTORY_ITEMS`` = 50 — maximum history items to consider
* ``EMPTY_HISTORY_COUNT`` = 0 — expected count on first-time launch
* ``ERROR_HISTORY_NULL`` = 1001 — ``SearchHistoryList`` is null
* ``ERROR_HISTORY_RETRIEVAL`` = 1002 — failed to retrieve history (exception)
* ``ERROR_HISTORY_NOT_EMPTY`` = 1003 — history not empty on first launch

**Timeouts:**

* GSA initial wait: 5 000 ms (``stall(5000)`` in ``init()``)
* Context retry: up to 10 s total (10 attempts × 1 000 ms)
* History retrieval: synchronous (no additional timeout in ``execute()``)

Dependencies
^^^^^^^^^^^^

.. note::

   **Required Features:**

   * ``FEATURE_GSA`` — Global Search API must be enabled in build

   **droid.cfg Section:**

   * ``[SEARCH_HISTORY_DATA]`` with ``SEARCH_TIMEOUT``, ``MAX_RESULTS``

   **Required API Groups:**

   * ``GlobalSearchManager`` and ``SearchHistoryList`` from ``com.nds.epg.globalsearch``
   * ``TimerManager`` from ``com.nds.droid.app.helper``
   * ``DroidConfig`` from ``com.nds.epg.droid``

Known Limitations
^^^^^^^^^^^^^^^^^

.. note::

   * ``HISTORY_RETRIEVE_STALL_TIME`` (100 ms) is defined in constants but not used in the current
     implementation; reserved for future polling scenarios
   * The test assumes a first-time launch; if a previous search session populated history and the
     system was not factory-reset, the test will fail (``ERROR_HISTORY_NOT_EMPTY``)
   * No mechanism to skip the test if the device has not been factory-reset
* Only up to 10 history items are logged on failure (``Math.min(size(), 10)``); remaining items
  are counted but not printed

4.2 TC-002: S24_T02_GlobalSearchHistoryTest
--------------------------------------------

Scope
^^^^^

Validate advanced history lifecycle behavior across sequential searches: history growth,
max-cap enforcement, ordering (most-recent-first), and oldest-entry eviction when limit
is exceeded.

Test Use Cases
^^^^^^^^^^^^^^

* Read advanced history configuration from ``[GLOBAL_SEARCH_HISTORY_ADVANCED]`` in ``droid.cfg``
* Configure filter for title search and English language
* Use ``TimerManager`` delay before starting phase-driven searches
* Execute 6 sequential searches and save each recent query
* Verify history count after each phase: 1,2,3,4,5,5
* Verify final ordering: searchString6..searchString2
* Verify oldest entry (searchString1) eviction after phase 6

Pass Criteria
^^^^^^^^^^^^^

.. note::

   * All six search phases complete
   * History count matches expected value per phase
   * Final ordering is correct with most recent query at index 0
   * Oldest entry is evicted when history reaches max size
   * Test result is set to PASS

Fail Criteria
^^^^^^^^^^^^^

.. warning::

   * ``droid.cfg`` advanced section/keys missing or invalid
   * Provider/filter creation fails for any phase
   * Any phase history count mismatches expected value
   * Final ordering or eviction verification fails
   * Test result is set to FAIL

5. References
==============

Related Documentation
----------------------

* GlobalSearch Middleware Architecture Document
* GlobalSearch API Guide
* droid.cfg Configuration Reference

Code Files
----------

+------------------------------------------+--------------------------------------------------+--------------------------------------+
| File                                     | Location                                         | Purpose                              |
+==========================================+==================================================+======================================+
| S24_T01_BasicSearchHistoryTest.java      | com/nds/droid/app/testcases/GlobalSearchHistory/ | Search history first-launch test     |
+------------------------------------------+--------------------------------------------------+--------------------------------------+
| S24_T02_GlobalSearchHistoryTest.java     | com/nds/droid/app/testcases/GlobalSearchHistory/ | Advanced search history flow test    |
+------------------------------------------+--------------------------------------------------+--------------------------------------+
| GlobalSearchHistoryHelper.java           | com/nds/droid/app/testcases/GlobalSearchHistory/ | Shared helper utilities              |
+------------------------------------------+--------------------------------------------------+--------------------------------------+
| GlobalSearchHistoryConstants.java        | com/nds/droid/app/testcases/GlobalSearchHistory/ | Shared constants and error codes     |
+------------------------------------------+--------------------------------------------------+--------------------------------------+
| GlobalSearch.xml                         | bin/asset/config/TestRuns/                       | Test run configuration               |
+------------------------------------------+--------------------------------------------------+--------------------------------------+

Revision History
----------------

+---------+------------+-------------------+----------------------------------------------------------+
| Version | Date       | Author            | Description                                              |
+=========+============+===================+==========================================================+
| 1.0     | 2026-04-06 | amathapati-syn    | Initial version – S24_T01 Basic Search History test case |
+---------+------------+-------------------+----------------------------------------------------------+
| 1.1     | 2026-04-21 | copilot           | Added S24_T02 advanced history test case documentation   |
+---------+------------+-------------------+----------------------------------------------------------+
