EvoPlatform API Test Cases Documentation
=========================================

This document provides detailed documentation for the test cases implemented in `EvoPlatform_apiTest.cpp`. It includes descriptions of the test scenarios, use cases, and the expected results for each test case.

Component Under Test
--------------------

*   **Component:** EvoPlatform
*   **Source File:** `EvoPlatform.c`
*   **Test File:** `EvoPlatform_apiTest.cpp`

Test Suite Overview
-------------------

The test suite for `EvoPlatform` focuses on verifying the correct operation of the following functions:
* `PLATFORM_setSTBHouseholdId`: Responsible for setting the STB household ID in the engine.
* `PLATFORM_getCommercialIconInfo`: Retrieves commercial icon information from the system.
* `PLATFORM_registerForVwsEventNotifications`: Registers or unregisters for VWS event notifications in the system.
* `PLATFORM_acquireAudioResources`: Acquires audio resources for the platform.
* `PLATFORM_releaseAudioResources`: Releases audio resources for the platform.
* `PLATFORM_registerForNotifications`: Registers or unregisters for battery status notifications in the system.
* `PLATFORM_clearBroadcasterNetworkTuneTimer`: Clears the broadcaster network tune timer.
* `PLATFORM_controlCEScheduleReboot`: Controls the CE schedule reboot action (available when ``FEATURE_AUTO_STANDBY_REBOOT`` is enabled).
* `PLATFORM_getRenewalCode`: Requests the SBS subscription renewal code via the videoguard engine API.

This includes:
*   **Positive Scenarios:** Testing the functions' ability to handle valid inputs and return success.
*   **Negative Scenarios:** Validating the functions' behavior when invalid inputs are provided or errors occur.
*   **Error Handling:** Ensuring that the functions correctly handle errors returned by the underlying APIs.
*   **Edge Cases:** Verifying the functions' behavior with edge cases such as null pointers, empty strings, and maximum buffer sizes.

Test Case Details
-----------------

The following table provides a detailed breakdown of the test cases, their objectives, scenarios covered, and expected outcomes.

.. list-table::
   :widths: 5 25 45 25
   :header-rows: 1

   * - Sr.No.
     - Test Case/Test Suite Name
     - Scenarios Covered
     - Expected Result
   * - 1
     - ``PLATFORM_setSTBHouseholdId_SuccessTestPositive``
     - Verify that `PLATFORM_setSTBHouseholdId` returns `ePlatformSystem_OK` when `ENGAPISystemSetSTBHouseholdId` returns `OK` for a valid household ID.
     - `ePlatformSystem_OK`
   * - 2
     - ``PLATFORM_setSTBHouseholdId_FailureTestNegative``
     - Verify that `PLATFORM_setSTBHouseholdId` returns `ePlatformSystem_Error` when `ENGAPISystemSetSTBHouseholdId` returns `ERROR` for a valid household ID.
     - `ePlatformSystem_Error`
   * - 3
     - ``PLATFORM_setSTBHouseholdId_NullHhidTestNegative``
     - Verify that `PLATFORM_setSTBHouseholdId` returns `ePlatformSystem_Error` when the `hhid` parameter is `NULL`.
     - `ePlatformSystem_Error`
   * - 4
     - ``PLATFORM_setSTBHouseholdId_EmptyHhidTestNegative``
     - Verify that `PLATFORM_setSTBHouseholdId` returns `ePlatformSystem_Error` when the `hhid` parameter is an empty string.
     - `ePlatformSystem_Error`
   * - 5
     - ``PLATFORM_setSTBHouseholdId_LongHhidTestNegative``
     - Verify that `PLATFORM_setSTBHouseholdId` returns `ePlatformSystem_Error` when the `hhid` parameter is a very long string exceeding the expected length.
     - `ePlatformSystem_Error`
   * - 6
     - ``PLATFORM_setSTBHouseholdId_MultipleCallsTestNegative``
     - Verify that `PLATFORM_setSTBHouseholdId` returns `ePlatformSystem_OK` for the first call and `ePlatformSystem_Error` for the second call when called with different `hhid` values.
     - `ePlatformSystem_OK` for the first call, `ePlatformSystem_Error` for the second call
   * - 7
     - ``PLATFORM_getCommercialIconInfo_SuccessTestPositive``
     - Verify that `PLATFORM_getCommercialIconInfo` returns `ePlatformSystem_OK` when `ENGAPISystemGetCommercialIconInfo` returns `OK` for valid input.
     - `ePlatformSystem_OK`
   * - 8
     - ``PLATFORM_getCommercialIconInfo_NullPointerTestNegative``
     - Verify that `PLATFORM_getCommercialIconInfo` returns `ePlatformSystem_Error` when the `commercial_icon_info` parameter is `NULL`.
     - `ePlatformSystem_Error`
   * - 9
     - ``PLATFORM_getCommercialIconInfo_ENGAPIFailureTestNegative``
     - Verify that `PLATFORM_getCommercialIconInfo` returns `ePlatformSystem_Error` when `ENGAPISystemGetCommercialIconInfo` fails.
     - `ePlatformSystem_Error`
   * - 10
     - ``PLATFORM_getCommercialIconInfo_InvalidIconInfoTestPositive``
     - Verify that `PLATFORM_getCommercialIconInfo` handles invalid or unexpected values in `icon_info` gracefully.
     - `ePlatformSystem_OK`
   * - 11
     - ``PLATFORM_getCommercialIconInfo_MaxUrlLenTestPositive``
     - Verify that `PLATFORM_getCommercialIconInfo` handles the maximum size of `COMMERCIAL_ICON_MAX_URL_LEN` correctly and returns `ePlatformSystem_OK`.
     - `ePlatformSystem_OK`
   * - 12
     - ``PLATFORM_getCommercialIconInfo_ZeroUrlLenTestPositive``
     - Verify that `PLATFORM_getCommercialIconInfo` returns `ePlatformSystem_OK` when `COMMERCIAL_ICON_MAX_URL_LEN` is `0`.
     - `ePlatformSystem_OK`
   * - 13
     - ``PLATFORM_registerForVwsEventNotifications_EnableSuccessTestPositive``
     - Verify that `PLATFORM_registerForVwsEventNotifications` returns `ePlatformSystem_OK` when `ENGAPISystemRegisterVwsEventStatus` returns `OK` for `enable = true`.
     - `ePlatformSystem_OK`
   * - 14
     - ``PLATFORM_registerForVwsEventNotifications_DisableSuccessTestPositive``
     - Verify that `PLATFORM_registerForVwsEventNotifications` returns `ePlatformSystem_OK` when `ENGAPISystemRegisterVwsEventStatus` returns `OK` for `enable = false`.
     - `ePlatformSystem_OK`
   * - 15
     - ``PLATFORM_registerForVwsEventNotifications_EnableFailureTestNegative``
     - Verify that `PLATFORM_registerForVwsEventNotifications` returns `ePlatformSystem_Error` when `ENGAPISystemRegisterVwsEventStatus` returns `ERROR` for `enable = true`.
     - `ePlatformSystem_Error`
   * - 16
     - ``PLATFORM_registerForVwsEventNotifications_DisableFailureTestNegative``
     - Verify that `PLATFORM_registerForVwsEventNotifications` returns `ePlatformSystem_Error` when `ENGAPISystemRegisterVwsEventStatus` returns `ERROR` for `enable = false`.
     - `ePlatformSystem_Error`
   * - 17
     - ``PLATFORM_registerForVwsEventNotifications_MultipleCallsTest``
     - Verify that `PLATFORM_registerForVwsEventNotifications` handles multiple calls with different `enable` values correctly.
     - `ePlatformSystem_OK` for the first call, `ePlatformSystem_Error` for the second call
   * - 18
     - ``PLATFORM_registerForVwsEventNotifications_InvalidInputNegativeTest``
     - Verify that `PLATFORM_registerForVwsEventNotifications` handles invalid input values for `enable` gracefully.
     - `ePlatformSystem_Error`
   * - 19
     - ``PLATFORM_acquireAudioResources_SuccessTestPositive``
     - Verify that `PLATFORM_acquireAudioResources` returns `ePlatformSystem_OK` when `ENGAPIMEDIAPLAYERReacquireAudioResources` returns `OK`.
     - `ePlatformSystem_OK`
   * - 20
     - ``PLATFORM_acquireAudioResources_FailureTestNegative``
     - Verify that `PLATFORM_acquireAudioResources` returns `ePlatformSystem_Error` when `ENGAPIMEDIAPLAYERReacquireAudioResources` returns `ERROR`.
     - `ePlatformSystem_Error`
   * - 21
     - ``PLATFORM_acquireAudioResources_MultipleCallsTest``
     - Verify that `PLATFORM_acquireAudioResources` handles multiple calls correctly, returning `ePlatformSystem_OK` for the first call and `ePlatformSystem_Error` for the second call.
     - `ePlatformSystem_OK` for the first call, `ePlatformSystem_Error` for the second call
   * - 22
     - ``PLATFORM_releaseAudioResources_SuccessTestPositive``
     - Verify that `PLATFORM_releaseAudioResources` returns `ePlatformSystem_OK` when `ENGAPIMEDIAPLAYERReleaseAudioResources` returns `OK`.
     - `ePlatformSystem_OK`
   * - 23
     - ``PLATFORM_releaseAudioResources_FailureTestNegative``
     - Verify that `PLATFORM_releaseAudioResources` returns `ePlatformSystem_Error` when `ENGAPIMEDIAPLAYERReleaseAudioResources` returns `ERROR`.
     - `ePlatformSystem_Error`
   * - 24
     - ``PLATFORM_releaseAudioResources_MultipleCallsTest``
     - Verify that `PLATFORM_releaseAudioResources` handles multiple calls correctly, returning `ePlatformSystem_OK` for the first call and `ePlatformSystem_Error` for the second call.
     - `ePlatformSystem_OK` for the first call, `ePlatformSystem_Error` for the second call
   * - 25
     - ``PLATFORM_registerForNotifications_EnableSuccessTestPositive``
     - Verify that `PLATFORM_registerForNotifications` returns `ePlatformSystem_OK` when `ENGAPISystemRegisterBatteryStatus` returns `OK` for `enable = true`.
     - `ePlatformSystem_OK`
   * - 26
     - ``PLATFORM_registerForNotifications_DisableSuccessTestPositive``
     - Verify that `PLATFORM_registerForNotifications` returns `ePlatformSystem_OK` when `ENGAPISystemRegisterBatteryStatus` returns `OK` for `enable = false`.
     - `ePlatformSystem_OK`
   * - 27
     - ``PLATFORM_registerForNotifications_EnableFailureTestNegative``
     - Verify that `PLATFORM_registerForNotifications` returns `ePlatformSystem_Error` when `ENGAPISystemRegisterBatteryStatus` returns `ERROR` for `enable = true`.
     - `ePlatformSystem_Error`
   * - 28
     - ``PLATFORM_registerForNotifications_DisableFailureTestNegative``
     - Verify that `PLATFORM_registerForNotifications` returns `ePlatformSystem_Error` when `ENGAPISystemRegisterBatteryStatus` returns `ERROR` for `enable = false`.
     - `ePlatformSystem_Error`
   * - 29
     - ``PLATFORM_registerForNotifications_MultipleCallsTest``
     - Verify that `PLATFORM_registerForNotifications` handles multiple calls with different `enable` values correctly.
     - `ePlatformSystem_OK` for the first call, `ePlatformSystem_Error` for the second call
   * - 30
     - ``PLATFORM_registerForNotifications_InvalidInputNegativeTest``
     - Verify that `PLATFORM_registerForNotifications` handles invalid input values for `enable` gracefully.
     - `ePlatformSystem_Error`
   * - 31
     - ``PLATFORM_clearBroadcasterNetworkTuneTimer_SuccessTest``
     - Verify that `PLATFORM_clearBroadcasterNetworkTuneTimer` successfully calls `ENGAPIDvbSimClearBroadcasterNetworkTuneTimer` once.
     - Function executes successfully
   * - 32
     - ``PLATFORM_clearBroadcasterNetworkTuneTimer_MultipleCallsTest``
     - Verify that `PLATFORM_clearBroadcasterNetworkTuneTimer` can be called multiple times successfully.
     - Function executes successfully for all calls
   * - 33
     - ``PLATFORM_controlCEScheduleReboot_NowSuccessTestPositive`` *(FEATURE_AUTO_STANDBY_REBOOT)*
     - Verify that `PLATFORM_controlCEScheduleReboot` returns `ePlatformSystem_OK` when `ENGAPIPMMControlCEScheduleReboot` returns `OK` for `CE_SCHEDULE_REBOOT_NOW`.
     - `ePlatformSystem_OK`
   * - 34
     - ``PLATFORM_controlCEScheduleReboot_PostponeSuccessTestPositive`` *(FEATURE_AUTO_STANDBY_REBOOT)*
     - Verify that `PLATFORM_controlCEScheduleReboot` returns `ePlatformSystem_OK` when `ENGAPIPMMControlCEScheduleReboot` returns `OK` for `CE_SCHEDULE_REBOOT_POSTPONE`.
     - `ePlatformSystem_OK`
   * - 35
     - ``PLATFORM_controlCEScheduleReboot_FailureTestNegative`` *(FEATURE_AUTO_STANDBY_REBOOT)*
     - Verify that `PLATFORM_controlCEScheduleReboot` returns `ePlatformSystem_Error` when `ENGAPIPMMControlCEScheduleReboot` returns `ERROR` for `CE_SCHEDULE_REBOOT_NOW`.
     - `ePlatformSystem_Error`
   * - 36
     - ``PLATFORM_controlCEScheduleReboot_InvalidActionTestNegative`` *(FEATURE_AUTO_STANDBY_REBOOT)*
     - Verify that `PLATFORM_controlCEScheduleReboot` returns `ePlatformSystem_Error` when `CE_SCHEDULE_REBOOT_INVALID` is passed as the reboot action.
     - `ePlatformSystem_Error`
   * - 37
     - ``PLATFORM_getRenewalCode_SuccessTestPositive``
     - Verify that `PLATFORM_getRenewalCode` returns `ePlatformSystem_OK` when `ENGAPIVideoguardRequestSubscriptionRenewalCode` returns `OK`.
     - `ePlatformSystem_OK`
   * - 38
     - ``PLATFORM_getRenewalCode_FailureTestNegative``
     - Verify that `PLATFORM_getRenewalCode` returns `ePlatformSystem_Error` when `ENGAPIVideoguardRequestSubscriptionRenewalCode` returns `ERROR`.
     - `ePlatformSystem_Error`