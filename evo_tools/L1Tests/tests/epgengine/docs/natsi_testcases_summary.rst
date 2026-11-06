NATSI Test Cases Documentation
==============================

This document provides detailed documentation for the test cases implemented in `@natsiTest.cpp`. It includes descriptions of the test scenarios, use cases, and the expected results for each test case. This documentation is based on the existing test cases and the provided context.

Component Under Test
--------------------

*   **Component:** Native SI (NATSI)
*   **Source File:** `natsi.c`
*   **Test File:** `@natsiTest.cpp`

Test Suite Overview
-------------------

The suite contains 16 tests: eight for ``NATSI_natGetSITableLoadStatus`` and
eight for ``NATSI_natGetPromoTextInfo``. It covers API interactions, input
validation, campaign-text validation, JNI object-reference lookup, and error
handling. The promo-text validation-through-allocation-boundary test is
disabled because the shared ``APIMalloc`` mock wiring cannot be composed with
the NATSI mock without conflicting SDK/stub headers.

The ``NATSI_natGetSITableLoadStatus`` tests include:

*   **Table Load Status Verification:** Testing the function's ability to correctly determine if a given SI table is loaded or not.
*   **API Interaction:** Validating the interaction with the `ENGAPIDvbSimGetSITableLoadStatus` API.
*   **Error Handling:** Ensuring that the function correctly handles various error scenarios, such as API failures and invalid inputs.
*   **JNI Environment Handling:** Checking the function's behavior in different JNI environment states, including `NULL` JNI environment.
*   **Input Validation:** Verifying that the function handles invalid input parameters correctly.
* **Multiple calls**: Verifying the function behavior with multiple calls.

Test Case Details
-----------------

The following table provides a detailed breakdown of the test cases, their objectives, Scenarios covered and expected outcomes.

.. list-table::
   :widths: 5 25 45 25
   :header-rows: 1

   * - Sr.No.
     - Test Case/Test Suite Name
     - Scenarios covered
     - Expected Result
   * - 1
     - ``NATSI_natGetSITableLoadStatus_TableLoadedTestPositive``
     - Verify that `NATSI_natGetSITableLoadStatus` returns `JNI_TRUE` when `ENGAPIDvbSimGetSITableLoadStatus` returns `OK` and the table is loaded.
       `ENGAPIDvbSimGetSITableLoadStatus` returns `OK`, and the table is loaded (`TRUE`).
     - `JNI_TRUE`
   * - 2
     - ``NATSI_natGetSITableLoadStatus_TableNotLoadedTestNegative``
     - Verify that `NATSI_natGetSITableLoadStatus` returns `JNI_FALSE` when `ENGAPIDvbSimGetSITableLoadStatus` returns `OK` and the table is not loaded.
       `ENGAPIDvbSimGetSITableLoadStatus` returns `OK`, and the table is not loaded (`FALSE`).
     - `JNI_FALSE`
   * - 3
     - ``NATSI_natGetSITableLoadStatus_ErrorTestNegative``
     - Verify that `NATSI_natGetSITableLoadStatus` returns `JNI_ERROR` when `ENGAPIDvbSimGetSITableLoadStatus` returns `ERROR`.
       `ENGAPIDvbSimGetSITableLoadStatus` returns `ERROR`.
     - `JNI_ERROR`
   * - 4
     - ``NATSI_natGetSITableLoadStatus_InvalidInputTestNegative``
     - Verify that `NATSI_natGetSITableLoadStatus` returns `JNI_ERROR` when an invalid `jSiTableId` is provided.
       `jSiTableId` is invalid (e.g., -1).
     - `JNI_ERROR`
   * - 5
     - ``NATSI_natGetSITableLoadStatus_NullJNIEnvTestNegative``
     - Verify that `NATSI_natGetSITableLoadStatus` returns `JNI_FALSE` when called with a `NULL` JNI environment.
       JNI environment is `NULL`.
     - `JNI_FALSE`
   * - 6
     - ``NATSI_natGetSITableLoadStatus_NullSiTableIdTestNegative``
     - Verify that `NATSI_natGetSITableLoadStatus` returns `JNI_ERROR` when `siTableId` is `NULL`.
       `siTableId` is `NULL`.
     - `JNI_ERROR`
   * - 7
     - ``NATSI_natGetSITableLoadStatus_LargeSiTableIdTestNegative``
     - Verify that `NATSI_natGetSITableLoadStatus` returns `JNI_ERROR` when a large `siTableId` (maximum value) is provided.
       `siTableId` is set to the maximum possible value.
     - `JNI_ERROR`
   * - 8
     - ``NATSI_natGetSITableLoadStatus_MultipleCallsTestNegative``
     - Verify that `NATSI_natGetSITableLoadStatus` returns correct value when multiple calls are made with different `siTableId` values.
       Multiple calls with different `siTableId` values, some loaded and some not loaded.
     - `JNI_TRUE`/`JNI_FALSE` based on the mocked behavior for each `siTableId`.
   * - 9
     - ``NATSI_natGetPromoTextInfo_NullEnvTestNegative``
     - Null JNI environment; campaign-info API is not called.
     - ``JNI_ERROR``
   * - 10
     - ``NATSI_natGetPromoTextInfo_NullPromoTextInfoObjTestNegative``
     - Null promo-text Java object; campaign-info API is not called.
     - ``JNI_ERROR``
   * - 11
     - ``NATSI_natGetPromoTextInfo_CampaignInfoStatusErrorTestNegative``
     - Campaign-info API returns ``ERROR`` with otherwise valid data and a mapped result object.
     - ``JNI_ERROR``
   * - 12
     - ``NATSI_natGetPromoTextInfo_CampaignInfoNullTextTestNegative``
     - Campaign-info API returns ``OK`` with a null text pointer.
     - ``JNI_ERROR``
   * - 13
     - ``NATSI_natGetPromoTextInfo_CampaignInfoZeroLengthTestNegative``
     - Campaign-info API returns ``OK`` with a valid text pointer and zero length.
     - ``JNI_ERROR``
   * - 14
     - ``NATSI_natGetPromoTextInfo_CampaignInfoLengthAtMaxMallocSizeTestNegative``
     - Campaign-info API returns ``OK`` with a length equal to ``MAX_MALLOC_SIZE``.
     - ``JNI_ERROR``
   * - 15
     - ``NATSI_natGetPromoTextInfo_ObjRefNotFoundTestNegative``
     - Valid campaign data is returned, but the real object-reference lookup resolves to null.
     - ``JNI_ERROR``
   * - 16
     - ``DISABLED_NATSI_natGetPromoTextInfo_ValidationSucceedsThenReachesApiMallocTestPositive``
     - Valid input and object lookup reach the shared ``APIMalloc`` mock boundary; disabled pending compatible mock wiring.
     - Disabled
