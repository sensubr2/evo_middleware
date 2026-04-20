uplayerTest.cpp - L1 Test Cases Summary
.. _uplayertest_summary:

Player Component L1 Test Cases Summary

Component Under Test
--------------------

**Component:** Player (Unified Player)

**Functions:** ``PLAYER_Init()`` and ``PLAYER_StartSession()``

**Purpose:** This test suite covers initialization and session management functions of the unified player component. ``PLAYER_Init()`` initializes the player subsystem, creates semaphores, and resets internal structures. ``PLAYER_StartSession()`` starts playback sessions based on provided parameters, handling different session types and content IDs.

Test Suite Overview
-------------------

This test suite contains 12 test cases covering two main use cases for the unified player component:

**Use Case 1: PLAYER_StartSession** - Validates session creation with various scenarios including initialization checks, parameter validation, plugin registration, and resource limits.

This test suite provides comprehensive coverage of the ``PLAYER_Init()`` function and basic parameter validation coverage of the ``PLAYER_StartSession()`` function. The tests focus on initialization logic, semaphore creation, state management, input validation, and edge cases.

Test Cases Summary
------------------


.. table::
   :widths: 10 40 30 15 5

   +--------+-------------------------------------------------------------+----------------------------------------------------+---------------------------+-----------+
   |        |                                                             | output parameter. Verify graceful error            | error gracefully          |           |
   |        |                                                             | handling with null pointer.                        | (EXPECT_DEATH)            |           |
   +--------+-------------------------------------------------------------+----------------------------------------------------+---------------------------+-----------+
   | 3      | ``PLAYER_StartSession_InvalidSessionTypeTestNegative``      | Test PLAYER_StartSession with invalid session      | Returns                   | Standard  |
   |        |                                                             | type. Verify error when PLAYER_GetPluginType       | PLAYER_ERROR_BADPARAM     |           |
   |        |                                                             | returns PLAYER_SESSION_TYPE_MAXIMUM.               |                           |           |
   +--------+-------------------------------------------------------------+----------------------------------------------------+---------------------------+-----------+
   | 4      | ``PLAYER_StartSession_PluginNotRegisteredTestNegative``     | Test PLAYER_StartSession when required plugin      | Returns                   | Standard  |
   |        |                                                             | is not registered. Verify error when plugin        | PLAYER_ERROR_NOT_         |           |
   |        |                                                             | is unavailable.                                    | SUPPORTED                 |           |
   +--------+-------------------------------------------------------------+----------------------------------------------------+---------------------------+-----------+
   | 5      | ``PLAYER_StartSession_SuccessTestPositive``                 | Test PLAYER_StartSession successful session        | Returns PLAYER_STATUS_OK  | Standard  |
   |        |                                                             | creation. Verify session is created when all       | or PLAYER_STATUS_         |           |
   |        |                                                             | conditions are met.                                | ASYNCHRONOUS, valid       |           |
   |        |                                                             |                                                    | handle returned           |           |
   +--------+-------------------------------------------------------------+----------------------------------------------------+---------------------------+-----------+
   | 6      | ``PLAYER_StartSession_MaxLimitReachedTestNegative``         | Test PLAYER_StartSession when maximum number       | Returns                   | Standard  |
   |        |                                                             | of sessions per plugin is reached. Verify          | PLAYER_ERROR_MAX_LIMIT_   |           |
   |        |                                                             | resource limit enforcement.                        | REACHED                   |           |
   +--------+-------------------------------------------------------------+----------------------------------------------------+---------------------------+-----------+
   | 7      | ``PLAYER_StopSession_NotInitializedTestNegative``           | Test PLAYER_StopSession when player is not         | Returns                   | Standard  |
   |        |                                                             | initialized. Verify error handling when            | PLAYER_ERROR_NOT_         |           |
   |        |                                                             | unified player is not initialized.                 | INITIALIZED               |           |
   +--------+-------------------------------------------------------------+----------------------------------------------------+---------------------------+-----------+
   | 8      | ``PLAYER_StopSession_InvalidHandleTestNegative``            | Test PLAYER_StopSession with invalid session       | Returns                   | Standard  |
   |        |                                                             | handle. Verify error when invalid handle           | PLAYER_ERROR_BADPARAM     |           |
   |        |                                                             | is provided.                                       |                           |           |
   +--------+-------------------------------------------------------------+----------------------------------------------------+---------------------------+-----------+
   | 9      | ``PLAYER_StopSession_NonExistentSessionTestNegative``       | Test PLAYER_StopSession with non-existent          | Returns                   | Standard  |
   |        |                                                             | session. Verify error when session handle          | PLAYER_ERROR_BADPARAM     |           |
   |        |                                                             | doesn't correspond to active session.              |                           |           |
   +--------+-------------------------------------------------------------+----------------------------------------------------+---------------------------+-----------+
   | 10     | ``PLAYER_StopSession_SuccessTestPositive``                  | Test PLAYER_StopSession successful session         | Returns PLAYER_STATUS_OK  | Standard  |
   |        |                                                             | stop. Verify session stops successfully when       | or PLAYER_STATUS_         |           |
   |        |                                                             | valid handle is provided.                          | ASYNCHRONOUS              |           |
   +--------+-------------------------------------------------------------+----------------------------------------------------+---------------------------+-----------+
   | 11     | ``PLAYER_StopSession_DifferentModesTestPositive``           | Test PLAYER_StopSession with different stop        | Returns PLAYER_STATUS_OK  | Standard  |
   |        |                                                             | modes. Verify handling of DEFAULT, IMMEDIATE,      | or PLAYER_STATUS_         |           |
   |        |                                                             | and GRACEFUL stop modes.                           | ASYNCHRONOUS              |           |
   +--------+-------------------------------------------------------------+----------------------------------------------------+---------------------------+-----------+
   | 12     | ``PLAYER_StopSession_CustomStopReasonTestPositive``         | Test PLAYER_StopSession with custom stop           | Returns PLAYER_STATUS_OK  | Standard  |
   |        |                                                             | reason. Verify custom stop reasons are             | or PLAYER_STATUS_         |           |
   |        |                                                             | correctly passed to plugin layer.                  | ASYNCHRONOUS              |           |
The following table provides a detailed summary of all test cases implemented:

.. list-table::
   :widths: 10 40 40 10
   :header-rows: 1

   * - Test Case Number
     - Test Case Name
     - Test Scenario
     - Test Type
   * - 1
     - ``PLAYER_Init_SuccessfulInitializationTestPositive``
     - Verify that PLAYER_Init initializes the unified player successfully when called for the first time, creates semaphore, and sets all internal structures correctly
     - Positive
   * - 2
     - ``PLAYER_Init_DoubleInitializationTestNegative``
     - Verify that PLAYER_Init returns PLAYER_ERROR_ALREADY_EXISTS when called after the player has already been initialized
     - Negative
   * - 3
     - ``PLAYER_Init_OSSemCreateFailureTestNegative``
     - Verify that PLAYER_Init handles semaphore creation failure properly, resets initialization flag, and returns PLAYER_ERROR_OS_FAILURE
     - Negative
   * - 4
     - ``PLAYER_Init_VerifyAllFieldsInitializedTestPositive``
     - Verify that PLAYER_Init properly initializes all fields including client_info, plugin_info, and session_reference arrays
     - Positive
   * - 5
     - ``PLAYER_Init_WithPreExistingStateTestPositive``
     - Verify that PLAYER_Init correctly resets the unified_player structure even when it contains non-zero values from previous operations
     - Positive
   * - 6
     - ``PLAYER_Init_RetryAfterFailureTestPositive``
     - Verify that PLAYER_Init can be retried successfully after a previous initialization failure
     - Positive
   * - 7
     - ``PLAYER_StartSession_NullHandlePointerTestNegative``
     - Verify only the early-error-path behavior for a NULL hPlayer input, where setup causes the function to fail before any hPlayer dereference; this does not document general NULL-handle safety for PLAYER_StartSession()
     - Negative
   * - 8
     - ``PLAYER_StartSession_EmptyContentIdTestPositive``
     - Verify that when content_id is empty, the function handles it appropriately
     - Positive
   * - 9
     - ``PLAYER_StartSession_VariousContextIdsTestNegative``
     - Verify that the function correctly handles different context_id values (including 0 and large numbers)
     - Negative
   |        |                                                             | initialized. Verify error handling when            | PLAYER_ERROR_NOT_         |           |
   |        |                                                             | unified player is not initialized.                 | INITIALIZED               |           |
   +--------+-------------------------------------------------------------+----------------------------------------------------+---------------------------+-----------+
   | 2      | ``PLAYER_StartSession_NullHandleParameterTestNegative``     | Test PLAYER_StartSession with NULL hPlayer         | Crashes or handles        | Standard  |
     - Test Case Name
     - Test Scenario
     - Test Type
   * - 1

Test Coverage Statistics
-------------------------

**Total Test Cases:** 12

**Positive Test Cases:** 5

- PLAYER_StartSession_SuccessTestPositive
- PLAYER_StopSession_SuccessTestPositive
- PLAYER_StopSession_DifferentModesTestPositive
   - Pre-existing state cleanup: ✓
   - Retry after failure: ✓

**PLAYER_Init() Coverage:**
   - Successful initialization: ✓
   - Double initialization prevention: ✓
   - Semaphore creation failure handling: ✓
   - State initialization verification: ✓
   - Pre-existing state cleanup: ✓
   - Retry after failure: ✓

**PLAYER_StartSession() Coverage:**
   - Input parameter validation: ✓
   - Edge cases: ✓
   - Boundary conditions: ✓

**Condition Coverage:**
   - NULL pointer handling: ✓
   - Empty content ID handling: ✓
   - Context ID validation: ✓
   - Semaphore creation: ✓
   - State verification: ✓

**Scenario Coverage:**
   - Positive scenarios: 5 test cases
   - Negative scenarios: 4 test cases
   - Total test cases: 9
   - Successful initialization: ✓
   - Double initialization prevention: ✓
   - Semaphore creation failure handling: ✓
   - State initialization verification: ✓

**Negative Test Cases:** 7

- PLAYER_StartSession_NotInitializedTestNegative
- PLAYER_StartSession_NullHandleParameterTestNegative
- PLAYER_StartSession_InvalidSessionTypeTestNegative
- PLAYER_StartSession_PluginNotRegisteredTestNegative
- PLAYER_StartSession_MaxLimitReachedTestNegative
- PLAYER_StopSession_NotInitializedTestNegative
- PLAYER_StopSession_InvalidHandleTestNegative
   - Handle failures appropriately

Expected Results
----------------

All test cases are expected to:
   - Execute without unexpected crashes
   - Handle edge cases gracefully
   - Validate input parameters correctly
   - Properly initialize and manage state
   - Handle failures appropriately

Summary
-------

This test suite provides comprehensive validation of the unified player component's two main use cases: session creation and session termination. The tests cover:

1. **Initialization Validation:** Ensures operations fail when the player is not initialized
2. **Parameter Validation:** Tests NULL pointer handling and invalid parameter detection
3. **Resource Management:** Verifies maximum session limit enforcement
4. **Plugin Integration:** Tests plugin registration and availability checks
5. **Session Lifecycle:** Validates complete session start and stop operations
6. **Stop Mode Support:** Tests different stop modes (DEFAULT, IMMEDIATE, GRACEFUL)
7. **Error Handling:** Comprehensive coverage of error conditions and edge cases

- For comprehensive integration scenarios, see L2 test suite

**Total Test Cases:** 9
- Tests use Google Mock (GMock) for external dependency mocking
- Tests follow the EvoBaseFixture pattern
- PLAYER_Init tests use mock semaphore creation to verify initialization logic
- PLAYER_StartSession tests focus on basic parameter validation
- Tests use Google Test (GTest) framework
- Tests use Google Mock (GMock) for external dependency mocking
- Tests follow the EvoBaseFixture pattern
- PLAYER_Init tests use mock semaphore creation to verify initialization logic
- PLAYER_StartSession tests focus on basic parameter validation
- For comprehensive integration scenarios, see L2 test suite

**Total Test Cases:** 9
