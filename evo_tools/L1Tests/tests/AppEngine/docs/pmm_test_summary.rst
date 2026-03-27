PMM Test Cases Documentation
============================

This document provides detailed documentation for the test cases implemented
in ``pmmTest.cpp``. It covers CE schedule reboot handler registration and
reboot control scenarios.

Component Under Test
--------------------

*   **Component:** Power Management Module (PMM)
*   **Source File:** ``pmm.c``
*   **Test File:** ``pmmTest.cpp``

Test Suite Overview
-------------------

The test suite for ``pmm.c`` focuses on verifying the CE schedule reboot
functionality exposed by two public functions:

*   **ENGAPIPMMRegisterCEScheduleRebootHandler:** Registers a callback invoked
    when CE schedule reboot state changes.
*   **ENGAPIPMMControlCEScheduleReboot:** Controls the CE schedule reboot
    by either rebooting immediately, postponing to the next window, or
    returning an error for invalid actions.

Test Case Details
-----------------

.. list-table::
   :widths: 5 40 35 20
   :header-rows: 1

   * - Sr.No.
     - Test Case/Test Suite Name
     - Scenarios covered
     - Expected Result
   * - 1
     - ``positive_RegisterCEScheduleRebootHandler_ValidHandler``
     - Register a valid non-NULL CE schedule reboot handler function.
       Verifies that the handler pointer is accepted and stored without error.
     - Function returns void; no error or crash occurs.
   * - 2
     - ``positive_RegisterCEScheduleRebootHandler_NullHandler``
     - Register a NULL CE schedule reboot handler to disable notifications.
       Verifies that NULL is accepted and stored without error.
     - Function returns void; no error or crash occurs.
   * - 3
     - ``positive_ControlCEScheduleReboot_RebootNow_GetChannelSuccess``
     - Call with CE_SCHEDULE_REBOOT_NOW when STORAGE_API_GetLastTunedChannel
       returns OK. Verifies that STORAGE_API_PutLastTunedChannel is called to
       persist the channel and APIResetSTB is invoked to reboot the STB.
     - Returns OK; STORAGE_API_PutLastTunedChannel and APIResetSTB called once.
   * - 4
     - ``positive_ControlCEScheduleReboot_RebootNow_GetChannelFails``
     - Call with CE_SCHEDULE_REBOOT_NOW when STORAGE_API_GetLastTunedChannel
       returns ERROR. Verifies that STORAGE_API_PutLastTunedChannel is skipped
       but APIResetSTB is still called to proceed with the reboot.
     - Returns OK; STORAGE_API_PutLastTunedChannel not called; APIResetSTB
       called once.
   * - 5
     - ``positive_ControlCEScheduleReboot_PostponeReboot``
     - Call with CE_SCHEDULE_REBOOT_POSTPONE when both timer IDs are at
       INVALID_TIMER_ID (default initial state). Verifies that
       TIMERUTIL_StartTimer is invoked to schedule the next reboot window.
     - Returns OK; TIMERUTIL_StartTimer called once.
   * - 6
     - ``negative_ControlCEScheduleReboot_InvalidAction``
     - Call with CE_SCHEDULE_REBOOT_INVALID (invalid action value). Verifies
       that no storage, timer, or reboot functions are invoked and the function
       returns ERROR to signal the invalid request.
     - Returns ERROR; no storage, timer, or APIResetSTB calls made.
