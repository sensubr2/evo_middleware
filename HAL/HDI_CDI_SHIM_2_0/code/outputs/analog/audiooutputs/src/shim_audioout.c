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
*  File Name           :  shim_audioout.c
*  Author               :  
*  Originated          :  1/11/2008
*
*  Description         :  Implementation of Audio out module
*
******************************************************************************
*  Modification History  (Ref. CVS for Modification History)
*  ---------------------------------------------------------------------------
*  $Revision:   1.0  $$Author:                             $$Date:                                    $
*  $Revision:   1.1  $$Author:   Sridhar Gaddam  $$Date:   Nov 1 2008 19:09:29   $
*******************************************************************************/
/*
CQ=> ULive00753926 - TSKY HD PVR Mute Button is not working after Tuning to Enhanced Interactive service v1.44
CQ=> ULive00782853[IN Lab EVO Tsky HD PVR] - Xpush - Mute key is not functioning on playback of a Xpush event. v1.60
CQ=>ULive00857488-Compilation warnings are observed in SHIM v1.72
CQ=>ULive00870451-Enhance the SHIM2 debugs for more loglevels and support for induvidually enabling more log levels v1.81
CQ=>ULive01120508 - porting to main the linear volume control for all audio output devices v2.35
CQ=>ULive01148252 - SHIM2.0 changes to support boxes with only HD ports and NO analog ports - v2.53
CQ=>ULive001257275 - Xdebug support for SHIM subcomponents v2.63
CQ=>ULive01275697 - Need to provide SHIM Configurations to control MAX and MIN Volume for projects v2.83
CQ=>ULive02093322-Cdi Issue 21 changes for audio setup CI_505
*/
#include <math.h>
#include "shim_output.h"
#include "shim_debug.h" 
#include "shim_audioout.h"
#include "shim_proc_hndlr.h"

#ifdef SHIM_ENABLE_XDEBUG_SUPPORT
#include "xdebug_ng.h" 
#endif


#ifdef SHIM_ENABLE_XDEBUG_SUPPORT
XDEBUG_DEFINE_VAR(AOUT_SHIM)
XDEBUG_DEFINE_FILE("shim_auidoout.c", AOUT_SHIM)
static const char *shim_ver = "AOUT_SHIM 2.0";
SHIM_XDebugLog(audioout,AOUT_SHIM)
#endif


/******************************************************************************
 *  Variable declaration
 *******************************************************************************/


/******************************************************************************
 *  Function Prototypes
 *******************************************************************************/
HDI_STATUS SHIMSetupAudioOutputDevice(char *devName);
HDI_STATUS SHIMAnalogueAudioOutputMuteControl(SHIM_MUTE_STATUS muteStatus);
HDI_STATUS SHIMSetAnalogueAudioLevels(BYTE left_level, BYTE right_level);
HDI_STATUS SHIMAttachAudioOutput(void);
void audiooutput_proc_read_handler(char *buf,unsigned int buffer_size, char *arglist);
HDI_STATUS SHIMInitializeAudioOutput(void);
HDI_STATUS SHIMsetAudioAnalogueAttenuation(int16_t attenuation);
HDI_STATUS SHIMOperateAudioOutput(OPERATING_MODES  mode );
SHIM_MUTE_STATUS SHIM_GetAudioOutMuteStatus(void);
HDI_STATUS HDISHIM_ConfigureAudioOutput(BOOLEAN enable);



 


#ifdef AUDIO_OUT_PUT_SUPPORTED

SHIM_AUDIO_OUTPUT gAudioOutput;

/******************************************************************************
 * Function:      SHIMSetupAudioOutputDevice()
 * Inputs:         devName - Identifies the audio output device.
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This function opens the audio output device and retrieves its capabilities.
 ******************************************************************************/
HDI_STATUS SHIMInitializeAudioOutput(void)
{ 
    HDI_STATUS status=OK;  

  AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_FUNCTION_ENTRY,"  ");

    gAudioOutput.fd=-1;
    gAudioOutput.mute=AUDIO_UN_MUTE;
    gAudioOutput.state=SHIM_DEVICE_CLOSED;
    gAudioOutput.attenuation=0; /*max volume*/
    
   status= SHIMSetupAudioOutputDevice(AUDIO_OUTPUT_DEVICE);
   if(status != OK)
    {
            	AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_ERROR,"SHIMSetupAudioOutputDevice returned error (%d) ",status);
              status=NOT_OK;  

    }
    
  AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_FUNCTION_EXIT,"Status : %s",((status == OK)?"SUCCESS":"ERROR"));
   return status;
    
}
HDI_STATUS SHIMSetupAudioOutputDevice(char *devName)
{
       SHIM_AUDIO_OUTPUT *pAudioOutput;
	HDI_STATUS retval = OK;
	uint32_t versions;
	int rv;
       PROC_REGISTRY p = {"audiooutput", audiooutput_proc_read_handler,DEFAULT_PROC_BUFFER};

	AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_FUNCTION_ENTRY,"AudioOutputDevice = %s ",devName);

       pAudioOutput=&gAudioOutput;


       /* Register with the proc interface an handler to the audio output device */  
       retval = proc_register_hndlr(&p);

	do 
	{
		/* Open and store the audio output device fd */ 
		if((pAudioOutput->fd = AUDIOOUT_OPEN(devName, O_RDWR)) == -1)
		{
			AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_ERROR,"Failed to open the device %s, errno = %d", devName, errno);
			retval = NOT_OK;
			break;
		}
		else
		{
			pAudioOutput->state = SHIM_DEVICE_OPENED;

			/* Successfully opened the audio output device, now configure the device */
			rv=AUDIOOUT_ATTENUATION_IOCTL(pAudioOutput->fd,AUDIO_OUTPUT_GET_CAPS_EX_VERSIONS,&versions);
			if(rv != 0)
			{
				AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_ERROR,"AUDIOOUT_IOCTL AUDIO_OUTPUT_GET_CAPS_EX_VERSIONS returned error.  errno = %d ",errno);
				retval = NOT_OK;
				break;
			}
			else
			{		
				/* Make sure that the driver support V1 Caps */
				if(AUDIO_OUTPUT_CAP_V1 != versions)
				{
					AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_ERROR,"Audio Output device does not support V1 caps. Supported Caps = 0x%x",versions);
					retval=NOT_OK;
					break;
				}
				else
				{
					pAudioOutput->capsEx.capabilitySize=sizeof(AudioOutputCapsV1);
					pAudioOutput->capsEx.version=AUDIO_OUTPUT_CAP_V1;
					pAudioOutput->capsEx.capability=MALLOC(sizeof(AudioOutputCapsV1));	 	
					if (pAudioOutput->capsEx.capability == NULL)
					{
						AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_ERROR,"Could not allocate memory (size = %d bytes) to store audio capabilities",sizeof(AudioOutputCapsV1));                                        
						retval = NOT_OK;
						break;					
					}

					/* Get the Audio Output Device Capabilities */
					rv = AUDIOOUT_ATTENUATION_IOCTL(pAudioOutput->fd, AUDIO_OUTPUT_GET_CAPS_EX, &pAudioOutput->capsEx);
					if(rv != 0)
					{
						AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_ERROR,"IOCTL AUDIO_OUTPUT_GET_CAPS_EX returned error. errno = %d ", errno);
						retval = NOT_OK;
						break;
					}
					else
					{
						AudioOutputCapsV1 *Aocaps;

						Aocaps=(AudioOutputCapsV1*)pAudioOutput->capsEx.capability;
						AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_DEBUG_MSG,"Audio Output device capabilities: features: 0x%x, NumConnections: %d ",Aocaps->features,Aocaps->numConnections);
						AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_DEBUG_MSG,"Aocaps  MaxAttenuation: %d, AttenuationStep: %d, delayMax: %d ",Aocaps->attenuationMax,Aocaps->attenuationStep,Aocaps->delayMax);

					}
				}	
			}
		}
	}while (0);

	AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_FUNCTION_EXIT,"Status : %s",((retval == OK)?"SUCCESS":"ERROR"));
	return retval;
}

/******************************************************************************
 * Function:      SHIMAnalogueAudioOutputMuteControl()
 * Inputs:         muteStatus - Indicates if device has to be muted or un-muted
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This API will either MUTE/UN-MUTE the audio output device.
 ******************************************************************************/
HDI_STATUS SHIMAnalogueAudioOutputMuteControl(SHIM_MUTE_STATUS muteStatus)
{
    HDI_STATUS retval=OK;
    int rv;

    AUDIOOUT_DBG(FEATURE_AUDIOOUT_AUDIO_MUTE,LOG_FUNCTION_ENTRY,"muteStatus = %s ",((muteStatus==AUDIO_UN_MUTE)?"UN_MUTE":"MUTE"));

    if( gAudioOutput.state != SHIM_DEVICE_CLOSED && 
            gAudioOutput.fd > 0)
    {
        rv = AUDIOOUT_MUTE_IOCTL(gAudioOutput.fd, AUDIO_OUTPUT_MUTE_CONTROL,muteStatus);
        if (rv != 0)
        {
            AUDIOOUT_DBG(FEATURE_AUDIOOUT_AUDIO_MUTE,LOG_ERROR,"IOCTL AUDIO_OUTPUT_MUTE_CONTROL returned error. errno = %d",errno);
            retval = NOT_OK;
        }
        else
        {
            gAudioOutput.mute = muteStatus;           
            gAudioOutput.state = ((muteStatus == AUDIO_MUTE)?SHIM_DEVICE_MUTED:SHIM_DEVICE_ATTACHED);
			AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_DEBUG_MSG," IOCTL AUDIO_OUTPUT_MUTE_CONTROL success, mute = %d state = %d ",gAudioOutput.mute, gAudioOutput.state );        
			
        }
    }
    else
    {
         retval= NOT_OK;
        AUDIOOUT_DBG(FEATURE_AUDIOOUT_AUDIO_MUTE,LOG_ERROR,"Can't set the mute control!! AudioOutput state[%d] fd[%d]",gAudioOutput.state, gAudioOutput.fd);
    }
    
    AUDIOOUT_DBG(FEATURE_AUDIOOUT_AUDIO_MUTE,LOG_FUNCTION_EXIT,"Status : %s",((retval == OK)?"SUCCESS":"ERROR"));	
    return retval;
}

/******************************************************************************
 * Function:      SHIMSetAnalogueAttenuation()
 * Inputs:         left_level - Audio level to be applied on the left channel
 *                    right_level - Audio level to be applied on the right channel
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This API is used to control the volume on the analogue devices.
 ******************************************************************************/
HDI_STATUS SHIMSetAnalogueAudioLevels(BYTE left_level, BYTE right_level)
{
	AudioOutputCapsV1 *pAudioOutcaps;
	int16_t attenuation,attenuationMax,attenuationMultiple;
        
	HDI_STATUS retval=OK;

#ifdef SHIM_CONFIG_MAX_ATTENUATION_FOR_LINEAR_VOLUME_CONTROL
        int16_t max_attenuation=-SHIM_CONFIG_MAX_ATTENUATION_FOR_LINEAR_VOLUME_CONTROL;/*configured maximum attenuation to be applied*/
        int16_t total_max_attenuation=0;
        
#endif

	AUDIOOUT_DBG(FEATURE_AUDIOOUT_AUDIO_ATTENUATION,LOG_FUNCTION_ENTRY,"left_level = %d, right_level = %d", left_level, right_level);

	pAudioOutcaps = (AudioOutputCapsV1 *)(gAudioOutput.capsEx.capability);
	attenuationMax=pAudioOutcaps->attenuationMax;    
 #ifdef SHIM_CONFIG_SCART_ANALOG_VOLUME_CONTROL
	 retval=SHIM_SetScartAudioAttenuation(TV_SCART,left_level,EPG_MIN_VOLUME,EPG_MAX_VOLUME);
            if(retval!=OK)
            {
              AUDIOOUT_DBG(FEATURE_AUDIOOUT_AUDIO_ATTENUATION,LOG_ERROR," SHIM_SetScartAudioAttenuation  failed, retval=%d\n", retval);
				retval=NOT_OK;  
            }
#else

	/* Check if the audio output device supports ATTENUATION CONTROL */ 
	if ((pAudioOutcaps->features & AUDIO_OUTPUT_FEATURE_ATTENUATION_CONTROL))
	{
		attenuationMultiple=attenuationMax/EPG_MAX_VOLUME;
		if(attenuationMultiple < 0)
		{
			attenuationMultiple*=-1;  /* Attenuation multiple should be positive*/
		}

		/* SGMAUDIO: What is this value 8900 ?. And we are considering only the audio left level and not right level*/
		/*as the volume level increases from 0 - 40 attenuation should increase from -8900 to 0 */

		if (left_level == EPG_MAX_VOLUME)
		{
            attenuation=gAudioOutput.attenuation_offset;   /* If Volume is set to MAX it means attenuation should be set to 0 */
		}  
        else if(left_level == EPG_MIN_VOLUME)
		{
			attenuation=pAudioOutcaps->attenuationMax;
		}
		else
		{

			/* gain=1-((EPG_MAX_VOLUME-left_level)/(EPG_MAX_VOLUME-EPG_MIN_VOLUME));
			   attenuation = 20*log(gain)*100*/

#ifndef SHIM_CONFIG_MAX_ATTENUATION_FOR_LINEAR_VOLUME_CONTROL
		    attenuation=20*(log((left_level*1.0)/EPG_MAX_VOLUME)/log(10.0))*100;
#else
                        
       
       
         total_max_attenuation = max_attenuation+gAudioOutput.attenuation_offset;
        if(pAudioOutcaps->attenuationMax > total_max_attenuation)
        {
            total_max_attenuation=pAudioOutcaps->attenuationMax;
        }
        attenuation=total_max_attenuation- (total_max_attenuation/EPG_MAX_VOLUME)*left_level;/*This formulae results in linear attenuation as per project requirements*/
#endif/*SHIM_CONFIG_MAX_ATTENUATION_FOR_LINEAR_VOLUME_CONTROL*/

		}  

		AUDIOOUT_DBG(FEATURE_AUDIOOUT_AUDIO_ATTENUATION,LOG_DEBUG_MSG,"Analogue attenuation calculated is %d ",attenuation);       

		if ((attenuation >= attenuationMax) && (attenuation <= 0))
		{
			/* Attenuation value should always be a multiple of attenuationStep, hence round it off */   
			if(attenuation % (pAudioOutcaps->attenuationStep))
			{
				attenuation -= (attenuation % (pAudioOutcaps->attenuationStep));
				AUDIOOUT_DBG(FEATURE_AUDIOOUT_AUDIO_ATTENUATION,LOG_DEBUG_MSG,"Analogue attentuation %d is not multiple of step %d ",attenuation,pAudioOutcaps->attenuationStep);
				AUDIOOUT_DBG(FEATURE_AUDIOOUT_AUDIO_ATTENUATION,LOG_DEBUG_MSG,"Analogue attenuation rounded off is %d",attenuation);       
			}

                    retval= SHIMsetAudioAnalogueAttenuation(attenuation);
                    if(retval !=OK)
                    {
                            AUDIOOUT_DBG(FEATURE_AUDIOOUT_AUDIO_ATTENUATION,LOG_ERROR,"SHIMsetAudioAnalogueAttenuation() returned error. retval=%d ", retval);
				retval=NOT_OK;
                     }
		}
		else
		{
			AUDIOOUT_DBG(FEATURE_AUDIOOUT_AUDIO_ATTENUATION,LOG_ERROR,"Attenuation calculated %d is not in the valid range [%d to 0]  ",attenuation,attenuationMax);
			retval=NOT_OK;
		}

	}
	else
	{
		AUDIOOUT_DBG(FEATURE_AUDIOOUT_AUDIO_ATTENUATION,LOG_ERROR,"Analogue attentuation not supported");
		retval = FEATURE_NOT_SUPPORTED;	 	
	}

	AUDIOOUT_DBG(FEATURE_AUDIOOUT_AUDIO_ATTENUATION,LOG_FUNCTION_EXIT,"Status : %s",((retval == OK)?"SUCCESS":"ERROR"));
#endif
	return retval;
}

/******************************************************************************
 * Function:      SHIMAttachAudioOutput()
 * Inputs:         None
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This API will attach the audio output device to the audio mixer
 ******************************************************************************/
HDI_STATUS SHIMAttachAudioOutput(void)
{
	HDI_STATUS retval = OK;
	ConnectionName  sourcedev;
    	char device[NDS_MAX_DEV_LENGTH];
    	int rval;

	AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_FUNCTION_ENTRY," ");
    
       /* Audio output will be always supported */
	sourcedev.device.name=device;
	sourcedev.device.length=NDS_MAX_DEV_LENGTH;

	/* There are 6 conection index we have to find out which connection index should be supplied */
	sourcedev.connectionIndex=0;

       do
       {
        	if((rval=AUDIOOUT_ATTENUATION_IOCTL(gAudioOutput.fd,AUDIO_OUTPUT_GET_CONNECTION_NAME,&sourcedev))==-1)
        	{
        		AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_ERROR,"IOCTL AUDIO_OUTPUT_GET_CONNECTION_NAME returned error. errno = %d",errno);
        		retval=NOT_OK;
        		break;
        	}

        	rval = AUDIOOUT_ATTENUATION_IOCTL(gAudioOutput.fd, AUDIO_OUTPUT_ATTACH_SOURCE, &sourcedev.device);
        	if (rval != 0)
        	{
        		AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_ERROR,"IOCTL AUDIO_OUTPUT_ATTACH_SOURCE (%s) returned error. errno = %d ",sourcedev.device.name,errno);
        		retval = NOT_OK;
        		break;
        	}
        	else
        	{
        		AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_DEBUG_MSG,"Successfully connected Audio output device to %s ",sourcedev.device.name);
                      gAudioOutput.state = SHIM_DEVICE_ATTACHED;
        	}
       }while (0);
    
	AUDIOOUT_DBG(FEATURE_AUDIOOUT_AUDIO_ATTENUATION,LOG_FUNCTION_EXIT,"Status : %s",((retval == OK)?"SUCCESS":"ERROR"));    
       return retval;
}


/******************************************************************************
 * Function:      SHIMsetAudioAnalogueAttenuation()
 * Inputs:         attenuation
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This API sets the attenuation on analog audio 
 ******************************************************************************/

HDI_STATUS SHIMsetAudioAnalogueAttenuation(int16_t attenuation)
{
	int rval;
	HDI_STATUS status=OK;

      AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_FUNCTION_ENTRY," ");

	rval = AUDIOOUT_ATTENUATION_IOCTL(gAudioOutput.fd, AUDIO_OUTPUT_SET_ATTENUATION_EX, &attenuation);
	if (rval< 0)
	{
	       AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_ERROR,"ioctl AUDIO_OUTPUT_SET_ATTENUATION failed errno %d",errno);
	        status=NOT_OK;
	}
	else
	{
		gAudioOutput.attenuation=attenuation;
	}

     	AUDIOOUT_DBG(FEATURE_AUDIOOUT_AUDIO_ATTENUATION,LOG_FUNCTION_EXIT,"Status : %s",((status == OK)?"SUCCESS":"ERROR"));    
 

	return status;

}


/******************************************************************************
 * Function:      SHIMOperateAudioOutput()
 * Inputs:         mode
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This API sets closes audio out on standby and reopens an dattaches on normal mode
 ******************************************************************************/


HDI_STATUS SHIMOperateAudioOutput(OPERATING_MODES  mode )
{
	HDI_STATUS retval=OK;
	AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_FUNCTION_ENTRY,"mode = %d ",mode);

	do
	{
		if(mode == STANDBY_MODE)
		{
			/*close the audioOutput device*/    
			if(gAudioOutput.state != SHIM_DEVICE_CLOSED)
			{
				retval=close(gAudioOutput.fd);
				if(retval != 0 )
				{
				       AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_ERROR,"Close of audiooutput failed errno %d",errno);
					retval=NOT_OK;
					break;
				}
				else
				{
				         gAudioOutput.fd=-1;
                                      gAudioOutput.state=SHIM_DEVICE_CLOSED;
				}
			}
			else
			{
			         AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_DEBUG_MSG,"audio out fs is already -1, no need to close agian");

			}
		}
		else
		{

			if(gAudioOutput.state == SHIM_DEVICE_CLOSED)
			{
				retval = SHIMSetupAudioOutputDevice(AUDIO_OUTPUT_DEVICE);
				if(retval !=OK) 
				{
				       AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_ERROR,"SHIMSetupAudioOutputDevice  failed retval %d",retval);				
					break;
				}
			}

			if (gAudioOutput.state == SHIM_DEVICE_OPENED)
			{
				retval=SHIMAttachAudioOutput();  
				if(retval != OK)
				{
             	        	       AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_ERROR,"SHIMAttachAudioOutput  failed retval %d",retval);				 
					break;
				} 

#ifndef SHIM_CONFIG_SCART_ANALOG_VOLUME_CONTROL
				retval=SHIMsetAudioAnalogueAttenuation(gAudioOutput.attenuation);
				if(retval !=OK)
				{
        	        	       AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_ERROR,"SHIMsetAudioAnalogueAttenuation  failed retval %d",retval);				
	    		        	break;

				}

				/*restore mute status*/
				if(gAudioOutput.mute)
				{
					retval=SHIMAnalogueAudioOutputMuteControl(gAudioOutput.mute);
					if(retval != OK)
					{
              	        	      AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_ERROR,"SHIMAnalogueAudioOutputMuteControl  failed retval %d",retval);				
    						break;
					}
				}

#endif
			}
			else
			{
              	       AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_DEBUG_MSG,"Audiooutput is already turned on");				
				retval=OK;
				break;  
			}


		}     
	}while(0);

        AUDIOOUT_DBG(FEATURE_AUDIOOUT_AUDIO_ATTENUATION,LOG_FUNCTION_EXIT,"Status : %s",((retval == OK)?"SUCCESS":"ERROR"));    
 
	return retval;
}

/******************************************************************************
 * Function:      audiooutput_proc_read_handler
 * Inputs:         buffer into which the audio output device details have to be copied
 * Ouputs:        None
 * Returns:       None
 * Description:  This is the registered handler with the proc interface provided in SHIM for audio output device. 
 *                    This would be invoked when the user is interested in the state of the audio output device.
 ******************************************************************************/
void audiooutput_proc_read_handler(char *buf,unsigned int buffer_size, char *arglist)
{
    int buf_len=0;
    UBYTE err;

      OSSemPend(gAudioOutSem, OS_NO_TIMEOUT, &err); 
	if (err != OS_NO_ERR)  
	{   
		AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_ERROR,"Failed to acquire the audioout semaphore"); 
		return;  
	}  

     buf_len += sprintf(buf+buf_len,"Audio Output Device: \r\n");
     buf_len += sprintf(buf+buf_len,"\t State: %s \r\n",audiodevice_state_to_string(gAudioOutput.state));
     buf_len += sprintf(buf+buf_len,"\t Mute Status: %s \r\n", ((gAudioOutput.mute == AUDIO_MUTE)?"AUDIO_MUTED":"RUNNING"));

     OSSemPost(gAudioOutSem);
     return;
}

SHIM_MUTE_STATUS SHIM_GetAudioOutMuteStatus(void)
{
	AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_DEBUG_MSG,"Current mute status : %d",gAudioOutput.mute);
	return gAudioOutput.mute;
}
#endif

/******************************************************************************
 * Function    :  HDISHIM_ConfigureAudioOutput
 * Description :  This allows the core to configure audio
 * Inputs      :  enable   -> enable or disable audio
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
HDI_STATUS HDISHIM_ConfigureAudioOutput(BOOLEAN enable)
{
    HDI_STATUS retval = OK;
    AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_FUNCTION_ENTRY,"enable = %d ",enable);
#ifdef AUDIO_OUT_PUT_SUPPORTED

    do
    {
        if(enable == FALSE)
        {
            /*close the audioOutput device*/
            if(gAudioOutput.state != SHIM_DEVICE_CLOSED)
            {
                retval = close(gAudioOutput.fd);
                if(retval != 0)
                {
                    AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_ERROR,"Close of audiooutput failed errno %d",errno);
                    retval = NOT_OK;
                    break;
                }
                else
                {
                    gAudioOutput.fd =-1;
                    gAudioOutput.state = SHIM_DEVICE_CLOSED;
                }
            }
            else
            {
                AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_DEBUG_MSG,"audio out fs is already -1, no need to close agian");
            }
        }
        else
        {
            if(gAudioOutput.state == SHIM_DEVICE_CLOSED)
            {
                retval = SHIMSetupAudioOutputDevice(AUDIO_OUTPUT_DEVICE);
                if(retval != OK)
                {
                    AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_ERROR,"SHIMSetupAudioOutputDevice  failed retval %d",retval);
                    break;
                }
            }
            if(gAudioOutput.state == SHIM_DEVICE_OPENED)
            {
                retval = SHIMAttachAudioOutput();
                if(retval != OK)
                {
                    AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_ERROR,"SHIMAttachAudioOutput  failed retval %d",retval);
                    break;
                }
#ifndef SHIM_CONFIG_SCART_ANALOG_VOLUME_CONTROL
                retval = SHIMsetAudioAnalogueAttenuation(gAudioOutput.attenuation);
                if(retval != OK)
                {
                    AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_ERROR,"SHIMsetAudioAnalogueAttenuation  failed retval %d",retval);
                    break;
                }
                /*restore mute status*/
                if(gAudioOutput.mute)
                {
                    retval = SHIMAnalogueAudioOutputMuteControl(gAudioOutput.mute);
                    if(retval != OK)
                    {
                        AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_ERROR,"SHIMAnalogueAudioOutputMuteControl  failed retval %d",retval);
                        break;
                    }
                }
#endif
            }
            else
            {
                AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_DEBUG_MSG,"Audiooutput is already turned on");
                retval = OK;
                break;
            }
        }
    }while(0);
#else
    retval = FEATURE_NOT_SUPPORTED;
#endif

    AUDIOOUT_DBG(FEATURE_AUDIOOUT_AUDIO_ATTENUATION,LOG_FUNCTION_EXIT,"Status : %s",((retval == OK)?"SUCCESS":"ERROR"));
    return retval;
}


