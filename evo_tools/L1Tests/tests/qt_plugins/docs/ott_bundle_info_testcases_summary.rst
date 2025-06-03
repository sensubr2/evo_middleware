Test Case Documentation for ott_bundle_infoTest.cpp
--------------------------------------------------

This document provides a detailed summary of the unit test cases implemented in the `ott_bundle_infoTest.cpp` file.
The test cases validate the functionality of the `OttBundleInfo` class, which is part of the `qt_plugins/qtsystem-plugin` component.
This class provides methods to check if an OTT application launch is allowed and to report application launch failure events.

The test cases cover both positive and negative scenarios, ensuring robust validation of the following:

- Retrieval of application launch status (allowed/denied) with various denial reasons.
- Handling of successful and failed platform API calls.
- Handling of different denial reasons returned by the platform.
- Handling of empty application names.
- Reporting of application launch failure events with valid and empty event details.
- Correctness of the returned QVariantMap data.

## Test Suite Overview

The test suite for `ott_bundle_infoTest.cpp` focuses on verifying the correct operation of the `OttBundleInfo` class. This includes:

- **isAppLaunchAllowed:** Testing the `isAppLaunchAllowed` function for successful retrieval of app launch status, handling of platform API failures, and validation of different denial reasons.
- **reportAppLaunchFailureEvent:** Testing the `reportAppLaunchFailureEvent` function for reporting app launch failures with valid and empty event details.
- **Success Scenarios:** Testing the successful retrieval of application launch status when the platform API returns success.
- **Failure Scenarios:** Testing the handling of platform API failures.
- **Data Validation:** Validating the correctness of the data returned in the QVariantMap, including different denial reasons.
- **Boundary Conditions:** Testing with empty application names to ensure robustness.

## Test Case Details

The following table provides a detailed breakdown of the test cases, their objectives, scenarios covered, and expected outcomes.

.. list-table::
  :widths: 5 25 45 25
  :header-rows: 1

  * - Sr. No.
    - Test Case/Test Suite
    - Scenarios Covered
    - Expected Result

  * - 1
    - IsAppLaunchAllowedAppDenialReasonSuccessTestPositive
    - Tests the `isAppLaunchAllowed` function when `PLATFORM_isAppLaunchAllowed` returns `ePlatformSystem_OK` and the application launch is allowed.
      Verifies that the function returns a QVariantMap with the correct data, indicating that the application is allowed.
    - The function should return a QVariantMap containing the key `APP_IS_ALLOWED` with a value of `true` and `APP_DENIAL_REASON` with empty string.

  * - 2
    - IsAppLaunchAllowedErrorTestNegative
    - Tests the `isAppLaunchAllowed` function when `PLATFORM_isAppLaunchAllowed` returns `ePlatformSystem_Error`.
      Ensures that the function handles the failure gracefully and returns an empty QVariantMap.
    - The function should return an empty QVariantMap, indicating a failure to retrieve the application launch status.

  * - 3
    - IsAppLaunchAllowed_DifferentDenialReasonsTestPositive
    - Tests the `isAppLaunchAllowed` function when `PLATFORM_isAppLaunchAllowed` returns `ePlatformSystem_OK` and the application launch is denied for various reasons.
      Verifies that the function returns a QVariantMap with the correct data, including the specific denial reason.
      Covers all defined `ePlatformOttAppDenialReason` values.
    - The function should return a QVariantMap containing the key `APP_IS_ALLOWED` with a value of `false` and `APP_DENIAL_REASON` with the corresponding string representation of the denial reason.

  * - 4
    - IsAppLaunchAllowed_EmptyAppNameTestNegative
    - Tests the `isAppLaunchAllowed` function when an empty application name is provided.
      Verifies that the function handles the empty application name correctly and returns the appropriate denial reason (`APP_DENIAL_REASON_UNKNOWN`).
    - The function should return a QVariantMap containing the key `APP_IS_ALLOWED` with a value of `false` and `APP_DENIAL_REASON` with a value of `APP_DENIAL_REASON_UNKNOWN`.

  * - 5
    - ReportAppLaunchFailureEvent_ValidEventDetailsTestPositive
    - Tests the `reportAppLaunchFailureEvent` function with valid event details.
      Verifies that the function calls the platform API `PLATFORM_sendApplaunchFailureEvent` with the provided event details.
    - The function should call `PLATFORM_sendApplaunchFailureEvent` once with the provided event details.

  * - 6
    - ReportAppLaunchFailureEvent_EmptyEventDetailsTestPositive
    - Tests the `reportAppLaunchFailureEvent` function with empty event details.
      Verifies that the function calls the platform API `PLATFORM_sendApplaunchFailureEvent` with the empty event details.
    - The function should call `PLATFORM_sendApplaunchFailureEvent` once with the empty event details.
