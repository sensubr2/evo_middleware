.. _liveview_test_details:

LiveView Test Case Details
==========================

This document provides a comprehensive overview of the ``LiveView`` test case, including its scope, test steps, and detailed descriptions.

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
       *   Verify successful tuning to an FM Radio service.
       *   Verify successful tuning to multiple Digital TV services.
       *   Verify successful tuning to multiple HD Digital TV services.
       *   Verify successful tuning to a service using the "All Mask" filter.
       *   Verify that the stream starts correctly after each tuning operation.
       *   Verify that the test case can handle exceptions during tuning.
   * - Service Types Covered
     - *   SD Digital TV (``DVBService.SVC_TYPE_AVC_SD_DIGITAL_TV``)
       *   HD Digital TV (``DVBService.SVC_TYPE_AVC_HD_DIGITAL_TV``)
       *   Digital Radio (``DVBService.SVC_TYPE_DIGITAL_RADIO``)
       *   FM Radio (``DVBService.SVC_TYPE_FM_RADIO``)
       *   All Mask (``DVBServiceFilter.SVC_TYPE_ALL_MASK``)
   * - Dependencies
     - *   ``StreamManager``
       *   ``StreamStateListener`` (``Listener``)
       *   ``ServiceSelector``
       *   ``DVBService``
       *   ``DVBServiceFilter``
       *   ``Stream``
   * - Assumptions
     - *   System access to specified service types.
       *   System capability to tune to different service types.
       *   System capability to start a stream.
   * - Pass/Fail Criteria
     - *   **Pass:** All tuning operations are successful, and the stream starts correctly after each tuning operation. The test result is set to pass when the ``tuneCount`` is equal to ``finaltuneCount`` (8).
       *   **Fail:** Any tuning operation fails, or the stream does not start correctly after any tuning operation.

Test Steps and Descriptions
---------------------------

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
   * - Tune to SD Digital TV
     - Tune to an SD (Standard Definition) Digital TV service using the ``tunetoService`` method with the ``DVBServiceFilter.SVC_TYPE_AVC_SD_DIGITAL_TV_MASK`` filter.
   * - Stream State Change Handling
     - The ``Listener``'s ``streamStateChanged`` method is invoked when the stream state changes.
       *   If the new state is ``STREAM_STARTED`` and the stream type is ``LIVE``, increment the ``tuneCount``.
       *   Retrieve the current ``Stream`` and ``DVBService`` information.
       *   Check the current service type and proceed with the next tuning step based on the service type.
   * - Tune to Digital Radio
     - If the current service type is SD Digital TV, tune to a Digital Radio service using the ``tunetoService`` method with the ``DVBServiceFilter.SVC_TYPE_DIGITAL_RADIO_MASK`` filter.
   * - Tune to FM Radio
     - If the current service type is Digital Radio, tune to an FM Radio service using the ``tunetoService`` method with the ``DVBServiceFilter.SVC_TYPE_FM_RADIO_MASK`` filter.
   * - Tune to First Digital TV
     - If the current service type is FM Radio and ``digitialTvIndex`` is 0, tune to the first Digital TV service using the ``tunetoService`` method with the ``DVBServiceFilter.SVC_TYPE_DIGITAL_TV_MASK`` filter. Increment ``digitialTvIndex``.
   * - Tune to Second Digital TV
     - If the current service type is Digital TV and ``digitialTvIndex`` is 1, tune to the second Digital TV service using the ``tunetoService`` method with the ``DVBServiceFilter.SVC_TYPE_DIGITAL_TV_MASK`` filter. Increment ``digitialTvIndex``.
   * - Tune to First HD Digital TV
     - If the current service type is Digital TV and ``hdDigitialTvIndex`` is 0, tune to the first HD Digital TV service using the ``tunetoService`` method with the ``DVBServiceFilter.SVC_TYPE_AVC_HD_DIGITAL_TV_MASK`` filter. Increment ``hdDigitialTvIndex``.
   * - Tune to Second HD Digital TV
     - If the current service type is HD Digital TV and ``hdDigitialTvIndex`` is 1, tune to the second HD Digital TV service using the ``tunetoService`` method with the ``DVBServiceFilter.SVC_TYPE_AVC_HD_DIGITAL_TV_MASK`` filter. Increment ``hdDigitialTvIndex``.
   * - Tune to All Mask Service
     - If the current service type is HD Digital TV, tune to a service using the "All Mask" filter using the ``tunetoService`` method with the ``DVBServiceFilter.SVC_TYPE_ALL_MASK`` filter.
   * - Check Final Tune Count
     - If ``tuneCount`` equals ``finaltuneCount`` (8), set the test result to ``PASS``.
   * - Handle Stream Exceptions
     - If a ``StreamException`` occurs during any tuning operation, log the exception and set the test result to ``FAIL``.
   * - Handle Tuning Failures
     - If any tuning operation fails (``tunetoService`` returns false), set the test result to ``FAIL``.
   * - Uninitialization
     - 1. Deregister the ``Listener`` from the ``StreamManager``.
       2. Stop the stream if it is not null.
       3. Set ``serviceSelector``, ``listener``, and ``streamManager`` to null.