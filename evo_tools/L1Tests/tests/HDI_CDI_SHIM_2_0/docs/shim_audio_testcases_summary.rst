shim_audioTest.cpp Test Documentation
====================================

This document provides detailed documentation for the test cases implemented in `shim_audioTest.cpp`. It includes descriptions of the test scenarios, use cases, and the expected results for each test case.

Component Under Test
--------------------

*   **Component:** Shim Audio Test
*   **Source File:** `shim_audioTest.cpp`

Test Suite Overview
-------------------

The test suite for `shim_audioTest.cpp` focuses on verifying the correct operation of audio-related functions, including resource management, initialization, and audio control. The tests cover various scenarios, including successful operations, failure handling, and invalid inputs.

Test Case Details
-----------------

The following table provides a detailed breakdown of the test cases, their objectives, scenarios covered, and expected outcomes. Note that some test cases are conditionally compiled based on preprocessor definitions (`ENABLE_AVS_SUPPORT`, `SHIM_CONFIG_DEDICATED_DECODER_MW`, `AUDIO_MIXER_SUPPORTED`, `SPDIF_SUPPORTED`, `SHIM_AUDIOCAPTURE_SUPPORTED`, `SHIM_FFV_SUPPORTED`, `STEREO_AUDIO_CINCH_SUPPORTED`, `AUDIO_OUT_PUT_SUPPORTED`, `PCM_PLAYER`). The table reflects these conditions.

.. list-table::
   :widths: 5 30 40 25
   :header-rows: 1

   * - Sr.No.
     - Test Case/Test Suite Name
     - Scenarios covered
     - Expected Result
   * - 1
     - ``HDIReleaseAudioResourcesTestPositive``
     - Verify successful release and re-acquisition of audio resources.
       `ENABLE_AVS_SUPPORT`, `SHIM_CONFIG_DEDICATED_DECODER_MW`, and `AUDIO_MIXER_SUPPORTED` are defined. `SHIMDeattachAudioMixer` and `SHIMAttachAudioMixer` succeed.
     - `HDIReleaseAudioResources` returns `OK`. `SHIMDeattachAudioMixer` is called with `PRIMARY_AUDIO_MIXER_ID` and the MW decoder device name. `SHIMAttachAudioMixer` is called with `PRIMARY_AUDIO_MIXER_ID` and the external decoder device name.
   * - 2
     - ``HDIReleaseAudioResourcesDeattachAudioMixerFailsTestNegative``
     - Verify handling of `SHIMDeattachAudioMixer` failure.
       `ENABLE_AVS_SUPPORT`, `SHIM_CONFIG_DEDICATED_DECODER_MW`, and `AUDIO_MIXER_SUPPORTED` are defined. `SHIMDeattachAudioMixer` returns `NOT_OK`.
     - `HDIReleaseAudioResources` returns `NOT_OK`. `SHIMDeattachAudioMixer` is called with `PRIMARY_AUDIO_MIXER_ID` and the MW decoder device name. `SHIMAttachAudioMixer` is not called.
   * - 3
     - ``HDIReleaseAudioResourcesAttachAudioMixerFailsTestNegative``
     - Verify handling of `SHIMAttachAudioMixer` failure.
       `ENABLE_AVS_SUPPORT`, `SHIM_CONFIG_DEDICATED_DECODER_MW`, and `AUDIO_MIXER_SUPPORTED` are defined. `SHIMDeattachAudioMixer` returns `OK`, but `SHIMAttachAudioMixer` returns `NOT_OK`.
     - `HDIReleaseAudioResources` returns `NOT_OK`. `SHIMDeattachAudioMixer` is called with `PRIMARY_AUDIO_MIXER_ID` and the MW decoder device name. `SHIMAttachAudioMixer` is called with `PRIMARY_AUDIO_MIXER_ID` and the external decoder device name.
   * - 4
     - ``HDIReaquireAudioResourcesTestPositive``
     - Verify successful re-acquisition of audio resources.
       `ENABLE_AVS_SUPPORT`, `SHIM_CONFIG_DEDICATED_DECODER_MW`, and `AUDIO_MIXER_SUPPORTED` are defined. `SHIMDeattachAudioMixer`, `SHIMGetAudioDecoderName`, and `SHIMAttachAudioMixer` succeed.
     - `HDIReaquireAudioResources` returns `OK`. `SHIMDeattachAudioMixer` is called with `PRIMARY_AUDIO_MIXER_ID` and the external decoder device name. `SHIMGetAudioDecoderName` is called with the MW decoder number and returns the MW decoder device name. `SHIMAttachAudioMixer` is called with `PRIMARY_AUDIO_MIXER_ID` and the MW decoder device name.
   * - 5
     - ``HDIReaquireAudioResourcesDeattachAudioMixerFailTestNegative``
     - Verify handling of `SHIMDeattachAudioMixer` failure during re-acquisition.
       `ENABLE_AVS_SUPPORT`, `SHIM_CONFIG_DEDICATED_DECODER_MW`, and `AUDIO_MIXER_SUPPORTED` are defined. `SHIMDeattachAudioMixer` returns `NOT_OK`.
     - `HDIReaquireAudioResources` returns `NOT_OK`. `SHIMDeattachAudioMixer` is called with `PRIMARY_AUDIO_MIXER_ID` and the external decoder device name. `SHIMGetAudioDecoderName` and `SHIMAttachAudioMixer` are not called.
   * - 6
     - ``HDIReaquireAudioResourcesGetAudioDecoderNameFailTestNegative``
     - Verify handling of `SHIMGetAudioDecoderName` failure during re-acquisition.
       `ENABLE_AVS_SUPPORT`, `SHIM_CONFIG_DEDICATED_DECODER_MW`, and `AUDIO_MIXER_SUPPORTED` are defined. `SHIMDeattachAudioMixer` returns `OK`, but `SHIMGetAudioDecoderName` returns `NOT_OK`.
     - `HDIReaquireAudioResources` returns `NOT_OK`. `SHIMDeattachAudioMixer` is called with `PRIMARY_AUDIO_MIXER_ID` and the external decoder device name. `SHIMGetAudioDecoderName` is called with the MW decoder number. `SHIMAttachAudioMixer` is not called.
   * - 7
     - ``HDIReaquireAudioResourcesAttachAudioMixerFailTestNegative``
     - Verify handling of `SHIMAttachAudioMixer` failure during re-acquisition.
       `ENABLE_AVS_SUPPORT`, `SHIM_CONFIG_DEDICATED_DECODER_MW`, and `AUDIO_MIXER_SUPPORTED` are defined. `SHIMDeattachAudioMixer` and `SHIMGetAudioDecoderName` return `OK`, but `SHIMAttachAudioMixer` returns `NOT_OK`.
     - `HDIReaquireAudioResources` returns `NOT_OK`. `SHIMDeattachAudioMixer` is called with `PRIMARY_AUDIO_MIXER_ID` and the external decoder device name. `SHIMGetAudioDecoderName` is called with the MW decoder number and returns the MW decoder device name. `SHIMAttachAudioMixer` is called with `PRIMARY_AUDIO_MIXER_ID` and the MW decoder device name.
   * - 8
     - ``AOInitSuccessTestPositive``
     - Verify successful initialization of audio output devices. All initialization steps succeed.
     - `AOInit` returns `OK`. `OSSemCreate` is called once, returning a valid semaphore. `OSSemPend` is called once before protected operations. `SHIM_STEREO_Cinch_Init` is called once and returns `OK` (if `STEREO_AUDIO_CINCH_SUPPORTED` is defined). `SHIMInitializeAudioOutput` is called once and returns `OK` (if `AUDIO_OUT_PUT_SUPPORTED` is defined). `CORESetAudioLimits` is called once with expected parameters and returns `OK`. `SHIMInitializeSPDIF`, `SHIMSetupAudioMixer`, and `SHIMInitAudioCapture` are called once and return `OK` (if their respective preprocessor definitions are enabled). `OSSemPost` is called once after protected operations. `gAudioOutSem` is not NULL.
   * - 9
     - ``AOInitSemaphoreCreateFailTestNegative``
     - Verify handling of semaphore creation failure during initialization.
     - `AOInit` returns `NOT_OK`. `OSSemCreate` is called once and returns a null semaphore. `gAudioOutSem` is NULL.
   * - 10
     - ``AOInit_SemaphorePendFailTestNegative``
     - Verify handling of semaphore pend failure.
     - `AOInit` returns `NOT_OK`. `OSSemCreate` succeeds. `OSSemPend` is called once and returns an error. `gAudioOutSem` is not NULL.
   * - 11
     - ``AOInit_CORESetAudioLimitsFailTestPositive``
     - Verify handling of failure when setting audio limits.
     - `AOInit` returns `OK`. `OSSemCreate` succeeds. `OSSemPend` is called once. `SHIM_STEREO_Cinch_Init` is called once and returns `OK` (if `STEREO_AUDIO_CINCH_SUPPORTED` is defined). `SHMInitializeAudioOutput` is called once and returns `OK` (if `AUDIO_OUT_PUT_SUPPORTED` is defined). `CORESetAudioLimits` is called once with expected parameters and returns `NOT_OK`. Other initialization functions may be called depending on preprocessor definitions. `OSSemPost` is called once. `gAudioOutSem` is not NULL.
   * - 12
     - ``AOInit_SHIM_STEREO_Cinch_InitFailTestNegative``
     - Verify handling of `SHIM_STEREO_Cinch_Init` failure.
       `STEREO_AUDIO_CINCH_SUPPORTED` is defined.
     - `AOInit` returns `NOT_OK`. `OSSemCreate` succeeds. `OSSemPend` is called once. `SHIM_STEREO_Cinch_Init` returns `NOT_OK`. Subsequent initialization functions are not called. `OSSemPost` is called once. `gAudioOutSem` is not NULL.
   * - 13
     - ``AOInit_SHMInitializeAudioOutputFailTestNegative``
     - Verify handling of `SHMInitializeAudioOutput` failure.
       `AUDIO_OUT_PUT_SUPPORTED` is defined.
     - `AOInit` returns `NOT_OK`. `OSSemCreate` succeeds. `OSSemPend` is called once. `SHIM_STEREO_Cinch_Init` is called once and returns `OK` (if `STEREO_AUDIO_CINCH_SUPPORTED` is defined). `SHMInitializeAudioOutput` returns `NOT_OK`. Subsequent initialization functions are not called. `OSSemPost` is called once. `gAudioOutSem` is not NULL.
   * - 14
     - ``AOInit_SPDIFInitFailTestNegative``
     - Verify handling of SPDIF initialization failure.
       `SPDIF_SUPPORTED` is defined.
     - `AOInit` returns `NOT_OK`. `OSSemCreate` succeeds. `OSSemPend` is called once. `SHIM_STEREO_Cinch_Init` is called once and returns `OK` (if `STEREO_AUDIO_CINCH_SUPPORTED` is defined). `SHMInitializeAudioOutput` is called once and returns `OK` (if `AUDIO_OUT_PUT_SUPPORTED` is defined). `CORESetAudioLimits` is called once and returns `OK`. `SHIMInitializeSPDIF` returns `NOT_OK`. `SHIMSetupAudioMixer` and `SHIMInitAudioCapture` are not called. `OSSemPost` is called once. `gAudioOutSem` is not NULL.
   * - 15
     - ``AOInitAudioMixerSetupFailTestPositive``
     - Verify handling of audio mixer setup failure.
       `AUDIO_MIXER_SUPPORTED` is defined.
     - `AOInit` returns `OK`. `OSSemCreate` succeeds. `OSSemPend` is called once. `SHIM_STEREO_Cinch_Init` is called once and returns `OK` (if `STEREO_AUDIO_CINCH_SUPPORTED` is defined). `SHMInitializeAudioOutput` is called once and returns `OK` (if `AUDIO_OUT_PUT_SUPPORTED` is defined). `CORESetAudioLimits` is called once and returns `OK`. `SHIMInitializeSPDIF` is called once and returns `OK` (if `SPDIF_SUPPORTED` is defined). `SHIMSetupAudioMixer` is called `SHIM_MAX_NUM_OF_AUDIO_MIXER` times, always returning `NOT_OK`. `SHIMInitAudioCapture` is called once and returns `OK` (if `SHIM_AUDIOCAPTURE_SUPPORTED` or `SHIM_FFV_SUPPORTED` is defined). `OSSemPost` is called once. `gAudioOutSem` is not NULL.
   * - 16
     - ``AOInitAudioCaptureInitFailTestNegative``
     - Verify handling of audio capture initialization failure.
       `SHIM_AUDIOCAPTURE_SUPPORTED` or `SHIM_FFV_SUPPORTED` is defined.
     - `AOInit` returns `NOT_OK`. `OSSemCreate` succeeds. `OSSemPend` is called once. `SHIM_STEREO_Cinch_Init` is called once and returns `OK` (if `STEREO_AUDIO_CINCH_SUPPORTED` is defined). `SHMInitializeAudioOutput` is called once and returns `OK` (if `AUDIO_OUT_PUT_SUPPORTED` is defined). `CORESetAudioLimits` is called once and returns `OK`. `SHIMInitializeSPDIF` is called once and returns `OK` (if `SPDIF_SUPPORTED` is defined). `SHIMSetupAudioMixer` is called `SHIM_MAX_NUM_OF_AUDIO_MIXER` times, always returning `OK` (if `AUDIO_MIXER_SUPPORTED` is defined). `SHIMInitAudioCapture` returns `NOT_OK`. `OSSemPost` is called once. `gAudioOutSem` is not NULL.
   * - 17
     - ``AOInitAlreadyInitializedTestPositive``
     - Verify behavior when `AOInit` is called multiple times.
     - `AOInit` returns `OK` immediately without performing any initialization steps. `gAudioOutSem` is not NULL.
   * - 18
     - ``SHIMAttachAudioDevicesTestPositive``
     - Verify successful attachment of audio devices. All dependent functions succeed.
     - `SHIMAttachAudioDevices` returns `OK`. `OSSemPend` is called once. `SHIMGetAudioDecoderName` and `SHIMAttachAudioMixer` are called once and return `OK` (if `AUDIO_MIXER_SUPPORTED` is defined). `SHIMGetPcmPlayerName` is called once and returns `OK` (if `PCM_PLAYER` is defined). Another `SHIMAttachAudioMixer` call is made and returns `OK` (if `PCM_PLAYER` is defined). `SHIMAttachAudioOutput` is called once and returns `OK` (if `AUDIO_OUT_PUT_SUPPORTED` is defined). `SHIMAttachSPDIFDevice` is called `SHIM_CONFIG_NUM_SPDIF_DEVICES` times and returns `OK` each time (if `SPDIF_SUPPORTED` is defined). `OSSemPost` is called once.
   * - 19
     - ``SHIMAttachAudioDevicesGetDecoderNameFailTestNegative``
     - Verify handling of `SHIMGetAudioDecoderName` failure.
       `AUDIO_MIXER_SUPPORTED` is defined.
     - `SHIMAttachAudioDevices` returns `NOT_OK`. `OSSemPend` is called once. `SHIMGetAudioDecoderName` returns `NOT_OK`. Subsequent attachment functions are not called. `OSSemPost` is called once.
   * - 20
     - ``SHIMAttachAudioDevicesAttachAudioMixerFailTestNegative``
     - Verify handling of `SHIMAttachAudioMixer` failure.
       `AUDIO_MIXER_SUPPORTED` is defined.
     - `SHIMAttachAudioDevices` returns `NOT_OK`. `OSSemPend` is called once. `SHIMGetAudioDecoderName` returns `OK`. `SHIMAttachAudioMixer` returns `NOT_OK`. Subsequent attachment functions are not called. `OSSemPost` is called once.
   * - 21
     - ``SHIMAttachAudioDevicesGetPcmPlayerNameFailTestPositive``
     - Verify handling of `SHIMGetPcmPlayerName` failure.
       `PCM_PLAYER` is defined.
     - `SHIMAttachAudioDevices` returns `OK`. `OSSemPend` is called once. `SHIMGetAudioDecoderName` and `SHIMAttachAudioMixer` are called once and return `OK` (if `AUDIO_MIXER_SUPPORTED` is defined). `SHIMGetPcmPlayerName` returns `NOT_OK`. `SHIMAttachAudioOutput` is called once and returns `OK` (if `AUDIO_OUT_PUT_SUPPORTED` is defined). `SHIMAttachSPDIFDevice` is called `SHIM_CONFIG_NUM_SPDIF_DEVICES` times and returns `OK` each time (if `SPDIF_SUPPORTED` is defined). `OSSemPost` is called once.
   * - 22
     - ``SHIMAttachAudioDevicesAttachAudioOutputFailTestNegative``
     - Verify handling of `SHIMAttachAudioOutput` failure.
       `AUDIO_OUT_PUT_SUPPORTED` is defined.
     - `SHIMAttachAudioDevices` returns `NOT_OK`. `OSSemPend` is called once. `SHIMGetAudioDecoderName` and `SHIMAttachAudioMixer` are called once and return `OK` (if `AUDIO_MIXER_SUPPORTED` is defined). `SHIMGetPcmPlayerName` returns `NOT_OK` (if `PCM_PLAYER` is defined). `SHIMAttachAudioOutput` returns `NOT_OK`. `SHIMAttachSPDIFDevice` is not called. `OSSemPost` is called once.
   * - 23
     - ``SHIMAttachAudioDevicesAttachSPDIFDeviceFailTestNegative``
     - Verify handling of `SHIMAttachSPDIFDevice` failure.
       `SPDIF_SUPPORTED` is defined.
     - `SHIMAttachAudioDevices` returns `NOT_OK`. `OSSemPend` is called once. `SHIMGetAudioDecoderName` and `SHIMAttachAudioMixer` are called once and return `OK` (if `AUDIO_MIXER_SUPPORTED` is defined). `SHIMGetPcmPlayerName` is called once and returns `OK` (if `PCM_PLAYER` is defined). Another `SHIMAttachAudioMixer` call is made and returns `OK` (if `PCM_PLAYER` is defined). `SHIMAttachAudioOutput` is called once and returns `OK` (if `AUDIO_OUT_PUT_SUPPORTED` is defined). `SHIMAttachSPDIFDevice` is called once and returns `NOT_OK`. `OSSemPost` is called once.
   * - 24
     - ``HDISetAudioMute_MuteTestPositive``
     - Verify successful muting of audio output.
     - `HDISetAudioMute` returns `OK`. `OSSemPend` is called once. `SHIM_GetAudioOutMuteStatus` is called once and returns `AUDIO_UN_MUTE` (if `AUDIO_OUT_PUT_SUPPORTED` is defined). `SHIMAnalogueAudioOutputMuteControl` is called once with `AUDIO_MUTE` (if `AUDIO_OUT_PUT_SUPPORTED` is defined). `SHIMDigitalAudioOutputMuteControl` is called once with `AUDIO_MUTE` (if `SPDIF_SUPPORTED` and `SHIM_CONFIG_NO_SPDIF_DIGITAL_MUTE` are defined). `OSSemPost` is called once.
   * - 25
     - ``HDISetAudioMuteUnmuteTestPositive``
     - Verify successful unmuting of audio output.
     - `HDISetAudioMute` returns `OK`. `OSSemPend` is called once. `SHIM_GetAudioOutMuteStatus` is called once and returns `AUDIO_MUTE` (if `AUDIO_OUT_PUT_SUPPORTED` is defined). `SHIMAnalogueAudioOutputMuteControl` is called once with `AUDIO_UN_MUTE` (if `AUDIO_OUT_PUT_SUPPORTED` is defined). `SHIMDigitalAudioOutputMuteControl` is called once with `AUDIO_UN_MUTE` (if `SPDIF_SUPPORTED` and `SHIM_CONFIG_NO_SPDIF_DIGITAL_MUTE` are defined). `OSSemPost` is called once.
   * - 26
     - ``HDISetAudioMuteBothAnlaogAndDigitalMuteFailTestNegative``
     - Verify handling of failures in both analogue and digital mute control.
     - `HDISetAudioMute` returns `NOT_OK`. `OSSemPend` is called once. `SHIM_GetAudioOutMuteStatus` is called once and returns `AUDIO_UN_MUTE` (if `AUDIO_OUT_PUT_SUPPORTED` is defined). `SHIMAnalogueAudioOutputMuteControl` is called once with `AUDIO_MUTE` and returns `NOT_OK` (if `AUDIO_OUT_PUT_SUPPORTED` is defined). `SHIMDigitalAudioOutputMuteControl` is called once with `AUDIO_MUTE` and returns `NOT_OK` (if `SPDIF_SUPPORTED` and `SHIM_CONFIG_NO_SPDIF_DIGITAL_MUTE` are defined). `OSSemPost` is called once.
   * - 27
     - ``HDISetAudioMuteInvalidInputTestNegative``
     - Verify handling of invalid mute input.
     - `HDISetAudioMute` returns `PARAMETER_ERROR`. No other functions are called.