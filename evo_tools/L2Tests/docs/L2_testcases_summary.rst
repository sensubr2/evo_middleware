EVO Platform L2 Test Cases Summary
===================================

This document provides a summary of the L2 (Component-Level) test cases for various components within the EVO platform.

Component Summary Table
-----------------------

The following table provides a quick overview of all components and their test results:

.. list-table::
   :widths: 20 15 15 15 15 20
   :header-rows: 1

   * - Component
     - Total Tests
     - Passed
     - Failed
     - % of Pass
     - Status
   * - AppEngine
     - 197 declarations
     - Not run
     - Not run
     - N/A
     - ⚠️ Build blocked; subscriber coverage unvalidated
   * - casm
     - 3
     - 3
     - 0
     - 100%
     - 🟢 PASS
   * - storage_util
     - 42
     - 42
     - 0
     - 100%
     - 🟢 PASS
   * - MHC_ACM
     - 61
     - 61
     - 0
     - 100%
     - 🟢 PASS
   * - HDI_CDI_SHIM_2_0
     - 7
     - 7
     - 0
     - 100%
     - 🟢 PASS
   * - StatEngine
     - 7
     - 7
     - 0
     - 100%
     - 🟢 PASS
   * - epgengine
     - 28
     - 28
     - 0
     - 100%
     - 🟢 PASS
   * - **Total**
     - **345 declarations**
     - **148 previously reported**
     - **Not assessed**
     - **N/A**
     - **⚠️ APPENGINE BUILD BLOCKED**

AppEngine counts source test declarations in the files configured by its existing
CMake target (including 30 subscriber declarations); conditional compilation may
change the executable count. Other component results above are historical and
were not rerun. Subscriber validation is blocked by missing real SafeC types and
existing header conflicts; no new passing results are asserted.

.. contents::
   :depth: 2
   :local:

.. _appengine_component_l2_testcases_summary:

AppEngine Component L2 Test cases Summary 
-------------------------------------------------------

This section summarizes the L2 component-level test cases implemented for the AppEngine component.

.. list-table::
   :widths: 30 15 55
   :header-rows: 1

   * - Testcase File Name
     - Test Case Count
     - Test Cases File Summary
   * - diagnosticsTest.cpp
      - 3
      - This L2 test suite validates the AppEngine Diagnostics module component integration. Tests cover the diagnostics reporting interface with parameter validation, valid diagnostic data retrieval, and error handling paths. All tests use EXPECT_CALL with exact .Times() counts.
   * - subscribermanagementTest.cpp
     - 30
     - Real subscription/HTTP-client integration: configuration and listener
       gates, diagnostics, cancellation/retry, public handler NULL/wrong-event
       guards, copied worker events explicitly dispatched before real timer
       work, failed-post consumption/poll replay, missing/invalid bearer tokens,
       127/128-byte activation codes and near-capacity Arabic UTF-8.
       Listener count, failure reason and full code are captured. New tests are
       unvalidated because the real AppEngine build is blocked. The 128-byte
       case checks rejection status/reason/error, not unspecified code contents
       on failure. See the component's subscriber RST for cases and rationale.
    * - videoguardTest.cpp
      - 7
      - This L2 test suite validates the AppEngine VideoGuard (conditional access) component integration. Tests cover VIDEOGUARD_Init (initialization with subscriber type configuration), VIDEOGUARD_Term (clean teardown), VIDEOGUARD_FPMonitorSanctionOSDHandler (FP sanction OSD integration), and VIDEOGUARD_ChannelChangeHandler (channel change CA state handling). All AppEngine source files compile as real code; CA-related external interfaces are mocked with exact Times() counts.
    * - fpmonitorTest.cpp
        - 46
        - This L2 test suite validates the AppEngine FP Monitor (Fingerprint Monitor) component integration using event-based API. Tests cover: 2 FPMONITOR_StartTimer tests (monitoring enabled/disabled), 2 FPMONITOR_StopTimer tests (active timer/no active timer), 2 FPMONITOR_RestartTimer tests (active timer/monitoring disabled), 8 FP_MONITOR_EVENT_NIT_RECEIVED tests (enabled monitoring, disabled NIT, runtime restart, unchanged descriptor no-op, changed enabled descriptor restart, short/full disable transitions, malformed descriptor sizes, and grouped negative runtime combinations), 3 FP_MONITOR_EVENT_OVERT_FP_RECEIVED tests (running timer restart, monitoring disabled, timer stopped no-op), 3 FP_MONITOR_EVENT_STANDBY tests (enter standby stops timer, NULL payload error, exit standby handled), 3 FP_MONITOR_EVENT_SIGNAL_STATUS tests (signal lost stops timer, NULL payload error), 6 FP_MONITOR_EVENT_CA_PROBLEM tests (card not inserted stops timer via CLIENT_GetFPMonitorCAOSDExemptionList, CLEAR message starts timer when stopped for CA problem, NULL payload error, monitoring disabled, multiple CA types in exemption list, CA exemption list configuration via mock), 1 FP_MONITOR_EVENT_PMT_UPDATE test (monitoring disabled no-op), 2 ENGAPIRegisterFPMonitorSanctionOSDHandler tests (valid callback, NULL callback), 2 ENGAPIFPMonitorClearSanctionState tests (monitoring enabled restarts timer, monitoring disabled no-op), 2 event validation tests (EVENT_NONE, invalid event type), 4 comprehensive negative scenario tests (NIT/STANDBY/SIGNAL_STATUS/CA_PROBLEM no-op paths), 3 additional CA/signal tests (signal restored no restart, CA CLEAR restart, CA exemption list updates), and 4 timer callback flow tests (MTR callback starts TT, TT callback invokes sanction handler, complete sanction flow, zero threshold time immediate sanction). Real TIMERUTIL integration via appbase.c; Core_4_0, Client_Cfg (including CLIENT_GetFPMonitorCAOSDExemptionList for CA exemption list), and storage_util external interfaces mocked with exact Times() counts. Timer callback tests use real malloc() to capture TIMER_NODE pointers for direct callback invocation.
    * - autostandbyTest.cpp
     - 5
     - This L2 test suite validates the AppEngine Auto Standby module component integration. Tests cover ENGAPIAutoStandbyInit (3 tests: settings-not-updated failure, first init with AUTO_STANDBY_DISABLED mode when CE reboot config fails, already-initialised early-return) and AUTOSTANDBY_HandleCAEvents (2 tests: CE bit unchanged no-op, multiple consecutive calls). AppEngine-internal functions (ReadCEBitValue, PMMSetCEScheduleRebootEnabled, APPBASE_*) run as real compiled code; Client_AutoStandRebootConfig and CLIENT_getActionDelayDuration are mocked with exact Times() counts.
   * - systemTest.cpp
     - 17
     - This L2 test suite validates AppEngine system integration in ``system.c``. Tests cover 5 ``SYSTEM_HDMIEventHandler`` HDMI-disconnect cases (CEC-enabled standby suppression, CEC-disabled notify path, CEC-enabled normal-mode notify path, CEC-settings read failure, and operating-mode read failure) plus 12 ``SYSTEM_KeyHandler`` cases across mute, volume up, and volume down. Key-handler coverage validates normal-mode behaviour, standby suppression, sanction-applied suppression, and sanction-cleared recovery using real FP-monitor sanction state transitions via ``FPMONITOR_HandleEvent``, timer callback flow, and ``ENGAPIFPMonitorClearSanctionState``.
   * - AppEngineTest.cpp
     - 15
     - This L2 test suite validates the AppEngine URCM (Unified Resource Conflict Manager) component integration with comprehensive positive and negative test cases. Tests cover: 3 module initialization tests (successful init, URCM_Init failure, URCM_RegisterImmConflictListener failure), 5 conflict checking tests (NULL parameter validation, valid parameters, backend failure, memory allocation failure), 5 conflict resolution tests (NULL parameter validation, valid parameters, backend failure, memory allocation failure), and 2 callback registration tests. All tests use EXPECT_CALL mock setup per test and EXPECT_EQ with specific expected values following L2 best practices.
   * - pmmTest.cpp
     - 13
     - This L2 test suite validates the AppEngine PMM (Power Management Module) component integration. Tests cover: 3 handler-registration tests for ENGAPIPMMRegisterCEScheduleRebootHandler (valid callback, NULL callback, re-register), 3 negative tests for ENGAPIPMMControlCEScheduleReboot without a pending confirmation (REBOOT_NOW, POSTPONE, INVALID action), and 7 PMM_Init integration tests (NORMAL_MODE with client-cfg failure, NORMAL_MODE with GetStartupOperatingMode failure, NORMAL_MODE with client-cfg OK triggering standby-reboot timer, STANDBY_MODE with client-cfg failure, STANDBY_MODE with client-cfg OK, STANDBY_MODE with last-tuned channel in NVRAM, SetSTBOperatingMode failure). All tests use EXPECT_CALL with exact .Times() counts and EXPECT_EQ with specific expected values.
   * - mhcclientTest.cpp
     - 4
     - This L2 test suite validates the AppEngine MHC client component integration for MHCCLIENT_EventHandler(). Tests cover: NULL payload handling (ERROR, no API calls), valid payload with Get success (full Get/Put/Reset path with real UTC time, OK), Get failure path (Put and ResetSettings NOT called, ERROR), and unknown event handling (ERROR). STORAGE_API_* functions are mocked; ENGAPIAppBaseGetCurrentUTCTimeAsLong() runs as real code.
   * - commercialiconTest.cpp
     - 52
     - This L2 test suite validates the AppEngine Commercial Icon module component integration. Tests cover: 9 COMMERCIAL_ICON_Init tests (client config failure, handler registration failure, happy path, strncpy_s failures, file extension updates, real use-case data, max values, get all active filenames error, successful update), 7 COMMERCIAL_ICON_EventHandler tests (send notification event, unhandled event, NWM connectivity events for connected/disconnected/non-commercial states, CA property read failure, NULL payload, fetch icon file event, file not found), 8 COMMERCIAL_ICON_ProcessNewBAT tests (not DTH, linkage type zero, not commercial STB, CA property read failure, BAT linkage failure, private data/descriptor length mismatches, no data changed, data changed), 9 COMMERCIAL_ICON_HandleCAEvents tests (not DTH, linkage type zero, not commercial STB, BAT linkage failure, private data/descriptor length mismatches, data changed, no data changed, connected mode fetch rule file, connected mode icon file complete), 3 ENGAPISystemGetCommercialIconInfo tests (NULL input, APIStrCpy failure, valid output), 2 COMMERCIAL_ICON_HandleServiceLogoUpdate tests (invalid service ref, valid service ref logo fetch), 6 HTTP async callback tests (end-to-end positive/negative for write/async callbacks, fetch icon file callbacks, header/write/async errors), and 3 additional tests (async notification download failed, timer callback file not found, init registers connection status handler). All tests use EXPECT_CALL with exact .Times() counts and EXPECT_EQ with specific expected values.

**Total AppEngine Component Test Cases: 135**

**Detailed Documentation:**

For detailed test case information, build configuration, test execution results, and coverage analysis, see:

- Component Overview: ``evo_tools/L2Tests/tests/AppEngine/docs/index.rst``
- Detailed Test Cases: ``evo_tools/L2Tests/tests/AppEngine/docs/AppEngine_testcases_summary.rst``

.. _casm_component_l2_testcases_summary:

casm Component L2 Test cases Summary 
-------------------------------------------------------

This section summarizes the L2 component-level test cases implemented for the casm component.

.. list-table::
   :widths: 30 15 55
   :header-rows: 1

   * - Testcase File Name
     - Test Case Count
     - Test Cases File Summary
   * - casmTest.cpp
     - 3
     - This L2 test suite validates the casm (CA Service Manager) component integration for initialization functions. Tests cover: CA_Initialise with CA_WRAPPER_V_1_0 version (creates CA semaphore via OSSemCreate, starts CASM task via OSAddTask, returns NOT_OK when verifier init fails with ca_version set to 0), CA_Initialise with invalid core version (skips initialization, returns NOT_OK with ca_version unchanged), and CASM_TimeAvailable (posts CA_EV_TDT_AVAILABLE event to CASM_EV_QUEUE via OSQEasyPost with OSGetTaskID for source task). All casm source files from init.c are compiled as real code; Core_4_0 (OS queue/task APIs) and ucos_wrap (semaphore APIs) are mocked with exact Times() counts.

**Total casm Component Test Cases: 3**

**Detailed Documentation:**

For detailed test case information, build configuration, test execution results, and coverage analysis, see:

- Component Tests: ``evo_tools/L2Tests/tests/casm/casmTest.cpp``

.. _storage_util_component_l2_testcases_summary:

storage_util Component L2 Test cases Summary 
-------------------------------------------------------

This section summarizes the L2 component-level test cases implemented for the storage_util component.

.. list-table::
   :widths: 30 15 55
   :header-rows: 1

   * - Testcase File Name
     - Test Case Count
     - Test Cases File Summary
   * - storage_utilTest.cpp
     - 42
     - This L2 test suite validates the storage_util component integration with NVRAM subsystem using comprehensive positive and negative test cases. Tests cover: 9 STORAGE_API_GetHDSettings tests (NULL pointer, valid NVRAM data, backend errors, multiple calls, size validation), 2 NVRAM_NvRamInit tests (test infrastructure, comprehensive client configuration), 2 STORAGE_API_SetConfigParams tests (invalid config mask, valid software ID), 5 STORAGE_API_GetVersionInfo tests (NULL parameters, valid parameters, NVRAM read failure, successful read with proper initialization, multiple calls with consistent results), 6 NVRAM_PutNvHeaderInfo tests (NULL pointer, valid header, write failure, multiple versions, consecutive calls, request failure), 5 STORAGE_API_GetGeneralSettings tests (NULL pointer validation, valid NVRAM data retrieval, backend read error, multiple consecutive calls, NVRAM request failure), 6 STORAGE_API_PutGeneralSettings tests (NULL pointer validation, valid NVRAM data write, backend write error, multiple consecutive calls, Put-Get integration test, NVRAM request failure), 3 STORAGE_API_GetPAITTransponderListVersionInfo tests (NULL pointer, valid parameters, NVRAM read failure), 3 STORAGE_API_PutPAITTransponderListVersionInfo tests (NULL pointer, write versions, NVRAM write failure), and multi-mock infrastructure validation. All tests use EXPECT_CALL mock setup per test and EXPECT_EQ with specific expected values following L2 best practices.

**Total storage_util Component Test Cases: 42**

**Detailed Documentation:**

For detailed test case information, build configuration, test execution results, and coverage analysis, see:

- Component Overview: ``evo_tools/L2Tests/tests/storage_util/docs/index.rst``
- Detailed Test Cases: ``evo_tools/L2Tests/tests/storage_util/docs/storage_util_testcases_summary.rst``

.. _mhc_acm_component_l2_testcases_summary:

MHC_ACM Component L2 Test cases Summary
-------------------------------------------------------

This section summarizes the L2 component-level test cases implemented for the MHC_ACM appstore component.

.. list-table::
   :widths: 30 15 55
   :header-rows: 1

   * - Testcase File Name
     - Test Case Count
     - Test Cases File Summary
   * - MHC_ACMTest.cpp
     - 0
     - Shared fixture implementation (MultiMock, SetUp/TearDown). Contains no TEST_F definitions — all test cases live in per-source-file test files.
   * - downloadmanagerTest.cpp
     - 4
     - Tests for ``downloadmanager.c``. Covers ``DownloadManager_SetEventHandler`` (valid handler, NULL handler) and ``DownloadManager_SetComponetHandler`` (valid handler, NULL handler). No external API calls are needed — the functions perform pure state assignment.
   * - appcatalogTest.cpp
     - 20
     - Tests for ``appcatalog.c``. Covers ``AppCatalog_Create`` (zero sources, APIMalloc failures, success), ``AppCatalog_Destroy`` (NULL guard and successful cleanup), ``AppCatalog_SetEventHandler`` registration, and the PAIT query APIs with positive and negative scenarios. Positive PAIT cases extract four independent transponders' fixed-width names and all seven tuning fields per record, and preserve default index zero through the real parser paths.
   * - parsepaitTest.cpp
     - 26
     - Tests for ``parsepait.c``. Covers stored PAIT version/XML loading, application list/descriptor and XML document processing, plus transponder tuning data, names, and default-index extraction with positive and negative scenarios.
   * - acmpaitdataTest.cpp
     - 11
     - Tests for ``acmpaitdata.c``. Covers negative parameter/load/allocation cases and successful extraction of four independent transponders' tuning data and entry-point names, plus the default index, through the real AppCatalog and PAIT parser paths.

**Total MHC_ACM Component Test Cases: 61**
**Detailed Documentation:**

For detailed test case information, build configuration, test execution results, and coverage analysis, see:

- Detailed Test Cases: ``evo_tools/L2Tests/tests/MHC_ACM/docs/MHC_ACM_L2_testcases.rst``
- Per-source-file test suites: ``downloadmanagerTest.cpp``, ``appcatalogTest.cpp``, ``parsepaitTest.cpp``, ``acmpaitdataTest.cpp``

.. _hdi_cdi_shim_2_0_component_l2_testcases_summary:

HDI_CDI_SHIM_2_0 Component L2 Test cases Summary
-------------------------------------------------------

This section summarizes the L2 component-level test cases implemented for the HDI_CDI_SHIM_2_0 (SHIM 2.0) component.

.. list-table::
   :widths: 30 15 55
   :header-rows: 1

   * - Testcase File Name
     - Test Case Count
     - Test Cases File Summary
   * - HDI_CDI_SHIM_2_0Test.cpp
     - 7
     - This L2 test suite validates the HDI_CDI_SHIM_2_0 shim_init component integration. ``shim_init.c`` is compiled as real code; all external sub-system init functions and power-control outputs are resolved via minimal C stubs. Tests cover: HDIInit null-pointer guard (PARAMETER_ERROR), HDIInit valid-pointer full-init path (NOT_OK, f_operatingMode set to STANDBY_MODE by SystemInit), HDISetOperatingMode for NORMAL_MODE (f_operatingMode updated), STANDBY_MODE (f_operatingMode updated), PASSIVE_STANDBY_MODE (IsBoxWakupFromPstandbySuspend set to TRUE), SHUTDOWN_MODE (NOT_OK returned), and an invalid mode value (PARAMETER_ERROR, f_operatingMode unchanged). All tests use EXPECT_EQ with specific expected values.

**Total HDI_CDI_SHIM_2_0 Component Test Cases: 7**

**Detailed Documentation:**

For detailed test case information, build configuration, test execution results, and coverage analysis, see:

- Detailed Test Cases: ``evo_tools/L2Tests/tests/HDI_CDI_SHIM_2_0/docs/HDI_CDI_SHIM_2_0_L2_testcases.rst``

.. _epgengine_component_l2_testcases_summary:

epgengine Component L2 Test cases Summary
-------------------------------------------------------

This section summarizes the L2 component-level test cases implemented for the epgengine component.

.. list-table::
   :widths: 30 15 55
   :header-rows: 1

   * - Testcase File Name
     - Test Case Count
     - Test Cases File Summary
   * - epgengineTest.cpp
     - 28
     - This L2 test suite validates the epgengine JNI bridge framework with
       nathdmicec.c, natvideoguard.c, natdiagnostics.c, and epgengver.c compiled
       as real code. AppEngineCommonMock supplies the external ENGAPI HDMI CEC,
       VideoGuard, and primary-context APIs, while epgengineCommonMock supplies
       the external NATLOCATOR and Java* helper APIs referenced from non-compiled
       epgengine sources. Hardcopy stub headers (nat.h, jni.h,
       natvideoguard_stub.h, natdiagnostics_stub.h, version.h) replace missing
       platform-generated headers. Tests cover 9 HDMI CEC JNI bridge scenarios,
       2 epgengver accessor checks, and 17 VideoGuard JNI bridge scenarios
       including card activation, smart-card status, bouquet ID, currency ID,
       XTV support, third-party FTA subscription status, and current CA status.
       All tests use exact EXPECT_CALL Times(n) counts and specific EXPECT_EQ
       assertions.

**Total epgengine Component Test Cases: 28**

**Detailed Documentation:**

For detailed test case information, build configuration, test execution results, and coverage analysis, see:

- Detailed Test Cases: ``evo_tools/L2Tests/tests/epgengine/docs/epgengine_L2_testcases.rst``

.. _statengine_component_l2_testcases_summary:

StatEngine Component L2 Test cases Summary
-------------------------------------------------------

This section summarizes the L2 component-level test cases implemented for the StatEngine (Statistics Engine) component.

.. list-table::
   :widths: 30 15 55
   :header-rows: 1

   * - Testcase File Name
     - Test Case Count
     - Test Cases File Summary
   * - StatEngineTest.cpp
     - 7
     - This L2 test suite validates the StatEngine client registration and notification subsystem (seinit.c). All StatEngine source files (secore.c, sepersistentstore.c, sehpquery.c, senvramservices.c, seffsservices.c, setimer.c, sefeeder.c, seinit.c, sedbm.c, sequery.c, seconfig.c, seutil.c, feed.c) are compiled as real code. Tests cover: SEINIT_AddClient (NULL client_params, NULL handle, and valid registration), SEINIT_RemoveClient (valid handle after registration, out-of-range handle), and SEINIT_NotifyClient (zero event rejection, valid event with empty client list). External NVRAM and OS API functions are mocked via Core_4_0CommonMock and ucos_wrapCommonMock. All tests use EXPECT_CALL mock setup per test and EXPECT_EQ with specific expected values following L2 best practices.

**Total StatEngine Component Test Cases: 7**

**Detailed Documentation:**

For detailed test case information, build configuration, test execution results, and coverage analysis, see:

- Detailed Test Cases: ``evo_tools/L2Tests/tests/StatEngine/docs/StatEngine_L2_testcases.rst``
