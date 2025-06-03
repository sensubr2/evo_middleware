Service API Test Cases Documentation
====================================

This document provides detailed documentation for the test cases implemented in `service_apiTest.cpp`. It includes descriptions of the test scenarios, use cases, and the expected results for each test case. This documentation is based on the existing test cases and the provided context.

Component Under Test
--------------------

*   **Component:** Service API
*   **Source File:** `service_api.c`
*   **Test File:** `service_apiTest.cpp`

Test Suite Overview
-------------------

The test suite for `service_api.c` focuses on verifying the correct operation of the `DBS_API_GetEPGServiceInfoByLocator` function, which is responsible for retrieving EPG service information based on the provided service locator. This includes:

*   **Valid Input Handling:** Testing the function's ability to correctly retrieve service information when all inputs are valid.
*   **Null Input Handling:** Ensuring the function handles `NULL` inputs for various parameters correctly.
*   **Error Handling:** Validating the function's behavior when the underlying utility function (`DBUTIL_GetServiceInfoByLocator`) returns an error.
*   **Output Parameter Validation:** Verifying that the function correctly populates the output parameters with valid or invalid data.
*   **Multiple Calls:** Ensuring the function behaves correctly when called multiple times with different inputs.

Test Case Details
-----------------

The following table provides a detailed breakdown of the test cases, their objectives, scenarios covered, and expected outcomes.

.. list-table::
   :widths: 5 25 45 25
   :header-rows: 1

   * - Sr.No.
     - Test Case/Test Suite Name
     - Summary
     - Expected Result
   * - 1
     - ``DBS_API_GetEPGServiceInfoByLocator_ValidInputsTestPositive``
     - Validates that the function returns `DP_API_STATUS_OK` when all inputs are valid and the utility function succeeds.
     - `DP_API_STATUS_OK`
   * - 2
     - ``DBS_API_GetEPGServiceInfoByLocator_NullServiceLocatorTestNegative``
     - Validates that the function returns `DP_API_STATUS_NOT_OK` when `service_locator` is `NULL`.
     - `DP_API_STATUS_NOT_OK`
   * - 3
     - ``DBS_API_GetEPGServiceInfoByLocator_NullServInfoTestNegative``
     - Validates that the function returns `DP_API_STATUS_NOT_OK` when `serv_info` is `NULL`.
     - `DP_API_STATUS_NOT_OK`
   * - 4
     - ``DBS_API_GetEPGServiceInfoByLocator_DBUTILReturnsErrorTestNegative``
     - Validates that the function returns `DP_API_STATUS_NOT_OK` when the utility function returns an error.
     - `DP_API_STATUS_NOT_OK`
   * - 5
     - ``DBS_API_GetEPGServiceInfoByLocator_ValidDataTestPositive``
     - Validates that the function returns `DP_API_STATUS_OK` and populates the output parameters with valid data.
     - `DP_API_STATUS_OK`
   * - 6
     - ``DBS_API_GetEPGServiceInfoByLocator_NullExDvbServInfoTestPositive``
     - Validates that the function returns `DP_API_STATUS_OK` when `ex_dvb_serv_info` is `NULL`.
     - `DP_API_STATUS_OK`
   * - 7
     - ``DBS_API_GetEPGServiceInfoByLocator_NullServIndexTestPositive``
     - Validates that the function returns `DP_API_STATUS_OK` when `serv_index` is `NULL`.
     - `DP_API_STATUS_OK`
   * - 8
     - ``DBS_API_GetEPGServiceInfoByLocator_AllInputsNullTestNegative``
     - Validates that the function returns `DP_API_STATUS_NOT_OK` when all inputs are `NULL`.
     - `DP_API_STATUS_NOT_OK`
   * - 9
     - ``DBS_API_GetEPGServiceInfoByLocator_MultipleCallsTestMixed``
     - Validates that the function behaves correctly when called multiple times with different inputs.
     - `DP_API_STATUS_OK`/`DP_API_STATUS_NOT_OK`
   * - 10
     - ``DBS_API_GetEPGServiceInfoByLocator_BothInputsNullTestNegative``
     - Validates that the function returns `DP_API_STATUS_NOT_OK` when both `service_locator` and `serv_info` are `NULL`.
     - `DP_API_STATUS_NOT_OK`