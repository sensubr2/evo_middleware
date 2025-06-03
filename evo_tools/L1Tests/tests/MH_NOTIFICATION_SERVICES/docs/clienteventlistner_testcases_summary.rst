Test Case Documentation for clienteventlistenerTest.cpp
---------------------------------------------

This document provides a detailed summary of the unit test cases implemented in the `clienteventlistenerTest.cpp` file.
The test cases validate the functionality of the `RegisterForNSNotifications` function, which is part of the MH_NOTIFICATION_SERVICES evolution middleware component.
This function registers event listeners from the NSCLIENT process for MW events.

The test cases cover both positive and negative scenarios, ensuring robust validation of the following:

- Registration of event listeners.
- Handling of registration failures.
- Parameter validation for the `APINSRegsiterEventListener` function.

The table below summarizes the test cases, including the scenarios covered and the expected results.

.. list-table::
   :widths: 5 30 40 25
   :header-rows: 1

   * - Sr. No.
     - Test Case/Test Suite
     - Scenarios Covered
     - Expected Result

   * - 1
     - RegisterForNSNotificationsTestPositive
     - Validates the `RegisterForNSNotifications` function for successful registration of all event listeners.
       Ensures that the `APINSRegsiterEventListener` function is called the expected number of times.
     - The `APINSRegsiterEventListener` function should be called at least 56 times, and all calls should return `NS_STATUS_OK`.

   * - 2
     - RegisterForNSNotificationsTestNegative
     - Tests the `RegisterForNSNotifications` function for failure registration.
       Simulates a scenario where one of the calls to `APINSRegsiterEventListener` fails.
     - One call to `APINSRegsiterEventListener` should return `NS_STATUS_FAILURE`, and the remaining calls should return `NS_STATUS_OK`.  The `targetId` of the failing call should be a valid `TMS_MSG_TARGET_ID`.

   * - 3
     - RegisterForNSNotificationsParameterValidationTestPositive
     - Tests the `RegisterForNSNotifications` function for correct parameter validation.
       Ensures that the `APINSRegsiterEventListener` function is called with the correct parameters (valid `targetId`, non-null callback, user tag = 0x00, non-null handle).
     - The `APINSRegsiterEventListener` function should be called at least 56 times, and all calls should have the correct parameters.
   * - 4
     - RegisterForNSNotifications_COMMERCIAL_ICON_INFO_CHANGED_TargetIdTestNegative
     - Tests the `RegisterForNSNotifications` function for failure registration of `TMS_MSG_TARGET_ID_COMMERCIAL_ICON_INFO_CHANGED`.
       Simulates a scenario where the call to `APINSRegsiterEventListener` for `TMS_MSG_TARGET_ID_COMMERCIAL_ICON_INFO_CHANGED` fails.
     - The call to `APINSRegsiterEventListener` for `TMS_MSG_TARGET_ID_COMMERCIAL_ICON_INFO_CHANGED` should return `NS_STATUS_FAILURE`, and the remaining calls should return `NS_STATUS_OK`.

   * - 5
     - RegisterForNSNotifications_COMMERCIAL_ICON_INFO_CHANGED_TargetIdTestPositive
     - Tests the `RegisterForNSNotifications` function for successful registration of `TMS_MSG_TARGET_ID_COMMERCIAL_ICON_INFO_CHANGED`.
       Ensures that the `APINSRegsiterEventListener` function is called with the correct parameters (valid `targetId`, non-null callback, user tag = 0x00, non-null handle) for `TMS_MSG_TARGET_ID_COMMERCIAL_ICON_INFO_CHANGED`.
     - The `APINSRegsiterEventListener` function should be called at least 57 times, including the call for `TMS_MSG_TARGET_ID_COMMERCIAL_ICON_INFO_CHANGED`, and all calls should have the correct parameters and return `NS_STATUS_OK`.


