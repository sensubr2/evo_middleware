========================================
Event Test Suite
========================================

.. contents:: Table of Contents
   :depth: 3
   :local:

1. Overview
===========

This document describes the Event module test cases with structured details for scope, use cases, steps, and criteria. The Event test suite validates Electronic Program Guide (EPG) event information retrieval, specifically focusing on Present/Following (PF) event data validation across multiple services.

2. Test Suite Details
======================

Test Suite Overview
--------------------

Comprehensive test suite for EPG Event functionality covering Present and Following event data retrieval, validation of event timing, event transitions, and SI (Service Information) query operations. The suite ensures that event information is correctly retrieved, timed, and transitioned across different services in the broadcast stream.

Key functionalities tested include:

* Present/Following (PF) event data retrieval
* Event timing validation (start time, duration, end time)
* Event transition verification between consecutive events
* SI query operations for event information
* Event data validation across multiple services
* Grid-based event query functionality

Suite Configuration
--------------------

+-------------------+-------------------------+------------------------------------------------------------------+
| Parameter         | Value                   | Description                                                      |
+===================+=========================+==================================================================+
| Suite Title       | EventSuite              | EPG Event Information Test Suite                                 |
+-------------------+-------------------------+------------------------------------------------------------------+
| Suite Number      | S13                     | Suite identifier for Event testing                               |
+-------------------+-------------------------+------------------------------------------------------------------+
| Test Components   | 1 Test Case             | Present/Following event validation                               |
+-------------------+-------------------------+------------------------------------------------------------------+
| Video Control     | Required                | Service tuning and streaming capabilities                        |
+-------------------+-------------------------+------------------------------------------------------------------+
| Configuration File| droid.cfg               | Contains service configuration and channel mappings              |
+-------------------+-------------------------+------------------------------------------------------------------+
| EPG Support       | Required                | Electronic Program Guide data availability                       |
+-------------------+-------------------------+------------------------------------------------------------------+
| SI Manager        | Required                | Service Information query and management                         |
+-------------------+-------------------------+------------------------------------------------------------------+
| Service Types     | SD Clear Services       | Standard Definition clear (non-encrypted) services               |
+-------------------+-------------------------+------------------------------------------------------------------+
| Query Type        | Grid SI Query           | Grid-based Service Information queries                           |
+-------------------+-------------------------+------------------------------------------------------------------+
| Event Filter      | DVB Event Filter        | DVB-compliant event filtering mechanism                          |
+-------------------+-------------------------+------------------------------------------------------------------+
| Max PF Events     | 3                       | Maximum number of Present/Following events for validation        |
+-------------------+-------------------------+------------------------------------------------------------------+

3. Test Cases Summary
=====================

+---------------------------------------------------------------+--------------------------------------------------+----------------------------------------------------------------+
| Test Case Name                                                | File Name                                        | Description                                                    |
+===============================================================+==================================================+================================================================+
| TC-001: S13_T1_EventTestCase                                  | S13_T1_EventTestCase.java                        | Validate Present/Following event data and timing accuracy      |
+---------------------------------------------------------------+--------------------------------------------------+----------------------------------------------------------------+

4. Detailed Test Cases
======================

4.1 TC-001: S13_T1_EventTestCase
---------------------------------

Scope
~~~~~

This test case validates the Present and Following (PF) event information retrieval for EPG services. It ensures that event timing is accurate, event transitions are seamless, and that the current time falls within the correct event window. The test validates event data across multiple services without requiring tuning to each service individually.

The test performs comprehensive validation of:

* Event data retrieval using SI (Service Information) queries
* Present event timing accuracy (current event)
* Following event timing accuracy (next scheduled event)
* Event transition logic (Present event end time = Following event start time)
* Current time validation within event boundaries
* Multi-service event data validation

Test Use Cases
~~~~~~~~~~~~~~

* Retrieve Present/Following event data for tuned service
* Validate event timing accuracy for multiple services
* Verify event transition continuity between consecutive events
* Confirm current time falls within present event window
* Test SI query operations for event information
* Validate event data across service range without tuning
* Test Grid SI query functionality for multiple services
* Verify EPG event filter configuration and operation

Test Steps
~~~~~~~~~~

1. Initialize test environment and configuration
   
   * Load configuration helper (CFGDataHelper)
   * Get SD Clear service channel number from configuration
   * Initialize ServiceSelector for channel tuning
   * Initialize SIManager for Service Information queries
   * Register SI query listener for asynchronous callbacks

2. Configure service selection and tuning
   
   * Retrieve default SD Clear service from configuration
   * Tune to the specified SD Clear service
   * Wait for tuning stabilization (10 seconds)
   * Verify service is successfully tuned

3. Set up event filters and query parameters
   
   * Create DVB Event Filter instance
   * Set event filter start time to current UTC time
   * Set event filter duration (60 minutes window)
   * Configure Grid SI Query filter with event filter

4. Configure service filter for multi-service query
   
   * Set service filter start channel number
   * Set service filter end channel number (start + 3)
   * Create composite service filter
   * Get EPG service list using service list factory

5. Execute Grid SI query for event data
   
   * Configure Grid SI filter with service list
   * Set window parameters (start index, service count)
   * Create SI query request with configured filters
   * Send SI query to SIManager
   * Handle synchronous (OK) or asynchronous (PENDING) response

6. Process query response and validate event data
   
   * Retrieve Grid SI query response
   * Extract Grid SI data from response
   * Get service array from Grid data
   * Iterate through each service in the array

7. For each service, validate Present/Following events
   
   * Get event list for the service
   * Extract first event (Present event - event1)
   * Extract second event (Following event - event2)
   * Get current UTC time for validation

8. Perform event timing validations
   
   * Validate current time >= Present event start time
   * Validate current time <= Following event start time
   * Validate Present event end time = Following event start time
   * Calculate: event1_end_time = event1_start_time + event1_duration
   * Verify: event1_end_time == event2_start_time

9. Handle asynchronous responses
   
   * Wait for SI query callback (up to 30 seconds)
   * Process callback with query status
   * Validate results from callback response

10. Clean up and finalize test
    
    * Deregister SI query listener
    * Destroy EPG service list
    * Release all allocated resources
    * Set test result based on validation outcomes
    * Report PASS or FAIL status

Pass Criteria
~~~~~~~~~~~~~

.. note::
   * Service tuning completes successfully without exceptions
   * SI query request executes without errors
   * Event list contains at least 2 events (Present and Following)
   * Current time is greater than or equal to Present event start time
   * Current time is less than or equal to Following event start time
   * Present event end time equals Following event start time (seamless transition)
   * Event timing calculation is accurate: ``event1_start_time + event1_duration = event2_start_time``
   * All services in the range return valid event data
   * No exceptions occur during event retrieval or validation
   * SI query response is received (synchronous or asynchronous)
   * Grid SI data is successfully extracted
   * Event filter and service filter configuration succeeds
   * Resource cleanup completes successfully

Fail Criteria
~~~~~~~~~~~~~

.. warning::
   * Service tuning fails with exceptions (IllegalArgumentException, ServiceNotFoundException, InvalidLocatorException, StreamException)
   * SI query execution fails (SIQueryException)
   * Event data is not available (DataNotAvailableException)
   * Event list is empty or contains fewer than 2 events
   * Current time is outside the Present event window
   * Event transition validation fails (end time != start time of next event)
   * Event timing calculation is incorrect
   * Object creation fails (ObjectNotCreatedException)
   * Invalid parameters provided to filters (InvalidParameterException)
   * SI query response is not received within timeout period
   * Any exception occurs during test execution
   * Resource cleanup fails
   * Invalid service exception occurs when retrieving service names

5. Event Test Configuration
============================

Event Query Parameters
----------------------

+-------------------+-------------------------+------------------------------------------------------------------+
| Parameter         | Value                   | Description                                                      |
+===================+=========================+==================================================================+
| Query Type        | QUERY_TYPE_GRID         | Grid-based SI query for multiple services                        |
+-------------------+-------------------------+------------------------------------------------------------------+
| Event Filter Type | DVB_EVENT_FILTER        | DVB-compliant event filtering                                    |
+-------------------+-------------------------+------------------------------------------------------------------+
| Service Range     | 4 Services              | Start channel to start channel + 3                               |
+-------------------+-------------------------+------------------------------------------------------------------+
| Event Window      | 60 minutes              | Duration of event data to retrieve                               |
+-------------------+-------------------------+------------------------------------------------------------------+
| Window Start Index| 0                       | Starting index for service window                                |
+-------------------+-------------------------+------------------------------------------------------------------+
| Service Count     | 5                       | Number of services to query                                      |
+-------------------+-------------------------+------------------------------------------------------------------+
| Tuning Delay      | 10 seconds              | Wait time after service tuning                                   |
+-------------------+-------------------------+------------------------------------------------------------------+
| Callback Timeout  | 30 seconds              | Wait time for asynchronous SI query response                     |
+-------------------+-------------------------+------------------------------------------------------------------+
| Suite Init Delay  | 30 seconds              | Suite initialization stabilization delay                         |
+-------------------+-------------------------+------------------------------------------------------------------+

Event Validation Logic
-----------------------

The test validates Present/Following events using the following logic:

**Timing Validation:**

1. **Present Event Window Check:**
   
   * ``current_time >= event1_start_time``
   * ``current_time <= event2_start_time``
   * This ensures current time falls within the present event

2. **Event Transition Validation:**
   
   * ``event1_end_time = event1_start_time + (event1_duration / 1000)``
   * ``event1_end_time == event2_start_time``
   * This ensures seamless transition between events

**Query Flow:**

.. code-block:: text

   Initialize → Configure Filters → Send SI Query → Process Response
        ↓              ↓                   ↓               ↓
   Setup SIManager   Event Filter    Grid Query    Extract Events
        ↓              ↓                   ↓               ↓
   Register Listener Service Filter   Handle Status  Validate Timing
        ↓              ↓                   ↓               ↓
   Tune Service   Composite Filter    Get Response   Report Result

SI Manager Operations
---------------------

+-------------------+-------------------------+------------------------------------------------------------------+
| Operation         | Purpose                 | Details                                                          |
+===================+=========================+==================================================================+
| getInstance       | Get SIManager instance  | Singleton pattern for SI management                              |
+-------------------+-------------------------+------------------------------------------------------------------+
| registerListener  | Register query listener | Enable asynchronous callback for query responses                 |
+-------------------+-------------------------+------------------------------------------------------------------+
| sendSIQuery       | Execute SI query        | Send query request and get status (OK/PENDING)                   |
+-------------------+-------------------------+------------------------------------------------------------------+
| getSIQueryResponse| Retrieve query response | Get response data using query handle                             |
+-------------------+-------------------------+------------------------------------------------------------------+
| deRegisterListener| Unregister listener     | Clean up listener registration                                   |
+-------------------+-------------------------+------------------------------------------------------------------+

Filter Configuration
--------------------

**Event Filter:**

* Type: DVBEventFilter
* Start Time: Current UTC time (EPGTime.getUTCCurrentTime())
* Duration: 3,600,000 milliseconds (60 minutes)
* Purpose: Define time window for event data retrieval

**Service Filter:**

* Type: EPGServiceListFilter
* Start Channel: Configured SD Clear service channel
* End Channel: Start channel + 3 (4 services total)
* Purpose: Define range of services to query

**Composite Service Filter:**

* Combines multiple service filters
* Enables complex service selection criteria
* Used with ServiceListFactory to get EPG service list

**SI Query Filter:**

* Type: QUERY_TYPE_GRID (Grid-based query)
* Event Filter: Configured DVB event filter
* Service List: EPG service list from composite filter
* Window: Start index 0, count 5

6. Dependencies and Requirements
=================================

Required Components
-------------------

**Core Dependencies:**

* SIManager - Service Information management
* ServiceSelector - Channel tuning functionality
* CFGDataHelper - Configuration data access
* EPGTime - Time synchronization and UTC time access
* ServiceListFactory - Service list creation and management

**Filter Components:**

* DVBEventFilter - DVB-compliant event filtering
* EPGServiceListFilter - Service list filtering
* CompositeServiceFilter - Complex filter composition
* SIQueryFilter - SI query configuration

**Data Classes:**

* Event - Event information container
* EventList - Collection of event objects
* Service - Service information container
* GridSIData - Grid SI query data container
* GridSIQueryResponse - Grid query response object

**Exception Handling:**

* IllegalArgumentException - Invalid argument errors
* ServiceNotFoundException - Service not found errors
* InvalidLocatorException - Invalid locator errors
* StreamException - Streaming errors
* InvalidParameterException - Invalid parameter errors
* ObjectNotCreatedException - Object creation failures
* DataNotAvailableException - Data availability errors
* SIQueryException - SI query execution errors
* InvalidServiceException - Invalid service errors

Configuration Requirements
---------------------------

**droid.cfg Parameters:**

* ``ActTS_SD_CLR_Service`` - SD Clear service channel number
* ``ActTS_Default_Service`` - Default service for suite initialization
* Service channel mappings
* EPG configuration parameters

**System Requirements:**

* EPG data must be available and current
* Head-End (HE) must be properly configured
* DVB SI data must be broadcast in the stream
* Services must support Present/Following EIT tables
* System time must be synchronized

7. Error Handling
=================

The test suite handles the following error scenarios:

Exception Categories
--------------------

**Tuning Exceptions:**

* **IllegalArgumentException**: Invalid channel number or tuning parameters
* **ServiceNotFoundException**: Specified service not found in service list
* **InvalidLocatorException**: Invalid service locator format
* **StreamException**: Stream setup or playback errors

**Query Exceptions:**

* **SIQueryException**: SI query execution failures
* **DataNotAvailableException**: Event data not available in stream
* **InvalidParameterException**: Invalid filter or query parameters
* **ObjectNotCreatedException**: Filter or query object creation failures

**Service Exceptions:**

* **InvalidServiceException**: Invalid service reference or corrupted service data

Error Handling Strategy
-----------------------

1. **Exception Catching**: All operations wrapped in try-catch blocks
2. **Error Logging**: All exceptions logged with detailed context
3. **Flag Setting**: ``exceptionCaught`` flag set on any exception
4. **Test Result**: Test fails if any exception occurs or validation fails
5. **Resource Cleanup**: Resources released even in error scenarios
6. **Graceful Degradation**: Test continues to next service on individual failures

Test Result Logic
-----------------

.. code-block:: text

   Test PASS Conditions:
   - testResult == true (all validations passed)
   - exceptionCaught == false (no exceptions occurred)
   
   Test FAIL Conditions:
   - testResult == false (validation failed)
   - OR exceptionCaught == true (any exception occurred)

8. Test Execution Flow
=======================

Suite Lifecycle
---------------

**Suite Initialization (EventSuite.init):**

1. Initialize ServiceSelector
2. Load CFGDataHelper for configuration
3. Get default service from configuration
4. Tune to default service
5. Wait 30 seconds for stabilization

**Test Case Execution:**

1. Test initialization (init method)
2. Test execution (execute method)
3. Result validation (validateResult method)
4. Test cleanup (unInit method)

**Suite Cleanup (EventSuite.unInit):**

1. Log cleanup activity
2. Release suite resources

Timing Considerations
---------------------

+-------------------+-------------------------+------------------------------------------------------------------+
| Phase             | Duration                | Purpose                                                          |
+===================+=========================+==================================================================+
| Suite Init Delay  | 30 seconds              | Allow default service tuning to stabilize                        |
+-------------------+-------------------------+------------------------------------------------------------------+
| Test Tuning Delay | 10 seconds              | Allow test service tuning to complete                            |
+-------------------+-------------------------+------------------------------------------------------------------+
| Callback Wait     | 30 seconds              | Wait for asynchronous SI query response                          |
+-------------------+-------------------------+------------------------------------------------------------------+

Asynchronous Operation
----------------------

The test supports both synchronous and asynchronous SI query responses:

**Synchronous Path (SIQueryStatus.OK):**

1. sendSIQuery returns OK status immediately
2. Response data available immediately
3. Call validateResult directly

**Asynchronous Path (SIQueryStatus.PENDING):**

1. sendSIQuery returns PENDING status
2. Test waits for callback (30 seconds maximum)
3. Callback invokes notifySIQueryResponseAvailable
4. validateResult called from callback
5. Response data retrieved using query handle

9. Usage Notes
==============

Test Prerequisites
------------------

* Head-End (HE) must be properly configured
* EPG data must be broadcast and available
* Services must support DVB EIT Present/Following tables
* Configuration file (droid.cfg) must contain valid service mappings
* Services specified in configuration must be accessible
* System must have network connectivity for EPG data

Expected Behavior
-----------------

* Test tunes to SD Clear service first
* Query retrieves event data for 4 consecutive services
* Each service should have at least 2 events (Present and Following)
* Event transitions should be seamless (no gaps)
* Current time should always fall within present event window
* All timing calculations should be accurate

Troubleshooting
---------------

**Common Issues:**

1. **DataNotAvailableException**: EPG data not broadcast or delayed
   
   * Solution: Verify Head-End configuration and EPG broadcast

2. **ServiceNotFoundException**: Service channel not in service list
   
   * Solution: Verify service number in droid.cfg configuration

3. **Event timing validation fails**: Clock synchronization issues
   
   * Solution: Ensure system time is synchronized with broadcast time

4. **Timeout waiting for callback**: Network or SI data issues
   
   * Solution: Check network connectivity and EPG data availability

5. **Empty event list**: Service not broadcasting EIT PF data
   
   * Solution: Verify service supports Present/Following EIT tables

Best Practices
--------------

* Ensure EPG data is fresh before running tests
* Allow sufficient time for service tuning and stabilization
* Monitor logs for exception details during failures
* Verify Head-End configuration before test execution
* Run tests during periods when EPG data is actively broadcast
* Ensure services used for testing are active and broadcasting
* Validate configuration file parameters before test execution
