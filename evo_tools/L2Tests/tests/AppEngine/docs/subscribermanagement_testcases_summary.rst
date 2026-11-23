Test Case Documentation for subscribermanagementTest.cpp
=========================================================

These L2 component tests cover the subscription renewal and network status
reporting behavior implemented in ``subscribermanagement.c``. The test binary
compiles the AppEngine source and HTTP client as real code. External system
configuration and HTTP transport interfaces are supplied through the existing
L2 mocks.

Test Suite Overview
===================

The suite covers public API preconditions, configuration failure propagation,
the diagnostics result accessor, configured request dispatch, renewal
cancellation and stale-callback handling, form-encoded credentials, deferred
retry, HTTP 200 activation response branches, public response-handler guards,
lost-event recovery, bearer validation and byte-capacity boundaries.
There are 30 ``TEST_F`` declarations (19 existing and 11 added).
Successful posts are copied into aligned, owned storage and explicitly
dispatched through the public handler only after the HTTP callback returns.
The real AppEngine timers, not worker callbacks, start the second request and
notify the renewal listener.
The mock captures POST data only in memory; comparisons expose no credentials
in assertion failure output.

Test Case Details
=================

.. list-table::
   :widths: 5 40 35 20
   :header-rows: 1

   * - No.
     - Test Case
     - Scenario
     - Expected Result
   * - 1
     - ``RequestRenewal_NoListenerDoesNotLoadConfigTestNegative``
     - Renewal requested without a registered listener.
     - Returns ``ERROR`` without config or HTTP calls.
   * - 2
     - ``RequestRenewal_ConfigUnavailableReturnsErrorTestNegative``
     - Listener is registered, but opening the subscription config fails.
     - Returns ``ERROR`` and does not notify the listener.
   * - 3
     - ``ReportNetworkStatus_ConfigUnavailableReturnsErrorTestNegative``
     - Network status reporting cannot open the shared configuration file.
     - Returns ``ERROR`` without HTTP dispatch.
   * - 4
     - ``RequestRenewal_MissingLoginPasswordDoesNotDispatchTestNegative``
     - Reject a configuration lacking LoginAuthority credentials.
     - Returns ``ERROR`` without sending any transport request.
   * - 5
     - ``GetReportNetworkStatusResult_InitialSnapshotTestPositive``
     - Read the initial in-memory network reporting diagnostics snapshot.
     - Returns timestamp zero, ``SBS_STATUS_INVALID`` and an empty error code.
   * - 6
     - ``SubscriptionAndNetworkRequests_UseRealComponentAndRecordFailureTestNegative``
     - Load valid configuration and fail both authentication requests at the
       external transport boundary.
     - Renewal sends a form body with percent-encoded credentials; both calls
       return ``ERROR`` and reporting records ``SBS_STATUS_FAILED`` with
       the mocked local-time timestamp.
   * - 7
     - ``GetReportNetworkStatusResult_NullOutputDoesNotCrashTestNegative``
     - Call the accessor with ``NULL`` and confirm the stored snapshot is
       unchanged.
     - No crash; the snapshot remains unchanged.
   * - 8
     - ``RequestRenewal_ActivationSuccessNotifiesAfterTimerTestPositive``
     - A real card ID and LoginAuthority response start activation; HTTP 200
       contains ``isSuccess=true`` and a non-empty code.
     - The listener receives success with the activation code and parsed
       ``iat``/``exp`` only on the notification timer tick.
   * - 9
     - ``RequestRenewal_ActivationBusinessErrorNotifiesAfterTimerTestNegative``
     - HTTP 200 has ``isSuccess=false``, an empty top-level ``code`` and a
       nested ``error.code``.
     - The deferred listener receives ``ERR-30`` from the nested error.
   * - 10
     - ``RequestRenewal_ActivationMissingSuccessNotifiesErrorTestNegative``
     - HTTP 200 includes a code but omits ``isSuccess``.
     - Deferred failure reports ``ERR-INVALID-RESPONSE``.
   * - 11
     - ``RequestRenewal_ActivationMissingCodeNotifiesErrorTestNegative``
     - HTTP 200 contains ``isSuccess=true`` but an empty code.
     - Deferred failure reports ``ERR-MISSING-CODE``.
   * - 12
     - ``RequestRenewal_CancelInFlightRequestAndIgnoreStaleCallbackTestPositive``
     - Replace an in-flight renewal request, then deliver the canceled
       request's late callback after one failed cancellation attempt.
     - Failed cancellation returns ``ERROR`` and preserves the old transfer;
       the successful retry waits for its stale callback before replacing it,
       without notifying the listener.
   * - 13
     - ``RequestRenewal_FailedAuthCallbackDoesNotStartConcurrentRequestTestPositive``
     - Authentication fails, scheduling a retry; two more API calls arrive
       before the retry timer fires.
     - Neither trigger starts a concurrent HTTP request.
   * - 14
     - ``ReportNetworkStatus_AuthThenInvalidCardRecordsFailureTestNegative``
     - Successful LoginAuthority response schedules reporting, but the real
       Videoguard has no ready smart card when the timer runs.
     - No report request is dispatched; diagnostics record failure, a
       local-time timestamp and the last HTTP status (``200``).
   * - 15
     - ``ReportNetworkStatus_ReadyCardCompletesReportCallbackTestPositive``
     - Real Videoguard supplies a ready card ID for the deferred report POST;
       the report callback receives HTTP 200 after successful login.
     - The captured card-number JSON is correct and the diagnostics snapshot
       reports ``SBS_STATUS_SUCCESS`` at the mocked local time with no
       error code.
   * - 16
     - ``ReportNetworkStatus_HttpUnauthorizedWaitsForRetryTimerTestPositive``
     - HTTP completes with status ``401``; another report trigger arrives
       before the retry timer fires.
     - The callback queues a retry, and no concurrent HTTP request is sent.
   * - 17
     - ``RequestRenewal_ActivationErrorDescriptionsReachListenerTestNegative``
     - Existing localized business error with English and Arabic entries.
     - Two descriptions reach the deferred listener.
   * - 18
     - ``RequestRenewal_LoginBusinessErrorNotifiesAfterTimerTestNegative``
     - Existing flat LoginAuthority business error.
     - One deferred failure with ``ERR-AUTH-01``; no activation request.
   * - 19
     - ``RequestRenewal_LoginMissingAccessTokenNotifiesErrorTestNegative``
     - Existing response omits the access token.
     - Terminal ``ERR-ACCESS-TOKEN``; no activation request.
   * - 20
     - ``HandleRenewalHttpResponse_NullPayloadTestNegative``
     - Correct renewal event with a NULL payload.
     - ``ERROR``, no HTTP inspection/destruction or listener call.
   * - 21
     - ``HandleRenewalHttpResponse_WrongEventTestNegative``
     - Network event with a non-NULL opaque, aligned payload.
     - ``ERROR`` before interpreting the payload; no HTTP work.
   * - 22
     - ``HandleNetworkHttpResponse_NullPayloadTestNegative``
     - Correct network event with a NULL payload.
     - ``ERROR`` and no HTTP inspection/destruction.
   * - 23
     - ``HandleNetworkHttpResponse_WrongEventTestNegative``
     - Renewal event with a non-NULL opaque, aligned payload.
     - ``ERROR`` before interpreting the payload; no HTTP work.
   * - 24
     - ``RequestRenewal_FailedEventPostConsumedByNextRequestTestPositive``
     - Worker completion cannot post; the next request cannot cancel the
       already-completed transfer.
     - Old session is consumed once; real start timer launches replacement,
       which completes with one deferred ``ERR-ACCESS-TOKEN`` notification.
   * - 25
     - ``ReportNetworkStatus_FailedEventPostReplayedOnceTestPositive``
     - Report completion post fails after successful login and real report POST.
     - Real poll timer replays once, publishes success at ``9003`` and frees
       the session/request once; a further tick leaves the result unchanged.
   * - 26
     - ``RequestRenewal_EmptyBearerTokenTestNegative``
     - Empty access token in HTTP 200.
     - One ``ERR-ACCESS-TOKEN`` failure with ``OTHERS`` reason, no second step.
   * - 27
     - ``RequestRenewal_InvalidBearerTokenTestNegative``
     - Token contains whitespace.
     - Same terminal failure, no invalid Authorization header or retry.
   * - 28
     - ``RequestRenewal_ActivationCode127BytesTestPositive``
     - 127-byte activation code plus terminator exactly fits the public capacity.
     - Full code delivered once with success and ``NONE`` failure reason.
   * - 29
     - ``RequestRenewal_ActivationCode128BytesTestNegative``
     - 128-byte code cannot fit with its terminator.
     - One failed notification with ``ERR-MISSING-CODE`` and ``OTHERS`` reason,
       never truncated success; code contents on failure are unspecified.
   * - 30
     - ``RequestRenewal_ArabicDescriptionNearCapacityTestNegative``
     - 127 real Arabic UTF-8 characters occupy 254 bytes near the 256-byte cap.
     - One ``ara`` description is delivered byte-for-byte, with ``ERR-AR`` and
       ``NW_ILLIGITIMATE_USAGE`` reason.

Validation and Isolation
========================

Build artifacts belong under ``/tmp``. Configure with the existing L2 CMake
entry point and ``-DCOMPONENT=AppEngine``; run subscriber filters only.
Use a fresh process for each cold-state test, especially configuration
preconditions, initial diagnostics and network-result cases. Production static
state is not reset by a test hook, and worker events are never auto-dispatched.
The new completed flows drain their owned queues, finish notification/poll work,
unregister listeners and shut down the real timer wheel/card as applicable.

Local validation is blocked: the real target fails in ``client.c:10955`` because
SafeC ``rsize_t`` is unavailable. The generated subscriber compile command also
encounters existing header configuration problems (missing angle-include
``system_common_avds.h``; with the real header directory added for a diagnostic
compile, missing ``VGC_DRM_HANDLE``/``VGC_DRM_STATUS`` and conflicting LPS/AppEngine
timer types). No executable tests have been claimed as passing.

An independent HEAD comparison uses baseline test source and fixture header
under ``/tmp``, with the generated compiler options and original quote-include
context preserved. HEAD and modified tests have identical diagnostic sequences:
one missing-header error as generated, and 288 errors with the real AVDS
directory supplied via ``-idirafter``. HEAD ``client.c`` independently produces
the same two ``rsize_t``/syntax errors as the working tree. No patch-specific
compiler error was observed, but successful compilation remains unverified.
GTest/GMock sources and built libraries are available in the existing build;
usable SafeC declarations, including ``rsize_t``, remain unavailable.

Case 29 follows the public failure contract, which does not guarantee an empty
activation code on failure. The JSON decoder retains its copied prefix when
capacity is exhausted; the caller rejects the response with ``SBS_STATUS_FAILED``,
``OTHERS`` and ``ERR-MISSING-CODE``. The test checks that single failed
notification, not the unspecified failed-event code contents.

Build Configuration
===================

``subscribermanagement.c`` is included in AppEngine ``src.mk`` and its tests
are compiled as ``subscribermanagementTest.cpp``. AppEngine's real
``http_client.c`` is compiled as real AppEngine code. Existing ``cmcf_evolution`` and
``mhc_http_wrapper`` L2 mocks stand in for external configuration and HTTP
transport calls; functions within AppEngine are not mocked.

Coverage
========

* Subscription renewal listener validation and configuration error behavior.
* Network status reporting configuration error behavior.
* Initial diagnostics getter state.
* Valid configuration flowing through real subscription-management and HTTP
  client code to the asynchronous transport interface.
* Failed report transport handling and in-memory diagnostics propagation.
* Renewal cancellation failure/rollback, stale callback rejection, and
  deferred retry gating.
* Real Videoguard card identity to activation POST formatting, all four
  HTTP 200 business branches, and deferred listener notification.
* HTTP ``401`` authentication errors deferred for the retry timer.
* Deferred network reporting with invalid and valid smart-card identities,
  including the real report callback's success result.
* Exact event-post counts and explicit worker/event/timer separation.
* Lost renewal completion consumption and one-shot network poll replay.
* Bearer-token validation, activation-code capacity and real Arabic UTF-8.
