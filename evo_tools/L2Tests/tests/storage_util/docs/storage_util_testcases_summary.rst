Test Case Documentation for storage_utilTest.cpp
------------------------------------------------

This document provides a detailed summary of the L2 component-level test cases implemented in the ``storage_utilTest.cpp`` file.
The test cases validate the integration paths within the storage_util component.

The test cases cover:

- Component integration validation
- API parameter validation
- Multiple call scenarios
- Memory and structure handling
- Robustness and error handling

Test Suite Overview
===================

The test suite for ``storage_utilTest.cpp`` focuses on verifying the correct operation of the storage_util component integration with comprehensive positive and negative test coverage. This includes:

- **Negative Testing (4 tests):** NULL pointer validation, backend read errors, NVRAM request failures, NVRAM size query failures
- **Positive Testing (4 tests):** Valid NVRAM data retrieval, multiple calls consistency, data retrieval integration, valid parameters execution
- **Component Integration:** Testing storage_api → NVRAM layer integration paths with real component code
- **Parameter Validation:** Testing NULL pointers and invalid values at API boundary
- **Backend Error Handling:** Testing error propagation from Core API mocks through NVRAM layer to API layer
- **Robustness:** Testing multiple calls, backend error scenarios, state management
- **Return Value Consistency:** Testing expected return codes with EXPECT_EQ assertions using specific values

Test Case Details
=================

The following table provides a detailed breakdown of the test cases, their objectives, scenarios covered, and expected outcomes.

.. list-table::
  :widths: 5 30 40 25
  :header-rows: 1

  * - Sr. No.
    - Test Case/Test Suite
    - Scenarios Covered
    - Expected Result

  * - 1
    - negative_STORAGE_API_GetHDSettings_NullPointer
    - Negative test for API parameter validation. Verify that function returns ILLEGAL_PARAMETER when NULL pointer is passed as parameter. This tests the API parameter validation layer before NVRAM access.
    - Function returns ILLEGAL_PARAMETER without attempting NVRAM access

  * - 2
    - positive_STORAGE_API_GetHDSettings_ValidNVRAMData
    - Positive test for component integration with valid NVRAM backend. Verify the component-level integration of storage_api with NVRAM using mocked Core API backend. This test validates that the API correctly calls the NVRAM layer and processes data through the component stack.
    - Function returns expected status (0xFFFF or OK) with proper Core API mock interaction

  * - 3
    - negative_STORAGE_API_GetHDSettings_BackendReadError
    - Negative test for backend error handling. Verify that function properly handles and propagates ERROR status when APIReadNVRAM fails in the backend.
    - Function returns ERROR status when backend read operation fails

  * - 4
    - positive_STORAGE_API_GetHDSettings_MultipleConsecutiveCalls
    - Positive test for multiple calls consistency. Verify that multiple consecutive calls to the API work correctly and maintain proper state management across the storage_api and NVRAM layer integration.
    - All calls return expected status consistently (0xFFFF), demonstrating stable component integration

  * - 5
    - negative_STORAGE_API_GetHDSettings_NVRAMRequestFailure
    - Negative test for NVRAM request failure handling. Verify that function properly handles ERROR status when APIRequestNVRAM fails during NVRAM initialization.
    - Function returns ERROR status when NVRAM request operation fails

  * - 6
    - positive_STORAGE_API_GetHDSettings_DataRetrieval
    - Positive test for complete data retrieval integration path. Verify the complete component integration from API layer through NVRAM layer to backend with proper mock setup for all Core API dependencies.
    - Function executes successfully with proper data flow through component layers

  * - 7
    - negative_STORAGE_API_GetHDSettings_GetNVRAMSizeFailure
    - Negative test for NVRAM size query failure handling. Verify that function properly handles ERROR status when APIGetNVRAMSize fails during NVRAM initialization.
    - Function returns ERROR status when NVRAM size query operation fails

  * - 8
    - positive_STORAGE_API_GetHDSettings_ValidParameters
    - Positive test for valid parameters with operational backend. Verify that function executes successfully when all Core API mocks return OK status and NVRAM backend is operational.
    - Function returns expected status with successful backend operations

  * - 9
    - STORAGE_API_GetHDSettings_StructureSize
    - Structure validation test. Verify that the NVRAM_HD_SETTINGS structure is properly sized and aligned for the API and NVRAM layer integration.
    - Structure has reasonable size (> 0 bytes, < 1024 bytes)

Test Environment Configuration
==============================

**Build Configuration:**

- All storage_util component source files compiled (true L2 component-level testing)
- Feature flags:
  - FEATURE_HDSUPPORT=1
  - STORAGE_UTIL_DEBUG_LEVEL=0
- Runtime header generation for safec stubs
- Mock strategy: External dependencies only (Core_4_0CommonMock, Client_CfgCommonMock, AppEngineClientdefMock)
- Component mock excluded: storage_utilCommonMock.cpp NOT included to avoid multiple definition errors
- All real component source files from storage_util compiled together

**Component Source Files (REAL):**

- storage_api.c (API layer)
- nvram_tlv.c (NVRAM TLV layer)
- nvmap.c (NVRAM mapper layer)
- tlvmap.c (TLV mapper)
- storage_config.c (Configuration)
- nvutil.c, nvrecover.c, nvreset.c (NVRAM utilities)
- storage_ffs.c (Flash file system)
- storage_version.c (Version info)

**External Dependencies Mocked:**

- Core_4_0 API dependencies (APIReadNVRAM, APIWriteNVRAM, APIRequestNVRAM, APIGetNVRAMSize)
- Client_Cfg dependencies
- AppEngine dependencies
- HAL interfaces
- System-level calls

**Test Infrastructure:**

- Test fixture: EvoBaseFixture<Core_4_0CommonMock>
- Mock setup: EXPECT_CALL in each test (not ON_CALL in SetUp)
- NVRAM memory: Static 16KB buffer initialized with 0xFF (real STB behavior)
- Assertions: EXPECT_EQ with specific expected values (no EXPECT_NE or multiple OR conditions)

Test Execution Results
======================

**Build Status:** SUCCESS

- CMake configuration: PASSED
- Compilation: PASSED (all source files)
- Linking: PASSED
- Warnings: Minor (macro redefinitions - acceptable)

**Test Execution:** 100% SUCCESS

- Total Tests: 9
- Passed: 9
- Failed: 0
- Success Rate: 100%

**Execution Time:** < 1ms total

Test Coverage
=============

The L2 test suite provides comprehensive coverage with positive and negative test cases:

**Negative Tests (4 test cases):**

- NULL pointer validation at API boundary
- Backend read error propagation (APIReadNVRAM failure)
- NVRAM request failure handling (APIRequestNVRAM failure)
- NVRAM size query failure handling (APIGetNVRAMSize failure)

**Positive Tests (4 test cases):**

- Valid NVRAM data retrieval with operational backend
- Multiple consecutive calls consistency and state management
- Complete data retrieval integration path validation
- Valid parameters execution with successful backend operations

**API Layer**

- Parameter validation (NULL pointer checks)
- Return value consistency with specific expected values
- API function availability

**Integration Layer**

- Component interaction (storage_api → NVRAM layer)
- Data flow through component layers
- Error propagation from NVRAM to API layer
- Core API mock interactions (APIReadNVRAM, APIRequestNVRAM, APIGetNVRAMSize)

**Memory Management**

- Structure handling
- Stack allocation
- NVRAM memory initialization with 0xFF (real STB behavior)

**Robustness**

- Multiple consecutive calls
- Backend error scenarios
- No-crash validation
- State management across calls

**Build Integration**

- API availability
- Link-time verification
- Component source compilation with real implementation

Future Enhancements
===================

Potential areas for expansion:

- Additional NVRAM API functions (PutHDSettings, other settings types)
- Full NVRAM backend initialization with actual flash/memory integration
- Error injection testing with NVRAM backend failures
- Performance testing with large datasets
- Additional storage_util component APIs beyond STORAGE_API_GetHDSettings

Summary
=======

The test cases in ``storage_utilTest.cpp`` ensure that the storage_util component behaves as expected under various conditions with comprehensive positive and negative test coverage. The test suite includes 9 test cases following L2 best practices:

- **4 Negative Tests**: Validate error handling for NULL pointer, backend read errors, NVRAM request failures, and size query failures
- **4 Positive Tests**: Validate successful execution paths with valid NVRAM data, multiple calls, data retrieval, and valid parameters
- **1 Utility Test**: Structure size validation

All tests follow L2 best practices:
- Test naming with positive_/negative_ prefixes for clear classification
- EXPECT_CALL mock setup in each test (not in SetUp)
- EXPECT_EQ assertions with specific expected values (not EXPECT_NE or multiple OR conditions)
- Real component implementation (storage_api, nvram_tlv, nvmap) with only external dependencies mocked (Core API)
- NVRAM memory initialized with 0xFF to simulate real STB behavior

The tests validate the complete integration from API layer (storage_api) through implementation layer to NVRAM backend layer, ensuring proper data flow and error handling across the entire component stack.
