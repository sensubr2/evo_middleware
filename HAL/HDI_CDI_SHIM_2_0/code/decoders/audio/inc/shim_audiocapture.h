/*****************************************************************************
*  Copyright (c) 2008  : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  MOR
*  Task/Module Name    :  HDI to CDI Conversion Layer
*  File Name           :  shim_audiomixer.h
*  Author               :
*  Originated          :  1/11/2008
*
*  Description         :  Implementation of Audio Mixer module
*
******************************************************************************
*  Modification History  (Ref. CVS for Modification History)
*  ---------------------------------------------------------------------------
*  $Revision:   1.0  $$Author:                             $$Date:                                    $
*  $Revision:   1.1  $$Author:   Sridhar Gaddam  $$Date:   Nov 1 2008 19:09:29   $
*******************************************************************************/
#ifndef SHIM_AVCAPTURE_H
#define SHIM_AVCAPTURE_H

#define SHIM_MAX_NUM_OF_AUDIO_CAPTURE SHIM_CONFIG_MAX_NUM_OF_AUDIO_CAPTURE

#define MAX_DEVICE_ADDRESS_LENGTH           20

typedef enum
{
    AUDIO_CAPTURE_USED_FOR_BLE_HEADSET,
    AUDIO_CAPTURE_USED_FOR_NONE
}SHIM_AUDIO_CAPTURE_USED_FOR;

typedef struct _shim_audio_capture 
{
    int                             fd;     /* the file descriptor of the audio mixer*/
    AudioCaptureCapsEx              capsEx;     /*caps of audio capture*/
    AudioCaptureSampleConfigCaps    sampleConfigCaps;
    ConnectionName                  name[SHIM_MAX_NUM_OF_AUDIO_MIXER];
    AudioCapturePCMStreamFormat     pcmformat;
    SHIM_AUDIO_CAPTURE_USED_FOR     usedFor;    /*device is used for what purpose*/
    SHIM_DEVICE_STATE               state;      /*state of audio capture*/
    volatile uint8_t                taskRunning;    /*is AudioCaptureTask Running*/
    uint8_t                         *phyBufferBaseAddress;      /*Physical address of the audio capture bufer after mmap*/
    size_t                          bufferSize;     /*Audio capture buffer size */
    uint8_t                         src_dev_indx;   /*index of connected audio mixer device */
    uint8_t                         isUsed;     /* is the device is in use*/
    char                            connected_device[MAX_DEVICE_ADDRESS_LENGTH]; /* connected device address */
}SHIM_AUDIO_CAPTURE;
typedef struct _shim_audio_capture_source_dev
{
    char source_dev_name[NDS_MAX_DEV_LENGTH];   /*audio mixer dev name*/
    uint8_t isUsed;     /* is audio mixer device is in attached*/
}SHIM_AUDIO_CAPTURE_SOURCE_DEV;

HDI_STATUS SHIMInitAudioCapture(void);
#ifdef SHIM_FFV_SUPPORTED
HDI_STATUS SHIMTerminateAudioCapture(void);
#endif
HDI_STATUS SHIMAudioCaptureAttachSource(int audioCaptureIndx);
HDI_STATUS SHIMAudioCaptureDetachSource(int audioCaptureIndx);
HDI_STATUS SHIMAudioCaptureStart(int audioCaptureIndx);
HDI_STATUS SHIMAudioCaptureStop(int audioCaptureIndx);
HDI_STATUS SHIMStartBluetoothAudioStreaming(const char* device);
HDI_STATUS SHIMStopBluetoothAudioStreaming(const char* device);
HDI_STATUS SHIMGetStreamingStatus(uint8_t* status, char* address);

#endif /* SHIM_AVCAPTURE_H */
