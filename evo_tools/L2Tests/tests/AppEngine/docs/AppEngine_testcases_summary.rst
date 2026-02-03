Test Case Documentation for AppEngineTest.cpp
------------------------------------------------

This document provides a detailed summary of the L2 component-level test cases implemented in the ``AppEngineTest.cpp`` file.
The test cases validate the integration paths within the AppEngine component focusing on URCM (Unified Resource Conflict Manager) functionality.

The test cases cover:

- URCM module initialization and setup
- Conflict detection and checking
- Conflict resolution management
- Callback registration for conflict notifications
- Memory allocation and error handling
- Parameter validation

Test Suite Overview
===================

The test suite for ``AppEngineTest.cpp`` focuses on verifying the correct operation of the AppEngine URCM component integration with comprehensive positive and negative test coverage. This includes:

- **Negative Testing (10 tests):** URCM initialization failures, NULL pointer validation for check/resolve conflict APIs, backend operation failures, memory allocation failures
- **Positive Testing (5 tests):** Successful URCM initialization, valid conflict checking, valid conflict resolution, conflict listener registration, action response listener registration
- **Component Integration:** Testing APPURCM API → URCM layer integration paths with real component code
- **Multi-Mock Architecture:** Testing with AppEngineMultiMock (combining Core_4_0CommonMock and urcmCommonMock)
- **Parameter Validation:** Testing NULL pointers at API boundary for CheckConflict and ResolveConflict
- **Backend Error Handling:** Testing error propagation from URCM mocks through API layer
- **Robustness:** Testing initialization failures, backend errors, memory allocation failures, state management
- **Return Value Consistency:** Testing expected return codes with EXPECT_EQ assertions using specific values
- **API Coverage:** APPURCM_Init (3 tests), ENGAPIURCMCheckConflict (5 tests), ENGAPIURCMResolveConflict (5 tests), ENGAPIURCMRegisterImmediateConflictListerner (1 test), ENGAPIURCMRegisterActionResponseListerner (1 test)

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
    - positive_APPURCM_Init_Success
    - Positive test for URCM module initialization. Verify that APPURCM_Init successfully initializes the URCM module and registers the resolver type with the URCM subsystem.
    - Function returns OK and module is initialized successfully

  * - 1.1
    - negative_APPURCM_Init_URCMInitFails
    - Negative test for APPURCM_Init with URCM_Init failure. Verify that APPURCM_Init returns an error when the underlying URCM_Init fails during initialization.
    - Function returns ERROR when URCM_Init fails

  * - 1.2
    - negative_APPURCM_Init_URCMRegisterFails
    - Negative test for APPURCM_Init with URCM_RegisterImmConflictListener failure. Verify that APPURCM_Init returns an error when the conflict listener registration fails.
    - Function returns ERROR when URCM_RegisterImmConflictListener fails

  * - 2
    - negative_ENGAPIURCMCheckConflict_NullInitiator
    - Negative test for ENGAPIURCMCheckConflict API parameter validation. Verify that function returns INVALID_PARAM when NULL initiator pointer is passed as parameter.
    - Function returns ENG_URCM_STATUS_INVALID_PARAM without attempting URCM access

  * - 3
    - negative_ENGAPIURCMCheckConflict_NullUserTag
    - Negative test for ENGAPIURCMCheckConflict API parameter validation. Verify that function returns INVALID_PARAM when NULL user_tag pointer is passed as parameter.
    - Function returns ENG_URCM_STATUS_INVALID_PARAM without attempting URCM access

  * - 4
    - positive_ENGAPIURCMCheckConflict_ValidParameters
    - Positive test for component integration with valid URCM backend. Verify successful conflict check request when valid initiator and user_tag are provided. Tests the complete API→URCM integration path.
    - Function returns ENG_URCM_STATUS_OK and initiates conflict check successfully

  * - 5
    - negative_ENGAPIURCMCheckConflict_URCMCheckFails
    - Negative test for backend error handling. Verify error handling when underlying URCM_CheckConflict fails. Tests error propagation from URCM layer to API layer.
    - Function returns ENG_URCM_STATUS_ERROR when backend check operation fails

  * - 6
    - negative_ENGAPIURCMCheckConflict_APIMallocFailure
    - Negative test for memory allocation failure handling. Verify error handling when APIMalloc fails during cache node creation for conflict response.
    - Function returns ENG_URCM_STATUS_REQUEST_FULL when memory allocation fails

  * - 7
    - negative_ENGAPIURCMResolveConflict_NullInitiator
    - Negative test for ENGAPIURCMResolveConflict API parameter validation. Verify that function returns INVALID_PARAM when NULL initiator pointer is passed as parameter.
    - Function returns ENG_URCM_STATUS_INVALID_PARAM without attempting URCM access

  * - 8
    - negative_ENGAPIURCMResolveConflict_NullUserTag
    - Negative test for ENGAPIURCMResolveConflict API parameter validation. Verify that function returns INVALID_PARAM when NULL user_tag pointer is passed as parameter.
    - Function returns ENG_URCM_STATUS_INVALID_PARAM without attempting URCM access

  * - 9
    - positive_ENGAPIURCMResolveConflict_ValidParameters
    - Positive test for component integration with valid URCM backend. Verify successful conflict resolution request when valid initiator and user_tag are provided. Tests the complete API→URCM integration path.
    - Function returns ENG_URCM_STATUS_OK and initiates conflict resolution successfully

  * - 10
    - negative_ENGAPIURCMResolveConflict_URCMResolveFails
    - Negative test for backend error handling. Verify error handling when underlying URCM_ResolveConflict fails. Tests error propagation from URCM layer to API layer.
    - Function returns ENG_URCM_STATUS_ERROR when backend resolution operation fails

  * - 11
    - negative_ENGAPIURCMResolveConflict_APIMallocFailure
    - Negative test for memory allocation failure handling. Verify error handling when APIMalloc fails during cache node creation for resolution response.
    - Function returns ENG_URCM_STATUS_REQUEST_FULL when memory allocation fails

  * - 12
    - positive_ENGAPIURCMRegisterImmediateConflictListerner_ValidCallback
    - Positive test for immediate conflict listener callback registration. Verify successful registration of conflict listener callback function. Tests callback management in the URCM API.
    - Callback function is registered successfully without crash

  * - 13
    - positive_ENGAPIURCMRegisterActionResponseListerner_ValidCallback
    - Positive test for action response listener callback registration. Verify successful registration of action response listener callback function. Tests callback management in the URCM API.
    - Callback function is registered successfully without crash

Summary
=======

Total Test Cases: **15**

Test Breakdown:
  - APPURCM_Init tests: **3** (1 positive, 2 negative)
  - ENGAPIURCMCheckConflict tests: **5** (1 positive, 4 negative)
  - ENGAPIURCMResolveConflict tests: **5** (1 positive, 4 negative)
  - Callback registration tests: **2** (2 positive)

All tests follow L2 best practices with:
  - Clear positive_/negative_ test naming
  - EXPECT_CALL mock setup per test (not in SetUp)
  - EXPECT_EQ assertions with specific expected values
  - Proper memory management and state cleanup
  - Comprehensive error path coverage

**Build Configuration:**
  - Component: AppEngine
  - Test executable: Evo_AppEngine_Test  
  - Coverage flags: -fprofile-arcs -ftest-coverage
  - Isolated build directory: build_AppEngine

**Integration Paths Tested:**
  - APPURCM_Init → URCM_Init → URCM_RegisterImmConflictListener
  - ENGAPIURCMCheckConflict → URCM_CheckConflict → Cache management
  - ENGAPIURCMResolveConflict → URCM_ResolveConflict → Cache management
  - Callback registration and storage

**Mock Infrastructure:**
  - AppEngineMultiMock (Core_4_0CommonMock + urcmCommonMock)
  - Per-test EXPECT_CALL configuration
  - Specific return value validation with EXPECT_EQ
