.. _liveview_test_details:

LiveView Test Case Details
==========================

This document provides a comprehensive overview of the ``LiveView`` test case (implemented in ``S1_T1_LiveView.java``), including its scope, test steps, and detailed descriptions.

Test Case: LiveView
-------------------

Test Scope
----------

.. list-table::
   :widths: 25 75
   :header-rows: 1

   * - Attribute
     - Description
   * - Test Objectives
     - *   Verify successful tuning to an SD (Standard Definition) Digital TV service.
       *   Verify successful tuning to a Digital Radio service.
       *   Verify successful tuning to multiple Digital TV services (first and second service).
       *   Verify successful tuning to multiple HD Digital TV services (first and second service).
       *   Verify successful tuning to an FM Radio service.
       *   Verify successful tuning to a service using the "All Mask" filter.
       *   Verify that the stream starts correctly after each tuning operation.
       *   Verify that received service types match expected service types for each mask.
       *   Verify that the test case can handle exceptions during tuning.
   * - Service Types Covered
     - *   SD Digital TV (``DVBService.SVC_TYPE_AVC_SD_DIGITAL_TV``)
       *   Digital Radio (``DVBService.SVC_TYPE_DIGITAL_RADIO``)
       *   Digital TV (``DVBService.SVC_TYPE_DIGITAL_TV``) - Two services
       *   HD Digital TV (``DVBService.SVC_TYPE_AVC_HD_DIGITAL_TV``) - Two services
       *   FM Radio (``DVBService.SVC_TYPE_FM_RADIO``)
       *   All Mask (``DVBServiceFilter.SVC_TYPE_ALL_MASK``) - Service type unknown
   * - Dependencies
     - *   ``StreamManager``
       *   ``StreamStateListener`` (``Listener``)
       *   ``ServiceSelector``
       *   ``DVBService``
       *   ``DVBServiceFilter``
       *   ``Stream``
       *   ``ServiceList``
   * - Assumptions
     - *   System access to specified service types.
       *   System capability to tune to different service types.
       *   System capability to start a stream.
   * - Pass/Fail Criteria
     - *   **Pass:** All tuning operations are successful, and the stream starts correctly after each tuning operation. The test result is set to pass when the ``tuneCount`` is equal to ``finaltuneCount`` (8). Additionally, received service types should match expected service types for validation.
       *   **Fail:** Any tuning operation fails, or the stream does not start correctly after any tuning operation. The test also fails if service type validation shows mismatches (logged as warnings but may indicate issues).

Test Steps and Descriptions
---------------------------

Implementation Details
~~~~~~~~~~~~~~~~~~~~~~

The test case uses a systematic array-based approach for service tuning:

.. list-table::
   :widths: 25 25 25 25
   :header-rows: 1

   * - Index
     - Service Mask
     - Service Index
     - Expected Service Type
   * - 0
     - ``SVC_TYPE_AVC_SD_DIGITAL_TV_MASK``
     - 0
     - ``SVC_TYPE_AVC_SD_DIGITAL_TV``
   * - 1
     - ``SVC_TYPE_DIGITAL_RADIO_MASK``
     - 0
     - ``SVC_TYPE_DIGITAL_RADIO``
   * - 2
     - ``SVC_TYPE_DIGITAL_TV_MASK``
     - 0
     - ``SVC_TYPE_DIGITAL_TV``
   * - 3
     - ``SVC_TYPE_DIGITAL_TV_MASK``
     - 1
     - ``SVC_TYPE_DIGITAL_TV``
   * - 4
     - ``SVC_TYPE_AVC_HD_DIGITAL_TV_MASK``
     - 0
     - ``SVC_TYPE_AVC_HD_DIGITAL_TV``
   * - 5
     - ``SVC_TYPE_AVC_HD_DIGITAL_TV_MASK``
     - 1
     - ``SVC_TYPE_AVC_HD_DIGITAL_TV``
   * - 6
     - ``SVC_TYPE_FM_RADIO_MASK``
     - 0
     - ``SVC_TYPE_FM_RADIO``
   * - 7
     - ``SVC_TYPE_ALL_MASK``
     - 0
     - ``SERVICE_TYPE_UNKNOWN``

Test Execution Flow
~~~~~~~~~~~~~~~~~~~

.. list-table::
   :widths: 30 100
   :header-rows: 1

   * - Test Step
     - Description
   * - Initialization
     - 1. Initialize the ``StreamManager`` instance.
       2. Create a ``Listener`` instance to monitor stream state changes.
       3. Create a ``ServiceSelector`` instance to manage service selection.
       4. Register the ``Listener`` with the ``StreamManager`` to receive stream state change events.
       5. Initialize arrays for service masks, service indices, expected service types, and service mask names.
   * - Service Array Configuration
     - The test uses predefined arrays to systematically tune through different service types:
       *   ``serviceMasks[]``: Contains the service filter masks in order of execution
       *   ``serviceIndices[]``: Specifies which service index to use for each mask
       *   ``expectedServiceTypes[]``: Expected service types for validation
       *   ``serviceMaskNames[]``: Human-readable names for logging
   * - Execute Initial Tuning
     - Start with the first service mask in the array (``currentMaskIndex = 0``).
       Tune to SD Digital TV service using ``DVBServiceFilter.SVC_TYPE_AVC_SD_DIGITAL_TV_MASK`` filter with service index 0.
   * - Stream State Change Handling
     - The ``Listener``'s ``streamStateChanged`` method is invoked when the stream state changes.
       *   If the new state is ``STREAM_STARTED`` and the stream type is ``LIVE``, increment the ``tuneCount``.
       *   Retrieve the current ``Stream`` and ``DVBService`` information.
       *   Validate that the received service type matches the expected service type from ``expectedServiceTypes[]`` array.
       *   Log service information including channel number, current mask index, and service types.
   * - Sequential Service Tuning
     - After each successful tune, increment ``currentMaskIndex`` and proceed to the next service in the sequence:
       1. **Digital Radio** (mask index 1): ``DVBServiceFilter.SVC_TYPE_DIGITAL_RADIO_MASK``, service index 0
       2. **First Digital TV** (mask index 2): ``DVBServiceFilter.SVC_TYPE_DIGITAL_TV_MASK``, service index 0
       3. **Second Digital TV** (mask index 3): ``DVBServiceFilter.SVC_TYPE_DIGITAL_TV_MASK``, service index 1
       4. **First HD Digital TV** (mask index 4): ``DVBServiceFilter.SVC_TYPE_AVC_HD_DIGITAL_TV_MASK``, service index 0
       5. **Second HD Digital TV** (mask index 5): ``DVBServiceFilter.SVC_TYPE_AVC_HD_DIGITAL_TV_MASK``, service index 1
       6. **FM Radio** (mask index 6): ``DVBServiceFilter.SVC_TYPE_FM_RADIO_MASK``, service index 0
       7. **All Mask Service** (mask index 7): ``DVBServiceFilter.SVC_TYPE_ALL_MASK``, service index 0
   * - Service Type Validation
     - For each tuned service, compare the received service type with the expected service type:
       *   Log success when types match
       *   Log warnings when types don't match (may indicate configuration issues)
       *   Continue execution regardless of validation results
   * - Check Final Tune Count
     - If ``tuneCount`` equals ``finaltuneCount`` (8), set the test result to ``PASS``.
       The test also passes when all service masks have been processed successfully.
   * - Handle Stream Exceptions
     - If a ``StreamException`` occurs during any tuning operation, log the exception and set the test result to ``FAIL``.
   * - Handle Tuning Failures
     - If any tuning operation fails (``tunetoService`` returns false), set the test result to ``FAIL``.
   * - Uninitialization
     - 1. Deregister the ``Listener`` from the ``StreamManager``.
       2. Stop the stream if it is not null.
       3. Set ``serviceSelector``, ``listener``, and ``streamManager`` to null.