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
*  File Name           :  shim_audiomixer.c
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
/*CQ=>ULive00751793=>Attenuating the audio decoder output run time at the audio mixer level in order to mix the PCM tone to be generated-v1.49*/
/*CQ=>ULive00751793=>Attenuating the audio decoder output run time at the audio mixer level in order to mix the PCM tone to be generated-v1.50*/
/*CQ=>ULive00751793=>Attenuating the audio decoder output run time at the audio mixer level in order to mix the PCM tone to be generated-v1.52*/
/*CQ=>ULive00857488-Compilation warnings are observed in SHIM v1.72 */
/*CQ=>ULive00870451-Enhance the SHIM2 debugs for more loglevels and support for induvidually enabling more log levels v1.81 */
/*CQ=>ULive00975382 - one crash in SHIMAttachAudioMixer -v2.10 */
/*CQ=>ULive01274982 - Close funtions needs to be implemenated for CDI devices opened by SHIM - v2.82 */
/*CQ=>ULive01731646-Dolby Streams downmixing is recommended to LT_RT. CI_356*/
/*CQ=>ULive01741319 - Initial SHIM transcoding changes CI_373*/
/*
    CQ=>ULive01502019-Implement the Passive Standby Suspend feature CI_503
    CQ=>ULive02093322-Cdi Issue 21 changes for audio setup CI_505
 */
/*CQ=>ULive02387057 - [Bharti 418] IOCTL AUDIO_MIXER_PORT_ATTACH is failing while attaching audio mixer port 0 to audiodecoder0 with parameter error*/
#include <math.h>
#include "shim_output.h"
#include "shim_debug.h"
#include "shim_audiomixer.h"
#include "hdishim_transcoder.h"

/******************************************************************************
 *  Variable declaration
 *******************************************************************************/
SHIM_AUDIO_MIXER gAudioMixer[SHIM_MAX_NUM_OF_AUDIO_MIXER];

/******************************************************************************
 *  Function Prototypes
 *******************************************************************************/
HDI_STATUS SHIMSetupAudioMixer(int  audiomixer);
HDI_STATUS SHIMInitializeAudioMixer(void);
HDI_STATUS SHIMAttachAudioMixer(int audiomixer,char *device);
HDI_STATUS  getAudioMixerFreePort(int audiomixer,int *freePort);

HDI_STATUS SHIMAODownMixControl(int audiomixer,uint32_t control);

HDI_STATUS SHIMconfigureAudioMixerPorts(int mixer_fd,AudioMixerMixConfiguration *mixconfig);
HDI_STATUS SHIMsetAudioMixerattenuationOffset(int audiomixer,int port,int attenuation_offset);

HDI_STATUS SHIMCloseAudioMixerDevice(void);
HDI_STATUS SHIMDeattachAudioMixer(int audiomixerid,char *devname);
bool SHIMIsattachedToAudioMixer(int audiomixerid,char *devname);
bool SHIMAudioMixerGetattachedAudioDecoder(int audiomixerid,char *devname);
HDI_STATUS SHIMSetupAudioMixerCap_V2(  SHIM_AUDIO_MIXER *pAudioMixer);
extern BOOLEAN gIsDeviceShared;
int gNumOfAudioMixerDevice = 0;
#ifdef AUDIO_MIXER_SUPPORTED

/******************************************************************************
 * Function:      SHIMCloseAudioMixerDevice
 * Inputs:        None
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This function will close the Audio Mixer device.
 ******************************************************************************/

HDI_STATUS SHIMCloseAudioMixerDevice(void)
{
   int count;

    HDI_STATUS usRetVal=OK;

    for (count=0;count<SHIM_MAX_NUM_OF_AUDIO_MIXER;++count)
    {
       if (-1 != gAudioMixer[count].fd)
       {

          usRetVal = AUDIOOUT_CLOSE(gAudioMixer[count].fd);
          if(usRetVal != 0)
          {
              AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,SHIM_LOG_ERROR,"Failed to Close Audio Mixer Device :%d",count);
      		usRetVal = NOT_OK;
          }
          else
          {
              gAudioMixer[count].fd = -1;
            //If closed state is not updated after this some other calls checking state is going wrong example: HDIReaquireAudioResources
            gAudioMixer[count].state=SHIM_DEVICE_CLOSED;

      		AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,SHIM_LOG_DEBUG_HIGH,"CLOSED Audio Mixer Device Successfully audiomixer:%d",count);
          }
          OSSemDestroy(gAudioMixer[count].pSem);
          gAudioMixer[count].pSem = NULL;

       }
    }

    return usRetVal;
}



HDI_STATUS SHIMconfigureAudioMixerPorts(int mixer_fd,AudioMixerMixConfiguration *mixconfig)
{
	int rv=0,count =0;
	int status=OK;
    UBYTE os_err;

    AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_FUNCTION_ENTRY,"\n");

   for (count =0;count <SHIM_MAX_NUM_OF_AUDIO_MIXER;++count )
    {
        if (gAudioMixer[count].fd == mixer_fd)
        {
            break;
        }
    }


    if (count<SHIM_MAX_NUM_OF_AUDIO_MIXER)
    {
		AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_DEBUG_MSG,"AUDIO_MIXER_MIX_CONFIGURE pending on semaphore \n ");
        OSSemPend(gAudioMixer[count].pSem,OS_NO_TIMEOUT,& os_err);
        if(os_err!=OS_NO_ERR)
        {
            AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_ERROR,"Failed to acquire semaphore");
            return NOT_OK;
        }
    }

	rv=AUDIOOUT_MIXER_IOCTL(mixer_fd,AUDIO_MIXER_MIX_CONFIGURE,mixconfig);
	if(rv<0)
	{
		AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_ERROR,"AUDIO_MIXER_MIX_CONFIGURE failed errno %d \n ",errno);
		status= NOT_OK;
	}

    if (count<SHIM_MAX_NUM_OF_AUDIO_MIXER)
    {
		AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_DEBUG_MSG,"AUDIO_MIXER_MIX_CONFIGURE releasing semaphore \n ");
        OSSemPost(gAudioMixer[count].pSem);
    }

    AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_FUNCTION_EXIT,"status=%d",status);
	return status;
}

HDI_STATUS SHIMsetAudioMixerattenuationOffset(int audiomixer,int port,int attenuation_offset)
{
	int rv=0;
	int status=OK;

	/*add the offset and configure the mixer*/
	gAudioMixer[audiomixer].pPortConfig[port].attenuation += attenuation_offset;

	/*gAudioMixer.mixConfig contains reference to  gAudioMixer.pPortConfig */


	status= SHIMconfigureAudioMixerPorts(gAudioMixer[audiomixer].fd,&gAudioMixer[audiomixer].MixConfig);
	if(rv != OK)
	{
		AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_ERROR,"SHIMconfigureAudioMixerPorts failed retval =%d \n ",rv);
		status= NOT_OK;
	}

	/*restore the org attenuation in the global*/
	gAudioMixer[audiomixer].pPortConfig[port].attenuation -= attenuation_offset;

	return status;

}


/******************************************************************************
 * Function:      SHIMSetupAudioMixerCap_V2()
 * Inputs:        pointer to an instant of SHIM_AUDIO_MIXER
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This function  retrieves its capabilities and
 *                     configures the device with the default values. This will be called for ISSUE 21 and later drivers only
 ******************************************************************************/

HDI_STATUS SHIMSetupAudioMixerCap_V2(  SHIM_AUDIO_MIXER *pAudioMixer)
{
        HDI_STATUS retval = OK;
          int i,maxPorts=0,rv;
    AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_FUNCTION_ENTRY,"");
    pAudioMixer->capsEx.version = AUDIO_MIXER_CAP_V2;
    pAudioMixer->capsEx.capabilitySize = sizeof(AudioMixerCapsV2);
    pAudioMixer->capsEx.capability = (AudioMixerCapsV2*)MALLOC(sizeof(AudioMixerCapsV2));
do{
    if (pAudioMixer->capsEx.capability == NULL)
    {
        AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_ERROR,"Could not allocate memory (size = %d bytes) to store audio mixer capabilities",sizeof(AudioMixerCapsV1));
        retval = NOT_OK;
        break;
    }
    rv = AUDIOOUT_MIXER_IOCTL(pAudioMixer->fd, AUDIO_MIXER_GET_CAPS_EX, &pAudioMixer->capsEx);
    if (rv != 0)
    {
        AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_ERROR,"IOCTL AUDIO_MIXER_GET_CAPS_EX returned error. errno = %d ", errno);
        retval = NOT_OK;
        break;
    }
    else
    {
        AudioMixerCapsV2* CapsV2;
        int numOutputportsConfig=0;
        CapsV2 = (AudioMixerCapsV2 *)pAudioMixer->capsEx.capability;
        AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_DEBUG_MSG,"Audio Mixer device capabilities: features: 0x%x, downMixModes: %d ",CapsV2->features,CapsV2->downmixModes);
        AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_DEBUG_MSG,"Audio Mixer device capabilities: attenuationMax: %d, attenuationStep: %d ", CapsV2->attenuationMax,CapsV2->attenuationStep);
        AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_DEBUG_MSG,"Audio Mixer device capabilities: outputPorts: %d, numConnections: %d, numPorts: %d ", CapsV2->outputPorts,CapsV2->numConnections,CapsV2->numPorts);
             pAudioMixer ->MaxAudioMixerAttenuation =CapsV2->attenuationMax; /*populating the global variable with maximum audio mixer input port attenuatoin from the capabilities*/
           if( CapsV2->outputPorts ==(AUDIO_MIXER_OUTPUT_FORMAT_2CH|AUDIO_MIXER_OUTPUT_FORMAT_6CH))
         {
                numOutputportsConfig = 2;
            }
           else
          {
            numOutputportsConfig =1;
          }
          pAudioMixer->mixerOutputPortConfiguration= (AudioMixerOutputPortConfiguration *)(MALLOC(  numOutputportsConfig* sizeof(AudioMixerOutputPortConfiguration)));
            for(i=0;i<numOutputportsConfig;i++)
            {
                if(i!=1)
               {
                      pAudioMixer->mixerOutputPortConfiguration[i].outputPort = AUDIO_MIXER_OUTPUT_FORMAT_2CH;
            if (CapsV2->downmixModes & AUDIO_MIXER_DOWNMIX_OVERRIDE_DOLBY_LT_RT)
            {
                       pAudioMixer->mixerOutputPortConfiguration[i].u.stereoDownMixStrategy =  AUDIO_MIXER_DOWNMIX_OVERRIDE_DOLBY_LT_RT;
            }
            else
            {
                        pAudioMixer->mixerOutputPortConfiguration[i].u.stereoDownMixStrategy= AUDIO_MIXER_DOWNMIX_DEFAULT;
                    }
               }
                else
                {
                    pAudioMixer->mixerOutputPortConfiguration[i].outputPort = AUDIO_MIXER_OUTPUT_FORMAT_6CH;
                }
            }
                pAudioMixer->configEx.numOutputConfigurations =numOutputportsConfig;
                pAudioMixer->configEx.outputPortConfigurations =  pAudioMixer->mixerOutputPortConfiguration;
            rv=AUDIOOUT_MIXER_IOCTL(pAudioMixer->fd,AUDIO_MIXER_CONFIGURE_EX,&pAudioMixer->configEx);
            if(rv != 0)
            {
                AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_ERROR,"IOCTL AUDIO_MIXER_CONFIGURE returned error. errno %d ",errno);
                retval = NOT_OK;
                break;
            }

        if(CapsV2->numPorts)
        {
            pAudioMixer->pPortConfig = (AudioMixerPortConfiguration *)MALLOC(sizeof(AudioMixerPortConfiguration)*(CapsV2->numPorts));
            if(pAudioMixer->pPortConfig ==NULL)
            {
                AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_ERROR,"Could not allocate memory (size = %d bytes) to store audio mixer port config",sizeof(AudioMixerPortConfiguration)*(CapsV2->numPorts));
                retval = NOT_OK;
                break;
            }
            pAudioMixer->pPortInfo=(SHIM_AUDIO_MIXER_PORT_INFO *)MALLOC(sizeof(SHIM_AUDIO_MIXER_PORT_INFO)*(CapsV2->numPorts));
            if(pAudioMixer->pPortInfo == NULL)
            {
                AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_ERROR,"Could not allocate memory (size = %d bytes) to store audio mixer port devices",sizeof(SHIM_AUDIO_MIXER_PORT_INFO)*(CapsV2->numPorts));
                retval = NOT_OK;
                break;
            }
        }
        else
        {
            AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_ERROR,"Audio Mixer reported that number of ports as zero");
            retval = NOT_OK;
            break;
        }
#ifdef PCM_PLAYER
        maxPorts=2;
#else
        maxPorts=1;
#endif
        if(CapsV2->numPorts < maxPorts)
        {
            AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_ERROR,"Number of ports supported by driver are %d, required ports = %d  ",CapsV2->numPorts,maxPorts);
            retval = NOT_OK;
            break;
        }
        if (maxPorts == 1)
        {
            pAudioMixer->pPortConfig[PORT_AUDIO_DECODER].portIndex=PORT_AUDIO_DECODER;
            pAudioMixer->pPortConfig[PORT_AUDIO_DECODER].attenuation=0;
        }
        else
        {
            pAudioMixer->pPortConfig[PORT_AUDIO_DECODER].portIndex=PORT_AUDIO_DECODER;
            pAudioMixer->pPortConfig[PORT_AUDIO_DECODER].attenuation=0; /*setting 0 attenuation on audio decoder to achive full volume */
            pAudioMixer->pPortConfig[PORT_PCM_PLAYER].portIndex=PORT_PCM_PLAYER;
            pAudioMixer->pPortConfig[PORT_PCM_PLAYER].attenuation=pAudioMixer ->MaxAudioMixerAttenuation; /*maximum attenuation on pcm player*/
        }
        for(i=0;i<CapsV2->numPorts;i++)
        {
            pAudioMixer->pPortInfo[i].bPortIsEmpty =TRUE;
            pAudioMixer->pPortInfo[i].portDeviceInfo.portIndex=i;
        }
        pAudioMixer->MixConfig.numPortConfigurations=maxPorts;
        pAudioMixer->MixConfig.portConfigurations=pAudioMixer->pPortConfig;
        pAudioMixer ->num_attachedports = 0;
        retval = SHIMconfigureAudioMixerPorts(pAudioMixer->fd,&pAudioMixer->MixConfig);
        if(retval != OK)
        {
            AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_ERROR," SHIMconfigureAudioMixerPorts returned error ");
            break;
        }
        pAudioMixer->state=SHIM_DEVICE_CONFIGURED;
    }
}while(0);
        return retval;
}
/******************************************************************************
 * Function:      SHIMInitializeAudioMixer()
 * Inputs:         None
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  Initialization routine of audio mixer device
 ******************************************************************************/
HDI_STATUS SHIMInitializeAudioMixer(void)
{
	HDI_STATUS HDIStatus = OK;
	int count;

	AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_FUNCTION_ENTRY,"");

       for ( count=0;count<SHIM_MAX_NUM_OF_AUDIO_MIXER; ++count)
       {
           HDIStatus = SHIMSetupAudioMixer(count);
           if (HDIStatus !=OK)
           {
               AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,SHIM_LOG_ERROR,"SHIMSetupAudioMixer returned error.");
               HDIStatus=NOT_OK;
               break;
           }
       }

	AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_FUNCTION_EXIT,"Status : %d",HDIStatus);

	return HDIStatus;
}

/******************************************************************************
 * Function:      SHIMSetupAudioMixer()
 * Inputs:        devName - Identifies the audio mixer device.
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This function opens the audio mixer device, retrieves its capabilities and
 *                     configures the device with the default values.
 ******************************************************************************/
HDI_STATUS SHIMSetupAudioMixer(int  audiomixer)
{
    SHIM_AUDIO_MIXER *pAudioMixer;
	HDI_STATUS retval = OK;
	int i,maxPorts=0,rv;
	uint32_t 	CapsVersions = 0;
    char devName[NDS_MAX_DEV_LENGTH] = {0};
    int flags = O_RDWR;
#if defined(SHIM_OTT_APPS_DEVICE_SHARING_ENABLED) && defined(O_CLOEXEC)
    flags = flags | O_CLOEXEC;
#endif

	AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_FUNCTION_ENTRY,"Opening AudioMixer audiomixer %d ",audiomixer);

     pAudioMixer=&gAudioMixer[audiomixer];
	pAudioMixer->state=SHIM_DEVICE_CLOSED;

	do
	{
          pAudioMixer ->pSem =OSSemCreate(1);
          if(pAudioMixer->pSem==NULL)
          {
              AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_ERROR,"Failed to create semaphore");
              retval=NOT_OK;
              break;
          }

	      sprintf(devName,"%s%d",AUDIO_MIXER_DEVICE_BASE,audiomixer);
		/* Open the audio mixer device */
		if((pAudioMixer->fd = AUDIOOUT_OPEN(devName, flags)) == -1)
		{
			AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_ERROR,"Can't open %s device, errno = %d  May have reached the max",devName, errno);
			retval = OK;
			break;
		}

			pAudioMixer->state=SHIM_DEVICE_OPENED;
               ++gNumOfAudioMixerDevice;
		if (( NULL == pAudioMixer->capsEx.capability ) || (gIsDeviceShared == TRUE)) /* EVO_2020_Update : Analysis Required */
		{
			/* Get the supported versions */
			rv = AUDIOOUT_MIXER_IOCTL(pAudioMixer->fd, AUDIO_MIXER_GET_CAPS_EX_VERSIONS, &CapsVersions);
			if(rv != 0)
			{
				AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_ERROR,"IOCTL AUDIO_MIXER_GET_CAPS_EX_VERSIONS returned error. errno = %d", errno);
				retval = NOT_OK;
				break;
			}

        AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_DEBUG_MSG,"CapsVersions is %d",CapsVersions);
            if(!(CapsVersions & AUDIO_MIXER_CAP_V1)
            &&(!(CapsVersions & AUDIO_MIXER_CAP_V2)))
			{
                AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_ERROR,"AudioMixer device does not support V1/V2 CAPS. (Supported Caps: 0x%x)",CapsVersions);
				retval = NOT_OK;
				break;
			}
            if(CapsVersions& AUDIO_MIXER_CAP_V1)
           {
			pAudioMixer->capsEx.version = AUDIO_MIXER_CAP_V1;
			pAudioMixer->capsEx.capabilitySize = sizeof(AudioMixerCapsV1);
			pAudioMixer->capsEx.capability = (AudioMixerCapsV1*)MALLOC(sizeof(AudioMixerCapsV1));
			if (pAudioMixer->capsEx.capability == NULL)
			{
				AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_ERROR,"Could not allocate memory (size = %d bytes) to store audio mixer capabilities",sizeof(AudioMixerCapsV1));
				retval = NOT_OK;
				break;
			}

			/* Get the audio mixer capabilities */
			rv = AUDIOOUT_MIXER_IOCTL(pAudioMixer->fd, AUDIO_MIXER_GET_CAPS_EX, &pAudioMixer->capsEx);
			if (rv != 0)
			{
				AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_ERROR,"IOCTL AUDIO_MIXER_GET_CAPS_EX returned error. errno = %d ", errno);
				retval = NOT_OK;
				break;
			}
			else
			{
				AudioMixerCapsV1* CapsV1;

				CapsV1 = (AudioMixerCapsV1 *)pAudioMixer->capsEx.capability;
				AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_DEBUG_MSG,"Audio Mixer device capabilities: features: 0x%x, downMixModes: %d ",CapsV1->features,CapsV1->downmixModes);
				AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_DEBUG_MSG,"Audio Mixer device capabilities: attenuationMax: %d, attenuationStep: %d ", CapsV1->attenuationMax,CapsV1->attenuationStep);
				AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_DEBUG_MSG,"Audio Mixer device capabilities: outputFormats: %d, numConnections: %d, numPorts: %d ", CapsV1->outputFormats,CapsV1->numConnections,CapsV1->numPorts);

                     pAudioMixer ->MaxAudioMixerAttenuation =CapsV1->attenuationMax; /*populating the global variable with maximum audio mixer input port attenuatoin from the capabilities*/

				/* Configure the audio mixer with the default downmix strategy and output format */

				if (CapsV1->downmixModes & AUDIO_MIXER_DOWNMIX_OVERRIDE_DOLBY_LT_RT)
				{
					pAudioMixer->config.downMixStrategy = AUDIO_MIXER_DOWNMIX_OVERRIDE_DOLBY_LT_RT;
				}
				else
				{
					pAudioMixer->config.downMixStrategy = AUDIO_MIXER_DOWNMIX_DEFAULT;
				}


				if (CapsV1->outputFormats & AUDIO_MIXER_OUTPUT_FORMAT_2CH)
				{
					pAudioMixer->config.outputFormat=AUDIO_MIXER_OUTPUT_FORMAT_2CH;
				}
				else if (CapsV1->outputFormats & AUDIO_MIXER_OUTPUT_FORMAT_6CH)
				{
					pAudioMixer->config.outputFormat=AUDIO_MIXER_OUTPUT_FORMAT_6CH;
				}
				else
				{

				    AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_ERROR,"Audio Mixer device doesnt support both 2.0 and 5.1 PCM outputs: outputFormats: %d", CapsV1->outputFormats);
					retval = NOT_OK;
					break;

				}

				rv=AUDIOOUT_MIXER_IOCTL(pAudioMixer->fd,AUDIO_MIXER_CONFIGURE,&pAudioMixer->config);
				if(rv != 0)
				{
					AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_ERROR,"IOCTL AUDIO_MIXER_CONFIGURE returned error. errno %d ",errno);
					retval = NOT_OK;
					break;
				}

				if(CapsV1->numPorts)
				{
					pAudioMixer->pPortConfig = (AudioMixerPortConfiguration *)MALLOC(sizeof(AudioMixerPortConfiguration)*(CapsV1->numPorts));
					if(pAudioMixer->pPortConfig ==NULL)
					{
						AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_ERROR,"Could not allocate memory (size = %d bytes) to store audio mixer port config",sizeof(AudioMixerPortConfiguration)*(CapsV1->numPorts));
						retval = NOT_OK;
						break;
					}

					pAudioMixer->pPortInfo=(SHIM_AUDIO_MIXER_PORT_INFO *)MALLOC(sizeof(SHIM_AUDIO_MIXER_PORT_INFO)*(CapsV1->numPorts));
					if(pAudioMixer->pPortInfo == NULL)
					{
						AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_ERROR,"Could not allocate memory (size = %d bytes) to store audio mixer port devices",sizeof(SHIM_AUDIO_MIXER_PORT_INFO)*(CapsV1->numPorts));
						retval = NOT_OK;
						break;
					}
				}
				else
				{
					AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_ERROR,"Audio Mixer reported that number of ports as zero");
					retval = NOT_OK;
					break;
				}

#ifdef PCM_PLAYER
				maxPorts=2;
#else
				maxPorts=1;
#endif

				if(CapsV1->numPorts < maxPorts)
				{
					AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_ERROR,"Number of ports supported by driver are %d, required ports = %d  ",CapsV1->numPorts,maxPorts);
					retval = NOT_OK;
					break;
				}

				if (maxPorts == 1)
				{
					/* When audio mixer is connected to only AudioDecoder and when there is no PCM player
					the attenuation is set to zero */
					pAudioMixer->pPortConfig[PORT_AUDIO_DECODER].portIndex=PORT_AUDIO_DECODER;
					pAudioMixer->pPortConfig[PORT_AUDIO_DECODER].attenuation=0;
				}
				else
				{
					/* When audio mixer is connected to both AudioDecoder and PCM player, we have to set the attenuation
					   values on the ports based on the formula attentuation=100 * 20 log(gain) */

					/* Sum of gain applied on all the ports of the audioMixer should be 1. on run time Based on the requirement we can
					   increase the gain on one port and reduce it on the other port. Here in our configuration we want to give
					   priority to voice/audio over the PCM player, hence on the port connected to audio decoder we are
					   applying a gain of 0.7 and on the port applied to the PCM player we are applying a gain of 0.3
					   Calculated attenuation values when gain is 0.5 , 0.5 on port1, port2 = {-602, -602}
					   Calculated attenuation values when gain is 0.7 , 0.3 on port1, port2 = {-309, -1045}
					   Calculated attenuation values when gain is 0.6 , 0.4 on port1, port2 = {-443, -795}
					   */

					pAudioMixer->pPortConfig[PORT_AUDIO_DECODER].portIndex=PORT_AUDIO_DECODER;
					pAudioMixer->pPortConfig[PORT_AUDIO_DECODER].attenuation=0; /*setting 0 attenuation on audio decoder to achive full volume */
					pAudioMixer->pPortConfig[PORT_PCM_PLAYER].portIndex=PORT_PCM_PLAYER;
					pAudioMixer->pPortConfig[PORT_PCM_PLAYER].attenuation=pAudioMixer ->MaxAudioMixerAttenuation; /*maximum attenuation on pcm player*/
				}

				for(i=0;i<CapsV1->numPorts;i++)
				{
					/* Set all the ports not used  */
					pAudioMixer->pPortInfo[i].bPortIsEmpty =TRUE;
					pAudioMixer->pPortInfo[i].portDeviceInfo.portIndex=i;

				}
				pAudioMixer->MixConfig.numPortConfigurations=maxPorts;
				pAudioMixer->MixConfig.portConfigurations=pAudioMixer->pPortConfig;
                     pAudioMixer ->num_attachedports = 0;

				/* Configure all the ports with 0 attentuation */  //abhiram:TBD (call configureAudioMixerPorts function)
                retval = SHIMconfigureAudioMixerPorts(pAudioMixer->fd,&pAudioMixer->MixConfig);
				if(retval != OK)
				{
					AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_ERROR," SHIMconfigureAudioMixerPorts returned error ");
					break;
				}
				pAudioMixer->state=SHIM_DEVICE_CONFIGURED;
			}
		}

            else if( CapsVersions & AUDIO_MIXER_CAP_V2)
            {
                SHIMSetupAudioMixerCap_V2(pAudioMixer);
           }
      }
			else
		{

            CapsVersions = gAudioMixer[audiomixer].capsEx.version;
            
		    if ( CapsVersions & AUDIO_MIXER_CAP_V1)
            {      
    			AudioMixerCapsV1* CapsV1;
    			CapsV1 = (AudioMixerCapsV1 *)pAudioMixer->capsEx.capability;
    			AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,SHIM_LOG_DEBUG_HIGH,"Audio mixer capability is valid");
    			rv=AUDIOOUT_MIXER_IOCTL(pAudioMixer->fd,AUDIO_MIXER_CONFIGURE,&pAudioMixer->config);
    			if(rv != 0)
    			{
    				AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_ERROR,"IOCTL AUDIO_MIXER_CONFIGURE returned error. errno %d ",errno);
    				retval = NOT_OK;
    				break;
    			}
    			for(i=0;i<CapsV1->numPorts;i++)
    			{
    				pAudioMixer->pPortInfo[i].bPortIsEmpty =TRUE;
    				pAudioMixer->pPortInfo[i].portDeviceInfo.portIndex=i;
    			}
                	retval = SHIMconfigureAudioMixerPorts(pAudioMixer->fd,&pAudioMixer->MixConfig);
    			if(retval != OK)
    			{
    				AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_ERROR," SHIMconfigureAudioMixerPorts returned error ");
    				break;
    			}
            }
            else if ( CapsVersions & AUDIO_MIXER_CAP_V2)
            {
                SHIMSetupAudioMixerCap_V2(pAudioMixer);
            }
		}
	}while(0);

	AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_FUNCTION_EXIT,"Status : %s",((retval == OK)?"SUCCESS":"ERROR"));
	return retval;
}

/******************************************************************************
 * Function:      SHIMAttachAudioMixer()
 * Inputs:         device - devicename to which the audio mixer has to be connected
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This API is used to connect the audio mixer to the specified device.
 ******************************************************************************/
HDI_STATUS SHIMAttachAudioMixer(int audiomixer,char *device)
{
	int freePort;
	int retval;
	SHIM_AUDIO_MIXER *pAudioMixer;
    UBYTE os_err;

	AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_FUNCTION_ENTRY," ");

    if (gAudioMixer[audiomixer].state != SHIM_DEVICE_CLOSED)
    {
        OSSemPend(gAudioMixer[audiomixer].pSem,OS_NO_TIMEOUT,& os_err);
        if(os_err!=OS_NO_ERR)
        {
            AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_ERROR,"Failed to acquire semaphore");
            return NOT_OK;
        }

    	retval=getAudioMixerFreePort(audiomixer,&freePort);
    	if(retval == OK)
    	{
    		AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_DEBUG_MSG,"Attaching audio mixer port %d to device %s ",freePort,device);
    		pAudioMixer = &gAudioMixer[audiomixer];
    		pAudioMixer->pPortInfo[freePort].bPortIsEmpty =FALSE;
    		pAudioMixer->pPortInfo[freePort].portDeviceInfo.device.length=NDS_MAX_DEV_LENGTH;
    		pAudioMixer->pPortInfo[freePort].portDeviceInfo.device.name=(char *)MALLOC(NDS_MAX_DEV_LENGTH);

            strncpy(pAudioMixer->pPortInfo[freePort].portDeviceInfo.device.name,device,(NDS_MAX_DEV_LENGTH-1));
            pAudioMixer->pPortInfo[freePort].portDeviceInfo.device.name[NDS_MAX_DEV_LENGTH-1]='\0';
            pAudioMixer->pPortInfo[freePort].portDeviceInfo.device.length=strlen(pAudioMixer->pPortInfo[freePort].portDeviceInfo.device.name)+1;
            pAudioMixer->pPortInfo[freePort].portDeviceInfo.portIndex = freePort;

    		/* SGMAUDIO: Client has to make sure the same decoder is not already attached to mixer*/
    		retval=AUDIOOUT_MIXER_IOCTL(pAudioMixer->fd,AUDIO_MIXER_PORT_ATTACH,&pAudioMixer->pPortInfo[freePort].portDeviceInfo);
    		if(retval != 0)
    		{
    			AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_ERROR,"IOCTL AUDIO_MIXER_PORT_ATTACH returned error. errno = %d ",errno);
    			retval = NOT_OK;
    		}

              ++pAudioMixer->num_attachedports;

    		pAudioMixer->state = SHIM_DEVICE_ATTACHED;
    		AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_DEBUG_MSG,"Successfully attached audio mixer port %d to device %s ",freePort,device);
    	}
    	else
    	{
    		AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_ERROR,"All the audio mixer ports are used. No free port available.");
    		retval = NOT_OK;
    	}

        OSSemPost(gAudioMixer[audiomixer].pSem);
    }
	AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_FUNCTION_EXIT,"Status : %s",((retval == OK)?"SUCCESS":"ERROR"));
	return retval;
}

HDI_STATUS SHIMDeattachAudioMixer(int audiomixerid,char *devname)
{
     int port;
     uint8_t numPorts;
     HDI_STATUS retval = NOT_OK;
     UBYTE os_err;

    AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_FUNCTION_ENTRY,"audiomixer:%d  devname:%s ",audiomixerid,devname);
    if (gAudioMixer[audiomixerid].state != SHIM_DEVICE_CLOSED)
    {
       OSSemPend(gAudioMixer[audiomixerid].pSem,OS_NO_TIMEOUT,& os_err);
       if(os_err!=OS_NO_ERR)
       {
           AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_ERROR,"Failed to acquire semaphore");
           return NOT_OK;
       }

       if ( SHIM_DEVICE_ATTACHED == gAudioMixer[audiomixerid].state)
       {
            /*Free audio mixer0 if attached to the audio decoder used here*/
               if( (gAudioMixer[audiomixerid].capsEx.version == AUDIO_MIXER_CAP_V1)

                ||(gAudioMixer[audiomixerid].capsEx.version == AUDIO_MIXER_CAP_V2)

                )
                {
         	   if (gAudioMixer[audiomixerid].capsEx.version == AUDIO_MIXER_CAP_V1)
            	{
                           AudioMixerCapsV1 *pAudioMixerCapsV1;
                           pAudioMixerCapsV1 =(AudioMixerCapsV1 *) gAudioMixer[audiomixerid].capsEx.capability;
                           numPorts = pAudioMixerCapsV1->numPorts;
                     }
                     else if(gAudioMixer[audiomixerid].capsEx.version == AUDIO_MIXER_CAP_V2)
                     {
                        AudioMixerCapsV2 *pAudioMixerCapsV2;
                        pAudioMixerCapsV2 =(AudioMixerCapsV2 *) gAudioMixer[audiomixerid].capsEx.capability;
                        numPorts =   pAudioMixerCapsV2->numPorts;
                     }
                    for(port=0; port<numPorts; port++)
            		{
            			if (gAudioMixer[audiomixerid].pPortInfo[port].bPortIsEmpty == FALSE)
            			{
                                 if( strcmp(gAudioMixer[audiomixerid].pPortInfo[port].portDeviceInfo.device.name,devname) == 0 )
                                 {
            	                     AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_DEBUG_MSG,"%s  was attached to audiomixer0 ",devname);
                                    /*This decoder used for transcoding is attached to audiomixer0,so remove the decoder from this audiomixer*/
                                     if ( 0 != AUDIOOUT_MIXER_IOCTL(gAudioMixer[audiomixerid].fd,AUDIO_MIXER_PORT_DETACH,&port) )
                                     {
            	                           AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_ERROR,"failed to detach %s from audiomixer%d port:%d",devname,audiomixerid,port);
                                     }
                                     else
                                     {
                                          retval = OK;
                                          free(gAudioMixer[audiomixerid].pPortInfo[port].portDeviceInfo.device.name);
                                          gAudioMixer[audiomixerid].pPortInfo[port].portDeviceInfo.device.name = NULL;
                                          gAudioMixer[audiomixerid].pPortInfo[port].portDeviceInfo.device.length = 0;
                                          gAudioMixer[audiomixerid].pPortInfo[port].bPortIsEmpty = TRUE;
            	                           AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_DEBUG_MSG,"sucessfully deattached %s from audiomixer%d port%d",devname,audiomixerid,port);
                                       --gAudioMixer[audiomixerid].num_attachedports;
                                       /*If it is last detach port then move to configured state as per spec*/
                                       if ( gAudioMixer[audiomixerid].num_attachedports == 0)
                                       {
                                          gAudioMixer[audiomixerid].state = SHIM_DEVICE_CONFIGURED;
                                       }
                                     }
                                     break;
                                 }
            			}
            		}
            	}
         }
        else
         {
            AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_ERROR,"audiomixerid:%d is not in attached state",audiomixerid);
         }
        OSSemPost(gAudioMixer[audiomixerid].pSem);
   }

   AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_FUNCTION_EXIT,"%d ",retval);

     return retval;
}


bool SHIMIsattachedToAudioMixer(int audiomixerid,char *devname)
{
     int port;
     HDI_STATUS retval = OK;

    AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_FUNCTION_ENTRY,"audiomixer:%d  devname:%s ",audiomixerid,devname);

       if ( SHIM_DEVICE_ATTACHED == gAudioMixer[audiomixerid].state)
       {
            /*Free audio mixer0 if attached to the audio decoder used here*/
         	   if (gAudioMixer[audiomixerid].capsEx.version == AUDIO_MIXER_CAP_V1)
            	{
                    AudioMixerCapsV1 *pAudioMixerCapsV1;
            		pAudioMixerCapsV1 =(AudioMixerCapsV1 *)(gAudioMixer[audiomixerid].capsEx.capability);
            		for(port=0; port<pAudioMixerCapsV1->numPorts; port++)
            		{
            			if (gAudioMixer[audiomixerid].pPortInfo[port].bPortIsEmpty == FALSE)
            			{
                                 if( strcmp(gAudioMixer[audiomixerid].pPortInfo[port].portDeviceInfo.device.name,devname) == 0 )
                                 {
            	                     AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_DEBUG_MSG,"%s  is attached to audiomixer%d ",devname,audiomixerid);
                                    /*This decoder used for transcoding is attached to audiomixer0,so remove the decoder from this audiomixer*/
                                    retval =  TRUE;
                                 }
                        }
                    }
                }
              else  if (gAudioMixer[audiomixerid].capsEx.version == AUDIO_MIXER_CAP_V2)
               {
                    AudioMixerCapsV2 *pAudioMixerCapsV2;
                    pAudioMixerCapsV2 =(AudioMixerCapsV2 *)(gAudioMixer[audiomixerid].capsEx.capability);
                    for(port=0; port<pAudioMixerCapsV2->numPorts; port++)
                    {
                        if (gAudioMixer[audiomixerid].pPortInfo[port].bPortIsEmpty == FALSE)
                        {
                                 if( strcmp(gAudioMixer[audiomixerid].pPortInfo[port].portDeviceInfo.device.name,devname) == 0 )
                                 {
                                     AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_DEBUG_MSG,"%s  is attached to audiomixer%d ",devname,audiomixerid);
                                    retval =  TRUE;
                                 }
            			}
            		}
            	}
         }
        else
         {
            AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_ERROR,"audiomixerid:%d is not in attached state",audiomixerid);
            retval = FALSE;
         }

   AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_FUNCTION_EXIT,"%s  IS attached to audiomixer0 ",devname);

     return  retval;
}

bool SHIMAudioMixerGetattachedAudioDecoder(int audiomixerid,char *devname)
{
     int port;
     HDI_STATUS retval = OK;

    AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_FUNCTION_ENTRY,"audiomixer:%d  devname:%s ",audiomixerid,devname);

       if ( SHIM_DEVICE_ATTACHED == gAudioMixer[audiomixerid].state)
       {
            /*Free audio mixer0 if attached to the audio decoder used here*/
         	   if (gAudioMixer[audiomixerid].capsEx.version == AUDIO_MIXER_CAP_V1)
            	{
                        AudioMixerCapsV1 *pAudioMixerCapsV1;
            		pAudioMixerCapsV1 =(AudioMixerCapsV1 *)(gAudioMixer[audiomixerid].capsEx.capability);
            		for(port=0; port<pAudioMixerCapsV1->numPorts; port++)
            		{
            			if (gAudioMixer[audiomixerid].pPortInfo[port].bPortIsEmpty == FALSE)
            			{
                                 if( strstr(gAudioMixer[audiomixerid].pPortInfo[port].portDeviceInfo.device.name,AUDIO_DECODER_DEVICE_X) != NULL )
                                 {
            	                     AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_DEBUG_MSG,"%s  is attached to audiomixer%d ",devname,audiomixerid);
                                    /*This decoder used for transcoding is attached to audiomixer0,so remove the decoder from this audiomixer*/
                                    strcpy(devname,gAudioMixer[audiomixerid].pPortInfo[port].portDeviceInfo.device.name);
                                     retval = TRUE;
                                 }
                        }
                    }
                }
               else   if (gAudioMixer[audiomixerid].capsEx.version == AUDIO_MIXER_CAP_V2)
                {
                         AudioMixerCapsV2 *pAudioMixerCapsV2;
                    pAudioMixerCapsV2 =(AudioMixerCapsV2 *)(gAudioMixer[audiomixerid].capsEx.capability);
                    for(port=0; port<pAudioMixerCapsV2->numPorts; port++)
                    {
                        if (gAudioMixer[audiomixerid].pPortInfo[port].bPortIsEmpty == FALSE)
                        {
                                 if( strstr(gAudioMixer[audiomixerid].pPortInfo[port].portDeviceInfo.device.name,AUDIO_DECODER_DEVICE_X) != NULL )
                                 {
                                     AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_DEBUG_MSG,"%s  is attached to audiomixer%d ",devname,audiomixerid);
                                    strcpy(devname,gAudioMixer[audiomixerid].pPortInfo[port].portDeviceInfo.device.name);
                                     retval = TRUE;
                                 }
            			}
            		}
            	}
         }
        else
         {
            AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_ERROR,"audiomixerid:%d is not in attached state",audiomixerid);
            retval = FALSE;
         }

   AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_FUNCTION_EXIT,"%s  IS attached to audiomixer0 ",devname);

     return  retval;
}



/******************************************************************************
 * Function:      getAudioMixerFreePort()
 * Inputs:         freePort - pointer to hold the audio mixer freeport
 * Ouputs:        freePort
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This API is used to get the free mixer port available.
 ******************************************************************************/
HDI_STATUS  getAudioMixerFreePort(int audiomixer,int *freePort)
{
	int port;


	AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_FUNCTION_ENTRY,"audiomixer:%d ",audiomixer);

	if (gAudioMixer[audiomixer].capsEx.version == AUDIO_MIXER_CAP_V1)
	{
	    AudioMixerCapsV1 *pAudioMixerCapsV1;
		pAudioMixerCapsV1 =(AudioMixerCapsV1 *)(gAudioMixer[audiomixer].capsEx.capability);
		for(port=0; port<pAudioMixerCapsV1->numPorts; port++)
		{
			if (gAudioMixer[audiomixer].pPortInfo[port].bPortIsEmpty == TRUE)
			{
				*freePort=port;
                gAudioMixer[audiomixer].pPortInfo[port].bPortIsEmpty = FALSE;
				AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_DEBUG_MSG,"returning free port %d",port);
				return OK;
			}
		}
	}
    	else if (gAudioMixer[audiomixer].capsEx.version == AUDIO_MIXER_CAP_V2)
	{
	    AudioMixerCapsV2 *pAudioMixerCapsV2;
		pAudioMixerCapsV2 =(AudioMixerCapsV2 *)(gAudioMixer[audiomixer].capsEx.capability);
		for(port=0; port<pAudioMixerCapsV2->numPorts; port++)
		{
			if (gAudioMixer[audiomixer].pPortInfo[port].bPortIsEmpty == TRUE)
			{
				*freePort=port;
                gAudioMixer[audiomixer].pPortInfo[port].bPortIsEmpty = FALSE;
				AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_DEBUG_MSG,"returning free port %d",port);
				return OK;
			}
		}
	}
	AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_ERROR,"All the audio mixer ports are used. No free port available.");
	return NOT_OK;
}

#endif

/******************************************************************************
 * Function:      SHIMAoDownMixControl()
 * Inputs:         control - downmix control
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:
 ******************************************************************************/
HDI_STATUS SHIMAODownMixControl(int audiomixer,uint32_t control)
{
	HDI_STATUS retval=OK;
	int rv;

#ifdef AUDIO_MIXER_SUPPORTED
	AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_DEBUG_MSG,"control= 0x%x ",control);

       switch (control)
       {
            case AUDIO_MIXER_DOWNMIX_OVERRIDE_DOLBY_LO_RO:
            case AUDIO_MIXER_DOWNMIX_OVERRIDE_DOLBY_LT_RT:
            case AUDIO_MIXER_DOWNMIX_DEFAULT:
                     break;
            default:
              	AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_ERROR,"Invalid downmix mode(%d) passed ",control);
                     return NOT_OK;
       }

       ENTER_PROTECTED_AUDIO_OUT();

	gAudioMixer[audiomixer].config.downMixStrategy=control;
	gAudioMixer[audiomixer].config.outputFormat=AUDIO_MIXER_OUTPUT_FORMAT_2CH;

	rv=AUDIOOUT_MIXER_IOCTL(gAudioMixer[audiomixer].fd,AUDIO_MIXER_CONFIGURE,&gAudioMixer[audiomixer].config);
	if(rv != 0)
	{
		AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_ERROR,"IOCTL AUDIO_MIXER_CONFIGURE returned error. errno %d ",errno);
		retval = NOT_OK;
	}

       LEAVE_PROTECTED_AUDIO_OUT();
#endif

	AUDIOOUT_DBG(FEATURE_AUDIOOUT_REST_ALL,LOG_FUNCTION_EXIT,"Status : %s",((retval == OK)?"SUCCESS":"ERROR"));
	return retval;
}


