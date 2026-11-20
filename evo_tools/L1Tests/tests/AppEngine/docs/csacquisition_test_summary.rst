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

Profile acquisition protection (Step 2)
-------------------------------------

The private acquisition context tracks IDLE, IN_PROGRESS, READY, PROCESSING and
CLEANUP plus one pending-update flag. Initial acquisition and version-change
notifications use the same guarded entry point. Busy notifications retain the
active handle/name and set only the pending flag; no intermediate binaries are
downloaded or queued.

A completed Profile file/module remains owned until
``CSACQUISITION_ProfileProcessingComplete``. A download that finishes during
attribute-only evaluation waits in READY until that evaluation finishes.
Duplicate, stale and wrong-handle Profile completions cannot process or release
the active job.

Profile cleanup uses ``MHCCLIENT_DeleteModuleSync`` (the existing core synchronous
delete API through a thin client wrapper), then removes the acquired file, before
clearing ownership and querying MHC for the latest available module. The existing
asynchronous delete API and Campaign path are unchanged. Module-release failure
retains the handle; file-delete failure retains the filename but does not delete
the already released handle again. A later acquisition notification retries
cleanup before permitting a new download. A missing file during cleanup is an
accepted condition, including acquisition failures before file creation.

Profile file removal calls the core ``APIOfsObjectRemove`` with the dynamically
acquired RAM filename, preserving ``ERR_OFS_OBJECT_NOT_FOUND``.
It does not depend on ``ENGAPIOfsObjectRemove``, which is available only when
``ENABLE_OFS`` is enabled and is absent from some product builds.
It does not use ``APPBASE_OFSDelete``, which collapses removal errors to ``ERROR``.
Only success and not-found permit ownership to clear; all other errors are
returned and logged. The L1 expectations mock the core removal boundary.
Three L2 cases in ``channelsegmentationTest.cpp`` exercise real Profile cleanup
with mocked ``APIOfsObjectRemove``: a missing RAM file, a genuine removal error
followed by successful retry, and an already-deleted file after metadata-clear
failure. Campaign continues to use ``APPBASE_OFSDelete`` unchanged.

Module lookup/start failures are logged and leave the request retryable. Failed
acquisition is released before retrying the latest metadata. A start failure
that returns a nonzero handle also releases that partial ownership.

Step 3 now keeps the same ownership gate active across buffered Profile parsing
continuations. The reader closes before completion can release/delete the MHC
input; close failure retains ownership while retrying. Notifications still
coalesce into one pending latest request. Step 4 now retains that same gate
across item-level evaluation continuations and a coalesced attribute follow-up
pass. An update-binary queue and strict single-dataset memory mode remain excluded.

Step 5 holds the same gate through bounded retired/rejected Profile-list cleanup.
Deferred requests call ``CSPROFILE_RetryCleanup``; it reschedules only blocked
cleanup, never replaces active work. Input release and the latest MHC lookup wait
until the reader, cleanup root and Profile continuations are no longer owned.
The test seam redirects this retry entry to the acquisition mock, preserving
isolation from the separately linked Profile module.

With ``SAFEC_LIB_SUPPORT``, Profile module initialization/cleanup ``memset_s``
failures are logged. Initialization failure prevents module acquisition and leaves
the request pending; final-clear failure retains acquisition CLEANUP for retry.
Non-SafeC builds use the standard-library fallback without checking its pointer
return value as a SafeC status. Cleanup skips file deletion when no filename was ever owned,
and never repeats successful MHC handle deletion. Three regressions cover deferred
Profile cleanup retry, failed module initialization and failed final metadata clear.
Campaign initialization and cleanup remain unchanged.

Campaign completion delegates RAM reading, parsing, conditional FFS persistence
and input-buffer cleanup to ``CSCAMPAIGN_ProcessAcquiredCampaignData(&result)``.
Acquisition retains RAM-file removal, module-state reset and MHC module release
regardless of the Campaign processing result.

The acquisition test and its support source both enable
``FEATURE_TMPFS_SUPPORT`` through per-source CMake definitions so the test's
Campaign RAM-path expectation matches the processing configuration.

Test Suite Overview
-------------------

The test suite targets ``CSACQUISITION_AcquisitionStart``, its registered MHC
listener and ``CSACQUISITION_ProfileProcessingComplete``.
The start interface orchestrates acquisition of Profile and Campaign data over
the MHC transport.

`CSACQUISITION_AcquisitionStart` first retrieves the per-client MHC application information (`CLIENT_GetCSProfileMHCAppInfo` for the profile client and `CLIENT_GetCSCampaignMHCAppInfo` for the campaign client) and only proceeds to configure (`MHCCLIENT_SetMHCAppInfo`) and create (`MHCCLIENT_CreateClient`) the MHC client when that information is available. All of these `MHCCLIENT_*` / `CLIENT_GetCS*MHCAppInfo` dependencies are redirected to gmock wrappers, so the suite can drive both the deterministic MHC-info-unavailable path and every downstream setup/create failure and success path deterministically, without perturbing other suites in the shared test executable. `CSACQUISITION_AcquisitionStart` returns `void`, so each case is validated through the observed dependency call sequence rather than a return value.

The current checked-in suite comprises 29 test cases in total.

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

Processing-protection regressions
--------------------------------

* ``NotificationsDuringAcquisitionDoNotRestartDownload``: repeated version/session
  notifications do not restart an active download.
* ``ProcessingRetainsInputThenAcquiresOnlyCurrentLatest``: retain input through
  evaluation, ignore stale/duplicate completions, release before reacquisition,
  and re-query the latest metadata even when its version is numerically lower.
* ``AttributeEvaluationDefersInitialAcquisition``: attribute-only work gates
  acquisition and drains one pending request when idle.
* ``CompletedDownloadWaitsForAttributeEvaluation``: retain a completed download
  until the current attribute evaluation finishes.
* ``FailedAcquisitionReleasesBeforeRetryAndIgnoresOldCompletion``: cancel/release
  failed ownership before retry and reject the previous handle's late event.
* ``CleanupFailuresKeepOwnershipUntilSuccessfulRetry``: module and file cleanup
  failures cannot allow overlapping downloads or release a handle twice.
* ``LookupAndStartFailuresRemainRetryable``: lookup error, missing module,
  empty name and start error do not wedge acquisition.
* ``FailedStartWithHandleIsReleasedBeforeAnotherRequest``: clean a partially
  returned handle before accepting a new request.

**Total Test Cases: 26**
