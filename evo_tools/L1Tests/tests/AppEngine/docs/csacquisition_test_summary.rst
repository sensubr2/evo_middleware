Channel Segmentation Acquisition Unit Test Cases Documentation
=============================================================

This document provides detailed documentation for the unit test cases implemented in ``csacquisitionTest.cpp``. It includes descriptions of the test scenarios, use cases, and the expected results for each test case.

Component Under Test
--------------------

*   **Component:** Channel Segmentation Acquisition
*   **Source File:** ``csacquisition.c``
*   **Test File:** ``csacquisitionTest.cpp``

Test Suite Overview
-------------------

The test suite for `csacquisition` targets the only public interface of the channel segmentation acquisition module, `CSACQUISITION_AcquisitionStart`. This interface orchestrates the acquisition of the channel segmentation profile and campaign data over the MHC (Media Highway Client) transport.

`CSACQUISITION_AcquisitionStart` first retrieves the per-client MHC application information (`CLIENT_GetCSProfileMHCAppInfo` for the profile client and `CLIENT_GetCSCampaignMHCAppInfo` for the campaign client) and only proceeds to configure (`MHCCLIENT_SetMHCAppInfo`) and create (`MHCCLIENT_CreateClient`) the MHC client when that information is available. All of these `MHCCLIENT_*` / `CLIENT_GetCS*MHCAppInfo` dependencies are redirected to gmock wrappers, so the suite can drive both the deterministic MHC-info-unavailable path and every downstream setup/create failure and success path deterministically, without perturbing other suites in the shared test executable. `CSACQUISITION_AcquisitionStart` returns `void`, so each case is validated through the observed dependency call sequence rather than a return value.

The current checked-in suite comprises 17 test cases in total.

The tests focus on:

*   **Acquisition Orchestration (`CSACQUISITION_AcquisitionStart`):**
  *   Handling of the MHC application information being unavailable for both clients, and the profile-then-campaign ordering of the acquisition attempts.
  *   `MHCCLIENT_SetMHCAppInfo` and `MHCCLIENT_CreateClient` failure paths for both the profile and campaign clients.
  *   Successful establishment of one client while the other's info retrieval fails, and the full happy-path where both clients are created.
*   Listener registration through `AquisitionStartProfile` and `AquisitionStartCompaign`, with callback-driven validation of `AcquireCSProfile` via both `AP_EV_MHC_CLIENT_SESSION_AC_ACQUIRED` and `AP_EV_MHC_CLIENT_SESSION_VERSION_CHANGED`, and `AcquireCSCampaign` via both `AP_EV_MHC_CLIENT_SESSION_AC_ACQUIRED` and `AP_EV_MHC_CLIENT_SESSION_VERSION_CHANGED`.
*   Negative callback paths where the listener is captured successfully but `MHCCLIENT_GetModuleInfo` fails, preventing `MHCCLIENT_AcquireModule` from being called.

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
     - ``CSACQUISITION_AcquisitionStart_ClientInfoUnavailable_TestNegative``
     - The MHC application information cannot be retrieved for either the profile or campaign client.
     - Both `CLIENT_GetCSProfileMHCAppInfo` and `CLIENT_GetCSCampaignMHCAppInfo` are invoked exactly once and the function returns without reaching the MHC client creation path (`MHCCLIENT_SetMHCAppInfo` and `MHCCLIENT_CreateClient` are asserted not called via `Times(0)`).
   * - 2
     - ``CSACQUISITION_AcquisitionStart_AttemptsProfileThenCampaign_TestPositive``
     - Orchestration ordering of the profile and campaign acquisition attempts (both info retrievals stubbed to fail).
     - The profile client information is requested before the campaign client information, each exactly once; the downstream `MHCCLIENT_SetMHCAppInfo` and `MHCCLIENT_CreateClient` calls are asserted not called via `Times(0)`.
   * - 3
     - ``CSACQUISITION_AcquisitionStart_SetProfileMHCAppInfoFails_TestNegative``
     - When CLIENT_GetCSProfileMHCAppInfo returns OK but MHCCLIENT_SetMHCAppInfo fails for the profile client.
     - MHCCLIENT_SetMHCAppInfo is called exactly once for the profile client with the retrieved app info. MHCCLIENT_CreateClient is not called for the profile. Campaign processing continues independently.
   * - 4
     - ``CSACQUISITION_AcquisitionStart_CreateProfileClientFails_TestNegative``
     - When MHCCLIENT_SetMHCAppInfo succeeds but MHCCLIENT_CreateClient fails for the profile client.
     - MHCCLIENT_CreateClient is called exactly once for the profile client with APPENG_MHC_CLIENT_CS_PROFILE. Because CSACQUISITION_AcquisitionStart returns void, the create failure is not observable to the caller; the test asserts only the dependency call sequence up to and including the failing CreateClient.
   * - 5
     - ``CSACQUISITION_AcquisitionStart_SetCampaignMHCAppInfoFails_TestNegative``
     - When CLIENT_GetCSCampaignMHCAppInfo returns OK but MHCCLIENT_SetMHCAppInfo fails for the campaign client.
     - MHCCLIENT_SetMHCAppInfo is called exactly once for the campaign client with the retrieved app info. MHCCLIENT_CreateClient is not called for the campaign.
   * - 6
     - ``CSACQUISITION_AcquisitionStart_CreateCampaignClientFails_TestNegative``
     - When MHCCLIENT_SetMHCAppInfo succeeds but MHCCLIENT_CreateClient fails for the campaign client.
     - MHCCLIENT_CreateClient is called exactly once for the campaign client with APPENG_MHC_CLIENT_CS_CAMPAIGN. Because CSACQUISITION_AcquisitionStart returns void, the create failure is not observable to the caller; the test asserts only the dependency call sequence up to and including the failing CreateClient.
   * - 7
     - ``CSACQUISITION_AcquisitionStart_ProfileSuccessfulCampaignInfoFails_TestPositive``
     - The profile client is successfully created, but the campaign client information cannot be retrieved.
     - The profile client is established (SetMHCAppInfo and CreateClient invoked once each for the profile). CLIENT_GetCSCampaignMHCAppInfo fails, so the campaign SetMHCAppInfo/CreateClient are asserted not called (`Times(0)`). CSACQUISITION_AcquisitionStart returns void, so success is verified via the profile-only dependency call sequence rather than a return value.
   * - 8
     - ``CSACQUISITION_AcquisitionStart_ProfileInfoFailsCampaignSuccessful_TestPositive``
     - The profile client information cannot be retrieved, but the campaign client is successfully created.
     - The campaign client is established (SetMHCAppInfo and CreateClient invoked once each for the campaign). CLIENT_GetCSProfileMHCAppInfo fails, so the profile SetMHCAppInfo is asserted not called (`Times(0)`). CSACQUISITION_AcquisitionStart returns void, so success is verified via the campaign-only dependency call sequence rather than a return value.
   * - 9
     - ``CSACQUISITION_AcquisitionStart_BothClientsSuccessful_TestPositive``
     - Both the profile and campaign client information is retrieved and both MHC clients are successfully created.
     - Both clients are created in order (profile first, then campaign), with SetMHCAppInfo and CreateClient invoked exactly once per client. CSACQUISITION_AcquisitionStart returns void, so full acquisition is verified via the complete profile-then-campaign dependency call sequence rather than a return value.
   * - 10
     - ``CSACQUISITION_AcquisitionStart_ProfileListenerSessionAcquiredTriggersAcquire_TestPositive``
     - The profile listener stored during `AquisitionStartProfile` is captured from `MHCCLIENT_SetMHCAppInfo` and invoked with `AP_EV_MHC_CLIENT_SESSION_AC_ACQUIRED` and a successful profile session payload.
     - The callback reaches `CSHandleAcquisitionInit`, drives `AcquireCSProfile`, calls `MHCCLIENT_GetModuleInfo` once for the profile client, and then calls `MHCCLIENT_AcquireModule` once.
   * - 11
     - ``CSACQUISITION_AcquisitionStart_ProfileListenerSessionAcquiredModuleInfoFails_TestNegative``
     - The captured profile listener is invoked with `AP_EV_MHC_CLIENT_SESSION_AC_ACQUIRED`, but `MHCCLIENT_GetModuleInfo` is forced to fail.
     - `AcquireCSProfile` returns `ERROR`; `MHCCLIENT_AcquireModule` is not called for the profile client.
   * - 12
     - ``CSACQUISITION_AcquisitionStart_CampaignListenerVersionChangedTriggersAcquire_TestPositive``
     - The campaign listener stored during `AquisitionStartCompaign` is captured from `MHCCLIENT_SetMHCAppInfo` and invoked with `AP_EV_MHC_CLIENT_SESSION_VERSION_CHANGED` and a successful campaign session payload.
     - The callback reaches `CSHandleVersionChanged`, drives `AcquireCSCampaign`, calls `MHCCLIENT_GetModuleInfo` once for the campaign client, and then calls `MHCCLIENT_AcquireModule` once.
   * - 13
     - ``CSACQUISITION_AcquisitionStart_CampaignListenerVersionChangedModuleInfoFails_TestNegative``
     - The captured campaign listener is invoked with `AP_EV_MHC_CLIENT_SESSION_VERSION_CHANGED`, but `MHCCLIENT_GetModuleInfo` is forced to fail.
     - `AcquireCSCampaign` returns `ERROR`; `MHCCLIENT_AcquireModule` is not called for the campaign client.
   * - 14
     - ``CSACQUISITION_AcquisitionStart_ProfileListenerVersionChangedTriggersAcquire_TestPositive``
     - The profile listener stored during `AquisitionStartProfile` is captured from `MHCCLIENT_SetMHCAppInfo` and invoked with `AP_EV_MHC_CLIENT_SESSION_VERSION_CHANGED` and a profile module payload.
     - The callback reaches `CSHandleVersionChanged`, drives `AcquireCSProfile`, calls `MHCCLIENT_GetModuleInfo` once for the profile client, and then calls `MHCCLIENT_AcquireModule` once.
   * - 15
     - ``CSACQUISITION_AcquisitionStart_ProfileListenerVersionChangedModuleInfoFails_TestNegative``
     - The captured profile listener is invoked with `AP_EV_MHC_CLIENT_SESSION_VERSION_CHANGED`, but `MHCCLIENT_GetModuleInfo` is forced to fail.
     - `AcquireCSProfile` returns `ERROR`; `MHCCLIENT_AcquireModule` is not called for the profile client.
   * - 16
     - ``CSACQUISITION_AcquisitionStart_CampaignListenerSessionAcquiredTriggersAcquire_TestPositive``
     - The campaign listener stored during `AquisitionStartCompaign` is captured from `MHCCLIENT_SetMHCAppInfo` and invoked with `AP_EV_MHC_CLIENT_SESSION_AC_ACQUIRED` and a successful campaign session payload.
     - The callback reaches `CSHandleAcquisitionInit`, drives `AcquireCSCampaign`, calls `MHCCLIENT_GetModuleInfo` once for the campaign client, and then calls `MHCCLIENT_AcquireModule` once.
   * - 17
     - ``CSACQUISITION_AcquisitionStart_CampaignListenerSessionAcquiredModuleInfoFails_TestNegative``
     - The captured campaign listener is invoked with `AP_EV_MHC_CLIENT_SESSION_AC_ACQUIRED`, but `MHCCLIENT_GetModuleInfo` is forced to fail.
     - `AcquireCSCampaign` returns `ERROR`; `MHCCLIENT_AcquireModule` is not called for the campaign client.

**Total Test Cases: 17**
