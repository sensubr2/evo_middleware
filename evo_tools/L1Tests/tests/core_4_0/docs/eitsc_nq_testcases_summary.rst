EITSC_NQ Test Cases Documentation
=================================

This document provides detailed documentation for the test cases implemented in
``eitsc_nqTest.cpp``.

Component Under Test
--------------------

* **Component:** Core_4_0 DVB-SI EIT Schedule Enquiry
* **Source File:** ``eitsc_nq.c``
* **Test File:** ``eitsc_nqTest.cpp``

Test Suite Overview
-------------------

This test suite validates the public and internal functions from ``eitsc_nq.c``
covering successful event/description/extended-info lookup flows, parameter
validation, compile-time feature-guard paths (ILLEGAL_FEATURE), pure in-file
algorithm correctness (RepeatInfo, RecordReplayAccessInfo, SeriesInfo,
LimitEventCount), grid-window and cancel-request APIs, event-property and
EPG-information retrieval, and CDB code paths compiled under
STORE_EITSC_ONLY_IN_CDB (tests 48–71).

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
     - ``APISchGetEventInfoByEventId_ReturnsOkWhenEventFound_TestPositive``
     - Successful event lookup through normal EIT subtable flow.
     - ``OK``
   * - 2
     - ``APISchGetEventInfoByEventId_ReturnsNotOkWhenEventNotFound_TestNegative``
     - Event lookup failure; no matching event in available subtables.
     - ``NOT_OK``
   * - 3
     - ``APISchGetEventInfoByEventId_ReturnsNotOkWhenEventInfoIsNull_TestNegative``
     - NULL event_info pointer; no database access.
     - ``NOT_OK``
   * - 4
     - ``APIRetrieveExtendedEventInfo_ReturnsIllegalFeature_TestNegative``
     - DVB_EXTENDED_INFO_SUPPORT not compiled in; valid pointers then all nulls.
     - ``ILLEGAL_FEATURE``
   * - 5
     - ``APISchEventExtendedInfo_ReturnsIllegalFeature_TestNegative``
     - DVB_EXTENDED_INFO_SUPPORT not compiled in; valid pointers then all nulls.
     - ``ILLEGAL_FEATURE``
   * - 6
     - ``APIGetExtendedEventInfo_ReturnsInvalidParamWhenNullParam_TestNegative``
     - NULL service_reference or NULL event_info; no database access.
     - ``INVALID_PARAMETER``
   * - 7
     - ``APIGetEventRepeatInfo_ReturnsInvalidParamWhenNullParam_TestNegative``
     - NULL event_reference, num_repeat_info, or event_repeat_info.
     - ``INVALID_PARAMETER``
   * - 8
     - ``APISignupResSetJITWindow_PropagatesReturnValue_TestPositive``
     - SetJITWindow delegate returns OK; then returns NOT_OK.
     - ``OK`` / ``NOT_OK``
   * - 9
     - ``APISignupResSetQuickSearchInterval_PropagatesReturnValue_TestPositive``
     - SetQuickSearchInterval delegate returns OK; then returns NOT_OK.
     - ``OK`` / ``NOT_OK``
   * - 10
     - ``DVBSI_SchEventDescription_ReturnsErrorWhenNullParam_TestNegative``
     - NULL event_description; then NULL max_size; no database access.
     - ``ERROR`` / ``NOT_OK``
   * - 11
     - ``DVBSI_SchEventDescription_ReturnsOkWhenSynopsisFound_TestPositive``
     - Full non-time-search success; GetSynopsis returns OK.
     - ``OK``
   * - 12
     - ``APISchEventDescription_ReturnsOkWhenDescriptionFound_TestPositive``
     - Wrapper delegates correctly; full success path.
     - ``OK``
   * - 13
     - ``DVBSI_GetDVBExtendedEventInfo_ReturnsNotOkWhenEventRefIsNull_TestNegative``
     - NULL dvb_event_ref; no database access.
     - ``NOT_OK``
   * - 14
     - ``DVBSI_GetDVBExtendedEventInfo_ReturnsOkWhenExtInfoFound_TestPositive``
     - Full non-time-search success; GetDVBExtendedInfo returns OK.
     - ``OK``
   * - 15
     - ``APIGetExtendedEventInfo_ReturnsOkWhenEventFound_TestPositive``
     - Full success through ProcessSchGetExtendedEventInfo.
     - ``OK``
   * - 16
     - ``APISchGetSeriesCridInfo_ReturnsIllegalFeature_TestNegative``
     - SERIES_LINK not compiled in; valid crid_info then nullptr.
     - ``ILLEGAL_FEATURE``
   * - 17
     - ``RepeatInfo_ReturnsDataNotAvailableWhenNoMasksSet_TestNegative``
     - content_tag=0x00; no masks set; pure algorithm.
     - ``DATA_NOT_AVAILABLE``
   * - 18
     - ``RecordReplayAccessInfo_ReturnsNotOkWhenNoRecordReplayMask_TestPositive``
     - content_tag=0x00; RECORD_REPLAY_INFO_MASK not set.
     - ``NOT_OK``
   * - 19
     - ``SeriesInfo_SetsZeroOutputWhenNoMasksSet_TestPositive``
     - content_tag=0x00; UPID_MASK and SERIES_MASK not set; CRID zeroed.
     - Zeroed CRID fields
   * - 20
     - ``APISchCheckEvGroup_ReturnsIllegalParamWhenGroupTypeInvalid_TestNegative``
     - group_type not P_GROUP or S_GROUP; no DB access.
     - ``ILLEGAL_PARAMETER``
   * - 21
     - ``APISchCheckEvGroup_ReturnsErrorWhenExtractExtendedInfoFails_TestNegative``
     - S_GROUP; OpenTable fails; ERROR propagated.
     - ``ERROR``

   * - 22
     - ``LimitEventCount_ReturnsActualWhenBelowRequired_TestPositive``
     - required=20, actual=4; actual < required; returns actual count.
     - ``4``
   * - 23
     - ``LimitEventCount_ReturnsRequiredWhenActualExceeds_TestPositive``
     - required=2, actual=50; actual > required; capped at required limit.
     - ``2``
   * - 24
     - ``DVBSI_SchEventServiceGroup_ReturnsNotOkWhenEventNameNullAndMaxSizePositive_TestNegative``
     - event_name=NULL, max_size>0; NOT_OK before any DB access.
     - ``NOT_OK``
   * - 25
     - ``DVBSI_SchEventServiceGroup_ReturnsNotOkWhenGetInBandEventFails_TestNegative``
     - max_size=0; GetInBandEvent returns NOT_OK; status propagated.
     - ``NOT_OK``
   * - 26
     - ``APISchEventServiceGroup_ReturnsNotOkWhenServiceRefIsNull_TestPositive``
     - NULL service_reference; null guard fires before CDB/DB access.
     - ``NOT_OK``
   * - 27
     - ``APISchGetEventInfoByTime_ReturnsNotOkWhenServiceRefIsNull_TestPositive``
     - NULL service_ref; delegates to APISchEventServiceGroup; NOT_OK.
     - ``NOT_OK``
   * - 28
     - ``APISchGetEventInfoByTime_ReturnsNotOkWhenEventNameNullMaxSizePositive_TestNegative``
     - event_name=NULL, max_size>0; NOT_OK before any DB access.
     - ``NOT_OK``
   * - 29
     - ``DVBSI_SchEventDescription_TimeSearchTrueReturnsOkViaNormData_TestPositive``
     - time_search=TRUE; OpenTable and GetSynopsis succeed; OK.
     - ``OK``
   * - 30
     - ``DVBSI_GetDVBExtendedEventInfo_TimeSearchTrueReturnsOkWhenBothLocatesFail_TestNegative``
     - time_search=TRUE; LocateEitSchedSubTable NOT_OK; OK inherited from OpenTable.
     - ``OK``
   * - 31
     - ``DVBSI_SchEventDescription_ReturnsOkViaInterData_TestPositive``
     - LockEitSubtableData fails; LockEitSubtableInterData succeeds; OK.
     - ``OK``
   * - 32
     - ``APIGetExtendedEventInfo_ReturnsOkViaInterData_TestPositive``
     - LockEitSubtableData fails; LockEitSubtableInterData succeeds; OK.
     - ``OK``
   * - 33
     - ``APISchGetEventInfoByEventId_ReturnsOkViaInterData_TestPositive``
     - LockEitSubtableData fails; LockEitSubtableInterData succeeds; OK.
     - ``OK``
   * - 34
     - ``RepeatInfo_ReturnsOkWhenRepeatMaskIsSet_TestPositive``
     - REPEAT_INFO_MASK set in content_tag; one repeat record; OK.
     - ``OK``
   * - 35
     - ``RecordReplayAccessInfo_ReturnsOkWhenRecordReplayMaskSet_TestPositive``
     - RECORD_REPLAY_INFO_MASK set; access_info populated; OK.
     - ``OK``
   * - 36
     - ``SeriesInfo_ExtractsUpidAndSeriesWhenBothMasksSet_TestPositive``
     - UPID_MASK and SERIES_MASK set; crid_info fields correctly extracted.
     - crid_info fields match the encoded data
   * - 37
     - ``ProcessSchGetEventInfoForEventIdList_ReturnsNotOkWhenNumEventsNull_TestNegative``
     - NULL num_events; no iteration; NOT_OK.
     - ``NOT_OK``
   * - 38
     - ``APISchGridWindowEvents_ReturnsOkWhenValidParamsZeroEvents_TestPositive``
     - *request_handle=0, valid params, zero events; OK.
     - ``OK``
   * - 39
     - ``APISchGridWindowEvents_ReturnsIllegalParameterWhenInvalidParams_TestNegative``
     - NULL request_handle; bad flag; NULL grid_resp; NULL p_grid_event.
     - ``ILLEGAL_PARAMETER``
   * - 40
     - ``APIGetRecordReplayAccessInfo_ReturnsOkWhenEitPfDescriptorFound_TestPositive``
     - EIT_PF table; valid service_ref; RecordReplayAccessInfo called; OK.
     - ``OK``
   * - 41
     - ``APIGetRecordReplayAccessInfo_ReturnsNotOkWhenNullParams_TestNegative``
     - EIT_SCHED with NULL event_ref; then valid event_ref with NULL access_info.
     - ``NOT_OK``
   * - 42
     - ``APIGetRecordReplayAccessInfo_ReturnsNotOkForUnknownTableType_TestNegative``
     - Unknown table_type; default switch branch; NOT_OK.
     - ``NOT_OK``
   * - 43
     - ``APIGetRecordReplayAccessInfoEx_ReturnsOkWhenEitPfDescriptorFound_TestPositive``
     - EIT_PF; valid service_ref; num_bytes=2; OK.
     - ``OK``
   * - 44
     - ``APIGetRecordReplayAccessInfoEx_ReturnsNotOkWhenNullParams_TestNegative``
     - EIT_SCHED with NULL event_ref; then valid event_ref with NULL access_info.
     - ``NOT_OK``
   * - 45
     - ``APIGetEventPropertySync_ReturnsIllegalParameterWhenInvalidParams_TestNegative``
     - NULL event_property; NULL num_properties; *num_properties==0.
     - ``ILLEGAL_PARAMETER``
   * - 46
     - ``APIGetEventPropertySync_ReturnsNotOkWhenSubtableLockFails_TestPositive``
     - OpenTable and LocateFirst OK; LockEitSubtableData fails; NOT_OK.
     - ``NOT_OK``
   * - 47
     - ``APIGetSchEpgInformation_ReturnsNotOkWhenEpgInfoBitsNotDefined_TestNegative``
     - EPG_INFO_BITS not compiled in; valid buffer then nullptr; NOT_OK.
     - ``NOT_OK``
   * - 48
     - ``DVBSI_SchEventServiceGroup_CDB_ReturnsOkWhenCdbSucceeds_TestPositive``
     - (CDB) Flash not accessing; CDB_CCI_SchEventServiceGroup returns OK; OK.
     - ``OK``
   * - 49
     - ``DVBSI_SchEventServiceGroup_CDB_ReturnsNotOkWhenFlashAccessing_TestNegative``
     - (CDB) EitScGetFlashState returns FLASH_ACCESSING; NOT_OK.
     - ``NOT_OK``
   * - 50
     - ``DVBSI_SchEventServiceGroup_CDB_ReturnsNotOkWhenServiceRefNull_TestNegative``
     - (CDB) NULL service_reference; null guard fires before CDB call; NOT_OK.
     - ``NOT_OK``
   * - 51
     - ``DVBSI_SchEventServiceGroup_CDB_ReturnsNotOkWhenCdbFails_TestNegative``
     - (CDB) Flash accessible; CDB_CCI_SchEventServiceGroup returns NOT_OK; NOT_OK.
     - ``NOT_OK``
   * - 52
     - ``DVBSI_SchEventDescription_CDB_ReturnsOkWhenCdbSucceeds_TestPositive``
     - (CDB) Flash not accessing; CDB_CCI_SchEventDescription returns OK; OK.
     - ``OK``
   * - 53
     - ``DVBSI_SchEventDescription_CDB_ReturnsNotOkWhenFlashAccessing_TestNegative``
     - (CDB) EitScGetFlashState returns FLASH_ACCESSING; NOT_OK.
     - ``NOT_OK``
   * - 54
     - ``DVBSI_SchEventDescription_CDB_ReturnsNotOkWhenDescNull_TestNegative``
     - (CDB) NULL event_description; inner guard fires; NOT_OK.
     - ``NOT_OK``
   * - 55
     - ``DVBSI_SchEventDescription_CDB_ReturnsNotOkWhenCdbFails_TestNegative``
     - (CDB) Flash accessible; CDB_CCI_SchEventDescription returns NOT_OK; NOT_OK.
     - ``NOT_OK``
   * - 56
     - ``APISchGetEventInfoByEventId_CDB_ReturnsOkWhenCdbSucceeds_TestPositive``
     - (CDB) Flash not accessing; CDB_CCI_SchGetEventInfoForEventIdList OK; OK.
     - ``OK``
   * - 57
     - ``APISchGetEventInfoByEventId_CDB_ReturnsNotAccessibleWhenFlash_TestNegative``
     - (CDB) EitScGetFlashState returns FLASH_ACCESSING; EIT_DATA_NOT_ACCESSIBLE.
     - ``EIT_DATA_NOT_ACCESSIBLE``
   * - 58
     - ``APISchGetEventInfoByEventId_CDB_ReturnsNotOkWhenCdbFails_TestNegative``
     - (CDB) Flash accessible; CDB_CCI_SchGetEventInfoForEventIdList NOT_OK; NOT_OK.
     - ``NOT_OK``
   * - 59
     - ``ProcessSchGetEventInfoByEventIdCache_CDB_ReturnsOkWhenCdbOk_TestPositive``
     - (CDB) Flash not accessing; CDB_CCI_SchGetEventInfoForEventIdList OK; OK.
     - ``OK``
   * - 60
     - ``ProcessSchGetEventInfoByEventIdCache_CDB_NotAccessWhenFlash_TestNegative``
     - (CDB) EitScGetFlashState returns FLASH_ACCESSING; EIT_DATA_NOT_ACCESSIBLE.
     - ``EIT_DATA_NOT_ACCESSIBLE``
   * - 61
     - ``ProcessSchGetEventInfoForEventIdList_CDB_ReturnsOkWhenCdbOk_TestPositive``
     - (CDB) All guards pass; flash not accessing; CDB returns OK; OK.
     - ``OK``
   * - 62
     - ``ProcessSchGetEventInfoForEventIdList_CDB_NotOkWhenFlashAccess_TestNegative``
     - (CDB) EitScGetFlashState returns FLASH_ACCESSING; NOT_OK.
     - ``NOT_OK``
   * - 63
     - ``APIGetExtendedEventInfo_CDB_ReturnsOkWhenCdbSucceeds_TestPositive``
     - (CDB) Flash not accessing; CDB extended-event query returns OK; OK.
     - ``OK``
   * - 64
     - ``APIGetExtendedEventInfo_CDB_ReturnsNotOkWhenFlashAccessing_TestNegative``
     - (CDB) EitScGetFlashState returns FLASH_ACCESSING; NOT_OK.
     - ``NOT_OK``
   * - 65
     - ``APIGetEventRepeatInfo_CDB_ReturnsOkWhenCdbSucceeds_TestPositive``
     - (CDB) Flash not accessing; CDB repeat-info query returns OK; OK.
     - ``OK``
   * - 66
     - ``APIGetEventRepeatInfo_CDB_ReturnsNotOkWhenFlashAccessing_TestNegative``
     - (CDB) EitScGetFlashState returns FLASH_ACCESSING; NOT_OK.
     - ``NOT_OK``
   * - 67
     - ``APIGetRecordReplayAccessInfo_CDB_ReturnsOkWhenCdbSucceeds_TestPositive``
     - (CDB) EIT_SCHED; flash not accessing; CDB record-replay query OK; OK.
     - ``OK``
   * - 68
     - ``APIGetRecordReplayAccessInfo_CDB_ReturnsNotOkWhenFlash_TestNegative``
     - (CDB) EIT_SCHED; EitScGetFlashState returns FLASH_ACCESSING; NOT_OK.
     - ``NOT_OK``
   * - 69
     - ``APISchGridWindowEventsRequest_CDB_ReturnsOkWhenCdbSucceeds_TestPositive``
     - (CDB) CDB_CCI_SchGridWindowEventsRequest returns OK; OK.
     - ``OK``
   * - 70
     - ``APISchGridWindowEventsRequest_CDB_ReturnsNotOkWhenCdbFails_TestNegative``
     - (CDB) CDB_CCI_SchGridWindowEventsRequest returns NOT_OK; NOT_OK.
     - ``NOT_OK``
   * - 71
     - ``APIGetExtendedEventInfo_CDB_ReturnsNotOkWhenCdbFails_TestNegative``
     - (CDB) Flash accessible; CDB extended-event query returns NOT_OK; NOT_OK.
     - ``NOT_OK``

**Total eitsc_nq Test Cases: 71**
