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
*  Project Name        :  SkyMexico
*  Task/Module Name    :  HDI to CDI Conversion Layer
*  File Name           :  shim_audiocapture.c
*  Author               :
*  Originated          :  22/03/2019
*
*  Description         :  Implementation of Audio Capture Device
*
*******************************************************************************/

#include <audiocapture.h>
#include <ucos.h>
#include "shim_output.h"
#include "shim_debug.h"
#include "shim_audiomixer.h"
#include "hdishim_transcoder.h"
#include "shim_audiocapture.h"
#include "shim_pulseaudio.h"

/* POSIX headers. */
#include <sys/mman.h>
#include <poll.h>
#include <pthread.h>
#include <sys/types.h>
#include <sys/stat.h>

#define SHIM_AUDIO_CAPTURE_POLL_START_REQUEST "start"
#define SHIM_AUDIO_CAPTURE_POLL_SUSPEND_REQUEST "suspend"

#define AUDIO_CAPTURE_PRIORITY    (6)
#define AUDIO_CAPTURE_STACK_SIZE  (8*K)

#define AUDIO_CAPTURE_DEVICE_NAME "/dev/nds/audiocapture"
#define ADIO_CAPTURE_SOURCE_DEVICE_NAME "/dev/nds/audiomixer"
#define AUDIOCAPTURE_BUFFER_THRESHOLD_SIZE  4 * 1024
#define AUDIO_CAPTURE_POLL_TIMEOUT_VALUE 1000 * 3 /* 3 seconds */
#define AUDIO_CAPTURE_MAX_CHUNK_SIZE_IN_MS 80 /* 32k */
#define AUDIO_CAPTURE_SRC_DEV_INDX_INVALID 0xFF
#define AUDIO_CAPTURE_INDX_FOR_BLUETOOTH_HEADSET 0
#define SHIM_AUDIO_CAPTURE_DEVICE_0  0
#define NUM_FDS         (2)

static ULONG TaskAudCapStack[AUDIO_CAPTURE_STACK_SIZE / 4];
static int f_AudioCaptureFifoReadFd = -1; /* AudioCapture read fd */
static int f_AudioCaptureFifoWriteFd = -1;  /* AudioCapture write fd */
/******************************************************************************
 *  Variable declaration
 *******************************************************************************/
SHIM_AUDIO_CAPTURE gAudioCapture[SHIM_MAX_NUM_OF_AUDIO_CAPTURE];
SHIM_AUDIO_CAPTURE_SOURCE_DEV gAudioCaptureSrc[SHIM_MAX_NUM_OF_AUDIO_MIXER];

/******************************************************************************
 *  Function Prototypes
 *******************************************************************************/
extern HDI_STATUS HDIGetCurrentAudioLevels(BYTE *left_level,BYTE* right_level);
extern HDI_STATUS HDIGetCurrentMutestatus(int *mute_status);
#ifndef SHIM_FFV_SUPPORTED
static void BluetoothAudioStreamingTask(void * tParam);
#endif
static HDI_STATUS SHIMInitializeAudioCaptureDevice(int devnum);
static int OpenFifo( char *filename,int *read_fd, int *write_fd);
static HDI_STATUS SHIM_AudioCapture_WriteFifo (const char* audioCapture_fifo_buf);
static HDI_STATUS SHIM_AudioCapture_ReadFifo (char* audioCapture_fifo_buf);

HDI_STATUS SHIMInitAudioCapture(void)
{
    HDI_STATUS HDIStatus = OK;
    int count;
    UBYTE os_err;
    int iRetVal;
    char devName[NDS_MAX_DEV_LENGTH] = {0};

    for(count=0;count<SHIM_MAX_NUM_OF_AUDIO_MIXER; ++count)
    {
        sprintf(devName,"%s%d",ADIO_CAPTURE_SOURCE_DEVICE_NAME,count);
        strcpy(gAudioCaptureSrc[count].source_dev_name,devName);
        gAudioCaptureSrc[count].isUsed = FALSE;
    }

    for(count=0;count<SHIM_MAX_NUM_OF_AUDIO_CAPTURE; ++count)
    {
       HDIStatus = SHIMInitializeAudioCaptureDevice(count);
       if (HDIStatus !=OK)
       {
           AUDIOOUT_DBG(FEATURE_AUDIO_CAPTURE,LOG_ERROR,"SHIMSetupAudioCaptureDevice returned error status = %d",HDIStatus);
           HDIStatus=NOT_OK;
           break;
       }
    }

#ifndef SHIM_FFV_SUPPORTED
/* NOTE: if both FFV and bluetooth streaming are supported in the same project, this needs
     to be enabled for bt audio capture device.Code needs to be modified accordingly*/
    if(HDIStatus == OK && ( -1 == f_AudioCaptureFifoReadFd ) && ( -1 == f_AudioCaptureFifoWriteFd ))
    {
        /* Create a fifo. This fifo is used for the communication of internal bluetooth messages to the thread which performs start/stop operations */
        if((iRetVal=OpenFifo("/fifo/audiocapture", &f_AudioCaptureFifoReadFd,&f_AudioCaptureFifoWriteFd))==-1)
        {
            AUDIOOUT_DBG(FEATURE_AUDIO_CAPTURE,LOG_ERROR,"Failed to create FIFO audiocapture, Error message :: %s (errno = %d) ",strerror(errno),errno);
            HDIStatus = NOT_OK;
        }
        else
        {
            if((os_err = (UBYTE)OSAddTask(BluetoothAudioStreamingTask, AUDIO_CAPTURE_PRIORITY, TaskAudCapStack, AUDIO_CAPTURE_STACK_SIZE)) != OS_NO_ERR)
            {
                AUDIOOUT_DBG(FEATURE_AUDIO_CAPTURE,LOG_ERROR,"Can't create BluetoothAudioStreamingTask and os_err = %d", os_err);
                HDIStatus= NOT_OK;
            }
        }
    }
#endif

    return HDIStatus;
}

#ifdef SHIM_FFV_SUPPORTED
HDI_STATUS SHIMTerminateAudioCapture(void)
{
    HDI_STATUS retval = OK;
    int count;
    UBYTE os_err;
    SHIM_AUDIO_CAPTURE *pAudioCapture;

    for(count=0;count<SHIM_MAX_NUM_OF_AUDIO_CAPTURE; ++count)
    {
         pAudioCapture=&gAudioCapture[count];
         AudioCaptureCapsV0* CapsV0;
         CapsV0 = (AudioCaptureCapsV0 *)pAudioCapture->capsEx.capability;
         if(CapsV0->features == AUDIO_CAPTURE_FEATURE_MODE_CONFIGURATION)
         {
             retval = AUDIOCAPTURE_CLOSE(pAudioCapture->fd);
             if(retval!=0)
             {
                AUDIOOUT_DBG(FEATURE_AUDIO_CAPTURE,LOG_ERROR,"Audio Capture Device close failed");
                retval = NOT_OK;
                break;
             }
             else
             {
                AUDIOOUT_DBG(FEATURE_AUDIO_CAPTURE,LOG_DEBUG_MSG,"Audio Capture Device closed successfully");
             }
         }
    }
}
#endif

/******************************************************************************
 * Function:      SHIMInitializeAudioCaptureDevice()
 * Inputs:        devnum.
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This function opens the audio capture device, retrieves its capabilities and
 *                     configures the device with the default values.
 ******************************************************************************/
static HDI_STATUS SHIMInitializeAudioCaptureDevice(int devnum)
{
    SHIM_AUDIO_CAPTURE *pAudioCapture;
    HDI_STATUS retval = OK;
    int rv, count_temp=0;
    uint32_t 	CapsVersions = 0;
    char devName[NDS_MAX_DEV_LENGTH] = {0};
    size_t bufferSize = 0;
    size_t thresholdLevel = 0;
    int eventMask = AUDIO_CAPTURE_EVENT_HIGH_THRESHOLD_CROSSED | AUDIO_CAPTURE_EVENT_DATA_DISCARDED | AUDIO_CAPTURE_EVENT_PCM_FORMAT_CHANGE;
    int flags = O_RDWR;
    uint32_t mode;
#if defined(SHIM_OTT_APPS_DEVICE_SHARING_ENABLED) && defined(O_CLOEXEC)
    flags = flags | O_CLOEXEC;
#endif

    pAudioCapture=&gAudioCapture[devnum];
    pAudioCapture->state=SHIM_DEVICE_CLOSED;
    memset(pAudioCapture->connected_device, 0x0, MAX_DEVICE_ADDRESS_LENGTH);

    do
    {
        sprintf(devName,"%s%d",AUDIO_CAPTURE_DEVICE_NAME,devnum);
        /* Open the audio capture device */
        if((pAudioCapture->fd = AUDIOCAPTURE_OPEN(devName, flags)) == -1)
        {
            AUDIOOUT_DBG(FEATURE_AUDIO_CAPTURE,LOG_ERROR,"Can't open %s device, errno = %d ",devName, errno);
            retval = OK;
            break;
        }

        pAudioCapture->state=SHIM_DEVICE_OPENED;

        if ( NULL == pAudioCapture->capsEx.capability )
        {
            /* Get the supported versions */
            rv = AUDIOCAPTURE_IOCTL(pAudioCapture->fd, AUDIO_CAPTURE_GET_CAPS_EX_VERSIONS, &CapsVersions);
            if(rv != 0)
            {
                AUDIOOUT_DBG(FEATURE_AUDIO_CAPTURE,LOG_ERROR,"IOCTL AUDIO_MIXER_GET_CAPS_EX_VERSIONS returned error. errno = %d", errno);
                retval = NOT_OK;
                break;
            }

            if(!(CapsVersions & AUDIO_CAPTURE_CAP_V0))
            {
                AUDIOOUT_DBG(FEATURE_AUDIO_CAPTURE,LOG_ERROR,"AudioCapture device does not support V0 CAPS. (Supported Caps: 0x%x)", CapsVersions);
                retval = NOT_OK;
                break;
            }

            pAudioCapture->capsEx.version = AUDIO_CAPTURE_CAP_V0;
            pAudioCapture->capsEx.capabilitySize = sizeof(AudioCaptureCapsV0);
            pAudioCapture->capsEx.capability = (AudioCaptureCapsV0*)MALLOC(sizeof(AudioCaptureCapsV0));

            if (pAudioCapture->capsEx.capability == NULL)
            {
                AUDIOOUT_DBG(FEATURE_AUDIO_CAPTURE,LOG_ERROR,"Could not allocate memory (size = %d bytes) to store audio capture capabilities", sizeof(AudioCaptureCapsV0));
                retval = NOT_OK;
                break;
            }

            /* Get the audio capture capabilities */
            rv = AUDIOCAPTURE_IOCTL(pAudioCapture->fd, AUDIO_CAPTURE_GET_CAPS_EX, &pAudioCapture->capsEx);
            if (rv != 0)
            {
                AUDIOOUT_DBG(FEATURE_AUDIO_CAPTURE,LOG_ERROR,"IOCTL AUDIO_CAPTURE_GET_CAPS_EX returned error. errno = %d", errno);
                retval = NOT_OK;
                break;
            }
            else
            {
                AudioCaptureCapsV0* CapsV0;

                CapsV0 = (AudioCaptureCapsV0 *)pAudioCapture->capsEx.capability;
                AUDIOOUT_DBG(FEATURE_AUDIO_CAPTURE,LOG_DEBUG_MSG,"Audio Capture device capabilities: features: 0x%x, numSourceConnections: %d ", CapsV0->features,CapsV0->numSourceConnections);
                AUDIOOUT_DBG(FEATURE_AUDIO_CAPTURE,LOG_DEBUG_MSG,"Audio Capture device capabilities: bufferSizeMax: %d, inputAudioChannelFormats: 0x%x", CapsV0->bufferSizeMax,CapsV0->inputAudioChannelFormats);
                AUDIOOUT_DBG(FEATURE_AUDIO_CAPTURE,LOG_DEBUG_MSG,"Audio Capture device capabilities: numChannelsMax: %d", CapsV0->numChannelsMax);

                for(count_temp=0;count_temp < CapsV0->numSourceConnections;++count_temp)
                {
                    pAudioCapture->name[count_temp].connectionIndex = count_temp;
                    pAudioCapture->name[count_temp].device.name  =  malloc(NDS_MAX_DEV_LENGTH);
                    pAudioCapture->name[count_temp].device.length  = NDS_MAX_DEV_LENGTH;

                    rv=AUDIOCAPTURE_IOCTL(pAudioCapture->fd,AUDIO_CAPTURE_GET_CONNECTION_NAME,&pAudioCapture->name[count_temp]);
                    if(rv != 0)
                    {
                        AUDIOOUT_DBG(FEATURE_AUDIO_CAPTURE,LOG_ERROR,"IOCTL AUDIO_CAPTURE_GET_CONNECTION_NAME returned error. errno %d", errno);
                        retval = NOT_OK;
                        break;
                    }
                }
                if(retval == NOT_OK)
                {
                    break;
                }
                if(CapsV0->features & AUDIO_CAPTURE_FEATURE_CONFIGURE_SAMPLE_FORMAT)
                {
                    rv=AUDIOCAPTURE_IOCTL(pAudioCapture->fd,AUDIO_CAPTURE_GET_SAMPLE_FORMAT_CONFIG_CAPS,&pAudioCapture->sampleConfigCaps);
                    if(rv != 0)
                    {
                        AUDIOOUT_DBG(FEATURE_AUDIO_CAPTURE,LOG_ERROR,"IOCTL AUDIO_CAPTURE_GET_SAMPLE_FORMAT_CONFIG_CAPS returned error. errno %d", errno);
                        retval = NOT_OK;
                        break;
                    }
                }

                bufferSize = CapsV0->bufferSizeMax;

                rv=AUDIOCAPTURE_IOCTL(pAudioCapture->fd,AUDIO_CAPTURE_SET_BUFFER_SIZE,&bufferSize);
                if(rv != 0)
                {
                    AUDIOOUT_DBG(FEATURE_AUDIO_CAPTURE,LOG_ERROR,"IOCTL AUDIO_CAPTURE_SET_BUFFER_SIZE returned error. errno %d", errno);
                    retval = NOT_OK;
                    break;
                }
                pAudioCapture->bufferSize = bufferSize;
                thresholdLevel = AUDIOCAPTURE_BUFFER_THRESHOLD_SIZE;
                rv=AUDIOCAPTURE_IOCTL(pAudioCapture->fd,AUDIO_CAPTURE_SET_HIGH_THRESHOLD,&thresholdLevel);
                if(rv != 0)
                {
                    AUDIOOUT_DBG(FEATURE_AUDIO_CAPTURE,LOG_ERROR,"IOCTL AUDIO_CAPTURE_SET_HIGH_THRESHOLD returned error. errno %d", errno);
                    retval = NOT_OK;
                    break;
                }

                #ifdef SHIM_FFV_SUPPORTED
                    if(CapsV0->features == AUDIO_CAPTURE_FEATURE_MODE_CONFIGURATION)
                    {
                        mode = AUDIO_CAPTURE_MODE_FFV;
                        /* Device supports configuring the capture mode for Far Field Voice input*/
                        rv=AUDIOCAPTURE_IOCTL(pAudioCapture->fd,AUDIO_CAPTURE_CONFIGURE_MODE,&mode);
                        if(rv != 0)
                        {
                            AUDIOOUT_DBG(FEATURE_AUDIO_CAPTURE,LOG_ERROR,"IOCTL AUDIO_CAPTURE_CONFIGURE_MODE returned error. errno %d", errno);
                            retval = NOT_OK;
                            break;
                        }
                    }
                 #endif

                pAudioCapture->pcmformat.channelMap.channelPosition = malloc(sizeof(uint32_t)*CapsV0->numChannelsMax);
                pAudioCapture->pcmformat.pcmSampleFormat = PCM_FORMAT_LE;
                pAudioCapture->pcmformat.pcmSampleRate = PCM_SAMPLE_RATE_48;
                pAudioCapture->pcmformat.pcmSampleSize = PCM_SAMPLE_SIZE_24_32;
                pAudioCapture->pcmformat.channelMap.numChannelsInMap = CapsV0->numChannelsMax;
                pAudioCapture->src_dev_indx = AUDIO_CAPTURE_SRC_DEV_INDX_INVALID;
                pAudioCapture->state=SHIM_DEVICE_CONFIGURED;
            }
        }
        retval = SHIMAudioCaptureAttachSource(devnum);
        if(retval != OK)
        {
            AUDIOOUT_DBG(FEATURE_AUDIO_CAPTURE,LOG_ERROR,"SHIMAudioCaptureAttachSource failed. status = %d",retval);
            break;
        }

#ifndef SHIM_FFV_SUPPORTED
        rv=AUDIOCAPTURE_IOCTL(pAudioCapture->fd,AUDIO_CAPTURE_SUBSCRIBE_EVENTS,&eventMask);
        if(rv != 0)
        {
            AUDIOOUT_DBG(FEATURE_AUDIO_CAPTURE,LOG_ERROR,"IOCTL AUDIO_CAPTURE_SUBSCRIBE_EVENTS returned error. errno = %d", errno);
            retval = NOT_OK;
            break;
        }
#endif
        pAudioCapture->isUsed = FALSE;
        pAudioCapture->usedFor = AUDIO_CAPTURE_USED_FOR_NONE;
    }while(0);
    AUDIOOUT_DBG(FEATURE_AUDIO_CAPTURE,LOG_DEBUG_MSG,"Audio Capture device Intialization Status : %s ", ((retval == OK)?"SUCCESS":"ERROR"));
    return retval;
}

/******************************************************************************
 * Function:      SHIMAudioCaptureAttachSource()
 * Inputs:         device - devicename to which the audio mixer has to be connected
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This API is used to connect the audio capture device with specified
                Audio Mixer.
 ******************************************************************************/
HDI_STATUS SHIMAudioCaptureAttachSource(int audioCaptureIndx)
{
    int retval = OK;
    int loop0,loop1;
    AudioCaptureAttach attach;
    SHIM_AUDIO_CAPTURE *pAudioCapture;

    pAudioCapture = &gAudioCapture[audioCaptureIndx];

    do
    {
        if(pAudioCapture->state != SHIM_DEVICE_CONFIGURED)
        {
            AUDIOOUT_DBG(FEATURE_AUDIO_CAPTURE,LOG_ERROR,"Audio Capture Device is not in Configured State, Current State = %d",pAudioCapture->state);
            retval = NOT_OK;
            break;
        }
        attach.audioMixerOutputSelection = AUDIO_CAPTURE_MIXER_PCM_2CH; /* TBD - Need to be fetched from Audio-Mixer component */
        attach.source.name = malloc(NDS_MAX_DEV_LENGTH);
        attach.source.length = NDS_MAX_DEV_LENGTH;

        AudioCaptureCapsV0* CapsV0 = (AudioCaptureCapsV0 *)pAudioCapture->capsEx.capability;
        for(loop0 = 0; loop0 < CapsV0->numSourceConnections;loop0++)
        {
            for(loop1=0;loop1 < SHIM_MAX_NUM_OF_AUDIO_MIXER; loop1++)
            {
                if((!gAudioCaptureSrc[loop1].isUsed ) &&
                    (!strcmp(pAudioCapture->name[loop0].device.name,gAudioCaptureSrc[loop1].source_dev_name)))
                {
                    gAudioCaptureSrc[loop1].isUsed = TRUE;
                    strcpy(attach.source.name,pAudioCapture->name[loop0].device.name);
                    pAudioCapture->src_dev_indx = loop1;
                }
                if(pAudioCapture->src_dev_indx != AUDIO_CAPTURE_SRC_DEV_INDX_INVALID)
                {
                    break;
                }
            }
            if(pAudioCapture->src_dev_indx != AUDIO_CAPTURE_SRC_DEV_INDX_INVALID)
            {
                break;
            }
        }
        if(pAudioCapture->src_dev_indx == AUDIO_CAPTURE_SRC_DEV_INDX_INVALID)
        {
            AUDIOOUT_DBG(FEATURE_AUDIO_CAPTURE,LOG_ERROR,"No Audio Mixer device is free to be attached with");
            retval = NOT_OK;
            break;
        }
        retval=AUDIOCAPTURE_IOCTL(pAudioCapture->fd,AUDIO_CAPTURE_ATTACH_SOURCE,&attach);
        if(retval != 0)
        {
            AUDIOOUT_DBG(FEATURE_AUDIO_CAPTURE,LOG_ERROR,"IOCTL AUDIO_CAPTURE_ATTACH_SOURCE returned error. errno = %d", errno);
            retval = NOT_OK;
            break;
        }
        AUDIOOUT_DBG(FEATURE_AUDIO_CAPTURE,LOG_DEBUG_MSG,"AudioCapture[%d] is attached with [%s]",audioCaptureIndx,attach.source.name);
        pAudioCapture->phyBufferBaseAddress = mmap(NULL, pAudioCapture->bufferSize, PROT_READ, MAP_PRIVATE, pAudioCapture->fd, 0);
        pAudioCapture->state = SHIM_DEVICE_ATTACHED;
    }while(0);

    return retval;
}
/******************************************************************************
 * Function:      SHIMAudioCaptureDetachSource()
 * Inputs:         device - devicename  which has to be detacched from Audio Capture
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This API is used to deattach the Audio Mixer.
 ******************************************************************************/
HDI_STATUS SHIMAudioCaptureDetachSource(int audioCaptureIndx)
{
    int retval = OK;
    SHIM_AUDIO_CAPTURE *pAudioCapture;

    pAudioCapture = &gAudioCapture[audioCaptureIndx];

    do
    {
        if(pAudioCapture->state != SHIM_DEVICE_ATTACHED)
        {
            AUDIOOUT_DBG(FEATURE_AUDIO_CAPTURE,LOG_ERROR,"Audio Capture Device is not in attached State, Current State = %d",pAudioCapture->state);
            retval = NOT_OK;
            break;
        }
        retval=AUDIOCAPTURE_IOCTL(pAudioCapture->fd,AUDIO_CAPTURE_DETACH_SOURCE,NULL);
        if(retval != 0)
        {
            AUDIOOUT_DBG(FEATURE_AUDIO_CAPTURE,LOG_ERROR,"IOCTL AUDIO_CAPTURE_DETACH_SOURCE returned error. errno = %d",errno);
            retval = NOT_OK;
            break;
        }
        gAudioCaptureSrc[pAudioCapture->src_dev_indx].isUsed = FALSE;
        pAudioCapture->src_dev_indx = AUDIO_CAPTURE_SRC_DEV_INDX_INVALID;
        pAudioCapture->state = SHIM_DEVICE_CONFIGURED;
    }while(0);
    return retval;
}

/******************************************************************************
 * Function:      SHIMAudioCaptureStart()
 * Inputs:         none
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This API is used to start the Capturing Audio.
 ******************************************************************************/
HDI_STATUS SHIMAudioCaptureStart(int audioCaptureIndx)
{
    int retval = OK;
    SHIM_AUDIO_CAPTURE *pAudioCapture;

    pAudioCapture = &gAudioCapture[audioCaptureIndx];

    do
    {
        if(pAudioCapture->state != SHIM_DEVICE_ATTACHED)
        {
            AUDIOOUT_DBG(FEATURE_AUDIO_CAPTURE,LOG_ERROR,"Audio Capture Device is not in Attached State, Current State = %d",pAudioCapture->state);
            retval = NOT_OK;
            break;
        }
        retval=AUDIOCAPTURE_IOCTL(pAudioCapture->fd,AUDIO_CAPTURE_START,NULL);
        if(retval != 0)
        {
            AUDIOOUT_DBG(FEATURE_AUDIO_CAPTURE,LOG_ERROR,"IOCTL AUDIO_CAPTURE_START returned error. errno = %d ", errno);
            retval = NOT_OK;
            break;
        }
        pAudioCapture->state = SHIM_DEVICE_RUNNING;
    }while(0);
    return retval;
}

/******************************************************************************
 * Function:      SHIMAudioCaptureStop()
 * Inputs:        None
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This API is used to stop the Audio Capturing.
 ******************************************************************************/
HDI_STATUS SHIMAudioCaptureStop(int audioCaptureIndx)
{
    int retval = OK;
    SHIM_AUDIO_CAPTURE *pAudioCapture;

    pAudioCapture = &gAudioCapture[audioCaptureIndx];

    do
    {
        if(pAudioCapture->state != SHIM_DEVICE_RUNNING)
        {
            AUDIOOUT_DBG(FEATURE_AUDIO_CAPTURE,LOG_ERROR,"Audio Capture Device is not in Running State, Current State = %d",pAudioCapture->state);
            retval = NOT_OK;
            break;
        }
        retval=AUDIOCAPTURE_IOCTL(pAudioCapture->fd,AUDIO_CAPTURE_STOP,NULL);
        if(retval != 0)
        {
            AUDIOOUT_DBG(FEATURE_AUDIO_CAPTURE,LOG_ERROR,"IOCTL AUDIO_CAPTURE_STOP returned error. errno = %d ", errno);
            retval = NOT_OK;
            break;
        }
        pAudioCapture->state = SHIM_DEVICE_ATTACHED;
    }while(0);
    return retval;
}
HDI_STATUS SHIMStartBluetoothAudioStreaming(const char* device)
{
    HDI_STATUS HDIStatus= OK;
    do
    {
        AUDIOOUT_DBG(FEATURE_AUDIO_CAPTURE,LOG_ERROR,"SHIMStartBluetoothAudioStreaming: device {%s} ", device);

        if(!strcmp(gAudioCapture[SHIM_AUDIO_CAPTURE_DEVICE_0].connected_device, device))
        {
            HDIStatus = NOT_OK;
            AUDIOOUT_DBG(FEATURE_AUDIO_CAPTURE,LOG_ERROR,"{ERROR} Streaming is already going for device %s", device);
            break;
        }

        gAudioCapture[SHIM_AUDIO_CAPTURE_DEVICE_0].isUsed = TRUE;
        gAudioCapture[SHIM_AUDIO_CAPTURE_DEVICE_0].usedFor = AUDIO_CAPTURE_USED_FOR_BLE_HEADSET;
        gAudioCapture[SHIM_AUDIO_CAPTURE_DEVICE_0].taskRunning = TRUE;
        strcpy(gAudioCapture[SHIM_AUDIO_CAPTURE_DEVICE_0].connected_device, device);
        HDIStatus = SHIM_AudioCapture_WriteFifo(SHIM_AUDIO_CAPTURE_POLL_START_REQUEST);
        if(HDIStatus != OK)
        {
            AUDIOOUT_DBG(FEATURE_AUDIO_CAPTURE,SHIM_LOG_ERROR,"SHIM_AUDIO_CAPTURE_POLL_START_REQUEST failed %d", HDIStatus);
        }
        AUDIOOUT_DBG(FEATURE_AUDIO_CAPTURE,LOG_ERROR,"SHIMStartBluetoothAudioStreaming: Exit ");
    }while(0);
    return HDIStatus;
}

HDI_STATUS SHIMStopBluetoothAudioStreaming(const char* device)
{
    HDI_STATUS HDIStatus= OK;
    do
    {
        AUDIOOUT_DBG(FEATURE_AUDIO_CAPTURE,LOG_ERROR,"SHIMStopBluetoothAudioStreaming: device{%s} ", device);
        if(strcmp(gAudioCapture[SHIM_AUDIO_CAPTURE_DEVICE_0].connected_device, device))
        {
            AUDIOOUT_DBG(FEATURE_AUDIO_CAPTURE,LOG_ERROR,"{ERROR} Streaming is going for device %s and stop comming for %s device", gAudioCapture[SHIM_AUDIO_CAPTURE_DEVICE_0].connected_device, device);
            HDIStatus = NOT_OK;
            break;
        }
        memset(gAudioCapture[SHIM_AUDIO_CAPTURE_DEVICE_0].connected_device, 0x0, MAX_DEVICE_ADDRESS_LENGTH);
        gAudioCapture[SHIM_AUDIO_CAPTURE_DEVICE_0].usedFor = AUDIO_CAPTURE_USED_FOR_NONE;
        gAudioCapture[SHIM_AUDIO_CAPTURE_DEVICE_0].isUsed = FALSE;
        gAudioCapture[SHIM_AUDIO_CAPTURE_DEVICE_0].taskRunning = FALSE;
        HDIStatus = SHIM_AudioCapture_WriteFifo(SHIM_AUDIO_CAPTURE_POLL_SUSPEND_REQUEST);
        if(HDIStatus != OK)
        {
            AUDIOOUT_DBG(FEATURE_AUDIO_CAPTURE,SHIM_LOG_ERROR,"SHIM_AUDIO_CAPTURE_POLL_SUSPEND_REQUEST failed %d", HDIStatus);
        }
        AUDIOOUT_DBG(FEATURE_AUDIO_CAPTURE,LOG_ERROR,"SHIMStopBluetoothAudioStreaming: Exit ");
    }while(0);
    return HDIStatus;
}

static int  OpenFifo( char *filename,int *read_fd, int *write_fd)
{
    int iRetVal=-1;
    AUDIOOUT_DBG(FEATURE_AUDIO_CAPTURE,SHIM_LOG_INTERNAL_ENTRY, "Entering OpenFifo function");

    AUDIOOUT_DBG(FEATURE_AUDIO_CAPTURE,SHIM_LOG_DEBUG_HIGH, "filename = %s", filename);
    iRetVal = mkfifo((char *)filename, S_IRWXU);
    *read_fd    = open((char*)filename, O_NONBLOCK|O_RDONLY);
    *write_fd   = open((char*)filename, O_WRONLY);
    unlink((char*)filename);
    AUDIOOUT_DBG(FEATURE_AUDIO_CAPTURE,SHIM_LOG_INTERNAL_EXIT, "Status:%d",iRetVal);
    return (iRetVal);
}

static HDI_STATUS SHIM_AudioCapture_ReadFifo ( char* audioCapture_fifo_buf )
{
    int iRetVal = -1;
    HDI_STATUS usRetVal=NOT_OK;
    AUDIOOUT_DBG(FEATURE_AUDIO_CAPTURE,SHIM_LOG_INTERNAL_ENTRY,"");
    iRetVal = read (f_AudioCaptureFifoReadFd, audioCapture_fifo_buf, SHIM_POLL_FIFO_BUF_MAX);

    if (iRetVal > 0)
    {
        AUDIOOUT_DBG(FEATURE_AUDIO_CAPTURE,SHIM_LOG_ERROR,"%d bytes read, Data: [%s]", iRetVal, audioCapture_fifo_buf);
        usRetVal=OK;
    }
    else
    {
        AUDIOOUT_DBG(FEATURE_AUDIO_CAPTURE,SHIM_LOG_ERROR," Read failed and retval :%d Error message :: %s (errno = %d) ",iRetVal,strerror(errno),errno);
    }
    AUDIOOUT_DBG(FEATURE_AUDIO_CAPTURE,SHIM_LOG_INTERNAL_EXIT,"");
    return usRetVal;
}

static HDI_STATUS SHIM_AudioCapture_WriteFifo (const char* audioCapture_fifo_buf)
{
    int iRetVal = -1;
    HDI_STATUS usRetVal=NOT_OK;

    AUDIOOUT_DBG(FEATURE_AUDIO_CAPTURE,SHIM_LOG_INTERNAL_ENTRY,"");
    iRetVal = write (f_AudioCaptureFifoWriteFd, audioCapture_fifo_buf, strlen(audioCapture_fifo_buf));

    if (iRetVal > 0)
    {
        AUDIOOUT_DBG(FEATURE_AUDIO_CAPTURE,SHIM_LOG_ERROR,"%d bytes written, Data: < %s >", iRetVal, audioCapture_fifo_buf);
        usRetVal=OK;
    }
    else
    {
        AUDIOOUT_DBG(FEATURE_AUDIO_CAPTURE,SHIM_LOG_ERROR," No data was written, Error message :: %s (errno = %d) ",iRetVal, strerror(errno),errno);
    }
    AUDIOOUT_DBG(FEATURE_AUDIO_CAPTURE,SHIM_LOG_INTERNAL_EXIT,"");
    return usRetVal;
}

#ifndef SHIM_FFV_SUPPORTED
static void BluetoothAudioStreamingTask(void* tParam)
{
    SHIM_AUDIO_CAPTURE *pAudioCapture;
    BYTE left_audio_level, right_audio_level;
    uint32_t max_size_allowed = 0;
    SHIM_POLL_MODE audCapPollState = POLL_SUSPEND;
    HDI_STATUS usRetVal;
    struct pollfd pollfds[NUM_FDS];
    int iReturnedEvents, retval = OK;
    int poll_timer = -1;
    uint32_t nfds;

    /* REVISIT -> Multiple audiocapture devices have to be handled -MSRAM*/
    pAudioCapture = &gAudioCapture[SHIM_AUDIO_CAPTURE_DEVICE_0];

    while(true)
    {
        if(POLL_NORMAL == audCapPollState)
        {
            pollfds[0].fd = pAudioCapture->fd;
            pollfds[0].events = POLLPRI;
            pollfds[0].revents = 0;
            pollfds[1].fd    = f_AudioCaptureFifoReadFd;
            pollfds[1].events    = POLLIN |POLLNVAL;
            pollfds[1].revents    = 0;
            poll_timer = AUDIO_CAPTURE_POLL_TIMEOUT_VALUE; /* 3 seconds */
            nfds = NUM_FDS;
        }
        else if(POLL_SUSPEND == audCapPollState)
        {
            pollfds[0].fd    = f_AudioCaptureFifoReadFd;
            pollfds[0].events    = POLLIN |POLLNVAL;
            pollfds[0].revents    = 0;
            poll_timer = -1; /* infinity */
            nfds = 1;
            AUDIOOUT_DBG(FEATURE_AUDIO_CAPTURE,LOG_ERROR,"<Suspend> BluetoothAudioStreamingTask");
        }

         iReturnedEvents = poll(pollfds,nfds,poll_timer);

        if (iReturnedEvents < 0)
        {
            AUDIOOUT_DBG(FEATURE_AUDIO_CAPTURE,LOG_ERROR,"audiocapture poll failed ");
            break;
        }
        else if (iReturnedEvents == 0)
        {
            AUDIOOUT_DBG(FEATURE_AUDIO_CAPTURE,LOG_ERROR,"Audio Capture Task poll timout");
            continue;
        }

        if((pollfds[nfds -1].revents & POLLIN) != 0)
        {
            char acAudioCapture_Fifo_buf[SHIM_POLL_FIFO_BUF_MAX] = {0};

            AUDIOOUT_DBG(FEATURE_AUDIO_CAPTURE,SHIM_LOG_DEBUG_HIGH,"Audiocapture msg received!!!");

            usRetVal = SHIM_AudioCapture_ReadFifo( acAudioCapture_Fifo_buf );
            if(usRetVal != OK)
            {
                AUDIOOUT_DBG(FEATURE_AUDIO_CAPTURE,SHIM_LOG_ERROR,"SHIM_AudioCapture_ReadFifo failed %d", usRetVal);
                continue;
            }
            if( strstr( acAudioCapture_Fifo_buf, SHIM_AUDIO_CAPTURE_POLL_START_REQUEST) != NULL )
            {
                int mute_status;

                AUDIOOUT_DBG(FEATURE_AUDIO_CAPTURE,SHIM_LOG_DEBUG_HIGH," SHIM_AUDIO_CAPTURE_POLL_START_REQUEST [%s]", acAudioCapture_Fifo_buf );

                retval = HDIGetCurrentMutestatus(&mute_status);
                if(!mute_status)
                {
                    /* Before Pulse Audio Start, Mute the main Audio if its un-mute state */
                    retval = HDISetAudioMute(TRUE);
                    if(OK != retval)
                    {
                        AUDIOOUT_DBG(FEATURE_AUDIO_CAPTURE,LOG_ERROR,"HDISetAudioMute failed for Main Audio");
                    }
                }

                retval = SHIMInitializePulseAudio(&pAudioCapture->pcmformat);
                if(retval != OK)
                {
                    AUDIOOUT_DBG(FEATURE_AUDIO_CAPTURE,LOG_ERROR,"SHIMInitializePulseAudio returned error");
                    continue;
                }

                /*After Initialization of Pulseaudio, set the PA audio volume level & Mute status with that of main audio*/
                retval = HDIGetCurrentAudioLevels(&left_audio_level,&right_audio_level);
                if(retval != OK)
                {
                    AUDIOOUT_DBG(FEATURE_AUDIO_CAPTURE,LOG_ERROR,"HDIGetCurrentAudioLevels returned error");
                }

                retval = SHIMPulseSetVolume(left_audio_level);
                if(retval != OK)
                {
                    AUDIOOUT_DBG(FEATURE_AUDIOOUT_AUDIO_ATTENUATION,SHIM_LOG_ERROR,"Could not set the pulse audio attenuation. return value = %d",retval);
                }

                /*  If main audio is in mute before connecting, set mute to bluetooth also
                  *  NOTE: If we call HDISetAudioMute after initializing pulseaudio, it will set to bluetooth and it is useful while disconnecting bt device.
                  *  Otherwise we can't distinguish whether main audio is in mute or not while disconnecting
                  */
                retval = HDISetAudioMute(mute_status);
                if(OK != retval)
                {
                    AUDIOOUT_DBG(FEATURE_AUDIO_CAPTURE,LOG_ERROR,"HDISetAudioMute failed for Main Audio");
                }

                retval = SHIMAudioCaptureStart(SHIM_AUDIO_CAPTURE_DEVICE_0);

                AUDIOOUT_DBG(FEATURE_AUDIO_CAPTURE,LOG_ERROR,"SHIMAudioCaptureStart status = %d",retval);

                audCapPollState = POLL_NORMAL;
                continue;
            }
            if( strstr( acAudioCapture_Fifo_buf, SHIM_AUDIO_CAPTURE_POLL_SUSPEND_REQUEST) != NULL )
            {
                int mute_status;

                AUDIOOUT_DBG(FEATURE_AUDIO_CAPTURE,SHIM_LOG_DEBUG_HIGH," SHIM_AUDIO_CAPTURE_POLL_SUSPEND_REQUEST [%s]", acAudioCapture_Fifo_buf );

                retval = SHIMAudioCaptureStop(SHIM_AUDIO_CAPTURE_DEVICE_0);

                AUDIOOUT_DBG(FEATURE_AUDIO_CAPTURE,LOG_ERROR,"SHIMAudioCaptureStop status = %d",retval);

                retval = HDIGetCurrentMutestatus(&mute_status);

                AUDIOOUT_DBG(FEATURE_AUDIO_CAPTURE,LOG_ERROR,"mute status = %d",mute_status);

                if(mute_status)
                {
                    /* Before terminating Pulse audio, if Audio was muted, set PA audio as un-muted
                      * otherwise internally PA still maintain mute status as on and next time after connection,
                      * audio will be muted.
                      */
                    retval = SHIMPulseMuteUnMute(AUDIO_UN_MUTE);
                    if(retval != OK)
                    {
                        AUDIOOUT_DBG(FEATURE_AUDIOOUT_AUDIO_MUTE,SHIM_LOG_ERROR,"Could not mute/unmute pulse audio");
                    }
                }

                retval = SHIMTerminatePulseAudio();
                if(retval != OK)
                {
                    AUDIOOUT_DBG(FEATURE_AUDIO_CAPTURE,LOG_ERROR,"SHIMTerminatePulseAudio returned error");
                }

                /*After termination of pulse audio, set the volume level & Mute status of main audio with that of PA*/
                retval = HDISetAudioMute(mute_status);
                if(OK != retval)
                {
                    AUDIOOUT_DBG(FEATURE_AUDIO_CAPTURE,LOG_ERROR,"HDISetAudioMute failed for Main Audio");
                }

                retval = HDIGetCurrentAudioLevels(&left_audio_level,&right_audio_level);
                if(retval != OK)
                {
                    AUDIOOUT_DBG(FEATURE_AUDIO_CAPTURE,LOG_ERROR,"HDIGetCurrentAudioLevels returned error");
                }

                retval= HDISetAudioLevels(left_audio_level,right_audio_level);
                if(retval != OK)
                {
                    AUDIOOUT_DBG(FEATURE_AUDIO_CAPTURE,LOG_ERROR,"HDISetAudioLevels returned error");
                }

                AUDIOOUT_DBG(FEATURE_AUDIO_CAPTURE,LOG_ERROR,"audio levels {l = %d r = %d}", left_audio_level, right_audio_level);

                audCapPollState = POLL_SUSPEND;
                continue;
            }
        }

        if (pollfds[0].revents & POLLPRI)
        {
            AudioCaptureBufferChunk params = { 0 };
            int events = 0;
            if(AUDIOCAPTURE_IOCTL(pAudioCapture->fd,AUDIO_CAPTURE_GET_EVENTS, &events) == 0)
            {
                if ((events & (AUDIO_CAPTURE_EVENT_HIGH_THRESHOLD_CROSSED | AUDIO_CAPTURE_EVENT_DATA_DISCARDED)))
                {
                    memset(&params, 0, sizeof(params));
                    size_t consumed_length = 0;
                    if(AUDIOCAPTURE_IOCTL(pAudioCapture->fd,AUDIO_CAPTURE_NEXT_CHUNK, &params) == 0  && pAudioCapture->taskRunning)
                    {
                        if ( params.length > 0 || params.lengthAux  > 0 )
                        {
                           msync(pAudioCapture->phyBufferBaseAddress,pAudioCapture->bufferSize,MS_SYNC);
                            if(params.length < max_size_allowed )
                            {
                                SHIMPulseAudioBufferWrite(pAudioCapture->phyBufferBaseAddress + params.offset,params.length);
                            }
                            else
                            {
                                AUDIOOUT_DBG(FEATURE_AUDIO_CAPTURE,LOG_ERROR,"dropped data {len = %d}", params.length);
                            }
                           if (params.lengthAux  > 0  && pAudioCapture->taskRunning)
                           {
                                if(params.lengthAux < max_size_allowed )
                                {
                                    SHIMPulseAudioBufferWrite(pAudioCapture->phyBufferBaseAddress,params.lengthAux);
                                }
                                else
                                {
                                    AUDIOOUT_DBG(FEATURE_AUDIO_CAPTURE,LOG_ERROR,"dropped data {len = %d}", params.lengthAux);
                                }
                           }
                        }
                        consumed_length = params.length + params.lengthAux;
                        if(AUDIOOUT_MIXER_IOCTL(pAudioCapture->fd,AUDIO_CAPTURE_RELEASE_CHUNK, &consumed_length) != 0)
                        {
                            AUDIOOUT_DBG(FEATURE_AUDIO_CAPTURE,LOG_ERROR,"ioctl AUDIO_CAPTURE_RELEASE_CHUNK failed");
                        }
                    }
                    else
                    {
                        AUDIOOUT_DBG(FEATURE_AUDIO_CAPTURE,LOG_ERROR,"ioctl AUDIO_CAPTURE_NEXT_CHUNK failed/task should stop");
                    }
                }
                if (events & AUDIO_CAPTURE_EVENT_PCM_FORMAT_CHANGE)
                {
                    AUDIOOUT_DBG(FEATURE_AUDIO_CAPTURE,LOG_DEBUG_MSG,"Got event AUDIO_CAPTURE_EVENT_PCM_FORMAT_CHANGE");
                    if(AUDIOCAPTURE_IOCTL(pAudioCapture->fd,AUDIO_CAPTURE_GET_PCM_STREAM_FORMAT, &pAudioCapture->pcmformat) != 0)
                    {
                        AUDIOOUT_DBG(FEATURE_AUDIO_CAPTURE,LOG_ERROR,"ioctl AUDIO_CAPTURE_GET_PCM_STREAM_FORMAT failed");
                    }
                    else
                    {
                        if(OK==SHIMPulseAudioStreamFormatChange(&pAudioCapture->pcmformat))
                        {
                            AUDIOOUT_DBG(FEATURE_AUDIO_CAPTURE,LOG_DEBUG_MSG,"SHIMPulseAudioStreamFormatChange Successful with SampleFormat = 0x%x, SampleRate = 0x%x, SampleSize = 0x%x, Number of Channels = %d",
                                         pAudioCapture->pcmformat.pcmSampleFormat, pAudioCapture->pcmformat.pcmSampleRate, pAudioCapture->pcmformat.pcmSampleSize,pAudioCapture->pcmformat.channelMap.numChannelsInMap);
                        }
                        else
                        {
                            AUDIOOUT_DBG(FEATURE_AUDIO_CAPTURE,LOG_ERROR,"SHIMPulseAudioStreamFormatChange Failed for SampleFormat = 0x%x, SampleRate = 0x%x, SampleSize = 0x%x, Number of Channels = %d",
                                        pAudioCapture->pcmformat.pcmSampleFormat, pAudioCapture->pcmformat.pcmSampleRate, pAudioCapture->pcmformat.pcmSampleSize,pAudioCapture->pcmformat.channelMap.numChannelsInMap);
                        }
                        SHIMPulseConvertMStoBytes(AUDIO_CAPTURE_MAX_CHUNK_SIZE_IN_MS,&max_size_allowed);
                    }
                }
            }
        }
    }
}
#endif

HDI_STATUS SHIMGetStreamingStatus(uint8_t* status, char* address)
{
    SHIM_AUDIO_CAPTURE *pAudioCapture;
    int retval = OK;
    int count;

    AUDIOOUT_DBG(FEATURE_AUDIO_CAPTURE,LOG_ERROR,"SHIMGetStreamingStatus:Entry");

    *status = 0;
    for(count = 0;count < SHIM_MAX_NUM_OF_AUDIO_CAPTURE;count++)
    {
        if(gAudioCapture[count].usedFor == AUDIO_CAPTURE_USED_FOR_BLE_HEADSET)
        {
            pAudioCapture = &gAudioCapture[count];
            *status = pAudioCapture->taskRunning;
            strcpy(address, pAudioCapture->connected_device);
            break;
        }
    }
    AUDIOOUT_DBG(FEATURE_AUDIO_CAPTURE,LOG_ERROR,"isStreaming {%d} address {%s}", *status, address);
    return retval;
}
