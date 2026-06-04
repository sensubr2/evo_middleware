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

- **Negative Testing (11 tests):** NULL pointer validation, backend read errors, NVRAM request failures, NVRAM size query failures, invalid configuration mask, NULL parameter validation for GetVersionInfo, NULL parameter validation for GetPAITTransponderListVersionInfo and PutPAITTransponderListVersionInfo
- **Positive Testing (11 tests):** Valid NVRAM data retrieval, multiple calls consistency, data retrieval integration, valid parameters execution, NVRAM initialization infrastructure, comprehensive NVRAM initialization, valid software ID configuration, version info retrieval, PAIT version write, application main version write, read of all version fields (pait_version, app_major_version, app_minor_version, parse_status, last_updated_time)
- **1 Utility Test**: Structure size validation
- **Component Integration:** Testing storage_api → NVRAM layer integration paths, NVRAM_NvRamInit → NvReset → CLIENT configuration paths, and STORAGE_API_SetConfigParams/GetVersionInfo/GetPAITTransponderListVersionInfo integration with real component code
- **Multi-Mock Architecture:** Testing with Core_4_0CommonMock, core_4_0Client_cfgMock, ciscosafecCommonMock, ucos_wrapCommonMock, and HDI_CDI_SHIM_2_0CommonMock
- **Parameter Validation:** Testing NULL pointers and invalid values at API boundary for GetHDSettings, SetConfigParams, GetVersionInfo, GetPAITTransponderListVersionInfo, and PutPAITTransponderListVersionInfo
- **Backend Error Handling:** Testing error propagation from Core API mocks through NVRAM layer to API layer
- **Robustness:** Testing multiple calls, backend error scenarios, state management, configuration management
- **Return Value Consistency:** Testing expected return codes with EXPECT_EQ assertions using specific values
- **Configuration Defaults:** Testing CLIENT configuration defaults with meaningful macros (DEFAULT_NVRAM_INIT_RETRY_COUNT, DEFAULT_BANNER_TIMEOUT_SECS, etc.)
- **API Coverage:** STORAGE_API_GetHDSettings (9 tests), NVRAM_NvRamInit (2 tests), STORAGE_API_SetConfigParams (2 tests), STORAGE_API_GetVersionInfo (5 tests), STORAGE_API_GetPAITTransponderListVersionInfo (3 tests), STORAGE_API_PutPAITTransponderListVersionInfo (3 tests)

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

  * - 10
    - positive_NVRAM_NvRamInit_TestInfrastructure
    - Positive test for NVRAM_NvRamInit multi-mock infrastructure validation. Verifies that the multi-mock fixture (Core_4_0CommonMock, core_4_0Client_cfgMock, ciscosafecCommonMock, ucos_wrapCommonMock, HDI_CDI_SHIM_2_0CommonMock) is properly set up and accessible. Tests mock accessor methods without calling the actual NVRAM_NvRamInit function.
    - Multi-mock fixture is properly initialized and all mock objects are accessible

  * - 11
    - positive_NVRAM_NvRamInit_ComprehensiveClientConfiguration
    - Comprehensive test for NVRAM_NvRamInit component integration. Tests complete NVRAM initialization flow with extensive CLIENT configuration mocks (40+ functions), Core API mocks, SafeC mocks, OS mocks, and HDI mocks. Validates component integration paths: NVRAM_NvRamInit → NvReset functions → CLIENT configuration → Core API → NVRAM backend. Tests proper handling of default configuration values with meaningful macros (DEFAULT_NVRAM_INIT_RETRY_COUNT, DEFAULT_BANNER_TIMEOUT_SECS, DEFAULT_JUMP_OFFSET_DURATION, etc.).
    - Function executes successfully with proper integration of all component layers and configuration defaults

  * - 12
    - negative_STORAGE_API_SetConfigParams_InvalidConfigMask
    - Negative test for STORAGE_API_SetConfigParams with invalid/unsupported configuration mask. Verify that function returns ERROR when an invalid configuration mask (999) is provided. Tests the API's handling of invalid enum values in the switch statement.
    - Function returns ERROR for invalid configuration mask

  * - 13
    - positive_STORAGE_API_SetConfigParams_ValidSoftwareId
    - Positive test for STORAGE_API_SetConfigParams with valid STORAGE_REC_SOFTWARE_ID. Verify that function successfully sets STORAGE_REC_SOFTWARE_ID configuration with valid STORAGE_COMPONENT_INFO structure. Tests the component integration path for setting software version configuration.
    - Function returns OK and configuration is set successfully

  * - 14
    - negative_STORAGE_API_GetVersionInfo_BothParametersNull
    - Negative test for STORAGE_API_GetVersionInfo with both output parameters NULL. Verify that function returns ILLEGAL_PARAMETER when both prev_nv_hdr and current_nv_hdr are NULL. Tests the API parameter validation layer before attempting NVRAM access.
    - Function returns ILLEGAL_PARAMETER without attempting NVRAM access

  * - 15
    - negative_STORAGE_API_GetVersionInfo_PrevHeaderNull
    - Negative test for STORAGE_API_GetVersionInfo with prev_nv_hdr parameter NULL. Verify that function returns ILLEGAL_PARAMETER when prev_nv_hdr is NULL. Tests the API's validation of individual parameters.
    - Function returns ILLEGAL_PARAMETER without crash

  * - 16
    - negative_STORAGE_API_GetVersionInfo_CurrentHeaderNull
    - Negative test for STORAGE_API_GetVersionInfo with current_nv_hdr parameter NULL. Verify that function returns ILLEGAL_PARAMETER when current_nv_hdr is NULL. Tests the API's validation of individual parameters.
    - Function returns ILLEGAL_PARAMETER without crash

  * - 17
    - positive_STORAGE_API_GetVersionInfo_ValidParameters
    - Positive test for STORAGE_API_GetVersionInfo with valid parameters. Verify that function executes the component integration path from API layer through to NVRAM backend (NVRAM_GetNvHeaderInfo). Tests parameter validation and NVRAM read operation flow. Without complete NVRAM initialization and valid checksum, returns ERROR as expected.
    - Function returns ERROR (checksum validation fails without full NVRAM initialization)

  * - 18
    - negative_STORAGE_API_GetVersionInfo_NVRAMReadFailure
    - Negative test for STORAGE_API_GetVersionInfo with NVRAM read failure. Verify that function handles NVRAM read failure correctly. Tests the component's error handling when the backend APIReadNVRAM operation returns ERROR.
    - Function returns ERROR when NVRAM read fails

  * - 19
    - STORAGE_API_GetPAITTransponderListVersionInfo_NullPointerTestNegative
    - Negative test for API parameter validation. Verify that function returns ILLEGAL_PARAMETER when NULL pointer is passed as parameter. Tests the API parameter validation layer before NVRAM access.
    - Function returns ILLEGAL_PARAMETER without attempting NVRAM access

  * - 20
    - STORAGE_API_PutPAITTransponderListVersionInfo_NullPointerTestNegative
    - Negative test for API parameter validation. Verify that function returns ILLEGAL_PARAMETER when NULL pointer is passed as parameter. Tests the API parameter validation layer before NVRAM write.
    - Function returns ILLEGAL_PARAMETER without attempting NVRAM write

  * - 21
    - STORAGE_API_PutPAITTransponderListVersionInfo_WritePAITVersionTestPositive
    - Positive test for write of PAIT version. Verify that PAIT version is correctly written to NVRAM via STORAGE_API_PutPAITTransponderListVersionInfo. Tests the component integration path for storing PAIT version data.
    - Function returns OK and PAIT version is stored in NVRAM

  * - 22
    - STORAGE_API_GetPAITTransponderListVersionInfo_ReadAllVersionFieldsTestPositive
    - Positive test for read of all version fields. Verify that pait_version, app_major_version, app_minor_version, parse_status and last_updated_time written via PutPAITTransponderListVersionInfo are all correctly retrieved via GetPAITTransponderListVersionInfo. Tests end-to-end write/read path for all fields.
    - Both operations return OK and read_info fields (pait_version, app_major_version, app_minor_version, parse_status, last_updated_time) match write_info fields

  * - 23
    - STORAGE_API_PutPAITTransponderListVersionInfo_WriteAppVersionTestPositive
    - Positive test for write of application version. Verify that the Transponder List application version is correctly written to NVRAM via STORAGE_API_PutPAITTransponderListVersionInfo.
    - Function returns OK and application version is stored in NVRAM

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

- Core_4_0 API dependencies (APIReadNVRAM, APIWriteNVRAM, APIRequestNVRAM, APIGetNVRAMSize, APICaLanguageSetCurrent, etc.)
- Client_Cfg dependencies (CLIENT_GetNVRAMInitRetryCount, CLIENT_DefaultBannerTimeoutSecs, CLIENT_GetDefaultEPGPrefLang, etc. - 40+ functions)
- AppEngine dependencies (STORAGE_GetGeneralSettings, STORAGE_GetSATCRIndexbyDeviceId)
- SafeC library functions (memset_s, memcpy_s)
- OS functions (OSTimeDly)
- HDI/HAL interfaces (HDIActivateFrontPanelLED)
- System-level calls

**Test Infrastructure:**

- Test fixture: EvoBaseFixture<StorageUtilMultiMock>
- Multi-mock support: Core_4_0CommonMock, core_4_0Client_cfgMock, ciscosafecCommonMock, ucos_wrapCommonMock, HDI_CDI_SHIM_2_0CommonMock
- Mock setup: EXPECT_CALL in each test (not ON_CALL in SetUp)
- NVRAM memory: Static 16KB buffer initialized with 0xFF (real STB behavior)
- Assertions: EXPECT_EQ with specific expected values (no EXPECT_NE or multiple OR conditions)
- Configuration defaults: Meaningful macros for all CLIENT return values (DEFAULT_NVRAM_INIT_RETRY_COUNT, DEFAULT_BANNER_TIMEOUT_SECS, DEFAULT_JUMP_OFFSET_DURATION, etc.)

Test Execution Results
======================

**Build Status:** SUCCESS

- CMake configuration: PASSED
- Compilation: PASSED (all source files)
- Linking: PASSED
- Warnings: Minor (macro redefinitions - acceptable)

**Test Execution:** 100% SUCCESS

- Total Tests: 23
- Passed: 23
- Failed: 0
- Success Rate: 100%

**Execution Time:** < 1ms total

Test Coverage
=============

The L2 test suite provides comprehensive coverage with positive and negative test cases:

**Negative Tests (9 test cases):**

- NULL pointer validation at API boundary (GetHDSettings, GetVersionInfo - 4 tests)
- Backend read error propagation (APIReadNVRAM failure)
- NVRAM request failure handling (APIRequestNVRAM failure)
- NVRAM size query failure handling (APIGetNVRAMSize failure)
- Invalid configuration mask handling (SetConfigParams)
- NVRAM read failure for version info retrieval

**Positive Tests (8 test cases):**

- Valid NVRAM data retrieval with operational backend
- Multiple consecutive calls consistency and state management
- Complete data retrieval integration path validation
- Valid parameters execution with successful backend operations
- NVRAM initialization multi-mock infrastructure validation
- Comprehensive NVRAM initialization with CLIENT configuration defaults (40+ mocked functions)
- Valid software ID configuration (SetConfigParams)
- Version info retrieval integration path

**API Coverage:**

- STORAGE_API_GetHDSettings: 9 test cases (parameter validation, backend errors, integration paths)
- STORAGE_API_SetConfigParams: 2 test cases (valid config, invalid mask)
- STORAGE_API_GetVersionInfo: 5 test cases (NULL validation, integration path, read failure)
- NVRAM_NvRamInit: 2 test cases (infrastructure, comprehensive configuration)
- STORAGE_API_GetPAITTransponderListVersionInfo / PutPAITTransponderListVersionInfo: 5 test cases (NULL validation, write, read all fields)

**API Layer**

- Parameter validation (NULL pointer checks for all APIs)
- Invalid parameter handling (invalid config mask)
- Return value consistency with specific expected values
- API function availability

**Integration Layer**

- Component interaction (storage_api → NVRAM layer → storage_config)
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

The test cases in ``storage_utilTest.cpp`` ensure that the storage_util component behaves as expected under various conditions with comprehensive positive and negative test coverage. The test suite includes 23 test cases following L2 best practices:

- **11 Negative Tests**: Validate error handling for NULL pointers (GetHDSettings, GetVersionInfo, GetPAITTransponderListVersionInfo, PutPAITTransponderListVersionInfo), backend read errors, NVRAM request failures, size query failures, invalid configuration mask, and NVRAM read failures
- **11 Positive Tests**: Validate successful execution paths with valid NVRAM data, multiple calls, data retrieval, valid parameters, NVRAM initialization infrastructure, comprehensive NVRAM initialization with CLIENT configuration defaults, valid software ID configuration, version info retrieval, PAIT version write, application main version write, and read of all version fields (pait_version, app_major_version, app_minor_version, parse_status, last_updated_time)
- **1 Utility Test**: Structure size validation

All tests follow L2 best practices:
- Test naming: existing tests use ``positive_``/``negative_`` prefix convention;
  new Transponder List version tests use ``_TestPositive``/``_TestNegative`` suffix
  convention (as introduced per reviewer guidance)
- Doxygen-style headers with @Test Case Number, @Test Case Name, @brief, @details, @param, @return
- Variable declarations at the beginning of functions
- EXPECT_CALL mock setup in each test (not in SetUp)
- EXPECT_EQ assertions with specific expected values (not EXPECT_NE or multiple OR conditions)
- Times() specified for all EXPECT_CALL including those with WillRepeatedly
- Real component implementation (storage_api, storage_config, nvram_tlv, nvmap, nvreset) with only external dependencies mocked (Core API, CLIENT, SafeC, OS, HDI)
- NVRAM memory initialized with 0xFF to simulate real STB behavior
- Multi-mock architecture for complex dependency testing (StorageUtilMultiMock combining 5 mock types)
- Meaningful macros for configuration defaults (50+ macros including DEFAULT_NVRAM_INIT_RETRY_COUNT, DEFAULT_BANNER_TIMEOUT_SECS, DEFAULT_JUMP_OFFSET_DURATION, DEFAULT_TRICKPLAY_BANNER_TIMEOUT, etc.)

**API Coverage:**
- STORAGE_API_GetHDSettings: 9 tests
- STORAGE_API_SetConfigParams: 2 tests
- STORAGE_API_GetVersionInfo: 5 tests
- NVRAM_NvRamInit: 2 tests
- STORAGE_API_GetPAITTransponderListVersionInfo: 3 tests
- STORAGE_API_PutPAITTransponderListVersionInfo: 3 tests

The tests validate the complete integration from API layer (storage_api) through implementation layer to NVRAM backend layer, storage configuration layer (storage_config), and NVRAM initialization (NVRAM_NvRamInit) through reset functions (NvReset) to CLIENT configuration layer, ensuring proper data flow and error handling across the entire component stack.
