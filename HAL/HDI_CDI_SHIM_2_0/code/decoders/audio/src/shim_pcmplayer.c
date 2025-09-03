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
 *  File Name           :  shim_pcmplayer.c
 *  Author               :
 *  Originated          :  1/11/2008
 *
 *  Description         :  Implementation of PCM Player module
 *
 ******************************************************************************
 *  Modification History  (Ref. CVS for Modification History)
 *  ---------------------------------------------------------------------------
 *  $Revision:   1.0  $$Author:                             $$Date:                                    $
 *  $Revision:   1.1  $$Author:   Sridhar Gaddam  $$Date:   Nov 1 2008 19:09:29   $
 *******************************************************************************/
/*CQ=>ULive00751793=>Attenuating the audio decoder output run time at the audio mixer level in order to mix the PCM tone to be generated-v1.49*/
/* ULive00751793=>Attenuating the audio decoder output run time at the audio mixer level in order to mix the PCM tone to be generated--v1.50 */
/*CQ=>ULive00857488-Compilation warnings are observed in SHIM v1.72 */
/*CQ=>ULive00870451-Enhance the SHIM2 debugs for more loglevels and support for induvidually enabling more log levels v1.81 */
/*CQ=>ULive01145331-Karaoke changes on SHIM_2.0_MAIN 2.52*/
/*CQ=>ULive01257209 - Issue fixed for hotunplug and hotplug of the mic device for Karaoke 2.62*/
/*CQ=>ULive01272516 - Issue in plug in and plug out of the sound input dev (mic) 2.80*/
/*CQ=>ULive01274982 - Close funtions needs to be implemenated for CDI devices opened by SHIM - v2.82 */
/* CQ=> ULive01291867 - Typecasting of pcmPlayerWeight*/
/*CQ=>ULive01741319 - Initial SHIM transcoding changes CI_373
  CQ=>ULive01756222 - Using this CQ to rectify the formula used to calculate the pcmTone.frequeny CI_395
  CQ=>ULive02079111 - changes to support for PCM_SAMPLE_RATE of 44.1kHz CI_462
  CQ=>ULive02079227 - Solved the compilation err CI_464
  CQ=>ULive01954559 - Adding a macro for the changes to support Sample Rate 44_1kHz for the PCM Player during run time CI_465,CI_466.CI_468    
  CQ=>ULive01502019-Implement the Passive Standby Suspend feature CI_503
 */
#include "shim_decoder.h"
#include "shim_audiodecoder.h"
#include "shim_pcmplayer.h"
//#include "hdidebug.h"
#include "ms.h"
#include "shim_ip.h"
#include "shim_mswrapper.h"
#include "shim_debug.h"
#include "shim_output.h"
#include "shim_audiomixer.h"
#include "hdishim_av.h"
#include <math.h>
#include "hdishim_transcoder.h"
#ifdef SHIM_ENABLE_PCM_MIXING
#include "hdishim_common.h"
#include "drvinit.h"
#endif

#ifdef SHIM_PCM_HELPER_SUPPORT
#include "nds/xpcm.h"
#endif
/******************************************************************************
 *  Variable declaration
 *******************************************************************************/
SHIM_PCM_PLAYER gPCMPlayer[MAX_NO_PCM_PLAYER];

#ifdef SHIM_ENABLE_PCM_MIXING
#define SHIM_PCMPLAYER_QUEUE_SIZE 100 
static ULONG PcmWriterTaskStack[PCM_WRITER_STACK_SIZE/ 4];
static void *shim_pcmplayer_queue[SHIM_PCMPLAYER_QUEUE_SIZE];
void SHIMPcmPlayerWriteTask(void *pdata);
OS_EVENT *SHIM_PCMPLAYER_QUEUE;
#endif

#ifndef SHIM_CONFIG_ATTENUATION_STEP_VALUE
#define SHIM_CONFIG_ATTENUATION_STEP_VALUE 1
#endif

/******************************************************************************
 *  Function Prototypes
 *******************************************************************************/
unsigned int GenerateTone(int duration);

#ifdef PCM_PLAYER
#ifdef SHIM_PCM_HELPER_SUPPORT
#define PITCH_VAL1 440
#define PITCH_VAL2 69
extern xpcm_handle_t *pcmHandler;

extern SHIM_AUDIO_DECODER gAudioDecoder[MAX_NO_AUDIO_DECODER];

extern XPCM_VTable_v2 gPcmVtableV2;/*PCM helper device virtual table*/
bool dev_started = false;



int SHIMPcmDeviceConfigureParams(XPCM_DeviceInfo *tempPcmDevInfo,XPCM_DeviceConfig *pcmDeviceConfig);
int32_t SHIM_Handle_PcmDataProcessing(xpcm_handle_t pcmHandler, XPCM_Data *pcmData);

void SHIM_PCMPlayer_EventHandlerTask();
void SHIMAddPcmDataToBuffer(XPCM_Data *pcmData);
static int SHIMInitAndStartPCMDevices(void);
static int SHIMStop_StartedPCMDevice(void);
//extern SHIM_PCM_DATA shimPcmData[];
extern int32_t gMicDev_no;

#endif /*SHIM_PCM_HELPER_SUPPORT*/

#if defined(SHIM_PCM_HELPER_SUPPORT) || defined(SHIM_ENABLE_PCM_MIXING)
extern HDI_STATUS SHIMconfigureAudioMixerPorts(int mixer_fd,AudioMixerMixConfiguration *mixconfig);
int SHIMApplyRuntimeAttenuationOnAudioMixer(int audiomixer,int audioDecoderAttenuation,int pcmplayerAttenuation);
bool gIsPcmPlayerWeightConfigured=FALSE;/*flag to check whether pcm player weight is configured by higher layers*/
bool g_is_44_1_suported = false;
#endif

extern SHIM_AUDIO_MIXER gAudioMixer[SHIM_MAX_NUM_OF_AUDIO_MIXER];
extern BOOLEAN g_all_devices_closed;


HDI_STATUS SHIMInitializePCMPlayer(void);
HDI_STATUS SHIMGetPcmPlayerName(int pcmNumber,char *name);
HDI_STATUS SHIMSetupPCMPlayer(int pcmPlayer);
HDI_STATUS SHIMClosePCMPlayerDevice(void);


/******************************************************************************
 * Function:      SHIMClosePCMPlayerDevice
 * Inputs:        None
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This function will close the PCM Player device.
 ******************************************************************************/

HDI_STATUS SHIMClosePCMPlayerDevice(void)
{

    HDI_STATUS usRetVal=OK;
    int i;

    for(i = 0; i < MAX_NO_PCM_PLAYER; ++i)
    {   

        usRetVal = PCMPLAYER_CLOSE(gPCMPlayer[i].fd);
        if(usRetVal != 0)
        {
            AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to Close PCM Player Device ");
            usRetVal = NOT_OK;

        }
        else
        {
            gPCMPlayer[i].fd = -1;
            AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"CLOSED PCM Player Device Successfully");    
        }
    }
    return usRetVal;
}



/******************************************************************************
 * Function:      SHIMInitializePCMPlayer()
 * Inputs:         None
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This function will initialize/reset the pcm player variables.
 ******************************************************************************/
HDI_STATUS SHIMInitializePCMPlayer(void)
{
    HDI_STATUS retval=OK;
    int i;

    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY," ");

    for (i=0;i<MAX_NO_PCM_PLAYER;++i)
    {
        /* Create a semaphore to protect the pcm player device */
        if ((gPCMPlayer[i].sem = OSSemCreate(1))==NULL)
        {
            AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Unable to create semaphore for PCMPLAYER %d",i);
            retval=NOT_OK;
            break;
        }
        else
        {
            /* Initialize the pcm player data structures to the default values */
            gPCMPlayer[i].fd=-1;
            gPCMPlayer[i].state=SHIM_DECODER_CLOSED;
        }
    }

    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"Status : %s",((retval == OK)?"SUCCESS":"ERROR"));
    return retval;

}

/******************************************************************************
 * Function:      SHIMGetPcmPlayerName
 * Inputs:         pcmNumber - Identifies the pcmplayer.
 *                    name - buffer to hold the name of the pcmplayer
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This function returns the name of the pcmplayer passed.
 ******************************************************************************/
HDI_STATUS SHIMGetPcmPlayerName(int pcmNumber,char *name)
{
    if((gPCMPlayer[pcmNumber].fd !=-1) && gPCMPlayer[pcmNumber].devName)
    {
        strcpy(name,gPCMPlayer[pcmNumber].devName);
        return OK;
    }
    else
    {
        AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Failed to get the PCM Player name fd[%d] devName[%s]",gPCMPlayer[pcmNumber].fd, gPCMPlayer[pcmNumber].devName);
        return NOT_OK;
    }
}

/******************************************************************************
 * Function:      SHIMSetupPCMPlayer
 * Inputs:         pcmNumber - Identifies the pcmplayer.
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This function will open and configure the pcm player with the default params.
 ******************************************************************************/
HDI_STATUS SHIMSetupPCMPlayer(int pcmPlayer)
{
    HDI_STATUS result=OK;
    int i=pcmPlayer,rval;
    PCMPlayerCapsV0 *pcmCaps;
    uint32_t setup_version;
    UBYTE err;
    int flags = O_RDWR;
#if defined(SHIM_OTT_APPS_DEVICE_SHARING_ENABLED) && defined(O_CLOEXEC)
    flags = flags | O_CLOEXEC;
#endif

    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"PCMPlayer  :%d",pcmPlayer);

    OSSemPend(gPCMPlayer[i].sem,0,&err);
    if (err!=OS_NO_ERR)
    {
        AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to acquire the semaphore for pcmPlayer ");
        return NOT_OK;
    }

    do
    {
        sprintf(gPCMPlayer[i].devName,"%s%d",PCM_PLAYER_DEVICE_X,i);
        if((gPCMPlayer[i].fd = PCMPLAYER_OPEN(gPCMPlayer[i].devName,flags)) ==-1)
        {
            AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Could not open the device %s. error = %d",gPCMPlayer[i].devName,errno);
            result = NOT_OK;
            break;
        }

        gPCMPlayer[i].state= SHIM_DECODER_OPENED;
        if( NULL == gPCMPlayer[i].capsEx.capability )
        {
            rval=PCMPLAYER_IOCTL(gPCMPlayer[i].fd,PCM_PLAYER_GET_CAPS_EX_VERSIONS,&setup_version);
            if (rval != 0)
            {
                AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"IOCTL PCM_PLAYER_GET_CAPS_EX_VERSIONS returned error. errno = %d",errno);
                result=NOT_OK;
                break;
            }

            if (!(setup_version & PCM_PLAYER_CAP_V0))
            {
                AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"PCMPLAYER does not support VO Caps. (Supported caps = 0x%x)",setup_version);
                result = NOT_OK;
                break;
            }

            gPCMPlayer[i].capsEx.version=PCM_PLAYER_CAP_V0;
            gPCMPlayer[i].capsEx.capabilitySize=sizeof(PCMPlayerCapsV0);
            gPCMPlayer[i].capsEx.capability=(PCMPlayerCapsV0*)MALLOC(sizeof(PCMPlayerCapsV0));
            if (gPCMPlayer[i].capsEx.capability == NULL)
            {
                AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Could not allocate memory of size %d bytes to store PCMCaps",sizeof(PCMPlayerCapsV0));
                result = NOT_OK;
                break;
            }

            rval=PCMPLAYER_IOCTL(gPCMPlayer[i].fd,PCM_PLAYER_GET_CAPS_EX,&gPCMPlayer[i].capsEx);
            if (rval != 0)
            {
                AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"IOCTL PCM_PLAYER_GET_CAPS_EX returned error. errno %d ",errno);
                result = NOT_OK;
                break;
            }
        }
        pcmCaps =  (PCMPlayerCapsV0 *)(gPCMPlayer[i].capsEx.capability);
        AUDIODECODER_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"PCMPlayer  caps features 0x%x ",pcmCaps->features);
        AUDIODECODER_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"PCMPlayer  caps inputBufferSize %d  ",pcmCaps->inputBufferSize);
        AUDIODECODER_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"PCMPlayer  caps numSourceConnections %d  ",pcmCaps->numSourceConnections);
        AUDIODECODER_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"PCMPlayer  caps pcmFormats%d  ",pcmCaps->pcmFormats);
        AUDIODECODER_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"PCMPlayer  caps pcmSampleRates %d  ",pcmCaps->pcmSampleRates);
        AUDIODECODER_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"PCMPlayer  caps toneAttenuationMax %d  ",pcmCaps->toneAttenuationMax);
        AUDIODECODER_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"PCMPlayer  caps toneAttenuationStep %d  ",pcmCaps->toneAttenuationStep);
        AUDIODECODER_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"PCMPlayer  caps toneFrequencyMax %d  ",pcmCaps->toneFrequencyMax);
        AUDIODECODER_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"PCMPlayer  caps toneFrequencyMin %d  ",pcmCaps->toneFrequencyMin);
        AUDIODECODER_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"PCMPlayer  caps toneFrequencyStep  %d  ",pcmCaps->toneFrequencyStep);

        gPCMPlayer[i].config.source=PCM_PLAYER_INPUT_MEMORY;
        gPCMPlayer[i].config.sourceDevice.name=NULL;
        gPCMPlayer[i].config.sourceDevice.length=0;
        gPCMPlayer[i].config.pcmSampleSize=PCM_PLAYER_PCM_SAMPLE_SIZE_16;
        gPCMPlayer[i].config.pcmSampleRate=PCM_PLAYER_PCM_SAMPLE_RATE_8;
        gPCMPlayer[i].config.pcmFlags |=PCM_PLAYER_PCM_FORMAT_LE;
        gPCMPlayer[i].config.pcmFlags |= PCM_PLAYER_PCM_FORMAT_SIGNED;
        gPCMPlayer[i].config.pcmFlags |=PCM_PLAYER_PCM_FORMAT_MONO;
        gPCMPlayer[i].isPcmPlayerWeightConfigured=FALSE;
        rval=PCMPLAYER_IOCTL(gPCMPlayer[i].fd,PCM_PLAYER_CONFIGURE,&gPCMPlayer[i].config);
        if (rval != 0)
        {
            AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"IOCTL PCM_PLAYER_CONFIGURE returned error. errno = %d",errno);
            result=NOT_OK;
            break;
        }

        gPCMPlayer[i].state= SHIM_DECODER_CONFIGURED;
#ifdef SHIM_ENABLE_PCM_MIXING
        /* Create a PCM PLAYER Writer Task to monitor the requests to play PCM Data from Application */
        err = (UBYTE)OSAddTask(SHIMPcmPlayerWriteTask, PCM_WRITER_PRIORITY, PcmWriterTaskStack, PCM_WRITER_STACK_SIZE);
        if (err != OS_NO_ERR)
        {
            AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Could not create SHIMPCMWriterTask. retval = %d",err);
            result=NOT_OK;
            break;
        }
#endif
    }while (0);

    OSSemPost(gPCMPlayer[i].sem);
    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"Status : %s",((result == OK)?"SUCCESS":"ERROR"));
    return result;
}


#ifdef SHIM_PCM_HELPER_SUPPORT
/*Function to start the PCM Device*/
static int SHIMInitAndStartPCMDevices(void)
{
    int retval=0;

    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"");

    if(pcmHandler==NULL)
    {
        AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR," pcmHandler is NULL. ");

    }
    else
    {
        retval = gPcmVtableV2.start(pcmHandler[0]);
        if(retval)
        {
            AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"gPcmVtableV2.start of PCM Capture device hanbdle  failed : errno = [%d] : Closing the device handle",errno);
            return -1;
        }
        else
        {
            dev_started = true;
        }
    }
    return retval;
}
/*Function to stop the PCM DEVICE*/
static int SHIMStop_StartedPCMDevice(void)
{
    int retval=0;

    if(pcmHandler==NULL)
    {
        AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR," pcmHandler is NULL. Trying to reopen the Device : errno = [%d] ",errno);
    }
    else
    {
        retval = gPcmVtableV2.stop(pcmHandler[0]);

        if(retval)
        {
            AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"gPcmVtableV2.stop of PCM Capture device handle [%d] failed : errno = [%d] : Closing the device handle",errno);
        }
        else
        {
            dev_started = false;
        }
    }
    return retval;
}

/******************************************************************************
 * Function:      SHIMPcmDeviceConfigureParams()
 * Inputs:         tempPcmDevInfo
 * Ouputs:        pcmDeviceConfig
 * Returns:       int
 *                    OK/NOT_OK
 * Description:  This function will configure parameters for PCM helper device configuration.
 ******************************************************************************/
int SHIMPcmDeviceConfigureParams(XPCM_DeviceInfo *tempPcmDevInfo,XPCM_DeviceConfig *pcmDeviceConfig)
{
    int retval=OK;
    pcmDeviceConfig->deviceMode=XPCM_DEVICE_TYPE_CAPTURE;
    pcmDeviceConfig->operation=0;/*used for future use*/
    pcmDeviceConfig->chunkType=XPCM_CHUNK_SAMPLE;
    /*configuring the sample rate for pcm device*/
#ifdef SHIM_CONFIG_PCM_44_1KHZ_SUPPORT      
    if(tempPcmDevInfo->sampleRates & XPCM_SAMPLE_RATE_44_1)
    {
        pcmDeviceConfig->sampleRate=XPCM_SAMPLE_RATE_44_1;
        g_is_44_1_suported = true;

    }
    else if(tempPcmDevInfo->sampleRates & XPCM_SAMPLE_RATE_8)
#endif  /*SHIM_CONFIG_PCM_44_1KHZ_SUPPORT  */    
    {
        g_is_44_1_suported = false;
        pcmDeviceConfig->sampleRate=XPCM_SAMPLE_RATE_8;

    }
    /*configuring sample size for the PCM device*/
    if(tempPcmDevInfo->sampleSizes & XPCM_SAMPLE_SIZE_16)
    {
        pcmDeviceConfig->sampleSize=XPCM_SAMPLE_SIZE_16;
    }
    else
    {
        AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"PCM device does not support samplesize of XPCM_SAMPLE_SIZE_16 ");
        retval=NOT_OK;
    }
    /*configuring sample format for the PCM device*/
    if(tempPcmDevInfo->sampleFormats & XPCM_FORMAT_LE)
    {
        pcmDeviceConfig->sampleFormat=XPCM_FORMAT_LE |XPCM_FORMAT_SIGNED |XPCM_FORMAT_MONO;
    }
    else
    {
        AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"PCM device does not support sampleFormat of XPCM_FORMAT_LE ");
        retval=NOT_OK;
    }
    /*configuring pitch algorithm for the PCM device*/
    if(tempPcmDevInfo->pitchAlgorithms & XPCM_PITCH_ALGO_YINFFT)
    {
        pcmDeviceConfig->pitchAlgorithm=XPCM_PITCH_ALGO_YINFFT;
    }
    else
    {
        AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"PCM device does not support pitch algorithm of XPCM_PITCH_ALGO_YINFFT ");
        retval=NOT_OK;
    }
    if(pcmDeviceConfig->chunkType==XPCM_CHUNK_SAMPLE)
    {
        if(g_is_44_1_suported == true)
        {
            pcmDeviceConfig->u.samples=256; /*128 samples were not supported for SAMPLE_RATE 44_1kHz, therefore changing it to 256*/
        }
        else
        {
            pcmDeviceConfig->u.samples= NO_OF_PCM_SAMPLES; /*NO_OF_PCM_SAMPLES is 128 for SAMPLE_RATE 8kHz.*/
        }
    }
    else if(pcmDeviceConfig->chunkType==XPCM_CHUNK_TIME)
    {
        pcmDeviceConfig->u.time=PCM_SAMPLES_TIME_DURATION;
    }

    return retval;

}


/******************************************************************************
 * Function:      SHIM_Handle_PcmDataProcessing()
 * Inputs:         gPcmHandler,pcmData
 * Ouputs:        none
 * Returns:       int32_t
 *                    OK/NOT_OK
 * Description:  This function will process incoming data from PCM helper device.
 ******************************************************************************/
int32_t SHIM_Handle_PcmDataProcessing(xpcm_handle_t gPcmHandler, XPCM_Data *pcmData)
{
    int num=0;/* variable to hold number of bytes written into pcmplayer at a time */
    int totalWrittenlength=0;/*variable to hold total bytes written at any point of time to pcmplayer*/
    int32_t retval=OK;
    int decoder=0;
    float dollarConstant = 39.863;/*this value is used to convert the received pitch into dollar*/
    unsigned int calculatedPitch=0;
    float pitchInLog;

    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"ticks[%d]",OSTimeGet());
    /*using gPCMPlayer[0] since there is only one pcmDevice .To be handled in future when the number of pcmDevices is more*/
    if(gPCMPlayer[0].state!=SHIM_DECODER_RUNNING)
    {
        AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"PCM player not running thus not handling the data from helper and stopping the pcm device");

    }
    else if(gAudioDecoder[decoder].state != SHIM_DECODER_RUNNING)
    {
        AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Audio decoder not running thus not handling the data from the helper");

    }
    else
    {

        if(pcmData->pitch > 0)
        {
            while(1)
            {
                AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_LOW,"ticks[%d] before writing pcm data",OSTimeGet());
                num=write(gPCMPlayer[0].fd,&pcmData->pcmBuffer[totalWrittenlength],pcmData->length);
                if(num==-1)
                {
                    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"could not write audio data into PCM player");
                    retval=NOT_OK;
                    break;
                }
                totalWrittenlength+=num;
                pcmData->length-=num;
                AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_LOW,"total data length written=%d, data length remaining=%d",totalWrittenlength,pcmData->length);
                if(pcmData->length==0)
                {
                    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_LOW,"ticks[%d] after writing pcm data",OSTimeGet());
                    break;
                }
            }
        }

        if(pcmData->pitch==0)
        {
            AUDIODECODER_DBG(ALL_FEATURES,LOG_WARNING,"received pitch is zero thus not informing to core");
        }
        else
        {
            AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_LOW,"received pitch is [%d] : informing to core",pcmData->pitch);
            pitchInLog =(log10(pcmData->pitch)- log10(PITCH_VAL1));
            calculatedPitch = PITCH_VAL2 + (dollarConstant *  pitchInLog);
            AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_LOW,"pitchInLog=%f,calculatedPitch=%f", pitchInLog, calculatedPitch);
            retval=CORESetPnPAudioPitchInfo(gMicDev_no,calculatedPitch);
            if(retval!=OK)
            {
                AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"CORESetPnPAudioPitchInfo failed with retval=%d",retval);
            }
        }
        AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"ticks[%d],retval=%d",OSTimeGet(),retval);

    }
    return retval;
}

#endif



#if defined(SHIM_PCM_HELPER_SUPPORT) || defined(SHIM_ENABLE_PCM_MIXING)
/******************************************************************************
 * Function:      SHIMApplyRuntimeAttenuationOnAudioMixer()
 * Inputs:         audioDecoderAttenuation,pcmplayerAttenuation
 * Ouputs:        none
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This function will apply attenuation on audio decoder and PCM player at audio mixer input level.
 ******************************************************************************/
int SHIMApplyRuntimeAttenuationOnAudioMixer(int audiomixer,int audioDecoderAttenuation,int pcmplayerAttenuation)
{
    int rv;
    SHIM_AUDIO_MIXER *pAudioMixer;
    pAudioMixer=&gAudioMixer[audiomixer];
    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"audioDecoderAttenuation=%d, pcmplayerAttenuation=%d",audioDecoderAttenuation,pcmplayerAttenuation);
    pAudioMixer->pPortConfig[PORT_AUDIO_DECODER].attenuation=audioDecoderAttenuation; /*runtime audio decoder attenuation to acquire a gain of 0.7 */
    pAudioMixer->pPortConfig[PORT_PCM_PLAYER].attenuation=pcmplayerAttenuation;  /*runtime pcm player attenuation to acquire a gain of 0.3*/
    pAudioMixer->MixConfig.portConfigurations=pAudioMixer->pPortConfig;

    /* Configure all the ports with required attenuation */
    rv = SHIMconfigureAudioMixerPorts(pAudioMixer->fd,&pAudioMixer->MixConfig);
    if(rv != OK)
    {
        AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR," SHIMconfigureAudioMixerPorts returned error thus could not mix both the volumes appropriately ");
    }
    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"status=%d",rv);
    return rv;
}
#endif /* SHIM_PCM_HELPER_SUPPORT*/
#endif /*PCM_PLAYER*/


/******************************************************************************
 * Function:      HDISHIM_EnablePCMMixing()
 * Inputs:         enable
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This function will start or stop PCM helper device application.
 ******************************************************************************/
HDI_STATUS HDISHIM_EnablePCMMixing(DEVICE_NO dev_no,BOOLEAN enable)
{
    HDI_STATUS status=OK;
#if defined(SHIM_PCM_HELPER_SUPPORT)
    int32_t retval=0;
    int i;
    int decoder=0;
    PCMPLAYER_DESC pcmplayer_list;
    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"enable  :%d",enable);
    for(i=0;i<MAX_NO_PCM_PLAYER;i++)
    {
        pcmplayer_list.device_no = i;



        if(!gPCMPlayer[i].isPcmPlayerWeightConfigured && (enable==TRUE))
        {
            AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"pcm player weight not configured by CORE hence not starting the application");
            status=NOT_OK;
            pcmplayer_list.pcmPlayerWeight=50;

            HDISHIM_ConfigurePCMMixWeightWithAudioDecoder(dev_no, pcmplayer_list);            

        }
    }
    if(enable==TRUE)
    {
        do
        {
            if(gAudioDecoder[decoder].state != SHIM_DECODER_RUNNING)
            {
                AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"audio decoder not running hence not starting the pcm device, decoder state=%d",gAudioDecoder[decoder].state);
                status=NOT_OK;
                break;
            }
            else
            {
                /*query for number of PCM devices supported by PCM helper*/
                retval = SHIMInitAndStartPCMDevices();
                if(retval)
                {
                    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"SHIMInitAndStartPCMDevices failed");
                    status=NOT_OK;
                    break;
                }
                status = NOT_OK;
                if((gPCMPlayer[0].state >= SHIM_DECODER_CONFIGURED && gPCMPlayer[0].state != SHIM_DECODER_RUNNING))
                {

                    if(g_is_44_1_suported==true)
                    {

                        gPCMPlayer[0].config.source=PCM_PLAYER_INPUT_MEMORY;
                        gPCMPlayer[0].config.sourceDevice.name=NULL;
                        gPCMPlayer[0].config.sourceDevice.length=0;
                        gPCMPlayer[0].config.pcmSampleSize=PCM_PLAYER_PCM_SAMPLE_SIZE_16;
                        gPCMPlayer[0].config.pcmSampleRate=PCM_PLAYER_PCM_SAMPLE_RATE_44_1;
                        gPCMPlayer[0].config.pcmFlags |=PCM_PLAYER_PCM_FORMAT_LE;
                        gPCMPlayer[0].config.pcmFlags |= PCM_PLAYER_PCM_FORMAT_SIGNED;
                        gPCMPlayer[0].config.pcmFlags |=PCM_PLAYER_PCM_FORMAT_MONO;        
                        retval=PCMPLAYER_IOCTL(gPCMPlayer[0].fd,PCM_PLAYER_CONFIGURE,&gPCMPlayer[0].config);
                        if (retval != 0)
                        {
                            AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"IOCTL PCM_PLAYER_CONFIGURE returned error. errno = %d",errno);
                            status=NOT_OK;
                            break;
                        }
                    }

                    retval=PCMPLAYER_IOCTL(gPCMPlayer[0].fd,PCM_PLAYER_START,NULL);
                    if(retval!=OK)
                    {
                        AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"PCM_PLAYER_START failed with errno=%d",errno);
                        status=NOT_OK;
                        break;
                    }
                    else
                    {
                        AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"PCM_PLAYER_START success");
                        gPCMPlayer[0].state= SHIM_DECODER_RUNNING;
                        status = OK;
                    }
                }

            }
            break;
        }while(1);
    }
    else if(!enable)
    {
        /*call Function to stop device*/
        retval=SHIMStop_StartedPCMDevice();
        if(retval)
        {
            AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"STOP_StartedPCM Device failed with errno=%d",errno);

        }
        /*stop the pcm player device*/
        if(gPCMPlayer[0].state== SHIM_DECODER_RUNNING && gPCMPlayer[0].isPcmPlayerWeightConfigured)
        {
            retval=PCMPLAYER_IOCTL(gPCMPlayer[0].fd,PCM_PLAYER_STOP,NULL);
            if(retval!=OK)
            {
                AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"PCM_PLAYER_STOP failed with errno=%d",errno);
                status=NOT_OK;
                return status;
            }

            if(g_is_44_1_suported==true)
            { 
                gPCMPlayer[0].config.source=PCM_PLAYER_INPUT_MEMORY;
                gPCMPlayer[0].config.sourceDevice.name=NULL;
                gPCMPlayer[0].config.sourceDevice.length=0;
                gPCMPlayer[0].config.pcmSampleSize=PCM_PLAYER_PCM_SAMPLE_SIZE_16;
                gPCMPlayer[0].config.pcmSampleRate=PCM_PLAYER_PCM_SAMPLE_RATE_8;
                gPCMPlayer[0].config.pcmFlags |=PCM_PLAYER_PCM_FORMAT_LE;
                gPCMPlayer[0].config.pcmFlags |= PCM_PLAYER_PCM_FORMAT_SIGNED;
                gPCMPlayer[0].config.pcmFlags |=PCM_PLAYER_PCM_FORMAT_MONO;
                retval=PCMPLAYER_IOCTL(gPCMPlayer[0].fd,PCM_PLAYER_CONFIGURE,&gPCMPlayer[0].config);
                if (retval != 0)
                {
                    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"IOCTL PCM_PLAYER_CONFIGURE returned error. errno = %d",errno);
                    status=NOT_OK;
                    return status;
                }
            }

            gPCMPlayer[0].state=SHIM_DECODER_STOPPED;
            /*flush the rate buffer*/
            retval=PCMPLAYER_IOCTL(gPCMPlayer[0].fd,PCM_PLAYER_FLUSH_BUFFER,NULL);
            if(retval)
            {
                AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"PCM_PLAYER_FLUSH_BUFFER failed with errno=%d",errno);
                status=NOT_OK;
                return status;
            }
        }
        pcmplayer_list.pcmPlayerWeight=0;

        HDISHIM_ConfigurePCMMixWeightWithAudioDecoder(dev_no, pcmplayer_list);   
        gPCMPlayer[0].isPcmPlayerWeightConfigured=false;
    }
#else
    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"PCM HELPER not supported");
    status=FEATURE_NOT_SUPPORTED;
#endif
    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"status=%d",status);
    return status;

}



/******************************************************************************
 * Function:      HDISHIM_SetPcmSilenceThreshold(DEVICE_NO pcm_dev_no,BYTE threshold)
 * Inputs:        pcm_dev_no, threshold
 * Ouputs:        None
 * Returns:       int
 *                    OK/NOT_OK
 * Description:  This function will set the Silence Threshold value.
 ******************************************************************************/

HDI_STATUS HDISHIM_SetPcmSilenceThreshold(DEVICE_NO dev_no,BYTE threshold)
{

    HDI_STATUS status = OK;
#ifdef SHIM_PCM_HELPER_SUPPORT
    int res =0;
    XPCMSupportedVersion version;
    res=xpcm_get_supported_versions(&version);
    if(res)
    {
        AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"xpcm_get_supported_versions failed errno[%d]",errno);
    }

    if(version &XPCM_VTABLE_VERSION_V2)
    {

        AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"VERSION is %d",version);
        AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Got the supported Table");
        res = gPcmVtableV2.silence_threshold(pcmHandler[0],threshold);
        if(res==0)
        {
            AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"SET THRESHOLD SUCCESSFUL");
        }
        else
        {
            AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to set the THRESHOLD VALUE - errno:%d - error",errno);
            status =  NOT_OK;
            return status;
        }
    }
    else
    {
        AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Version being different ");
        status = NOT_OK;
        return status;
    }
#else
    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"PCM HELPER not supported");
    status=FEATURE_NOT_SUPPORTED;
#endif
    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"status=%d",status);
    return status;

}


/******************************************************************************
 * Function:      HDISHIM_ConfigurePCMMixWeightWithAudioDecoder()
 * Inputs:         pcmplayer_list
 * Ouputs:        none
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This function will configure audio decoder and PCM player weight at audio mixer level.
 ******************************************************************************/
HDI_STATUS HDISHIM_ConfigurePCMMixWeightWithAudioDecoder(DEVICE_NO dev_no,PCMPLAYER_DESC  pcmplayer_list)
{
    HDI_STATUS status=OK;
#if defined(SHIM_PCM_HELPER_SUPPORT)|| defined(SHIM_ENABLE_PCM_MIXING)

    int retval;
    int audioDecoderAttenuation;
    int pcmplayerAttenuation;
    float pcmPlayerWeight ;
    float audioDecoderWeight;

    pcmPlayerWeight = (float)(pcmplayer_list.pcmPlayerWeight/100.0);
    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"pcm player no:%d, pcm player weight %d  :%f",pcmplayer_list.device_no,pcmplayer_list.pcmPlayerWeight,pcmPlayerWeight);
    /* When audio mixer is connected to both AudioDecoder and PCM player,and when tone generation is called from higher layers,
       we have to set the attenuation values on the ports based on the formula attentuation=100 * 20 log(gain) run time  */

    /* Sum of gain applied on all the ports of the audioMixer should be 1. Based on the requirement we can
       increase the gain on one port and reduce it on the other port. Here in our configuration we want to give
       priority to voice/audio over the PCM player, hence on the port connected to audio decoder we are
       applying a gain of 0.7 and on the port applied to the PCM player we are applying a gain of 0.3
       Calculated attenuation values when gain is 0.5 , 0.5 on port1, port2 = {-602, -602}
       Calculated attenuation values when gain is 0.7 , 0.3 on port1, port2 = {-309, -1045}
       Calculated attenuation values when gain is 0.6 , 0.4 on port1, port2 = {-443, -795}
     */

    if((pcmPlayerWeight > SHIM_AUDIO_MIXER_TOTAL_WEIGHT)||(pcmPlayerWeight<0))
    {
        AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid PCM player mixing weight received with weight=%d",pcmplayer_list.pcmPlayerWeight);
        status=NOT_OK;
        return status;
    }
    else if(pcmPlayerWeight==0)
    {
        pcmplayerAttenuation=gAudioMixer[PRIMARY_AUDIO_MIXER_ID].MaxAudioMixerAttenuation;
        audioDecoderAttenuation=0;
    }
    else if(pcmPlayerWeight==1)
    {
        pcmplayerAttenuation= 0;
        audioDecoderAttenuation= gAudioMixer[PRIMARY_AUDIO_MIXER_ID].MaxAudioMixerAttenuation;
    }
    else
    {

        audioDecoderWeight=(float)(SHIM_AUDIO_MIXER_TOTAL_WEIGHT-pcmPlayerWeight);
        AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"audiodecoder weight calculated is %f",audioDecoderWeight);

        gPCMPlayer[0].isPcmPlayerWeightConfigured=TRUE;
        /*Run time Audio decoder attenuation calculation*/
        audioDecoderAttenuation=100 * 20*(log10(audioDecoderWeight));
        /*Run time PCM player attenuation calculation*/
        pcmplayerAttenuation=100 * 20*(log10(pcmPlayerWeight));
        AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"audioDecoderAttenuation=%d ,pcmplayerAttenuation=%d",audioDecoderAttenuation,pcmplayerAttenuation);
    }
    retval=SHIMApplyRuntimeAttenuationOnAudioMixer(PRIMARY_AUDIO_MIXER_ID,audioDecoderAttenuation,pcmplayerAttenuation);
    if(retval!=OK)
    {
        AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIMApplyRuntimeAttenuationOnAudioMixer failed with retval=%d",retval);
        status=NOT_OK;
    }
    gPCMPlayer[0].isPcmPlayerWeightConfigured=true;
#else
    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"PCM player not supported");
    status=FEATURE_NOT_SUPPORTED;

#endif
    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"status=%d",status);
    return status;

}
/******************************************************************************
 * Function:      GenerateTone
 * Inputs:         duration - time duration until which the tone has to be generated.
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This function is used to generate tone for a specified amount of time.
 ******************************************************************************/
unsigned int GenerateTone(int duration)
{
    int rval = OK;
#ifdef PCM_PLAYER
    int rv;
    UBYTE os_err = OS_NO_ERR;
    PCMPlayerCapsV0 *pcmCaps;
    PCMPlayerTone pcmTone;
    int i=0; /* Currently there is only one PCM Player, hence hardcoding the index to 0 */

    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"Duration  :%d",duration);

    OSSemPend(gPCMPlayer[i].sem,0,&os_err);
    if (os_err!=OS_NO_ERR)
    {
        AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to acquire the semaphore for pcmPlayer");
        return NOT_OK;
    }

    if ((gPCMPlayer[i].state == SHIM_DECODER_STOPPED) || (gPCMPlayer[i].state == SHIM_DECODER_CONFIGURED))
    {
        pcmCaps=(PCMPlayerCapsV0 *)(gPCMPlayer[i].capsEx.capability);
        pcmTone.attenuation=0;

        /*SHIM_CONFIG_ATTENUATION_STEP_VALUE is defined since in some of the box the bleep sound
          vibrates when we scan the transponder diagnostic. It happens when the toneAttenuationStep
          value is 1.We have explicitly defined the SHIM_CONFIG_ATTENUATION_STEP_VALUE value
          in configuration file to get the proper bleep sound.The value is set to 1 if it is
          not defined in the project configuration file*/
        pcmTone.frequency=(pcmCaps->toneFrequencyMin)*10*
                          ((pcmCaps->toneAttenuationStep)*SHIM_CONFIG_ATTENUATION_STEP_VALUE);

        if(pcmTone.frequency >pcmCaps->toneFrequencyMax)
        {
            pcmTone.frequency =  pcmCaps->toneFrequencyMin+ (10*pcmCaps->toneFrequencyStep);
        }

        rv=PCMPLAYER_IOCTL(gPCMPlayer[i].fd,PCM_PLAYER_TONE_START,&pcmTone);
        if (rv != 0)
        {
            AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"IOCTL PCM_PLAYER_TONE_START returned error. errno =%d ",errno);
            rval=NOT_OK;
        }
        else
        {
            gPCMPlayer[i].state=SHIM_DECODER_RUNNING;
            OSTimeDly(duration);
            rv=PCMPLAYER_IOCTL(gPCMPlayer[i].fd,PCM_PLAYER_TONE_STOP,NULL);
            if (rv != 0)
            {
                AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"IOCTL PCM_PLAYER_TONE_STOP returned error. errno = %d",errno);
                rval = NOT_OK;
            }
            gPCMPlayer[i].state=SHIM_DECODER_STOPPED;
        }
    }
    else
    {
        AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"PCM Player is not in STOPPED/CONFIGURED state");
    }

    OSSemPost(gPCMPlayer[i].sem);

    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"Status : %s",((rval == OK)?"SUCCESS":"ERROR"));
    return rval;
#else
    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"Duration  :%d",duration);
    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"PCM_PLAYER is not defined/present.");
    rval=FEATURE_NOT_SUPPORTED;

#endif
    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"rval= : %d",rval);
    return rval;
}

#ifdef SHIM_ENABLE_PCM_MIXING

/******************************************************************************
 * Function:      SHIM_ConfigureAndStartPcmPlayer()
 * Inputs:        Pcm Decoder No, Channels, SampleRate and Sample Size of PCM Data
 * Ouputs:        none
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:   Function to Configure and Start PCM Player
 ******************************************************************************/
HDI_STATUS SHIM_ConfigureAndStartPcmPlayer(USHORT decoder_no,USHORT channels,USHORT sampleRate,USHORT sampleSize)
{
    HDI_STATUS retval = OK;
    HDI_STATUS rval = OK;
    PCMPLAYER_DESC pcmplayer_list;
    UBYTE err;
    OSSemPend(gPCMPlayer[decoder_no].sem,0,&err);
    do
    {
        switch(sampleRate)
        {
            case SAMPLE_RATE_8:
                gPCMPlayer[decoder_no].config.pcmSampleRate = PCM_PLAYER_PCM_SAMPLE_RATE_8;
                break;
            case SAMPLE_RATE_11:
                gPCMPlayer[decoder_no].config.pcmSampleRate = PCM_PLAYER_PCM_SAMPLE_RATE_11_025;
                break;
            case SAMPLE_RATE_12:
                gPCMPlayer[decoder_no].config.pcmSampleRate = PCM_PLAYER_PCM_SAMPLE_RATE_12;
                break;
            case SAMPLE_RATE_16:
                gPCMPlayer[decoder_no].config.pcmSampleRate = PCM_PLAYER_PCM_SAMPLE_RATE_16;
                break;
            case SAMPLE_RATE_22:
                gPCMPlayer[decoder_no].config.pcmSampleRate = PCM_PLAYER_PCM_SAMPLE_RATE_22_05;
                break;
            case SAMPLE_RATE_24:
                gPCMPlayer[decoder_no].config.pcmSampleRate = PCM_PLAYER_PCM_SAMPLE_RATE_24;
                break;
            case SAMPLE_RATE_32:
                gPCMPlayer[decoder_no].config.pcmSampleRate = PCM_PLAYER_PCM_SAMPLE_RATE_32;
                break;
            case SAMPLE_RATE_44:
                gPCMPlayer[decoder_no].config.pcmSampleRate = PCM_PLAYER_PCM_SAMPLE_RATE_44_1;
                break;
            case SAMPLE_RATE_48:
                gPCMPlayer[decoder_no].config.pcmSampleRate = PCM_PLAYER_PCM_SAMPLE_RATE_48;
                break;
            case SAMPLE_RATE_64:
                gPCMPlayer[decoder_no].config.pcmSampleRate = PCM_PLAYER_PCM_SAMPLE_RATE_64;
                break;
            case SAMPLE_RATE_88:
                gPCMPlayer[decoder_no].config.pcmSampleRate = PCM_PLAYER_PCM_SAMPLE_RATE_88_2;
                break;
            case SAMPLE_RATE_96:
                gPCMPlayer[decoder_no].config.pcmSampleRate = PCM_PLAYER_PCM_SAMPLE_RATE_96;
                break;
            default:
                retval = NOT_OK;
                break;
        }
        switch(sampleSize)
        {
            case SAMPLE_SIZE_16: 
                gPCMPlayer[decoder_no].config.pcmSampleSize = PCM_PLAYER_PCM_SAMPLE_SIZE_16;
                break;
            case SAMPLE_SIZE_18: 
                gPCMPlayer[decoder_no].config.pcmSampleSize = PCM_PLAYER_PCM_SAMPLE_SIZE_18;
                break;
            case SAMPLE_SIZE_20: 
                gPCMPlayer[decoder_no].config.pcmSampleSize = PCM_PLAYER_PCM_SAMPLE_SIZE_20;
                break;
            case SAMPLE_SIZE_24: 
                gPCMPlayer[decoder_no].config.pcmSampleSize = PCM_PLAYER_PCM_SAMPLE_SIZE_24;
                break;
            default:
                retval = NOT_OK;
                break;
        }
        switch(channels)
        {
            case MONO_CHANNEL: 
                gPCMPlayer[decoder_no].config.pcmFlags = PCM_PLAYER_PCM_FORMAT_MONO;    // Format Flags have changed as per pcmformat.h
                break;
            case STEREO_CHANNEL:
                gPCMPlayer[decoder_no].config.pcmFlags = PCM_PLAYER_PCM_FORMAT_STEREO;
                break;
            default:
                retval = NOT_OK;
        }
        if(retval == NOT_OK)
        {
            break;
        }
        gPCMPlayer[decoder_no].config.source=PCM_PLAYER_INPUT_MEMORY;
        gPCMPlayer[decoder_no].config.sourceDevice.name=NULL;
        gPCMPlayer[decoder_no].config.sourceDevice.length=0; 
        gPCMPlayer[decoder_no].config.pcmFlags |=PCM_PLAYER_PCM_FORMAT_LE;
        gPCMPlayer[decoder_no].config.pcmFlags |=PCM_PLAYER_PCM_FORMAT_SIGNED;
        gPCMPlayer[decoder_no].isPcmPlayerWeightConfigured=FALSE;
        rval=PCMPLAYER_IOCTL(gPCMPlayer[decoder_no].fd,PCM_PLAYER_CONFIGURE,&gPCMPlayer[0].config);
        if (rval != 0)
        {
            AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"IOCTL PCM_PLAYER_CONFIGURE returned error. errno = %d",errno);
            retval=NOT_OK;
            break;
        }
        gPCMPlayer[decoder_no].state= SHIM_DECODER_CONFIGURED;
        pcmplayer_list.pcmPlayerWeight=50;
        HDISHIM_ConfigurePCMMixWeightWithAudioDecoder(decoder_no, pcmplayer_list);
        gPCMPlayer[decoder_no].isPcmPlayerWeightConfigured=true;


        /*For avoiding overlapping audiomixer deattach and PCM player start */
        OSSemPend(gAudioMixer[PRIMARY_AUDIO_MIXER_ID].pSem,OS_NO_TIMEOUT,&err);

        retval=PCMPLAYER_IOCTL(gPCMPlayer[decoder_no].fd,PCM_PLAYER_START,NULL);
        if(retval!=OK)
        {
            AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"PCM_PLAYER_START failed with errno=%d",errno);
            retval=NOT_OK;
            OSSemPost(gAudioMixer[PRIMARY_AUDIO_MIXER_ID].pSem);
            break;
        }
        else
        {
            printf("PCM_PLAYER_START success");
            gPCMPlayer[decoder_no].state= SHIM_DECODER_RUNNING;
            OSSemPost(gAudioMixer[PRIMARY_AUDIO_MIXER_ID].pSem);
            retval= OK;
        }
    }while(0);
    OSSemPost(gPCMPlayer[decoder_no].sem);
    return retval;
}

/******************************************************************************
 * Function:      SHIM_Handle_PcmStop()
 * Inputs:        decoderNo 
 * Ouputs:        none
 * Returns:       HDI_STATUS 
 *                    OK/NOT_OK
 * Description:  This function will STOP and Flush the decoder data  
 ******************************************************************************/
HDI_STATUS SHIM_Handle_PcmStop( int decoderNo )            
{
    HDI_STATUS status=OK;
    int retval;
    PCMPLAYER_DESC pcmplayer_list;
    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"decoderNo  :%d",decoderNo);
    if(gPCMPlayer[decoderNo].state== SHIM_DECODER_RUNNING && gPCMPlayer[decoderNo].isPcmPlayerWeightConfigured)
    {
        retval=PCMPLAYER_IOCTL(gPCMPlayer[decoderNo].fd,PCM_PLAYER_STOP,NULL);
        if(retval!=OK)
        {
            AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"PCM_PLAYER_STOP failed with errno=%d",errno);
            status=NOT_OK;
            return status;
        }

        if(g_is_44_1_suported==true)
        {
            gPCMPlayer[0].config.source=PCM_PLAYER_INPUT_MEMORY;
            gPCMPlayer[0].config.sourceDevice.name=NULL;
            gPCMPlayer[0].config.sourceDevice.length=0;
            gPCMPlayer[0].config.pcmSampleSize=PCM_PLAYER_PCM_SAMPLE_SIZE_16;
            gPCMPlayer[0].config.pcmSampleRate=PCM_PLAYER_PCM_SAMPLE_RATE_8;
            gPCMPlayer[0].config.pcmFlags |=PCM_PLAYER_PCM_FORMAT_LE;
            gPCMPlayer[0].config.pcmFlags |= PCM_PLAYER_PCM_FORMAT_SIGNED;
            gPCMPlayer[0].config.pcmFlags |=PCM_PLAYER_PCM_FORMAT_MONO;
            retval=PCMPLAYER_IOCTL(gPCMPlayer[0].fd,PCM_PLAYER_CONFIGURE,&gPCMPlayer[0].config);
            if (retval != 0)
            {
                AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"IOCTL PCM_PLAYER_CONFIGURE returned error. errno = %d",errno);
                status=NOT_OK;
                return status;
            }
        }

        gPCMPlayer[decoderNo].state=SHIM_DECODER_STOPPED;
        /*flush the rate buffer*/
        retval=PCMPLAYER_IOCTL(gPCMPlayer[decoderNo].fd,PCM_PLAYER_FLUSH_BUFFER,NULL);
        if(retval)
        {
            AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"PCM_PLAYER_FLUSH_BUFFER failed with errno=%d",errno);
            status=NOT_OK;
            return status;
        }
    }
    pcmplayer_list.device_no = decoderNo;
    pcmplayer_list.pcmPlayerWeight=0;

    HDISHIM_ConfigurePCMMixWeightWithAudioDecoder(decoderNo, pcmplayer_list);
    gPCMPlayer[0].isPcmPlayerWeightConfigured=false;
    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"status=%d",status);
    return status;
}
/******************************************************************************
 * Function:      SHIM_Handle_PcmPlay()
 * Inputs:        Decoder Number,Data Length,,pcmData
 * Ouputs:        none
 * Returns:       HDI_STATUS 
 *                    OK/NOT_OK
 * Description:  This function will write PCM data provided by core to the PCM Device  
 ******************************************************************************/
HDI_STATUS SHIM_Handle_PcmPlay( int decoderNo,int* pcmDataLength,char* pcmData)            
{
    int num=0;/* variable to hold number of bytes written into pcmplayer at a time */
    int totalWrittenlength=0;/*variable to hold total bytes written at any point of time to pcmplayer*/
    HDI_STATUS retval=NOT_OK;
    do
    {
        if(pcmData != NULL)
        {
            AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"ticks[%d]",OSTimeGet());
            /*using gPCMPlayer[0] since there is only one pcmDevice .To be handled in future when the number of pcmDevices is more*/
            if(gPCMPlayer[decoderNo].state!=SHIM_DECODER_RUNNING)
            {
                AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"PCM player not running thus not handling the data from helper and stopping the pcm device");
            }
            else
            {
                while(1)
                {
                    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_LOW,"ticks[%d] before writing pcm data",OSTimeGet());
                    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_LOW,"About to Write pcmDataLength = %d\n",*pcmDataLength);
                    num=write(gPCMPlayer[decoderNo].fd,&pcmData[totalWrittenlength],*pcmDataLength);
                    if(num==-1)
                    {
                        AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Could not write audio data into PCM player");
                        retval=NOT_OK;
                        break;
                    }
                    totalWrittenlength+=num;
                    (*pcmDataLength)-=num;
                    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_LOW,"total data length written=%d, data length remaining=%d",totalWrittenlength,*pcmDataLength);
                    if(*pcmDataLength==0)
                    {
                        AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_LOW,"ticks[%d] after writing pcm data",OSTimeGet());
                        retval = OK;
                        break;
                    }
                }
            }
        }
    }
    while(0);
    return retval;
}


/******************************************************************************
 * Function:      SHIMPcmPlayerWriteTask()
 * Inputs:        none
 * Ouputs:        none
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:   This Task will write PCM data provided by core to the PCM Device
 ******************************************************************************/
void SHIMPcmPlayerWriteTask(void *pdata)
{
    HDI_STATUS status;
    OSMsg * msg;
    SHIM_PcmPlayerPayload_t payload = {0,0,NULL};
    unsigned long int current_time;
    unsigned long int queue_timeout; /* Sign is required */
    unsigned long int pcmDataLength=0;
    UBYTE os_err;

    SHIM_PCMPLAYER_QUEUE = OSQCreate(shim_pcmplayer_queue, SHIM_PCMPLAYER_QUEUE_SIZE);
    if(SHIM_PCMPLAYER_QUEUE == NULL)
    {
        AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSQCreate fails during the creation of SHIM_PCMPLAYER_QUEUE");
        return;
    }
    queue_timeout = SHIM_INFINITE_TIMEOUT;
    while(1)
    {
        msg = OSQPend(SHIM_PCMPLAYER_QUEUE, queue_timeout, &os_err);
        current_time = OSTimeGet();
        if(OS_NO_ERR == os_err)
        {
            if(msg)
            {
                switch(msg->msg_ev)
                {
                    case PCM_PLAYER_PLAY_EVENT:
                        /*handle the pcm player events*/
                        payload=(*(SHIM_PcmPlayerPayload_t *)(msg->msg_pl));
                        SHIM_Handle_PcmStop(0);
                        status = SHIM_ConfigureAndStartPcmPlayer(0,payload.channels,payload.sampleRate,payload.sampleSize);
                        if(status == OK)
                        {
                            pcmDataLength = payload.length;
                            status=SHIM_Handle_PcmPlay(payload.decoder_no,&pcmDataLength,payload.pcmBuffer);
                            if(OK != status)
                            {
                                AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIMHandlerPcmPlayerEvents failed returned %d",status);
                            } 
                            free(payload.pcmBuffer);
                        }
                        break;
                    case PCM_PLAYER_STOP_EVENT:
                        SHIM_Handle_PcmStop(0);
                        break;
                    default:
                        AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"PCM Player Event Not Handled");
                        break;
                }
            }
            OSFreeMsgBuffer(msg);
        }
    }
    return;
}


/******************************************************************************
 * Function:      HDISHIM_PcmPlayerStartStop()
 * Inputs:        Boolean Start, PCM Data Structure
 * Ouputs:        none
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:   This function will post to PCM Write task based on play request from core
 ******************************************************************************/
HDI_STATUS HDISHIM_PcmPlayerStartStop(BOOLEAN start,PCM_Data *pcmData)
{
    OSMsg *msg;
    UBYTE os_err;
    HDI_STATUS status = NOT_OK;
    HDI_STATUS retval = NOT_OK;
    SHIM_PcmPlayerPayload_t payload = {0,0,0,0,0,NULL};
    if(start)
    { 
        if(pcmData != NULL)
        {  
            payload.length = pcmData->length; 
            payload.decoder_no = 0;
            payload.channels = pcmData->channels;
            payload.sampleRate = pcmData->sampleRate;
            payload.sampleSize = pcmData->sampleSize;
            payload.pcmBuffer = malloc(pcmData->length);
            if(payload.pcmBuffer != NULL)
            {
                memcpy( payload.pcmBuffer,pcmData->pcmBuffer,pcmData->length ); 
                msg = OSGetMsgBuffer(sizeof(SHIM_PcmPlayerPayload_t), &os_err);
                if (os_err == OS_NO_ERR)
                { 
                    memcpy(msg->msg_pl, &payload, sizeof(payload));   
                    msg->msg_ev = PCM_PLAYER_PLAY_EVENT;
                    status = OSQPost(SHIM_PCMPLAYER_QUEUE, msg, OSGetTaskID(), PCM_WRITER_PRIORITY, PCM_PLAYER_PLAY_EVENT);
                    if(status != OS_NO_ERR)
                    {
                        AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to post to the SHIM_DECODER_QUEUE , error : 0x%x",status);
                        OSFreeMsgBuffer(msg);
                    }
                    else
                    {
                        AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," : PCM_PLAYER_PLAY_EVENT Posted");
                        retval = OK;
                    }
                }
            }
        }
    }
    else
    {
        msg = OSGetMsgBuffer(0, &os_err);
        if (os_err == OS_NO_ERR)
        {
            status = OSQPost(SHIM_PCMPLAYER_QUEUE, msg, OSGetTaskID(), PCM_WRITER_PRIORITY, PCM_PLAYER_STOP_EVENT);
            if(status != OS_NO_ERR)
            {
                AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to post to the SHIM_DECODER_QUEUE , error : 0x%x",status);
                OSFreeMsgBuffer(msg);
            }
            else
            {
                AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," : PCM_PLAYER_PLAY_EVENT Posted");
                retval = OK;
            }
        }
        retval = OK;
    }
    return retval;
}
#endif

/******************************************************************************
 * Function:      HDISHIM_PcmPlayerInjectData()
 * Inputs:        PCM Data Structure
 * Ouputs:        none
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:   This function will play the PCM data based on play request from core
 ******************************************************************************/
HDI_STATUS HDISHIM_PcmPlayerInjectData(PCM_Data *pcmData)
{
    HDI_STATUS status = OK;
    UBYTE os_err;

#ifdef SHIM_ENABLE_PCM_MIXING
    if((pcmData != NULL) && (FALSE == g_all_devices_closed))
    {
        /* As there is single PCM player is used, player number is hardcoded to 0,
        it need to modified if required in future */
        if (!gPCMPlayer[0].isPcmPlayerWeightConfigured) {
            SHIM_Handle_PcmStop(0);
            AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDISHIM_PcmPlayerPlay PCM stop is done Configuring PCM player channel=%d Samplerate=%d samplesize=%d"
                 , pcmData->channels, pcmData->sampleRate, pcmData->sampleSize);
            status = SHIM_ConfigureAndStartPcmPlayer(0,pcmData->channels,pcmData->sampleRate,pcmData->sampleSize);
            AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDISHIM_PcmPlayerPlay PCM configure is done status = %d", status);
        }

        if (status == OK)
        {
            AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDISHIM_PcmPlayerPlay PCM Play pcmData->length = %d", pcmData->length);

            OSSemPend(gAudioMixer[PRIMARY_AUDIO_MIXER_ID].pSem,OS_NO_TIMEOUT,& os_err);
            if(os_err!=OS_NO_ERR)
            {
                AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_ERROR,"Failed to acquire semaphore");
                return NOT_OK;
            }

            status=SHIM_Handle_PcmPlay(0,&pcmData->length,pcmData->pcmBuffer);
            if(OK != status)
            {
                AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIMHandlerPcmPlayerEvents failed returned %d",status);
            }
            OSSemPost(gAudioMixer[PRIMARY_AUDIO_MIXER_ID].pSem);
        }
    }
#endif /* SHIM_ENABLE_PCM_MIXING*/
    return status;
}

/******************************************************************************
 * Function:      HDISHIM_PcmPlayerStopInjectingData()
 * Inputs:        none
 * Ouputs:        none
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:   This function will stop the PCM play
 ******************************************************************************/
HDI_STATUS HDISHIM_PcmPlayerStopInjectingData(void)
{
    HDI_STATUS status = OK;
    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"HDISHIM_PcmPlayerStopInjectingData Enter");

#ifdef SHIM_ENABLE_PCM_MIXING
    if(FALSE == g_all_devices_closed)
    {
        status = SHIM_Handle_PcmStop(0);
    }
#endif /* SHIM_ENABLE_PCM_MIXING */

    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"HDISHIM_PcmPlayerStopInjectingData Exit");
    return status;
}

