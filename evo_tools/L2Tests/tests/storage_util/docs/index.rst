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
     - L2 component integration tests for STORAGE_API_GetHDSettings function. Tests validate API parameter validation, component integration paths (storage_api → NVRAM), memory handling, multiple call scenarios, and robustness. All tests use real NVRAM implementation (not mocked).

Test Coverage
=============

The L2 test suite for this component covers:

- **API Layer Testing**: Parameter validation (NULL pointer checks), API function availability, return value consistency
- **Integration Testing**: storage_api → NVRAM layer integration, data flow through component layers, error propagation from NVRAM to API
- **Parameter Validation**: NULL pointer handling, invalid parameter detection at API boundary
- **Robustness Testing**: Multiple consecutive calls, different structure instances, no-crash validation, state management across calls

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
    ├── storage_utilTest.cpp          # Test implementation (7 test cases)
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

- Total Tests: 7
- Passed: 7
- Failed: 0
- Success Rate: 100%
- Execution Time: < 1ms

**Build Status:** ✅ SUCCESS

- CMake configuration: PASSED
- Compilation: PASSED
- Linking: PASSED
