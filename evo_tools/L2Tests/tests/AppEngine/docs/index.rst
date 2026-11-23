AppEngine L2 Test Documentation
===================================

This directory contains L2 component-level test documentation for the AppEngine component.

Overview
========

The AppEngine component provides application engine functionality, subscription renewal and network status reporting, and Unified Resource Conflict Manager (URCM) integration for the EVO middleware platform. L2 tests validate the integration of these APIs with their component implementations and external service boundaries.

**Key Integration Paths Tested:**

- APPURCM API layer → URCM subsystem (implementation layer)
- Subscription-management API → configuration and HTTP client
- Parameter validation at API boundary  
- Error propagation from URCM layer to API layer
- Memory handling and cache management across component layers
- Callback registration and event handling

Test Files
==========

The following test files are included in this component:

.. list-table::
   :widths: 30 70
   :header-rows: 1

   * - Test File
     - Description
   * - autostandbyTest.cpp
     - L2 component integration tests for ENGAPIAutoStandbyInit and AUTOSTANDBY_HandleCAEvents (5 test cases). Covers: first-call failure when settings not updated (1 negative), successful init in DISABLED mode (1 positive), already-initialised early-return (1 positive), CE bit unchanged no-op (1 positive), and multiple-call stability (1 positive). AppEngine-internal functions (ReadCEBitValue, PMMSetCEScheduleRebootEnabled, APPBASE_*) run as real compiled code; only Client_AutoStandRebootConfig and CLIENT_getActionDelayDuration are mocked.
   * - AppEngineTest.cpp
     - L2 component integration tests for URCM (Unified Resource Conflict Manager) APIs with comprehensive positive and negative test coverage. Tests include: Module initialization (APPURCM_Init with 3 test cases), conflict checking (ENGAPIURCMCheckConflict with 5 test cases), conflict resolution (ENGAPIURCMResolveConflict with 5 test cases), and callback registration (2 test cases). All tests use real URCM implementation with EXPECT_CALL per-test mock setup and EXPECT_EQ assertions with specific expected values.
   * - mhcclientTest.cpp
     - L2 component integration tests for MHCCLIENT_EventHandler() covering the AP_EV_MHC_CLIENT_TPLIST_VERSION_CHANGED event path. 4 test cases: NULL payload guard (ERROR, no API calls), valid payload with Get success (full Get/Put/Reset sequence with real UTC time, OK), Get failure path (Put and ResetSettings NOT called, ERROR), and unknown event handling (ERROR). STORAGE_API_* functions mocked via storage_utilCommonMock; ENGAPIAppBaseGetCurrentUTCTimeAsLong() runs as real code.
   * - subscribermanagementTest.cpp
     - 30 subscription-management cases: listener/configuration gates,
       diagnostics, cancellation/retry, explicitly copied worker events
       dispatched through public handlers to real timers, lost-post recovery,
       bearer validation, 127/128-byte codes and near-capacity Arabic UTF-8.
       Local build/runtime validation is blocked by existing dependencies.

Test Coverage
=============

The L2 test suite for this component provides comprehensive positive and negative test coverage:

- **API Layer Testing**: Parameter validation (NULL pointer checks), API function availability, return value consistency with specific expected values (EXPECT_EQ assertions)
- **Negative Testing (14 tests)**: NULL pointer validation, URCM initialization failures, backend check/resolve errors, memory allocation failures, and subscription-management listener/configuration failures
- **Positive Testing (10 tests)**: Successful module initialization, valid conflict checking, valid conflict resolution, callback registration, initial diagnostics retrieval, configured request dispatch, and completed callback flows
- **Integration Testing**: APPURCM API → URCM layer integration with real component code, data flow through component layers, error propagation from URCM mocks to API, URCM mock interactions (URCM_Init, URCM_RegisterImmConflictListener, URCM_CheckConflict, URCM_ResolveConflict)
- **Backend Error Handling**: Testing error scenarios when URCM operations fail  
- **Robustness Testing**: Memory allocation failures, backend error scenarios, no-crash validation, state management across calls
- **Callback Management**: Testing registration of immediate conflict listeners and action response listeners
- **Subscription Management**: Testing renewal listener/configuration gates, request cancellation and stale callbacks, retry replacement, network-report configuration and transport failures, a successful two-step report flow, and diagnostics results

**Test Best Practices Applied:**

- Test naming with positive_/negative_ prefixes for clear classification
- EXPECT_CALL mock setup in each individual test (not ON_CALL in SetUp)
- EXPECT_EQ assertions with specific expected values (not EXPECT_NE or multiple OR conditions)
- Memory properly allocated and freed in tests
- Static test data structures for conflict management simulation

**Test Statistics:**

- Total test cases: 29 (15 URCM + 5 autostandby + 9 subscription management)
- autostandby tests: 5 (ENGAPIAutoStandbyInit: 3, AUTOSTANDBY_HandleCAEvents: 2)
- subscription-management tests: 9 (renewal listener/configuration gates, cancellation/stale callback and retry replacement, network-report configuration failure and successful callback flow, and diagnostics access)
- Module initialization tests: 3 (URCM)
- Conflict checking tests: 5 (URCM)
- Conflict resolution tests: 5 (URCM)
- Callback registration tests: 2 (URCM)

**Mock Infrastructure:**

- AppEngineMultiMock combining Core_4_0CommonMock and urcmCommonMock
- Per-test EXPECT_CALL setup for precise mock behavior control
- Specific return value expectations using EXPECT_EQ

**Build Configuration:**

- Component: AppEngine
- Source files: All AppEngine source files (148 files)
- Test executable: Evo_AppEngine_Test
- Coverage: gcov with -fprofile-arcs -ftest-coverage flags
- Build directory: Isolated per-component (build_AppEngine)

For detailed test case information, build configuration, test execution results, and coverage analysis, see:

- Component Overview: ``evo_tools/L2Tests/tests/AppEngine/docs/index.rst``
- Detailed Test Cases: ``evo_tools/L2Tests/tests/AppEngine/docs/AppEngine_testcases_summary.rst``
