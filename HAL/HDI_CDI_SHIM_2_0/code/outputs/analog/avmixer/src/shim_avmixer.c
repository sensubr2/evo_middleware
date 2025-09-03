/*****************************************************************************
 *  Copyright (c) 2005  : NDS Ltd
 *
 *  P R O P R I E T A R Y    &    C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  Fusion 1 (F1)
 *  Task/Module Name    :  HDI to CDI Conversion Layer
 *  File Name           :  shim_avmixer.c
 *  Author              :  
 *  Originated          :  17/11/2008
 *
 *  Description         :  Implementation of AV Mixer component for Video Output Module 
 *
 ******************************************************************************
 *
 *  Modification History  (Ref. CVS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.2  $$Author:   vinayv  $$Date:   Oct 11 2006 15:21:58  $
 *  $Revision:   1.3  $$Author:   sitaramm  $$Date:   Nov 17 2008 11:00:00  $
 *  ******************************************************************************/
/*CQ=>ULive00792212 - [Clone of 692495] - Obsolete AV_MIXER_GET_CAPS IOCTL usage needs to be avoided - v1.66 */
/*CQ=>ULive00857488-Compilation warnings are observed in SHIM v1.72 */
/*CQ=>ULive00870451-Enhance the SHIM2 debugs for more loglevels and support for induvidually enabling more log levels v1.81 */


#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <unistd.h>
#include <fcntl.h>
#include <stropts.h>
#include <string.h>
#include <errno.h>
#include <sys/mman.h>
#include <poll.h>
#include <signal.h>
#include <common.h>
#include <avmixer.h>
#include "ucos.h"
#include "type.h"
#include "hditype.h"
#include "hdivideo.h"
#include "hdicore.h"
#include "hdievent.h"
#include "swconfig.h"
#include "drvinit.h"
#include "drvvideoout.h"
#include "shim_proc_hndlr.h"
#include "shim_debug.h"
#include "shim_avmixer.h"

SHIM_AVMIXER_t g_SHIM_avmixer;

extern OS_EVENT *video_mod_sem;

/* Proc Interface  Registered Handler */
void SHIM_AVMIXER_proc_read_handler(char *buf,unsigned int buffer_size, char *arglist);

#ifdef SHIM_AVMIXER_SUPPORT
/******************************************************************************
 * Function    :  SHIM_AVMIXER_Init
 * Description :  This routine will initialize the AVMixer device data structure
 * Inputs      :  None 
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/

HDI_STATUS SHIM_AVMIXER_Init(void)
{
   HDI_STATUS HdiStatus=OK;
   PROC_REGISTRY p = {"AVMixer", SHIM_AVMIXER_proc_read_handler,DEFAULT_PROC_BUFFER};
   int iRetVal;

   AVOUTPUT_DBG(FEATURE_AVOUTPUT_AVMIXER,LOG_FUNCTION_ENTRY,"");

   /* Register with the proc interface an handler to the AVMixer device */  
   iRetVal = proc_register_hndlr(&p);
   if(iRetVal !=0)
   {
       AVOUTPUT_DBG(FEATURE_AVOUTPUT_AVMIXER,LOG_ERROR,"Failed to Register AVMixer device Proc Handler ");
   }
   
   g_SHIM_avmixer.fd = -1;
   g_SHIM_avmixer.av_mixer_state=AV_MIXER_CLOSED;

   AVOUTPUT_DBG(FEATURE_AVOUTPUT_AVMIXER,LOG_FUNCTION_EXIT," Returned value HdiStatus=%u",HdiStatus);
   return HdiStatus;
}
/******************************************************************************
 * Function    :  SHIM_AVMIXER_DeInit
 * Description :  This routine will release the resources of the AVMixer device 
 * Inputs      :  None 
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/

HDI_STATUS SHIM_AVMIXER_DeInit(void)
{
   HDI_STATUS HdiStatus=OK;

   AVOUTPUT_DBG(FEATURE_AVOUTPUT_AVMIXER,LOG_FUNCTION_ENTRY,"");
   if(  g_SHIM_avmixer.fd!=-1)
   {
      AVOUTPUT_AVMIXER_CLOSE(  g_SHIM_avmixer.fd);
      g_SHIM_avmixer.fd=-1;
      g_SHIM_avmixer.av_mixer_state=AV_MIXER_CLOSED;
   }
   else
   {
      AVOUTPUT_DBG(FEATURE_AVOUTPUT_AVMIXER,LOG_ERROR," AvMixer device is already closed");
   }

   AVOUTPUT_DBG(FEATURE_AVOUTPUT_AVMIXER,LOG_FUNCTION_EXIT," Returned value HdiStatus=%u",HdiStatus);
   return HdiStatus;
}


/******************************************************************************
 * Function    :  VOEnableAVmixer
 * Description :  This routine will setup the specified AVMixer device if enable flag is set otherwise specified AVMIxer device will be closed.
 * Inputs      :  avMixerId  -> AVMixer Identifier
 *                enable     -> Flag to indicate whether device has to enabled or disabled
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/

HDI_STATUS VOEnableAVmixer( int avMixerId,
      int enable
      )
{
   HDI_STATUS HdiStatus=OK;
   UBYTE err;

   AVOUTPUT_DBG(FEATURE_AVOUTPUT_AVMIXER,LOG_FUNCTION_ENTRY,"");

   OSSemPend(video_mod_sem,OS_NO_TIMEOUT,&err);
   if(err!=OS_NO_ERR)
   {
      AVOUTPUT_DBG(FEATURE_AVOUTPUT_AVMIXER,LOG_ERROR," failed to acquire semaphore");
      HdiStatus =NOT_OK;
   }
   else
   {
      if(enable)
      {
         HdiStatus = SHIM_AVMIXER_Setup(AVMIXER_DEVICE, &g_SHIM_avmixer);
         if(HdiStatus != OK)
         {
            AVOUTPUT_DBG(FEATURE_AVOUTPUT_AVMIXER,LOG_DEBUG_MSG,"setupAVMixer returned %u", HdiStatus);
            HdiStatus =NOT_OK;
         }
      }
      else
      {
         if(g_SHIM_avmixer.fd != -1)
         {
            AVOUTPUT_AVMIXER_CLOSE(g_SHIM_avmixer.fd);
            g_SHIM_avmixer.fd=-1;
            g_SHIM_avmixer.av_mixer_state=AV_MIXER_CLOSED;
         }
      }
      OSSemPost(video_mod_sem);
   }

   AVOUTPUT_DBG(FEATURE_AVOUTPUT_AVMIXER,LOG_FUNCTION_EXIT," Returned value HdiStatus=%u",HdiStatus);
   return HdiStatus;
}

/******************************************************************************
 * Function    :  SHIM_AVMIXER_Setup
 * Description :  This routine will setup the specified AVMixer device and make ready to operate (i.e open the device and retrieve its capabilities)
 * Inputs      :  devName   -> AV mixer device name 
 *                pAVMixer  -> pointer to the global AVMixer data structure
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/

HDI_STATUS SHIM_AVMIXER_Setup( char *devName,
      SHIM_AVMIXER_t *pAVMixer
      )
{
   HDI_STATUS HdiStatus = OK;
   int rv;
   uint32_t version;
   int flags = O_RDWR;
#if defined(SHIM_OTT_APPS_DEVICE_SHARING_ENABLED) && defined(O_CLOEXEC)
   flags = flags | O_CLOEXEC;
#endif
   
   AVOUTPUT_DBG(FEATURE_AVOUTPUT_AVMIXER,LOG_FUNCTION_ENTRY,"");

   do 
   {
   
      sprintf(pAVMixer->name, "%s", devName);
      if(pAVMixer->fd != -1)
      {
         AVOUTPUT_DBG(FEATURE_AVOUTPUT_AVMIXER,LOG_DEBUG_MSG,"AVMixer is laready opened");
         HdiStatus = OK;
		 break;
      }
   
      pAVMixer->fd = AVOUTPUT_AVMIXER_OPEN(pAVMixer->name, flags);
      if(pAVMixer->fd == -1)
      {
         AVOUTPUT_DBG(FEATURE_AVOUTPUT_AVMIXER,LOG_ERROR,"Can't open %s Device,  :Error message :%s (error no = %d)", pAVMixer->name,strerror(errno),errno);
         HdiStatus = NOT_OK;
		 break;
      }
	  
      rv=AVOUTPUT_AVMIXER_IOCTL(pAVMixer->fd,AVMIXER_GET_CAPS_EX_VERSIONS,&version);      
      if (rv == -1)
      {
            AVOUTPUT_DBG(FEATURE_AVOUTPUT_AVMIXER,LOG_ERROR,"IOCTL AVMIXER_GET_CAPS_EX_VERSIONS failed errno=%d ",errno);
            HdiStatus=NOT_OK;
            break;
      } 	
	  if (version & AVMIXER_CAP_V1)
	  {	  
          pAVMixer->av_mixer_state=AV_MIXER_OPENED;
     	  pAVMixer->capsEx.capabilitySize = sizeof(AVMixerCapsV1);
          pAVMixer->capsEx.version = AVMIXER_CAP_V1;
          pAVMixer->capsEx.capability = malloc(sizeof(AVMixerCapsV1));
          if (pAVMixer->capsEx.capability == NULL)
          {
                AVOUTPUT_DBG(FEATURE_AVOUTPUT_AVMIXER,LOG_ERROR,"Could not allocate memory of size (%d) for storing the caps of AV Mixer",sizeof(AVMixerCapsEx));
                HdiStatus=NOT_OK;
    			break;
          }
          rv = AVOUTPUT_AVMIXER_IOCTL (pAVMixer->fd, AVMIXER_GET_CAPS_EX, &pAVMixer->capsEx);
          if(rv < 0)
          {
             AVOUTPUT_DBG(FEATURE_AVOUTPUT_AVMIXER,LOG_ERROR,"AVMIXER_GET_CAPS_EX ioctl failed, rv = %d,  :Error message :%s (error no = %d)", rv,strerror(errno),errno);
             HdiStatus = NOT_OK;
    		 break;
          }
          else
          {
            AVOUTPUT_DBG(FEATURE_AVOUTPUT_AVMIXER,LOG_DEBUG_MSG,"AV Mixer Capabilities....................");
            AVOUTPUT_DBG(FEATURE_AVOUTPUT_AVMIXER,LOG_DEBUG_MSG,"AV Mixer: Features = 0x%x",((AVMixerCapsV1 *)pAVMixer->capsEx.capability)->features);
            AVOUTPUT_DBG(FEATURE_AVOUTPUT_AVMIXER,LOG_DEBUG_MSG,"AV Mixer: audioOutputId = %d",((AVMixerCapsV1 *)pAVMixer->capsEx.capability)->audioOutputId);
            AVOUTPUT_DBG(FEATURE_AVOUTPUT_AVMIXER,LOG_DEBUG_MSG,"AV Mixer: numRoutes = %d",((AVMixerCapsV1 *)pAVMixer->capsEx.capability)->numRoutes);
          }
	  }
      else
      {
		  AVOUTPUT_DBG(FEATURE_AVOUTPUT_AVMIXER,LOG_ERROR,"AV Mixer does not support V1 Capabilities");
		  HdiStatus=NOT_OK;
	  }	  
   }while (0);
   AVOUTPUT_DBG(FEATURE_AVOUTPUT_AVMIXER,LOG_FUNCTION_EXIT," Returned value HdiStatus=%u",HdiStatus);
   return HdiStatus;
}

/******************************************************************************
 * Function:      SHIM_AVMIXER_proc_read_handler
 * Inputs:         buffer into which the AV Mixer device details have to be copied
 * Ouputs:        None
 * Returns:       None
 * Description:  This is the registered handler with the proc interface provided in SHIM for AV Mixer device. 
 *                    This would be invoked when the user is interested in the state of the AV Mixer device.
 ******************************************************************************/
void SHIM_AVMIXER_proc_read_handler(char *buf,unsigned int buffer_size, char *arglist)
{
    int buf_len=0;
    
     
    buf_len += sprintf(buf+buf_len,"DENC Device Name: %s \r\n",g_SHIM_avmixer.name);
    buf_len += sprintf(buf+buf_len,"\t State: %d \r\n",g_SHIM_avmixer.av_mixer_state);
   
              
    /* Revisit for Capabilities, Configuration and other */
       
	return;
}
#endif /* SHIM_AVMIXER_SUPPORT */
