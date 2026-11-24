Channel Segmentation Acquisition Unit Test Cases Documentation
=============================================================

This document provides detailed documentation for the unit test cases implemented in ``csacquisitionTest.cpp``. It includes descriptions of the test scenarios, use cases, and the expected results for each test case.

Component Under Test
--------------------

*   **Component:** Channel Segmentation Acquisition
*   **Source File:** ``csacquisition.c``
*   **Test File:** ``csacquisitionTest.cpp``

Acquisition state is private to ``csacquisition.c``. ``CS_ACQUISITION_CONTEXT``
holds separate Profile and Campaign entries, accessed through
``CSACQUISITION_GET_CONTEXT()`` and function-local pointers. Each entry owns a
module handle and one ``APPENG_MHC_MODULE_INFO``; the former duplicate name,
version, size and unused module-data fields are removed.
MHC metadata is retrieved into a local candidate before replacing that client's
entry, so lookup failure preserves the previous acquisition state and looking
up one client cannot overwrite the other client's metadata.
The L1 acquisition support translation unit redirects Profile generation to
``CSACQUISITION_Test_CSPROFILE_GenerateProfileIdList`` so completion tests use
the acquisition mock rather than entering the separately linked Profile module.
It also redirects the processing query and resets acquisition state between tests.

Profile finish-current/latest-pending control (Part 4)
----------------------------------------------------

Profile notifications coalesce into one pending request while acquisition,
processing or cleanup is active. Module metadata is retained until both Profile
processing and synchronous MHC release are complete and any successfully
acquired source file has been removed. A later request performs a fresh module
lookup rather than retaining every intermediate version.

``CSACQUISITION_ProfileProcessingComplete`` is called by Profile terminal paths;
it does not mean parsing succeeded. Normal read/parse/STB failures can finish
processing, while retained allocations keep ``CSPROFILE_IsProcessing`` true and
prevent unsafe replacement. If an older attribute evaluation is active when a
module arrives, generation waits for that work before reading the acquired file.
The temporary LOADING state prevents inline completion from recursively issuing
release before generation returns.

The approved Sync revision uses one terminal cleanup sequence:
processing complete -> ``MHCCLIENT_DeleteModuleSync`` -> source-file removal ->
idle -> latest pending acquisition. No deletion acknowledgement event or payload
is needed. The shared MHC wrapper maps the actual core status to STATUS, while
Campaign retains ``MHCCLIENT_DeleteModule`` and its existing asynchronous behavior.
The downloaded RAM file is now retained until the Profile job finishes.

Synchronous-release and source-file errors preserve metadata and pending intent for
a later eligible event; no unbounded timer retry is introduced. A matching
Profile module notification with ``request_status == FALSE`` now abandons the
old local handle and makes one fresh acquisition attempt without Sync deletion,
file removal or Profile parsing. Control flags are reset for the new request.
If lookup/open fails, pending intent remains for a later eligible event; there
is no inline retry loop. This is the explicitly requested legacy retry behavior;
whether every FALSE notification retires the old MHC module remains a separate
follow-up. Only complete acquired
files are marked for source-file removal. Unsupported/empty storage paths fail
explicitly instead of passing an empty name to OFS.
After successful Sync release, the handle is invalidated but the filename remains
owned until file removal succeeds. A file-cleanup retry therefore does not delete
the module twice. A failed open that returns a handle cleans it without recursively
opening another module; pending intent is retried on a later eligible event.

Seven acquisition regressions cover deferred terminal cleanup, inline completion,
repeated/stale acquisition notifications, Sync/file errors, failed acquisition,
older active work, empty lookup and open failures. Two MHC-client
tests verify the Sync wrapper's core routing/status and invalid-argument guards.
The normal production MHC translation unit is used; the earlier callback-only
test translation unit and async release bridge were removed.

``OpenFailuresKeepPendingAndReleaseAnyReturnedHandle`` verifies an OK open with
an invalid handle, an error open that returns a handle requiring Sync release,
and a later successful retry. It does not inject a ``memset_s`` return error:
module initialization is an unconditional call, so the former
``InitializationAndOpenFailuresKeepPendingAndReleaseAnyReturnedHandle``
initialization-failure expectation was obsolete. The open-failure case is not
SafeC-specific and runs in either feature configuration.

Sync cleanup occupies the calling AppEngine thread and may wait for locks or I/O.
Target cleanup latency remains a required STB measurement; a 20-ms continuation
delay does not bound the duration of this call.

Cached reevaluation priority (Part 6)
------------------------------------

``CSACQUISITION_ProfileUpdatePending`` includes active acquisition/cleanup and
queued carousel requests, including a failed latest lookup. Cached work cannot
run ahead of either. After successful Sync release and file cleanup,
``ContinueProfileAcquisition`` starts latest pending acquisition first; only
when no carousel request remains does it call ``CSPROFILE_ProcessPendingUpdates``.
Failed cleanup retains acquisition priority and does not wake cached work.

The acquisition L1 adapter redirects the pending-update processor to an
acquisition-fixture-owned mock, avoiding entry into another fixture's Profile
dependencies. Two new regressions verify Sync/file/wakeup ordering and returned
wakeup failure without repeated release. The latest-pending regression explicitly
forbids cached wakeup before the next acquisition.

Part 7 re-runs all 27 acquisition cases and the linked real-timer/file
handshake. MHC release checks use the actual component-status macros,
including the nonzero default success value, and the two checked-in Sync
cases in both 32-bit and LP64 API-type configurations. This does not change
Campaign's asynchronous production behavior or its existing L1 stub.
Native build and STB cleanup-latency evidence remain pending.

Campaign completion delegates RAM reading, parsing, conditional FFS persistence
and input-buffer cleanup to ``CSCAMPAIGN_ProcessAcquiredCampaignData(&result)``.
Acquisition retains RAM-file removal, module-state reset and MHC module release
regardless of the Campaign processing result.

The acquisition test and its support source both enable
``FEATURE_TMPFS_SUPPORT`` through per-source CMake definitions so the test's
Campaign RAM-path expectation matches the processing configuration.

Test Suite Overview
-------------------

The test suite for `csacquisition` targets the only public interface of the channel segmentation acquisition module, `CSACQUISITION_AcquisitionStart`. This interface orchestrates the acquisition of the channel segmentation profile and campaign data over the MHC (Media Highway Client) transport.

`CSACQUISITION_AcquisitionStart` first retrieves the per-client MHC application information (`CLIENT_GetCSProfileMHCAppInfo` for the profile client and `CLIENT_GetCSCampaignMHCAppInfo` for the campaign client) and only proceeds to configure (`MHCCLIENT_SetMHCAppInfo`) and create (`MHCCLIENT_CreateClient`) the MHC client when that information is available. All of these `MHCCLIENT_*` / `CLIENT_GetCS*MHCAppInfo` dependencies are redirected to gmock wrappers, so the suite can drive both the deterministic MHC-info-unavailable path and every downstream setup/create failure and success path deterministically, without perturbing other suites in the shared test executable. `CSACQUISITION_AcquisitionStart` returns `void`, so each case is validated through the observed dependency call sequence rather than a return value.

The SafeC-enabled acquisition suite now comprises 28 test cases.

The tests focus on:

*   **Acquisition Orchestration (`CSACQUISITION_AcquisitionStart`):**
  *   Handling of the MHC application information being unavailable for both clients, and the profile-then-campaign ordering of the acquisition attempts.
  *   `MHCCLIENT_SetMHCAppInfo` and `MHCCLIENT_CreateClient` failure paths for both the profile and campaign clients.
  *   Successful establishment of one client while the other's info retrieval fails, and the full happy-path where both clients are created.
*   Listener registration through `AquisitionStartProfile` and `AquisitionStartCompaign`, with callback-driven validation of `AcquireCSProfile` via both `AP_EV_MHC_CLIENT_SESSION_AC_ACQUIRED` and `AP_EV_MHC_CLIENT_SESSION_VERSION_CHANGED`, and `AcquireCSCampaign` via both `AP_EV_MHC_CLIENT_SESSION_AC_ACQUIRED` and `AP_EV_MHC_CLIENT_SESSION_VERSION_CHANGED`.
*   Negative callback paths where the listener is captured successfully but `MHCCLIENT_GetModuleInfo` fails, preventing `MHCCLIENT_AcquireModule` from being called.
*   Interleaved Profile/Campaign acquisition and completion, including a failed
    Campaign metadata lookup that must not overwrite either client's active
    handle or cleanup filename.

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

   * - 18
     - ``ClientStateIsIndependentAndFailedLookupRetainsAcquiredModule``
     - Acquire Profile and Campaign with distinct handles/names, fail the next
       Campaign lookup after it writes candidate metadata, then complete both.
     - Each completion retains its original handle and filename, performs RAM
       cleanup, and deletes the correct MHC module; no string-copy call is needed.

**Total Test Cases: 18**
