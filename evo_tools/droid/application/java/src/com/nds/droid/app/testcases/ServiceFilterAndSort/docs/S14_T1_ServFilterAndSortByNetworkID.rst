.. _s14-t1-servfilterandsortbynetworkid-test-details:

S14_T1_ServFilterAndSortByNetworkID Test Case Details
======================================================

This document provides a comprehensive overview of the ``S14_T1_ServFilterAndSortByNetworkID`` test case, including its scope, test steps, and detailed descriptions.

Test Case: S14_T1_ServFilterAndSortByNetworkID
-----------------------------------------------

Test Scope
----------

.. list-table::
   :widths: 25 75
   :header-rows: 1

   * - Attribute
     - Description
   * - Test Objectives
     - * Validate service list filtering based on network ID.
       * Validate alphabetic sorting functionality in ascending order.
       * Verify the integration of composite service filters with sort criteria.
       * Ensure proper handling of DVB service type filtering excluding interactive services.
       * Validate environment-agnostic alphabetic sorting without dependency on mock configuration data.
   * - Service Types Covered
     - * DVB services (excluding pure interactive services)
       * Broadcaster network services
   * - Dependencies
     - * ``ServiceListFactory``
       * ``EPGServiceList``
       * ``CompositeServiceFilter``
       * ``EPGServiceListFilter``
       * ``EnhancedServiceFilter``
       * ``SortCriteria``
       * ``ServiceFilterAndSortSuite`` (for configuration parameters)
   * - Assumptions
     - * The system has access to services with the specified network ID.
       * The ``ServiceFilterAndSortSuite.DEFAULT_NETWORK_ID`` is properly configured.
       * The EPG service query system is functional and accessible.
       * Services have valid, non-null service names for alphabetic sorting validation.
   * - Pass/Fail Criteria
     - * **Pass:** Service list is successfully retrieved, filtered, and sorted. The first 5 services are validated to be in correct alphabetic order (case-insensitive).
       * **Fail:** Service list retrieval fails, alphabetic sorting validation fails, or any exception occurs during execution.

Test Steps and Descriptions
---------------------------

.. list-table::
   :widths: 23 77
   :header-rows: 1

   * - Test Step
     - Description
   * - Initialization
     - 1. Initialize the ``ServiceListFactory`` instance using ``ServiceListFactory.getInstance()``.
       2. Set up test logging mechanism for tracking execution progress.
       3. Initialize member variables for service list management.
   * - Filter Configuration
     - 1. Create a ``CompositeServiceFilter`` object using ``CompositeServiceFilter.getCompositeServiceFilter()``.
       2. Create an array of ``EPGServiceListFilter`` with one element.
       3. Initialize the service filter using ``EPGServiceListFilter.getEPGServiceListFilter()``.
       4. Configure the filter with:
          
          * Network ID: ``ServiceFilterAndSortSuite.DEFAULT_NETWORK_ID``
          * Network Type: ``EnhancedServiceFilter.NETWORK_TYPE_BROADCASTER_NETWORK``
          * DVB Service Type Mask: ``SVC_TYPE_ALL_MASK & ~SVC_TYPE_PURE_INTERACTIVE_MASK``
   * - Sort Configuration
     - 1. Create a ``SortCriteria`` object.
       2. Set sort type to ``SortCriteria.SORT_TYPE_ALPHABETIC``.
       3. Set sort order to ``SortCriteria.SORT_ORDER_ASCENDING``.
   * - Service List Retrieval
     - 1. Add the configured service filter to the composite filter using ``compositeServiceFilter1.add(serviceFilter1[0])``.
       2. Call ``serviceListFactory.getEPGServiceList(compositeServiceFilter1, sortCriteria)`` to retrieve the filtered and sorted service list.
       3. Log the size of the retrieved service list for verification.
   * - Data Extraction
     - 1. Perform first pass to count services with non-null service names.
       2. Create string array ``droidChannelList`` with exact size based on valid service count.
       3. Perform second pass to populate ``droidChannelList`` with non-null service names.
       4. Extract each service name using ``service.getServiceName()`` and store in the array.
       5. Track insert index to ensure proper array population.
   * - Validation
     - 1. Call ``validateAlphabeticSorting(droidChannelList)`` to validate alphabetic ordering.
       2. Check the first 5 services for proper alphabetic sorting (case-insensitive).
       3. For each pair of consecutive services, truncate names to 29 characters for comparison consistency.
       4. Convert service names to lowercase for case-insensitive comparison.
       5. Verify that each service name is alphabetically less than or equal to the next service name.
       6. Set test result to ``PASS`` if all services are properly sorted, otherwise set to ``FAIL``.
   * - Exception Handling
     - 1. Handle ``InvalidParameterException`` for invalid filter parameters.
       2. Handle ``ObjectNotCreatedException`` for service creation failures.
       3. Handle ``InvalidServiceException`` for invalid service objects.
       4. Handle generic ``Exception`` for any other unexpected errors.
       5. Log detailed exception information including message ID and stack trace.
   * - Cleanup
     - 1. Check if ``epgServiceList1`` is not null.
       2. Call ``epgServiceList1.destroy()`` to properly release resources.
       3. Set ``epgServiceList1`` to null.
       4. Set ``serviceListFactory`` to null.
       5. Log cleanup completion for verification.

Implementation Details
----------------------

Method Breakdown
~~~~~~~~~~~~~~~~

.. list-table::
   :widths: 30 70
   :header-rows: 1

   * - Method
     - Description
   * - ``init(String sequenceId, TestCaseParam param)``
     - Initializes the test case by setting up the ServiceListFactory and logging infrastructure. Returns true on successful initialization.
   * - ``execute()``
     - Main execution method that orchestrates the test by calling ``getSatList()`` method and managing the overall test flow.
   * - ``getSatList()``
     - Core test logic that configures filters, retrieves service list, extracts service names, and validates alphabetic sorting of services.
   * - ``validateAlphabeticSorting(String[] droidChannelList)``
     - Validates that the first 5 services in the list are in alphabetic order (case-insensitive). Service names are truncated to 29 characters for consistent comparison. Returns true if properly sorted, false otherwise.
   * - ``log(String msg)``
     - Utility method for consistent logging throughout the test case execution.
   * - ``unInit()``
     - Cleanup method that calls ``cleanup()`` and ensures proper resource deallocation.
   * - ``cleanup()``
     - Destroys service list objects and clears references to prevent memory leaks.

Configuration Parameters
~~~~~~~~~~~~~~~~~~~~~~~~

.. list-table::
   :widths: 40 60
   :header-rows: 1

   * - Parameter
     - Description
   * - ``ServiceFilterAndSortSuite.DEFAULT_NETWORK_ID``
     - Network ID used for filtering services. Typically represents a specific broadcaster network.

Error Handling
~~~~~~~~~~~~~~

The test case implements comprehensive error handling for various scenarios:

* **Configuration Errors**: Network configuration issues are caught and logged with detailed error messages.
* **Service Query Errors**: Invalid parameters or service creation failures are handled with specific exception types.
* **Data Validation Errors**: Alphabetic sorting violations are detected and reported through the validation mechanism.
* **Resource Management**: Proper cleanup ensures no memory leaks occur even when exceptions are thrown.

Performance Considerations
~~~~~~~~~~~~~~~~~~~~~~~~~~

* **Memory Usage**: Service lists are properly destroyed after use to prevent memory accumulation.
* **Execution Time**: The test measures and logs service retrieval and comparison times for performance monitoring.
* **Resource Cleanup**: Explicit cleanup prevents resource leaks in long-running test suites.

Troubleshooting Guide
~~~~~~~~~~~~~~~~~~~~~

Common Issues and Solutions:

1. **Alphabetic Sorting Validation Failure**
   
   * Verify the sort criteria is set to SORT_TYPE_ALPHABETIC with SORT_ORDER_ASCENDING
   * Check if services are actually being sorted by the EPG service query system
   * Ensure service names are being compared case-insensitively
   * Verify that the first 5 services are sufficient for validation in the current environment

2. **Service Name Truncation Issues**
   
   * Note that service names are truncated to 29 characters for comparison consistency
   * Verify that services with similar long names (>29 chars) are still distinguishable after truncation
   * Check logs to see the actual truncated service names being compared

3. **Null Service Names**
   
   * The test filters out services with null names during data extraction
   * Verify that sufficient services with valid names exist for the test
   * Ensure at least 5 services have non-null names for proper validation

4. **Network or Service Query Errors**
   
   * Verify network connectivity and EPG service availability
   * Check if the specified network ID exists in the current service configuration
   * Ensure the ServiceListFactory is properly initialized

Expected Test Output
~~~~~~~~~~~~~~~~~~~~

Successful test execution should produce logging output similar to:

.. code-block:: text

   S14_T1_ServFilterAndSortByNetworkID init start
   S14_T1_ServFilterAndSortByNetworkID init ends
   S14_T1_ServFilterAndSortByNetworkID --> TEST CASE for getting NILESAT list in sorted order
   S14_T1_ServFilterAndSortByNetworkID execute start
   S14_T1_ServFilterAndSortByNetworkID getSatList start
   S14_T1_ServFilterAndSortByNetworkID , serviceFilter is got
   S14_T1_ServFilterAndSortByNetworkID  composite service filter is added
   S14_T1_ServFilterAndSortByNetworkID ,  EpgServiceList size = [X]
   S14_T1_ServFilterAndSortByNetworkID  service at index [0] = [ServiceName1]
   S14_T1_ServFilterAndSortByNetworkID  service at index [1] = [ServiceName2]
   ...
   S14_T1_ServFilterAndSortByNetworkID ---> TEST CASE PASSED
   S14_T1_ServFilterAndSortByNetworkID getSatList ends
   S14_T1_ServFilterAndSortByNetworkID execute ends

Related Test Cases
~~~~~~~~~~~~~~~~~~

This test case is part of the ServiceFilterAndSort test suite and may be related to:

* Other network ID filtering tests with different sort criteria
* Service type filtering tests
* Performance tests for service list operations
* Integration tests combining multiple filter and sort operations
