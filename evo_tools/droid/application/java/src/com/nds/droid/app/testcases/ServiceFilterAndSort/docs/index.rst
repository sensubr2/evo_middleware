EVP L3 ServiceFilterAndSort Test Plan Documentation
==================================================

.. toctree::
   :maxdepth: 2
   :caption: Contents:

   S14_T1_ServFilterAndSortByNetworkID

Welcome to the documentation for the EVP L3 ServiceFilterAndSort test plan. This documentation provides details about the test cases and procedures for validating the functionality of various service filtering and sorting scenarios.

These test cases are designed to test the service list filtering and sorting capabilities within the NDS Droid framework, specifically focusing on EPG service query operations.

.. note::

   This documentation is generated using Sphinx and reStructuredText (RST).

Test Suite Overview
===================

The ServiceFilterAndSort test suite validates critical functionality for:

* **Service Filtering**: Testing various filter criteria including network ID, service type, and composite filters
* **Service Sorting**: Validating alphabetic and custom sorting algorithms  
* **Data Validation**: Ensuring filtered and sorted results match expected outcomes
* **Performance**: Measuring service query and processing performance
* **Error Handling**: Verifying proper exception handling and error recovery

Test Categories
===============

Network-Based Filtering
-----------------------

Tests that validate service filtering based on network characteristics:

* Network ID filtering
* Network type filtering (Broadcaster, Satellite, etc.)
* Combined network criteria filtering

Service Type Filtering  
---------------------

Tests that validate filtering based on DVB service types:

* Digital TV services
* Radio services
* Data services
* Interactive service exclusion

Sorting Algorithms
-----------------

Tests that validate various sorting mechanisms:

* Alphabetic sorting (ascending/descending)
* Numeric sorting
* Custom sort criteria
* Multi-level sorting

Integration Tests
----------------

Tests that validate combined operations:

* Filter + Sort combinations
* Multiple filter criteria
* Performance under load
* Resource management

Framework Components
===================

The test suite utilizes the following key components:

Core Service Classes
-------------------

* ``ServiceListFactory``: Factory for creating and managing service lists
* ``EPGServiceList``: Container for EPG service data and operations
* ``Service``: Individual service representation with metadata

Filter Components
----------------

* ``CompositeServiceFilter``: Multi-criteria filtering support
* ``EPGServiceListFilter``: Individual filter criterion implementation
* ``EnhancedServiceFilter``: Advanced filtering capabilities
* ``DVBServiceFilter``: DVB-specific service filtering

Sort Components
--------------

* ``SortCriteria``: Configuration for sorting operations
* Sort types: Alphabetic, Numeric, Custom
* Sort orders: Ascending, Descending

Configuration Management
-----------------------

* ``DroidConfig``: Configuration file management and parameter access
* ``ServiceFilterAndSortSuite``: Test suite configuration and shared parameters
* Mock data management for validation

Test Execution Guidelines
=========================

Prerequisites
------------

Before running the ServiceFilterAndSort tests:

1. **System Setup**: Ensure NDS Droid framework is properly initialized
2. **Service Data**: Verify EPG service data is available and accessible
3. **Configuration**: Check that DroidConfig files contain required test parameters
4. **Network**: Ensure network connectivity for service data retrieval
5. **Resources**: Verify sufficient system resources for service list operations

Execution Process
----------------

1. **Initialization Phase**
   
   * Initialize test framework components
   * Load configuration parameters
   * Set up logging and monitoring

2. **Test Execution Phase**
   
   * Run individual test cases in sequence
   * Capture execution metrics and logs
   * Handle exceptions and error conditions

3. **Validation Phase**
   
   * Compare results with expected outcomes
   * Validate data integrity and consistency
   * Generate test reports

4. **Cleanup Phase**
   
   * Release allocated resources
   * Clean up temporary data
   * Archive logs and results

Result Interpretation
====================

Test Results
-----------

* **PASS**: Test completed successfully with all validations passing
* **FAIL**: Test completed but validation failed or results don't match expectations
* **ERROR**: Test failed due to exceptions, system errors, or configuration issues

Performance Metrics
------------------

Key performance indicators tracked during test execution:

* Service list retrieval time
* Filter processing time  
* Sort operation duration
* Memory usage patterns
* Resource cleanup efficiency

Validation Criteria
------------------

Tests are validated against multiple criteria:

* **Functional**: Service filtering and sorting work as expected
* **Data Integrity**: Results match expected mock data
* **Performance**: Operations complete within acceptable time limits
* **Resource Management**: No memory leaks or resource exhaustion
* **Error Handling**: Proper exception handling and recovery

Troubleshooting
===============

Common Issues
------------

1. **Configuration Problems**
   
   * DroidConfig file missing or inaccessible
   * Invalid configuration parameters
   * Missing mock data for validation

2. **Service Query Issues**
   
   * Network connectivity problems
   * EPG service unavailable
   * Invalid filter parameters

3. **Data Validation Failures**
   
   * Service list size mismatches
   * Service name inconsistencies  
   * Sort order validation failures

4. **Performance Issues**
   
   * Slow service retrieval
   * Memory usage concerns
   * Resource cleanup problems

Debug Information
----------------

Enable detailed debugging by:

* Setting appropriate log levels in test configuration
* Enabling verbose output for service operations
* Monitoring system resources during execution
* Capturing detailed exception stack traces

Support Resources
================

For additional help and information:

* **Framework Documentation**: NDS Droid framework reference guides
* **API Reference**: EPG service query API documentation
* **Configuration Guide**: DroidConfig parameter reference
* **Best Practices**: Test development and execution guidelines

Indices and tables
==================

* :ref:`genindex`
* :ref:`modindex`
* :ref:`search`
