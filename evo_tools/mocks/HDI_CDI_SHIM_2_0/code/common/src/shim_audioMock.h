#ifndef SHIM_AUDIO_MOCK_H
#define SHIM_AUDIO_MOCK_H

#include <gtest/gtest.h>
#include <gmock/gmock.h>

// Compiler flags for mock generation
#ifdef __cplusplus
extern "C" {
#endif

// Include any necessary C-style headers here if needed for the mock functions
#include "ucos.h"
#include <math.h>
#include "shim_output.h"
#include "shim_debug.h"
#include "shim_digitaloutlet.h"
#include "shim_decoder.h"
#include"shim_audioout.h"
#include "hdishim_transcoder.h"
#include "shim_audiodecoder.h"

#define MAX_NO_AUDIO_DECODER 2

// Add below declarations as these are not part of any header files.
extern HDI_STATUS HDIReleaseAudioResources(XCONNECTION xconnection);
extern HDI_STATUS HDIReaquireAudioResources(void);
extern HDI_STATUS SHIMAttachAudioDevices(uint8_t decoderNumber);
extern HDI_STATUS SHIMGetPcmPlayerName(int pcmNumber,char *name);

extern OS_EVENT *gAudioOutSem;
#ifdef __cplusplus
}
#endif
#include "EvoMockBase.h"

using namespace ::testing;

class HDI_CDI_SHIM_2_0_Shim_AudioMock : public EvoModuleMock
{
public:
    virtual ~HDI_CDI_SHIM_2_0_Shim_AudioMock(){}

    // Mock functions for external calls in shim_audio.c
    MOCK_METHOD(HDI_STATUS, CORESetAudioLimits, (BYTE minVolume, BYTE maxVolume, BOOLEAN bForce), ());
    MOCK_METHOD(HDI_STATUS, SHIM_DIGITAL_OUTLET_Open, (char *devName, int *pFd), ());
    MOCK_METHOD(HDI_STATUS, SHIM_DIGITAL_OUTLET_Close, (int *pFd), ());
    //OSSem* functions
    MOCK_METHOD(OS_EVENT*, OSSemCreate, (USHORT count), ());
    MOCK_METHOD(void, OSSemPend, (OS_EVENT * pevent, USHORT timeout, UBYTE * err), ());
    MOCK_METHOD(OS_STATUS, OSSemPost, (OS_EVENT *pevent), ());

#ifdef SPDIF_SUPPORTED
    MOCK_METHOD(HDI_STATUS, SHIMOperateSPDIFFormatter, (int iIndex, OPERATING_MODES mode), ());
    MOCK_METHOD(HDI_STATUS, SHIMInitializeSPDIF, (), ());
    MOCK_METHOD(HDI_STATUS, SHIMAttachSPDIFDevice, (int iIndex, int decoderNumber), ());
    MOCK_METHOD(HDI_STATUS, SHIMSetDigitalAudioLevels, (BYTE left_level, BYTE right_level), ());
    MOCK_METHOD(HDI_STATUS, SHIMDigitalAudioOutputMuteControl, (SHIM_MUTE_STATUS muteStatus), ());
    MOCK_METHOD(HDI_STATUS, SHIMCloseSPDIFDeviceForDevShareMode, (), ());
    MOCK_METHOD(HDI_STATUS, SHIMReopenSPDIFDeviceForDevShareMode, (), ());
#endif
#ifdef AUDIO_MIXER_SUPPORTED
    MOCK_METHOD(HDI_STATUS, SHIMSetupAudioMixer, (int audiomixer), ());
    MOCK_METHOD(HDI_STATUS, SHIMAttachAudioMixer, (int audiomixer, char *device), ());
    MOCK_METHOD(HDI_STATUS, SHIMDeattachAudioMixer, (int audiomixer, char *device), ());
    MOCK_METHOD(HDI_STATUS, SHIMCloseAudioMixerDevice, (), ());
    MOCK_METHOD(HDI_STATUS, SHIMInitializeAudioMixer, (), ());
#endif
#ifdef SHIM_FFV_SUPPORTED
    MOCK_METHOD(HDI_STATUS, SHIMTerminateAudioCapture, (), ());
    MOCK_METHOD(HDI_STATUS,SHIMInitAudioCapture,(),());
#endif
    MOCK_METHOD(HDI_STATUS, SHIMGetAudioDecoderName, (int decoder, char *name), ());
    MOCK_METHOD(HDI_STATUS, SHIMCloseAudioDecoderDevice, (), ());
    MOCK_METHOD(HDI_STATUS, AudioDecodersInit, (), ());
    MOCK_METHOD(HDI_STATUS, VoOpenAVOutlet, (char *devName, int *pFd), ());
    MOCK_METHOD(HDI_STATUS, VoCloseAVOutlet, (int *pFd), ());
    MOCK_METHOD(HDI_STATUS, SHIMSetupAudioOutputDevice, (char *devName), ());
#ifdef STEREO_AUDIO_CINCH_SUPPORTED
    MOCK_METHOD(HDI_STATUS, SHIM_STEREO_Cinch_Init, (), ());
    MOCK_METHOD(HDI_STATUS, SHIM_STEREO_Cinch_Open, (), ());
    MOCK_METHOD(HDI_STATUS, SHIM_STEREO_Cinch_Close, (), ());
#endif
#ifdef PCM_PLAYER
    MOCK_METHOD(HDI_STATUS, SHIMGetPcmPlayerName, (int pcmNumber, char *name), ());
    MOCK_METHOD(HDI_STATUS, SHIMClosePCMPlayerDevice, (), ());
#endif
#ifdef AUDIO_OUT_PUT_SUPPORTED
    MOCK_METHOD(HDI_STATUS, SHIMInitializeAudioOutput, (), ());
    MOCK_METHOD(HDI_STATUS, SHIMAttachAudioOutput, (), ());
    MOCK_METHOD(HDI_STATUS, SHIMOperateAudioOutput, (OPERATING_MODES mode), ());
    MOCK_METHOD(HDI_STATUS, SHIMSetAnalogueAudioLevels, (BYTE left_level, BYTE right_level), ());
    MOCK_METHOD(SHIM_MUTE_STATUS, SHIM_GetAudioOutMuteStatus, (), ());
    MOCK_METHOD(HDI_STATUS, SHIMAnalogueAudioOutputMuteControl, (SHIM_MUTE_STATUS muteStatus), ());
#endif
};

#endif // SHIM_AUDIO_MOCK_H
