Subscription Management L1 Test Cases Summary
=============================================

Component Under Test
--------------------

:File:      ``engine/AppEngine/code/subscribermanagement.c``
:Header:    ``engine/AppEngine/include/subscribermanagement.h``
:Component: AppEngine

Test Suite Overview
-------------------

This test suite validates subscription renewal and network-status reporting,
including form-encoded LoginAuthority POST requests, smart-card activation,
asynchronous callback/notification timers, in-flight cancellation and
replacement, HTTP errors, and diagnostics-result access. The production C
source is compiled unchanged; external HTTP, timer and configuration calls
remain mocked.

Purpose
-------

* Copy each successful ``APISendSelfEvent`` stack payload into an aligned,
  owning queue and dispatch it later through
  ``SUBSCRIBERMANAGEMENT_HandleRenewalHttpResponse`` or
  ``SUBSCRIBERMANAGEMENT_HandleNetworkHttpResponse``. Dispatch is outside the
  HTTP callback stack, simulating the AppEngine event thread without spawning
  real worker threads.
* Verify completion callbacks do not schedule the next step or notification
  inline, and explicitly run the subsequent activation, retry and notification
  timers. Account for the network response-poll timer at request startup.
* Verify failed event posts retain response ownership until the next renewal
  request or network response poll, including single-consumption checks and
  terminal ``ERR-ACCESS-TOKEN`` diagnostics for a missing network login token.

Test Case Details
-----------------

.. table::
   :widths: 5 45 30 10 10
   :align: center

   +------+----------------------------------------------------------------------+----------------------------------------------+----------------------------------+----------+
   | TC # | Test Case Name                                                       | Scenario                                     | Expected Result                  | Type     |
   +======+======================================================================+==============================================+==================================+==========+
   | 1    | GetReportNetworkStatusResult_NullOutput_TestNegative                 | Accessor called with a NULL result pointer.  | Returns without writing          | Negative |
   |      |                                                                      |                                              | through the pointer.             |          |
   +------+----------------------------------------------------------------------+----------------------------------------------+----------------------------------+----------+
   | 2    | GetReportNetworkStatusResult_SnapshotCopy_TestPositive               | A caller buffer is prefilled before reading  | The complete current snapshot    | Positive |
   |      |                                                                      | the current result.                          | is copied to the caller.         |          |
   +------+----------------------------------------------------------------------+----------------------------------------------+----------------------------------+----------+
   | 3    | InitWithHttpClientSuccess_TestPositive                               | HTTP client initialization succeeds.         | Module initializes normally.     | Positive |
   +------+----------------------------------------------------------------------+----------------------------------------------+----------------------------------+----------+
   | 4    | InitWithHttpClientFailure_TestNegative                               | HTTP client initialization fails.            | Failure is handled internally.   | Negative |
   +------+----------------------------------------------------------------------+----------------------------------------------+----------------------------------+----------+
   | 5    | RequestRenewalCodeWithoutListener_TestNegative                       | Renewal requested without a listener.        | Returns ERROR before config or   | Negative |
   |      |                                                                      |                                              | HTTP dispatch.                   |          |
   +------+----------------------------------------------------------------------+----------------------------------------------+----------------------------------+----------+
   | 6    | RequestRenewalCodeConfiguredDispatchFailure_TestNegative             | Config load and form-encoded auth POST fail. | Nine config string reads incl.   | Negative |
   |      |                                                                      |                                              | credentials; returns ERROR.      |          |
   +------+----------------------------------------------------------------------+----------------------------------------------+----------------------------------+----------+
   | 7    | RequestRenewalCodeWhileInFlight_TestPositive                         | Duplicate triggers precede old cancellation  | One async cancel; replacement    | Positive |
   |      |                                                                      | event dispatch.                              | starts only after event.         |          |
   +------+----------------------------------------------------------------------+----------------------------------------------+----------------------------------+----------+
   | 8    | RequestRenewalCodeNotifiesRegisteredListener_TestNegative            | LoginAuthority lacks an access token.        | Event then timer notify failure  | Negative |
   +------+----------------------------------------------------------------------+----------------------------------------------+----------------------------------+----------+
   | 9    | RequestRenewalCodeSuccessfulEndToEndNotifiesListener_TestPositive    | Successful auth and activation events.       | Timer delivers code and dates.   | Positive |
   +------+----------------------------------------------------------------------+----------------------------------------------+----------------------------------+----------+
   | 10   | HandleReportNetworkStatusFailureSnapshotAndInFlightGate_TestNegative | Dispatch failure, duplicate trigger and      | Local error then HTTP 503        | Negative |
   |      |                                                                      | non-200 LoginAuthority response.             | captured in result snapshot.     |          |
   +------+----------------------------------------------------------------------+----------------------------------------------+----------------------------------+----------+
   | 11   | RequestRenewalCodeHttpFailureRetriesBeforeTimeout_TestNegative       | HTTP 503 response followed by exhausted      | Deferred timeout carries         | Negative |
   |      |                                                                      | retry and notification timers.               | synthesized ERR-HTTP-503.        |          |
   +------+----------------------------------------------------------------------+----------------------------------------------+----------------------------------+----------+
   | 12   | RequestRenewalCodeBusinessFailureUsesNestedError_TestNegative        | Activation HTTP 200 with isSuccess=false,    | Nested ERR-30 (not empty         | Negative |
   |      |                                                                      | empty top-level code and nested error.       | top-level code) delivered.       |          |
   +------+----------------------------------------------------------------------+----------------------------------------------+----------------------------------+----------+
   | 13   | RequestRenewalCodeMissingIsSuccess_TestNegative                      | Activation response has no isSuccess         | Deferred failure carries         | Negative |
   |      |                                                                      | and contains a decoy activation code.        | ERR-INVALID-RESPONSE.            |          |
   +------+----------------------------------------------------------------------+----------------------------------------------+----------------------------------+----------+
   | 14   | RequestRenewalCodeMissingCode_TestNegative                           | Activation succeeds without a code.          | Deferred failure carries         | Negative |
   |      |                                                                      |                                              | ERR-MISSING-CODE.                |          |
   +------+----------------------------------------------------------------------+----------------------------------------------+----------------------------------+----------+
   | 15   | HandleReportNetworkStatusSuccessfulPost_TestPositive                 | Auth and report events return HTTP 200.      | Timestamped success snapshot,    | Positive |
   |      |                                                                      |                                              | empty error and resources freed. |          |
   +------+----------------------------------------------------------------------+----------------------------------------------+----------------------------------+----------+
   | 16   | RequestRenewalCodeFailedEventPostConsumedByNextRequest_TestNegative  | Post fails; next renewal cannot cancel       | Old handle destroyed once;       | Negative |
   |      |                                                                      | the completed transport handle.              | replacement runs on its timer.   |          |
   +------+----------------------------------------------------------------------+----------------------------------------------+----------------------------------+----------+
   | 17   | HandleReportNetworkStatusFailedEventPostReplayedByPoll_TestNegative  | Post fails; response poll replays HTTP 503;  | One replay and session destroy;  | Negative |
   |      |                                                                      | second poll must not replay it again.        | exhausted retry records 503.     |          |
   +------+----------------------------------------------------------------------+----------------------------------------------+----------------------------------+----------+
   | 18   | HandleReportNetworkStatusMissingAccessToken_TestNegative             | HTTP 200 {} lacks access_token; posted       | FAILED with ERR-ACCESS-TOKEN;    | Negative |
   |      |                                                                      | event is dispatched after callback returns.  | no report or retry scheduled.    |          |
   +------+----------------------------------------------------------------------+----------------------------------------------+----------------------------------+----------+

**Total Test Cases: 18**
