.. _s19_t1_serviceinformation:

S19_T1_ServiceInformationOperations
===================================

Test Scope
----------

This test case verifies ServiceInformation operations including retrieval, update and persistence of service-related metadata. It covers:

*   Retrieving service information for valid and invalid service identifiers.
*   Updating service metadata and verifying persistence.
*   Rollback behavior on failure conditions.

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
       -   - Prepare test environment and initialize ServiceInformationSuite.
       - ServiceInformationSuite initialized.
       - Ensures prerequisites and configuration are in place.
   *   - **TestCase 1: Retrieve Service Information**
       -   - Query service information for a valid service id.
           - Inspect returned metadata fields.
       - Returned metadata contains expected keys and non-empty values.
       - Verifies correct retrieval and parsing of service metadata.
   *   - **TestCase 2: Update and Persist**
       -   - Modify a metadata field and persist change.
           - Re-query and validate persisted value.
       - Persisted value matches the updated value.
       - Validates persistence and correct write-back behavior.
   *   - **Exception Handling**
       -   - Simulate failure conditions and catch exceptions.
       - No unhandled exceptions; errors are logged and rollback occurs where applicable.
       - Ensures robust error handling and rollback.
   *   - **Uninitialization**
       -   - Release resources and log results.
       - Test result set to PASS if retrieval and persistence checks pass; else FAIL.
       - Cleans up persistent state to avoid side-effects.

Implementation Notes
--------------------

- Main logic interacts with service registry and persistent storage.
- Uses defensive exception handling around IO/persistence calls.
- Result criteria: PASS when returned metadata matches expected schema and persisted updates are retrievable.
