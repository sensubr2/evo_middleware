OWRParser Unit Test Cases Documentation
=======================================

This document provides detailed documentation for the unit test cases implemented in `owrparserTest.cpp`. It includes descriptions of the test scenarios, use cases, and the expected results for each test case.

Component Under Test
--------------------

*   **Component:** One-Way Recommendations Parser (OWRParser)
*   **Source File:** `owrparser.c`
*   **Test File:** `owrparserTest.cpp`

Test Suite Overview
-------------------

The test suite for `owrparser` primarily targets the `OWRPARSER_GetMostViewedGenre` function. This function is responsible for retrieving a list of most viewed genres based on specified criteria, interacting with the Search and Query Engine (SE) and managing memory for the results. The tests aim to ensure the robustness and correctness of this process by covering:

*   **Memory Allocation Handling:**
    *   Behavior when memory allocation (`APIMalloc`) for the genre list fails.
*   **SE Query API Interaction:**
    *   Handling of errors from `SEQUERYAPI_GetList`.
    *   Correct processing when `SEQUERYAPI_GetList` returns successfully but with zero items.
    *   Correct processing when `SEQUERYAPI_GetList` returns a list of genre records.
*   **Filtering Logic:**
    *   Correctly filtering and collecting sub-genres when `include_filter_genre_value` is `TRUE` and the main genre matches.
    *   Correctly filtering and collecting unique main genres when `include_filter_genre_value` is `FALSE` and the main genre does not match the filter.
*   **Output Count Management:**
    *   Ensuring the output `genre_count` is correctly updated based on the number of items found.
    *   Respecting the input `genre_count` as a limit for the number of items to return.
    *   Handling cases where the number of items returned by `SEQUERYAPI_GetList` is less than the requested `genre_count`.
*   **Ordering Behavior (CR837 / EVOLUTION-388):**
    *   Preserving category sequence from `MOST_VIEWED_SERVICE_GENRE` for equal-rank entries when `include_filter_genre_value` is `FALSE`.
    *   Preserving sub-genre sequence from `MOST_VIEWED_SERVICE_GENRE_HIERARCHY` for equal-rank entries when `include_filter_genre_value` is `TRUE`.
*   **Resource Management:**
    *   Properly freeing allocated memory (`APIFree`) in both success and failure scenarios.

Test Case Details
-----------------

The following table provides a detailed breakdown of the test cases, their objectives, scenarios covered, and expected outcomes.

.. list-table::
   :widths: 5 50 55 40
   :header-rows: 1

   * - Sr.No.
     - Test Case/Test Suite Name
     - Scenarios covered
     - Expected Result
   * - 1
     - ``OWRPARSER_GetMostViewedGenre_APIMallocFailsTestNegative``
     - `APIMalloc` (mocked) returns `NULL` when attempting to allocate memory for `se_genre_list`.
     - Function returns `ERROR`. `APPBASE_MemSet`, `SEQUERYAPI_GetList`, and `APIFree` are not called.
   * - 2
     - ``OWRPARSER_GetMostViewedGenre_SEQUERYAPIGetListFailsTestNegative``
     - `APIMalloc` succeeds. `SEQUERYAPI_GetList` (mocked) returns an error status (e.g., `ERROR`).
     - Function returns the error status from `SEQUERYAPI_GetList`. `APIFree` is called to release the allocated buffer. Output `genre_count` is set to 0.
   * - 3
     - ``OWRPARSER_GetMostViewedGenre_SEQUERYAPIGetListReturnsZeroItemsTestPositive``
     - `APIMalloc` succeeds. `SEQUERYAPI_GetList` (mocked) returns `OK` but sets the number of items found to 0.
     - Function returns `OK`. `APIFree` is called. Output `genre_count` is set to 0.
   * - 4
     - ``OWRPARSER_GetMostViewedGenre_IncludeFilterTrue_MatchingSubGenresTestPositive``
     - `include_filter_genre_value` is `TRUE`. `SEQUERYAPI_GetList` returns items, some of whose main genre matches the input `genre_value_filter`.
     - Function returns `OK`. `mvg_list_buffer` is populated with the sub-genres (`srv_genres[1]`) of the matching items. Output `genre_count` reflects the number of matching sub-genres found. `APIFree` is called.
   * - 5
     - ``OWRPARSER_GetMostViewedGenre_IncludeFilterFalse_UniqueNonMatchingMainGenresTestPositive``
     - `include_filter_genre_value` is `FALSE`. `SEQUERYAPI_GetList` returns items.
     - Function returns `OK`. `mvg_list_buffer` is populated with unique main genres (`srv_genres[0]`) that do not match the input `genre_value_filter`. Output `genre_count` reflects the number of unique non-matching main genres found. `APIFree` is called.
   * - 6
     - ``OWRPARSER_GetMostViewedGenre_IncludeFilterFalse_PreservesEqualRankGenreSequenceTestPositive``
     - `include_filter_genre_value` is `FALSE`. `SEQUERYAPI_GetList` returns `MOST_VIEWED_SERVICE_GENRE` records with equal rank in watch order: `{20,0}` then `{10,0}`.
     - Function returns `OK`. `mvg_list_buffer` preserves returned order as `{20, 10}` with `genre_count` set to 2. `APIFree` is called.
   * - 7
     - ``OWRPARSER_GetMostViewedGenre_IncludeFilterTrue_PreservesEqualRankSubGenreSequenceTestPositive``
     - `include_filter_genre_value` is `TRUE`. `SEQUERYAPI_GetList` returns `MOST_VIEWED_SERVICE_GENRE_HIERARCHY` records with equal rank in watch order for genre `20`: `{20,40}` then `{20,30}`.
     - Function returns `OK`. `mvg_list_buffer` preserves returned order as `{40, 30}` with `genre_count` set to 2. `APIFree` is called.
   * - 8
     - ``OWRPARSER_GetMostViewedGenre_InputGenreCountLimitsOutputTestPositive``
     - `SEQUERYAPI_GetList` returns more matching items than the input `genre_count_in_out` allows.
     - Function returns `OK`. The number of genres written to `mvg_list_buffer` is limited by the initial `genre_count_in_out`. Output `genre_count` is updated to this limit. `APIFree` is called.
   * - 9
     - ``OWRPARSER_GetMostViewedGenre_SeListNumItemsLimitsOutputTestPositive``
     - Input `genre_count_in_out` is larger than the number of matching items returned by `SEQUERYAPI_GetList`.
     - Function returns `OK`. The number of genres written to `mvg_list_buffer` is limited by the actual number of matching items found by `SEQUERYAPI_GetList`. Output `genre_count` reflects this actual count. `APIFree` is called.
   * - 10
     - ``OWRPARSER_GetMostViewedGenre_IncludeFilterTrue_NoMatchingMainGenresTestPositive``
     - `include_filter_genre_value` is `TRUE`. `SEQUERYAPI_GetList` returns items, but none of their main genres match the input `genre_value_filter`.
     - Function returns `OK`. `mvg_list_buffer` is not populated. Output `genre_count` is 0. `APIFree` is called.
