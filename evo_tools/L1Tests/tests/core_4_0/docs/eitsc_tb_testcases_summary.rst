EITSC_TB Test Cases Documentation
==================================

This document provides detailed documentation for the test cases implemented in
``eitsc_tbTest.cpp``.

Component Under Test
--------------------

* **Component:** Core_4_0 DBMan EIT Schedule Table
* **Source File:** ``eitsc_tb.c``
* **Test File:** ``eitsc_tbTest.cpp``

Test Suite Overview
-------------------

This test suite validates 12 public functions from ``eitsc_tb.c`` covering
``InitEitServices``, ``EitscIsStateProperToScheduleSubTable``,
``EitscGetOpenFilterSubTable``, the four FAST_LOAD-gated acquisition functions
(Enable/Disable/Schedule/Deschedule), ``CheckAndNotifyFastLoadComplete``, and
the four OFM-gated monitoring functions
(Enable/Disable/Schedule/Deschedule).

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
     - ``InitEitServices_HalfCapacityCountReturnsOkDays4_7_TestPositive``
     - num_services <= MAX/2 (boundary and within); DAYS_4_7 mode selected.
     - ``OK``
   * - 2
     - ``InitEitServices_MediumCountReturnsOkDays0_3_TestPositive``
     - MAX/2 < num_services <= MAX; DAYS_0_3 mode selected.
     - ``OK``
   * - 3
     - ``InitEitServices_ExcessiveCountReturnsError_TestNegative``
     - num_services > MAX; max_4_days unchanged.
     - ``ERROR``
   * - 4
     - ``InitEitServices_ResetsAcquisitionState_TestPositive``
     - Successful call; acquisition_state reset to ACQUISITION.
     - ``OK``
   * - 5
     - ``EitscIsStateProperToScheduleSubTable_BothFlagsAlwaysReturnsFalse_TestNegative``
     - ACQUISITION and MONITORING states; both FAST_LOAD and OFM defined; always FALSE.
     - ``FALSE``
   * - 6
     - ``EitscGetOpenFilterSubTable_EmptyListReturnsNull_TestNegative``
     - sub_table_global is NULL; no subtable to return.
     - ``NULL``
   * - 7
     - ``EitscGetOpenFilterSubTable_MatchingTableIdFound_TestPositive``
     - Single subtable with matching table_id returned.
     - Matching subtable pointer
   * - 8
     - ``EitscGetOpenFilterSubTable_NoMatchReturnsNull_TestNegative``
     - Single subtable present but table_id does not match query.
     - ``NULL``
   * - 9
     - ``EitscGetOpenFilterSubTable_SecondEntryFound_TestPositive``
     - Two-entry list; second entry matches query table_id.
     - Second subtable pointer
   * - 10
     - ``EitscEnableOpenFilterAcquisition_NoFreeSubtablesReturnsOk_TestPositive``
     - No free subtables (Pop returns NULL); SetEITFastLoadTimer called once.
     - ``OK``
   * - 11
     - ``EitscDisableOpenFilterAcquisition_EmptyListsReturnsOk_TestPositive``
     - CurrentTransportReference returns FALSE; LockTable/UnlockTable called.
     - ``OK``
   * - 12
     - ``EitscDisableOpenFilterAcquisition_EitScheduledEmptyLists_TestPositive``
     - CurrentTransportReference returns TRUE; empty subtable lists.
     - ``OK``
   * - 13
     - ``EitscScheduleOpenFilterAcquisition_NullListReturnsOk_TestPositive``
     - sub_table_global is NULL; GetCommonXconnectionNumber NOT called.
     - ``OK``
   * - 14
     - ``EitscScheduleOpenFilterAcquisition_WithSubtableUpdatesXconn_TestPositive``
     - One subtable in list; eitsc_xconn updated via GetCommonXconnectionNumber.
     - ``OK``
   * - 15
     - ``EitscDescheduleOpenFilterAcquisition_SetsXconnInvalid_TestPositive``
     - NULL list; eitsc_xconn always set to XCONNECTION_INVALID.
     - ``OK``
   * - 16
     - ``EitscDescheduleOpenFilterAcquisition_WithSubtableCallsDeschedule_TestPositive``
     - One subtable in list; vtable DescheduleSubTable entry called.
     - ``OK``
   * - 17
     - ``CheckAndNotifyFastLoadComplete_NoNotificationRequiredFalse_TestNegative``
     - Both Wait and Notify return FALSE; no event posted.
     - ``FALSE``
   * - 18
     - ``CheckAndNotifyFastLoadComplete_WaitNotifyDaysMatchReturnsTrue_TestPositive``
     - Wait returns TRUE; days match; event posted.
     - ``TRUE``
   * - 19
     - ``CheckAndNotifyFastLoadComplete_NotifyOnlyDaysMatchReturnsTrue_TestPositive``
     - Only Notify returns TRUE; days match; event posted.
     - ``TRUE``
   * - 20
     - ``CheckAndNotifyFastLoadComplete_ConfigFailureReturnsFalse_TestNegative``
     - CLIENT_FastLoadCompleteDays returns NOT_OK; event NOT posted.
     - ``FALSE``
   * - 21
     - ``CheckAndNotifyFastLoadComplete_DaysMismatchReturnsFalse_TestNegative``
     - Notification required; config OK; days mismatch → no post.
     - ``FALSE``
   * - 22
     - ``EitscEnableOpenFilterMonitoring_SetsMonitoringStateNoSubtablesAdded_TestPositive``
     - No free subtables; state set to MONITORING, num_subtables_attempted=0, sub_table_global=NULL.
     - ``OK``
   * - 23
     - ``EitscDisableOpenFilterMonitoring_NotScheduledEmptyListsOk_TestPositive``
     - CurrentTransportReference returns FALSE; LockTable/UnlockTable called.
     - ``OK``
   * - 24
     - ``EitscDisableOpenFilterMonitoring_ScheduledCallsDeschedule_TestPositive``
     - CurrentTransportReference returns TRUE; deschedule path exercised.
     - ``OK``
   * - 25
     - ``EitscScheduleOpenFilterMonitoring_EmptyListsReturnsOk_TestPositive``
     - All lists NULL; GetCommonXconnectionNumber NOT called.
     - ``OK``
   * - 26
     - ``EitscScheduleOpenFilterMonitoring_WithGlobalSubtableUpdatesXconn_TestPositive``
     - One entry in sub_table_global; eitsc_xconn updated.
     - ``OK``
   * - 27
     - ``EitscScheduleOpenFilterMonitoring_PerDayAcqFlagCallsSchedule_TestPositive``
     - per-day subtable with ST_SCHEDULED_FOR_ACQ; EitscScheduleSubTable called.
     - ``OK``
   * - 28
     - ``EitscDescheduleOpenFilterMonitoring_EmptyListsSetsXconnInvalid_TestPositive``
     - All lists empty; eitsc_xconn set to XCONNECTION_INVALID.
     - ``OK``
   * - 29
     - ``EitscDescheduleOpenFilterMonitoring_WithGlobalSubtableDeschedules_TestPositive``
     - One entry in sub_table_global; vtable DescheduleSubTable called.
     - ``OK``
   * - 30
     - ``EitscDescheduleOpenFilterMonitoring_PerDayXconnMatchCallsDeschedule_TestPositive``
     - per-day subtable with xconn match; EitscDescheduleSubTable called.
     - ``OK``
   * - 31
     - ``EitscDescheduleOpenFilterMonitoring_XconnMismatchNoDeschedule_TestNegative``
     - per-day subtable present but xconn mismatch; EitscDescheduleSubTable NOT called.
     - ``OK``

**Total eitsc_tb Test Cases: 31**
