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

The test suite for `dvbsim` focuses on verifying the correct operation of the SI table load status management, specifically the `ENGAPIDvbSimGetSITableLoadStatus` function. This includes:

*   **Initialization and Retrieval:** Testing the ability to set and then correctly retrieve the load status for various SI tables (NIT, BAT, SDT, EIT P/F, EIT Schedule, EIT REF, TDT, TOT, SDT_ALL_DUMMY).
*   **Error Handling:** Ensuring that the system gracefully handles various error scenarios, such as providing a NULL output parameter or an invalid table ID.
*   **Boundary Conditions:** Verifying behavior with valid and invalid inputs.
*   **Interaction with SDBM:** Mocking and verifying calls to `SDBM_API_SetSITableLoadStatus` where appropriate (for NIT and BAT tables).
*   **Specific Handling for TDT, TOT, SDT_ALL_DUMMY:** Testing the behavior when `ENGAPIDvbSimSetSITableLoadStatus` returns an error for these table types, and ensuring `ENGAPIDvbSimGetSITableLoadStatus` still behaves as expected (returning the default un-set state).

Test Case Details
-----------------

The following table provides a detailed breakdown of the test cases, their objectives, scenarios covered, and expected outcomes.

.. list-table::
   :widths: 5 40 35 20
   :header-rows: 1

   * - Sr.No.
     - Test Case/Test Suite Name
     - Scenarios covered
     - Expected Result
   * - 1
     - ``GetSITableLoadStatus_NullOutputParam_ReturnsError``
     - Call `ENGAPIDvbSimGetSITableLoadStatus` with a NULL pointer for the output `is_loaded` parameter.
     - Function returns `ERROR`.
   * - 2
     - ``GetSITableLoadStatus_InvalidTableId_ReturnsErrorAndFalse``
     - Call `ENGAPIDvbSimGetSITableLoadStatus` with an invalid `SITableID`.
     - Function returns `ERROR`, and the `is_loaded` output parameter is set to `FALSE`.
   * - 3
     - ``GetSITableLoadStatus_NIT_Loaded_ReturnsTrue``
     - Set `NIT_TABLE_ID` load status to `TRUE` using `ENGAPIDvbSimSetSITableLoadStatus`, then retrieve it.
     - `ENGAPIDvbSimGetSITableLoadStatus` returns `OK`, `is_loaded` is `TRUE`.
   * - 4
     - ``GetSITableLoadStatus_NIT_NotLoaded_ReturnsFalse``
     - Set `NIT_TABLE_ID` load status to `FALSE` using `ENGAPIDvbSimSetSITableLoadStatus`, then retrieve it.
     - `ENGAPIDvbSimGetSITableLoadStatus` returns `OK`, `is_loaded` is `FALSE`.
   * - 5
     - ``GetSITableLoadStatus_BAT_Loaded_ReturnsTrue``
     - Set `BAT_TABLE_ID` load status to `TRUE` using `ENGAPIDvbSimSetSITableLoadStatus`, then retrieve it.
     - `ENGAPIDvbSimGetSITableLoadStatus` returns `OK`, `is_loaded` is `TRUE`.
   * - 6
     - ``GetSITableLoadStatus_BAT_NotLoaded_ReturnsFalse``
     - Set `BAT_TABLE_ID` load status to `FALSE` using `ENGAPIDvbSimSetSITableLoadStatus`, then retrieve it.
     - `ENGAPIDvbSimGetSITableLoadStatus` returns `OK`, `is_loaded` is `FALSE`.
   * - 7
     - ``GetSITableLoadStatus_SDT_Loaded_ReturnsTrue``
     - Set `SDT_TABLE_ID` load status to `TRUE` using `ENGAPIDvbSimSetSITableLoadStatus`, then retrieve it.
     - `ENGAPIDvbSimGetSITableLoadStatus` returns `OK`, `is_loaded` is `TRUE`.
   * - 8
     - ``GetSITableLoadStatus_SDT_NotLoaded_ReturnsFalse``
     - Set `SDT_TABLE_ID` load status to `FALSE` using `ENGAPIDvbSimSetSITableLoadStatus`, then retrieve it.
     - `ENGAPIDvbSimGetSITableLoadStatus` returns `OK`, `is_loaded` is `FALSE`.
   * - 9
     - ``GetSITableLoadStatus_EITPF_Loaded_ReturnsTrue``
     - Set `EIT_PF_TABLE_ID` load status to `TRUE` using `ENGAPIDvbSimSetSITableLoadStatus`, then retrieve it.
     - `ENGAPIDvbSimGetSITableLoadStatus` returns `OK`, `is_loaded` is `TRUE`.
   * - 10
     - ``GetSITableLoadStatus_EITPF_NotLoaded_ReturnsFalse``
     - Set `EIT_PF_TABLE_ID` load status to `FALSE` using `ENGAPIDvbSimSetSITableLoadStatus`, then retrieve it.
     - `ENGAPIDvbSimGetSITableLoadStatus` returns `OK`, `is_loaded` is `FALSE`.
   * - 11
     - ``GetSITableLoadStatus_EITSCH_Loaded_ReturnsTrue``
     - Set `EIT_SCH_TABLE_ID` load status to `TRUE` using `ENGAPIDvbSimSetSITableLoadStatus`, then retrieve it.
     - `ENGAPIDvbSimGetSITableLoadStatus` returns `OK`, `is_loaded` is `TRUE`.
   * - 12
     - ``GetSITableLoadStatus_EITSCH_NotLoaded_ReturnsFalse``
     - Set `EIT_SCH_TABLE_ID` load status to `FALSE` using `ENGAPIDvbSimSetSITableLoadStatus`, then retrieve it.
     - `ENGAPIDvbSimGetSITableLoadStatus` returns `OK`, `is_loaded` is `FALSE`.
   * - 13
     - ``GetSITableLoadStatus_EITREF_Loaded_ReturnsTrue``
     - Set `EIT_REF_TABLE_ID` load status to `TRUE` using `ENGAPIDvbSimSetSITableLoadStatus`, then retrieve it.
     - `ENGAPIDvbSimGetSITableLoadStatus` returns `OK`, `is_loaded` is `TRUE`.
   * - 14
     - ``GetSITableLoadStatus_EITREF_NotLoaded_ReturnsFalse``
     - Set `EIT_REF_TABLE_ID` load status to `FALSE` using `ENGAPIDvbSimSetSITableLoadStatus`, then retrieve it.
     - `ENGAPIDvbSimGetSITableLoadStatus` returns `OK`, `is_loaded` is `FALSE`.
   * - 15
     - ``GetSITableLoadStatus_TDT_SetTrue_GetReturnsFalse``
     - Attempt to set `TDT_TABLE_ID` load status to `TRUE` (which returns `ERROR` from `ENGAPIDvbSimSetSITableLoadStatus`), then retrieve status.
     - `ENGAPIDvbSimSetSITableLoadStatus` returns `ERROR`. `ENGAPIDvbSimGetSITableLoadStatus` returns `OK`, `is_loaded` is `FALSE`.
   * - 16
     - ``GetSITableLoadStatus_TDT_SetFalse_GetReturnsFalse``
     - Attempt to set `TDT_TABLE_ID` load status to `FALSE` (which returns `ERROR` from `ENGAPIDvbSimSetSITableLoadStatus`), then retrieve status.
     - `ENGAPIDvbSimSetSITableLoadStatus` returns `ERROR`. `ENGAPIDvbSimGetSITableLoadStatus` returns `OK`, `is_loaded` is `FALSE`.
   * - 17
     - ``GetSITableLoadStatus_TOT_SetTrue_GetReturnsFalse``
     - Attempt to set `TOT_TABLE_ID` load status to `TRUE` (which returns `ERROR` from `ENGAPIDvbSimSetSITableLoadStatus`), then retrieve status.
     - `ENGAPIDvbSimSetSITableLoadStatus` returns `ERROR`. `ENGAPIDvbSimGetSITableLoadStatus` returns `OK`, `is_loaded` is `FALSE`.
   * - 18
     - ``GetSITableLoadStatus_TOT_SetFalse_GetReturnsFalse``
     - Attempt to set `TOT_TABLE_ID` load status to `FALSE` (which returns `ERROR` from `ENGAPIDvbSimSetSITableLoadStatus`), then retrieve status.
     - `ENGAPIDvbSimSetSITableLoadStatus` returns `ERROR`. `ENGAPIDvbSimGetSITableLoadStatus` returns `OK`, `is_loaded` is `FALSE`.
   * - 19
     - ``GetSITableLoadStatus_SDTALL_SetTrue_GetReturnsFalse``
     - Attempt to set `SDT_ALL_DUMMY_TABLE_ID` load status to `TRUE` (which returns `ERROR` from `ENGAPIDvbSimSetSITableLoadStatus`), then retrieve status.
     - `ENGAPIDvbSimSetSITableLoadStatus` returns `ERROR`. `ENGAPIDvbSimGetSITableLoadStatus` returns `OK`, `is_loaded` is `FALSE`.
   * - 20
     - ``GetSITableLoadStatus_SDTALL_SetFalse_GetReturnsFalse``
     - Attempt to set `SDT_ALL_DUMMY_TABLE_ID` load status to `FALSE` (which returns `ERROR` from `ENGAPIDvbSimSetSITableLoadStatus`), then retrieve status.
     - `ENGAPIDvbSimSetSITableLoadStatus` returns `ERROR`. `ENGAPIDvbSimGetSITableLoadStatus` returns `OK`, `is_loaded` is `FALSE`.

