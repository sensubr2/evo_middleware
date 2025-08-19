.. _s18_t1_servicegenre:

S18_T1_ServiceGenre
===================

Test Scope
----------

This test case verifies the retrieval of service categories (News, entertainment, sports, movies, music, children and youth, Arts and cultures) using EPG filters and the service list factory. It covers the following use cases:

*   Retrieving EPG service lists for both empty and valid service genre categories.
*   Validates correct handling of empty and non-empty service lists.
*   Ensures robust exception handling for invalid or unexpected scenarios during filter and retrieval.

Test Steps and Expected Results
-------------------------------

.. list-table::
   :widths: 10 20 20 50
   :header-rows: 1

   *   - Use Case
       - Steps
       - Expected Result
       - Description
   *   - **Initialization**
       -   - Initialize ServiceListFactory and prepare test environment.
       - ServiceListFactory instance is ready.
       - Ensures a clean test environment by setting up required objects and parameters.
   *   - **TestCase 1: Empty Service Genre**
       -   - Set filters for empty service genre category.
           - Retrieve EPG service list.
       - EPG service list size is 0.
       - Verifies correct handling of empty service genre.
   *   - **TestCase 2: Valid Service Genre**
       -   - Set filters for valid service genre category.
           - Retrieve EPG service list.
       - EPG service list size is greater than 0.
       - Verifies correct retrieval of valid service genre.
   *   - **Exception Handling**
       -   - Catch and log exceptions during filter and retrieval.
       - No unhandled exceptions; test logs errors as expected.
       - Ensures robust error handling for invalid or unexpected scenarios.
   *   - **Uninitialization**
       -   - Release resources and log results.
       - Test result is set to PASS if both genre cases are handled as expected, else FAIL.
       - Cleans up by releasing resources and parameters after test completion.
