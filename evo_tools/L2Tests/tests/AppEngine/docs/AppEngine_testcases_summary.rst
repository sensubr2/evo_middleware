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

Test Case Documentation for autostandbyTest.cpp
-------------------------------------------------

This document provides a detailed summary of the L2 component-level test cases implemented in the ``autostandbyTest.cpp`` file.
The test cases validate the integration paths within the AppEngine Auto Standby module.

The test cases cover:

- Auto Standby state-machine initialisation (ENGAPIAutoStandbyInit)
- CA-event handling with CE bit monitoring (AUTOSTANDBY_HandleCAEvents)

Test Suite Overview
===================

The test suite for ``autostandbyTest.cpp`` verifies the AppEngine Auto Standby component integration paths with positive and negative coverage.

- **ENGAPIAutoStandbyInit Testing (4 tests):** Settings-not-updated failure, first init with disabled mode, already-initialised early-return, residential CE fallback (Client config OK with min_stb_run_time_CE > 0)
- **AUTOSTANDBY_HandleCAEvents Testing (2 tests):** CE bit unchanged (no reinit) and multiple-call stability
- **Component Integration:** API → state-machine → CE-bit handler integration paths with real component code
- **Multi-Mock Architecture:** AppEngineAutoStandbyMultiMock (combining Core_4_0CommonMock, core_4_0Client_cfgMock, storage_utilCommonMock, cmcf_evolutionMock)
- **External Mocks Used:** Client_AutoStandRebootConfig (CE reboot config), CLIENT_getActionDelayDuration (random-delay config), STORAGE_API_GetAutoStandbySettings (NVRAM restore in residential path), STORAGE_API_PutAutoStandbySettings / STORAGE_API_GetLastTunedChannel (via SetAutoStandbyControl reset path)
- **Internal Code Real:** ENGAPIVideoguardGetCardStatus, PMMSetCEScheduleRebootEnabled, ENGAPIStorageGetAutoStandbyControl, UpdateCEScheduleRebootEnabled, APPBASE_* helpers compiled from src.mk

Test Case Details
=================

The following table provides a detailed breakdown of the test cases, their objectives, scenarios covered, and expected outcomes.

.. list-table::
  :widths: 5 45 30 20
  :header-rows: 1

  * - Sr. No.
    - Test Case Name
    - Scenarios Covered
    - Expected Result

  * - 1
    - ENGAPIAutoStandbyInit_SettingsNotUpdatedTestNegative
    - Negative test: f_auto_standby_init_flag=FALSE and settings_updated=FALSE (initial default state). Init cannot proceed without valid settings. CLIENT_getActionDelayDuration called once (always runs). Client_AutoStandRebootConfig NOT called.
    - Returns ERROR; no state-machine entry

  * - 2
    - ENGAPIAutoStandbyInit_SettingsUpdatedClientCfgFailsTestPositive
    - Positive test: ENGAPIAutoStandbyUpdateSettings called first to prime settings_updated=TRUE with AUTO_STANDBY_DISABLED settings. Client_AutoStandRebootConfig returns ERROR (CE bit block skipped). State machine → INIT_STATE → DISABLED_STATE → returns OK. f_auto_standby_init_flag set to TRUE.
    - Returns OK; state machine enters DISABLED_STATE

  * - 3
    - ENGAPIAutoStandbyInit_AlreadyInitializedTestPositive
    - Positive test: f_auto_standby_init_flag=TRUE (set by Test 2). Init takes the early-return branch without entering state machine or calling Client_AutoStandRebootConfig. CLIENT_getActionDelayDuration still called once.
    - Returns OK immediately; no state-machine re-entry

  * - 4
    - AUTOSTANDBY_HandleCAEvents_CEBitUnchangedTestPositive
    - Positive test: f_last_ce_bit_value=0 (default). ReadCEBitValue (internal) returns 0 because card status is 0 (not CA_CARD_READY) in L2 test environment. Guard condition 0 != 0 is FALSE → no reinitialisation. No external mock calls made.
    - No crash; CE unchanged path taken; f_auto_standby_init_flag unchanged

  * - 5
    - AUTOSTANDBY_HandleCAEvents_MultipleCallsTestPositive
    - Positive test: Two consecutive HandleCAEvents calls. Both are no-ops (CE bit always 0 in L2). No reinitialisation in either call. Tests idempotency and robustness of consecutive invocations.
    - No crash; both calls stable; no reinitialisation

  * - 6
    - ENGAPIAutoStandbyInit_ResidentialCEConfigOKTestPositive
    - Positive test: ENGAPIAutoStandbySetAutoStandbyControl resets f_auto_standby_init_flag (TRUE from Test 2) and triggers ENGAPIAutoStandbyInit. Client_AutoStandRebootConfig returns OK with min_stb_run_time_CE > 0 entering the CE bit block (1st call). ReadCEBitValue (internal) returns 0 (card not ready in L2) → residential path: ENGAPIStorageGetAutoStandbyControl called (→ STORAGE_API_GetAutoStandbySettings). PMMSetCEScheduleRebootEnabled(FALSE) (real code) fires AutoStandbyRebootInit: Client_AutoStandRebootConfig called again (2nd call), UpdateCEScheduleRebootEnabled runs beyond early-exit, card not ready → f_ce_schedule_reboot_enabled = FALSE (corrected fix), STORAGE_API_GetLastTunedChannel called. State machine → DISABLED_STATE → OK.
    - Returns OK; f_ce_schedule_reboot_enabled = FALSE; residential path validated

Summary
=======

Total autostandby Test Cases: **6**

Test Breakdown:
  - ENGAPIAutoStandbyInit tests: **4** (3 positive, 1 negative)
  - AUTOSTANDBY_HandleCAEvents tests: **2** (2 positive)

All tests follow L2 best practices with:
  - TestPositive/TestNegative suffix naming convention
  - EXPECT_CALL with exact .Times() counts per test
  - EXPECT_EQ assertions with specific expected values
  - Test ordering aware of static C module state (f_auto_standby_init_flag, f_last_ce_bit_value)

**Integration Paths Tested:**
  - ENGAPIAutoStandbyInit → settings-not-updated guard → ERROR
  - ENGAPIAutoStandbyInit → f_auto_standby_init_flag guard → already-completed path → OK
  - ENGAPIAutoStandbyInit → settings_updated=TRUE → Client_AutoStandRebootConfig → INIT_STATE → DISABLED_STATE
  - ENGAPIAutoStandbyInit → Client_AutoStandRebootConfig OK (min_stb_run_time_CE > 0) → ReadCEBitValue (0, residential) → ENGAPIStorageGetAutoStandbyControl → PMMSetCEScheduleRebootEnabled(FALSE) → AutoStandbyRebootInit → UpdateCEScheduleRebootEnabled (card not ready, f_ce_schedule_reboot_enabled = FALSE)
  - AUTOSTANDBY_HandleCAEvents → ReadCEBitValue (internal) → CE bit unchanged guard → no-op

**Mock Infrastructure:**
  - AppEngineAutoStandbyMultiMock (Core_4_0CommonMock + core_4_0Client_cfgMock + storage_utilCommonMock + cmcf_evolutionMock)
  - Per-test EXPECT_CALL setup with exact Times() counts
  - AppEngine-internal functions run as real code (not mocked)

**L2 Constraints Documented:**
  - ReadCEBitValue returns 0 in L2 (card not CA_CARD_READY) → CE bit reinit path not reachable
  - CLIENT_getActionDelayDuration always returned ERROR to avoid rand()%0 UB in ENGAPISystemGetClientRandomizedDelayDuration

----

Test Case Documentation for pmmTest.cpp
-----------------------------------------

This document provides a detailed summary of the L2 component-level test cases implemented in the ``pmmTest.cpp`` file.
The test cases validate the integration paths within the AppEngine PMM (Power Management Module) component.

The test cases cover:

- CE schedule reboot handler registration (ENGAPIPMMRegisterCEScheduleRebootHandler)
- CE schedule reboot control (ENGAPIPMMControlCEScheduleReboot)
- PMM initialization integration paths (PMM_Init)

Test Suite Overview
===================

The test suite for ``pmmTest.cpp`` verifies the AppEngine PMM component integration paths with positive and negative coverage.

- **Handler Registration Testing (3 tests):** Valid callback, NULL callback, re-registration
- **Reboot Control Testing (3 tests):** No-confirmation-pending branches for all action values
- **PMM_Init Integration (9 tests):** NORMAL_MODE and STANDBY_MODE paths, client-cfg success/failure, last-tuned-channel NVRAM restore, APISetSTBOperatingMode failure, CE config with min_stb_run_time_CE > 0 (residential fallback)
- **Component Integration:** API → PMM internal logic → Core API / Storage / Timer integration
- **Multi-Mock Architecture:** AppEnginePMMMock (Core_4_0CommonMock + core_4_0Client_cfgMock + storage_utilCommonMock + AppEngine_pmmMock)

Test Case Details
=================

.. list-table::
  :widths: 5 45 30 20
  :header-rows: 1

  * - Sr. No.
    - Test Case Name
    - Scenarios Covered
    - Expected Result

  * - 1
    - RegisterCEScheduleRebootHandler_ValidHandlerTestPositive
    - Register a valid non-NULL CE schedule reboot callback handler. Verifies no crash and callback is accepted.
    - No crash; function completes successfully

  * - 2
    - RegisterCEScheduleRebootHandler_NullHandlerTestPositive
    - Register a NULL callback to de-register/clear the handler. Verifies no crash on NULL input.
    - No crash; NULL handler stored

  * - 3
    - RegisterCEScheduleRebootHandler_ReRegisterTestPositive
    - Call registration twice; second call overwrites the first callback. Verifies overwrite does not crash.
    - No crash; second handler replaces first

  * - 4
    - ControlCEScheduleReboot_NoConfirmationPendingNowTestNegative
    - Call ENGAPIPMMControlCEScheduleReboot with CE_SCHEDULE_REBOOT_NOW when f_ce_awaiting_confirmation is FALSE (default). No timer or download calls should be made.
    - Returns ERROR; no external calls

  * - 5
    - ControlCEScheduleReboot_NoConfirmationPendingPostponeTestNegative
    - Call with CE_SCHEDULE_REBOOT_POSTPONE when no confirmation is pending. No timer calls expected.
    - Returns ERROR; no external calls

  * - 6
    - ControlCEScheduleReboot_NoConfirmationPendingInvalidActionTestNegative
    - Call with CE_SCHEDULE_REBOOT_INVALID when no confirmation is pending.
    - Returns ERROR

  * - 7
    - PMM_Init_NormalModeClientCfgFailsTestPositive
    - PMM_Init with NORMAL_MODE, Client_AutoStandRebootConfig returns ERROR. AutoStandbyRebootInit skips timer setup. STORAGE_API_GetLastTunedChannel returns ERROR. StartStandbyWaitTimer not called.
    - Returns OK; TIMEUTIL_SetTimer not called

  * - 8
    - PMM_Init_GetStartupOperatingModeFailsTestNegative
    - APIGetStartupOperatingMode returns ERROR, stb_mode stays NORMAL_MODE. APISetSTBOperatingMode returns ERROR propagating to return value.
    - Returns ERROR (from APISetSTBOperatingMode)

  * - 9
    - PMM_Init_NormalModeClientCfgOKTimerStartedTestPositive
    - NORMAL_MODE, Client_AutoStandRebootConfig returns OK with non-zero min_stb_run_time. AutoStandbyRebootInit calls TIMEUTIL_SetTimer once for reboot timer.
    - Returns OK; TIMEUTIL_SetTimer called once

  * - 10
    - PMM_Init_StandbyModeClientCfgFailsTestPositive
    - STANDBY_MODE, Client_AutoStandRebootConfig returns ERROR. StartStandbyWaitTimer called: CLIENT_GetThresholdTimeInStandbyToStartActivity + TIMEUTIL_SetTimer once.
    - Returns OK; TIMEUTIL_SetTimer called once

  * - 11
    - PMM_Init_StandbyModeClientCfgOKTestPositive
    - STANDBY_MODE, Client_AutoStandRebootConfig returns OK. TIMEUTIL_SetTimer called twice: once for AutoStandbyRebootInit reboot timer, once for StartStandbyWaitTimer.
    - Returns OK; TIMEUTIL_SetTimer called twice

  * - 12
    - PMM_Init_StandbyModeLastTunedChannelPresentTestPositive
    - STANDBY_MODE, STORAGE_API_GetLastTunedChannel returns OK with a valid channel. ENGAPIStorageSetLastTunedChannel and STORAGE_API_PutLastTunedChannel are called.
    - Returns OK; last-tuned channel restored from NVRAM

  * - 13
    - PMM_Init_SetSTBOperatingModeFailsTestNegative
    - APIGetStartupOperatingMode succeeds but APISetSTBOperatingMode returns ERROR. The error is propagated as the return value.
    - Returns ERROR

  * - 14
    - PMM_Init_NormalModeCEConfigWithMinRunTimeCETestPositive
    - NORMAL_MODE, Client_AutoStandRebootConfig returns OK with both min_stb_run_time > 0 and min_stb_run_time_CE > 0. UpdateCEScheduleRebootEnabled proceeds beyond its early-exit path (min_stb_run_time_CE > 0): ENGAPIVideoguardGetCardStatus returns card not ready (L2 environment) → ce_bit_value = 0 → f_ce_schedule_reboot_enabled = FALSE (corrected behaviour validated). ce_is_commercial = FALSE → residential min_stb_run_time timer started via TIMEUTIL_SetTimer (AppEngine-internal). StartStandbyWaitTimer not called (NORMAL_MODE).
    - Returns OK; UpdateCEScheduleRebootEnabled residential path exercised; f_ce_schedule_reboot_enabled = FALSE

  * - 15
    - PMM_Init_StandbyModeCEConfigWithMinRunTimeCETestPositive
    - STANDBY_MODE, Client_AutoStandRebootConfig returns OK with min_stb_run_time > 0 and min_stb_run_time_CE > 0. UpdateCEScheduleRebootEnabled runs beyond early-exit; card not ready in L2 → ce_bit_value = 0 → f_ce_schedule_reboot_enabled = FALSE. ce_is_commercial = FALSE → min_stb_run_time timer started. StartStandbyWaitTimer also called (STANDBY_MODE, AppEngine-internal). STORAGE_API_GetLastTunedChannel returns ERROR.
    - Returns OK; residential fallback confirmed for STANDBY_MODE

Summary
=======

Total PMM Test Cases: **15** (in L2 build; 3 additional tests gated by ``#ifndef L2_TEST_BUILD``)

Test Breakdown:
  - ENGAPIPMMRegisterCEScheduleRebootHandler tests: **3** (3 positive)
  - ENGAPIPMMControlCEScheduleReboot tests: **3** (3 negative, accessible path)
  - PMM_Init tests: **9** (7 positive, 2 negative)

All tests follow L2 best practices with:
  - TestPositive/TestNegative suffix naming convention
  - EXPECT_CALL with exact .Times() counts per test
  - EXPECT_EQ assertions with specific expected values
  - Multi-mock inheritance for clean API mock dispatch

**Integration Paths Tested:**
  - ENGAPIPMMRegisterCEScheduleRebootHandler → callback storage
  - ENGAPIPMMControlCEScheduleReboot → f_ce_awaiting_confirmation state check → ERROR
  - PMM_Init → APIGetStartupOperatingMode → APISetSTBOperatingMode → AutoStandbyRebootInit → Client_AutoStandRebootConfig → TIMEUTIL_SetTimer
  - PMM_Init → AutoStandbyRebootInit → Client_AutoStandRebootConfig OK (min_stb_run_time_CE > 0) → UpdateCEScheduleRebootEnabled (card not ready, residential) → f_ce_schedule_reboot_enabled = FALSE → min_stb_run_time timer
  - PMM_Init → STANDBY_MODE → StartStandbyWaitTimer → TIMEUTIL_SetTimer
  - PMM_Init → RestoreLastTuneChannelIfPresent → STORAGE_API_GetLastTunedChannel → ENGAPIStorageSetLastTunedChannel

**Mock Infrastructure:**
  - AppEnginePMMMock (Core_4_0CommonMock + core_4_0Client_cfgMock + storage_utilCommonMock + AppEngine_pmmMock)
  - Per-test EXPECT_CALL configuration
  - NiceMock wrapper suppresses unexpected-call warnings for unrelated internal calls

----

Test Case Documentation for diagnosticsTest.cpp
-------------------------------------------------

This document provides a detailed summary of the L2 component-level test cases
implemented in the ``diagnosticsTest.cpp`` file.  The test cases validate the
integration paths within the AppEngine diagnostics module focusing on the
``ENGAPIGetHDMICECDiagInfo`` function (guarded by ``FEATURE_HDMI_CEC_SUPPORT``).

The test cases cover:

- NULL output-parameter guard
- APIGetDiagnosticParameter failure path
- APIGetDiagnosticParameter success path with data copy validation

Test Suite Overview
===================

The test suite for ``diagnosticsTest.cpp`` verifies the AppEngine diagnostics
component integration paths.

- **Negative Testing (2 tests):** NULL pointer rejection, backend API failure
- **Positive Testing (1 test):** Successful call with correct field copy
- **Component Integration:** ENGAPIGetHDMICECDiagInfo → APIGetDiagnosticParameter
  → HDMI_CEC_DIAGS struct population
- **Multi-Mock Architecture:** AppEngineDiagnosticsMultiMock (Core_4_0CommonMock only)
- **Parameter Validation:** NULL p_diag_info guard at API boundary
- **Return Value Consistency:** ERROR on NULL / backend failure; OK on success

Test Case Details
=================

The following table provides a detailed breakdown of the test cases.

.. list-table::
  :widths: 5 30 40 25
  :header-rows: 1

  * - Sr. No.
    - Test Case/Test Suite
    - Scenarios Covered
    - Expected Result

  * - 1
    - ENGAPIGetHDMICECDiagInfo_NullOutputParam_ReturnsErrorTestNegative
    - Negative test: p_diag_info is NULL.  The NULL guard at the top of
      ENGAPIGetHDMICECDiagInfo must prevent any call to
      APIGetDiagnosticParameter and return ERROR immediately.
    - Returns ERROR; APIGetDiagnosticParameter called 0 times

  * - 2
    - ENGAPIGetHDMICECDiagInfo_ApiGetDiagParamFails_ReturnsErrorTestNegative
    - Negative test: p_diag_info is a valid pointer but
      APIGetDiagnosticParameter returns ERROR.  Validates that the
      function propagates the error and leaves the output struct zeroed.
    - Returns ERROR; cec_opcode and cec_write_error_status remain 0

  * - 3
    - ENGAPIGetHDMICECDiagInfo_ApiGetDiagParamSucceeds_CopiesValuesTestPositive
    - Positive test: p_diag_info is valid and APIGetDiagnosticParameter
      returns OK with cec_opcode=0xAB and cec_write_error_status=0xCD.
      Validates that both fields are copied correctly into p_diag_info.
    - Returns OK; cec_opcode==0xAB; cec_write_error_status==0xCD

Summary
=======

Total diagnostics Test Cases: **3**

Test Breakdown:
  - ENGAPIGetHDMICECDiagInfo tests: **3** (1 positive, 2 negative)

All tests follow L2 best practices with:
  - TestPositive/TestNegative suffix naming convention
  - EXPECT_CALL with exact .Times() counts per test
  - EXPECT_EQ assertions with specific expected values
  - Feature guard FEATURE_HDMI_CEC_SUPPORT verified active via defines.mk

**Integration Paths Tested:**
  - ENGAPIGetHDMICECDiagInfo → NULL guard → ERROR (no backend call)
  - ENGAPIGetHDMICECDiagInfo → APIGetDiagnosticParameter(HDMI_CEC_DIAGNOSTICS)
    → ERROR → propagated as ERROR
  - ENGAPIGetHDMICECDiagInfo → APIGetDiagnosticParameter(HDMI_CEC_DIAGNOSTICS)
    → OK → cec_opcode / cec_write_error_status copied → OK

**Mock Infrastructure:**
  - AppEngineDiagnosticsMultiMock (Core_4_0CommonMock)
  - Per-test EXPECT_CALL setup with exact Times() counts
  - AppEngine-internal functions run as real code (not mocked)

----

Test Case Documentation for mhcclientTest.cpp
-----------------------------------------------

This document provides a detailed summary of the L2 component-level test cases implemented in the ``mhcclientTest.cpp`` file.
The test cases validate the integration paths within the AppEngine MHC client component for ``MHCCLIENT_EventHandler()``.

The test cases cover:

- NULL payload guard path
- Valid payload with successful Get/Put/ResetSettings sequence
- Get failure path (Put and ResetSettings skipped)
- Unknown event handling

Test Suite Overview
===================

The test suite for ``mhcclientTest.cpp`` verifies the AppEngine MHC client component integration paths.

- **Negative Testing (2 tests):** NULL payload rejection, Get-version failure (Put and Reset skipped)
- **Positive Testing (1 test):** Full integration path with real UTC time (Get/Put/Reset)
- **Unknown event Testing (1 test):** Unrecognised event returns ERROR with no API calls
- **Component Integration:** MHCCLIENT_EventHandler() → HandleTPListVersionChanged() → STORAGE_API_Get/Put/ResetSettings
- **Mock Architecture:** storage_utilCommonMock for all STORAGE_API_* calls; ENGAPIAppBaseGetCurrentUTCTimeAsLong() runs as real code

Test Case Details
=================

.. list-table::
  :widths: 5 45 30 20
  :header-rows: 1

  * - Sr. No.
    - Test Case Name
    - Scenarios Covered
    - Expected Result

  * - 1
    - MHCCLIENT_EventHandler_TPListVersionChanged_NullPayloadTestNegative
    - NULL payload pointer dispatched with AP_EV_MHC_CLIENT_TPLIST_VERSION_CHANGED. No STORAGE_API_* calls should be made.
    - Returns ERROR; no API calls

  * - 2
    - MHCCLIENT_EventHandler_TPListVersionChanged_ValidPayloadTestPositive
    - Valid non-NULL payload with Get returning OK. Full integration path: Get → real UTC time → Put → ResetSettings.
    - Returns OK; Get/Put/ResetSettings each called once

  * - 3
    - MHCCLIENT_EventHandler_TPListVersionChanged_GetVersionFailsTestNegative
    - Get returns ERROR. Put and ResetSettings must NOT be called; handler returns ERROR.
    - Returns ERROR; Put and ResetSettings not called

  * - 4
    - MHCCLIENT_EventHandler_UnknownEventTestNegative
    - Unrecognised event ID (0xDEADBEEF) with NULL payload. No STORAGE_API_* calls expected.
    - Returns ERROR; no API calls

Summary
=======

Total mhcclient Test Cases: **4**

Test Breakdown:
  - MHCCLIENT_EventHandler tests: **4** (1 positive, 2 negative, 1 unknown-event)

All tests follow L2 best practices with:
  - TestPositive/TestNegative suffix naming convention
  - EXPECT_CALL with exact .Times() counts per test
  - EXPECT_EQ assertions with specific expected values

**Integration Paths Tested:**
  - MHCCLIENT_EventHandler → NULL payload guard → ERROR (no backend call)
  - MHCCLIENT_EventHandler → HandleTPListVersionChanged → Get(OK) → real UTC → Put(OK) → ResetSettings(OK) → OK
  - MHCCLIENT_EventHandler → HandleTPListVersionChanged → Get(ERROR) → early return ERROR (Put/Reset skipped)
  - MHCCLIENT_EventHandler → unknown event → ERROR

**Mock Infrastructure:**
  - storage_utilCommonMock for all STORAGE_API_* dependencies
  - ENGAPIAppBaseGetCurrentUTCTimeAsLong() runs as real appbase.c code
  - Per-test EXPECT_CALL setup with exact Times() counts

----

Test Case Documentation for fpmonitorTest.cpp
-----------------------------------------------

This document provides a detailed summary of the L2 component-level test cases implemented in the ``fpmonitorTest.cpp`` file.
The test cases validate the integration paths within the AppEngine FP Monitor (Fingerprint Monitor) component using the event-based API.

The test cases cover:

- Event-based API (FPMONITOR_HandleEvent) with all event types (NIT_RECEIVED, OVERT_FP_RECEIVED, STANDBY, SIGNAL_STATUS, CA_PROBLEM, PMT_UPDATE)
- MTR and TT timer start/stop/restart management (FPMONITOR_StartTimer/StopTimer/RestartTimer)
- Timer callback flow testing (MTR timer callback, TT timer callback, complete sanction flow)
- Sanction OSD handler registration (ENGAPIRegisterFPMonitorSanctionOSDHandler)
- FP monitor state clearing (ENGAPIFPMonitorClearSanctionState)
- Event payload validation and error handling
- Edge cases including zero threshold time and timer state transitions

Test Suite Overview
===================

The test suite for ``fpmonitorTest.cpp`` verifies the AppEngine FP Monitor component integration paths through real component code from ``fpmonitor.c`` and ``appbase.c`` (TIMERUTIL). External dependencies (Core_4_0, Client_Cfg, storage_util) are mocked.

- **Positive Testing (26 tests):** Timer operations, NIT bootup/runtime restart, changed descriptor handling, OVERT_FP timer restart, STANDBY enter/exit, signal lost/restored, CA problem handling, CA stop-list reconfiguration, CA CLEAR unconditional start, handler registration, sanction clearing, timer callback flows, complete sanction flow, PMT_UPDATE handling
- **Negative Testing (21 tests):** Monitoring disabled paths, NULL payload errors, invalid event types, edge cases for standby/signal/CA/overt FP events, descriptor disable transitions, malformed NIT parsing failures, and zero threshold time edge case
- **Component Integration:** FPMONITOR_HandleEvent → event dispatcher → HandleNewNitReceived/HandleOvertFPReceived/HandleStandbyMode/HandleSignalLockStatus/HandleCAViewingProblem/HandleNewPMTUpdate
- **Event-Based Architecture:** All operations driven through FPMONITOR_HandleEvent with FP_MONITOR_EVENT_PAYLOAD union; event types: NIT_RECEIVED, OVERT_FP_RECEIVED, STANDBY, SIGNAL_STATUS, CA_PROBLEM, PMT_UPDATE, NONE, MAX
- **Timer Architecture:** TIMERUTIL_StartTimer/StopTimer (real appbase.c code) → APISetTimerCallback/APIClearTimerCallback (mocked)
- **Timer Callback Testing:** Direct invocation of real timer callbacks (FPMonitorMTRTimerCallback, FPMonitorThresholdTimerCallback) to validate MTR→TT→Sanction flow

Test Case Details
=================

.. list-table::
  :widths: 5 45 30 20
  :header-rows: 1

  * - Sr. No.
    - Test Case Name
    - Scenarios Covered
    - Expected Result

  * - 1
    - FPMONITOR_StartTimer_MonitoringEnabled_StartsTimerTestPositive
    - Positive test: Monitoring enabled via NIT_RECEIVED event. FPMONITOR_StartTimer called. Verifies MTR timer started via APISetTimerCallback.
    - Returns OK; timer started

  * - 2
    - FPMONITOR_StartTimer_MonitoringDisabled_NoOpTestNegative
    - Negative test: Monitoring disabled (default state). FPMONITOR_StartTimer no-op.
    - Returns OK; no timer start

  * - 3
    - FPMONITOR_StopTimer_ActiveTimer_StopsTimerTestPositive
    - Positive test: Active MTR timer stopped via FPMONITOR_StopTimer. APIClearTimerCallback called once.
    - void; timer cleared

  * - 4
    - FPMONITOR_StopTimer_NoActiveTimer_NoOpTestNegative
    - Negative test: No active timer. FPMONITOR_StopTimer no-op.
    - void; no crash

  * - 5
    - FPMONITOR_RestartTimer_ActiveTimer_RestartsTimerTestPositive
    - Positive test: Monitoring enabled; active timer. FPMONITOR_RestartTimer stop-and-restart sequence verified.
    - Returns OK; clear then set

  * - 6
    - FPMONITOR_RestartTimer_MonitoringDisabled_NoOpTestNegative
    - Negative test: Monitoring disabled. FPMONITOR_RestartTimer no-op.
    - Returns OK; no operations

  * - 7
    - FPMONITOR_HandleEvent_NITReceivedEnabledBootup_StartsTimerTestPositive
    - Positive test: NIT_RECEIVED event with enabled NIT. Runtime case (not bootup in L2) validates NIT parsing without automatic timer start.
    - Returns OK

  * - 8
    - FPMONITOR_HandleEvent_NITReceivedDisabled_NoTimerTestNegative
    - Negative test: NIT_RECEIVED with disabled NIT buffer. No timer started.
    - Returns OK; no timer

  * - 9
    - FPMONITOR_HandleEvent_NITReceivedRuntimeRunning_RestartsTimerTestPositive
    - Positive test: Runtime NIT_RECEIVED with running timer. Timer restarted.
    - Returns OK; restart

  * - 10
    - FPMONITOR_HandleEvent_OvertFPRunningTimer_RestartsTimerTestPositive
    - Positive test: OVERT_FP_RECEIVED with timer running. Timer restarted.
    - Returns OK; restart

  * - 11
    - FPMONITOR_HandleEvent_OvertFPMonitoringDisabled_NoOpTestNegative
    - Negative test: OVERT_FP_RECEIVED with monitoring disabled. No-op.
    - Returns OK; no operations

  * - 12
    - FPMONITOR_HandleEvent_OvertFPTimerStopped_NoOpTestNegative
    - Negative test: OVERT_FP_RECEIVED with monitoring enabled but timer in stopped state (e.g., STOPPED_FOR_SIGNAL_LOSS). OVERT_FP only restarts already-running timers per design. Tests defensive code path when state is not MTR_TIMER_RUNNING or THRESHOLD_TIMER_RUNNING.
    - Returns OK; no timer restart

  * - 13
    - FPMONITOR_HandleEvent_StandbyEnter_StopsTimerTestPositive
    - Positive test: STANDBY event with STANDBY_MODE. Timer stopped.
    - Returns OK; timer cleared

  * - 14
    - FPMONITOR_HandleEvent_StandbyNullPayload_ReturnsErrorTestNegative
    - Negative test: STANDBY event with NULL payload. Parameter validation.
    - Returns ERROR

  * - 15
    - FPMONITOR_HandleEvent_StandbyExit_HandledTestPositive
    - Positive test: STANDBY event with NORMAL_MODE. Logged; PMT_UPDATE handles restart.
    - Returns OK

  * - 16
    - FPMONITOR_HandleEvent_SignalLost_StopsTimerTestPositive
    - Positive test: SIGNAL_STATUS event with TUNING_STATUS_NOT_LOCKED. Timer stopped.
    - Returns OK; timer cleared

  * - 17
    - FPMONITOR_HandleEvent_SignalStatusNullPayload_ReturnsErrorTestNegative
    - Negative test: SIGNAL_STATUS event with NULL payload. Parameter validation.
    - Returns ERROR

  * - 18
    - FPMONITOR_HandleEvent_CAProblemCardNotInserted_StopsTimerTestPositive
    - Positive test: CA_PROBLEM event with APP_CA_MSG_INSERT_CARD. Timer stopped (exempt CA problem).
    - Returns OK; timer cleared

  * - 19
    - FPMONITOR_HandleEvent_CAProblemClearMessage_StartsTimerTestPositive
    - Positive test: CA_PROBLEM CLEAR message after INSERT_CARD. Timer started unconditionally.
    - Returns OK; timer started

  * - 20
    - FPMONITOR_HandleEvent_CAProblemNullPayload_ReturnsErrorTestNegative
    - Negative test: CA_PROBLEM event with NULL payload. Parameter validation.
    - Returns ERROR

  * - 21
    - FPMONITOR_HandleEvent_CAProblemMonitoringDisabled_NoOpTestNegative
    - Negative test: CA_PROBLEM with monitoring disabled. No-op.
    - Returns OK; no operations

  * - 22
    - FPMONITOR_HandleEvent_CAProblemMultipleTypes_HandlesAllTestPositive
    - Positive test: Multiple exempt CA message types (INSERT_CARD, CARD_INVALID, SERVICE_BLOCKED, etc.). All handled.
    - Returns OK for all

  * - 23
    - ENGAPIRegisterFPMonitorSanctionOSDHandler_ValidCallback_SucceedsTestPositive
    - Positive test: Register non-NULL sanction OSD handler.
    - void; no crash

  * - 24
    - ENGAPIRegisterFPMonitorSanctionOSDHandler_NullCallback_AcceptedTestNegative
    - Negative test: Register NULL handler (caller responsibility).
    - void; no crash

  * - 25
    - ENGAPIFPMonitorClearSanctionState_MonitoringEnabled_RestartsTimerTestPositive
    - Positive test: Monitoring enabled. ENGAPIFPMonitorClearSanctionState restarts timer.
    - void; timer restarted

  * - 26
    - ENGAPIFPMonitorClearSanctionState_MonitoringDisabled_NoOpTestNegative
    - Negative test: Monitoring disabled. ENGAPIFPMonitorClearSanctionState no-op.
    - void; no timer start

  * - 27
    - FPMONITOR_HandleEvent_EventNone_ReturnsErrorTestNegative
    - Negative test: FP_MONITOR_EVENT_NONE event. Invalid event type.
    - Returns ERROR

  * - 28
    - FPMONITOR_HandleEvent_InvalidEventType_ReturnsErrorTestNegative
    - Negative test: Event type beyond FP_MONITOR_EVENT_MAX. Invalid.
    - Returns ERROR

  * - 29
    - FPMONITOR_HandleEvent_NITReceivedNegativeScenarios_HandledCorrectlyTestNegative
    - Negative test: NIT_RECEIVED scenarios - STANDBY_MODE no timer, disabled monitoring, parsing failure, runtime disabled.
    - Varies per scenario

  * - 30
    - FPMONITOR_HandleEvent_NITReceivedRuntimeUnchangedDescriptor_NoTimerActionTestPositive
    - Positive test: Runtime NIT_RECEIVED with identical descriptor data does not restart or stop timers because descriptor-change detection suppresses timer actions.
    - Returns OK; no timer action

  * - 31
    - FPMONITOR_HandleEvent_NITReceivedRuntimeChangedEnabledDescriptor_RestartsTimerTestPositive
    - Positive test: Runtime NIT_RECEIVED with a different valid 5-byte enabled descriptor restarts monitoring with updated values.
    - Returns OK; timer restarted

  * - 32
    - FPMONITOR_HandleEvent_NITReceivedRuntimeChangedShortDisabledDescriptor_StopsTimerTestNegative
    - Negative test: Runtime NIT_RECEIVED with short disabled descriptor ``0x02 0x00`` disables monitoring and stops the active timer.
    - Returns OK; timer stopped

  * - 33
    - FPMONITOR_HandleEvent_NITReceivedRuntimeChangedFullDisabledDescriptor_StopsTimerTestNegative
    - Negative test: Runtime NIT_RECEIVED with full-length disabled descriptor ``0x05 0x00 0x0F 0x05 0x0A`` disables monitoring and stops the active timer.
    - Returns OK; timer stopped

  * - 34
    - FPMONITOR_HandleEvent_NITReceivedInvalidDescriptorSizes_StopTimerTestNegative
    - Negative test: Malformed NIT payload sizes (for example ``0x04,0x00`` or declared-size mismatch data) are rejected and stop the active timer.
    - Returns ERROR; timer stopped

  * - 35
    - FPMONITOR_HandleEvent_StandbyNegativeScenarios_HandledCorrectlyTestNegative
    - Negative test: STANDBY no-op scenarios - monitoring disabled, timer stopped, resume to NORMAL_MODE.
    - void; no operations

  * - 36
    - FPMONITOR_HandleEvent_SignalStatusNegativeScenarios_HandledCorrectlyTestNegative
    - Negative test: SIGNAL_STATUS no-op scenarios - monitoring disabled, timer stopped, signal restored no immediate restart.
    - void; no operations

  * - 37
    - FPMONITOR_HandleEvent_SignalRestoredTimerRunning_RestartsTimerTestPositive
    - Positive test: Signal restored does NOT restart timer directly (waits for PMT_UPDATE). Validates design constraint.
    - void; no restart

  * - 38
    - FPMONITOR_HandleEvent_CAProblemNegativeScenarios_HandledCorrectlyTestNegative
    - Negative test: CA_PROBLEM no-op scenarios - monitoring disabled, timer stopped, CLEAR when disabled.
    - void; no operations

  * - 39
    - FPMONITOR_HandleEvent_CAClearMessage_RestartsTimerTestPositive
    - Positive test: CA CLEAR message after CA problem. Timer restarted.
    - void; timer restarted

  * - 40
    - FPMONITOR_HandleEvent_CAProblemStopListChanges_AppliedPerNotificationTestPositive
    - Positive test: Updated CA OSD stop-list data from ``CLIENT_GetFPMonitorCAOSDExemptionList`` is honored on subsequent CA notifications, so removed numbers stop affecting FP monitor and newly configured numbers do.
    - Returns OK; stop behaviour follows latest list

  * - 41
    - FPMONITOR_HandleEvent_NullPayloadForRequiredEvents_ReturnsErrorTestNegative
    - Negative test: NULL payload for events requiring payload (STANDBY, SIGNAL_STATUS, CA_PROBLEM).
    - Returns ERROR

  * - 42
    - FPMONITOR_HandleEvent_PMTUpdateMonitoringDisabled_NoOpTestNegative
    - Negative test: FP_MONITOR_EVENT_PMT_UPDATE with monitoring disabled. Returns OK without any timer operations.
    - Returns OK; no timer operations

  * - 43
    - FPMonitorMTRTimerCallback_Invoked_StartsTTTimerTestPositive
    - Positive test: MTR timer callback invocation starts Threshold Timer (TT). Tests complete timer transition: MTR expires → TT starts. Simulates timer expiry by invoking real callback via timer_proc. APIMalloc does real malloc() to capture timer node pointer.
    - TT timer started via APISetTimerCallback

  * - 44
    - FPMonitorTTTimerCallback_Invoked_InvokesSanctionHandlerTestPositive
    - Positive test: Complete sanction flow - MTR expires → TT starts → TT expires → NotifySanctionEvent invokes registered sanction OSD handler. Tests full timer cascade to sanction notification via real callbacks with real malloc() for timer nodes.
    - Sanction handler invoked with auto_tune_time parameter

  * - 45
    - CompleteSanctionFlow_MTRToTTToNotification_SuccessTestPositive
    - Positive test: End-to-end sanction flow validation. Enable monitoring → Start MTR → MTR expires → TT starts → TT expires → Sanction notification. Validates complete timer cascade and state transitions through all phases.
    - Sanction state reached after TT expiry

  * - 46
    - FPMonitorMTRCallback_ZeroThresholdTime_AppliesSanctionImmediatelyTestNegative
    - Negative test: Edge case with threshold_time=0 in NIT configuration. MTR callback does NOT start TT timer but applies sanction immediately via NotifySanctionEvent. Tests TT timer bypass scenario.
    - No TT timer started; sanction applied immediately

Summary
=======

Total fpmonitor Test Cases: **46**

Test Breakdown:
  - FPMONITOR_StartTimer tests: **2** (1 positive, 1 negative)
  - FPMONITOR_StopTimer tests: **2** (1 positive, 1 negative)
  - FPMONITOR_RestartTimer tests: **2** (1 positive, 1 negative)
  - FP_MONITOR_EVENT_NIT_RECEIVED tests: **8** (3 positive, 5 negative)
  - FP_MONITOR_EVENT_OVERT_FP_RECEIVED tests: **3** (1 positive, 2 negative)
  - FP_MONITOR_EVENT_STANDBY tests: **3** (2 positive, 1 negative)
  - FP_MONITOR_EVENT_SIGNAL_STATUS tests: **3** (1 positive, 2 negative)
  - FP_MONITOR_EVENT_CA_PROBLEM tests: **6** (3 positive, 3 negative)
  - FP_MONITOR_EVENT_PMT_UPDATE tests: **1** (1 negative)
  - ENGAPIRegisterFPMonitorSanctionOSDHandler tests: **2** (1 positive, 1 negative)
  - ENGAPIFPMonitorClearSanctionState tests: **2** (1 positive, 1 negative)
  - Event validation tests: **2** (2 negative)
  - Comprehensive negative scenarios: **4** (4 negative)
  - Additional CA/Signal tests: **3** (2 positive, 1 negative)
  - Timer callback flow tests: **4** (3 positive, 1 negative)

All tests follow L2 best practices with:
  - TestPositive/TestNegative suffix naming convention
  - EXPECT_CALL with exact .Times() counts per test
  - EXPECT_EQ assertions with specific expected values
  - ON_CALL in SetUp for defaults (APIMalloc, APIFree, APIGetSTBOperatingMode, APISetTimerCallback, APIClearTimerCallback)
  - VerifyAndClearExpectations to avoid TearDown() interference
  - Direct timer callback invocation for MTR→TT→Sanction flow validation

**Integration Paths Tested:**
  - FPMONITOR_HandleEvent(NIT_RECEIVED) → HandleNewNitReceived → ParseFPMonitorNitLinkageDescriptor → ENGAPIDvbSimGetLinkageService (real) → CLIENT_GetLinkageTypePerFeature/STORAGE_API_GetGeneralSettings/CLIENT_GetPrimaryBroadcasterNetworkId/APIGetNITLinkageDescriptor (mocked) → Bootup check (ENGAPISystemGetSTBOpertingMode real → APIGetSTBOperatingMode mocked) / Runtime check (timer state) → FPMONITOR_StartTimer or RestartTimer
  - FPMONITOR_HandleEvent(OVERT_FP_RECEIVED) → HandleOvertFPReceived → timer state check → FPMONITOR_RestartTimer
  - FPMONITOR_HandleEvent(STANDBY) → HandleStandbyMode → STANDBY_MODE: FPMONITOR_StopTimer / NORMAL_MODE: logged
  - FPMONITOR_HandleEvent(SIGNAL_STATUS) → HandleSignalLockStatus → TUNING_STATUS_NOT_LOCKED: FPMONITOR_StopTimer / TUNING_STATUS_LOCKED: logged (PMT_UPDATE handles restart)
  - FPMONITOR_HandleEvent(CA_PROBLEM) → HandleCAViewingProblem → IsExemptCAViewingProblem (real) / IsCAMsgNumInFPMonitorStopList → exempt or configured stop-list hit: FPMONITOR_StopTimer / CLEAR: FPMONITOR_StartTimer when recovering from CA-problem state
  - FPMONITOR_HandleEvent(PMT_UPDATE) → HandleNewPMTUpdate → STREAMSTATE_GetCurrentDecoderServiceLocator (real) → IsHomeNetworkService (real) → VIDEOGUARD_IsCurrentServiceScrambled (real) → Third-party/FTA: FPMONITOR_StopTimer / Home network + Scrambled: FPMONITOR_StartTimer
  - FPMONITOR_StartTimer → TIMERUTIL_StartTimer (real appbase.c) → APIMalloc (mocked) → APISetTimerCallback (mocked)
  - FPMONITOR_StopTimer → TIMERUTIL_StopTimer (real) → APIClearTimerCallback (mocked) → APIFree (mocked)
  - FPMONITOR_RestartTimer → StopTimer → StartTimer chain
  - MTR Timer Callback Flow: FPMonitorMTRTimerCallback (real, invoked via timer_proc) → CalculateThresholdTimerDelay (real) → TIMERUTIL_StartTimer (TT timer, real) → APISetTimerCallback (mocked)
  - TT Timer Callback Flow: FPMonitorThresholdTimerCallback (real, invoked via timer_proc) → NotifySanctionEvent (real) → ENGAPIAppBaseGetCurrentUTCTimeAsLong (real) → f_sanction_handler callback (registered)
  - Complete Sanction Flow: NIT_RECEIVED → FPMONITOR_StartTimer → MTR timer_proc → TT timer_proc → NotifySanctionEvent → Sanction applied

**Mock Infrastructure:**
  - AppEngineFPMonitorMocks (Core_4_0CommonMock + core_4_0Client_cfgMock + storage_utilCommonMock)
  - Per-test EXPECT_CALL setup with exact Times() counts
  - AppEngine-internal functions (fpmonitor.c, appbase.c TIMERUTIL, dvbsim.c, storage.c, system.c) run as real code
  - Timer callback testing uses real malloc() to capture TIMER_NODE pointers for direct callback invocation

----

Test Case Documentation for stateengineinitTest.cpp
-----------------------------------------------------

This document provides a detailed summary of the L2 component-level test cases
implemented in the ``stateengineinitTest.cpp`` file.  The test cases validate
the integration paths within the AppEngine Statistics Engine init module for
the ``ENGAPIStatisticsEngineGetChannelLcnList`` public API and the static
helper ``PopulateSEListParamFromChannelType`` (tested indirectly).

The test cases cover:

- NULL pointer validation (count, lcn_list)
- Zero count guard
- Unsupported list_type rejection
- Successful MOST_WATCHED and RECENT_WATCHED channel list retrieval
- Error propagation from SEQUERYAPI_GetList (SESTATUS_ERROR,
  SESTATUS_TABLE_EMPTY)
- Max-count capping (SE_MAX_MOST_WATCHED_CHANNELS=20,
  SE_MAX_RECENT_WATCHED_CHANNELS=10)
- SE_LIST_PARAM field verification for both list types
- list_user_id propagation from SECONFIGAPI_GetConfigParam
- Empty-result success (SESTATUS_OK with num_items=0)

Test Suite Overview
============
The test suite for ``stateengineinitTest.cpp`` verifies the AppEngine Statistics
Engine init component integration paths.

- **Negative Testing (6 tests):** NULL count, NULL lcn_list, zero count,
  unsupported list_type, SESTATUS_ERROR from GetList, SESTATUS_TABLE_EMPTY
  from GetList
- **Positive Testing (8 tests):** MOST_WATCHED success, RECENT_WATCHED
  success, MOST_WATCHED count capping, RECENT_WATCHED count capping,
  MOST_WATCHED SE_LIST_PARAM field verification, RECENT_WATCHED SE_LIST_PARAM
  field verification, user_id propagation, empty-result success
- **Component Integration:** ENGAPIStatisticsEngineGetChannelLcnList →
  PopulateSEListParamFromChannelType → SECONFIGAPI_GetConfigParam →
  SEQUERYAPI_GetList
- **Multi-Mock Architecture:** AppEngineStatEngineInitMultiMock
  (Core_4_0CommonMock + MHC_STATISTICS_ENGINECommonMock)
- **Parameter Validation:** NULL pointer and zero-count guards at API boundary
- **Return Value Consistency:** ERROR on all failure paths; OK on success

Test Case Details
=================

The following table provides a detailed breakdown of the test cases.

.. list-table::
  :widths: 5 30 40 25
  :header-rows: 1

  * - Sr. No.
    - Test Case Name
=======
ChannelSegmentation Component Tests (channelsegmentationTest.cpp)
-----------------------------------------------------------------

This section documents the L2 component-level tests for ``cscampaign.c``,
``csprofile.c``, and ``channelsegmentation.c`` (EVOLUTION-484 changes and
Coverity fixes).

Profile acquisition release regression (Part 4)
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

``ProfileReadFailurePerformsTerminalSyncReleaseBeforeFileCleanup`` uses real
acquisition, Profile generation and file utilities. A failed Profile open still
finishes processing, releases its module synchronously and only then removes the
source file. The expected call order is file-open failure -> core Sync deletion ->
file removal; no asynchronous acknowledgement is injected.
Only the core file/MHC boundaries are mocked. Acquisition test state is reset
independently of Campaign state between fixtures.

Profile result tests now explicitly drive saved millisecond expiry payloads
through real ``TIMERUTIL_Handler``. This exercises the retained AppEngine
continuations rather than assuming generation returns completed results.

Part 6 adds cached reevaluation without a new file open: matured updates and
eligible card-ready events reuse definitions after fresh STB preparation.
Acquisition cleanup and latest-pending carousel work retain priority.
The session host integration check links actual Profile/acquisition/file code
and TIMERUTIL callback/start/handler/stop functions, verifying cached recovery
after file removal and deferred work after download failure cleanup. Its boundary
stubs observe storage/promo calls; they do not validate Campaign runtime behavior.
This host check does not substitute for the registered native L2 suite or STB
timing validation, which remain unexecuted locally.

Profile slicing integration regressions (Part 7)
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

Four new cases drive the real TIMERUTIL handler and Profile/file paths:

- Four record callbacks use input already read/closed before generation returns
  and do not publish definitions before exact EOF.
- Truncation in the fourth replacement record preserves accepted definitions
  and terminates the continuation.
- Core timer registration failure releases loaded input without leaving work
  active.
- TIMERUTIL node-allocation failure cancels the core registration.

The existing bouquet/ZIP allocation-failure case now fails the ZIP-array size,
not an obsolete allocation-call number that included timer allocations. It
asserts that ZIP failure occurred and all observed allocations were released.
The standalone host selection passed these five checked-in cases with actual
APPBASE allocation/OFS and TIMERUTIL functions under ASan/UBSan.
Only relevant mock signatures and minimal header glue are loaded; this is not
the full registered native L2 build.

Test cases cover:

- **CSCAMPAIGN_GenerateSegmentedServiceList:** file-open failure path.
- **CSPROFILE_GetApplicableProfiles:** data-not-ready guard (memcpy_s
  dest-size fix, EVOLUTION-484).
- **CSCAMPAIGN_GetCampaignFileInfo:** file-open failure with "NA" fallback.
- **CSPROFILE_GetProfileFileInfo:** both-NULL output parameters guard
  (commit 2b35489a).
- **ENGAPICSGetSwitchedServiceInfo:** NULL parameter guard (Coverity CWE-476
  fix: ``&&`` changed to ``||``).
- **CSCAMPAIGN_GenerateSegmentedServiceList:** zero enhanced services path
  (Coverity CWE-190 QuickSort guard fix).
- **Profile acquisition cleanup:** three ``ProfileCleanup_*`` cases cover
  missing RAM files, propagation of genuine removal errors with retry, and
  not-found on retry after successful deletion but failed metadata clear.
  In SafeC builds a failed metadata clear returns an error before setting
  acquisition IDLE; non-SafeC builds use the standard-library fallback
  without treating its pointer return value as a SafeC status.
  ``ReleaseCSProfile`` runs as real code; only the core ``APIOfsObjectRemove``
  and MHC core delete boundary are mocked. Profile removal calls the core API
  directly so products without the optional ``ENABLE_OFS`` wrapper still link.
  Successful MHC release is never repeated, and completed cleanup performs no
  further file removal. Campaign cleanup remains unchanged.
- **Queued Profile parsing:** the bouquet/ZIP allocation-failure, personal-bit
  and NULL-list cases capture platform timer IDs and user data, then dispatch
  the real ``TIMERUTIL_Handler(AP_EV_MISC_TIMER_EXPIRED, ...)`` until
  ``CSPROFILE_IsProcessing`` clears. Assertions run only after buffered reads,
  close and cleanup finish. The ZIP failure targets ``MAX_ZIPCODE_LENGTH``
  rather than an allocation ordinal and verifies bouquet storage is freed.
  Timer cancellation removes captured registrations, and teardown checks that
  none remain queued.

.. list-table::
  :widths: 5 50 55 40
  :header-rows: 1

  * - Sr. No.
    - Test Case/Test Suite
    - Scenarios Covered
    - Expected Result

  * - 1
    - ENGAPIStatisticsEngineGetChannelLcnList_NullCountTestNegative
    - Negative test: count pointer is NULL. NULL guard fires before any SE
      API call. No SECONFIGAPI_GetConfigParam or SEQUERYAPI_GetList calls.
    - Returns ERROR; no SE API calls

  * - 2
    - ENGAPIStatisticsEngineGetChannelLcnList_NullLcnListTestNegative
    - Negative test: lcn_list pointer is NULL. NULL guard fires before any
      SE API call. No SECONFIGAPI_GetConfigParam or SEQUERYAPI_GetList calls.
    - Returns ERROR; no SE API calls

  * - 3
    - ENGAPIStatisticsEngineGetChannelLcnList_ZeroCountTestNegative
    - Negative test: *count == 0 on entry. capped_max = 0; *count reset to 0;
      zero-count guard fires before PopulateSEListParamFromChannelType.
      No SE API calls.
    - Returns ERROR; no SE API calls

  * - 4
    - ENGAPIStatisticsEngineGetChannelLcnList_UnsupportedListTypeTestNegative
    - Negative test: list_type = (SE_CHANNEL_LIST_TYPE)99 (unknown).
      SECONFIGAPI_GetConfigParam called once (user-id fetch before switch).
      PopulateSEListParamFromChannelType returns ERROR.
      SEQUERYAPI_GetList must NOT be called.
    - Returns ERROR; SECONFIGAPI_GetConfigParam called once; GetList not called

  * - 5
    - ENGAPIStatisticsEngineGetChannelLcnList_MostWatchedGetListOKTestPositive
    - Positive test: Full integration path for MOST_WATCHED.
      SECONFIGAPI_GetConfigParam sets user_id=1.
      SEQUERYAPI_GetList returns SESTATUS_OK with num_items=5.
      *count is updated to 5.
    - Returns OK; *count=5

  * - 6
    - ENGAPIStatisticsEngineGetChannelLcnList_RecentWatchedGetListOKTestPositive
    - Positive test: Full integration path for RECENT_WATCHED.
      SECONFIGAPI_GetConfigParam sets user_id=2.
      SEQUERYAPI_GetList returns SESTATUS_OK with num_items=3.
      *count is updated to 3.
    - Returns OK; *count=3

  * - 7
    - ENGAPIStatisticsEngineGetChannelLcnList_GetListReturnsErrorTestNegative
    - Negative test: SEQUERYAPI_GetList returns SESTATUS_ERROR.
      Error propagation from SE backend to API return value.
      *count remains 0.
    - Returns ERROR; *count=0

  * - 8
    - ENGAPIStatisticsEngineGetChannelLcnList_GetListTableEmptyTestNegative
    - Negative test: SEQUERYAPI_GetList returns SESTATUS_TABLE_EMPTY (3).
      Any SESTATUS other than SESTATUS_OK maps to ERROR per design.
    - Returns ERROR

  * - 9
    - ENGAPIStatisticsEngineGetChannelLcnList_MostWatchedCountCappedTestPositive
    - Positive test: *count=25 > SE_MAX_MOST_WATCHED_CHANNELS (20).
      Cap is applied in PopulateSEListParamFromChannelType.
      SEQUERYAPI_GetList sees num_items=20 on entry; returns 20 items.
      *count updated to 20.
    - Returns OK; num_items to GetList is 20; *count=20

  * - 10
    - ENGAPIStatisticsEngineGetChannelLcnList_RecentWatchedCountCappedTestPositive
    - Positive test: *count=15 > SE_MAX_RECENT_WATCHED_CHANNELS (10).
      Cap applied in PopulateSEListParamFromChannelType.
      SEQUERYAPI_GetList sees num_items=10 on entry; returns 10 items.
      *count updated to 10.
    - Returns OK; num_items to GetList is 10; *count=10

  * - 11
    - ENGAPIStatisticsEngineGetChannelLcnList_MostWatchedParamVerifyTestPositive
    - Positive test: Verify SE_LIST_PARAM fields for MOST_WATCHED type.
      SE_LIST_PARAM captured via SaveArg on SEQUERYAPI_GetList.
      list_type=MOST_WATCHED_CHANNEL, sort_type=SE_LIST_SORT_TYPE_RANK,
      sort_order=DESCENDING, filter=NON_RADIO_CHANNELS.
    - Returns OK; all SE_LIST_PARAM fields correct

  * - 12
    - ENGAPIStatisticsEngineGetChannelLcnList_RecentWatchedParamVerifyTestPositive
    - Positive test: Verify SE_LIST_PARAM fields for RECENT_WATCHED type.
      SE_LIST_PARAM captured via SaveArg.
      list_type=RECENT_WATCHED_CHANNEL, sort_type=SE_LIST_SORT_TYPE_TIME,
      sort_order=DESCENDING, filter=NON_RADIO_CHANNELS.
    - Returns OK; list_type==RECENT_WATCHED_CHANNEL; sort_type==TIME

  * - 13
    - ENGAPIStatisticsEngineGetChannelLcnList_UserIdSetFromConfigParamTestPositive
    - Positive test: list_user_id in SE_LIST_PARAM is set from the value
      written by SECONFIGAPI_GetConfigParam (user_id=7).
      SE_LIST_PARAM captured via SaveArg; list_user_id verified.
    - Returns OK; SE_LIST_PARAM.list_user_id==7

  * - 14
    - ENGAPIStatisticsEngineGetChannelLcnList_GetListOKZeroItemsTestPositive
    - Positive test: SEQUERYAPI_GetList returns SESTATUS_OK with num_items=0
      (empty but successful result). Function returns OK with *count=0.
    - Returns OK; *count=0
    - CSCAMPAIGN_GenerateSegmentedServiceList_FileOpenFailTestNegative
    - APIOfsObjectOpen returns NOT_OK; CSUTIL_GetCampaignFileData fails.
      Function exits without accessing campaign data structures.
    - void; APIOfsObjectOpen called once; no crash

  * - 2
    - CSPROFILE_GetApplicableProfiles_DataNotReadyTestNegative
    - CSPROFILE_GenerateProfileIdList called first with APIOfsObjectOpen
      returning NOT_OK (resets f_cs_profile_data_status to NOT_AVAILABLE).
      CSPROFILE_GetApplicableProfiles then called.
    - Returns ERROR; memcpy_s not reached

  * - 3
    - CSCAMPAIGN_GetCampaignFileInfo_FileOpenFailTestNegative
    - f_campaign_data.num_campaigns == 0; APIOfsObjectOpen returns NOT_OK.
      Called with valid version and file_name output pointers.
    - Returns OK; version == 0xFFFF; file_name == "NA"

  * - 4
    - CSPROFILE_GetProfileFileInfo_BothNullParamsTestNegative
    - Both version and file_name output pointers are NULL.
      No file I/O is triggered; function evaluates
      ``(NULL != version || NULL != file_name)`` as false and takes the
      else branch.
    - Returns NOT_OK; APIOfsObjectOpen not called

  * - 5
    - ENGAPICSGetSwitchedServiceInfo_NullServLocTestNegative
    - serv_loc is NULL; switched_serv_info is a valid pointer.
      Before the fix, ``&&`` condition evaluated to false here, allowing
      execution to dereference the NULL serv_loc. After the fix, ``||``
      triggers the early return. Validates Coverity CWE-476 fix.
    - Returns ERROR; no crash or NULL dereference

  * - 6
    - ENGAPICSGetSwitchedServiceInfo_NullSwitchedServInfoTestNegative
    - switched_serv_info is NULL; serv_loc is a valid pointer.
      Before the fix, ``&&`` would not catch this (only both-NULL triggered
      the guard). After the fix, ``||`` triggers the early return.
      Validates Coverity CWE-476 fix.
    - Returns ERROR; no crash or NULL dereference

  * - 7
    - CSCAMPAIGN_GenerateSegmentedServiceList_ZeroEnhancedSrvsNoQuickSortCrashTestPositive
    - APIOfsObjectOpen fails; f_enhanced_seg_srvs_list.num_enhanced_seg_srvs
      stays at 0. Verifies the ``if (num_enhanced_seg_srvs > 0)`` QuickSort
      guard prevents underflow (``0 - 1`` for USHORT → 0xFFFF) from reaching
      QuickSort. Validates Coverity CWE-190 fix.
    - Function completes without crash; QuickSort not called with -1 as high

  * - 8
    - CSCAMPAIGN_GenerateSegmentedServiceList_ParseCampaignDataFailsFirstCampaignTestNegative
    - Valid campaign binary injected; APIMalloc fails on 3rd call (enhanced_seg_srvs
      for campaign 0). ParseCampaignData returns NOT_OK with campaigns_cnt == 0.
      Guard ``if (campaigns_cnt > 0)`` prevents USHORT underflow (0 → 0xFFFF).
    - No crash; FreeServiceCampaignData not called with 0xFFFF count

  * - 9
    - CSCAMPAIGN_GenerateAndGetFileInfo_FileOpenFailErrorPropagatedTestNegative
    - Documents error propagation from CSUTIL_GetFileData (EVOLUTION-484 Change 2).
      APIOfsObjectOpen returns NOT_OK twice (once per function).
      Call 1: CSCAMPAIGN_GenerateSegmentedServiceList → CSUTIL_GetCampaignFileData →
      APIOfsObjectOpen NOT_OK → exits; num_campaigns stays 0.
      Call 2: CSCAMPAIGN_GetCampaignFileInfo → num_campaigns == 0 → retries file
      read → APIOfsObjectOpen NOT_OK → "NA" fallback path.
    - status == OK; version == 0xFFFF; file_name == "NA"

.. _csprofile_l2_testcases_summary:

csprofileTest.cpp
=================

Overview
--------

This L2 test suite validates the AppEngine channel segmentation profile (csprofile)
component integration. The tests target ``CSPROFILE_HandleStbAttributeUpdate`` and
``CSPROFILE_GenerateProfileIdList`` APIs from ``csprofile.c``.

These tests cover the code paths affected by EVOLUTION-393 and EVOLUTION-484 bug fixes:

- **Fix 1:** ``ParseProfiletAttributes()`` - ``pb_list_data`` overflow prevention
  (``BITNUMBERAND``/``BITNUMBEROR`` count bounds check)
- **Fix 2:** ``CSPROFILE_HandleStbAttributeUpdate()`` - full 8-byte zip code comparison
  using ``MAX_ZIPCODE_STRING_LENGTH`` instead of skipping first 2 bytes
- **Fix 3:** ``CompareAttributes()`` - ``CASERVICE_ID_AND`` while-loop break when
  ``output_data_size == 0``
- **Change B:** The one-byte wire attribute count still supports up to 255 tags;
  no ordered attribute array is retained. Presence flags drive fixed cheap-first
  stages, with independent linked personal-bit group evaluation.
- **Fix 5 (EVOLUTION-484):** ``status |= APPBASE_OFSClose(objtag)`` - error status from
  ``APPBASE_OFSRead`` preserved when closing file (was overwritten by ``=``)

AppEngine-internal functions (``ENGAPIVideoguardGetCardStatus``, ``TIMEUTIL_*``,
``APPBASE_Malloc``, etc.) compile and run as real code via ``src.mk``. Only external
component dependencies (``Core_4_0``, ``storage_util``, ``client_cfg``) are mocked.

Test Environment Notes
----------------------

- The Profile input buffer uses ``memmove_s`` for overlapping compaction.
  The already-linked ``ciscosafecCommonMock.cpp`` supplies its C-linkage wrapper,
  and the Profile fixture provides bounds-checked, overlap-aware move behavior.
  ``positive_MemmoveCompactsOverlappingProfileBuffer`` verifies that this wrapper
  links and compacts ``"abcdef"`` to ``"cdef"`` while preserving termination.
- ``ENGAPIVideoguardGetCardStatus``: Returns ``CA_CARD_REMOVED`` (0) in the L2
  environment because the static card-status variable is zero-initialised.
- ``CSUTIL_GetProfileFileData``: Returns error/no-data because no profile file
  exists in the L2 test environment.
- ``STORAGE_API_PutChannelSegmentationInfo``: Must NOT be called when the card is
  not ready or when profile parsing fails.

Test Cases
----------

.. list-table::
   :widths: 5 45 35 15
   :header-rows: 1

   * - S.No.
     - Test Case ID
     - Test Description
     - Expected Result

   * - 1
     - positive_CSPROFILE_HandleStbAttributeUpdate_CardNotReady
     - Positive test: Calls CSPROFILE_HandleStbAttributeUpdate with ZIP_CODE,
       BOUQUET_ID, and BITNUMBEROR attributes when card status is CA_CARD_REMOVED
       (default L2 state). Verifies no storage API is called, validating the
       early-exit card-not-ready guard is effective for all impacted attribute types.
     - Returns without crash; STORAGE_API_Get/PutChannelSegmentationInfo not called

   * - 2
     - negative_CSPROFILE_GenerateProfileIdList_ProfileFileNotAvailable
     - Negative test: Calls CSPROFILE_GenerateProfileIdList when no profile file
       is available in the L2 environment (CSUTIL_GetProfileFileData fails).
       Verifies graceful error handling path; no storage NVRAM access triggered.
     - Returns without crash; STORAGE_API_GetChannelSegmentationInfo not called

   * - 3
     - positive_CSPROFILE_HandleStbAttributeUpdate_AllImpactedAttributesCardNotReady
     - Positive test: Calls CSPROFILE_HandleStbAttributeUpdate with all three
       attribute types directly impacted by EVOLUTION-393 fixes (ZIP_CODE,
       BITNUMBEROR, CASERVICE_ID) when card is not ready. Validates that the
       card-not-ready guard prevents storage writes for all fixed code paths.
     - STORAGE_API_PutChannelSegmentationInfo never called; no crash

   * - 4
     - positive_CSPROFILE_GenerateProfileIdList_UnavailableFileTestPositive
     - Calls CSPROFILE_GenerateProfileIdList with the file unavailable, then
       verifies the initial result remains unavailable. Replaces the obsolete
       ordered-array size assertion following Change B.
     - CSPROFILE_GetApplicableProfiles returns NOT_OK; zero IDs; no storage access

   * - 5
     - negative_CSPROFILE_GenerateProfileIdList_OFSOpenFailStatusNotOkPropagatedTestNegative
     - Negative test (EVOLUTION-484 Change 2): APIOfsObjectOpen returns NOT_OK;
       CSUTIL_GetFileData returns NOT_OK; ParseProfileAndFetchSTBData exits early;
       f_cs_profile_data_status stays NOT_AVAILABLE. Documents error propagation
       path complementing the status |= APPBASE_OFSClose fix: NOT_OK from OFSOpen
       propagates through the full chain. Confirmed by CSPROFILE_GetApplicableProfiles
       returning ERROR.
     - CSPROFILE_GetApplicableProfiles returns ERROR; no NVRAM access

Summary
=======

Total stateengineinit Test Cases: **14**

Test Breakdown:
  - NULL/invalid parameter tests: **4** (4 negative)
  - SEQUERYAPI_GetList result handling tests: **4** (2 positive, 2 negative)
  - Max-count capping tests: **2** (2 positive)
  - SE_LIST_PARAM field verification tests: **3** (3 positive)
  - User ID propagation test: **1** (1 positive)

All tests follow L2 best practices with:
  - TestPositive/TestNegative suffix naming convention
  - EXPECT_CALL with exact .Times() counts per test
  - EXPECT_EQ assertions with specific expected values
  - SE_LIST_PARAM captured via SaveArg for field-level verification
  - lambda Invoke to inject return values (user_id, num_items)

**Integration Paths Tested:**
  - ENGAPIStatisticsEngineGetChannelLcnList → NULL count guard → ERROR
  - ENGAPIStatisticsEngineGetChannelLcnList → NULL lcn_list guard → ERROR
  - ENGAPIStatisticsEngineGetChannelLcnList → zero-count guard → ERROR
  - ENGAPIStatisticsEngineGetChannelLcnList →
    PopulateSEListParamFromChannelType (unknown type) → ERROR
  - ENGAPIStatisticsEngineGetChannelLcnList →
    PopulateSEListParamFromChannelType (MOST_WATCHED) →
    SECONFIGAPI_GetConfigParam → SEQUERYAPI_GetList (OK) → *count updated → OK
  - ENGAPIStatisticsEngineGetChannelLcnList →
    PopulateSEListParamFromChannelType (RECENT_WATCHED) →
    SECONFIGAPI_GetConfigParam → SEQUERYAPI_GetList (OK) → *count updated → OK
  - ENGAPIStatisticsEngineGetChannelLcnList → SEQUERYAPI_GetList
    (SESTATUS_ERROR) → ERROR
  - ENGAPIStatisticsEngineGetChannelLcnList → SEQUERYAPI_GetList
    (SESTATUS_TABLE_EMPTY) → ERROR
  - Count capping: max_count > SE_MAX_MOST_WATCHED_CHANNELS → capped at 20
  - Count capping: max_count > SE_MAX_RECENT_WATCHED_CHANNELS → capped at 10
  - SE_LIST_PARAM population: MOST_WATCHED → MOST_WATCHED_CHANNEL / RANK /
    DESCENDING / NON_RADIO_CHANNELS
  - SE_LIST_PARAM population: RECENT_WATCHED → RECENT_WATCHED_CHANNEL / TIME
  - list_user_id propagation from SECONFIGAPI_GetConfigParam

**Mock Infrastructure:**
  - AppEngineStatEngineInitMultiMock (Core_4_0CommonMock +
    MHC_STATISTICS_ENGINECommonMock)
  - Per-test EXPECT_CALL configuration with exact Times() counts
  - statengineinit.c compiled as real code from src.mk (not mocked)

Historical EVOLUTION-484 channelsegmentation L2 case breakdown: **9**

Test Breakdown:
  - CSCAMPAIGN_GenerateSegmentedServiceList tests: **4** (2 negative, 2 positive)
  - CSPROFILE_GetApplicableProfiles tests: **1** (1 negative)
  - CSCAMPAIGN_GetCampaignFileInfo tests: **2** (2 negative; 1 standalone, 1 in chain)
  - CSPROFILE_GetProfileFileInfo tests: **1** (1 negative)
  - ENGAPICSGetSwitchedServiceInfo tests: **2** (2 negative, Coverity CWE-476)

**Integration Paths Tested (channelsegmentationTest.cpp):**
  - CSCAMPAIGN_GenerateSegmentedServiceList → CSUTIL_GetCampaignFileData (real) → APPBASE_OFSOpen (real) → APIOfsObjectOpen (mocked, NOT_OK)
  - CSPROFILE_GetApplicableProfiles → f_cs_profile_data_status guard (returns ERROR when NOT_AVAILABLE)
  - CSCAMPAIGN_GetCampaignFileInfo → CSUTIL_GetCampaignFileData (real) → APIOfsObjectOpen (mocked, NOT_OK) → "NA" fallback via strcpy_s (mocked with real strncpy)
  - CSPROFILE_GetProfileFileInfo → NULL-parameter guard (both NULL → returns NOT_OK without file I/O)
  - ENGAPICSGetSwitchedServiceInfo → NULL serv_loc || NULL switched_serv_info → early return with ERROR (Coverity CWE-476 fix)
  - CSCAMPAIGN_GenerateSegmentedServiceList → num_enhanced_seg_srvs == 0 → QuickSort guard fires (Coverity CWE-190 fix)
  - CSCAMPAIGN_GenerateSegmentedServiceList + CSCAMPAIGN_GetCampaignFileInfo chain → both calls fail OFSOpen → "NA" defaults confirm error propagation (EVOLUTION-484 Change 2 context)

**Mock Infrastructure (channelsegmentationTest.cpp):**
  - AppEngineChannelSegmentationMocks (Core_4_0CommonMock + AppEngineCommonMock + ciscosafecCommonMock)
  - Per-test EXPECT_CALL with exact Times() counts for APIOfsObjectOpen
  - ON_CALL defaults for APIMalloc/APIFree (real malloc/free), memset_s/memcpy_s/strcpy_s (real implementations)
  - AppEngine-internal functions (cscampaign.c, csprofile.c, channelsegmentation.c, csutil.c, appbase.c, TIMERUTIL_*) run as real code

Total csprofile L2 Test Cases: **5**

Test Breakdown:
  - CSPROFILE_HandleStbAttributeUpdate tests: **2** (2 positive)
  - CSPROFILE_GenerateProfileIdList tests: **3** (1 negative existing, 1 positive EVOLUTION-484 Change 1, 1 negative EVOLUTION-484 Change 2)

All tests follow L2 best practices with:
  - positive_/negative_ prefix naming convention for csprofileTest.cpp
  - TestPositive/TestNegative suffix naming convention for channelsegmentationTest.cpp
  - EXPECT_CALL with exact .Times() counts per test
  - Real AppEngine source compilation via src.mk

**Integration Paths Tested (csprofileTest.cpp):**
  - CSPROFILE_HandleStbAttributeUpdate → ENGAPIVideoguardGetCardStatus (real) → CA_CARD_REMOVED → early exit (no STORAGE_API call)
  - CSPROFILE_GenerateProfileIdList → CSUTIL_GetProfileFileData (real) → file read failure → ParseProfileFile error path → no STORAGE_API call
  - CSPROFILE_GenerateProfileIdList with file unavailable → initial result remains unavailable, with zero IDs and no storage access
  - CSPROFILE_GenerateProfileIdList (APIOfsObjectOpen NOT_OK) → CSPROFILE_GetApplicableProfiles returns ERROR (f_cs_profile_data_status = NOT_AVAILABLE) (EVOLUTION-484 Change 2)

**Mock Infrastructure (csprofileTest.cpp):**
  - AppEngineCsProfileL2Mocks (Core_4_0CommonMock + core_4_0Client_cfgMock + storage_utilCommonMock + cmcf_evolutionMock)
  - Per-test EXPECT_CALL setup with exact Times() counts (Times(0) to assert no spurious calls)
  - AppEngine-internal functions (csprofile.c, videoguard.c, appbase.c) run as real code

----

Test Case Documentation for systemTest.cpp
------------------------------------------

This document provides a detailed summary of the L2 component-level test cases
implemented in the ``systemTest.cpp`` file. The test cases validate both the
HDMI hotplug disconnect handling path and the system key-handler behaviour in
``system.c``.

The test cases cover:

- Disconnect event while HDMI CEC is enabled and the box is in standby
- Disconnect event while HDMI CEC is enabled and the box remains in normal mode
- Disconnect event while HDMI CEC is disabled
- Disconnect event when HDMI CEC settings retrieval fails
- Disconnect event when STB operating-mode retrieval fails
- Mute key handling in normal mode, standby mode, sanction-applied state, and
  sanction-cleared state
- Volume-up key handling in normal mode, standby mode, sanction-applied state,
  and sanction-cleared state
- Volume-down key handling in normal mode, standby mode, sanction-applied state,
  and sanction-cleared state
- Real FP monitor sanction transitions used to validate sanction-dependent key
  suppression and sanction-cleared recovery paths

Test Suite Overview
===================

The test suite for ``systemTest.cpp`` verifies the AppEngine system HDMI event
and key-handler integration paths.

- **Negative Testing (1 test):** standby + CEC enabled suppresses EPG notification
- **Positive Testing (16 tests):** four HDMI disconnect notification paths and
  twelve key-handler paths across mute, volume-up, and volume-down inputs
- **Component Integration:** ``SYSTEM_HDMIEventHandler`` → ``HDMI_EventHandler``
  → ``ENGAPIStorageGetHDMICECSettings`` / ``ENGAPISystemGetSTBOpertingMode`` /
  ``ENGAPIHIDEFSetEnable``; ``SYSTEM_KeyHandler`` →
  ``APIGetSTBOperatingMode`` / ``STORAGE_VolumeMute`` /
  ``STORAGE_VolumeChange`` / ``ENGAPIFPMonitorIsSanctionApplied``
- **Sanction State Integration:** real ``FPMONITOR_HandleEvent`` /
  ``FPMONITOR_StartTimer`` / ``ENGAPIFPMonitorClearSanctionState`` flows are
  used to transition between sanction-applied and sanction-cleared states
- **Multi-Mock Architecture:** ``AppEngineSystemMultiMock``
  (``Core_4_0CommonMock`` + ``core_4_0Client_cfgMock`` +
  ``storage_utilCommonMock`` + ``AppEngineCommonMock``)

Summary
=======

Total system Test Cases: **17**

Test Breakdown:
  - ``SYSTEM_HDMIEventHandler`` tests: **5** (4 positive, 1 negative)
  - ``SYSTEM_KeyHandler`` tests: **12** (12 positive)
  - Mute-key tests: **4**
  - Volume-up tests: **4**
  - Volume-down tests: **4**

All tests follow L2 best practices with:
  - exact ``EXPECT_CALL`` counts for external interfaces
  - specific ``EXPECT_EQ`` return-value assertions
  - real AppEngine-internal FP-monitor sanction state transitions
  - teardown cleanup for timer and sanction state isolation between cases

**Integration Paths Tested:**
  - ``SYSTEM_HDMIEventHandler`` → HDMI CEC settings read → operating-mode read
    when applicable → AV output disable → HDMI listener notification or
    suppression
  - ``SYSTEM_KeyHandler`` (mute) → operating-mode read → sanction check →
    ``STORAGE_VolumeMute`` or suppression
  - ``SYSTEM_KeyHandler`` (volume up/down) → operating-mode read → sanction
    check → ``STORAGE_VolumeChange(APP_KEY_UP/APP_KEY_DOWN)`` or suppression
  - FP-monitor sanction setup → MTR timer expiry → TT timer expiry →
    ``ENGAPIFPMonitorIsSanctionApplied``
  - FP-monitor sanction clear → ``ENGAPIFPMonitorClearSanctionState`` → restart
    timer path → sanction-cleared key handling

**Key Behaviour Validated:**
  - Standby mode suppresses mute and volume actions
  - Sanction-applied state suppresses mute and volume actions even in
    ``NORMAL_MODE``
  - Sanction-cleared state restores normal mute and volume behaviour
