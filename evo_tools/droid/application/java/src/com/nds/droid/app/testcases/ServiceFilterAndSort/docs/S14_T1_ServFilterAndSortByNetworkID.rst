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
       * ``DroidConfig``
       * ``ServiceFilterAndSortSuite`` (for configuration parameters)
   * - Assumptions
     - * The system has access to services with the specified network ID.
       * The ``ServiceFilterAndSortSuite.DEFAULT_NETWORK_ID`` is properly configured.
       * The DroidConfig file contains a valid mock service list for comparison.
       * The EPG service query system is functional and accessible.
   * - Pass/Fail Criteria
     - * **Pass:** Service list is successfully retrieved, filtered, and sorted. The resulting list matches the expected mock service list in both size and content order.
       * **Fail:** Service list retrieval fails, size mismatch with expected list, service name mismatch, or any exception occurs during execution.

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
     - 1. Create a string array ``droidChannelList`` with size equal to the service list size.
       2. Iterate through the ``epgServiceList1`` using a for loop.
       3. For each service, extract the service name using ``service.getServiceName()``.
       4. Store each service name in the corresponding index of ``droidChannelList``.
       5. Log each service name with its index for debugging purposes.
   * - Validation
     - 1. Call ``compareWithTempMockServiceList(droidChannelList)`` to compare with expected results.
       2. Load the mock service list from DroidConfig using ``mockServiceList()`` method.
       3. Compare the size of both lists.
       4. Perform element-by-element comparison of service names.
       5. Set test result to ``PASS`` if all comparisons succeed, otherwise set to ``FAIL``.
   * - Exception Handling
     - 1. Handle ``InvalidParameterException`` for invalid filter parameters.
       2. Handle ``ObjectNotCreatedException`` for service creation failures.
       3. Handle ``InvalidServiceException`` for invalid service objects.
       4. Handle generic ``Exception`` for any other unexpected errors.
       5. Log detailed exception information including message ID and stack trace.
   * - Mock Data Loading
     - 1. Create a new ``DroidConfig`` instance.
       2. Open the DroidConfig file using ``openDroidCfgFile()``.
       3. Read the service list size from configuration: ``getInteger("SERVICE_LIST", "SERVICE_LIST_SIZE")``.
       4. Iterate through the configured service list length.
       5. For each service, read the service name: ``getString("SERVICE_LIST", "SERVICE_NAME_" + (i + 1))``.
       6. Add each service name to a ``Vector`` using ``addElement(serviceName)``.
       7. Close the configuration file and return the service list vector.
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
     - Core test logic that configures filters, retrieves service list, extracts service names, and performs validation against mock data.
   * - ``compareWithTempMockServiceList(String[] droidChannelList)``
     - Compares the retrieved service list with the expected mock service list. Returns true if lists match exactly, false otherwise.
   * - ``mockServiceList()``
     - Loads the expected service list from DroidConfig file. Returns a Vector containing the expected service names in proper order.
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
   * - ``SERVICE_LIST_SIZE`` (DroidConfig)
     - Number of expected services in the mock service list configuration.
   * - ``SERVICE_NAME_X`` (DroidConfig)
     - Individual service names stored in DroidConfig for validation purposes, where X is the service index.

Error Handling
~~~~~~~~~~~~~~

The test case implements comprehensive error handling for various scenarios:

* **Configuration Errors**: DroidConfig file access issues are caught and logged with detailed error messages.
* **Service Query Errors**: Invalid parameters or service creation failures are handled with specific exception types.
* **Data Validation Errors**: Mismatches in service list content are detected and reported through the comparison mechanism.
* **Resource Management**: Proper cleanup ensures no memory leaks occur even when exceptions are thrown.

Performance Considerations
~~~~~~~~~~~~~~~~~~~~~~~~~~

* **Memory Usage**: Service lists are properly destroyed after use to prevent memory accumulation.
* **Execution Time**: The test measures and logs service retrieval and comparison times for performance monitoring.
* **Resource Cleanup**: Explicit cleanup prevents resource leaks in long-running test suites.

Troubleshooting Guide
~~~~~~~~~~~~~~~~~~~~~

Common Issues and Solutions:

1. **Service List Size Mismatch**
   
   * Verify DroidConfig SERVICE_LIST_SIZE parameter
   * Check if the configured network ID returns the expected number of services
   * Ensure the DVB service type mask is correctly configured

2. **Service Name Mismatch**
   
   * Verify the alphabetic sorting is working correctly
   * Check if service names in DroidConfig match actual service names
   * Ensure case sensitivity is handled properly in comparisons

3. **Configuration File Errors**
   
   * Verify DroidConfig file exists and is accessible
   * Check file format and ensure all required parameters are present
   * Validate file permissions for read access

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
