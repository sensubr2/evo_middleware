EVO Platform L1 Test Cases Summary
===================================

This document provides a summary of the L1 test cases for various components within the EVO platform. Parameterized test suites are counted individually.

Component Summary Table
-----------------------

The following table provides a quick overview of all components and their test case counts:

.. list-table::
   :widths: 50 50
   :header-rows: 1

   * - Component Name
     - Test Case Count
   * - AppEngine
     - 437
   * - AppEngineRPC
     - 8
   * - AppEngServer
     - 9
   * - cmaf_ib
     - 27
   * - Core_4_0
     - 336
      
        * mw_cfg (client_cfg): 40 tests
        * voicecontroller (vc_vsk): 99 tests
        * cdb (progGrid): 22 tests
        * cdb (progGridCommon): 6 tests
   * - Data_Provider
     - 10
   * - EpgEngine
     - 95
   * - HDI_CDI_SHIM_2_0
     - 69
   * - logging_client
     - 12
   * - MH_NOTIFICATION_SERVICES
     - 23
   * - Processes
     - 62
   * - player
     - 21
   * - qt_glue
     - 36
   * - qt_plugins
     - 42
   * - MHC_ACM
     - 46
   * - casm
     - 6
   * - storage_util
     - 12
   * - **Total**
     - **1251**
.. contents::
   :depth: 2
   :local:

.. _appengine_component_l1_testcases_summary:

AppEngine Component L1 Test cases Summary 
-------------------------------------------------------

This section summarizes the test cases implemented in the AppEngine component.

.. list-table::
   :widths: 30 15 55
   :header-rows: 1

   * - Testcase File Name
     - Test Case Count
     - Test Cases File Summary
   * - commercialiconTest.cpp
     - 52
     - This test suite covers initialization, event handling, error handling, file operations, service logo updates, output validation, and callback/timer logic for the Commercial Icon module.
   * - periodicrebootTest.cpp
     - 42
     - This test suite verifies the periodic reboot functionality, including initialization, handler registration, reboot reason handling, AMS integration, NVRAM interaction, and various scenarios related to reboot reasons and system integration.
   * - csprofileTest.cpp
     - 26
     - This test suite targets channel segmentation profile generation and attribute update handling, covering profile data handling, STB attribute population, profile matching logic, error handling, NVRAM interaction, BITNUMBERAND overflow prevention, zip code full-byte comparison, invalid schema detection, zero-profiles early exit, ZIP_CODE and PLATFORM_TYPE wrong-length validation paths, unknown attribute type error path, successful OTHER-attribute parse with all-UNDEF fields matching any STB, null binary-pointer handling from CSUTIL, zero-attributes payload handling, capacity-boundary malformed-attribute rejection, bit-number item-count overflow rejection, duplicate attribute-tag rejection, and parse offset guards for both trailing-profile-data failure and exact-offset success.
   * - cscampaignTest.cpp
     - 108
     - This test suite covers campaign info/cache behavior, campaign parsing and offset guards, plus schema-2 optional promo text. Promo cases verify localized/profile/time selection and cache refresh; malformed schema-2 promo tags/sizes and promo allocation failures preserve valid service-campaign data. Malformed newer headers clear any previous promo cache and return no text. Schema 1 with appended promo remains rejected. Includes schema-2-promo-to-schema-1 replacement coverage.
   * - channelsegmentationTest.cpp
     - 16
     - This test suite targets the channel segmentation main interface, covering diagnostics info retrieval (NULL validation and valid-pointer aggregation of the campaign/profile/applicable-profile reports), switched service info retrieval (individual NULL parameter validation for serv_loc, switched_serv_info, and both pointers; card-removed handling; non-success when no switched service can be resolved; and edge cases with both parameters NULL), switched service data handling (NULL handling and tune-back timer arming with cancellation on a stream event), tune-back status listener registration (including multiple sequential registrations), live-tune acquisition triggering, card status forwarding, stream event handling (both with and without running timers), and idempotent timer cancellation.
   * - csacquisitionTest.cpp
     - 17
     - This test suite targets the channel segmentation acquisition orchestration (CSACQUISITION_AcquisitionStart), verifying the MHC application info retrieval and client setup for both profile and campaign clients. It covers the deterministic MHC-info-unavailable path (both unavailable, profile-first ordering), MHC app info setting failures for profile and campaign, MHC client creation failures for both clients, successful profile acquisition with campaign info retrieval failure, successful campaign acquisition with profile info retrieval failure, the complete happy-path where both clients are successfully created, and listener-driven callback validation of AcquireCSProfile and AcquireCSCampaign through both AP_EV_MHC_CLIENT_SESSION_AC_ACQUIRED and AP_EV_MHC_CLIENT_SESSION_VERSION_CHANGED, including module-info failure paths that prevent module acquisition.
   * - dvbsimTest.cpp
     - 25
     - This test suite validates SI table load status management, initialization and
       retrieval, error handling, boundary conditions, interaction with SDBM, filtered
       category service list retrieval, DVBSIM_Handler AP_EV_SDBM_NIT_UPDATED
       processing including FPMONITOR_InitiateFPMonitor call verification, and the
       static HandleNoSignalDescData() no-signal QR descriptor persistence logic
       (absent/empty descriptor fallback to CLIENT_GetDefaultNoSignalDescData,
       malformed descriptor-length-byte rejection, valid broadcast descriptor
       persistence, and skip-write-when-unchanged optimisation via
       STORAGE_API_GetNoSignalDescData/STORAGE_API_PutNoSignalDescData).
   * - owrparserTest.cpp
     - 10
     - This test suite targets the OWRParser, covering memory allocation, SE query API interaction, filtering logic, output count management, and resource management.
   * - epgadsTest.cpp
     - 49
     - This test suite covers the EPG advertisements module, including initialization, ad data processing, NVRAM operations, error handling, callback mechanisms, timer management, and integration with various platform APIs for ad content management and delivery.
   * - hdmicecTest.cpp
     - 27
     - This test suite covers HDMI CEC initialization, getter/setter cache behavior, SHIM sync calls, periodic reboot reason handling (unified HDMI_CEC_UpdatePeriodicRebootReasonInNvram API with both passive-standby and regular reason paths, skip-write optimization), storage-failure paths, NULL pointer validation, and One-Touch Play state handling.
   * - autostandbyTest.cpp
     - 14
     - This test suite covers AUTOSTANDBY_HandleCAEvents, verifying CE bit detection, re-initialisation trigger logic, CA card event filtering, and auto-standby reboot configuration parsing.
   * - pmmTest.cpp
     - 14
     - This test suite covers ENGAPIPMMRegisterCEScheduleRebootHandler and ENGAPIPMMControlCEScheduleReboot, verifying handler registration, immediate reboot, postponed reboot, invalid action handling, and passive-standby reboot reason persistence via HDMI_CEC_UpdatePeriodicRebootReasonInNvram.
   * - mhcclientTest.cpp
     - 5
     - This test suite covers MHCCLIENT_EventHandler() for the AP_EV_MHC_CLIENT_TPLIST_VERSION_CHANGED event path. Tests validate NULL payload handling (ERROR), valid payload processing (Get/UTC/Put/Reset sequence, OK), Get failure path (no Put/UTC/Reset called, returns ERROR), UTC failure path (Put still called, Reset called, OK), and unknown event handling (ERROR).
   * - statengineinitTest.cpp
     - 14
     - This test suite validates ENGAPIStatisticsEngineGetChannelLcnList, covering NULL pointer guards, zero-count rejection, unknown list-type rejection, successful retrieval for MOST_WATCHED and RECENT_WATCHED list types, error propagation from SEQUERYAPI_GetList (SESTATUS_ERROR and SESTATUS_TABLE_EMPTY), count-capping at SE_MAX_MOST_WATCHED_CHANNELS (20) and SE_MAX_RECENT_WATCHED_CHANNELS (10), SE_LIST_PARAM field verification, and active user-ID propagation into SE_LIST_PARAM.list_user_id.
   * - subscribermanagementTest.cpp
     - 18
     - This test suite covers initialization, renewal listener validation, in-flight replacement, LoginAuthority-to-activation success, HTTP retries and JSON failures, network-status reporting, and result snapshots using copied completion events dispatched outside the HTTP callback stack. Regressions verify failed event-post recovery by the next renewal request or network poll timer, single response consumption, and ERR-ACCESS-TOKEN for a missing network login token.

The campaign suite additionally includes 82 expanded promo-text integration
cases described in :doc:`cscampaign_promotext_tests`. These cover optional
schema-2 payload caching, multilingual text parsing, applicable-profile and
global-scope selection, time boundaries, malformed blocks and payload framing,
allocation failure, fixed-array capacity limits, re-population and cache replacement.

**Total AppEngine Component Test Cases: 437**

.. note::
  Totals sum the documented table rows (434 existing cases plus three new
  subscriber-management cases); the previous total of 414 understated those
  rows by 20. The default CI build uses ``dvbsimTest.cpp`` (25 tests). When
  building with ``EVOC_TARGET=ON``, ``dvbsim_newTest.cpp`` (4 tests) is used
  instead, giving a documented component total of 416 (437 - 25 + 4 = 416).

.. _appengrpc_component_l1_testcases_summary:

AppEngineRPC Component L1 Test cases Summary
--------------------------------------------------------

This section summarizes the test cases implemented in the AppEngineRPC component.

.. list-table::
   :widths: 30 15 55
   :header-rows: 1

   * - Testcase File Name
     - Test Case Count
     - Test Cases File Summary
   * - AppEngineRPCTest.cpp
     - 8
     - This test suite validates the ENGAPIDvbSimGetVODServiceGroupIDFromVODBarkerTSID and ENGAPIDvbSimClearBroadcasterNetworkTuneTimer functions from the AppEngine RPC Client module, covering NULL pointer handling, IPC serialization, server communication, success scenarios, boundary conditions, error handling, and timer management functionality.

**Total AppEngineRPC Component Test Cases: 8**

.. _appengserver_component_l1_testcases_summary:

AppEngServer Component L1 Test cases Summary
--------------------------------------------------------

This section summarizes the test cases implemented in the AppEngServer component.

.. list-table::
   :widths: 30 15 55
   :header-rows: 1

   * - Testcase File Name
     - Test Case Count
     - Test Cases File Summary
   * - dvbsimserverTest.cpp
     - 9
     - This test suite validates the ENGAPIDvbSimGetVODServiceGroupIDFromVODBarkerTSID_Stub and ENGAPIDvbSimClearBroadcasterNetworkTuneTimer_Stub functions, covering positive test scenarios with valid inputs, negative scenarios with API errors and serialization failures, boundary conditions with zero and maximum group IDs, edge cases with allocation failures and NULL message pointers, and broadcaster network tune timer clearing functionality.

**Total AppEngServer Component Test Cases: 9**

.. _cmaf_ib_component_l1_testcases_summary:

cmaf_ib Component L1 Test cases Summary
--------------------------------------------------------

This section summarizes the test cases implemented in the cmaf_ib component.

.. list-table::
   :widths: 30 15 55
   :header-rows: 1

   * - Testcase File Name
     - Test Case Count
     - Test Cases File Summary
   * - ConvivaPlatformIntegrationTest.cpp
     - 14
     - This comprehensive test suite validates ConvivaPlatform timer lifecycle management (createTimer and destroyTimer methods), focusing on multi-session heartbeat timer support for concurrent video and ad sessions. Tests cover valid parameter scenarios, multiple concurrent sessions, zero init delay, large interval values, callback invocation verification, NULL parameter handling, timer destruction, callback cessation, and full lifecycle validation. Includes Qt event loop integration with QCoreApplication initialization and uses L1_TEST_BUILD macro for test access to private methods.
   * - IVPALoggingProxyTest.cpp
     - 3
     - This test suite validates IVPALoggingProxy crash event processing functionality through indirect testing via upload flow. Tests cover crash event processing with STANDBY state filtering, STB process validation (VERIFIER, MW, NSCLIENT vs CMAF_APP), latest crash temporal selection, multiple crash scenarios with different device states, and crashEvent() signal emission verification using QSignalSpy. Validates crash log file I/O, crashInfo structure parsing, and Qt signal/slot integration for analytics reporting.
   * - ConvivaLoggingProxyTest.cpp
     - 10
     - This test suite validates ConvivaLoggingProxy::handleCrashEvent() covering all code paths: card-id presence/absence (user_id forwarded or NULL), app-version valid/null/empty (cat_set_application_info called or skipped), cat_set_application_info failure tolerance, memset_s failure tolerance, crash-event QTimer creation on first call, stop-and-restart when timer is already active, plain restart when timer exists but is inactive, and snprintf boundary conditions for app_version field (exact-max-length and overflow-truncation). Uses a combined ConvivaLoggingProxyMocks class to serve both ConvivaCCLMock and ciscosafecMock via a single _evo_moduleMocks entry.

**Total cmaf_ib Component Test Cases: 27**

.. _core_4_0_component_l1_testcases_summary:

Core_4_0 Component L1 Test cases Summary
--------------------------------------------------------

This section summarizes the test cases implemented in the Core_4_0 component.

.. list-table::
   :widths: 30 15 55
   :header-rows: 1

   * - Testcase File Name
     - Test Case Count
     - Test Case File Summary
   * - compctrlTest.cpp
     - 47
     - This test suite verifies the component control module, including actions related to component selection, enabling/disabling, CA system management, language enquiry, audio type enquiry, timeout handling, audio resource management, and callback logic.
   * - vc_vskTest.cpp
     - 99
     - This comprehensive test suite covers the voice skill management component, including skill enablement/disablement, HTTP request/response handling, MQTT notification processing, state management, error handling, memory management, RNC interaction, and access token management. Test cases are documented with "Test Case Number:" comments (TC 1-68, 83-99; note: TC 69-82 are reserved/not yet implemented).
   * - apisvmTest.cpp
     - 23
     - This test suite validates the API SVM (Service Virtualization Management) component, focusing on service status, component status retrieval, IP handler invocation, decoding component information, digital audio output preference configuration (including HDMI, PCM, AC3, AC3_PLUS formats), AUTO_EDID support scenarios, parameter validation, and comprehensive error handling.
   * - client_cfgTest.cpp
      - 40
      - This test suite verifies client configuration handling for transient lock caching, auto-standby reboot config parsing, HDMI CEC defaults, TP list app info, startup entry-point selection, PAIT entry-point name caching and fallback, tuning data caching and fallback, FP monitoring linkage type retrieval, and PAIT fetch-state reset, repeated fetch, cache reuse, and NVRAM parse-status persistence.

   * - eitsc_nqTest.cpp
     - 70
     - This test suite covers APISchGetEventInfoByEventId, APIRetrieveExtendedEventInfo, APISchEventExtendedInfo, APIGetExtendedEventInfo, APIGetEventRepeatInfo, APISignupResSetJITWindow, APISignupResSetQuickSearchInterval, DVBSI_SchEventDescription, APISchEventDescription, DVBSI_GetDVBExtendedEventInfo, APISchGetSeriesCridInfo, APISchCheckEvGroup, RepeatInfo, RecordReplayAccessInfo, SeriesInfo, LimitEventCount, APISchGridWindowEvents, APISchGridWindowEventsRequest, APIGetRecordReplayAccessInfo, APIGetRecordReplayAccessInfoEx, APISchCancelGridWindowEventsRequest, APIGetEventPropertySync, and APIGetSchEpgInformation across success, failure, null-input, and boundary scenarios. Additional tests compiled under STORE_EITSC_ONLY_IN_CDB cover corresponding CDB code paths.
   * - eitsc_tbTest.cpp
     - 27
     - This test suite validates InitEitServices (service-count thresholds and acquisition-state reset), EitscIsStateProperToScheduleSubTable (ACQUISITION and MONITORING states under dual FAST_LOAD/OFM compilation), EitscGetOpenFilterSubTable (empty list, match, no-match, and multi-entry list), EitscEnableOpenFilterAcquisition/EitscDisableOpenFilterAcquisition/EitscScheduleOpenFilterAcquisition/EitscDescheduleOpenFilterAcquisition, CheckAndNotifyFastLoadComplete (no-notification path), and EitscEnableOpenFilterMonitoring/EitscDisableOpenFilterMonitoring/EitscScheduleOpenFilterMonitoring/EitscDescheduleOpenFilterMonitoring across positive, negative, and boundary scenarios.
   * - progGridTest.cpp
     - 24
     - This test suite covers the programme grid (CDB) module, including CDB_PG_GetSearchResults (zero items, Prepare failure, BindInt64 failure), CDB_PG_StoreEvent (stmt ready, null stmt, BindInt64 failure), CDB_PG_DeleteData (exec success, exec failure, BindInt64 failure in crossover path), CDB_PG_DoVacuum (zero days, open failure), CDB_PG_DropSynopsis (DB ops success, virtual DB open failure), CDB_PG_SelectEvent (events requested, zero events, BindInt64 failure), CDB_PG_SelectEventByID (event found, zero days, BindInt64 service-index verification with CDB_EXTENDED_SERVICES_SUPPORT, BindInt64 failure returning ERROR), CDB_PG_PeriodicSeriesSearch (exec success, exec failure), and CDB_PG_ImmediateSearchSeries (valid CR_S_CRID request with BindInt binding via BindSeriesInfo, null request returning NOT_OK), exercising both positive and negative scenarios with mock DB engine operations.
   * - progGridCommonTest.cpp
     - 6
     - This test suite validates the shared programme grid common utilities, including CDB_PG_GenerateRowId (valid bit-field packing with int64_t key, all-zero boundary case, large service_ref_index=1024 validating the 11-bit field enabled by CDB_EXTENDED_SERVICES_SUPPORT) and CDB_PG_DiscardSubtableEvents (success with DBENGINE_API_BindInt64 for service index bounds plus DBENGINE_API_BindInt for remaining parameters, error propagation when DB step fails, and graceful continuation when DBENGINE_API_BindInt64 fails for FIRST_ELEMENT returning OK because Step succeeds), covering positive and negative scenarios.

**Total Core_4_0 Component Test Cases: 336**

.. _data_provider_component_l1_testcases_summary:

Data_Provider Component L1 Test cases Summary
--------------------------------------------------------

This section summarizes the test cases implemented in the Data_Provider component.

.. list-table::
   :widths: 30 15 55
   :header-rows: 1

   * - Testcase File Name
     - Test Case Count
     - Test Case File Summary
   * - service_apiTest.cpp
     - 10
     - This test suite validates the Service API, focusing on EPG service info retrieval, valid and null input handling, error handling, output parameter validation, and multiple call scenarios.

**Total Data_Provider Component Test Cases: 10**

.. _epgengine_component_l1_testcases_summary:

EpgEngine Component L1 Test cases Summary
--------------------------------------------------------

This section summarizes the test cases implemented in the EpgEngine component.

.. list-table::
   :widths: 30 15 55
   :header-rows: 1

   * - Testcase File Name
     - Test Case Count
     - Test Case File Summary
   * - natsiTest.cpp
     - 16
     - This suite covers eight NATSI_natGetSITableLoadStatus cases and eight NATSI_natGetPromoTextInfo cases for input validation, campaign text, object-reference lookup, and API error handling; one promo-text case is disabled at the shared APIMalloc mock boundary.
   * - natqrcodeTest.cpp
     - 28
     - This comprehensive test suite covers QR code request handling (8 tests), listener registration and callback management including clearing previous persist objects when re-registering for same request type (8 tests), canvas reference operations (3 tests), and shutdown procedures with various request types and listener counts including critical NatClearPersistObject behavior validation (9 tests). Includes error handling, parameter validation, boundary conditions, and edge cases.
   * - nathdmicecTest.cpp
     - 6
     - This test suite validates the native HDMI CEC JNI bridge APIs, covering enabled/disabled mappings, JNI_TRUE/JNI_FALSE conversion, setter/getter success paths, and JNI_ERROR handling on ENGAPI failures for CEC and One-Touch Play. CEC and OTP bridge functions follow the same mapping logic; each scenario pair is validated in a single test.
   * - natdiagnosticsTest.cpp
     - 22
     - This suite covers HDMI CEC, FP monitor, subscriber-management network status, and channel-segmentation diagnostics. It has 21 enabled tests and one disabled channel-segmentation success-path test due to the shared JNI helper mock boundary.
   * - natmostvieweduserdataTest.cpp
     - 15
     - This test suite validates channel-list allocation, statistics queries, cleanup on failures, most-viewed data retrieval, JNI result conversion, and invalid-input handling.
   * - natvideoguardTest.cpp
     - 10
     - This test suite validates the FP monitoring (EVOLUTION-321) additions to natvideoguard.c: ``NATVIDEOGUARD_natSetFPSanctionOSDListener`` registration/deregistration (NULL env, zero callback object, clearing a previously-persisted object, NAT_GET_OBJCLASSREF returning NULL aborting registration, successful and repeated registrations), ``NotifyJava_FPSanctionOSD`` callback invocation with and without a registered method, and ``NATVIDEOGUARD_natFPMonitorClearSanctionState`` unconditionally calling ENGAPIFPMonitorClearSanctionState with valid and NULL env.

**Total EpgEngine Component Test Cases: 95 enabled + 2 disabled (97 defined)**

.. _hdi_cdi_shim_2_0_component_l1_testcases_summary:

HDI_CDI_SHIM_2_0 Component L1 Test cases Summary
--------------------------------------------------------

This section summarizes the test cases implemented in the HDI_CDI_SHIM_2_0 component.

.. list-table::
   :widths: 30 15 55
   :header-rows: 1

   * - Testcase File Name
     - Test Case Count
     - Test Case File Summary
   * - shim_audioTest.cpp
     - 27
     - This test suite focuses on audio resource management, initialization, audio control, error handling, invalid inputs, and conditional compilation scenarios.
   * - shim_satellite_feTest.cpp
     - 6
     - This test suite covers satellite front-end initialization, tuner state management, LNB device handling, and error conditions for the HDI CDI SHIM satellite front-end module.
   * - shim_hdmiTest.cpp
     - 36
     - This test suite validates the HDMI CEC standby and stream-path handling,
       covering SHIM_hdmiCECOneTouchPlay (ON/OFF paths, STANDBY write
       success/failure including the PR #1644 fix), SHIM_hdmiCEC_standby
       (enter/exit transitions with CEC enabled/disabled),
       SHIM_hdmiCEC_reportStandbyKeytoCore (OSQPostToCore success/failure under
       the SHIM_HDMI_CEC_DISABLE_TV_STANDBY_KEY macro guard),
       SHIM_hdmiCEC_set_stream_path (cecWriteIoctl success/failure with CEC
       enabled, and CEC-disabled short-circuit path covering the
       SHIM_HDMI_CEC_DISABLE_STREAM_PATH macro guard behaviour),
       SHIM_CECSendBroadcastPowerOnCommand (ioctl success/failure), and
       HDISHIM_GetHDMICecDiagInfo (NULL struct-pointer validation returning
       PARAMETER_ERROR, valid struct returning OK, TIMEOUT and HOST_UNREACHABLE
       error paths via OneTouchPlay using the new HDMI_CEC_DIAG_OUTPUT_INFO
       struct-based API with HDMI_CEC_DIAG_WRITE_ERROR_STATUS enum values).
       TV Active Source Tracking feature (tests 26-32): SHIM_hdmiCECOneTouchPlay
       clears suppression flag when sending ACTIVE_SOURCE;
       SHIM_hdmiCEC_UpdateTvActiveSourceStatus handles ROUTING_CHANGE (0x80)
       and SET_STREAM_PATH (0x86) opcodes from TV to update the tracking flag that
       conditionally suppresses INACTIVE_SOURCE/STANDBY when STB is not the TV's
       active input. HDMI_CEC_OPCODE_ACTIVE_SOURCE (0x82) is no longer handled by
       SHIM_hdmiCEC_UpdateTvActiveSourceStatus (flag is left unchanged).
       HDMI_CEC_OPCODE_REQUEST_ACTIVE_SOURCE (0x85) received from TV is now handled
       by calling SHIM_hdmiCEC_request_active_source() which broadcasts ACTIVE_SOURCE
       to the TV, guarded by user_one_touch_play_enable (tests 33-35). Test 36
       verifies that with user_one_touch_play_enable=FALSE, OneTouchPlay(TRUE) does
       not clear the suppression flag f_hdmi_cec_tv_active_source_is_not_stb.

**Total HDI_CDI_SHIM_2_0 Component Test Cases: 69**

.. _logging_client_component_l1_testcases_summary:

logging_client Component L1 Test cases Summary
--------------------------------------------------------

This section summarizes the test cases implemented in the logging_client component.

.. list-table::
   :widths: 30 15 55
   :header-rows: 1

   * - Testcase File Name
     - Test Case Count
     - Test Cases File Summary
   * - media_event_loggerTest.cpp
     - 12
     - This test suite validates ad break event notification functions for Conviva analytics integration. Tests cover NotifyAdBreakStartEvent with various ad position types (pre-roll, mid-roll, post-roll) extracted from URL adType parameters, case-insensitive mapping, fallback logic based on start_position, NotifyAdBreakEndEvent with session termination flags, message field validation, NULL pointer handling, empty parameter scenarios, and integration with streaming session context. Includes comprehensive validation of ad metadata extraction, proper-case position mapping, and safe default handling.

**Total logging_client Component Test Cases: 12**

.. _mh_notification_services_component_l1_testcases_summary:

MH_NOTIFICATION_SERVICES Component L1 Test cases Summary
--------------------------------------------------------

This section summarizes the test cases implemented in the MH_NOTIFICATION_SERVICES component.

.. list-table::
   :widths: 30 15 55
   :header-rows: 1

   * - Testcase File Name
     - Test Case Count
     - Test Case File Summary
   * - appengtmsTest.cpp
     - 18
     - This test suite covers APPENGINE_TMS initialization, VWS event handling, WiFi status handling, Bmail status handling, Commercial Icon Info handling, error handling, and RNC interaction.
   * - clienteventlistnerTest.cpp
     - 5
     - This test suite validates event listener registration, handling of registration failures, parameter validation, and specific target ID scenarios.

**Total MH_NOTIFICATION_SERVICES Component Test Cases: 23**

.. _processes_component_l1_testcases_summary:

Processes Component L1 Test cases Summary
--------------------------------------------------------

This section summarizes the test cases implemented in the Processes component.

.. list-table::
   :widths: 30 15 55
   :header-rows: 1

   * - Testcase File Name
     - Test Case Count
     - Test Case File Summary
   * - mainTest.cpp
     - 62
     - This test suite verifies NSEventsListener_CB function, covering signal lost/lock, service list/logo updates, TDT/TOT updates, record stopped, CA status, device info, ping status, conflict events, interactive app, MGW client status, WiFi/network status, standby events, Bluetooth events, RCU OTA, signal quality/status, system/device/disk status, settings/reminder/bmail events, DCSS/network scan, CA card config, new program/provision/customer info/battery status, tune to broadcaster, QR code/watermark/VWS/commercial icon info, and negative scenarios.

**Total Processes Component Test Cases: 62**

.. _player_component_l1_testcases_summary:

player Component L1 Test cases Summary
--------------------------------------------------------

This section summarizes the test cases implemented in the player component.

.. list-table::
   :widths: 30 15 55
   :header-rows: 1

   * - Testcase File Name
     - Test Case Count
     - Test Cases File Summary
   * - uplayerTest.cpp
     - 21
     - This test suite covers player initialization (PLAYER_Init) and session management (PLAYER_StartSession, PLAYER_StopSession), including successful initialization, double initialization prevention, semaphore creation failure handling, state verification, pre-existing state cleanup, retry after failure, parameter validation for session start/stop, and various playback mode scenarios.

**Total player Component Test Cases: 21**

.. _qt_glue_component_l1_testcases_summary:

qt_glue Component L1 Test cases Summary
--------------------------------------------------------

This section summarizes the test cases implemented in the qt_glue component.

.. list-table::
   :widths: 30 15 55
   :header-rows: 1

   * - Testcase File Name
     - Test Case Count
     - Test Case File Summary
   * - EvoPlatform_apiTest.cpp
     - 36
     - This test suite validates EvoPlatform API functions, including household ID management, commercial icon info retrieval, VWS event notifications, audio resource management, battery status notifications, error handling, and edge cases.

**Total qt_glue Component Test Cases: 36**

.. _qt_plugins_component_l1_testcases_summary:

qt_plugins Component L1 Test cases Summary
--------------------------------------------------------

This section summarizes the test cases implemented in the qt_plugins component.

.. list-table::
   :widths: 30 15 55
   :header-rows: 1

   * - Testcase File Name
     - Test Case Count
     - Test Case File Summary
   * - notificationTest.cpp
     - 3
     - This test suite validates the Notification class constructor and onTransientSignalStatusChanged slot, covering valid state transitions and empty state edge cases.
   * - transient_signalstatus_notifier_implTest.cpp
     - 8
     - This test suite validates TransientSignalStatusNotifierImpl singleton behaviour, D-Bus registration, signal emission and disconnection, multiple invocations, empty string handling, and Qt Q_OBJECT class integrity.
   * - commercial_icon_infoTest.cpp
     - 6
     - This test suite validates commercial icon info retrieval, handling of successful/failed API calls, empty/max/min values, and maximum length strings.
   * - ott_bundle_infoTest.cpp
     - 6
     - This test suite validates OTT bundle info, app launch allowed/denied scenarios, denial reasons, empty app names, reporting launch failure events, and data validation.
   * - signalqualityTest.cpp
     - 4
     - This test suite validates signal quality retrieval, handling of successful/failed API calls, tuner lock status, boundary conditions, and maximum values.
   * - standbyTest.cpp
     - 12
     - This test suite validates standby functionality, autostandby settings retrieval/setting, power state management, error handling, and boundary conditions.
   * - broadcaster_network_tune_timerTest.cpp
     - 3
     - This test suite validates the BroadcasterNetworkTuneTimer clearTimer() function, verifying successful platform API invocation, multiple consecutive calls handling, and robustness/no-crash scenarios.

**Total qt_plugins Component Test Cases: 42**

.. _storage_util_component_l1_testcases_summary:

storage_util Component L1 Test cases Summary
--------------------------------------------------------

This section summarizes the test cases implemented in the storage_util component.

.. list-table::
   :widths: 30 15 55
   :header-rows: 1

   * - Testcase File Name
     - Test Case Count
     - Test Cases File Summary
   * - storage_apiTest.cpp
     - 12
     - This test suite validates STORAGE_API_GetPAITTransponderListVersionInfo and STORAGE_API_PutPAITTransponderListVersionInfo. Covers NULL-parameter negative tests, PAIT version write/read positive tests, application version write/read positive tests, parse_status and minor version write/read tests, and NVRAM failure scenarios.

**Total storage_util Component Test Cases: 12**

.. _mhc_acm_component_l1_testcases_summary:

MHC_ACM Component L1 Test cases Summary
--------------------------------------------------------

This section summarizes the MHC_ACM appstore test cases for app catalog
diagnostics and PAIT XML parsing.

.. list-table::
   :widths: 30 15 55
   :header-rows: 1

   * - Testcase File Name
     - Test Case Count
     - Test Cases File Summary
   * - appcatalogTest.cpp
     - 7
     - This test suite covers AppCatalog_GetDiagnosticsInfo(), focussing on the PR delta: CLIENT_GetTPListAppInfo() gate and ENGAPIAppBaseConvertAnsiTimeToAnsiTM() call for DDMMYYYY,HHMMSS date formatting. Includes null/zero-size negative cases, GetStoredPAITVersion failure, CLIENT_GetTPListAppInfo failure (no tplist block), storage API failure (Not Available path), full happy path with conversion success, and boundary case where conversion fails.
   * - parsepaitTest.cpp
     - 39
     - This test suite covers PAIT version-check state, stored XML FFS handling including successful XML persistence, active EPG app ID and XML storage paths, IXML node lookup, transponder name/default-index extraction, and tuning-data parsing across null, failure, empty-list, and successful cases.

**Total MHC_ACM Component Test Cases: 46**

.. _casm_component_l1_testcases_summary:

casm Component L1 Test cases Summary
----------------------------------------------

This section summarizes the test cases implemented in the casm component.

.. list-table::
   :widths: 30 15 55
   :header-rows: 1

   * - Testcase File Name
     - Test Case Count
     - Test Cases File Summary
   * - fprntTest.cpp
     - 6
     - This test suite validates ActionCasm_FP_OvertFingerprint(). Covers no-op paths when fingerprint is already displayed or preempted, CORE_PostApplicationEvent invocation under ENABLE_FP_MONITORING when OSD is full-screen (preempted result), CORE_PostApplicationEvent invocation when memory allocation fails (status stays NO_FINGERPRINT), verification that f_fp_params is copied from the supplied fp_params argument, and verification that the PL_CA_FP_MSG payload passed to CORE_PostApplicationEvent carries FP_RECEIVED as the display status.

**Total casm Component Test Cases: 6**

Total Test Case Count
---------------------
Total enabled test case count is **1251** (plus 2 disabled EpgEngine cases).

.. note::
    This includes enabled test cases from all components: AppEngine (437), AppEngineRPC (8), AppEngServer (9), cmaf_ib (27), Core_4_0 (336), Data_Provider (10), EpgEngine (95 enabled, 2 disabled), HDI_CDI_SHIM_2_0 (69), logging_client (12), MH_NOTIFICATION_SERVICES (23), MHC_ACM (46), player (21), Processes (62), qt_glue (36), qt_plugins (42), casm (6), and storage_util (12).
