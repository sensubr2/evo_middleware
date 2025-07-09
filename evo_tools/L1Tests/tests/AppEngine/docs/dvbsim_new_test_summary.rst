===================================
DvbSim New Test Cases Documentation
===================================

This document provides detailed documentation for the test cases implemented in ``dvbsim_newTest.cpp``. It includes descriptions of the test scenarios, use cases, and the expected results for each test case. This documentation is based on the existing test cases and the provided context.

Component Under Test
--------------------

*   **Component:** DVB SI Management (dvbsim_new)
*   **Source File:** ``dvbsim_new.c``
*   **Test File:** ``dvbsim_newTest.cpp``

Test Suite Overview
-------------------

The test suite for ``dvbsim_new`` focuses on verifying the correct operation of the ``DVBSIM_Handler`` function, specifically when it receives an ``AP_EV_SDBM_BAT_UPDATE_AVAILABLE`` event. This includes:

*   **BAT Update Processing:** Testing the ability to correctly process BAT (Bouquet Association Table) updates, including scenarios where the BAT data has changed and where it has not.
*   **Error Handling:** Ensuring that the system gracefully handles various error scenarios, such as receiving a NULL payload or an invalid event ID.
*   **Broadcaster List Update:** Verifying that a broadcaster list update is triggered only when the BAT data has actually changed.
*   **Interaction with other components:** Mocking and verifying calls to other modules like ``PROFILE``, ``SERVICEQUERY``, ``ONSIM``, and ``COMMERCIAL_ICON`` to ensure correct integration.

Test Case Details
-----------------

The following table provides a detailed breakdown of the test cases, their objectives, scenarios covered, and expected outcomes.

.. list-table::
   :widths: 5 40 35 20
   :header-rows: 1

   * - Sr.No.
     - Test Case/Test Suite Name
     - Scenarios covered
     - Expected Result
   * - 1
     - ``negative_DVBSIM_Handler_BATUpdateAvailable_NullPayload_ReturnsStatusContinue``
     - Call ``DVBSIM_Handler`` with ``AP_EV_SDBM_BAT_UPDATE_AVAILABLE`` event and a NULL payload.
     - Function returns ``STATUS_CONTINUE``. No BAT processing occurs.
   * - 2
     - ``positive_DVBSIM_Handler_BATUpdateAvailable_BATUnchanged_ReturnsStatusContinue``
     - Call ``DVBSIM_Handler`` with ``AP_EV_SDBM_BAT_UPDATE_AVAILABLE`` event and a valid payload where ``is_bat_changed`` is FALSE.
     - Function returns ``STATUS_CONTINUE``. BAT table load status is updated, but no service list update notifications are sent.
   * - 3
     - ``positive_DVBSIM_Handler_BATUpdateAvailable_BATChanged_ReturnsStatusContinue``
     - Call ``DVBSIM_Handler`` with ``AP_EV_SDBM_BAT_UPDATE_AVAILABLE`` event and a valid payload where ``is_bat_changed`` is TRUE. This should trigger a full BAT processing flow.
     - Function returns ``STATUS_CONTINUE``. BAT table load status is updated, and service list update notifications are sent. ``PROFILE_InitialiseUserInfo``, ``SERVICEQUERY_CreateSortedServiceDatebase``, and ``COMMERCIAL_ICON_ProcessNewBAT`` are called.
   * - 4
     - ``negative_DVBSIM_Handler_InvalidEvent_ReturnsStatusContinue``
     - Call ``DVBSIM_Handler`` with an invalid event ID.
     - Function returns ``STATUS_CONTINUE``. No BAT processing occurs.