ProgGrid Test Cases Documentation
==================================

This document provides detailed documentation for the test cases implemented in
``progGridTest.cpp``.

Component Under Test
--------------------

* **Component:** Core_4_0 CDB Programme Grid
* **Source File:** ``proggrid.c``
* **Test File:** ``progGridTest.cpp``

Test Suite Overview
-------------------

This test suite validates the public functions from ``proggrid.c`` covering
search result retrieval (``CDB_PG_GetSearchResults``), event storage
(``CDB_PG_StoreEvent``), data deletion (``CDB_PG_DeleteData``), database
maintenance (``CDB_PG_DoVacuum``, ``CDB_PG_DropSynopsis``), event selection
(``CDB_PG_SelectEvent``, ``CDB_PG_SelectEventByID``), series search
(``CDB_PG_PeriodicSeriesSearch``, ``CDB_PG_ImmediateSearchSeries``), and
64-bit service-index binding resilience across multiple functions with
CDB_EXTENDED_SERVICES_SUPPORT.

Test Case Details
-----------------

.. list-table::
   :widths: 5 40 35 20
   :header-rows: 1

   * - Sr.No.
     - Test Case Name
     - Scenarios Covered
     - Expected Result
   * - 1
     - ``CDB_PG_GetSearchResults_ZeroItems_TestPositive``
     - get_n_items=0; inner while-loop never entered; no DB calls made;
       function returns immediately with OK.
     - ``OK``
   * - 2
     - ``CDB_PG_GetSearchResults_PrepareFails_TestNegative``
     - get_n_items=1, valid DB handle (one day configured),
       DBENGINE_API_Prepare returns ERROR; function propagates the error.
     - ``ERROR``
   * - 3
     - ``CDB_PG_StoreEvent_StmtReady_TestPositive``
     - f_pg_insert_stmt[0][TABLE1] set to a non-NULL handle;
       Reset, BindInt, BindInt64, BindText, BindNull and Step all called;
       event stored successfully.
     - ``OK``
   * - 4
     - ``CDB_PG_StoreEvent_NullStmt_TestNegative``
     - f_pg_insert_stmt[0][TABLE1] remains NULL; no DB mock calls are
       made; function is a no-op and returns OK.
     - ``OK``
   * - 5
     - ``CDB_PG_DeleteData_FullServiceExecSucceeds_TestPositive``
     - storage_bit=CDB_INVALID_BYTE triggers the full-service delete path;
       DBENGINE_API_Exec called once per day with the correct SQL;
       returns OK.
     - ``OK``
   * - 6
     - ``CDB_PG_DeleteData_ExecFails_TestNegative``
     - storage_bit=CDB_INVALID_BYTE (full-service delete path);
       DBENGINE_API_Exec returns ERROR; function propagates the
       internal error code.
     - ``E_CDB_INTERNAL_ERROR``
   * - 7
     - ``CDB_PG_DoVacuum_ZeroDays_TestPositive``
     - days_of_ei_to_store=0; all day-iteration loops skipped;
       no DB calls made; function completes without crash.
     - ``void (no crash)``
   * - 8
     - ``CDB_PG_DoVacuum_OpenFails_TestNegative``
     - One day configured; DBENGINE_API_Open returns an error status;
       inner vacuum block is skipped gracefully; function completes
       without crash.
     - ``void (no crash)``
   * - 9
     - ``CDB_PG_DropSynopsis_DBOpsSucceed_TestPositive``
     - One day configured; DBENGINE_API_Open, Exec and Close all return
       OK; virtual synopsis DB dropped successfully.
     - ``OK``
   * - 10
     - ``CDB_PG_DropSynopsis_VirtualDBOpenFails_TestNegative``
     - DBENGINE_API_Open fails; inner processing block is skipped;
       function returns OK regardless of the open failure.
     - ``OK``
   * - 11
     - ``CDB_PG_SelectEvent_EventsRequested_TestPositive``
     - event_search.num_events=1, one day configured; DB query path
       executed; CDBQueryExecute called and results retrieved.
     - ``OK``
   * - 12
     - ``CDB_PG_SelectEvent_ZeroEventsRequested_TestNegative``
     - event_search.num_events=0; DB query block skipped; function
       returns OK without any DB access.
     - ``OK``
   * - 13
     - ``CDB_PG_SelectEventByID_EventFound_TestPositive``
     - CDB_Init called first (all DB mocks return OK, prepared statements
       populated); event_id=200; CDBQueryExecute returns OK with event
       data; event found successfully.
     - ``OK``
   * - 14
     - ``CDB_PG_SelectEventByID_ZeroDays_TestNegative``
     - days_of_ei_to_store=0; search loop never entered; no matching
       event; function returns ERROR.
     - ``ERROR``
   * - 15
     - ``CDB_PG_PeriodicSeriesSearch_ExecSucceeds_TestPositive``
     - One day configured, DB handle set to non-NULL; day_index=0,
       limit=5, number_of_crid=0; DBENGINE_API_Exec returns OK.
     - ``OK``
   * - 16
     - ``CDB_PG_PeriodicSeriesSearch_ExecFails_TestNegative``
     - One day configured; DBENGINE_API_Exec forced to return ERROR;
       function logs the error and continues, returning OK.
     - ``OK``
   * - 17
     - ``CDB_PG_SelectEventByID_BindInt64ForServiceIndex_TestPositive``
     - After CDB_Init (prepared statements populated); serv_index=1;
       DBENGINE_API_BindInt64 called for the service-index parameter;
       CDBQueryExecute returns OK.
     - ``OK``
   * - 18
     - ``CDB_PG_ImmediateSearchSeries_ValidCridRequest_TestPositive``
     - After CDB_Init (f_pg_search_series_stmt populated); type=CR_S_CRID,
       crid_id=100; BindInt, BindInt64 and Step all invoked; series CRID
       search executes successfully.
     - ``OK``
   * - 19
     - ``CDB_PG_ImmediateSearchSeries_NullRequest_TestNegative``
     - series_cdb_request_item=NULL; null-pointer guard at function entry
       fires before any DB access; returns NOT_OK immediately.
     - ``NOT_OK``
   * - 20
     - ``CDB_PG_GetSearchResults_BindInt64Fails_TestNegative``
     - get_n_items=1; DBENGINE_API_Prepare succeeds but BindInt64 returns
       ERROR; function logs the error and continues execution, returning
       OK.
     - ``OK``
   * - 21
     - ``CDB_PG_StoreEvent_BindInt64Fails_TestNegative``
     - Valid insert statement present; DBENGINE_API_BindInt64 for the
       event-time field returns ERROR; function logs the error and
       continues, returning OK.
     - ``OK``
   * - 22
     - ``CDB_PG_DeleteData_BindInt64Fails_TestNegative``
     - storage_bit=0 (not CDB_INVALID_BYTE), start_day=0, end_day=0;
       DBENGINE_API_BindInt64 for the service-index lower bound returns
       ERROR; function logs and continues, returning OK.
     - ``OK``
   * - 23
     - ``CDB_PG_SelectEvent_BindInt64Fails_TestNegative``
     - event_search.num_events=1, one day configured; DBENGINE_API_Prepare
       succeeds but BindInt64 returns ERROR; function logs and continues,
       returning OK.
     - ``OK``
   * - 24
     - ``CDB_PG_SelectEventByID_BindInt64Fails_TestNegative``
     - After CDB_Init; DBENGINE_API_BindInt64 returns ERROR for the
       service-index bind; no matching event found across all days;
       function returns ERROR.
     - ``ERROR``

**Total progGrid Test Cases: 24**
