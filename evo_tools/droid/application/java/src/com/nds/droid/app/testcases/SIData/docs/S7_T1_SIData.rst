.. _s7-t1-sidata-test-details:

S7_T1_SIData Test Case Details
================================

This document provides a comprehensive overview of the ``S7_T1_SIData`` test case, including its scope, test steps, and detailed descriptions.

Test Case: S7_T1_SIData
-------------------------

Test Scope
----------

.. list-table::
   :widths: 25 75
   :header-rows: 1

   * - Attribute
     - Description
   * - Test Objectives
     - * Validate Present/Following (PF) event data continuity for a single service.
       * Validate the continuity of 24-hour event data for DVB services.
       * Validate the continuity of 48-hour event data for DVB services.
       * Measure and validate the performance of retrieving PF event data for a DVB service.
   * - Service Types Covered
     - * DVB (``Service.DELIVERY_TYPE_SATELLITE``)
   * - Dependencies
     - * ``SIManager``
       * ``SIQueryListener``
       * ``ServiceSelector``
       * ``EPGServiceList``
       * ``EventList``
       * ``DVBEventFilter``
       * ``GridSIData``
       * ``EPGTime``
       * ``SIDataSuite`` (for configuration parameters)
   * - Assumptions
     - * The system has access to DVB services with at least 48 hours of continuous event data.
       * The ``SIDataSuite`` has been initialized and provides necessary parameters like ``dvbService`` and ``max_PF_RETRIVAL_TIME``.
       * The underlying SI (Service Information) system is functional.
   * - Pass/Fail Criteria
     - * **Pass:** All four sub-test cases complete successfully without exceptions. PF, 24-hour, and 48-hour event data are continuous. The PF retrieval time is within the acceptable limit defined in ``SIDataSuite.max_PF_RETRIVAL_TIME``.
       * **Fail:** Any test case fails, an exception is caught, event data is found to be discontinuous, or the PF retrieval time exceeds the limit.

Test Steps and Descriptions
---------------------------

.. list-table::
   :widths: 23 77
   :header-rows: 1

   * - Test Step
     - Description
   * - Initialization
     - 1. Initialize the ``SIManager``, ``ServiceSelector``, and other necessary components.
       2. Register the ``SIQueryListener`` to handle asynchronous responses.
       3. Tune to a predefined DVB service specified by ``SIDataSuite.dvbService``.
   * - Test Case 1: PF Validation
     - 1. Configure an ``EventFilter`` to retrieve 2 Present/Following (PF) events.
       2. Send an SI query for the currently tuned service.
       3. In the callback, validate that the end time of the first event matches the start time of the second event, ensuring data continuity.
   * - Test Case 2: 24-Hour Event Validation
     - 1. Find a DVB service from the EPG service list.
       2. Configure an ``EventFilter`` for a 24-hour duration.
       3. Send an SI query for the found DVB service.
       4. In the callback, iterate through the entire returned ``EventList`` and verify that there are no time gaps between consecutive events.
   * - Test Case 3: 48-Hour Event Validation
     - 1. Use the same DVB service identified in Test Case 2.
       2. Re-configure the ``EventFilter`` for a 48-hour duration.
       3. Send a new SI query.
       4. In the callback, perform the same continuity check as in Test Case 2 for the 48-hour event list.
   * - Test Case 4: PF Time Measurement
     - 1. Find a DVB service from the service list.
       2. Record the system time (``pfStartTime``).
       3. Send an SI query configured to retrieve 2 PF events.
       4. In the callback, record the system time again (``pfEndTime``).
       5. Calculate the duration ``timeTakenToRetrievePF``.
       6. Validate both the event data continuity and that the duration is less than ``SIDataSuite.max_PF_RETRIVAL_TIME``.
   * - Uninitialization
     - 1. Deregister the ``SIQueryListener``.
       2. Perform a final validation of the results from all four test cases.
       3. Set the overall test result to ``PASS`` or ``FAIL`` based on the combined outcome.
       4. Clean up all objects by setting them to ``null`` and triggering garbage collection.