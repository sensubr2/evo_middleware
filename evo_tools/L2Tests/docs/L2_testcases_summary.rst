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
     - 63
     - 63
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
     - 14
     - 14
     - 0
     - 100%
     - 🟢 PASS
   * - **Total**
     - **119**
     - **119**
     - **0**
     - **100%**
     - **🟢 ALL PASSING**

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
    * - videoguardTest.cpp
      - 7
      - This L2 test suite validates the AppEngine VideoGuard (conditional access) component integration. Tests cover VIDEOGUARD_Init (initialization with subscriber type configuration), VIDEOGUARD_Term (clean teardown), VIDEOGUARD_FPMonitorSanctionOSDHandler (FP sanction OSD integration), and VIDEOGUARD_ChannelChangeHandler (channel change CA state handling). All AppEngine source files compile as real code; CA-related external interfaces are mocked with exact Times() counts.
    * - fpmonitorTest.cpp
      - 13
      - This L2 test suite validates the AppEngine FP Monitor (Fingerprint Monitor) component integration across all 7 public APIs. Tests cover: FPMONITOR_InitiateFPMonitor (3 tests: enabled NIT data, disabled NIT data, NIT read error), FPMONITOR_StartTimer (2 tests: monitoring enabled/disabled), FPMONITOR_StopTimer (1 test: active timer cleanup), FPMONITOR_RestartTimer (2 tests: enabled/disabled), FPMonitor_HandleOvertFPReceived (3 tests: no sanction applied, sanction APPLIED via MTR+TT timer callback chain, monitoring disabled), EPGAPIRegisterFPMonitorSanctionOSDHandler (1 test: handler registration), ENGAPIFPMonitorClearSanctionState (1 test: full teardown). Real TIMERUTIL integration via appbase.c; Core_4_0, Client_Cfg, and storage_util external interfaces mocked with exact Times() counts.
    * - autostandbyTest.cpp
     - 5
     - This L2 test suite validates the AppEngine Auto Standby module component integration. Tests cover ENGAPIAutoStandbyInit (3 tests: settings-not-updated failure, first init with AUTO_STANDBY_DISABLED mode when CE reboot config fails, already-initialised early-return) and AUTOSTANDBY_HandleCAEvents (2 tests: CE bit unchanged no-op, multiple consecutive calls). AppEngine-internal functions (ReadCEBitValue, PMMSetCEScheduleRebootEnabled, APPBASE_*) run as real compiled code; Client_AutoStandRebootConfig and CLIENT_getActionDelayDuration are mocked with exact Times() counts.
   * - AppEngineTest.cpp
     - 15
     - This L2 test suite validates the AppEngine URCM (Unified Resource Conflict Manager) component integration with comprehensive positive and negative test cases. Tests cover: 3 module initialization tests (successful init, URCM_Init failure, URCM_RegisterImmConflictListener failure), 5 conflict checking tests (NULL parameter validation, valid parameters, backend failure, memory allocation failure), 5 conflict resolution tests (NULL parameter validation, valid parameters, backend failure, memory allocation failure), and 2 callback registration tests. All tests use EXPECT_CALL mock setup per test and EXPECT_EQ with specific expected values following L2 best practices.
   * - pmmTest.cpp
     - 13
     - This L2 test suite validates the AppEngine PMM (Power Management Module) component integration. Tests cover: 3 handler-registration tests for ENGAPIPMMRegisterCEScheduleRebootHandler (valid callback, NULL callback, re-register), 3 negative tests for ENGAPIPMMControlCEScheduleReboot without a pending confirmation (REBOOT_NOW, POSTPONE, INVALID action), and 7 PMM_Init integration tests (NORMAL_MODE with client-cfg failure, NORMAL_MODE with GetStartupOperatingMode failure, NORMAL_MODE with client-cfg OK triggering standby-reboot timer, STANDBY_MODE with client-cfg failure, STANDBY_MODE with client-cfg OK, STANDBY_MODE with last-tuned channel in NVRAM, SetSTBOperatingMode failure). All tests use EXPECT_CALL with exact .Times() counts and EXPECT_EQ with specific expected values.
   * - mhcclientTest.cpp
     - 4
     - This L2 test suite validates the AppEngine MHC client component integration for MHCCLIENT_EventHandler(). Tests cover: NULL payload handling (ERROR, no API calls), valid payload with Get success (full Get/Put/Reset path with real UTC time, OK), Get failure path (Put and ResetSettings NOT called, ERROR), and unknown event handling (ERROR). STORAGE_API_* functions are mocked; ENGAPIAppBaseGetCurrentUTCTimeAsLong() runs as real code.
   * - csprofileTest.cpp
     - 3
     - This L2 test suite validates the AppEngine channel segmentation profile component integration. Tests cover CSPROFILE_HandleStbAttributeUpdate (card-not-ready early exit for ZIP_CODE, BOUQUET_ID, and BITNUMBEROR attributes) and CSPROFILE_GenerateProfileIdList (graceful handling when profile file is not available in the L2 environment). AppEngine-internal functions (ENGAPIVideoguardGetCardStatus, TIMEUTIL_*, APPBASE_*) run as real compiled code; storage_util external interfaces are mocked with exact Times() counts.

**Total AppEngine Component Test Cases: 63**

**Detailed Documentation:**

For detailed test case information, build configuration, test execution results, and coverage analysis, see:

- Component Overview: ``evo_tools/L2Tests/tests/AppEngine/docs/index.rst``
- Detailed Test Cases: ``evo_tools/L2Tests/tests/AppEngine/docs/AppEngine_testcases_summary.rst``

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
     - 14
     - This L2 test suite validates the MHC_ACM appstore component integration. All appstore source files (appcatalog.c, appinfo.c, manifest.c, downloadmanager.c, dsmccdatasource.c, localdatasource.c, serviceaccesslayer.c, httpdatasource.c, parsepait.c, acmpaitdata.c) are compiled as real code. Tests cover: DownloadManager handler registration (valid handler, NULL handler, component handler), AppCatalog_Create (zero sources, APIMalloc failures, success), AppCatalog_Destroy NULL guard, AppCatalog_SetEventHandler registration, and PAIT parsing/storage (GetStoredPAITVersion guards/failure/success paths and ProcessPAITXMLVersion version extraction).

**Total MHC_ACM Component Test Cases: 14**
**Detailed Documentation:**

For detailed test case information, build configuration, test execution results, and coverage analysis, see:

- Detailed Test Cases: ``evo_tools/L2Tests/tests/MHC_ACM/docs/MHC_ACM_L2_testcases.rst``
