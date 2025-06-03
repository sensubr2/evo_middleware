Test Case Documentation for appengtmsTest.cpp
---------------------------------------------

This document provides a detailed summary of the unit test cases implemented in the `appengtmsTest.cpp` file.
The test cases validate the functionality of the `APPENGINE_TMS_Init`, `VWSCEventChanged`, `AppengTMSWifiStatusHandler`, `AppengTMSBmailStatusCallback` and `AppengTMSCommercialIconInfoChanged` functions, which are part of the MH_NOTIFICATION_SERVICES evolution middleware component.
These functions handle notifications and callbacks to the UI used in the IVP stack.

The test cases cover both positive and negative scenarios, ensuring robust validation of the following:

- Initialization of the APPENGINE_TMS module.
- Handling of JSON context operations (e.g., initialization, termination, starting/ending objects, and property formatting).
- Error handling for various failure scenarios, such as API failures and JSON context errors.
- Validation of callback behavior and parameter correctness.
- Handling of different WiFi events and statuses.
- Handling of different Bmail statuses and data, including new, deleted, read, changed, and no change scenarios.
- Handling of Commercial Icon Info changed event.
- Interaction with RNC for encoding and sending messages.

## Test Suite Overview

The test suite for `appengtmsTest.cpp` focuses on verifying the correct operation of the TMS notification logic. This includes:

- **Initialization:** Testing the initialization of the APPENGINE_TMS module.
- **VWS Event Handling:** Validating the handling of VWS events, including JSON context operations, parameter validation and error handling.
- **WiFi Status Handling:** Testing the processing of various WiFi events and statuses, including scan results, connection states, WPS registration outcomes, and handling of invalid parameters.
- **Bmail Status Handling:** Validating the handling of different Bmail statuses, the retrieval of Bmail statistics, and handling of API and JSON context failures.
- **Commercial Icon Info Handling:** Validating the handling of Commercial Icon Info changed event, including JSON formatting and RNC encoding, and error handling.
- **Error Handling:** Ensuring that the component gracefully handles various error scenarios, such as API failures, JSON context errors, RNC encoding failures, and invalid input parameters.
- **RNC Interaction:** Checking the correct interaction with RNC for encoding and sending messages.

## Test Case Details

The following table provides a detailed breakdown of the test cases, their objectives, Scenarios covered and expected outcomes.

.. list-table::
  :widths: 5 25 45 25
  :header-rows: 1

  * - Sr. No.
    - Test Case/Test Suite
    - Scenarios Covered
    - Expected Result

  * - 1
    - APPENGINE_TMS_InitTestPositive
    - Validates the `APPENGINE_TMS_Init` function for successful initialization.
      Ensures that the function initializes all required components and returns a success status.
      Verifies the registration of various TMS handlers.
    - The function should return `SYSTEM_STATUS_OK` indicating successful initialization. All TMS handlers should be registered.

  * - 2
    - VWSCEventChanged_VWS_JSON_ContextInitFailureTestNegative
    - Tests the `VWSCEventChanged` function when `VWS_JSON_Context_Init` fails.
      Ensures that the failure is handled gracefully, and the cleanup function `VWS_JSON_Context_Term` is called.
    - The callback should handle the failure gracefully, and `VWS_JSON_Context_Term` should be invoked.

  * - 3
    - VWSCEventChanged_ENGAPIAppBaseGetCurrentUTCTimeFailureTestNegative
    - Tests the `VWSCEventChanged` function when `ENGAPIAppBaseGetCurrentUTCTimeAsLong` fails.
      Ensures that the failure does not cause further processing and that no invalid operations are performed.
    - The callback should handle the failure gracefully, and `SendTMSEvent` (implicitly) should not be called.

  * - 4
    - VWSCEventChanged_VWS_JSON_ContextTermFailureTestNegative
    - Tests the `VWSCEventChanged` function when `VWS_JSON_Context_Term` fails.
      Ensures that the failure is logged and does not cause a crash or undefined behavior.
    - The callback should handle the failure gracefully, and the error should be logged.

  * - 5
    - VWSCEventChanged_VWS_JSON_EndObjectFailureTestNegative
    - Tests the `VWSCEventChanged` function when `VWS_JSON_EndObject` fails.
      Ensures that the failure is handled properly, and the cleanup function `VWS_JSON_Context_Term` is still called.
    - The callback should handle the failure gracefully, and `VWS_JSON_Context_Term` should still be invoked.

  * - 6 to 16
    - `AppengTMSWifiStatusHandlerTest/AppengTMSWifiStatusHandlerTestPositiveSuite` (Parameterized)
    - Tests the `AppengTMSWifiStatusHandler` function for various WiFi events and statuses, including:
      Scan completion and timeout.
      Connection establishment, dropping, and timeout.
      WPS registration success, failure, multiple PBC sessions, invalid PIN, and timeout.
      Different connection types (manual, network, WPS PIN-based, WPS push-button).
      Different encryption types (none, WPA, WEP64, WEP128, WPA2).
      Validates JSON formatting and RNC encoding.
    - The callback should correctly process each event and status, format the JSON payload, send the notification via RNC, and call `VWS_JSON_Context_Term`.

  * - 17
    - AppengTMSWifiStatusHandler_InvalidEventTypeTestNegative
    - Tests the `AppengTMSWifiStatusHandler` function for invalid event type.
      Ensures that the invalid event type is handled gracefully.
    - The callback should handle the invalid event type gracefully. No further JSON formatting or RNC encoding should occur.

  * - 18
    - AppengTMSWifiStatusHandler_InvalidEncryptionTypeTestNegative
    - Tests the `AppengTMSWifiStatusHandler` function for invalid encryption type.
      Ensures that the invalid encryption type is handled gracefully.
    - The callback should handle the invalid encryption type gracefully. No further JSON formatting or RNC encoding should occur.

  * - 19
    - AppengTMSWifiStatusHandler_InvalidConnectionTypeTestNegative
    - Tests the `AppengTMSWifiStatusHandler` function for invalid connection type.
      Ensures that the invalid connection type is handled gracefully.
    - The callback should handle the invalid connection type gracefully. No further JSON formatting or RNC encoding should occur.

  * - 20 to 24
    - `AppengTMSBmailStatusCallbackTest/AppengTMSBmailStatusCallbackTestPositiveSuite` (Parameterized)
    - Tests the `AppengTMSBmailStatusCallback` function for different Bmail statuses, including: New Bmail, Deleted Bmail, Read Bmail, Changed Bmail, No change in Bmail.
       Validates the correct population of JSON response with bmail statistics.
       Validates JSON formatting and RNC encoding.
    - The callback should correctly process each status, retrieve the current Bmail statistics, format the JSON payload, send the notification via RNC.

  * - 25
    - AppengTMSBmailStatusCallback_ENGAPIBmailGetCurrentBmailStatusTestNegative
    - Tests the `AppengTMSBmailStatusCallback` function when `ENGAPIBmailGetCurrentBmailStatus` fails.
      Ensures that the failure is handled gracefully and no further processing is done.
    - The callback should handle the failure gracefully, and no other functions related to JSON formatting or sending should be called.

  * - 26
    - AppengTMSBmailStatusCallback_VWS_JSON_ContextInitFailureTestNegative
    - Tests the `AppengTMSBmailStatusCallback` function when `VWS_JSON_Context_Init` fails.
      Ensures that the failure is handled gracefully and no further processing is done.
    - The callback should handle the failure gracefully, and no other functions related to JSON formatting or sending should be called.

  * - 27
    - AppengTMSBmailStatusCallback_VWS_JSON_StartObjectFailureTestNegative
    - Tests the `AppengTMSBmailStatusCallback` function when `VWS_JSON_StartObject` fails.
      Ensures that the failure is handled gracefully and no further processing is done.
    - The callback should handle the failure gracefully, and no other functions related to JSON formatting or sending should be called.

  * - 28
    - AppengTMSBmailStatusCallback_VWS_FormatStringPropertyTo_JSONTestNegative
    - Tests the `AppengTMSBmailStatusCallback` function when `VWS_Format_String_Property_To_JSON` fails.
      Ensures that the failure is handled gracefully and no further processing is done.
    - The callback should handle the failure gracefully, and no other functions related to JSON formatting or sending should be called.

  * - 29
    - AppengTMSCommercialIconInfoChangedTestPositive
    - Tests the `AppengTMSCommercialIconInfoChanged` function for successful callback.
      Ensures that the function correctly process the event, format the JSON payload, and send the notification.
      Validates JSON formatting and RNC encoding.
    - The callback should correctly process the event, format the JSON payload, send the notification via RNC, and return `OK`.

  * - 30
    - AppengTMSCommercialIconInfoChanged_JSON_ContextFailTestNegative
    - Tests the `AppengTMSCommercialIconInfoChanged` function when `VWS_JSON_Context_Init` fails.
      Ensures that the failure is handled gracefully and no further processing is done.
    - The callback should handle the failure gracefully, and return status as `ERROR`.

  * - 31
    - AppengTMSCommercialIconInfoChanged_JSON_StartObjectFailTestNegative
    - Tests the `AppengTMSCommercialIconInfoChanged` function when `VWS_JSON_StartObject` fails.
      Ensures that the failure is handled gracefully and no further processing is done.
    - The callback should handle the failure gracefully, and return status as `ERROR`.

  * - 32
    - AppengTMSCommercialIconInfoChanged_VWS_FormatStringTestNegative
    - Tests the `AppengTMSCommercialIconInfoChanged` function when `VWS_Format_String_Property_To_JSON` fails.
      Ensures that the failure is handled gracefully and no further processing is done.
    - The callback should handle the failure gracefully, and return status as `ERROR`.

  * - 33
    - AppengTMSCommercialIconInfoChanged_JSON_EndObjectFailTestNegative
    - Tests the `AppengTMSCommercialIconInfoChanged` function when `VWS_JSON_EndObject` fails.
      Ensures that the failure is handled gracefully and `VWS_JSON_Context_Term` is called.
    - The callback should handle the failure gracefully, and return status as `ERROR`.

  * - 34
    - AppengTMSCommercialIconInfoChanged_RNC_EncodeFailTestNegative
    - Tests the `AppengTMSCommercialIconInfoChanged` function when `RNC_ASN1_PLUGIN_Encode` fails.
      Ensures that the failure is handled gracefully and `VWS_JSON_Context_Term` is called.
    - The callback should handle the failure gracefully, and return status as `ERROR`.
