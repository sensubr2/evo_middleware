StatEngine Component L2 Test Cases
===================================

Component Overview
------------------

:Component:        StatEngine
:Source Directory: ``engine/StatEngine/``
:Test Directory:   ``evo_tools/L2Tests/tests/StatEngine/``
:Mock Directory:   ``evo_tools/L2Mocks/core_4_0/``, ``evo_tools/L2Mocks/ucos_wrap/``

The StatEngine (Statistics Engine) component tracks viewing patterns,
channel-change history, and standby events. It provides a client
registration API (SEINIT), a database layer (SEDBM), a query layer
(SEQUERY), and a configuration API (SECONFIG). All source files are
compiled as real code in the L2 test build.

The query layer was extended in PR #1767 to support two new list types:
``MOST_WATCHED_CHANNEL`` (returns LCN values sorted by rank, capped at
``SE_MAX_MOST_WATCHED_CHANNELS``) and ``RECENT_WATCHED_CHANNEL`` (returns
LCN values sorted by most-recent start time, deduplicated by service
reference, capped at ``SE_MAX_RECENT_WATCHED_CHANNELS``). Test cases 8–16
cover this new behaviour via the public ``SEQUERYAPI_GetList`` entry point.
PR #1795 further refined ``MOST_VIEWED_SERVICE_GENRE`` so equal-rank genres
keep the original watched sequence instead of falling back to genre value
ordering. Test case 17 covers this regression through the same public query
API.

L2 Framework
------------

**Compiled source files (src.mk):**

- ``secore.c``      — task creation and event dispatch
- ``sepersistentstore.c`` — persistent-store abstraction (NVRAM / FFS)
- ``sehpquery.c``   — HP-layer query helpers (malloc/free bridges)
- ``senvramservices.c`` — NVRAM read/write services
- ``seffsservices.c`` — FFS read/write services
- ``setimer.c``     — timer management
- ``sefeeder.c``    — event feeder API
- ``seinit.c``      — client registration and notification
- ``sedbm.c``       — channel-change database
- ``sequery.c``     — query API
- ``seconfig.c``    — configuration API
- ``seutil.c``      — utility helpers
- ``feed.c``        — feed handler

**External dependencies mocked via GMock:**

- ``Core_4_0CommonMock`` — ``APIRequestNVRAM``, ``APIReadNVRAM``,
  ``APIWriteNVRAM``, ``APIFFS_Open``, ``APIFFS_Close``, ``APIFFS_Read``,
  ``APIFFS_Write``, ``APISetTimerCallback``, ``APIClearTimerCallback``,
  ``APIMalloc``, ``APIFree``, ``APIGetNVRAMSize``, ``OSQEasyPost``,
  ``OSGetTaskID``
- ``ucos_wrapCommonMock`` — ``OSAddTask``, ``OSSemCreate``, ``OSSemPend``,
  ``OSSemPost``, ``OSTimeGet``, ``OSQCreate``, ``OSQPend``,
  ``OSSyncResponse``, ``OSFreeMsgBuffer``, ``task_sync_sem``

Test Cases Summary
------------------

.. list-table::
   :widths: 35 10 55
   :header-rows: 1

   * - Test Case Name
     - Result
     - Description
   * - SEINIT_AddClient_NullClientParamsTestNegative
     - PASS
     - NULL ``client_params`` is rejected before any list access;
       returns ``SESTATUS_ERROR``.
   * - SEINIT_AddClient_NullHandleTestNegative
     - PASS
     - NULL ``handle`` is rejected before any list access;
       returns ``SESTATUS_ERROR``.
   * - SEINIT_AddClient_ValidParamsTestPositive
     - PASS
     - Valid ``client_params`` and ``handle`` successfully register the
       client in the first free slot; returns ``SESTATUS_OK``.
   * - SEINIT_RemoveClient_ValidHandleTestPositive
     - PASS
     - A handle obtained from ``SEINIT_AddClient`` is accepted;
       the slot is cleared and ``SESTATUS_OK`` is returned.
   * - SEINIT_RemoveClient_InvalidHandleTestNegative
     - PASS
     - A handle whose index equals ``SE_MAX_NUM_CLIENT`` (out of range)
       is rejected; returns ``SESTATUS_ERROR``.
   * - SEINIT_NotifyClient_ZeroEventTestNegative
     - PASS
     - Event value 0 is an invalid sentinel; returns ``SESTATUS_ERROR``
       without iterating the client list.
   * - SEINIT_NotifyClient_ValidEventNoCallbacksTestPositive
     - PASS
     - A non-zero event with an empty client list (no registered
       callbacks) completes the iteration and returns ``SESTATUS_OK``.
   * - SEQUERYAPI_GetList_NullParams_Negative
     - PASS
     - ``SEQUERYAPI_GetList`` with a NULL ``list_param`` pointer returns
       ``SESTATUS_ERROR`` before accessing any StatEngine state.
   * - SEQUERYAPI_GetList_UnsupportedListType_Negative
     - PASS
     - An unrecognised ``list_type`` value (0xFF) hits the ``default``
       branch of ``SEDBM_GetList`` and returns
       ``SESTATUS_ILLEGAL_PARAMETER``.
   * - MostWatched_ZeroRequested_Negative
     - PASS
     - ``MOST_WATCHED_CHANNEL`` with ``num_items = 0`` is rejected by
       ``GetListTypeMostWatchedChannels`` with
       ``SESTATUS_ILLEGAL_PARAMETER``; output count is 0.
   * - MostWatched_LoggingDisabled_EarlyExit
     - PASS
     - ``MOST_WATCHED_CHANNEL`` when logging is disabled (default
       post-init state) returns a non-OK status and sets output count
       to 0 (early exit in ``GetListTypeMostWatchedChannels``).
   * - MostWatched_EnforcesMaxListSize
     - PASS
     - Logging enabled; ``SE_MAX_MOST_WATCHED_CHANNELS + 2`` channels
       seeded with HIT weightage configured.  Requesting
       ``SE_MAX_MOST_WATCHED_CHANNELS + 5`` items produces at most
       ``SE_MAX_MOST_WATCHED_CHANNELS`` results.
   * - RecentWatched_ZeroRequested_Negative
     - PASS
     - ``RECENT_WATCHED_CHANNEL`` with ``num_items = 0`` is rejected by
       ``GetListTypeRecentWatchedChannels`` with
       ``SESTATUS_ILLEGAL_PARAMETER``; output count is 0.
   * - RecentWatched_EnforcesMaxListSize
     - PASS
     - Logging enabled; ``SE_MAX_RECENT_WATCHED_CHANNELS + 2`` channels
       seeded.  Requesting ``SE_MAX_RECENT_WATCHED_CHANNELS + 5`` items
       produces at most ``SE_MAX_RECENT_WATCHED_CHANNELS`` results.
   * - RecentWatched_Positive
     - PASS
     - Logging enabled; 5 unique channels seeded with a large
       ``mins_offset`` (500) to ensure timestamps exceed any stale
       table entries.  Channels with ``pseudo_ch = 1..4`` acquire
       non-zero ``start_time``; the most-recently departed channel
       (``pseudo_ch = 4``) appears first after descending-recency sort.
       All returned LCNs are non-zero.
   * - Favourite_BackwardCompatible_Positive
     - PASS
     - ``FAOURITE_CHANNEL`` list type is still reachable via
       ``SEQUERYAPI_GetList`` after PR #1767 changes; with logging
       enabled and default weightage config (rank = 0 for all entries)
       the function returns ``SESTATUS_OK`` with output count 0.
   * - SEQUERYAPI_GetList_MostViewedServiceGenre_EqualRankSequenceTieBreak_Positive
     - PASS
     - Logging enabled; hit-only weightage and independent genres 20, 10,
       and 30 are configured. Three channel changes are seeded in watched
       order 20 → 10 → 30 so genres 20 and 10 both end with equal rank 1.
       ``MOST_VIEWED_SERVICE_GENRE`` must return genre 20 before genre 10,
       preserving watch sequence for equal ranks.

**Total test cases: 17**

Build and Run
-------------

.. code-block:: bash

   cd evo_tools/L2Tests
   cmake -S . -B build_StatEngine -DCOMPONENT="StatEngine"
   cmake --build build_StatEngine -- VERBOSE=1
   ./build_StatEngine/tests/StatEngine/Evo_StatEngine_Test
