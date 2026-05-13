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
     - 203
   * - AppEngineRPC
     - 8
   * - AppEngServer
     - 9
   * - cmaf_ib
     - 27
   * - Core_4_0
     - 274
   * - Data_Provider
     - 10
   * - EpgEngine
     - 47
   * - HDI_CDI_SHIM_2_0
     - 61
   * - logging_client
     - 12
   * - MH_NOTIFICATION_SERVICES
     - 39
   * - Processes
     - 61
   * - player
     - 9
   * - qt_glue
     - 30
   * - qt_plugins
     - 31
   * - storage_util
     - 6
   * - **Total**
     - **827**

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
     - 9
     - This test suite targets channel segmentation profile generation, covering profile data handling, STB attribute population, profile matching logic, error handling, and NVRAM interaction.
   * - dvbsimTest.cpp
     - 18
     - This test suite validates SI table load status management, initialization and retrieval, error handling, boundary conditions, and interaction with SDBM.
   * - dvbsim_newTest.cpp
     - 4
     - This test suite focuses on BAT update processing, error handling, broadcaster list update, and integration with other components.
   * - owrparserTest.cpp
     - 8
     - This test suite targets the OWRParser, covering memory allocation, SE query API interaction, filtering logic, output count management, and resource management.
   * - epgadsTest.cpp
     - 49
     - This test suite covers the EPG advertisements module, including initialization, ad data processing, NVRAM operations, error handling, callback mechanisms, timer management, and integration with various platform APIs for ad content management and delivery.
   * - pmmTest.cpp
     - 14
     - This test suite validates the PMM CE schedule reboot functionality, covering handler registration, reboot-now and postpone scenarios with confirmation-pending guard, RestoreLastTuneChannelIfPresent success and failure paths, AutoStandbyRebootInit CE timer setup, and MinimumBoxUpRunTimeTimerCallback operating-period and random-delay timer logic.
   * - hdmicecTest.cpp
     - 7
     - This test suite covers HDMI CEC initialization, cached getter/setter behavior, NVRAM synchronization, error handling for storage failures, NULL pointer validation, and One-Touch Play state handling.

**Total AppEngine Component Test Cases: 203**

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
     - 94
     - This comprehensive test suite covers the voice skill management component, including skill enablement/disablement, HTTP request/response handling, MQTT notification processing, state management, error handling, memory management, RNC interaction, and access token management.
   * - apisvmTest.cpp
     - 23
     - This test suite validates the API SVM (Service Virtualization Management) component, focusing on service status, component status retrieval, IP handler invocation, decoding component information, digital audio output preference configuration (including HDMI, PCM, AC3, AC3_PLUS formats), AUTO_EDID support scenarios, parameter validation, and comprehensive error handling.
   * - client_cfgTest.cpp
     - 8
     - This test suite verifies client configuration handling for transient lock caching, auto-standby reboot config parsing (mandatory/optional fields), HDMI CEC default configuration retrieval including NULL pointer validation and repeated-call consistency, and CLIENT_GetTPListAppInfo (valid pointer populates app_type and app_id from compile-time macro, and NULL pointer error handling).

   * - eitsc_nqTest.cpp
     - 71
     - This test suite covers APISchGetEventInfoByEventId, APIRetrieveExtendedEventInfo, APISchEventExtendedInfo, APIGetExtendedEventInfo, APIGetEventRepeatInfo, APISignupResSetJITWindow, APISignupResSetQuickSearchInterval, DVBSI_SchEventDescription, APISchEventDescription, DVBSI_GetDVBExtendedEventInfo, APISchGetSeriesCridInfo, APISchCheckEvGroup, RepeatInfo, RecordReplayAccessInfo, SeriesInfo, LimitEventCount, APISchGridWindowEvents, APISchGridWindowEventsRequest, APIGetRecordReplayAccessInfo, APIGetRecordReplayAccessInfoEx, APISchCancelGridWindowEventsRequest, APIGetEventPropertySync, and APIGetSchEpgInformation across success, failure, null-input, and boundary scenarios. Additional tests compiled under STORE_EITSC_ONLY_IN_CDB cover corresponding CDB code paths.
   * - eitsc_tbTest.cpp
     - 31
     - This test suite validates InitEitServices (service-count thresholds and acquisition-state reset), EitscIsStateProperToScheduleSubTable (ACQUISITION and MONITORING states under dual FAST_LOAD/OFM compilation), EitscGetOpenFilterSubTable (empty list, match, no-match, and multi-entry list), EitscEnableOpenFilterAcquisition/EitscDisableOpenFilterAcquisition/EitscScheduleOpenFilterAcquisition/EitscDescheduleOpenFilterAcquisition, CheckAndNotifyFastLoadComplete (wait/notify flags, config failures, days-mismatch), and EitscEnableOpenFilterMonitoring/EitscDisableOpenFilterMonitoring/EitscScheduleOpenFilterMonitoring/EitscDescheduleOpenFilterMonitoring across positive, negative, and boundary scenarios.

**Total Core_4_0 Component Test Cases: 274**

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
     - 8
     - This test suite validates the NATSI_natGetSITableLoadStatus function, covering table load status verification, API interaction, error handling, JNI environment handling, input validation, and multiple call scenarios.
   * - natqrcodeTest.cpp
     - 28
     - This comprehensive test suite covers QR code request handling (8 tests), listener registration and callback management including clearing previous persist objects when re-registering for same request type (8 tests), canvas reference operations (3 tests), and shutdown procedures with various request types and listener counts including critical NatClearPersistObject behavior validation (9 tests). Includes error handling, parameter validation, boundary conditions, and edge cases.
   * - nathdmicecTest.cpp
      - 6
      - This test suite validates the native HDMI CEC JNI bridge APIs, covering enabled/disabled mappings, JNI_TRUE/JNI_FALSE conversion, setter/getter success paths, and JNI_ERROR handling on ENGAPI failures for CEC and One-Touch Play. CEC and OTP bridge functions follow the same mapping logic; each scenario pair is validated in a single test.
   * - natdiagnosticsTest.cpp
      - 5
      - This test suite validates HDMI CEC diagnostics JNI plumbing in ``natGetHDMICECDiagInfo``: NULL ``env`` and NULL Java object guards, ENGAPI failure handling, NULL object reference handling after ``NatGetObjRef``, and success-path mapping of ``cec_opcode`` and ``cec_write_error_status`` into Java long fields.

**Total EpgEngine Component Test Cases: 47**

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
     - 10
     - This test suite covers satellite front-end initialization, tuner state management, LNB device handling, and error conditions for the HDI CDI SHIM satellite front-end module.
   * - shim_hdmiTest.cpp
     - 24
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

**Total HDI_CDI_SHIM_2_0 Component Test Cases: 61**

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
     - 34
     - This test suite covers APPENGINE_TMS initialization, VWS event handling, WiFi status handling, Bmail status handling, Commercial Icon Info handling, error handling, and RNC interaction.
   * - clienteventlistenerTest.cpp
     - 5
     - This test suite validates event listener registration, handling of registration failures, parameter validation, and specific target ID scenarios.

**Total MH_NOTIFICATION_SERVICES Component Test Cases: 39**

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
     - 3
     - This test suite validates the PLAYER_StartSession function, focusing on basic parameter validation and error condition handling. Tests cover NULL handle pointer scenarios, empty content ID handling, and various context ID validation including boundary conditions. The test fixture initializes the unified player structure to simulate PLAYER_Init() state and configures plugin information for HDDPLAY session type.

**Total player Component Test Cases: 3**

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
     - 61
     - This test suite verifies NSEventsListener_CB function, covering signal lost/lock, service list/logo updates, TDT/TOT updates, record stopped, CA status, device info, ping status, conflict events, interactive app, MGW client status, WiFi/network status, standby events, Bluetooth events, RCU OTA, signal quality/status, system/device/disk status, settings/reminder/bmail events, DCSS/network scan, CA card config, new program/provision/customer info/battery status, tune to broadcaster, QR code/watermark/VWS/commercial icon info, and negative scenarios.

**Total Processes Component Test Cases: 61**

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
     - 9
     - This test suite covers player initialization (PLAYER_Init) and session management (PLAYER_StartSession), including successful initialization, double initialization prevention, semaphore creation failure handling, state verification, pre-existing state cleanup, retry after failure, and basic parameter validation for session start.

**Total player Component Test Cases: 9**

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
     - 30
     - This test suite validates EvoPlatform API functions, including household ID management, commercial icon info retrieval, VWS event notifications, audio resource management, battery status notifications, error handling, and edge cases.

**Total qt_glue Component Test Cases: 30**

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

**Total qt_plugins Component Test Cases: 31**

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
     - 6
     - This test suite validates STORAGE_API_GetPAITTransponderListVersionInfo and STORAGE_API_PutPAITTransponderListVersionInfo, covering NULL-parameter negative tests, PAIT version write/read positive tests, and application version write/read positive tests. All NVRAM_* functions are provided by storage_apiNvramMock (via storage_apiMock.cpp); NvReset_*, NvRecover_*, STORAGECONFIG_*, and FFSINF* function stubs (for example, FFSINFDelete) are in mocks/storage_util/nvram_extra_stubs.c. SafeC symbols are resolved by mocks/ciscosafec/ciscosafecMock.cpp via the ciscosafecMock base class inherited by storage_apiNvramMock.

**Total storage_util Component Test Cases: 6**

Total Test Case Count
---------------------
Total test case count is **827**.

.. note::
   This includes test cases from all components: AppEngine (203), AppEngineRPC (8), AppEngServer (9), cmaf_ib (27), Core_4_0 (274), Data_Provider (10), EpgEngine (47), HDI_CDI_SHIM_2_0 (61), logging_client (12), MH_NOTIFICATION_SERVICES (39), player (9), Processes (61), qt_glue (30), qt_plugins (31), and storage_util (6).
