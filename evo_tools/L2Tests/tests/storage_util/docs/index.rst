storage_util L2 Test Documentation
===================================

This directory contains L2 component-level test documentation for the storage_util component.

Overview
========

The storage_util component provides storage management functionality and NVRAM (Non-Volatile RAM) access APIs for the EVO middleware platform. L2 tests validate the integration of the storage_api layer with the NVRAM subsystem layer, ensuring proper data flow and error handling across the component stack.

**Key Integration Paths Tested:**

- storage_api (API layer) → NVRAM subsystem (implementation layer)
- Parameter validation at API boundary
- Error propagation from NVRAM layer to API layer
- Memory handling across component layers

Test Files
==========

The following test files are included in this component:

.. list-table::
   :widths: 30 70
   :header-rows: 1

   * - Test File
     - Description
   * - storage_utilTest.cpp
     - L2 component integration tests for STORAGE_API_GetHDSettings function with comprehensive positive and negative test coverage. Tests include: 4 negative tests (NULL pointer, backend read error, NVRAM request failure, size query failure), 4 positive tests (valid NVRAM data, multiple calls, data retrieval, valid parameters), and 1 utility test (structure size validation). All tests use real NVRAM implementation with EXPECT_CALL per-test mock setup and EXPECT_EQ assertions with specific expected values.

Test Coverage
=============

The L2 test suite for this component provides comprehensive positive and negative test coverage:

- **API Layer Testing**: Parameter validation (NULL pointer checks), API function availability, return value consistency with specific expected values (EXPECT_EQ assertions)
- **Negative Testing (4 tests)**: NULL pointer validation, backend read error propagation, NVRAM request failure handling, NVRAM size query failure handling
- **Positive Testing (4 tests)**: Valid NVRAM data retrieval, multiple consecutive calls consistency, complete data retrieval integration, valid parameters execution
- **Integration Testing**: storage_api → NVRAM layer integration with real component code, data flow through component layers, error propagation from Core API mocks to API, Core API mock interactions (APIReadNVRAM, APIRequestNVRAM, APIGetNVRAMSize)
- **Backend Error Handling**: Testing error scenarios when Core API operations fail
- **Robustness Testing**: Multiple consecutive calls, backend error scenarios, no-crash validation, state management across calls

**Test Best Practices Applied:**

- Test naming with positive_/negative_ prefixes for clear classification
- EXPECT_CALL mock setup in each individual test (not ON_CALL in SetUp)
- EXPECT_EQ assertions with specific expected values (not EXPECT_NE or multiple OR conditions)
- NVRAM memory initialized with 0xFF (simulates real STB behavior, not 0x00)

**Component Structure Tested:**

::

    API Layer (storage_api.c)
        ↓
    NVRAM Implementation Layer (nvram_tlv.c, nvmap.c, tlvmap.c)
        ↓
    Backend (flash/memory storage)

**Test Approach:**

- Real component implementation used (not mocked)
- External dependencies mocked (Core_4_0, HAL)
- All component source files compiled together
- Tests validate integration without full backend initialization

Documentation Files
===================

- ``storage_util_testcases_summary.rst``: Detailed documentation for storage_utilTest.cpp with comprehensive test case descriptions, build configuration, test execution results, and coverage analysis

Component Structure
===================

::

    storage_util/
    ├── docs/                          # Test documentation
    │   ├── index.rst                 # This file - component overview
    │   └── storage_util_testcases_summary.rst  # Detailed test documentation
    ├── storage_utilTest.cpp          # Test implementation (9 test cases)
    ├── CMakeLists.txt                # Build configuration
    ├── src.mk                        # Component source files list
    ├── include.mk                    # Include directories
    └── defines.mk                    # Feature flags and defines

**Build Configuration:**

- Feature flags: FEATURE_HDSUPPORT=1, STORAGE_UTIL_DEBUG_LEVEL=0
- Mock strategy: External dependencies only (Core_4_0, HAL)
- Real implementation: All storage_util component source files
- Runtime headers: safec stubs generated at build time

Related Documentation
=====================

- Main L2 Test Summary: ``evo_tools/L2Tests/docs/L2_testcases_summary.rst``
- Component Source: ``evo_middleware/engine/storage_util/``
- NVRAM Implementation: ``evo_middleware/engine/storage_util/src/nvram/``

Test Results
============

**Current Status:** 🟢 ALL PASSING

- Total Tests: 9
- Passed: 9
- Failed: 0
- Success Rate: 100%
- Execution Time: < 3ms

**Build Status:** ✅ SUCCESS

- CMake configuration: PASSED
- Compilation: PASSED
- Linking: PASSED
