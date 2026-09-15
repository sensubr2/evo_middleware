Channel Segmentation Main Interface Unit Test Cases Documentation
================================================================

This document provides detailed documentation for the unit test cases implemented in ``channelsegmentationTest.cpp``. It includes descriptions of the test scenarios, use cases, and the expected results for each test case.

Component Under Test
--------------------

*   **Component:** Channel Segmentation Main Interface
*   **Source File:** ``channelsegmentation.c``
*   **Test File:** ``channelsegmentationTest.cpp``

Test Suite Overview
-------------------

The test suite for `channelsegmentation` targets the public interfaces of the channel segmentation main module. These interfaces orchestrate the channel segmentation feature at boot and during live viewing, exposing switched service resolution, diagnostics, listener registration and event handlers used by the rest of the application engine. The tests aim to ensure the robustness and correctness of these interfaces by covering:

The current checked-in suite comprises 16 test cases in total. While the
original PR summary called out an initial subset of requirement-driven additions,
the final scope documented below reflects the subsequent review-driven coverage
that also landed on this branch.

*   **Diagnostics Retrieval (`ENGAPICSGetDiagnosticsInfo`):**
    *   NULL output pointer validation.
    *   Aggregation of the campaign file, profile file and applicable-profile
        reports for a valid output pointer.
*   **Switched Service Info Retrieval (`ENGAPICSGetSwitchedServiceInfo`):**
    *   NULL parameter validation.
    *   Early termination when the smart card is removed.
    *   Non-success result when no valid switched service can be resolved for a
        card-ready request (tune to original service error handling).
    *   Positive resolution when an active matching campaign resolves to a valid
        switched service locator.
*   **Switched Service Data Handling (`ENGAPICSSetSwitchedServiceData`):**
    *   NULL input handling that avoids starting the tune-back timer.
    *   Arming of the tune-back timer for a valid future slot end time and its
        cancellation on a subsequent stream event.
*   **Tune-back Listener Registration (`ENGAPICSRegisterTunebackStatusListener`):**
    *   Registration of a valid listener, verified by firing the tune-back
        callback and confirming the registered listener is invoked; and repeated
        registration, confirming the latest listener replaces the previous one.
*   **Live Tune Handling (`CS_HandleStartLive`):**
    *   Triggering of the channel segmentation data acquisition.
*   **Card Status Handling (`CS_HandleCardStaus`):**
    *   Forwarding of a card-removed notification to the profile module.
*   **Stream Event Handling (`CS_HandleStreamEvent`):**
    *   No timer clearing when the tune-back timer is not running.

Test Case Details
-----------------

The following table provides a detailed breakdown of the test cases, their objectives, scenarios covered, and expected outcomes.

.. list-table::
   :widths: 5 50 55 40
   :header-rows: 1

   * - Sr.No.
     - Test Case/Test Suite Name
     - Scenarios covered
     - Expected Result
   * - 1
     - ``ENGAPICSGetDiagnosticsInfo_NullDiagnostics_TestNegative``
     - The diagnostics output pointer is NULL.
     - Function returns `NOT_OK` without further processing.
   * - 2
     - ``ENGAPICSGetSwitchedServiceInfo_NullServLocTestNegative``
     - The service locator pointer is NULL; the switched service info pointer is valid.
     - Function returns `ERROR` without querying the card status.
   * - 3
     - ``ENGAPICSGetSwitchedServiceInfo_NullSwitchedServInfoTestNegative``
     - The service locator pointer is valid; the switched service info pointer is NULL.
     - Function returns `ERROR` without dereferencing the NULL pointer.
   * - 4
     - ``ENGAPICSGetSwitchedServiceInfo_CardRemoved_TestNegative``
     - Valid locator supplied, but the smart card is reported as removed.
     - Function returns `ERROR` without retrieving applicable profiles.
   * - 5
     - ``ENGAPICSSetSwitchedServiceData_NullInfo_TestNegative``
     - A NULL switched service info pointer is supplied.
     - Function returns without starting the tune-back timer (`ENGAPIAppBaseGetCurrentUTCTimeAsLong` not called).
   * - 6
     - ``ENGAPICSRegisterTunebackStatusListener_ValidListener_TestPositive``
     - A single tune-back status listener is registered; a live tune-back slot is armed, the captured tune-back timer callback (`TuneBackTimeoutProc`) is fired with application type ``A_EPG``, and the module listener is restored to NULL afterwards.
     - The registered listener's callback actually runs (verified via a spy flag), proving registration wires the listener into the notification path rather than merely "not crashing".
   * - 7
     - ``CS_HandleStartLive_TriggersAcquisition_TestPositive``
     - A first live tune notification is handled, driving the real channel segmentation acquisition.
     - Both `CLIENT_GetCSProfileMHCAppInfo` and `CLIENT_GetCSCampaignMHCAppInfo` are invoked exactly once (deterministic MHC-info-unavailable path).
   * - 8
     - ``CS_HandleStreamEvent_TimerNotRunning_TestPositive``
     - A stream event is handled while no tune-back timer is active.
     - Function returns without clearing any timer (`TIMEUTIL_ClearTimer` not called).
   * - 9
     - ``ENGAPICSGetDiagnosticsInfo_ValidPointer_TestPositive``
     - A valid diagnostics structure is supplied; the campaign file, profile file and applicable-profile reports are aggregated via ``status |= …`` (Segmentation Diagnostics requirement). The campaign sub-report is forced to its "NA" fallback (no cached data/FFS file), while the profile module is seeded with a distinctive profile_version and a three-entry applicable-profile list so the profile and applicable-profile sub-reports are individually observable.
     - Function returns `OK`; the campaign filename is "NA", the profile_version and profile_file_name match the seeded values, and num_profile/applicable_profiles match the seeded three-entry list — so dropping any one of the three aggregated sub-calls would fail the test. Also documents the current design: because all three sub-getters return `OK` for non-NULL outputs (`GetUserProfiles` unconditionally returns `OK`), a partial sub-report failure cannot propagate to the aggregate status — flagged as a design gap.
   * - 10
     - ``ENGAPICSGetSwitchedServiceInfo_NoSwitchedServiceResolved_TestNegative``
     - The smart card is ready but no valid switched service can be resolved for the requested service.
     - Function returns a non-success status (tune to original service); the card status is queried exactly once.
   * - 11
     - ``CS_HandleCardStaus_CardRemoved_TestPositive``
     - A card-removed status is forwarded to the profile module.
     - ``CSPROFILE_HandleCardStatus`` is invoked exactly once with ``CA_CARD_REMOVED``.
   * - 12
     - ``ENGAPICSSetSwitchedServiceData_ValidInfoStartsTimer_TestPositive``
     - Valid switched service info with a future slot end time is supplied, then a stream event is handled.
     - The tune-back timer is armed once (`TIMEUTIL_SetTimer`) and subsequently cleared once (`TIMEUTIL_ClearTimer`) on the stream event.
   * - 13
     - ``ENGAPICSRegisterTunebackStatusListener_MultipleRegistrations_TestPositive``
     - Two tune-back status listeners are registered in sequence with different function pointers; a slot is armed and the captured tune-back timer callback (`TuneBackTimeoutProc`) is fired with application type ``A_EPG``.
     - Only the final listener's callback runs (verified via spy flags); the first listener is not invoked, proving the latest registration replaces the previous one.
   * - 14
     - ``CS_HandleStreamEvent_IdempotentClearTimer_TestPositive``
     - A live tune-back timer is armed, then ``CS_HandleStreamEvent`` is called twice to verify idempotent timer clearing.
     - The tune-back timer is cleared exactly once (`TIMEUTIL_ClearTimer` called once across both invocations); the second call is a safe no-op with no double-clear or crash.
   * - 15
     - ``ENGAPICSGetSwitchedServiceInfo_BothPointersNull_TestNegative``
     - Both the service locator and switched service info output pointers are NULL.
     - Function returns `ERROR` during parameter validation without querying card status or dereferencing pointers.
   * - 16
     - ``ENGAPICSGetSwitchedServiceInfo_ActiveSwitchedServiceResolved_TestPositive``
     - The smart card is ready and an active, matching switched service campaign is cached for the requested service; ``SDBM_API_GetLocatorByDVBServiceId`` resolves the switched service locator successfully.
     - Function returns `OK`; the resolved switched service locator and switched service info (including the slot end time) are populated correctly.

**Total Test Cases: 16**
