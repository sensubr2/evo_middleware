APISVM Test Cases Documentation
===============================

This document provides detailed documentation for the test cases implemented in `apisvmTest.cpp`. It includes descriptions of the test scenarios, use cases, and the expected results for each test case. This documentation is based on the existing test cases and the provided context.

Component Under Test
--------------------

*   **Component:** APISVM (API Service Monitor)
*   **Source File:** `apisvm.c`
*   **Test File:** `apisvmTest.cpp`

Test Suite Overview
-------------------

The test suite for `apisvm` focuses on verifying the correct operation of the API service monitoring logic within the core_4_0/servmon module. This includes:

*   **Service Status Retrieval:** Testing the `APICurrentServiceStatus` function's ability to correctly retrieve the current service status.
*   **Component Status Retrieval:** Validating the `APICurrentComponentStatus` function's ability to retrieve the status of different components (audio, video, subtitles).
*   **IP Handler Invocation:** Testing the `InvokeIPHandlersOnManualTune` function's ability to handle different IP stream types and invoke the appropriate handlers.
*   **Decoding Component Information:** Verifying the `APIGetDecodingComponentsInfo` function's ability to retrieve information about decoding components.
* **Core Connection**: Checking the correct interaction with core connection.
* **Decoder Consumer**: Checking the correct interaction with decoder consumer.
* **Module Enable**: Checking the correct interaction with module enable.
* **Callback**: Checking the correct callback function call.

Test Case Details
-----------------

The following table provides a detailed breakdown of the test cases, their objectives, scenarios covered, and expected outcomes.

.. list-table::
   :widths: 5 30 40 25
   :header-rows: 1

   * - Sr.No.
     - Test Case/Test Suite Name
     - Scenarios covered
     - Expected Result
   * - 1
     - ``APICurrentServiceStatus_ILLEGAL_PARAM_Test_Negative1``
     - Verify `APICurrentServiceStatus` handles `NULL` service pointer.
       `service` is `NULL`.
     - `ILLEGAL_PARAMETER`
   * - 2
     - ``APICurrentServiceStatus_ILLEGAL_PARAM_Test_Negative2``
     - Verify `APICurrentServiceStatus` handles `NULL` status pointer.
       `status` is `NULL`.
     - `ILLEGAL_PARAMETER`
   * - 3
     - ``APICurrentServiceStatus_Test_Positive``
     - Verify `APICurrentServiceStatus` with valid inputs.
       Valid `service`, `status`, and `xconnection`.
     - `OK`
   * - 4
     - ``APICurrentComponentStatus_ILLEGAL_PARAM_Test_Negative1``
     - Verify `APICurrentComponentStatus` handles `NULL` service pointer.
       `service` is `NULL`.
     - `ILLEGAL_PARAMETER`
   * - 5
     - ``APICurrentComponentStatus_ILLEGAL_PARAM_Test_Negative2``
     - Verify `APICurrentComponentStatus` handles `NULL` component_status pointer.
       `component_status` is `NULL`.
     - `ILLEGAL_PARAMETER`
   * - 6
     - ``APICurrentComponentStatus_OK_Test_Positive``
     - Verify `APICurrentComponentStatus` with valid inputs.
       Valid `service`, `component_type`, `component_status`, and `xconnection`.
     - `OK`
   * - 7
     - ``APICurrentComponentStatus_XCGetCurrentServiceRef_NOT_OK_Test_Negative``
     - Verify `APICurrentComponentStatus` handles `XCGetCurrentServiceRef` failure.
       `XCGetCurrentServiceRef` returns `NOT_OK`.
     - `ERROR`
   * - 8
     - ``APICurrentComponentStatus_XCGetComponentStatus_NOT_OK_Test_Negative``
     - Verify `APICurrentComponentStatus` handles `XCGetComponentStatus` failure.
       `XCGetComponentStatus` returns `NOT_OK`.
     - `ERROR`
   * - 9
     - ``InvokeIPHandlersOnManualTune_InvalidStreamType_Test_Negative``
     - Verify `InvokeIPHandlersOnManualTune` handles invalid stream type.
       `stream_type` is `IP_STREAM_TYPE_INVALID`.
     - `ERROR`
   * - 10
     - ``InvokeIPHandlersOnManualTune_CMDC_DATA_HandlerError_Test_Negative``
     - Verify `InvokeIPHandlersOnManualTune` handles `IP_STREAM_TYPE_CMDC_DATA`.
       `stream_type` is `IP_STREAM_TYPE_CMDC_DATA`.
     - `ERROR`
   * - 11
     - ``InvokeIPHandlersOnManualTune_SI_DATA_HandlerError_Test_Negative``
     - Verify `InvokeIPHandlersOnManualTune` handles `IP_STREAM_TYPE_SI_DATA`.
       `stream_type` is `IP_STREAM_TYPE_SI_DATA`.
     - `ERROR`
   * - 12
     - ``InvokeIPHandlersOnManualTune_OIG_DATA_HandlerError_Test_Negative``
     - Verify `InvokeIPHandlersOnManualTune` handles `IP_STREAM_TYPE_OIG_DATA`.
       `stream_type` is `IP_STREAM_TYPE_OIG_DATA`.
     - `ERROR`
   * - 13
     - ``APIGetDecodingComponentsInfo_InvalidXConnection_Test_Negative``
     - Verify `APIGetDecodingComponentsInfo` handles invalid `xconnection`.
       `xconnection` is `XCONNECTION_INVALID`.
     - `ILLEGAL_PARAMETER`
   * - 14
     - ``APIGetDecodingComponentsInfo_NullDecInfo_Test_Negative``
     - Verify `APIGetDecodingComponentsInfo` handles `NULL` `dec_info`.
       `dec_info` is `NULL`.
     - `ILLEGAL_PARAMETER`
   * - 15
     - ``APIGetDecodingComponentsInfo_XCGetCoreConnection_Test_Negative``
     - Verify `APIGetDecodingComponentsInfo` handles `XCGetCoreConnection` failure.
       `XCGetCoreConnection` returns `NOT_OK`.
     - `NOT_OK`
   * - 16
     - ``APIGetDecodingComponentsInfo_XCGetDecoderConsumer_Test_Negative``
     - Verify `APIGetDecodingComponentsInfo` handles `XCGetDecoderConsumer` failure.
       `XCGetDecoderConsumer` returns `NULL`.
     - `NOT_OK`
   * - 17
     - ``APISetDigitalAudioOutputPreference_HDMI_PCM_Success_Test_Positive``
     - Verify `APISetDigitalAudioOutputPreference` with HDMI output and PCM preference (without AUTO_EDID_SUPPORT).
       `audio_output` is `DIGITAL_AUDIO_HDMI_OUTPUT`, `audio_preference` is `DIGITAL_AUDIO_FORMAT_DECODED_PCM_PREF`.
     - `OK`
   * - 18
     - ``APISetDigitalAudioOutputPreference_HDMI_AC3_Success_Test_Positive``
     - Verify `APISetDigitalAudioOutputPreference` with HDMI output and AC3 preference (without AUTO_EDID_SUPPORT).
       `audio_output` is `DIGITAL_AUDIO_HDMI_OUTPUT`, `audio_preference` is `DIGITAL_AUDIO_FORMAT_UNDECODED_AC3_PREF`.
     - `OK`
   * - 19
     - ``APISetDigitalAudioOutputPreference_HDMI_AC3Plus_Success_Test_Positive``
     - Verify `APISetDigitalAudioOutputPreference` with HDMI output and AC3 Plus preference (without AUTO_EDID_SUPPORT).
       `audio_output` is `DIGITAL_AUDIO_HDMI_OUTPUT`, `audio_preference` is `DIGITAL_AUDIO_FORMAT_UNDECODED_AC3_PLUS_PREF`.
     - `OK`
   * - 20
     - ``APISetDigitalAudioOutputPreference_HDMI_PCM_AutoEdid_Success_Test_Positive``
     - Verify `APISetDigitalAudioOutputPreference` with HDMI output and PCM preference (with AUTO_EDID_SUPPORT enabled).
       Tests AUTO_EDID path where audio preferences are determined by EDID data. `IsAutoEdidModeEnabled` returns `TRUE`.
     - `OK`
   * - 21
     - ``APISetDigitalAudioOutputPreference_HDMI_InterfaceDisabled_Test_Negative``
     - Verify `APISetDigitalAudioOutputPreference` handles digital audio interface capability disabled.
       `GetDigitalAudioInterfaceCapab` returns `FALSE` and `audio_output` is not `DIGITAL_AUDIO_IEC958_OUTPUT`.
     - `ILLEGAL_FEATURE`
   * - 22
     - ``APISetDigitalAudioOutputPreference_HDMI_InvalidPreference_Test_Negative``
     - Verify `APISetDigitalAudioOutputPreference` handles invalid audio preference.
       `audio_preference` is set to an invalid value (99) not in the valid range (PCM, AC3, AC3_PLUS).
     - `ILLEGAL_PARAMETER`
   * - 23
     - ``APISetDigitalAudioOutputPreference_InvalidOutput_Test_Negative``
     - Verify `APISetDigitalAudioOutputPreference` handles invalid audio output type.
       `audio_output` is set to an invalid value (99) not in the valid output type range.
     - `ILLEGAL_PARAMETER`
