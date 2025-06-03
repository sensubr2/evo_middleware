/*
* Copyright (c) Synamedia Limited 2025
*
* P R O P R I E T A R Y & C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with
* any other associated intellectual property rights are vested in
* Synamedia Limited and may not be used except in accordance with the terms
* of the licence that you have entered into with Synamedia Limited.
* Use of this material without an express license from Synamedia Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
*/
/**
*
*
* @Author - Rohan Alli
* @Created date - 30-04-2025
*
* @brief This file contains the Mocks for shim_audio Platform API's.
It uses Unique class object to handle C to CPP call transition.
*/

#include "shim_audioMock.h"

#ifdef __cplusplus
extern "C" {
#endif

// Below defines are needed as these are defined in other source files and used by shim_audio.c
#ifdef SHIM_CONFIG_SPDIF_CINCH_SUPPORT
int gSPDIFCinchFD = -1;
#endif
#ifdef SHIM_CONFIG_SPDIF_TOSLINK_CINCH_SUPPORT
int f_TOSLINK_CinchFd = -1;
#endif
SHIM_AUDIO_DECODER gAudioDecoder[MAX_NO_AUDIO_DECODER];

HDI_STATUS CORESetAudioLimits(BYTE minVolume, BYTE maxVolume, BOOLEAN bForce)
{
    return (GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>().CORESetAudioLimits(minVolume, maxVolume, bForce));
}

HDI_STATUS SHIM_DIGITAL_OUTLET_Open(char *devName, int *pFd)
{
    return (GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>().SHIM_DIGITAL_OUTLET_Open(devName, pFd));
}

HDI_STATUS SHIM_DIGITAL_OUTLET_Close(int *pFd)
{
    return (GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>().SHIM_DIGITAL_OUTLET_Close(pFd));
}

OS_EVENT* OSSemCreate(USHORT count)
{
    return (GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>().OSSemCreate(count));
}

void OSSemPend(OS_EVENT * pevent, USHORT timeout, UBYTE * err)
{
    (GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>().OSSemPend(pevent, timeout, err));
}

OS_STATUS OSSemPost(OS_EVENT *pevent)
{
    return (GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>().OSSemPost(pevent));
}


#ifdef SPDIF_SUPPORTED
HDI_STATUS SHIMOperateSPDIFFormatter(int iIndex, OPERATING_MODES mode)
{
    return (GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>().SHIMOperateSPDIFFormatter(iIndex, mode));
}

HDI_STATUS SHIMInitializeSPDIF()
{
    return (GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>().SHIMInitializeSPDIF());
}

HDI_STATUS SHIMAttachSPDIFDevice(int iIndex, int decoderNumber)
{
    return (GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>().SHIMAttachSPDIFDevice(iIndex, decoderNumber));
}

HDI_STATUS SHIMSetDigitalAudioLevels(BYTE left_level, BYTE right_level)
{
    return (GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>().SHIMSetDigitalAudioLevels(left_level, right_level));
}

HDI_STATUS SHIMDigitalAudioOutputMuteControl(SHIM_MUTE_STATUS muteStatus)
{
    return (GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>().SHIMDigitalAudioOutputMuteControl(muteStatus));
}
HDI_STATUS SHIMCloseSPDIFDeviceForDevShareMode()
{
    return (GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>().SHIMCloseSPDIFDeviceForDevShareMode());
}

HDI_STATUS SHIMReopenSPDIFDeviceForDevShareMode()
{
    return (GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>().SHIMReopenSPDIFDeviceForDevShareMode());
}
#endif

#ifdef AUDIO_MIXER_SUPPORTED
HDI_STATUS SHIMSetupAudioMixer(int audiomixer)
{
    return (GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>().SHIMSetupAudioMixer(audiomixer));
}

HDI_STATUS SHIMAttachAudioMixer(int audiomixer, char *device)
{
    return (GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>().SHIMAttachAudioMixer(audiomixer, device));
}

HDI_STATUS SHIMDeattachAudioMixer(int audiomixer, char *device)
{
    return (GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>().SHIMDeattachAudioMixer(audiomixer, device));
}

HDI_STATUS SHIMCloseAudioMixerDevice()
{
    return (GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>().SHIMCloseAudioMixerDevice());
}

HDI_STATUS SHIMInitializeAudioMixer()
{
    return (GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>().SHIMInitializeAudioMixer());
}

#endif

#if defined(SHIM_AUDIOCAPTURE_SUPPORTED) || defined(SHIM_FFV_SUPPORTED)
HDI_STATUS SHIMInitAudioCapture()
{
    return (GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>().SHIMInitAudioCapture());
}
#endif

#ifdef SHIM_FFV_SUPPORTED
HDI_STATUS SHIMTerminateAudioCapture()
{
    return (GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>().SHIMTerminateAudioCapture());
}
#endif

HDI_STATUS SHIMGetAudioDecoderName(int decoder, char *name)
{
   return (GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>().SHIMGetAudioDecoderName(decoder, name));
}

HDI_STATUS SHIMCloseAudioDecoderDevice()
{
    return (GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>().SHIMCloseAudioDecoderDevice());
}

HDI_STATUS AudioDecodersInit()
{
    return (GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>().AudioDecodersInit());
}

HDI_STATUS VoOpenAVOutlet(char *devName, int *pFd)
{
    return (GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>().VoOpenAVOutlet(devName, pFd));
}

HDI_STATUS VoCloseAVOutlet(int *pFd)
{
    return (GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>().VoCloseAVOutlet(pFd));
}

HDI_STATUS SHIMSetupAudioOutputDevice(char *devName)
{
    return (GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>().SHIMSetupAudioOutputDevice(devName));
}

#ifdef STEREO_AUDIO_CINCH_SUPPORTED
HDI_STATUS SHIM_STEREO_Cinch_Init()
{
    return (GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>().SHIM_STEREO_Cinch_Init());
}

HDI_STATUS SHIM_STEREO_Cinch_Open()
{
    return (GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>().SHIM_STEREO_Cinch_Open());
}

HDI_STATUS SHIM_STEREO_Cinch_Close()
{
    return (GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>().SHIM_STEREO_Cinch_Close());
}
#endif

#ifdef PCM_PLAYER
HDI_STATUS SHIMGetPcmPlayerName(int pcmNumber, char *name)
{
    return (GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>().SHIMGetPcmPlayerName(pcmNumber, name));
}

HDI_STATUS SHIMClosePCMPlayerDevice()
{
    return (GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>().SHIMClosePCMPlayerDevice());
}
#endif

#ifdef AUDIO_OUT_PUT_SUPPORTED
HDI_STATUS SHIMInitializeAudioOutput()
{
    return (GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>().SHIMInitializeAudioOutput());
}

HDI_STATUS SHIMAttachAudioOutput()
{
    return (GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>().SHIMAttachAudioOutput());
}

HDI_STATUS SHIMOperateAudioOutput(OPERATING_MODES mode)
{
    return (GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>().SHIMOperateAudioOutput(mode));
}

HDI_STATUS SHIMSetAnalogueAudioLevels(BYTE left_level, BYTE right_level)
{
    return (GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>().
        SHIMSetAnalogueAudioLevels(left_level, right_level));
}

SHIM_MUTE_STATUS SHIM_GetAudioOutMuteStatus()
{
    return (GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>().SHIM_GetAudioOutMuteStatus());
}

HDI_STATUS SHIMAnalogueAudioOutputMuteControl(SHIM_MUTE_STATUS muteStatus)
{
    return (GetInstance<HDI_CDI_SHIM_2_0_Shim_AudioMock>().
        SHIMAnalogueAudioOutputMuteControl(muteStatus));
}
#endif

#ifdef __cplusplus
}
#endif
