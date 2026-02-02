Voice Controller (vc_vsk) Test Cases Documentation
=================================================

This document provides detailed documentation for the test cases implemented in `@vc_vskTest.cpp`. It includes descriptions of the test scenarios, use cases, and the expected results for each test case. This documentation is based on the existing test cases and the provided context.

Component Under Test
--------------------

*   **Component:** Voice Controller (vc_vsk)
*   **Source File:** `vc_vsk.c`
*   **Test File:** `@vc_vskTest.cpp`

Test Suite Overview
-------------------

The test suite for `vc_vsk` focuses on verifying the correct operation of the voice skill management logic. This includes:

*   **Skill Enablement/Disablement:** Testing the complete flow of enabling and disabling voice skills, including HTTP interactions, state transitions, and error handling.
*   **HTTP Request/Response Handling:** Validating the generation of HTTP requests, parsing of HTTP responses, and handling of various response codes and payloads.
*   **MQTT Notification Handling:** Testing the processing of MQTT notifications, including payload parsing, command execution, and error handling.
*   **State Management:** Verifying the correct state transitions within the voice skill management component based on different events and outcomes.
*   **Error Handling:** Ensuring that the component gracefully handles various error scenarios, such as memory allocation failures, HTTP request failures, and JSON parsing errors.
*   **Memory Management:** Checking for memory leaks and proper resource cleanup.
*   **RNC interaction**: Checking the correct interaction with RNC.

Test Case Details
-----------------

The following table provides a detailed breakdown of the test cases, their objectives, Scenarios covered and expected outcomes.

.. list-table::
   :widths: 5 25 45 25
   :header-rows: 1

   * - Sr.No.
     - Test Case/Test Suite Name
     - Scenarios covered
     - Expected Result
   * - 1
     - ``VCVSKEnableSkillHTTP_InitTestNegative``
     - Verify that `VCVSKEnableSkill` handles `HTTPCLIENT_API_Initialise()` failure correctly.
       `HTTPCLIENT_API_Initialise()` returns `NOT_OK`.
     - `VC_STATUS_FAILED`, `VC_VSK_SESSION_STATE_OUTH_TOKEN_API_FAILED`
   * - 2
     - ``VCVSKHandleTimerCallback_EnableSkillFailure_TestNegative``
     - Verify that `VCVSKHandleTimerCallback` handles skill enablement failure due to HTTP initialization.
       `HTTPCLIENT_API_Initialise()` returns `NOT_OK` during skill enablement.
     - No specific return value (void function), but internal state should reflect failure.
   * - 3
     - ``VCVSKEnableSkill_MemoryAllocation_TestNegative``
     - Verify that `VCVSKEnableSkill` handles memory allocation failure.
       `SYSTEMUTIL_Malloc()` fails during the enablement process.
     - `VC_STATUS_FAILED`, `VC_VSK_SESSION_STATE_OUTH_TOKEN_API_FAILED`
   * - 4
     - ``VCVSKEnableSkill_MemoryAllocForRequestInfoUrl_Test_Negative``
     - Verify that `VCVSKEnableSkill` handles memory allocation failure for the request URL.
       `SYSTEMUTIL_Malloc()` fails when allocating memory for `request_info->url`.
     - `VC_STATUS_FAILED`, `VC_VSK_SESSION_STATE_OUTH_TOKEN_API_FAILED`
   * - 5
     - ``VCVSKEnableSkill_HTTPCLIENT_APISendAsyncRequest_TestNegative``
     - Verify that `VCVSKEnableSkill` handles `HTTPCLIENT_API_SendAsyncRequest()` failure.
       `HTTPCLIENT_API_SendAsyncRequest()` returns `NOT_OK`.
     - `VC_STATUS_FAILED`, `VC_VSK_SESSION_STATE_OUTH_TOKEN_API_FAILED`
   * - 6
     - ``VCVSKEnableSkill_TestPositiveAndNegative``
     - Verify successful skill enablement and subsequent failure when called again.
       First call succeeds, second call (while in progress) fails.
     - `VC_STATUS_SUCCESS` (first call), `VC_STATUS_FAILED` (second call)
   * - 7
     - ``VCVSKEnableSkill_TransitionToEnableSKill_APIInProgress_TestPositive``
     - Verify state transition to `VC_VSK_SESSION_STATE_ENABLESKILL_API_IN_PROGRESS`.
       Transition from `VC_VSK_SESSION_STATE_ENABLESKILL_API_FAILED` to `VC_VSK_SESSION_STATE_ENABLESKILL_API_IN_PROGRESS` via `VCVSKHandleHTTPResponse`.
     - `VC_STATUS_SUCCESS`, `VC_VSK_SESSION_STATE_ENABLESKILL_API_IN_PROGRESS`
   * - 8
     - ``VCVSKHandleHTTPResponse_ParseJson_TestNegative``
     - Verify that `VCVSKHandleHTTPResponse` handles JSON parsing failure.
       `SYSTEMUTIL_JSON_Parse()` returns `NOT_OK`.
     - `VC_VSK_SESSION_STATE_OUTH_TOKEN_API_FAILED`
   * - 9
     - ``VCVSKHandleHTTPResponse_RequestType_TestNegative``
     - Verify that `VCVSKHandleHTTPResponse` handles an invalid HTTP request type.
       HTTP request type is `VC_VSK_HTTP_REQUEST_TYPE_NONE`.
     - `VC_VSK_SESSION_STATE_OUTH_TOKEN_API_FAILED`
   * - 10
     - ``VCVSKHandleHTTPResponse_TestPositive``
     - Verify successful execution of `VCVSKHandleHTTPResponse`.
       Valid HTTP response is received.
     - No specific return value (void function), but internal state should reflect success.
   * - 11
     - ``VCVSKHandleHTTPResponse_NullPayload_TestNegative``
     - Verify that `VCVSKHandleHTTPResponse` handles a `NULL` payload.
       `NULL` payload is provided.
     - Expected crash (`EXPECT_DEATH`)
   * - 12
     - ``VCVSKHandleHTTPResponse_NullRequestInfo_TestNegative``
     - Verify that `VCVSKHandleHTTPResponse` handles a `NULL` `request_info`.
       `NULL` `request_info` is provided.
     - Expected crash (`EXPECT_DEATH`)
   * - 13
     - ``VCVSKDisableSkill_HTTPInitFailure_TestNegative``
     - Verify that `VCVSKDisableSkill` handles `HTTPCLIENT_API_Initialise()` failure.
       `HTTPCLIENT_API_Initialise()` returns `NOT_OK`.
     - `VC_STATUS_FAILED`, `VC_VSK_SESSION_STATE_DISABLESKILL_API_FAILED`
   * - 14
     - ``VCVSKDisableSkill_AllocFailure_TestNegative``
     - Verify that `VCVSKDisableSkill` handles memory allocation failure.
       `SYSTEMUTIL_Malloc()` fails during disablement.
     - `VC_STATUS_FAILED`, `VC_VSK_SESSION_STATE_DISABLESKILL_API_FAILED`
   * - 15
     - ``VCVSKDisableSkillSkill_CreateHttpHeader_TestNegative``
     - Verify that `VCVSKDisableSkill` handles `create_http_header` failure.
       `create_http_header` returns `NOT_OK`.
     - `VC_VSK_SESSION_STATE_DISABLESKILL_API_IN_PROGRESS`
   * - 16
     - ``VCVSKDisableSkillTest_AddHttpPayload_TestNegative``
     - Verify that `VCVSKDisableSkill` handles `add_http_header` failure.
       `add_http_header` returns `NOT_OK`.
     - `VC_STATUS_FAILED`, `VC_VSK_SESSION_STATE_DISABLESKILL_API_FAILED`
   * - 17
     - ``VCVSKDisableSkillTest_HTTPCLIENT_APISendAsyncRequest_TestNegative``
     - Verify that `VCVSKDisableSkill` handles `HTTPCLIENT_API_SendAsyncRequest()` failure.
       `HTTPCLIENT_API_SendAsyncRequest()` returns `NOT_OK`.
     - `VC_STATUS_FAILED`, `VC_VSK_SESSION_STATE_DISABLESKILL_API_FAILED`
   * - 18
     - ``VCVSKDisableSkill_TestPositive``
     - Verify successful execution of `VCVSKDisableSkill`.
       Valid disable request is processed.
     - `VC_STATUS_SUCCESS`, `VC_VSK_SESSION_STATE_DISABLESKILL_API_IN_PROGRESS`
   * - 19
     - ``VCVSKEnableSkill_UnhandledState_TestNegative``
     - Verify that `VCVSKEnableSkill` handles an unhandled state.
       Called while in `DISABLESKILL_API_IN_PROGRESS` state.
     - `VC_STATUS_FAILED`
   * - 20
     - ``VCVSKHandleHTTPResponse_TransitionToNoneState_TestPositive``
     - Verify state transition to `NONE` from `DISABLESKILL_API_IN_PROGRESS`.
       Successful disable operation.
     - `VC_VSK_SESSION_STATE_NONE`
   * - 21
     - ``VCVSKEnableSkill_TransitionToOuthTokenApiInProgress_TestPositive``
     - Verify state transition to `OUTH_TOKEN_API_IN_PROGRESS`.
       Successful start of the OAuth token API process.
     - `VC_STATUS_SUCCESS`, `VC_VSK_SESSION_STATE_OUTH_TOKEN_API_IN_PROGRESS`
   * - 22
     - ``VCVSKHandleHTTPResponse_TransitionToEnableSkillApiInProgress_TestPositive``
     - Verify state transition to `ENABLESKILL_API_IN_PROGRESS`.
       Successful transition to the skill enablement API process.
     - `VC_VSK_SESSION_STATE_ENABLESKILL_API_IN_PROGRESS`
   * - 23
     - ``VCVSKHandleHTTPResponse_TransitionToEnableSkillApiSuccess_TestPositive``
     - Verify state transition to `ENABLESKILL_API_SUCCESS`.
       Successful skill enablement.
     - `VC_VSK_SESSION_STATE_ENABLESKILL_API_SUCCESS`
   * - 24
     - ``VCVSKHandleHTTPResponse_TransitionToNoneState_AfterDisableSkill_TestPositive``
     - Verify state transition to `NONE` after skill disablement.
       Successful skill disablement.
     - `VC_VSK_SESSION_STATE_NONE`
   * - 25
     - ``VCVSKHandleHTTPResponse_AccessTokenParsing_TestNegative``
     - Verify handling of missing access token in the payload.
       Access token is not present in the JSON payload.
     - `VC_VSK_SESSION_STATE_OUTH_TOKEN_API_FAILED`
   * - 26
     - ``VCVSKHandleHTTPResponse_MemoryAllocForAccessToken_TestNegative``
     - Verify handling of memory allocation failure for the access token.
       `SYSTEMUTIL_Malloc()` fails when allocating memory for `access_token`.
     - `VC_VSK_SESSION_STATE_OUTH_TOKEN_API_FAILED`
   * - 27
     - ``VCVSKHandleHTTPResponse_RedirectUriParsing_TestNegative``
     - Verify handling of missing redirect URI in the payload.
       Redirect URI is not present in the JSON payload.
     - `VC_VSK_SESSION_STATE_OUTH_TOKEN_API_FAILED`
   * - 28
     - ``VCVSKHandleHTTPResponse_MemoryAllocForRedirectUri_TestNegative``
     - Verify handling of memory allocation failure for the redirect URI.
       `SYSTEMUTIL_Malloc()` fails when allocating memory for `redirect_uri`.
     - `VC_VSK_SESSION_STATE_OUTH_TOKEN_API_FAILED`
   * - 29
     - ``VCVSKHandleHTTPResponse_VerificationCodeParsing_TestNegative``
     - Verify handling of missing verification code in the payload.
       Verification code is not present in the JSON payload.
     - `VC_VSK_SESSION_STATE_OUTH_TOKEN_API_FAILED`
   * - 30
     - ``VCVSKHandleHTTPResponse_MemoryAllocForVerificationCode_TestNegative``
     - Verify handling of memory allocation failure for the verification code.
       `SYSTEMUTIL_Malloc()` fails when allocating memory for `verification_code`.
     - `VC_VSK_SESSION_STATE_OUTH_TOKEN_API_FAILED`
   * - 31
     - ``VCVSKRegisterWithRNC_TestPositive``
     - Verify successful registration with RNC.
       `RNC_MQTT_Register()` succeeds.
     - `RNC_MQTT_SUCCESS`
   * - 32
     - ``VCVSKRegisterWithRNC_TestNegative``
     - Verify handling of registration failure with RNC.
       `RNC_MQTT_Register()` fails.
     - `RNC_MQTT_ERROR`
   * - 33
     - ``VCVSKSetAccessToken_ValidToken_TestPositive``
     - Verify setting a valid access token.
       A valid access token is provided.
     - `VC_STATUS_SUCCESS`
   * - 34
     - ``VCVSKSetAccessToken_EmptyToken_TestPositive``
     - Verify setting an empty access token.
       An empty access token is provided.
     - `VC_STATUS_SUCCESS`
   * - 35
     - ``VCVSKSetAccessToken_MaximumLengthToken_TestPositive``
     - Verify setting an access token at maximum length (2048 bytes).
       A token of exactly VSK_ACESSKEY_STR_MAX_LENGTH (2048) bytes is provided.
     - `VC_STATUS_SUCCESS`
   * - 36
     - ``VCVSKSetAccessToken_BoundaryLengthToken_TestPositive``
     - Verify setting an access token at boundary length (2047 bytes).
       A token of VSK_ACESSKEY_STR_MAX_LENGTH - 1 (2047) bytes is provided.
     - `VC_STATUS_SUCCESS`
   * - 37
     - ``VCVSKSetAccessToken_ZeroLength_TestNegative``
     - Verify handling of zero length parameter.
       Valid token pointer with zero length parameter is provided.
     - `VC_STATUS_SUCCESS` (function does not validate zero length)
   * - 38
     - ``VCVSKSetAccessToken_MismatchedLength_TestNegative``
     - Verify handling of mismatched length parameter.
       Short token with larger length parameter is provided.
     - `VC_STATUS_SUCCESS` (documents current behavior with mismatched parameters)
   * - 39
     - ``VCVSKSetAccessToken_SpecialCharacters_TestPositive``
     - Verify setting a token containing special characters (excluding '%').
       Token with special characters (excluding format specifiers) is provided.
     - `VC_STATUS_SUCCESS`
   * - 40
     - ``VCVSKHandleMQTTNotificationNullPayloadTestPositive``
     - Verify handling of a `NULL` MQTT notification payload.
       `NULL` payload is received.
     - No specific return value (void function), but internal state should reflect success.
   * - 41
     - ``VCVSKHandleMQTTNotification_VWS_CtxGetTestNegative``
     - Verify handling of `VWS_ctxGet()` failure.
       `VWS_ctxGet()` returns `NULL`.
     - No specific return value (void function), but internal state should reflect failure.
   * - 42
     - ``VCVSKHandleMQTTNotificationJsonParseTestNegative``
     - Verify handling of JSON parsing failure in MQTT notifications.
       `SYSTEMUTIL_JSON_Parse()` returns `NOT_OK`.
     - No specific return value (void function), but internal state should reflect failure.
   * - 43
     - ``VCVSKHandleMQTTNotificationVoiceActionNotFoundInPayloadTestNegative``
     - Verify handling of missing voice action in the MQTT payload.
       Voice action is not found in the JSON payload.
     - No specific return value (void function), but internal state should reflect failure.
   * - 44
     - ``VCVSKHandleMQTTNotificationMissingSourceInPyldTestNegative``
     - Verify handling of missing source in the MQTT payload.
       Source is not found in the JSON payload.
     - No specific return value (void function), but internal state should reflect failure.
   * - 45
     - ``VCVSKHandleMQTTNotificationMissingNameInPyloadTestNegative``
     - Verify handling of missing "name" in the MQTT payload.
       "name" is not found in the JSON payload.
     - No specific return value (void function), but internal state should reflect failure.
   * - 46-51
     - ``VCVSKHandleMQTTNotification_MQTTStatusPayloadTest`` (Parameterized)
     - Verify handling of various MQTT status payloads.
       Different status payloads are received.
     - Various return values and state changes depending on the payload.
   * - 52-53
     - ``VCVSKHandleMQTTNotificationPowerControllerSourcePyldTest`` (Parameterized)
     - Verify handling of PowerController payloads (TurnOn, TurnOff).
       TurnOn and TurnOff commands are received.
     - No specific return value (void function), but internal state and HDI key events should be correct.
   * - 54
     - ``VCVSKHandleMQTTNotification_ENGAPISysGetSTBOpertingModeFailTestNegative``
     - Verify handling of `ENGAPISystemGetSTBOpertingMode()` failure.
       `ENGAPISystemGetSTBOpertingMode()` returns `NOT_OK`.
     - No specific return value (void function), but internal state should reflect failure.
   * - 55-59
     - ``VCVSKHandleMQTTNotificationPlybckControllerSourcePyldTestPositive`` (Parameterized)
     - Verify handling of PlaybackController payloads (FF, Rewind, Pause, Stop, REWIND).
       Different playback commands are received.
     - No specific return value (void function), but internal state and HDI key events should be correct.
   * - 60
     - ``VCVSKHandleMQTTNotificationPlybkControllerPlayPyldTestPositive``
     - Verify handling of PlaybackController Play payload.
       Play command is received.
     - No specific return value (void function), but internal state and HDI key events should be correct.
   * - 61
     - ``VCVSKHandleMQTTNotificationSpeakerNoPyldObjectTestNegative``
     - Verify handling of missing payload object for Alexa.Speaker.
       Payload object for Alexa.Speaker is missing.
     - No specific return value (void function), but internal state should reflect failure.
   * - 62
     - ``VCVSKHandleMQTTNotificationSpeakerPyldObjectEmptyTestNegative``
     - Verify handling of an empty payload object for Alexa.Speaker.
       Payload object for Alexa.Speaker is empty.
     - No specific return value (void function), but internal state should reflect failure.
   * - 63
     - ``VCVSKHandleMQTTNotificationSpeakerMuteFalsePyldTestPositive``
     - Verify handling of SetMute with `mute=false`.
       SetMute command with `mute=false` is received.
     - No specific return value (void function), but internal state should reflect success.
   * - 64
     - ``VCVSKHandleMQTTNotificationSpeakerMuteTruePyldTestPositive``
     - Verify handling of SetMute with `mute=true`.
       SetMute command with `mute=true` is received.
     - No specific return value (void function), but internal state and HDI key events should be correct.
   * - 65
     - ``VCVSKHandleMQTTNotificationSpeaker_STBMuteTruePlydTest_2_Positive``
     - Verify handling of SetMute with `mute=true` when STB is already muted.
       SetMute command with `mute=true` is received, and STB is already muted.
     - No specific return value (void function), but internal state should reflect success.
   * - 66-67
     - ``VCVSKHandleMQTTNotificationSpeakerPyldTestPositive`` (Parameterized)
     - Verify handling of Speaker payloads (SetVolume, AdjustVolume).
       SetVolume and AdjustVolume commands are received.
     - No specific return value (void function), but internal state and JSON output should be correct.
   * - 68-76
     - ``VCVSKHandleMQTTNotificationKeypdControllerPyldTestPositive`` (Parameterized)
     - Verify handling of KeypadController payloads (various keystrokes).
       Different keystroke commands are received.
     - No specific return value (void function), but internal state and HDI key events should be correct.
   * - 77-78
     - ``VCVSKHandleMQTTNotificationChannelControllerPyldTestsSuite`` (Parameterized)
     - Verify handling of ChannelController payloads (handling empty `channelMetadata`).
       ChannelController commands with and without `channelMetadata` are received.
     - No specific return value (void function), but JSON output should reflect correct handling of empty `channelMetadata`.
   * - 79-82
     - ``VCVSKHandleMQTTNotificationLauncherSourcePayloadTestSuite`` (Parameterized)
     - Verify handling of LauncherTarget payloads (Settings, Youtube, error handling).
       Different LauncherTarget commands are received, including error scenarios.
     - No specific return value (void function), but JSON output should be correct, and error scenarios should be handled appropriately.
   * - 83
     - ``VCVSKHandleMQTTNotificationSeekControllerPyldTestPositive``
     - Verify handling of a SeekController payload.
       Seek command is received.
     - No specific return value (void function), but internal state and JSON output should be correct.
   * - 84-85
     - ``VCVSKHandleMQTTNotificationRemoteVideoSourcePlyrPyldTestSuite`` (Parameterized)
     - Verify handling of RemoteVideoPlayer payloads (handling entities and externalIds).
       RemoteVideoPlayer commands with and without entities and externalIds are received.
     - No specific return value (void function), but JSON output should reflect correct handling of entities and externalIds.
   * - 86-88
     - ``HandleMQTTNotificationCallback_TestSuite`` (Parameterized)
     - Verify `VCVSKHandleMQTTNotificationCallback` for different scenarios.
       Success, malloc failure, `VC_PostMsgToVCTask` failure.
     - No specific return value (void function), but internal state should reflect success or failure based on the scenario.
   * - 89-92
     - ``HttpAsyncNotificationCallbackAfterEnableSkillTestSuite`` (Parameterized)
     - Verify `http_async_notification_CB` and `vc_vsk_timer_expiry_callback` after `VCVSKEnableSkill`.
       Success, HTTP failure, `HTTP_API_GetInfo` failure, invalid HTTP response code.
     - Various return values and state changes depending on the scenario.
   * - 93-96
     - ``HttpAsyncNotificationCallbackAfterDisableSkillTestSuite`` (Parameterized)
     - Verify `http_async_notification_CB` and `vc_vsk_timer_expiry_callback` after `VCVSKDisableSkill`.
       Success, HTTP failure, `HTTP_API_GetInfo` failure, invalid HTTP response code.
     - Various return values and state changes depending on the scenario.
   * - 97-99
     - ``HttpWriteCallbackAfterEnableSkillTestSuite`` (Parameterized)
     - Verify `http_write_CB` callback method.
       Success, malloc failure, null request_info.
     - Various return values depending on the scenario.
