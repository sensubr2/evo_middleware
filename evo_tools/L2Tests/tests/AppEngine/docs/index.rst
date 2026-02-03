AppEngine L2 Test Documentation
===================================

This directory contains L2 component-level test documentation for the AppEngine component.

Overview
========

The AppEngine component provides application engine functionality and Unified Resource Conflict Manager (URCM) integration for the EVO middleware platform. L2 tests validate the integration of the URCM API layer with the URCM subsystem layer, ensuring proper conflict detection, resolution, and callback management across the component stack.

**Key Integration Paths Tested:**

- APPURCM API layer → URCM subsystem (implementation layer)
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
   * - AppEngineTest.cpp
     - L2 component integration tests for URCM (Unified Resource Conflict Manager) APIs with comprehensive positive and negative test coverage. Tests include: Module initialization (APPURCM_Init with 3 test cases), conflict checking (ENGAPIURCMCheckConflict with 5 test cases), conflict resolution (ENGAPIURCMResolveConflict with 5 test cases), and callback registration (2 test cases). All tests use real URCM implementation with EXPECT_CALL per-test mock setup and EXPECT_EQ assertions with specific expected values.

Test Coverage
=============

The L2 test suite for this component provides comprehensive positive and negative test coverage:

- **API Layer Testing**: Parameter validation (NULL pointer checks), API function availability, return value consistency with specific expected values (EXPECT_EQ assertions)
- **Negative Testing (10 tests)**: NULL pointer validation, URCM initialization failures, backend check/resolve errors, memory allocation failures
- **Positive Testing (5 tests)**: Successful module initialization, valid conflict checking, valid conflict resolution, callback registration
- **Integration Testing**: APPURCM API → URCM layer integration with real component code, data flow through component layers, error propagation from URCM mocks to API, URCM mock interactions (URCM_Init, URCM_RegisterImmConflictListener, URCM_CheckConflict, URCM_ResolveConflict)
- **Backend Error Handling**: Testing error scenarios when URCM operations fail  
- **Robustness Testing**: Memory allocation failures, backend error scenarios, no-crash validation, state management across calls
- **Callback Management**: Testing registration of immediate conflict listeners and action response listeners

**Test Best Practices Applied:**

- Test naming with positive_/negative_ prefixes for clear classification
- EXPECT_CALL mock setup in each individual test (not ON_CALL in SetUp)
- EXPECT_EQ assertions with specific expected values (not EXPECT_NE or multiple OR conditions)
- Memory properly allocated and freed in tests
- Static test data structures for conflict management simulation

**Test Statistics:**

- Total test cases: 15
- Module initialization tests: 3
- Conflict checking tests: 5
- Conflict resolution tests: 5
- Callback registration tests: 2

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
