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
*  File Name           :  shim_audio.c
*  Author               :
*  Originated          :  18/11/2008
*
*  Description         :  Implementation of Video decoder module
*
******************************************************************************
*  Modification History  (Ref. CVS for Modification History)
*  ---------------------------------------------------------------------------
*  $Revision:   1.0  $$Author:                             $$Date:                                    $
*  $Revision:   1.1  $$Author:   Sridhar Gaddam  $$Date:   Nov 18 2008 19:09:29  $
*******************************************************************************/
/*
CQ=>ULive00621527--SHIM 2.0:: Feature diversity changes to be implemented in main stream
CQ=>ULive00653887 - Audio is heard after coming out of standby mode with MUTE icon on the screen - v1.19
CQ=>ULive00751793=>Attenuating the audio decoder output run time at the audio mixer level in order to mix the PCM tone to be generated v1.50
CQ=>ULive00782853[IN Lab EVO Tsky HD PVR] - Xpush - Mute key is not functioning on playback of a Xpush event. v1.60
CQ=>ULive00857488-Compilation warnings are observed in SHIM v1.72
CQ=>ULive00870451-Enhance the SHIM2 debugs for more loglevels and support for induvidually enabling more log levels v1.81
CQ=>ULive00884629-Segregation of interface entry/exit logs from internal entry exit logs v1.87
CQ=>ULive00571323 - Dual SPDIF implementation will not work if spdifID = 1 is returned from ioctl_HDMI_GET_CONNECTION_IDS v1.89
CQ=>ULive01148252 - SHIM2.0 changes to support boxes with only HD ports and NO analog ports - v2.53
CQ=>ULive01265647 - SHIM Power management via power helper support -v2.73
CQ=>ULive01741319 - Initial SHIM transcoding changes CI_373
CQ=>ULive02061761 - Display Welcome Image using drivers CI_475
CQ=>ULive02380547 - CLONE of 1747241: [SHIM]Power management Passive standby suspend support
CQ=>ULive02393296 - Audio is not heard after pressing mute and unmute [Recovery - change digital audio output from stereo to DD]
*/

#include <math.h>
#include "shim_output.h"
#include "shim_debug.h"
#include "shim_digitaloutlet.h"
#include "shim_decoder.h"
#include"shim_audioout.h"
#include "hdishim_transcoder.h"
#include "shim_audiodecoder.h"

/******************************************************************************
 *  Variable declaration
 *******************************************************************************/
OS_EVENT *gAudioOutSem = NULL;
static BYTE current_hdi_volume_level_left;
static BYTE current_hdi_volume_level_right;
static int current_hdi_mute_status;
#ifdef SHIM_CONFIG_SPDIF_CINCH_SUPPORT
 extern int gSPDIFCinchFD;
#endif
#ifdef SHIM_CONFIG_SPDIF_TOSLINK_CINCH_SUPPORT
extern int f_TOSLINK_CinchFd;
#endif
extern SHIM_AUDIO_DECODER gAudioDecoder[];
/******************************************************************************
 *  Function Prototypes
 *******************************************************************************/
 HDI_STATUS SHIMAttachAudioDevices(uint8_t decoderNumber);
extern HDI_STATUS SHIMSetupAudioOutputDevice(char *devName);
extern HDI_STATUS SHIMInitializeSPDIF(void);
extern HDI_STATUS SHIMSetupAudioMixer(int  audiomixer);
extern HDI_STATUS VoOpenAVOutlet(char *devName, int *pFd);
extern HDI_STATUS VoCloseAVOutlet(int *pFd);
extern HDI_STATUS SHIMDigitalAudioOutputMuteControl(SHIM_MUTE_STATUS muteStatus);
extern HDI_STATUS SHIMAttachAudioMixer(int audiomixer,char *device)	;
extern HDI_STATUS SHIMAttachSPDIFDevice(int iIndex,int decoderNumber);
extern HDI_STATUS SHIMSetAnalogueAudioLevels(BYTE left_level, BYTE right_level);
extern HDI_STATUS SHIMSetDigitalAudioLevels(BYTE left_level, BYTE right_level);
extern HDI_STATUS SHIMAnalogueAudioOutputMuteControl(SHIM_MUTE_STATUS muteStatus);
extern HDI_STATUS SHIMOperateAudioOutput(OPERATING_MODES  mode );
extern HDI_STATUS SHIMOperateSPDIFFormatter(int iIndex,OPERATING_MODES  mode );
extern HDI_STATUS SHIMGetAudioDecoderName(int decoder, char *name);
extern HDI_STATUS SHIMInitializeAudioOutput(void);
extern HDI_STATUS SHIMAttachAudioOutput(void);
extern SHIM_MUTE_STATUS SHIM_GetAudioOutMuteStatus(void);
#ifdef PCM_PLAYER
extern HDI_STATUS SHIMGetPcmPlayerName(int pcmNumber,char *name);
#endif
HDI_STATUS HDIGetCurrentAudioLevels(BYTE *left_level, BYTE* right_level);
HDI_STATUS HDIGetCurrentMutestatus(int *mute_status);

#if defined(SHIM_AUDIOCAPTURE_SUPPORTED) ||defined(SHIM_FFV_SUPPORTED)
HDI_STATUS SHIMInitAudioCapture(void);
#endif

#ifdef SHIM_FFV_SUPPORTED
HDI_STATUS SHIMTerminateAudioCapture(void);
#endif

#ifdef SHIM_AUDIOCAPTURE_SUPPORTED
HDI_STATUS SHIMPulseMuteUnMute(int mute_status);
HDI_STATUS SHIMPulseSetVolume(int vol_level);
int SHIMGetPulseAudioState(void);
#endif

#ifdef STEREO_AUDIO_CINCH_SUPPORTED
HDI_STATUS SHIM_STEREO_Cinch_Init(void);
HDI_STATUS SHIM_STEREO_Cinch_Open(void);
HDI_STATUS SHIM_STEREO_Cinch_Close(void);
#endif /* STEREO_AUDIO_CINCH_SUPPORTED */

/******************************************************************************
 * Function:      AOInit()
 * Inputs:         None
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This API will open and initialises the Audio Output Devices.
 ******************************************************************************/
HDI_STATUS AOInit(void)
{
    HDI_STATUS retval = OK;
    int count;


    AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_FUNCTION_ENTRY,"");

    do
    {
        if( NULL != gAudioOutSem )
	   {
		  AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,SHIM_LOG_DEBUG_HIGH,"AOInit done already");
		  return OK;
        }

        AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,SHIM_LOG_DEBUG_HIGH,"Creating the audio semaphore ");
        /* Create a semaphore which will be used for synchronization of audio devices */
        gAudioOutSem = OSSemCreate(1);
        if(gAudioOutSem == NULL)
        {
            AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,SHIM_LOG_ERROR,"Failed to create semaphore for audio module.");
            return NOT_OK;
        }

        ENTER_PROTECTED_AUDIO_OUT();
#ifdef STEREO_AUDIO_CINCH_SUPPORTED
        retval = SHIM_STEREO_Cinch_Init();
        if(retval !=OK)
        {
            AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,SHIM_LOG_ERROR,"Failed to Initialize Stereo Cinch Device");
            break;
        }
#endif

#ifdef AUDIO_OUT_PUT_SUPPORTED
        retval=SHIMInitializeAudioOutput();
        if (retval !=OK)
        {
            AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,SHIM_LOG_ERROR,"SHIMInitializeAudioOutout returned error.");
            retval=NOT_OK;
            break;
        }
#endif

	    AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,SHIM_LOG_DEBUG_HIGH,"Informing CORE MinVolume: %d, MaxVolume: %d",EPG_MIN_VOLUME,EPG_MAX_VOLUME);
        retval=CORESetAudioLimits((BYTE)EPG_MIN_VOLUME, (BYTE)EPG_MAX_VOLUME, FALSE);
        if(retval != OK)
        {
        	AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,SHIM_LOG_ERROR,"CORESetAudioLimits returned error (%d) ",retval);
        	retval = NOT_OK;
        }
#ifdef SPDIF_SUPPORTED
        retval = SHIMInitializeSPDIF();
        if (retval !=OK)
        {
            AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,SHIM_LOG_ERROR,"SHIMInitializeSPDIF returned error.");
            retval=NOT_OK;
            break;
        }
#endif
#ifdef AUDIO_MIXER_SUPPORTED
       for ( count=0;count<SHIM_MAX_NUM_OF_AUDIO_MIXER; ++count)
       {
           retval = SHIMSetupAudioMixer(count);
           if (retval !=OK)
           {
               AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,SHIM_LOG_ERROR,"SHIMSetupAudioMixer returned error.");
               retval=NOT_OK;
               break;
           }
       }
#if defined(SHIM_AUDIOCAPTURE_SUPPORTED) ||defined(SHIM_FFV_SUPPORTED)
       retval = SHIMInitAudioCapture();
       if (retval !=OK)
       {
            AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,SHIM_LOG_ERROR,"SHIMInitAudioCapture returned error.");
            retval=NOT_OK;
            break;
       }
#endif
#endif
    }while(0);

    LEAVE_PROTECTED_AUDIO_OUT();
    AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_FUNCTION_EXIT,"Status : %s",((retval == OK)?"SUCCESS":"ERROR"));
    return retval;
}

/******************************************************************************
 * Function:      AOInit()
 * Inputs:         mode - Operating mode
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This API will set the operating mode of the Audio outputs
 ******************************************************************************/
HDI_STATUS AOSetOpMode(OPERATING_MODES mode)
{
    HDI_STATUS retval = OK;

    AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_FUNCTION_ENTRY,"mode = %d (where 0 = NORMAL, 1 = STANDBY) ", mode);

    ENTER_PROTECTED_AUDIO_OUT();

    switch(mode)
    {
        case NORMAL_MODE:
            /* Open Outlet Devices */
#if defined(STEREO_AUDIO_CINCH_SUPPORTED)
            retval = SHIM_STEREO_Cinch_Open();
            if(retval != OK)
            {
                AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,SHIM_LOG_ERROR,"Failed to open Stereo outlet %u", retval);
            }
#endif

#if defined(SHIM_CONFIG_SPDIF_CINCH_SUPPORT)
            /* Open SPDIF cinch  device */
            retval = SHIM_DIGITAL_OUTLET_Open(SPDIFCINCH_DEVICE, &gSPDIFCinchFD);
            if(retval != OK)
            {
                AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,SHIM_LOG_ERROR,"SHIM_DIGITAL_OUTLET_open for SPDIF cinch  returned %u", retval);
            }
#endif /* SHIM_CONFIG_SPDIF_CINCH_SUPPORT */

#ifdef SHIM_CONFIG_SPDIF_TOSLINK_CINCH_SUPPORT
            if(f_TOSLINK_CinchFd==-1)
            {
                /* Open TOS Link cinch  device */
                retval = SHIM_DIGITAL_OUTLET_Open(TOSLINK_DEVICE, &f_TOSLINK_CinchFd);
                if(retval != OK)
                {
                    AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,SHIM_LOG_ERROR,"SHIM_DIGITAL_OUTLET_open for TOSLink cinch  returned %u", retval);
                }
            }
#endif
#if defined(AUDIO_OUT_PUT_SUPPORTED)
            retval=SHIMOperateAudioOutput(mode);
            if(retval != OK)
            {
                AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,SHIM_LOG_ERROR,"SHIMOperateAudioOutput (TURN_ON) returned error");
            }
#endif
#if defined (SPDIF_SUPPORTED)
            if(SHIM_CONFIG_NUM_SPDIF_DEVICES == 2)
            {
                /*when we have 2 spdifs , reopen Spdif0 in NORMAL Mode if its not opened.
                because  In STANDBY MODE Spdif0 is closed*/
                retval=SHIMOperateSPDIFFormatter(0,mode);
                if(retval != OK)
                {
                    AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,SHIM_LOG_ERROR,"SHIMOperateSPDIFFormatter (TURN_ON) returned error");
                }
            }
#endif
            break;
        case STANDBY_MODE:
	   case SHUTDOWN_MODE:
            /* Close Outlet Devices */
#if defined(STEREO_AUDIO_CINCH_SUPPORTED)
            retval = SHIM_STEREO_Cinch_Close();
            if(retval != OK)
            {
                AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,SHIM_LOG_ERROR,"Failed to close Stereo outlet %u", retval);
            }
#endif
#if defined (SHIM_CONFIG_SPDIF_CINCH_SUPPORT)
            /* close SPDIF cinch  device */
            retval = SHIM_DIGITAL_OUTLET_Close(&gSPDIFCinchFD);
            if(retval != OK)
            {
                AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,SHIM_LOG_ERROR,"SHIM_DIGITAL_OUTLET_close for SPDIF cinch  returned %u", retval);
            }
#endif /* SHIM_CONFIG_SPDIF_CINCH_SUPPORT */
#ifdef SHIM_CONFIG_SPDIF_TOSLINK_CINCH_SUPPORT
            /* close TOSLink cinch  device */
            retval = SHIM_DIGITAL_OUTLET_Close(&f_TOSLINK_CinchFd);
            if(retval != OK)
            {
                AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,SHIM_LOG_ERROR,"SHIM_DIGITAL_OUTLET_close for TOSLink cinch  returned %u", retval);
            }
#endif
#if defined(AUDIO_OUT_PUT_SUPPORTED)
            retval=SHIMOperateAudioOutput(mode);
            if(retval != OK)
            {
                AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,SHIM_LOG_ERROR,"SHIMOperateAudioOutput (TURN_OFF) returned error");
            }
#endif
#if defined (SPDIF_SUPPORTED)
            if(SHIM_CONFIG_NUM_SPDIF_DEVICES == 2)
            {

                /*turn on all spdif devices*/
                /*when we have 2 spdifs , reopen Spdif0 in NORMAL Mode if its not opened.
                because  In STANDBY MODE Spdif0 is closed*/
                retval=SHIMOperateSPDIFFormatter(0,mode);
                if(retval != OK)
                {
                    AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,SHIM_LOG_ERROR,"SHIMOperateSPDIFFormatter (TURN_OFF) returned error");
                }
            }
#endif
            break;

        default:
            retval = PARAMETER_ERROR;
            break;
    }

    LEAVE_PROTECTED_AUDIO_OUT();
    AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_FUNCTION_EXIT,"Status : %s",((retval == OK)?"SUCCESS":"ERROR"));
    return retval;
}

/******************************************************************************
 * Function:      SHIMAttachAudioDevices()
 * Inputs:         decoderNumber - decoder number which has to be attached to the output devices
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This API will configure the audio path (from decoders to the output devices).
 ******************************************************************************/
HDI_STATUS SHIMAttachAudioDevices(uint8_t decoderNumber)
{
	HDI_STATUS retval = OK;
	char device[NDS_MAX_DEV_LENGTH];
        int iDevIndex;
	#ifdef PCM_PLAYER
	int pcmNumber=0;
	#endif
    int audiomixer = PRIMARY_AUDIO_MIXER_ID;
 	AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_FUNCTION_ENTRY,"decoderNumber = %d",decoderNumber);

     /*Always audio mixer is fixed to 0,incase of feature requirement where more than one audio is needed should revisit here*/

	ENTER_PROTECTED_AUDIO_OUT();

	do
	{
#ifdef AUDIO_MIXER_SUPPORTED
		/* Get the audio decoders name */
		retval = SHIMGetAudioDecoderName(decoderNumber,device);
		if (retval != OK)
		{
			AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,SHIM_LOG_ERROR,"Failed to get the audio decoder name");
			retval =NOT_OK;
			break;
		}

		/* Attach the audio decoder to audio mixer */
		if (SHIMAttachAudioMixer(audiomixer,device)!=OK)
		{
			AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,SHIM_LOG_ERROR,"Could not attach the audio mixer to the audio decoder ");
            retval =NOT_OK;
			break;
		}
#endif

#ifdef PCM_PLAYER
		/* If there is a PCM Player, get the device name */
		if (SHIMGetPcmPlayerName(pcmNumber,device)!=OK)
		{
			AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,SHIM_LOG_ERROR,"Failed to get the pcm player name ");
		}
		else
		{
        		/* Attach the PCM Player to audio mixer */
        		if(SHIMAttachAudioMixer(audiomixer,device)!=OK)
        		{
        			AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,SHIM_LOG_ERROR,"Could not attach the audio mixer to the PCM Player");
        		}
		}
#endif

#ifdef AUDIO_OUT_PUT_SUPPORTED
        /* Attach audio output device to the audio mixer device */
		if (SHIMAttachAudioOutput() != OK)
        {
			AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,SHIM_LOG_ERROR,"Could not attach the AudioOutput device to audiomixer");
			retval =NOT_OK;
			break;
        }
#endif /* AUDIO_OUT_PUT_SUPPORTED */

#ifdef SPDIF_SUPPORTED
for(iDevIndex=0;iDevIndex<SHIM_CONFIG_NUM_SPDIF_DEVICES;iDevIndex++)
{
		if (SHIMAttachSPDIFDevice(iDevIndex,decoderNumber) != OK)
		{
			AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,SHIM_LOG_ERROR,"Could not attach the SPDIF Formatter to the decoder");
			retval =NOT_OK;
			break;
		}
}
#endif
	}while(0);

	LEAVE_PROTECTED_AUDIO_OUT();
	AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_FUNCTION_EXIT,"Status : %s",((retval == OK)?"SUCCESS":"ERROR"));
	return retval;
}

/******************************************************************************
 * Function:      HDIGetCurrentAudioLevels()
 * Inputs:         None
 * Ouputs:        left_level - Audio level to be applied on the left channel
 *                    right_level - Audio level to be applied on the right channel
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK/FEATURE_NOT_SUPPORTED/PARAMETER_ERROR
 * Description:  This API returns the current Audio level set in the device
 ******************************************************************************/

HDI_STATUS HDIGetCurrentAudioLevels(BYTE *left_level,
                                       BYTE* right_level)
{
    HDI_STATUS retval = OK;
    if(left_level == NULL || right_level == NULL)
    {
        retval = NOT_OK;
    }
    else
    {
        *left_level = current_hdi_volume_level_left;
        *right_level = current_hdi_volume_level_right;
    }

    return retval;
}

/******************************************************************************
 * Function:      HDIGetCurrentMutestatus(int )
 * Inputs:         None
 * Ouputs:        mute_status
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK/FEATURE_NOT_SUPPORTED/PARAMETER_ERROR
 * Description:  This API returns the current mute status in the device
 ******************************************************************************/

HDI_STATUS HDIGetCurrentMutestatus(int *mute_status)
{
    HDI_STATUS retval = OK;
    if(mute_status == NULL)
    {
        retval = NOT_OK;
    }
    else
    {
        *mute_status = current_hdi_mute_status;
    }

    return retval;
}

/******************************************************************************
 * Function:      HDISetAudioLevels()
 * Inputs:         left_level - Audio level to be applied on the left channel
 *                    right_level - Audio level to be applied on the right channel
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK/FEATURE_NOT_SUPPORTED/PARAMETER_ERROR
 * Description:  This API is used to control the volume of the audio output devices
 ******************************************************************************/
HDI_STATUS HDISetAudioLevels(BYTE left_level, BYTE right_level)
{
	HDI_STATUS retval = OK;

	AUDIOOUT_DBG(FEATURE_AUDIOOUT_AUDIO_ATTENUATION,SHIM_LOG_INTERFACE_ENTRY,"left_level = %d, right_level = %d", left_level, right_level);

	/* SGMAUDIO: According to HDI Spec, left_level and right_level can take values between -127/127. We have to
	   compare the params with what we have passed in CoreSetAudioLimits */
	if(left_level < 0 || right_level<0)
	{
		AUDIOOUT_DBG(FEATURE_AUDIOOUT_AUDIO_ATTENUATION,SHIM_LOG_ERROR,"Improper values left_level %d right_level %d  ",left_level,right_level);
		return PARAMETER_ERROR;
	}

	ENTER_PROTECTED_AUDIO_OUT();

    current_hdi_volume_level_left = left_level;
    current_hdi_volume_level_right = right_level;
#ifdef SHIM_AUDIOCAPTURE_SUPPORTED
    if(SHIM_DEVICE_CONFIGURED == SHIMGetPulseAudioState() ||
        SHIM_DEVICE_RUNNING == SHIMGetPulseAudioState())
    {
        retval = SHIMPulseSetVolume(left_level);
        if(retval != OK)
        {
            AUDIOOUT_DBG(FEATURE_AUDIOOUT_AUDIO_ATTENUATION,SHIM_LOG_ERROR,"Could not set the pulse audio attenuation. return value = %d",retval);
        }
        LEAVE_PROTECTED_AUDIO_OUT();
        return retval;
    }
#endif
#ifdef AUDIO_OUT_PUT_SUPPORTED
	retval = SHIMSetAnalogueAudioLevels(left_level,right_level);
	if (retval != OK)
	{
		AUDIOOUT_DBG(FEATURE_AUDIOOUT_AUDIO_ATTENUATION,SHIM_LOG_ERROR,"Could not set the analogue attenuation. return value = %d",retval);
	}
#endif

#ifdef SPDIF_SUPPORTED
	retval |= SHIMSetDigitalAudioLevels(left_level,right_level);
	if (retval != OK)
	{
		AUDIOOUT_DBG(FEATURE_AUDIOOUT_AUDIO_ATTENUATION,SHIM_LOG_ERROR,"Could not set the digital attenuation. return value = %d",retval);
	}
#endif

	LEAVE_PROTECTED_AUDIO_OUT();

	AUDIOOUT_DBG(FEATURE_AUDIOOUT_AUDIO_ATTENUATION,SHIM_LOG_INTERFACE_EXIT,"Status : %s",((retval == OK)?"SUCCESS":"ERROR"));
	return retval;
}

/******************************************************************************
 * Function:      HDISetAudioMute()
 * Inputs:         mute - mute Status indicating whether audio has to be muted or un-muted
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK/FEATURE_NOT_SUPPORTED/PARAMETER_ERROR
 * Description:  This function allows to control muting of the audio output for all audio decoders
 ******************************************************************************/
HDI_STATUS HDISetAudioMute(BOOLEAN mute)
{
	HDI_STATUS retval = OK;
	SHIM_MUTE_STATUS muteStatus;
#ifdef SHIM_CONFIG_SCART_ANALOG_VOLUME_CONTROL
         int Scart_MuteStatus;
#endif
	AUDIOOUT_DBG(FEATURE_AUDIOOUT_AUDIO_MUTE,SHIM_LOG_INTERFACE_ENTRY,"mute = %d ", mute);

	if ((mute != TRUE) && (mute != FALSE))
	{
		AUDIOOUT_DBG(FEATURE_AUDIOOUT_AUDIO_MUTE,SHIM_LOG_ERROR,"Invalid value of mute passed (mute = %d) ", mute);
		return PARAMETER_ERROR;
	}

	ENTER_PROTECTED_AUDIO_OUT();

	muteStatus = (mute==TRUE)?AUDIO_MUTE:AUDIO_UN_MUTE;
    current_hdi_mute_status = muteStatus;
#ifdef SHIM_AUDIOCAPTURE_SUPPORTED
    if(SHIM_DEVICE_CONFIGURED == SHIMGetPulseAudioState() ||
        SHIM_DEVICE_RUNNING == SHIMGetPulseAudioState())
    {
        retval = SHIMPulseMuteUnMute(muteStatus);
        if(retval != OK)
        {
            AUDIOOUT_DBG(FEATURE_AUDIOOUT_AUDIO_MUTE,SHIM_LOG_ERROR,"Could not mute/unmute pulse audio");
        }
        LEAVE_PROTECTED_AUDIO_OUT();
        return retval;
    }
#endif
#ifdef SHIM_CONFIG_SCART_ANALOG_VOLUME_CONTROL

        SHIM_ScartGetMuteStatus(TV_SCART,&Scart_MuteStatus);
        AUDIOOUT_DBG(FEATURE_AUDIOOUT_AUDIO_MUTE,SHIM_LOG_DEBUG_HIGH," Scart_MuteStatus=%d\n",Scart_MuteStatus);
        if(Scart_MuteStatus!=muteStatus)
            {
                Scart_MuteStatus=muteStatus;
                retval=SHIM_SetScartAudioMuteControl(TV_SCART,Scart_MuteStatus);
            }
#else
#ifdef AUDIO_OUT_PUT_SUPPORTED
	if (SHIM_GetAudioOutMuteStatus() != muteStatus)
	{
		retval = SHIMAnalogueAudioOutputMuteControl(muteStatus);
		if (retval != OK)
		{
			AUDIOOUT_DBG(FEATURE_AUDIOOUT_AUDIO_MUTE,SHIM_LOG_ERROR,"Could not mute analogue audio");
		}
	}
#endif
#endif

#ifdef SPDIF_SUPPORTED
#ifndef SHIM_CONFIG_NO_SPDIF_DIGITAL_MUTE
	retval |= SHIMDigitalAudioOutputMuteControl(muteStatus);
	if (retval != OK)
	{
		AUDIOOUT_DBG(FEATURE_AUDIOOUT_AUDIO_MUTE,SHIM_LOG_ERROR,"Could not mute Digital Audio");
	}
#endif
#endif

	LEAVE_PROTECTED_AUDIO_OUT();

	AUDIOOUT_DBG(FEATURE_AUDIOOUT_AUDIO_MUTE,SHIM_LOG_INTERFACE_EXIT,"Status : %s",((retval == OK)?"SUCCESS":"ERROR"));
	return retval;
}

/******************************************************************************
 * Function:      HDISetAC3Downmixing()
 * Inputs:         downmixing - Downmixing to be applied on the audio mixer device
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK/FEATURE_NOT_SUPPORTED/PARAMETER_ERROR
 * Description:  This allows to control the method of downmixing used to
 *                    produce a stereo pair for output from the STB when more
 *                    than two AC-3 audio channels are present.
 ******************************************************************************/
HDI_STATUS HDISetAC3Downmixing(AC3_DOWNMIX_METHODS downmixing)
{
#ifndef AUDIO_SUPPORTED
	return FEATURE_NOT_SUPPORTED;
#elif !defined AUDIO_ACTIVE
	return NOT_OK;
#else /*real driver */

	AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,SHIM_LOG_INTERFACE_ENTRY,"HDISetAC3Downmixing: downmixing = %d ", downmixing);

	switch(downmixing)
	{
		case SURROUND_STEREO:
			/*use ioctl AUDIO_POST_PROCESSOR_PROLOGIC_DOWNMIXER_CONTROL with 1 */
			/*use configure AUDIO_MIXER_CONFIGURE and configure with with Lt Rt*/
			break;

		case CONVENTIONAL_STEREO:
			/*use configure AUDIO_MIXER_CONFIGURE and configure with with Lo Ro*/

			/*use ioctl AUDIO_POST_PROCESSOR_PROLOGIC_DOWNMIXER_CONTROL with 0 */

			break;

		default:
			return PARAMETER_ERROR;
			break;
	}

	/* Insert CDI stuff here */
	AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,SHIM_LOG_INTERFACE_EXIT,"Return FEATURE_NOT_SUPPORTED\n");

	/* Currently this function is not called by CORE */
	return FEATURE_NOT_SUPPORTED;
#endif /*real driver*/
}

/**************************************************************************************
 * Function:      HDIReleaseAudioResources
 * Inputs:        xconnection: current xconn holding the audio resource to be released
 * Ouputs:        ms_audio_stopped: flag specifies ms audio stopped
 * Returns:       HDI_STATUS : OK/NOT_OK
 * Description:   Releases the Audio decoder, Audio Mixer, PCM player and SPDIF devices
 **************************************************************************************/
HDI_STATUS HDIReleaseAudioResources(XCONNECTION xconnection)
{
    HDI_STATUS ret_val = OK;
    int audiomixer = PRIMARY_AUDIO_MIXER_ID,decoderNumber;
    char device[NDS_MAX_DEV_LENGTH] = {0};

    AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_FUNCTION_ENTRY,"HDIReleaseAudioResources for xconn=%d",xconnection);

     do
     {
#ifdef ENABLE_AVS_SUPPORT
#ifdef SHIM_CONFIG_DEDICATED_DECODER_MW
#ifdef AUDIO_MIXER_SUPPORTED
             ret_val = SHIMDeattachAudioMixer(PRIMARY_AUDIO_MIXER_ID, gAudioDecoder[SHIM_CONFIG_DEDICATED_DECODER_MW].devName);
             if (ret_val == OK)
             {
                 decoderNumber = SHIM_CONFIG_DEDICATED_DECODER_EXTERNAL;
                 sprintf(device,"%s%d",AUDIO_DECODER_DEVICE_X,decoderNumber);
                 AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,SHIM_LOG_DEBUG_HIGH,"external device:%s",device);
                 if (SHIMAttachAudioMixer(audiomixer,device)!=OK)
                 {
                     AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,SHIM_LOG_ERROR,"Could not attach the audio mixer to the audio decoder ");
                     ret_val =NOT_OK;
                     break;
                 }
             }
             else
             {
                 AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,SHIM_LOG_ERROR,"deattach audiomixer failed. audiomixerid:%d audiodecodername:%s"
                    ,PRIMARY_AUDIO_MIXER_ID
                    ,gAudioDecoder[SHIM_CONFIG_DEDICATED_DECODER_MW].devName);
             }
#endif
#else/*SHIM_CONFIG_DEDICATED_DECODER_MW*/
    /*Note: In HDIEnableDecoderXt this attachment of audiomixer port will happen
    * Also SPDIF formatter detach in the only will happen in this api if it is in
    * attached state otherwise it won't, still the api is added for CDI Sequence purpose*/
#ifdef AUDIO_MIXER_SUPPORTED
    SHIM_AudioMixerAndSPDIFDeatach();
#endif /* AUDIO_MIXER_SUPPORTED */

#ifdef SPDIF_SUPPORTED
    /* SPDIF Device */
    ret_val  = SHIMCloseSPDIFDeviceForDevShareMode();
    if(ret_val == NOT_OK)
    {
       SYSTEM_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to Close SPDIF Device ");
    }
    else
    {
       SYSTEM_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"CLOSED SPDIF Device Successfully");
    }
#endif /* SPDIF_SUPPORTED */

#ifdef AUDIO_MIXER_SUPPORTED
    /* Audio Mixer */
    ret_val = SHIMCloseAudioMixerDevice();
    if(ret_val == NOT_OK)
    {
        SYSTEM_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to Close audio mixer  Device ");
    }
    else
    {
       SYSTEM_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"CLOSED audio mixer Successfully");
    }
#endif /* AUDIO_MIXER_SUPPORTED */

    /* Audio Decoder */
    ret_val = SHIMCloseAudioDecoderDevice();
    if(ret_val == NOT_OK)
    {
        SYSTEM_DBG(ALL_FEATURES,SHIM_LOG_ERROR," :Failed to Close AudioDecoder Device ");
    }
    else
    {
       SYSTEM_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," :CLOSED AudioDecoder Device Successfully");
    }

    /*TBD: We are closing PCM player abruptly as of now, but in case of usecase where it is used
    by any thread has to be handled accordingly*/
#ifdef PCM_PLAYER
          ret_val = SHIMClosePCMPlayerDevice();
          if(ret_val == NOT_OK)
          {
              SYSTEM_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to Close PCM Player Device ");
          }
          else
          {
             SYSTEM_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"CLOSED PCM Player Device Successfully");
          }
#endif
#endif
#endif /* ENABLE_AVS_SUPPORT */
    }while(0);

    return ret_val;
}

/***************************************************************************************************
 * Function:      HDIReaquireAudioResources
 * Inputs:        xconnection: current xconnection
 * Ouputs:        none
 * Returns:       HDI_STATUS : OK/NOT_OK
 * Description:   Re-acquires and inits the Audio decoder, Audio Mixer, PCM player and SPDIF devices
 ***************************************************************************************************/
HDI_STATUS HDIReaquireAudioResources(void)
{
    HDI_STATUS status;
    int audiomixer = PRIMARY_AUDIO_MIXER_ID,decoderNumber;
    char device[NDS_MAX_DEV_LENGTH] = {0};

    AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_FUNCTION_ENTRY,"HDIReaquireAudioResources");

    do
    {
#ifdef ENABLE_AVS_SUPPORT
#ifdef SHIM_CONFIG_DEDICATED_DECODER_MW
#ifdef AUDIO_MIXER_SUPPORTED
            decoderNumber = SHIM_CONFIG_DEDICATED_DECODER_EXTERNAL;
            sprintf(device,"%s%d",AUDIO_DECODER_DEVICE_X,decoderNumber);
            status = SHIMDeattachAudioMixer(PRIMARY_AUDIO_MIXER_ID, device);
            if (status == OK)
            {
                decoderNumber = SHIM_CONFIG_DEDICATED_DECODER_MW;
                status = SHIMGetAudioDecoderName(decoderNumber,device);
                if (status != OK)
                {
                    AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,SHIM_LOG_ERROR,"Failed to get the audio decoder name");
                    status =NOT_OK;
                    break;
                }
                if (SHIMAttachAudioMixer(audiomixer,device)!=OK)
                {
                    AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,SHIM_LOG_ERROR,"Could not attach the audio mixer to the audio decoder ");
                    status =NOT_OK;
                    break;
                }
            }
            else
            {
                AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,SHIM_LOG_ERROR,"deattach audiomixer failed. audiomixerid:%d audiodecodername:%s"
                   ,PRIMARY_AUDIO_MIXER_ID
                   ,device);
            }
#endif
#else /*SHIM_CONFIG_DEDICATED_DECODER_MW*/
#ifdef AUDIO_MIXER_SUPPORTED
    status = SHIMInitializeAudioMixer();
    AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,SHIM_LOG_DEBUG_HIGH,"HDIReaquireAudioResources : after SHIMInitializeAudioMixer status=%d",status);
#endif

#ifdef SPDIF_SUPPORTED
    status |= SHIMReopenSPDIFDeviceForDevShareMode();
    AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,SHIM_LOG_DEBUG_HIGH,"HDIReaquireAudioResources : after SHIMReopenSPDIFDeviceForDevShareMode status=%d",status);
#endif

    status |= AudioDecodersInit();
    AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,SHIM_LOG_DEBUG_HIGH,"HDIReaquireAudioResources : after AudioDecodersInit status=%d",status);

	if (status != OK)
	{
		AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,SHIM_LOG_DEBUG_HIGH,"HDIReaquireAudioResources : error in re-acquiring audio resources!");
	}
#endif/*!SHIM_CONFIG_DEDICATED_DECODER_MW*/
#endif /* ENABLE_AVS_SUPPORT */
    }
    while(0);
    return status;
}


/******************************************************************************
 * Function:      audiodevice_state_to_string
 * Inputs:         state of the device
 * Ouputs:        None
 * Returns:       None
 * Description:  This function will return the string representation of the state
 ******************************************************************************/
char *audiodevice_state_to_string(SHIM_DEVICE_STATE state)
{
    switch (state)
    {
        case SHIM_DEVICE_CLOSED:
            return "Closed";
        case SHIM_DEVICE_OPENED:
            return "Opened";
        case SHIM_DEVICE_CONFIGURED:
            return "Configured";
        case SHIM_DEVICE_ATTACHED:
            return "Attached";
        case SHIM_DEVICE_STOPPED:
            return "Stopped";
        case SHIM_DEVICE_RUNNING:
            return "Running";
        case SHIM_DEVICE_MUTED:
            return "Muted";
        default:
            return "Invalid";
    }
}


