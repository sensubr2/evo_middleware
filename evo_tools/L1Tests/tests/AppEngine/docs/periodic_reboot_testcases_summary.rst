Periodic Reboot Test Cases Documentation
========================================

This document provides detailed documentation for the test cases implemented in `periodicrebootTest.cpp`. It includes descriptions of the test scenarios, use cases, and the expected results for each test case. This documentation is based on the existing test cases and the provided context.

Component Under Test
--------------------

*   **Component:** Periodic Reboot
*   **Source File:** `periodicreboot.c`
*   **Test File:** `periodicrebootTest.cpp`

Test Suite Overview
-------------------

The test suite for `periodicreboot` focuses on verifying the correct operation of the periodic reboot feature. This includes:

*   **Initialization:** Testing the `PeriodicReboot_Init` function's ability to correctly initialize the periodic reboot feature, including reading settings from client files and NVRAM.
*   **Error Handling:** Ensuring that the system gracefully handles various error scenarios, such as failures in retrieving settings, NVRAM access errors, and API failures.
*   **Reboot Reason Handling:** Verifying the correct caching and resetting of the reboot reason, especially when the reason is `PERIODIC_REBOOT_REASON_AUTOMATIC`.
*   **Handler Registration:** Testing the `ENGAPIPeriodicRebootRegisterStatusHandler` function's ability to register and unregister status handlers.
*   **Reboot Control:** Testing the `ENGAPISetPeriodicRebootControlStatus` function's ability to trigger the reboot flow, handle timeouts, and manage different operating modes.
*   **NVRAM Interaction:** Validating the correct interaction with NVRAM for storing and retrieving periodic reboot information.
*   **AMS Integration:** Verifying the correct posting of AMS data when the AMS feature is enabled.
* **Reboot flow**: Verifying the complete reboot flow with different scenarios.
* **XTV Integration**: Verifying the correct interaction with XTV.
* **AppBase Integration**: Verifying the correct interaction with AppBase.
* **System Integration**: Verifying the correct interaction with System.
* **Storage Integration**: Verifying the correct interaction with Storage.

Test Case Details
-----------------

The following table provides a detailed breakdown of the test cases, their objectives, scenarios covered, and expected outcomes.

.. list-table::
   :widths: 5 30 40 25
   :header-rows: 1

   * - Sr.No.
     - Test Case/Test Suite Name
     - Scenarios covered
     - Expected Result
   * - 1
     - ``periodicReboot_Init_ClientGetSettingsFailsTestNegative``
     - Verify handling of `CLIENT_GetDefaultPeriodicRebootSettings` failure.
       `CLIENT_GetDefaultPeriodicRebootSettings` returns `ERROR`.
     - Error message logged, `STORAGE_API_GetPeriodicRebootInfo` called.
   * - 2
     - ``periodicReboot_Init_StorageGetInfoFailsTestNegative``
     - Verify handling of `STORAGE_API_GetPeriodicRebootInfo` failure.
       `STORAGE_API_GetPeriodicRebootInfo` returns `ERROR`.
     - Error message logged.
   * - 3
     - ``periodicReboot_Init_RebootReasonAutomaticCachedTestPositive``
     - Verify caching and resetting of `PERIODIC_REBOOT_REASON_AUTOMATIC`.
       `reboot_reason` is `PERIODIC_REBOOT_REASON_AUTOMATIC` in NVRAM.
     - `reboot_reason` is cached as `PERIODIC_REBOOT_REASON_AUTOMATIC`, reset to `PERIODIC_REBOOT_REASON_REGULAR` in NVRAM.
   * - 4
     - ``periodicReboot_Init_StoragePutInfoFailsTestNegative``
     - Verify handling of `STORAGE_API_PutPeriodicRebootInfo` failure.
       `STORAGE_API_PutPeriodicRebootInfo` returns `ERROR`.
     - Error message logged, cached reboot reason remains `PERIODIC_REBOOT_REASON_AUTOMATIC`.
   * - 5
     - ``periodicReboot_Init_HappyPathTestPositive``
     - Verify successful initialization with all calls succeeding.
       All API calls succeed.
     - Settings are properly initialized.
   * - 6
     - ``periodicReboot_Init_WithAMSFeatureEnabledTestPositive``
     - Verify AMS data posting when AMS feature is enabled.
       `FEATURE_AMS` is defined, `reboot_reason` is `PERIODIC_REBOOT_REASON_AUTOMATIC`.
     - AMS data is posted with `AMS_REBOOT_REASON_AUTOMATIC`.
   * - 7
     - ``ENGAPIPeriodicRebootRegisterStatusHandler_RegisterMultipleHandlerTestPositive``
     - Verify registering a valid handler function.
       Registering a valid handler.
     - Handler registered without errors.
   * - 8
     - ``ENGAPIPeriodicRebootRegisterStatusHandler_RegisterMultipleHandlersTestPositive``
     - Verify registering multiple handlers sequentially.
       Registering multiple handlers.
     - New handler replaces the previous one.
   * - 9
     - ``ENGAPIPeriodicRebootRegisterStatusHandler_RegisterSameHandlerMultipleTimesTestPositive``
     - Verify registering the same handler multiple times.
       Registering the same handler multiple times.
     - No errors, handler registered.
   * - 10
     - ``ENGAPIPeriodicRebootRegisterStatusHandler_UnregisterWithoutRegistrationTestNegative``
     - Verify unregistering without prior registration.
       Unregistering without prior registration.
     - No errors.
   * - 11
     - ``ENGAPISetPeriodicRebootControlStatusTimeOutNormalModeTestPositive``
     - Verify reboot flow with `PERIODIC_REBOOT_CONTROL_STATUS_TIMEOUT` in `NORMAL_MODE`.
       Reboot state is `AWAITING_CONFIRMATION`, STB is in `NORMAL_MODE`.
     - Full reboot flow triggered, `APIResetSTB` called, NVRAM updated with correct values.
   * - 12
     - ``ENGAPISetPeriodicRebootControlStatusTimeOutStandbyModeTestPositive``
     - Verify reboot flow with `PERIODIC_REBOOT_CONTROL_STATUS_TIMEOUT` in `STANDBY_MODE`.
       STB is in `STANDBY_MODE`.
     - Full reboot flow triggered, `APIResetSTB` called, NVRAM updated with correct values.
   * - 13
     - ``ENGAPISetPeriodicRebootControlStatusTimeOutGetSB_OperatingModeErrorTestNegative``
     - Verify reboot flow with `PERIODIC_REBOOT_CONTROL_STATUS_TIMEOUT` when `ENGAPISystemGetSTBOpertingMode` fails.
       `ENGAPISystemGetSTBOpertingMode` returns `ERROR`.
     - Full reboot flow triggered, `APIResetSTB` called, NVRAM updated with correct values.
   * - 14
     - ``ENGAPISetPeriodicRebootControlStatusStoragePutFailureTestNegative``
     - Verify reboot flow aborts when `STORAGE_API_PutPeriodicRebootInfo` fails.
       `STORAGE_API_PutPeriodicRebootInfo` returns `ERROR`.
     - Reboot flow aborted, no `OSTimeDly` or `APIResetSTB` called.
   * - 15
     - ``ENGAPISetPeriodicRebootControlStatusGetAudioMuteUTCFailureTestNegative``
     - Verify reboot flow aborts when `ENGAPIStorageGetAudioVolume`, `ENGAPIAppBaseGetCurrentUTCTimeAsLong`, or `ENGAPISystemGetMuteState` fails.
       `ENGAPIStorageGetAudioVolume`, `ENGAPIAppBaseGetCurrentUTCTimeAsLong`, or `ENGAPISystemGetMuteState` returns `ERROR`.
     - Reboot flow aborted, no `OSTimeDly` or `APIResetSTB` called.
   * - 16
     - ``ENGAPISetPeriodicRebootControlStatusSetXTVLastPlaybackPositionFailureTestNegative``
     - Verify reboot flow aborts when `ENGAPIXtvEimSetXTVLastPlaybackPosition` fails.
       `ENGAPIXtvEimSetXTVLastPlaybackPosition` returns `XSTATUS_ERROR`.
     - Reboot flow aborted, no `OSTimeDly` or `APIResetSTB` called.
   * - 17
     - ``ENGAPISetPeriodicRebootControlStatusGetCurrentDecoderLocatorFailureTestNegative``
     - Verify reboot flow aborts when `ENGAPIStreamStateGetCurrentDecoderLocator` fails.
       `ENGAPIStreamStateGetCurrentDecoderLocator` returns `XSTATUS_ERROR`.
     - Reboot flow aborted, no `OSTimeDly` or `APIResetSTB` called.
   * - 18
     - ``ENGAPISetPeriodicRebootControlStatusGetPlayPositionFailureTestNegative``
     - Verify reboot flow aborts when `ENGAPIStreamStateGetPlayPosition` fails.
       `ENGAPIStreamStateGetPlayPosition` returns `XSTATUS_ERROR`.
     - Reboot flow aborted, no `OSTimeDly` or `APIResetSTB` called.
   * - 19
     - ``ENGAPISetPeriodicRebootControlStatusGetCurrentDecoderInfoLiveTestNegative``
     - Verify reboot flow aborts when `ENGAPIStreamStateGetCurrentDecoderInfo` returns `STREAM_TYPE_LIVE`.
       `ENGAPIStreamStateGetCurrentDecoderInfo` returns `STREAM_TYPE_LIVE`.
     - Reboot flow aborted, no `OSTimeDly` or `APIResetSTB` called.
   * - 20
     - ``ENGAPISetPeriodicRebootControlStatusGetCurrentDecoderInfoFailureTestNegative``
     - Verify reboot flow aborts when `ENGAPIStreamStateGetCurrentDecoderInfo` fails.
       `ENGAPIStreamStateGetCurrentDecoderInfo` returns `XSTATUS_ERROR`.
     - Reboot flow aborted, no `OSTimeDly` or `APIResetSTB` called.
   * - 21
     - ``ENGAPISetPeriodicRebootControlStatusGetEngineStateLiveTestNegative``
     - Verify reboot flow aborts when `SYSTEM_GetEngineState` returns `ENGINE_SYSTEM_STATE_LIVE`.
       `SYSTEM_GetEngineState` returns `ENGINE_SYSTEM_STATE_LIVE`.
     - Reboot flow aborted, no `OSTimeDly` or `APIResetSTB` called.
   * - 22
     - ``ENGAPISetPeriodicRebootControlStatusAutoSnoozeTestPositive``
     - Verify handling of `PERIODIC_REBOOT_CONTROL_STATUS_AUTO_SNOOZE`.
       `PERIODIC_REBOOT_CONTROL_STATUS_AUTO_SNOOZE` is received.
     - Reboot flow aborted, no `STORAGE_API_PutPeriodicRebootInfo`, `OSTimeDly`, or `APIResetSTB` called.
   * - 23
     - ``ENGAPISetPeriodicRebootControlStatusManualSnoozeTestPositive``
     - Verify handling of `PERIODIC_REBOOT_CONTROL_STATUS_MANUAL_SNOOZE`.
       `PERIODIC_REBOOT_CONTROL_STATUS_MANUAL_SNOOZE` is received.
     - Reboot flow aborted, no `STORAGE_API_PutPeriodicRebootInfo`, `OSTimeDly`, or `APIResetSTB` called.
   * - 24
     - ``ENGAPISetPeriodicRebootControlStatusOutOffRangeTestNegative``
     - Verify handling of out-of-range input.
       Invalid input (e.g., 99) is received.
     - Reboot flow aborted, no `STORAGE_API_PutPeriodicRebootInfo`, `OSTimeDly`, or `APIResetSTB` called.
   * - 25
     - ``periodicReboot_Handler_MultipleOfIntervalTestPositive``
     - Verify `PeriodicRebootHandling` is called when `time_from_bootup` is a multiple of `f_periodic_reboot_interval_time`.
       `time_from_bootup` is a multiple of `f_periodic_reboot_interval_time`.
     - `PeriodicRebootHandling` is indirectly tested, `receivedRebootPeriod` is `PERIODIC_REBOOT_PERIOD_WARNING`.
   * - 26
     - ``periodicReboot_Handler_NotMultipleOfIntervalTestNegative``
     - Verify `PeriodicRebootHandling` is not called when `time_from_bootup` is not a multiple of `f_periodic_reboot_interval_time`.
       `time_from_bootup` is not a multiple of `f_periodic_reboot_interval_time`.
     - `PeriodicRebootHandling` is not called.
   * - 27
     - ``periodicReboot_Handler_IsPeriodicRebootEnabledFalseTestNegative``
     - Verify `PeriodicRebootHandling` is not called when `IsPeriodicRebootEnabled` returns `false`.
       `IsPeriodicRebootEnabled` returns `false`.
     - `PeriodicRebootHandling` is not called.
   * - 28
     - ``periodicReboot_Handler_IsMinPeriodicRebootTimeCompletedFalseTestNegative``
     - Verify `PeriodicRebootHandling` is not called when `IsMinPeriodicRebootTimeCompleted` returns `false`.
       `IsMinPeriodicRebootTimeCompleted` returns `false`.
     - `PeriodicRebootHandling` is not called.
   * - 29
     - ``periodicReboot_Handler_IsSystemTimeAvailableFalseTestNegative``
     - Verify `PeriodicRebootHandling` is not called when `APPBASE_IsSystemTimeAvailable` returns `false`.
       `APPBASE_IsSystemTimeAvailable` returns `false`.
     - `PeriodicRebootHandling` is not called, `APPBASE_IsBoxWithinOperatingPeriod` is not called.
   * - 30
     - ``periodicReboot_Handler_IsMaxPeriodicRebootTimeCompletedTrueTestPositive``
     - Verify `PeriodicRebootHandling` is called when `IsMaxPeriodicRebootTimeCompleted` returns `true`.
       `IsMaxPeriodicRebootTimeCompleted` returns `true`.
     - `PeriodicRebootHandling` is indirectly tested, `f_periodic_reboot_period` is set to `PERIODIC_REBOOT_PERIOD_THRESHOLD`.
   * - 31
     - ``periodicReboot_Handler_IsBoxWithinRebootWindowPeriodFalseTestNegative``
     - Verify `PeriodicRebootHandling` is not called when `IsBoxWithinRebootWindowPeriod` returns `false`.
       `IsBoxWithinRebootWindowPeriod` returns `false`.
     - `PeriodicRebootHandling` is not called.
   * - 32
     - ``periodicReboot_Handler_IsBoxInStandbyOperatingModeTrueTestPositive``
     - Verify `PeriodicRebootHandling` is called when `IsBoxInStandbyOperatingMode` returns `true`.
       `IsBoxInStandbyOperatingMode` returns `true`.
     - `PeriodicRebootHandling` is indirectly tested, `AttemptPeriodicRebootInStandbyMode` is called.
   * - 33
     - ``periodicReboot_Handler_StoragePutInfoFailsTestNegative``
     - Verify `PeriodicRebootHandling` is called and `AttemptPeriodicRebootInStandbyMode` but handles `STORAGE_API_PutPeriodicRebootInfo` returning ERROR.
       `IsBoxInStandbyOperatingMode` returns `TRUE` and `STORAGE_API_PutPeriodicRebootInfo` returns `ERROR`.
     - `PeriodicRebootHandling` indirectly tested, `AttemptPeriodicRebootInStandbyMode` called, reboot not performed due to NVRAM error.
   * - 34
     - ``periodicReboot_Handler_IsBoxInactiveFalseTestNegative``
     - Verify `PeriodicRebootHandling` is not called when `IsBoxInactive` returns `false`.
       `IsBoxInactive` returns `false`.
     - `PeriodicRebootHandling` is not called, `AttemptPeriodicRebootInNormalMode` is not called.
   * - 35
     - ``periodicReboot_Handler_IsReminderConflictExistTrueTestNegative``
     - Verify `NotifyPeriodicReboot` is not called when `IsReminderConflictExist` returns `true`.
       `IsReminderConflictExist` returns `true`.
     - `PeriodicRebootHandling` is indirectly tested, `NotifyPeriodicReboot` is not called.
   * - 36
     - ``periodicReboot_Handler_IsRecordingConflictExistTrueTestNegative``
     - Verify `NotifyPeriodicReboot` is not called when `IsRecordingConflictExist` returns `true`.
       `IsRecordingConflictExist` returns `true`.
     - `PeriodicRebootHandling` is indirectly tested, `NotifyPeriodicReboot` is not called.
   * - 37
     - ``periodicReboot_Handler_NotifyPeriodicRebootToItvTestPositive``
     - Verify `PeriodicRebootHandling` will send notification to ITV if `ENGAPIStatesGetApplicationType` returns `A_ITV`.
       `ENGAPIStatesGetApplicationType` returns `A_ITV`.
     - `PeriodicRebootHandling` is indirectly tested, notification sent to ITV.
   * - 38
     - ``periodicReboot_HandleStandbyMode_EnterStandbyTestPositive``
     - Verify `PeriodicReboot_HandleStandbyMode` captures UTC time when entering standby mode.
       `new_opr_mode` is `STANDBY_MODE`.
     - UTC time captured, no errors.
   * - 39
     - ``periodicReboot_HandleStandbyMode_EnterStandbyGetUtcFailsTestNegative``
     - Verify `PeriodicReboot_HandleStandbyMode` handles failure when getting UTC time.
       `ENGAPIAppBaseGetCurrentUTCTimeAsLong` returns `ERROR`.
     - Error logged, no further actions.
   * - 40
     - ``periodicReboot_HandleStandbyMode_EnterNormalModeTimerNotRunningTestPositive``
     - Verify `PeriodicReboot_HandleStandbyMode` handles entering normal mode when the timer is not running.
       `new_opr_mode` is `NORMAL_MODE`, timer not running.
     - No action, no errors.
   * - 41
     - ``periodicReboot_HandleStandbyMode_EnterNormalModeTimerRunningTestPositive``
     - Verify `PeriodicReboot_HandleStandbyMode` clears the timer when entering normal mode and the timer is running.
       `new_opr_mode` is `NORMAL_MODE`, timer running.
     - Timer cleared, running status reset.
   * - 42
     - ``periodicReboot_HandleStandbyMode_InvalidModeTestNegative``
     - Verify `PeriodicReboot_HandleStandbyMode` handles an invalid operating mode.
       `new_opr_mode` is an invalid value.
     - No action, no errors.