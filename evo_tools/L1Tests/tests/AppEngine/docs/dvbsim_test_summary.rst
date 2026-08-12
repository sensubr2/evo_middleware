DvbSim Test Cases Documentation
===============================

This document provides detailed documentation for the test cases implemented in `dvbsimTest.cpp`. It includes descriptions of the test scenarios, use cases, and the expected results for each test case. This documentation is based on the existing test cases and the provided context.

Component Under Test
--------------------

*   **Component:** DVB SI Management (dvbsim)
*   **Source File:** `dvbsim.c`
*   **Test File:** `dvbsimTest.cpp`

Test Suite Overview
-------------------

The test suite for `dvbsim` focuses on verifying the correct operation of the SI table
load status management, the filtered category service list retrieval, and the
``DVBSIM_Handler`` event dispatcher. This includes:

*   **Initialization and Retrieval:** Testing the ability to set and then correctly retrieve
    the load status for various SI tables (NIT, BAT, SDT, EIT P/F, EIT Schedule, EIT REF,
    TDT, TOT, SDT_ALL_DUMMY).
*   **Error Handling:** Ensuring that the system gracefully handles various error scenarios,
    such as providing a NULL output parameter or an invalid table ID.
*   **Boundary Conditions:** Verifying behavior with valid and invalid inputs.
*   **Interaction with SDBM:** Mocking and verifying calls to
    ``SDBM_API_SetSITableLoadStatus`` where appropriate (for NIT and BAT tables).
*   **Specific Handling for TDT, TOT, SDT_ALL_DUMMY:** Testing the behavior when
    ``ENGAPIDvbSimSetSITableLoadStatus`` returns an error for these table types, and
    ensuring ``ENGAPIDvbSimGetSITableLoadStatus`` still behaves as expected (returning the
    default un-set state).
*   **DVBSIM_Handler NIT_UPDATED:** Verifying that the ``AP_EV_SDBM_NIT_UPDATED`` case
    calls ``FPMONITOR_HandleEvent(FP_MONITOR_EVENT_NIT_RECEIVED, NULL)`` exactly once,
    and that the handler returns ``STATUS_CONTINUE`` regardless of whether that call
    succeeds or fails.

Test Case Details
-----------------

The following table provides a detailed breakdown of the test cases, their objectives,
scenarios covered, and expected outcomes.

.. list-table::
   :widths: 5 40 35 20
   :header-rows: 1

   * - Sr.No.
     - Test Case/Test Suite Name
     - Scenarios covered
     - Expected Result
   * - 1
     - ``GetSITableLoadStatus_NullOutputParam_ReturnsError``
     - Call `ENGAPIDvbSimGetSITableLoadStatus` with a NULL pointer for the output
       `is_loaded` parameter.
     - Function returns `ERROR`.
   * - 2
     - ``GetSITableLoadStatus_InvalidTableId_ReturnsErrorAndFalse``
     - Call `ENGAPIDvbSimGetSITableLoadStatus` with an invalid `SITableID`.
     - Function returns `ERROR`, and the `is_loaded` output parameter is set to `FALSE`.
   * - 3
     - ``GetSITableLoadStatus_NIT_Loaded_ReturnsTrue``
     - Set `NIT_TABLE_ID` load status to `TRUE` using `ENGAPIDvbSimSetSITableLoadStatus`,
       then retrieve it.
     - `ENGAPIDvbSimGetSITableLoadStatus` returns `OK`, `is_loaded` is `TRUE`.
   * - 4
     - ``GetSITableLoadStatus_NIT_NotLoaded_ReturnsFalse``
     - Set `NIT_TABLE_ID` load status to `FALSE` using `ENGAPIDvbSimSetSITableLoadStatus`,
       then retrieve it.
     - `ENGAPIDvbSimGetSITableLoadStatus` returns `OK`, `is_loaded` is `FALSE`.
   * - 5
     - ``GetSITableLoadStatus_BAT_Loaded_ReturnsTrue``
     - Set `BAT_TABLE_ID` load status to `TRUE` using `ENGAPIDvbSimSetSITableLoadStatus`,
       then retrieve it.
     - `ENGAPIDvbSimGetSITableLoadStatus` returns `OK`, `is_loaded` is `TRUE`.
   * - 6
     - ``GetSITableLoadStatus_BAT_NotLoaded_ReturnsFalse``
     - Set `BAT_TABLE_ID` load status to `FALSE` using `ENGAPIDvbSimSetSITableLoadStatus`,
       then retrieve it.
     - `ENGAPIDvbSimGetSITableLoadStatus` returns `OK`, `is_loaded` is `FALSE`.
   * - 7
     - ``GetSITableLoadStatus_SDT_Loaded_ReturnsTrue``
     - Set `SDT_TABLE_ID` load status to `TRUE` using `ENGAPIDvbSimSetSITableLoadStatus`,
       then retrieve it.
     - `ENGAPIDvbSimGetSITableLoadStatus` returns `OK`, `is_loaded` is `TRUE`.
   * - 8
     - ``GetSITableLoadStatus_SDT_NotLoaded_ReturnsFalse``
     - Set `SDT_TABLE_ID` load status to `FALSE` using `ENGAPIDvbSimSetSITableLoadStatus`,
       then retrieve it.
     - `ENGAPIDvbSimGetSITableLoadStatus` returns `OK`, `is_loaded` is `FALSE`.
   * - 9
     - ``GetSITableLoadStatus_EITPF_Loaded_ReturnsTrue``
     - Set `EIT_PF_TABLE_ID` load status to `TRUE` using `ENGAPIDvbSimSetSITableLoadStatus`,
       then retrieve it.
     - `ENGAPIDvbSimGetSITableLoadStatus` returns `OK`, `is_loaded` is `TRUE`.
   * - 10
     - ``GetSITableLoadStatus_EITPF_NotLoaded_ReturnsFalse``
     - Set `EIT_PF_TABLE_ID` load status to `FALSE` using
       `ENGAPIDvbSimSetSITableLoadStatus`, then retrieve it.
     - `ENGAPIDvbSimGetSITableLoadStatus` returns `OK`, `is_loaded` is `FALSE`.
   * - 11
     - ``GetSITableLoadStatus_EITSCH_Loaded_ReturnsTrue``
     - Set `EIT_SCH_TABLE_ID` load status to `TRUE` using
       `ENGAPIDvbSimSetSITableLoadStatus`, then retrieve it.
     - `ENGAPIDvbSimGetSITableLoadStatus` returns `OK`, `is_loaded` is `TRUE`.
   * - 12
     - ``GetSITableLoadStatus_EITSCH_NotLoaded_ReturnsFalse``
     - Set `EIT_SCH_TABLE_ID` load status to `FALSE` using
       `ENGAPIDvbSimSetSITableLoadStatus`, then retrieve it.
     - `ENGAPIDvbSimGetSITableLoadStatus` returns `OK`, `is_loaded` is `FALSE`.
   * - 13
     - ``GetSITableLoadStatus_EITREF_Loaded_ReturnsTrue``
     - Set `EIT_REF_TABLE_ID` load status to `TRUE` using
       `ENGAPIDvbSimSetSITableLoadStatus`, then retrieve it.
     - `ENGAPIDvbSimGetSITableLoadStatus` returns `OK`, `is_loaded` is `TRUE`.
   * - 14
     - ``GetSITableLoadStatus_EITREF_NotLoaded_ReturnsFalse``
     - Set `EIT_REF_TABLE_ID` load status to `FALSE` using
       `ENGAPIDvbSimSetSITableLoadStatus`, then retrieve it.
     - `ENGAPIDvbSimGetSITableLoadStatus` returns `OK`, `is_loaded` is `FALSE`.
   * - 15
     - ``GetSITableLoadStatus_SDTALL_Loaded_ReturnsTrue``
     - Set `SDT_ALL_DUMMY_TABLE_ID` load status to `TRUE` using
       `ENGAPIDvbSimSetSITableLoadStatus`, then retrieve it.
     - `ENGAPIDvbSimGetSITableLoadStatus` returns `OK`, `is_loaded` is `TRUE`.
   * - 16
     - ``GetSITableLoadStatus_SDTALL_NotLoaded_ReturnsFalse``
     - Set `SDT_ALL_DUMMY_TABLE_ID` load status to `FALSE` using
       `ENGAPIDvbSimSetSITableLoadStatus`, then retrieve it.
     - `ENGAPIDvbSimGetSITableLoadStatus` returns `OK`, `is_loaded` is `FALSE`.
   * - 17
     - ``positive_GetFilteredCategoryServiceList_UserCriteriaMaskSet``
     - Call `DVBSIM_GetFilteredCategoryServiceList` with a filter where the user criteria
       mask is set. Validates that the number of services requested (`num_services`) is set
       from `srv_filter->num_required_serv` and that the output list reflects the number of
       services found by the SDBM API.
     - Function sets `sdbm_filtered_list.num_services` to the requested value, and the
       output list's `num_services` matches the value returned by the SDBM API.
   * - 18
     - ``positive_GetFilteredCategoryServiceList_UserCriteriaMaskNotSet``
     - Call `DVBSIM_GetFilteredCategoryServiceList` with a filter where the user criteria
       mask is NOT set. Validates that the number of services requested (`num_services`) is
       set to the default maximum (`EPGE_DVBSIM_MAX_NUM_SERVICES`) and that the output list
       reflects the number of services found by the SDBM API.
     - Function sets `sdbm_filtered_list.num_services` to the default maximum, and the
       output list's `num_services` matches the value returned by the SDBM API.
   * - 19
     - ``DVBSIM_Handler_NitUpdated_FPMonitorCalledOnce_TestPositive``
     - Call `DVBSIM_Handler` with `AP_EV_SDBM_NIT_UPDATED` and a zero-initialised
       `PL_APP_NEW_NIT_SUB_TABLE` payload. `FPMONITOR_HandleEvent` is expected to
       be called exactly once with event=`FP_MONITOR_EVENT_NIT_RECEIVED`, payload=NULL,
       and returns `OK`. NiceMock defaults cover all other dependencies (ProcessNewNIT
       sub-calls, TRANSPORTSTREAM, STORAGE).
     - `FPMONITOR_HandleEvent(FP_MONITOR_EVENT_NIT_RECEIVED, NULL)` is called once;
       handler returns `STATUS_CONTINUE`.
   * - 20
     - ``DVBSIM_Handler_NitUpdated_FPMonitorReturnsError_HandlerStillOk_TestNegative``
     - Call `DVBSIM_Handler` with `AP_EV_SDBM_NIT_UPDATED` and a zero-initialised
       `PL_APP_NEW_NIT_SUB_TABLE` payload. `FPMONITOR_HandleEvent` is expected to
       be called exactly once with event=`FP_MONITOR_EVENT_NIT_RECEIVED`, payload=NULL,
       but returns `ERROR`. Verifies that the handler ignores the error (the return is
       not checked in source) and still returns `STATUS_CONTINUE`.
     - `FPMONITOR_HandleEvent(FP_MONITOR_EVENT_NIT_RECEIVED, NULL)` is called once;
       handler returns `STATUS_CONTINUE` regardless of the error.
   * - 21
     - ``DVBSIM_Handler_NitUpdated_NoSignalDescAbsent_FallsBackToDefaultAndPersists_TestPositive``
     - Call `DVBSIM_Handler` with `AP_EV_SDBM_NIT_UPDATED`. `APIGetNITLinkageDescriptor`
       returns `ERROR` (NIT 0xBD linkage descriptor not found in any NIT section).
       Verifies that `CLIENT_GetDefaultNoSignalDescData` is invoked exactly once to
       obtain default QR ASCII data, and that since the default differs from what
       `STORAGE_API_GetNoSignalDescData` currently returns, the default data is
       persisted via `STORAGE_API_PutNoSignalDescData` exactly once.
     - `CLIENT_GetDefaultNoSignalDescData` called once; `STORAGE_API_PutNoSignalDescData`
       called once with the default descriptor data; handler returns `STATUS_CONTINUE`.
   * - 22
     - ``DVBSIM_Handler_NitUpdated_NoSignalDescEmpty_FallsBackToDefault_TestPositive``
     - Call `DVBSIM_Handler` with `AP_EV_SDBM_NIT_UPDATED`. `APIGetNITLinkageDescriptor`
       returns `OK` but sets `linkage_length` to 0 (descriptor found, empty payload).
       Verifies the same default-fallback and persist behaviour as the absent-descriptor
       scenario.
     - `CLIENT_GetDefaultNoSignalDescData` called once; `STORAGE_API_PutNoSignalDescData`
       called once with the default descriptor data; handler returns `STATUS_CONTINUE`.
   * - 23
     - ``DVBSIM_Handler_NitUpdated_NoSignalDescMalformedLength_NotCopiedNoFallback_TestNegative``
     - Call `DVBSIM_Handler` with `AP_EV_SDBM_NIT_UPDATED`. `APIGetNITLinkageDescriptor`
       returns `OK` with a non-zero, in-range `linkage_length`, but the embedded
       descriptor-length byte (255) exceeds the overridden
       `EPGE_NV_MAX_NOSIGNAL_DESC_DATA_LENGTH` (20). Verifies the descriptor is
       rejected as malformed: it is NOT copied, and (per the source's guard, which only
       falls back to default when status==ERROR or linkage_length==0) neither
       `CLIENT_GetDefaultNoSignalDescData` nor the NVRAM Get/Put functions are invoked.
     - `CLIENT_GetDefaultNoSignalDescData`, `STORAGE_API_GetNoSignalDescData`, and
       `STORAGE_API_PutNoSignalDescData` are all called zero times; handler returns
       `STATUS_CONTINUE`.
   * - 24
     - ``DVBSIM_Handler_NitUpdated_NoSignalDescValid_PersistsBroadcastData_TestPositive``
     - Call `DVBSIM_Handler` with `AP_EV_SDBM_NIT_UPDATED`. `APIGetNITLinkageDescriptor`
       returns `OK` with a well-formed descriptor (in-range length byte followed by that
       many QR ASCII bytes). Verifies the broadcast data is used directly
       (`CLIENT_GetDefaultNoSignalDescData` NOT called), and since it differs from the
       currently stored data, `STORAGE_API_PutNoSignalDescData` is invoked once with the
       broadcast descriptor data.
     - `CLIENT_GetDefaultNoSignalDescData` called zero times; `STORAGE_API_PutNoSignalDescData`
       called once with the broadcast descriptor data; handler returns `STATUS_CONTINUE`.
   * - 25
     - ``DVBSIM_Handler_NitUpdated_NoSignalDescUnchanged_PutNotCalled_TestNegative``
     - Call `DVBSIM_Handler` with `AP_EV_SDBM_NIT_UPDATED`. The broadcast descriptor's
       length and content are identical to what `STORAGE_API_GetNoSignalDescData`
       currently returns (verified via a mocked `memcmp_s` match). Verifies that
       `is_update_required` stays `FALSE` and `STORAGE_API_PutNoSignalDescData` is NOT
       invoked, avoiding an unnecessary NVRAM write.
     - `STORAGE_API_PutNoSignalDescData` called zero times; handler returns
       `STATUS_CONTINUE`.

Summary
=======

Total DvbSim Test Cases: **25**

Test Breakdown:
  - ENGAPIDvbSimGetSITableLoadStatus parameter validation tests: **2** (2 negative)
  - ENGAPIDvbSimGetSITableLoadStatus table status tests: **14** (14 positive - 7 loaded, 7 not loaded)
  - DVBSIM_GetFilteredCategoryServiceList tests: **2** (2 positive)
  - DVBSIM_Handler NIT_UPDATED integration tests: **2** (1 positive, 1 negative)
  - HandleNoSignalDescData no-signal QR descriptor persistence tests: **5** (3 positive, 2 negative)

All tests follow L1 best practices with:
  - TestPositive/TestNegative suffix naming convention
  - EXPECT_CALL with exact .Times() counts
  - Clear test documentation with @test headers
  - Comprehensive scenario coverage

**Test Coverage:**
  - Parameter validation (NULL checks, invalid inputs)
  - SI table load status management for all table types (NIT, BAT, SDT, EIT P/F, EIT Schedule, EIT REF, SDT_ALL_DUMMY)
  - SDBM integration for NIT and BAT tables
  - Filtered category service list retrieval with user criteria handling
  - DVBSIM_Handler event dispatcher for NIT_UPDATED events
  - FP Monitor integration via FPMONITOR_HandleEvent
  - HandleNoSignalDescData: absent/empty descriptor fallback to default, malformed
    descriptor-length-byte rejection, valid broadcast descriptor persistence, and
    skip-write-when-unchanged optimisation

**Integration Points:**
  - SDBM_API_SetSITableLoadStatus (mocked for NIT/BAT)
  - FPMONITOR_HandleEvent (mocked for NIT_UPDATED event handling)
  - SDBM_API_GetCategoryServiceData (mocked for filtered service list)
  - CLIENT_GetLinkageTypePerFeature, ENGAPIStorageGetNetworkId, APIGetNITLinkageDescriptor,
    CLIENT_GetDefaultNoSignalDescData, STORAGE_API_GetNoSignalDescData,
    STORAGE_API_PutNoSignalDescData, and memcmp_s (mocked for no-signal descriptor tests)

**Build Configuration:**
  - Component: AppEngine/si
  - Source file: dvbsim.c
  - Mock files: dvbsimMock.h/cpp, owrparserMock.h/cpp, ciscosafecMock.h/cpp
  - Test fixture: AppEngineDvbsimTest

