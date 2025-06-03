Component Control (compctrl) Test Cases Documentation
=====================================================

This document provides detailed documentation for the test cases implemented in `compctrlTest.cpp`. It includes descriptions of the test scenarios, use cases, and the expected results for each test case. This documentation is based on the existing test cases and the provided context.

Component Under Test
--------------------

*   **Component:** Component Control (compctrl)
*   **Source File:** `compctrl.c`
*   **Test File:** `compctrlTest.cpp`

Test Suite Overview
-------------------

The test suite for `compctrl` focuses on verifying the correct operation of the component control logic within the core_4_0/servmon module. This includes:

*   **Component Selection:** Testing the `ActionSelectComponent` function's ability to correctly select and configure audio, video, and subtitle components.
*   **Component Enablement:** Validating the `EnableComponent` function's ability to enable components and manage their states.
*   **CA System Management:** Testing the `UpdateCaSystem` and `DisableCaSystem` functions for managing the Conditional Access (CA) system.
*   **Language Handling:** Verifying the `EnquireCurrentLanguage` function's ability to retrieve and handle language preferences for audio and subtitle components.
*   **Audio Type Handling:** Testing the `EnquireCurrentAudioType` function's ability to determine the current audio type.
*   **Timeout Handling:** Validating the `ActionControlTimeout` function's ability to handle component control timeouts.
*   **Audio Resource Management:** Testing the `ActionAudioResourceRelease` and `ActionAudioResourceReacquire` functions for releasing and reacquiring audio resources.
* **Core Connection**: Checking the correct interaction with core connection.
* **Decoder Consumer**: Checking the correct interaction with decoder consumer.
* **Module Enable**: Checking the correct interaction with module enable.
* **Callback**: Checking the correct callback function call.
* **Audio Output**: Checking the correct audio output.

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
     - ``ActionSelectComponent_XCGetCoreConnection_Test_Negative``
     - Verify handling of `XCGetCoreConnection` failure.
       `XCGetCoreConnection` returns `NOT_OK`.
     - `NOT_OK`
   * - 2
     - ``ActionSelectComponent_XCGetCoreConnection_Test_Positive``
     - Verify `ActionSelectComponent` with `XC_PENDING` state.
       `XCGetCoreConnection` returns `OK`, `pcc->state` is `XC_PENDING`, `XCGetDecoderConsumer` is called.
     - `NOT_OK`
   * - 3
     - ``ActionSelectComponent_ExtractComponentType_Test_Negative``
     - Verify handling of `ExtractComponentType` failure.
       `XCGetCoreConnection` returns `OK`, `pcc->state` is `XC_CONFIGURED`, `ExtractComponentType` returns `NOT_OK`.
     - `NOT_OK`
   * - 4
     - ``ActionSelectComponent_GetContextByXconnection_Test_Negative``
     - Verify handling of `CONTEXT_GetContextByXconnection` failure.
       `XCGetCoreConnection` returns `OK`, `pcc->state` is `XC_CONFIGURED`, `ExtractComponentType` returns `OK`, `CONTEXT_GetContextByXconnection` returns `NOT_OK`.
     - `NOT_OK`
   * - 5
     - ``ActionSelectComponent_IsModuleEnabled_Test_Positive``
     - Verify `ActionSelectComponent` with module disabled.
       `XCGetCoreConnection` returns `OK`, `pcc->state` is `XC_CONFIGURED`, `CONTEXT_GetContextByXconnection` returns `OK`, `IsModuleEnabled` returns `FALSE`.
     - `OK`
   * - 6
     - ``ActionSelectComponent_IsModuleEnabled_callback_Test_Positive``
     - Verify `ActionSelectComponent` with module enabled and callback.
       `XCGetCoreConnection` returns `OK`, `pcc->state` is `XC_CONFIGURED`, `CONTEXT_GetContextByXconnection` returns `OK`, `IsModuleEnabled` returns `TRUE`, `UpdatePid` callback is called.
     - `OK`
   * - 7
     - ``EnableComponent_XCGetCoreConnection_Test_Negative``
     - Verify handling of `XCGetCoreConnection` failure in `EnableComponent`.
       `XCGetCoreConnection` returns `NOT_OK`.
     - No specific return value (void function).
   * - 8
     - ``EnableComponent_XCGetCoreConnection_Test_Positive``
     - Verify `EnableComponent` with `XC_ESTABLISHED` state.
       `XCGetCoreConnection` returns `OK`, `pcc->state` is `XC_ESTABLISHED`.
     - No specific return value (void function).
   * - 9
     - ``EnableComponent_For_Loop_Test_Positive``
     - Verify `EnableComponent` with `XC_RUNNING` state and loop.
       `XCGetCoreConnection` returns `OK`, `pcc->state` is `XC_RUNNING`, `GetCurrentServiceId` and `XCGetDecoderConsumer` are called.
     - No specific return value (void function).
   * - 10
     - ``EnableComponent_For_Loop_CallBack_Test_Positive``
     - Verify `EnableComponent` with `CT_VIDEO` and callback.
       `XCGetCoreConnection` returns `OK`, `pcc->state` is `XC_RUNNING`, `GetCurrentServiceId` is called, `XCGetDecoderConsumer` is called, `UpdatePid` callback is called.
     - No specific return value (void function).
   * - 11
     - ``EnableComponent_For_Loop_CT_END_Positive``
     - Verify `EnableComponent` with `CT_END` and loop.
       `XCGetCoreConnection` returns `OK`, `pcc->state` is `XC_RUNNING`, `GetCurrentServiceId` is called, `XCGetDecoderConsumer` is called.
     - No specific return value (void function).
   * - 12
     - ``UpdateCaSystem_Test_Positive``
     - Verify `UpdateCaSystem` with successful CA service enablement.
       `ActionEnableCaService` returns `OK`.
     - No specific return value (void function).
   * - 13
     - ``UpdateCaSystem_Test_Negative``
     - Verify `UpdateCaSystem` with failed CA service enablement.
       `ActionEnableCaService` returns `NOT_OK`.
     - No specific return value (void function).
   * - 14
     - ``DisableCaSystem_Test_Positive``
     - Verify `DisableCaSystem` with successful CA service disablement.
       `OSQEasyPost` returns `OK`.
     - No specific return value (void function).
   * - 15
     - ``DisableCaSystem_Test_Negative``
     - Verify `DisableCaSystem` with failed CA service disablement.
       `OSQEasyPost` returns `NOT_OK`.
     - No specific return value (void function).
   * - 16
     - ``EnquireCurrentLanguage_AudioComponent_NoLanguageData``
     - Verify `EnquireCurrentLanguage` for audio with no language data.
       Audio component, no language data.
     - `NOT_OK`
   * - 17
     - ``EnquireCurrentLanguage_SubtitleComponent_NoLanguageData``
     - Verify `EnquireCurrentLanguage` for subtitles with no language data.
       Subtitle component, no language data.
     - `NOT_OK`
   * - 18
     - ``EnquireCurrentLanguage_AudioComponent_DefaultLanguage``
     - Verify `EnquireCurrentLanguage` for audio with default language.
       Audio component, default language data.
     - `OK`, `preference` and `language` are set correctly.
   * - 19
     - ``EnquireCurrentLanguage_SubtitleComponent_DefaultLanguage``
     - Verify `EnquireCurrentLanguage` for subtitles with default language.
       Subtitle component, default language data.
     - `OK`, `preference` and `language` are set correctly.
   * - 20
     - ``EnquireCurrentLanguage_AudioComponent_EmptyLanguage``
     - Verify `EnquireCurrentLanguage` for audio with empty language.
       Audio component, empty language data.
     - `OK`, `preference` and `language` are set correctly.
   * - 21
     - ``EnquireCurrentLanguage_SubtitleComponent_EmptyLanguage``
     - Verify `EnquireCurrentLanguage` for subtitles with empty language.
       Subtitle component, empty language data.
     - `OK`, `preference` and `language` are set correctly.
   * - 22
     - ``EnquireCurrentLanguage_AudioComponent_SpecificLanguage``
     - Verify `EnquireCurrentLanguage` for audio with specific language.
       Audio component, specific language data.
     - `OK`, `preference` and `language` are set correctly.
   * - 23
     - ``EnquireCurrentLanguage_SubtitleComponent_SpecificLanguage``
     - Verify `EnquireCurrentLanguage` for subtitles with specific language.
       Subtitle component, specific language data.
     - `OK`, `preference` and `language` are set correctly.
   * - 24
     - ``EnquireCurrentAudioType_SearchPmtForCurrentAudioInfo_Test_Negative``
     - Verify `EnquireCurrentAudioType` with `SearchPmtForCurrentAudioInfo` failure.
       `SearchPmtForCurrentAudioInfo` returns `NOT_OK`.
     - `NOT_OK`
   * - 25
     - ``EnquireCurrentAudioType_SearchPmtForCurrentAudioInfo_Test_Positive``
     - Verify `EnquireCurrentAudioType` with successful audio type retrieval.
       `SearchPmtForCurrentAudioInfo` returns `OK`.
     - `OK`, `audio_type` is set correctly.
   * - 26
     - ``EnquireCurrentAudioType_SelfNotRunning_Test_Negative``
     - Verify `EnquireCurrentAudioType` with component not running.
       `self.running_status` is `CS_NOT_RUNNING`.
     - `NOT_OK`
   * - 27
     - ``EnquireCurrentAudioType_SelfRunning_Test_Positive``
     - Verify `EnquireCurrentAudioType` with component running.
       `self.running_status` is `CS_RUNNING`, `SearchPmtForCurrentAudioInfo` returns `OK`.
     - `OK`, `audio_type` is set correctly.
   * - 28
     - ``ActionControlTimeout_TimerIdNotFound_Test_Negative``
     - Verify `ActionControlTimeout` with invalid timer ID.
       Timer ID not found.
     - `NOT_OK`
   * - 29
     - ``ActionControlTimeout_TimerIdFound_Test_Negative``
     - Verify `ActionControlTimeout` with valid timer ID and core connection failure.
       Timer ID found, `XCGetCoreConnection` returns `NOT_OK`.
     - `NOT_OK`
   * - 30
     - ``ActionControlTimeout_CoreConnectionNotOK_Test_Negative``
     - Verify `ActionControlTimeout` with core connection failure.
       `XCGetCoreConnection` returns `NOT_OK`.
     - `NOT_OK`
   * - 31
     - ``ActionControlTimeout_ComponentStateWaitingRunning_Test_Positive``
     - Verify `ActionControlTimeout` with component in `CS_WAITING_RUNNING`.
       Component state is `CS_WAITING_RUNNING`, `XCGetCoreConnection` returns `OK`.
     - `OK`, component state changes to `CS_RUNNING_TIMEOUT`.
   * - 32
     - ``ActionControlTimeout_ComponentStateNotWaitingRunning_Test_Positive``
     - Verify `ActionControlTimeout` with component not in `CS_WAITING_RUNNING`.
       Component state is not `CS_WAITING_RUNNING`.
     - `NOT_OK`
   * - 33
     - ``ActionAudioResourceReleaseAndReacquire_DisableAndEnableComponentTestPositive``
     - Verify `ActionAudioResourceRelease` and `ActionAudioResourceReacquire` with component disable and enable.
       `IsAllMediaDevicesClosed` returns `FALSE`, `XCGetAudioDecoderXconnection` returns valid connection, `CONTEXT_GetContextByXconnection` returns `OK`, `XCGetCoreConnection` returns `OK`, `XCGetDecoderConsumer` returns valid consumer, `DisablePid` is called, `HDIReaquireAudioResources` returns `OK`, `XCGetXconnType` returns `OK`, `GetCurrentServiceId` is called, `UpdatePid` is called, `ActionEnableCaService` returns `OK`.
     - `OK` for both `ActionAudioResourceRelease` and `ActionAudioResourceReacquire`.
   * - 34
     - ``ActionAudioResourceReleaseAndReacquire_TestPositive``
     - Verify `ActionAudioResourceRelease` and `ActionAudioResourceReacquire` with successful audio resource management.
       `IsAllMediaDevicesClosed` returns `FALSE`, `XCGetAudioDecoderXconnection` returns valid connection, `CONTEXT_GetContextByXconnection` returns `OK`, `XCGetCoreConnection` returns `OK`, `HDIReleaseAudioResources` returns `OK`, `HDIReaquireAudioResources` returns `OK`, `XCGetXconnType` returns `OK`, `GetCurrentServiceId` is called, `XCGetDecoderConsumer` is called, `HDISetDigitalAudioSourceXt` is called.
     - `OK` for both `ActionAudioResourceRelease` and `ActionAudioResourceReacquire`.
   * - 35
     - ``ActionAudioResourceReleaseAndReacquire_ReacquireFailedTestNegative``
     - Verify `ActionAudioResourceReacquire` with resource reacquisition failure.
       `IsAllMediaDevicesClosed` returns `FALSE`, `XCGetAudioDecoderXconnection` returns valid connection, `CONTEXT_GetContextByXconnection` returns `OK`, `HDIReaquireAudioResources` returns `NOT_OK`.
     - `OK` for `ActionAudioResourceRelease`, `NOT_OK` for `ActionAudioResourceReacquire`.
   * - 36
     - ``ActionAudioResourceReleaseAndReacquire_AudioOutputChangeTestPositive``
     - Verify `ActionAudioResourceRelease` and `ActionAudioResourceReacquire` with audio output change.
       `IsAllMediaDevicesClosed` returns `FALSE`, `XCGetAudioDecoderXconnection` returns valid connection, `CONTEXT_GetContextByXconnection` returns `OK`, `HDIReleaseAudioResources` returns `OK`, `HDIReaquireAudioResources` returns `OK`, `HDISetDigitalAudioSourceXt` is called.
     - `OK` for both `ActionAudioResourceRelease` and `ActionAudioResourceReacquire`.
   * - 37
     - ``ActionAudioResourceRelease_ContextRetrievalTestNegative``
     - Verify `ActionAudioResourceRelease` with context retrieval failure.
       `CONTEXT_GetContextByXconnection` returns `NOT_OK`.
     - `NOT_OK`
   * - 38
     - ``ActionAudioResourceRelease_TestNegative``
     - Verify `ActionAudioResourceRelease` with resource release failure.
       `HDIReleaseAudioResources` returns `NOT_OK`.
     - `NOT_OK`
   * - 39
     - ``ActionAudioResourceReacquire_ContextRetrievalTestNegative``
     - Verify `ActionAudioResourceReacquire` with context retrieval failure.
       `CONTEXT_GetContextByXconnection` returns `NOT_OK`.
     - `NOT_OK`
   * - 40
     - ``ActionAudioResourceRelease_CoreConnectionTestNegative``
     - Verify `ActionAudioResourceRelease` with core connection failure.
       `XCGetCoreConnection` returns `NOT_OK`.
     - `NOT_OK`
   * - 41
     - ``ActionAudioResourceReacquire_AudioDecoderConnectionTestNegative``
     - Verify `ActionAudioResourceReacquire` with invalid audio decoder connection.
       `XCGetAudioDecoderXconnection` returns `XCONNECTION_INVALID`.
     - `OK`
   * - 42
     - ``ActionAudioResourceReleaseAndReacquire_CoreConnectionFailTestNegative``
     - Verify `ActionAudioResourceReacquire` with core connection failure.
       `XCGetCoreConnection` returns `NOT_OK`.
     - `OK`
   * - 43
     - ``ActionAudioResourceRelease_AllMediaDevicesClosedTestPositive``
     - Verify `ActionAudioResourceRelease` when all media devices are closed.
       `IsAllMediaDevicesClosed` returns `TRUE`.
     - `OK`
   * - 44
     - ``ActionAudioResourceReacquire_AllMediaDevicesClosedTestPositive``
     - Verify `ActionAudioResourceReacquire` when all media devices are closed.
       `IsAllMediaDevicesClosed` returns `TRUE`.
     - `OK`
   * - 45
     - ``ActionAudioResourceReacquire_XCGetXconnTypeFailureTestPositive``
     - Verify `ActionAudioResourceReacquire` with `XCGetXconnType` failure.
       `XCGetXconnType` returns `NOT_OK`.
     - `OK`
   * - 46
     - ``ActionAudioResourceReacquire_XconnTypeNetworkFilePlaybackTestPositive``
     - Verify `ActionAudioResourceReacquire` with `XCONNTYPE_NETWORK_FILE_PLAYBACK`.
       `XCGetXconnType` returns `OK` and `XCONNTYPE_NETWORK_FILE_PLAYBACK`.
     - `OK`
   * - 47
     - ``ActionAudioResourceRelease_XCGetAudioDecoderXconnInvalidTestPositive``
     - Verify `ActionAudioResourceRelease` with invalid audio decoder connection.
       `XCGetAudioDecoderXconnection` returns `XCONNECTION_INVALID`.
     - `OK`
