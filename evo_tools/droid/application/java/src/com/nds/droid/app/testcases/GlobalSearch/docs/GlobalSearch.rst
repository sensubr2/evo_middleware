=============================================
Global Search Test Cases
=============================================

.. contents:: Table of Contents
   :depth: 3
   :local:

1. Overview
===========

This document describes the Global Search (GSA) module test cases with structured details for scope, use cases, steps, and criteria. The test suite validates the GlobalSearch API by configuring search filters, starting searches, and validating results.

2. Test Suite Details
======================

Suite Configuration
--------------------

+----------------------------+-----------------------------------+----------------------------------------------------------------------+
| Parameter                  | Value                             | Description                                                          |
+============================+===================================+======================================================================+
| Suite Title                | GlobalSearchSuite                 |                                                                      |
+----------------------------+-----------------------------------+----------------------------------------------------------------------+
| Suite Number               | 23                                |                                                                      |
+----------------------------+-----------------------------------+----------------------------------------------------------------------+
| Test Components            | 5                                 | Basic, broadcast source, recorded content, synopsis and channel-name |
|                            |                                   | search scenarios                                                     |
+----------------------------+-----------------------------------+----------------------------------------------------------------------+
| GSA Feature Flag           | FEATURE_GSA                       | Global Search API must be enabled                                    |
+----------------------------+-----------------------------------+----------------------------------------------------------------------+
| Configuration File         | droid.cfg                         | Sections: GLOBAL_SEARCH_BASIC, GLOBAL_SEARCH_BROADCAST,             |
|                            |                                   | GLOBAL_SEARCH_RECORDED_CONTENTS                                      |
+----------------------------+-----------------------------------+----------------------------------------------------------------------+
| Config Parameters          | SEARCH_STRING, SEARCH_SOURCE,     | Per-section parameters used to configure the GlobalSearchFilter      |
|                            | SEARCH_TIMEOUT, MAX_RESULTS,      |                                                                      |
|                            | SEARCH_TYPE, PAGE_SIZE            |                                                                      |
+----------------------------+-----------------------------------+----------------------------------------------------------------------+
| Start Delay (T01)          | 2 minutes (SEARCH_START_DELAY)    | TimerManager delay before starting search in TC-001                  |
+----------------------------+-----------------------------------+----------------------------------------------------------------------+
| Retrieval Buffer (T02)     | 10 000 ms                         | SEARCH_RETRIEVAL_BUFFER_STALL_TIME constant used in TC-002           |
+----------------------------+-----------------------------------+----------------------------------------------------------------------+
| Config Parameters (T03)    | SEARCH_STRING, SEARCH_TIMEOUT,    | Parameters from GLOBAL_SEARCH_RECORDED_CONTENTS section              |
|                            | MAX_RESULTS, PAGE_SIZE            |                                                                      |
+----------------------------+-----------------------------------+----------------------------------------------------------------------+
| Config Parameters (T04/T05)| SEARCH_STRING, SEARCH_SOURCE,     | Parameters from GLOBAL_SEARCH_BROADCAST_SYNOPSIS and                 |
|                            | SEARCH_TIMEOUT, SEARCH_MAX_RESULTS,| GLOBAL_SEARCH_BROADCAST_CHANNEL_NAME sections                        |
|                            | SEARCH_PAGE_SIZE                  |                                                                      |
+----------------------------+-----------------------------------+----------------------------------------------------------------------+

3. Test Cases Summary
=====================

+-------------------------------------------------------------------+-----------------------------------+-----------------------------------------------------------+
| Test Case Name                                                    | File Name                         | Description                                               |
+===================================================================+===================================+===========================================================+
| TC-001: S23_T01_BasicSearchTest                                   | S23_T01_BasicSearchTest.java      | Basic Global Search with delayed start via TimerManager.  |
+-------------------------------------------------------------------+-----------------------------------+-----------------------------------------------------------+
| TC-002: S23_T02_BroadcastSourceTest                               | S23_T02_BroadcastSourceTest.java  | Broadcast-source-only search with page retrieval and      |
|                                                                   |                                   | source validation.                                        |
+-------------------------------------------------------------------+-----------------------------------+-----------------------------------------------------------+
| TC-003: S23_T03_SearchRecordedContents                            | S23_T03_SearchRecordedContents.java | Recorded planner search — validates results contain     |
|                                                                   |                                   | events with Recorded, Failed, or Partially Recorded status|
+-------------------------------------------------------------------+-----------------------------------+-----------------------------------------------------------+
| TC-004: S23_T04_BroadcastSourceSynopsisTest                       | S23_T04_BroadcastSourceSynopsisTest.java | Broadcast source search using synopsis field with     |
|                                                                   |                                   | result source validation.                                |
+-------------------------------------------------------------------+-----------------------------------+-----------------------------------------------------------+
| TC-005: S23_T05_BroadcastSourceChannelNameTest                    | S23_T05_BroadcastSourceChannelNameTest.java | Broadcast source search using channel-name query with |
|                                                                   |                                   | delayed start and source validation.                     |
+-------------------------------------------------------------------+-----------------------------------+-----------------------------------------------------------+

4. Detailed Test Cases
======================

4.1 TC-001: S23_T01_BasicSearchTest
-------------------------------------

Scope
~~~~~

Validate the basic Global Search functionality by configuring a ``GlobalSearchFilter`` with valid parameters and starting a search after a 2-minute delay via ``TimerManager``. The test verifies that a ``SearchStatus.COMPLETED`` notification is received from the ``GlobalSearchListener``.

Test Use Cases
~~~~~~~~~~~~~~

* Read search configuration from ``droid.cfg`` (GLOBAL_SEARCH_BASIC section)
* Validate search string is not null or empty
* Obtain ``GlobalSearchManager`` instance and verify GSA context readiness
* Configure ``GlobalSearchFilter`` with source, language, max results, time limit, content type (``ContentType.ALL``), and search string
* Delay search start by 2 minutes using ``TimerManager``
* Start search via ``GlobalSearchProvider.startSearch()`` on timer callback
* Receive ``SearchStatus.COMPLETED`` notification
* Fail fast on all critical error paths (null provider, null filter, exception)

Test Steps
~~~~~~~~~~

1. Open ``droid.cfg`` and read ``GLOBAL_SEARCH_BASIC`` section parameters: ``SEARCH_STRING``, ``SEARCH_SOURCE``, ``SEARCH_TIMEOUT``, ``MAX_RESULTS``, ``SEARCH_TYPE``
2. Validate ``SEARCH_STRING`` is not null or empty; fail immediately if invalid
3. Obtain ``GlobalSearchManager`` instance
4. Wait 5 seconds for GSA context initialization
5. Verify GSA context readiness by attempting to create a ``GlobalSearchFilter``; return ``false`` from ``init()`` if context is not ready
6. Obtain a ``GlobalSearchFilter`` via ``GlobalSearchFilter.getGlobalSearchFilter()``; set ``FAIL`` and return if null
7. Set search language to English (``SEARCH_LANGUAGE_EN``)
8. Set search field to ``ALL_STRING_FIELDS``
9. Set source from config (``SEARCH_SOURCE`` value)
10. Set max results from config (``MAX_RESULTS`` value)
11. Set time limit from config (``SEARCH_TIMEOUT`` value)
12. Set content type to ``ContentType.ALL``
13. Set search string from config; set ``FAIL`` and return on ``IllegalArgumentException``
14. Create ``SortCriteria`` with ascending order (``SEARCH_SORT_ORDER_ASCENDING``) and title sort type (``SEARCH_SORT_TYPE_TITLE``)
15. Obtain ``GlobalSearchProvider`` via ``GlobalSearchManager.getGlobalSearchProvider()``; set ``FAIL`` and return if null
16. Register as ``TimerListener`` with ``TimerManager``; set timer delay to ``SEARCH_START_DELAY`` (2 minutes)
17. Block in ``execute()`` until stall is released by a callback or timeout expires
18. **On TimerManager callback** ``waitTimeComplete()``:

    * Verify ``GlobalSearchProvider`` is still non-null; set ``FAIL`` and return if null
    * Call ``GlobalSearchProvider.startSearch(gsFilter, sortCriteria, this)``
    * On ``GlobalSearchException``: set ``FAIL`` and release stall

19. **On** ``onGlobalSearchStart()`` **callback:**

    * If status == ``SearchStatus.COMPLETED``: set ``PASS`` and release stall (``stall(0)``)
    * If status == ``SearchStatus.ERROR``: set ``FAIL`` and release stall

20. **On** ``onGlobalSearchError()`` **callback:** set ``FAIL`` and release stall
21. ``uninit()``: deregister ``TimerListener``, call ``GlobalSearchProvider.dispose()``, release all references

Pass Criteria
~~~~~~~~~~~~~

.. note::
   * ``droid.cfg`` GLOBAL_SEARCH_BASIC section read successfully
   * ``SEARCH_STRING`` is not null or empty
   * ``GlobalSearchManager`` obtained successfully
   * GSA context verified (``GlobalSearchFilter`` created in ``init()``)
   * ``GlobalSearchFilter`` created and all parameters set without exception
   * ``GlobalSearchProvider`` obtained (non-null)
   * TimerManager callback fires after 2-minute delay
   * ``startSearch()`` completes without ``GlobalSearchException``
   * ``onGlobalSearchStart()`` received with ``SearchStatus.COMPLETED``
   * Test result set to PASS

Fail Criteria
~~~~~~~~~~~~~

.. warning::
   * ``SEARCH_STRING`` is null or empty
   * ``GlobalSearchFilter`` creation returns null
   * ``setSearchString()`` throws ``IllegalArgumentException``
   * ``GlobalSearchProvider`` is null
   * ``startSearch()`` throws ``GlobalSearchException``
   * ``onGlobalSearchStart()`` received with ``SearchStatus.ERROR``
   * ``onGlobalSearchError()`` callback received
   * Timeout expires without a PASS/FAIL result being set
   * Test result set to FAIL

Technical Details
~~~~~~~~~~~~~~~~~

**APIs Used:**

* ``GlobalSearchManager.getInstance()``
* ``GlobalSearchFilter.getGlobalSearchFilter()``
* ``GlobalSearchFilter.setSearchLanguage()``
* ``GlobalSearchFilter.setSearchField()``
* ``GlobalSearchFilter.setSource()``
* ``GlobalSearchFilter.setMaxResults()``
* ``GlobalSearchFilter.setTimeLimit()``
* ``GlobalSearchFilter.setContentType()``
* ``GlobalSearchFilter.setSearchString()``
* ``GlobalSearchManager.getGlobalSearchProvider()``
* ``GlobalSearchProvider.startSearch(filter, sortCriteria, listener)``
* ``GlobalSearchProvider.dispose()``
* ``TimerManager.setWaitTime()``
* ``TimerManager.registerTimerListener()``
* ``TimerManager.unRegisterTimerListener()``

**Constants (GlobalSearchConstants):**

* ``SEARCH_START_DELAY`` = 2 * 60 * 1000 ms
* ``SEARCH_LANGUAGE_EN`` – English language code
* ``SEARCH_SOURCE_ALL`` / ``SEARCH_SOURCE_BROADCAST`` – source type constants
* ``SEARCH_SORT_ORDER_ASCENDING`` – ascending sort order
* ``SEARCH_SORT_TYPE_TITLE`` – title-based sort
* ``SEARCH_CLEANUP_STALL_TIME`` – stall duration for dispose

**Timeouts:**

* GSA context wait: 5 000 ms (in ``init()``)
* Search execution timeout: from ``SEARCH_TIMEOUT`` config parameter
* Overall test stall: configurable via ``SEARCH_TIMEOUT`` + framework overhead

Dependencies
~~~~~~~~~~~~

**Required Features:**

* ``FEATURE_GSA`` – Global Search API must be enabled in build

**droid.cfg Section:**

* ``[GLOBAL_SEARCH_BASIC]`` with ``SEARCH_STRING``, ``SEARCH_SOURCE``, ``SEARCH_TIMEOUT``, ``MAX_RESULTS``, ``SEARCH_TYPE``

**Required APIs:**

* GlobalSearch Manager and Provider APIs
* GlobalSearch Filter API
* TimerManager API
* GlobalSearchListener callbacks

Known Limitations
~~~~~~~~~~~~~~~~~

* Only ``SearchStatus.COMPLETED`` is treated as PASS; partial results (``IN_PROGRESS``) are not validated
* No page retrieval is performed; only the completion status is checked
* A single sort criterion (title, ascending) is always used regardless of config

4.2 TC-002: S23_T02_BroadcastSourceTest
-----------------------------------------

Scope
~~~~~

Validate that Global Search returns results exclusively from the BROADCAST source. The test configures a ``GlobalSearchFilter`` restricted to ``BROADCAST``, starts a search immediately (no timer delay), retrieves the first page of results, and validates that every ``SearchResultItem`` in the page originates from the BROADCAST source.

Test Use Cases
~~~~~~~~~~~~~~

* Read search configuration from ``droid.cfg`` (GLOBAL_SEARCH_BROADCAST section)
* Configure ``GlobalSearchFilter`` with BROADCAST source restriction
* Start search immediately via ``GlobalSearchProvider.startSearch()``
* Retrieve first page of results when ``IN_PROGRESS`` or ``COMPLETED``
* Validate that every result's source type matches BROADCAST
* Treat "no results" as a test failure (BROADCAST search must find content)
* Fail fast on null ``SearchResultItem`` during validation

Test Steps
~~~~~~~~~~

1. Open ``droid.cfg`` and read ``GLOBAL_SEARCH_BROADCAST`` section: ``SEARCH_STRING``, ``SEARCH_SOURCE``, ``SEARCH_TIMEOUT``, ``MAX_RESULTS``, ``PAGE_SIZE``
2. Validate ``SEARCH_STRING`` is not null or empty
3. Obtain ``GlobalSearchManager`` instance; wait 2 seconds for GSA context
4. Obtain ``GlobalSearchFilter`` via ``GlobalSearchFilter.getGlobalSearchFilter()``; return ``false`` from ``init()`` if null
5. Set max results from config
6. Set search field to ``ALL_STRING_FIELDS``
7. Set language to English (``SEARCH_LANGUAGE_EN``)
8. Set source to BROADCAST (``SEARCH_SOURCE_BROADCAST``)
9. Set time limit from config
10. Set search string from config
11. Create ``SortCriteria`` with ascending order (``SEARCH_SORT_ORDER_ASCENDING``) and title sort type (``SEARCH_SORT_TYPE_TITLE``)
12. Obtain ``GlobalSearchProvider``; return ``false`` if null
13. Call ``GlobalSearchProvider.startSearch(gsFilter, sortCriteria, this)``; return ``false`` on ``GlobalSearchException``
14. Block for ``SEARCH_TIMEOUT + SEARCH_RETRIEVAL_BUFFER_STALL_TIME`` (10 000 ms) to allow search and retrieval
15. **On** ``onGlobalSearchStart()`` **with** ``IN_PROGRESS`` **or** ``COMPLETED``:

    * Call ``retrieveFirstPage()`` if not already initiated
    * In ``retrieveFirstPage()``: call ``GlobalSearchProvider.getResultCount()``
    * If result count > 0: create ``RetrievalConfig`` with ``RetrievalDirection.FIRST_PAGE`` and configured page size, then call ``GlobalSearchProvider.retrievePage()``
    * If result count == 0 and status is ``IN_PROGRESS``: wait for further callbacks (do not set FAIL yet)

16. **On** ``onGlobalSearchRetrieval()`` **callback:**

    * Call ``GlobalSearchProvider.getSearchResultList()``
    * If list is null or empty: set ``testPassed = false``, set ``resultsValidated = true``
    * Otherwise iterate over each ``SearchResultItem``:

      - If item is null: set ``testPassed = false``, break
      - Call ``resultItem.getContent().getSource()`` and validate via ``GlobalSearchHelper.isSourceAndResultSame(SEARCH_SOURCE_BROADCAST, resultSource)``
      - If source mismatch: set ``testPassed = false``, break
      - If all items pass: set ``testPassed = true``

    * Set ``resultsValidated = true``

17. **On** ``onGlobalSearchError()`` **callback:** log error status; ``resultsValidated`` remains ``false``
18. ``execute()``: after stall expires, set result to PASS if ``resultsValidated == true && testPassed == true``, else FAIL
19. ``uninit()``: call ``GlobalSearchProvider.dispose()`` with ``SEARCH_CLEANUP_STALL_TIME``, release all references

Pass Criteria
~~~~~~~~~~~~~

.. note::
   * ``droid.cfg`` GLOBAL_SEARCH_BROADCAST section read successfully
   * ``SEARCH_STRING`` is not null or empty
   * ``GlobalSearchFilter`` created and all parameters set without exception
   * ``GlobalSearchProvider`` obtained (non-null)
   * ``startSearch()`` completes without ``GlobalSearchException``
   * ``onGlobalSearchStart()`` received with ``IN_PROGRESS`` or ``COMPLETED``
   * Page retrieval initiated and ``onGlobalSearchRetrieval()`` received
   * Result list is non-empty
   * All ``SearchResultItem`` objects are non-null
   * All result source types match BROADCAST (``GlobalSearchHelper.isSourceAndResultSame()`` returns ``true`` for all)
   * ``resultsValidated == true && testPassed == true``
   * Test result set to PASS

Fail Criteria
~~~~~~~~~~~~~

.. warning::
   * ``SEARCH_STRING`` is null or empty
   * ``GlobalSearchFilter`` creation returns null
   * ``GlobalSearchProvider`` is null
   * ``startSearch()`` throws ``GlobalSearchException``
   * Search result list is null or empty (no results from BROADCAST source is a failure)
   * Any ``SearchResultItem`` is null
   * Any result source type does not match BROADCAST
   * ``resultsValidated == false`` after stall expires (no retrieval callback received)
   * Test result set to FAIL

Technical Details
~~~~~~~~~~~~~~~~~

**APIs Used:**

* ``GlobalSearchManager.getInstance()``
* ``GlobalSearchFilter.getGlobalSearchFilter()``
* ``GlobalSearchFilter.setMaxResults()``
* ``GlobalSearchFilter.setSearchField()``
* ``GlobalSearchFilter.setSearchLanguage()``
* ``GlobalSearchFilter.setSource()``
* ``GlobalSearchFilter.setTimeLimit()``
* ``GlobalSearchFilter.setSearchString()``
* ``GlobalSearchManager.getGlobalSearchProvider()``
* ``GlobalSearchProvider.startSearch(filter, sortCriteria, listener)``
* ``GlobalSearchProvider.getResultCount()``
* ``GlobalSearchProvider.retrievePage(retrievalConfig)``
* ``GlobalSearchProvider.getSearchResultList()``
* ``GlobalSearchProvider.dispose()``
* ``SearchResultItem.getContent().getSource()``
* ``GlobalSearchHelper.isSourceAndResultSame(searchSource, resultSource)``
* ``GlobalSearchHelper.compareSourceType(resultSource, searchSource)``

**Constants (GlobalSearchConstants):**

* ``SEARCH_SOURCE_BROADCAST`` – BROADCAST source type
* ``SEARCH_LANGUAGE_EN`` – English language code
* ``SEARCH_SORT_ORDER_ASCENDING`` – ascending sort order
* ``SEARCH_SORT_TYPE_TITLE`` – title-based sort
* ``SEARCH_RETRIEVAL_BUFFER_STALL_TIME`` = 10 000 ms – buffer added to SEARCH_TIMEOUT
* ``SEARCH_PAGE_RETRIEVE_STALL_TIME`` – stall between page retrieval attempts
* ``SEARCH_CLEANUP_STALL_TIME`` – stall duration for dispose

**Timeouts:**

* Search + retrieval wait: ``SEARCH_TIMEOUT + SEARCH_RETRIEVAL_BUFFER_STALL_TIME`` ms
* Dispose stall: ``SEARCH_CLEANUP_STALL_TIME`` ms

Dependencies
~~~~~~~~~~~~

**Required Features:**

* ``FEATURE_GSA`` – Global Search API must be enabled in build

**droid.cfg Section:**

* ``[GLOBAL_SEARCH_BROADCAST]`` with ``SEARCH_STRING``, ``SEARCH_SOURCE``, ``SEARCH_TIMEOUT``, ``MAX_RESULTS``, ``PAGE_SIZE``

**Required APIs:**

* GlobalSearch Manager and Provider APIs
* GlobalSearch Filter API
* GlobalSearchHelper utility (``isSourceAndResultSame``, ``compareSourceType``)
* GlobalSearchListener and retrieval callbacks

Known Limitations
~~~~~~~~~~~~~~~~~

* Only the first page of results is retrieved and validated; subsequent pages are not checked
* A single sort criterion (title, ascending) is always used
* "No results" is treated as a hard failure; there is no mechanism to skip the test on empty broadcast schedules

4.3 TC-003: S23_T03_SearchRecordedContents
--------------------------------------------

Scope
~~~~~

Validate that Global Search returns results for recorded planner content. The test configures a
``GlobalSearchFilter`` with parameters for recorded content (all string fields, English language,
descending title sort), starts a search immediately, retrieves the first page of results, and
validates that at least one ``SearchResultItem`` carries a recording status of Recorded (1),
Failed (2), or Partially Recorded (3). ``GlobalSearchFilter`` creation uses up to 3 retry attempts
to guard against transient GSA context delays.

Test Use Cases
~~~~~~~~~~~~~~

* Read ``SEARCH_STRING``, ``SEARCH_TIMEOUT``, ``MAX_RESULTS``, ``PAGE_SIZE`` from ``droid.cfg``
  section ``GLOBAL_SEARCH_RECORDED_CONTENTS``
* Validate search string is not null or empty
* Obtain ``GlobalSearchManager`` instance; wait 2 s for GSA context
* Create ``GlobalSearchFilter`` with up to 3 retry attempts (1 s between attempts)
* Configure filter: max results, all-string-fields, English, descending-title sort, time limit,
  search string
* Obtain ``GlobalSearchProvider`` and start search immediately in ``init()``
* Block ``init()`` for ``searchTimeout`` ms; release via ``stall(0)`` in callbacks
* On ``IN_PROGRESS`` or ``COMPLETED``: retrieve first page if not already initiated
* Validate results for recording status: Recorded (1), Failed (2), or Partially Recorded (3)
* PASS if at least one result has a valid recording status; FAIL otherwise

Test Steps
~~~~~~~~~~

**init():**

1.  Open ``droid.cfg`` and read ``GLOBAL_SEARCH_RECORDED_CONTENTS`` section:
    ``SEARCH_STRING``, ``SEARCH_TIMEOUT``, ``MAX_RESULTS``, ``PAGE_SIZE``
2.  Return ``false`` if ``droid.cfg`` cannot be opened
3.  Log loaded configuration
4.  Obtain ``GlobalSearchManager`` instance; wait 2 000 ms for GSA context
5.  Create ``GlobalSearchFilter`` with retry loop (up to 3 attempts, 1 s apart); return
    ``false`` if all attempts fail
6.  Set ``maxResults``, ``SEARCH_FIELD_ALL_STRING_FIELDS``, ``SEARCH_LANGUAGE_ENGLISH``,
    ``searchTimeout`` time limit on filter
7.  Validate ``searchString`` is non-null and non-empty; return ``false`` if invalid
8.  Call ``gsFilter.setSearchString(searchString)``; return ``false`` on
    ``IllegalArgumentException``
9.  Create ``SortCriteria`` with ``SEARCH_SORT_ORDER_DESCENDING`` and
    ``SEARCH_SORT_TYPE_TITLE``
10. Obtain ``GlobalSearchProvider`` via ``gsManager.getGlobalSearchProvider(gsFilter,
    sortCriteria, this)``; return ``false`` if null
11. Call ``gsProvider.startSearch()``; return ``false`` on ``GlobalSearchException``
12. Block with ``stall(searchTimeout)``; callbacks call ``stall(0)`` to release

**onGlobalSearchStart() callback:**

13. On ``SearchStatus.IN_PROGRESS`` or ``SearchStatus.COMPLETED``:
    call ``retrieveFirstPage(globalSearchProvider)`` if ``!retrievalInitiated``

**retrieveFirstPage():**

14. Call ``provider.getResultCount()``
15. If ``> 0``: create ``RetrievalConfig(FIRST_PAGE, pageSize)``, call
    ``provider.retrievePage(retrievalConfig)``; set ``retrievalInitiated = true``
16. If ``== 0``: log and call ``stall(0)`` (release init stall; no results yet)
17. On ``GlobalSearchException``: log and call ``stall(0)``

**onGlobalSearchRetrieval() callback:**

18. Call ``globalSearchProvider.getSearchResultList()``
19. If list is non-null and ``size() > 0``:

    * Iterate over each ``SearchResultItem``
    * Call ``getRecordingStatus(resultItem)``
    * If status == ``RECORDING_STATUS_RECORDED`` (1): increment ``recordedCount``,
      ``totalValidResults``; set ``testPassed = true``
    * If status == ``RECORDING_STATUS_FAILED`` (2): increment ``failedCount``,
      ``totalValidResults``; set ``testPassed = true``
    * If status == ``RECORDING_STATUS_PARTIALLY_RECORDED`` (3): increment
      ``partiallyRecordedCount``, ``totalValidResults``; set ``testPassed = true``
    * Call ``GlobalSearchHelper.printGlobalSearchResult(resultItem)``
    * Set ``resultsValidated = true``

20. If list is null or empty: set ``resultsValidated = true``, ``testPassed = false``
21. Call ``stall(0)`` to release init stall

**execute():**

22. Log recording status summary (``recordedCount``, ``failedCount``,
    ``partiallyRecordedCount``, ``totalValidResults``)
23. If ``resultsValidated && testPassed``: call ``setResult(PASS)``
24. Else: call ``setResult(FAIL)``
25. Call ``gsProvider.dispose()``; stall for ``SEARCH_CLEANUP_STALL_TIME``

**unInit():**

26. Null all references (``gsFilter``, ``sortCriteria``, ``gsProvider``, ``gsManager``,
    ``gsResultList``)
27. Reset counters (``recordedCount``, ``failedCount``, ``partiallyRecordedCount``,
    ``totalValidResults``)

Pass Criteria
~~~~~~~~~~~~~

.. note::

   * ``droid.cfg`` ``GLOBAL_SEARCH_RECORDED_CONTENTS`` section read successfully
   * ``SEARCH_STRING`` is not null or empty
   * ``GlobalSearchFilter`` created (within 3 attempts) and all parameters set without exception
   * ``GlobalSearchProvider`` obtained (non-null)
   * ``startSearch()`` completes without ``GlobalSearchException``
   * ``onGlobalSearchStart()`` received with ``IN_PROGRESS`` or ``COMPLETED``
   * Page retrieval initiated and ``onGlobalSearchRetrieval()`` received
   * Result list is non-empty
   * At least one ``SearchResultItem`` has recording status Recorded (1), Failed (2), or
     Partially Recorded (3)
   * ``resultsValidated == true && testPassed == true``
   * Test result set to PASS

Fail Criteria
~~~~~~~~~~~~~

.. warning::

   * ``droid.cfg`` cannot be opened or ``GLOBAL_SEARCH_RECORDED_CONTENTS`` section is missing
   * ``SEARCH_STRING`` is null or empty
   * ``GlobalSearchFilter`` creation fails after 3 attempts
   * ``GlobalSearchProvider`` is null
   * ``startSearch()`` throws ``GlobalSearchException``
   * No ``onGlobalSearchRetrieval()`` callback received before stall expires
     (``resultsValidated == false``)
   * Search result list is null or empty (no recorded content found)
   * No results carry a valid recording status (none of 1 / 2 / 3)
   * Test result set to FAIL

Technical Details
~~~~~~~~~~~~~~~~~

.. note::

   **APIs Used:**

   * ``GlobalSearchManager.getInstance()``
   * ``GlobalSearchFilter.getGlobalSearchFilter()``
   * ``GlobalSearchFilter.setMaxResults()``
   * ``GlobalSearchFilter.setSearchField()``
   * ``GlobalSearchFilter.setSearchLanguage()``
   * ``GlobalSearchFilter.setTimeLimit()``
   * ``GlobalSearchFilter.setSearchString()``
   * ``SortCriteria.setOrder()`` / ``SortCriteria.setType()``
   * ``GlobalSearchManager.getGlobalSearchProvider()``
   * ``GlobalSearchProvider.startSearch()``
   * ``GlobalSearchProvider.getResultCount()``
   * ``GlobalSearchProvider.retrievePage(RetrievalConfig)``
   * ``GlobalSearchProvider.getSearchResultList()``
   * ``GlobalSearchProvider.dispose()``
   * ``SearchResultItem.getContent()``
   * ``GlobalSearchHelper.printGlobalSearchResult()``
   * ``GlobalSearchHelper.printGlobalSearchErrorStatus()``

   **Constants (GlobalSearchConstants):**

   * ``SEARCH_FIELD_ALL_STRING_FIELDS`` — all string fields search scope
   * ``SEARCH_LANGUAGE_ENGLISH`` — English language code
   * ``SEARCH_SORT_ORDER_DESCENDING`` — descending sort order
   * ``SEARCH_SORT_TYPE_TITLE`` — title-based sort
   * ``SEARCH_PAGE_RETRIEVE_STALL_TIME`` = 5 000 ms — stall after page retrieval
   * ``SEARCH_CLEANUP_STALL_TIME`` = 2 000 ms — stall for dispose

   **Recording Status Constants (S23_T03_SearchRecordedContents):**

   * ``RECORDING_STATUS_RECORDED`` = 1 — successfully recorded
   * ``RECORDING_STATUS_FAILED`` = 2 — recording failed
   * ``RECORDING_STATUS_PARTIALLY_RECORDED`` = 3 — partially recorded

   **Timeouts:**

   * GSA context wait: 2 000 ms (``stall(2000)`` in ``init()``)
   * Search wait: ``searchTimeout`` ms (from ``SEARCH_TIMEOUT`` config)
   * Dispose stall: ``SEARCH_CLEANUP_STALL_TIME`` = 2 000 ms

Dependencies
~~~~~~~~~~~~

.. note::

   **Required Features:**

   * ``FEATURE_GSA`` — Global Search API must be enabled in build

   **droid.cfg Section:**

   * ``[GLOBAL_SEARCH_RECORDED_CONTENTS]`` with ``SEARCH_STRING``, ``SEARCH_TIMEOUT``,
     ``MAX_RESULTS``, ``PAGE_SIZE``

   **Required API Groups:**

   * ``GlobalSearch*`` classes from ``com.nds.epg.globalsearch``
   * ``GlobalSearchHelper`` and ``GlobalSearchConstants`` from ``GlobalSearch`` package

Known Limitations
~~~~~~~~~~~~~~~~~

* ``getRecordingStatus()`` is a placeholder implementation that always returns
  ``RECORDING_STATUS_RECORDED`` (1); actual recording status extraction from
  ``SearchResultItem`` content is not yet implemented
* The test always passes if any results are returned (because all items return status 1);
  distinguishing Recorded / Failed / Partially Recorded requires a real implementation
* Only the first page of results is retrieved and validated
* DVRLite targets do not support recordings and will have no recorded content,
  causing the test to fail on those target types

4.4 TC-004: S23_T04_BroadcastSourceSynopsisTest
------------------------------------------------

Scope
~~~~~

Validate broadcast-only Global Search using synopsis field matching. The test configures
``GlobalSearchFilter`` with synopsis search, starts search immediately, retrieves first page
after completion, and verifies all returned items are from BROADCAST source.

Test Use Cases
~~~~~~~~~~~~~~

* Read ``SEARCH_STRING``, ``SEARCH_SOURCE``, ``SEARCH_TIMEOUT``, ``SEARCH_MAX_RESULTS``,
  ``SEARCH_PAGE_SIZE`` from ``[GLOBAL_SEARCH_BROADCAST_SYNOPSIS]``
* Configure filter with ``SEARCH_FIELD_SYNOPSIS`` and ``SEARCH_LANGUAGE_ENGLISH``
* Start search and handle ``SearchStatus.COMPLETED`` callback
* Guard duplicate retrieval requests on repeated COMPLETED notifications
* Retrieve first page and validate each result source is BROADCAST

Pass Criteria
~~~~~~~~~~~~~

.. note::

   * Provider and filter are created successfully
   * Search completes and first page retrieval is initiated
   * Retrieved results are validated and every result source matches configured broadcast source
   * Test result is set to PASS

Fail Criteria
~~~~~~~~~~~~~

.. warning::

   * ``droid.cfg`` section/keys missing or invalid
   * Filter/provider creation fails
   * Search completion/retrieval callbacks do not produce validatable results
   * Any result source mismatches configured broadcast source
   * Test result is set to FAIL

4.5 TC-005: S23_T05_BroadcastSourceChannelNameTest
---------------------------------------------------

Scope
~~~~~

Validate broadcast-only Global Search using channel-name query with delayed execution.
The test uses ``TimerManager`` (2-minute delay), starts search, retrieves first page,
and verifies all returned items are from BROADCAST source.

Test Use Cases
~~~~~~~~~~~~~~

* Read ``SEARCH_STRING``, ``SEARCH_SOURCE``, ``SEARCH_TIMEOUT``, ``SEARCH_MAX_RESULTS``,
  ``SEARCH_PAGE_SIZE`` from ``[GLOBAL_SEARCH_BROADCAST_CHANNEL_NAME]``
* Configure filter for channel-name query and English language
* Delay search start using ``TimerManager`` callback ``waitTimeComplete()``
* Retrieve first page on completion and validate result source mapping

Pass Criteria
~~~~~~~~~~~~~

.. note::

   * Timer callback fires and search starts successfully
   * First page retrieval completes
   * Results are validated and all entries map to broadcast source
   * Test result is set to PASS

Fail Criteria
~~~~~~~~~~~~~

.. warning::

   * Timer registration/callback or provider start fails
   * Result retrieval/validation not completed within wait window
   * Source validation fails for one or more entries
   * Test result is set to FAIL

5. References
=============

Related Documentation
----------------------

* GlobalSearch Middleware Architecture Document
* GlobalSearch API Guide
* droid.cfg Configuration Reference

Code Files
----------

+--------------------------------------+-----------------------------------------------------+----------------------------------------------+
| File                                 | Location                                            | Purpose                                      |
+======================================+=====================================================+==============================================+
| GlobalSearchSuite.java               | com/nds/droid/app/testcases/GlobalSearch/           | Test suite orchestrator                      |
+--------------------------------------+-----------------------------------------------------+----------------------------------------------+
| S23_T01_BasicSearchTest.java         | com/nds/droid/app/testcases/GlobalSearch/           | Basic global search test case                |
+--------------------------------------+-----------------------------------------------------+----------------------------------------------+
| S23_T02_BroadcastSourceTest.java     | com/nds/droid/app/testcases/GlobalSearch/           | Broadcast source search test case            |
+--------------------------------------+-----------------------------------------------------+----------------------------------------------+
| S23_T03_SearchRecordedContents.java  | com/nds/droid/app/testcases/GlobalSearch/           | Recorded content search test case            |
+--------------------------------------+-----------------------------------------------------+----------------------------------------------+
| S23_T04_BroadcastSourceSynopsisTest.java | com/nds/droid/app/testcases/GlobalSearch/        | Broadcast synopsis search test case          |
+--------------------------------------+-----------------------------------------------------+----------------------------------------------+
| S23_T05_BroadcastSourceChannelNameTest.java | com/nds/droid/app/testcases/GlobalSearch/     | Broadcast channel-name search test case      |
+--------------------------------------+-----------------------------------------------------+----------------------------------------------+
| GlobalSearchHelper.java              | com/nds/droid/app/testcases/GlobalSearch/           | Shared helper utilities                      |
+--------------------------------------+-----------------------------------------------------+----------------------------------------------+
| GlobalSearchConstants.java           | com/nds/droid/app/testcases/GlobalSearch/           | Shared constants                             |
+--------------------------------------+-----------------------------------------------------+----------------------------------------------+

Revision History
----------------

+----------+------------+------------------+--------------------------------------------------------------+
| Version  | Date       | Author           | Description                                                  |
+==========+============+==================+==============================================================+
| 1.0      | 2026-04-01 | amathapati-syn   | Initial version - S23_T01 and S23_T02 test cases            |
+----------+------------+------------------+--------------------------------------------------------------+
| 1.1      | 2026-04-06 | amathapati-syn   | Added S23_T03 Search Recorded Contents test case             |
+----------+------------+------------------+--------------------------------------------------------------+
| 1.2      | 2026-04-21 | copilot          | Added S23_T04 synopsis and S23_T05 channel-name test docs    |
+----------+------------+------------------+--------------------------------------------------------------+
