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
 *  File Name           :  shim_avoutlet.c
 *  Author              :  
 *  Originated          :  17/11/2008
 *
 *  Description         :  Implementation of A/V display outlets for Video Output Module
 *
 ******************************************************************************
 *
 *  Modification History  (Ref. CVS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.0 $Author:   sitaramm  $Date:   Nov 17 2008 11:00:00  $
 ******************************************************************************/
/*CQ=>ULive00621527--SHIM 2.0:: Feature diversity changes to be implemented in main stream*/
/*CQ=>ULive00870451-Enhance the SHIM2 debugs for more loglevels and support for induvidually enabling more log levels v1.81 */
/*CQ=>ULive001257275 - Xdebug support for SHIM subcomponents v2.63 */
/*CQ=>ULive01302682	-	Added a debug statement in AV_OUTLET_OPEN CI_246_1*/
/*CQ=>ULive01302682 - SD ports need to retain the states in standby in/out scenarios v3.31_CI_263*/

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
#include <avoutlet.h>
#include "ucos.h"
#include "type.h"
#include "hditype.h"
#include "hdivideo.h"
#include "hdicore.h"
#include "hdievent.h"
#include "swconfig.h"
#include "drvinit.h"
#include "drvvideoout.h"
#include "shim_debug.h"
#include "shim_avoutlet.h"

#ifdef SHIM_ENABLE_XDEBUG_SUPPORT
#include "xdebug_ng.h" 
#endif


#ifdef SHIM_ENABLE_XDEBUG_SUPPORT
XDEBUG_DEFINE_VAR(AVOUTPUT_SHIM)
XDEBUG_DEFINE_FILE("shim_avoutlets.c", AVOUTPUT_SHIM)
static const char *shim_ver = "AVOUTPUT_SHIM 2.0";
SHIM_XDebugLog(avoutput,AVOUTPUT_SHIM)
#endif

SHIM_CINCH_t g_SHIM_Cinch[MAX_CINCH];

static HDI_STATUS SHIM_Cinch_Init(char *DevName, SHIM_CINCH_TYPE eCinchType);
static HDI_STATUS SHIM_Cinch_Close(SHIM_CINCH_TYPE eCinchType);
static HDI_STATUS SHIM_Cinch_Open(SHIM_CINCH_TYPE eCinchType);

#ifdef SHIM_AV_OUTLET_SUPPORT
/******************************************************************************
 * Function    :  SHIM_Cinch_Init
 * Description :  This routine will initialize the CVBS cinch device data structure
 * Inputs      :  Devname   -> Name of the Cinch device
 eCinchType -> Cinch type identifier
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
static HDI_STATUS SHIM_Cinch_Init(char *DevName, SHIM_CINCH_TYPE eCinchType)
{
   HDI_STATUS HdiStatus=OK;

   AVOUTPUT_DBG(FEATURE_AVOUTPUT_AVOUTLET,LOG_FUNCTION_ENTRY,"Cinch name :%s and Cinch type :%d",DevName,eCinchType);
   do
   {
      if(!IS_VALID_CINCH(eCinchType))
      {
         AVOUTPUT_DBG(FEATURE_AVOUTPUT_AVOUTLET,LOG_ERROR,"Invalid Cinch");
         HdiStatus = NOT_OK;
         break;
      }

      g_SHIM_Cinch[eCinchType].fd = -1;
      sprintf(g_SHIM_Cinch[eCinchType].name, "%s", DevName);
      g_SHIM_Cinch[eCinchType].cinch_type= eCinchType ;
      g_SHIM_Cinch[eCinchType].cinch_state=AV_OUTLET_CLOSED;

   }while(FALSE);

   AVOUTPUT_DBG(FEATURE_AVOUTPUT_AVOUTLET,LOG_FUNCTION_EXIT," Returned value HdiStatus=%u",HdiStatus);
   return HdiStatus;
}

/******************************************************************************
 * Function    :  SHIM_Cinch_Open
 * Description :  This routine used to open specified Cinch device  
 * Inputs      :  eCinchType -> Cinch type identifier
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
static HDI_STATUS SHIM_Cinch_Open(SHIM_CINCH_TYPE eCinchType)
{
   HDI_STATUS HdiStatus=OK;
   AVOUTPUT_DBG(FEATURE_AVOUTPUT_AVOUTLET,LOG_FUNCTION_ENTRY,"Cinch type :%d",eCinchType);

   do
   {
      if(!IS_VALID_CINCH(eCinchType))
      {
         AVOUTPUT_DBG(FEATURE_AVOUTPUT_AVOUTLET,LOG_ERROR,"Invalid Cinch");
         HdiStatus = NOT_OK;
         break;
      }
      HdiStatus = SHIM_AVOUTLET_Open(g_SHIM_Cinch[eCinchType].name, &g_SHIM_Cinch[eCinchType].fd);

      if(HdiStatus == OK)
      {
         g_SHIM_Cinch[eCinchType].cinch_state=AV_OUTLET_OPENED;
      }
      else
      {
         AVOUTPUT_DBG(FEATURE_AVOUTPUT_AVOUTLET,LOG_ERROR,"Failed to open Cinch %u", HdiStatus);
      }

   }while(FALSE);

   AVOUTPUT_DBG(FEATURE_AVOUTPUT_AVOUTLET,LOG_FUNCTION_EXIT," Returned value HdiStatus=%u",HdiStatus);
   return HdiStatus;
}

/******************************************************************************
 * Function    :  SHIM_Cinch_Close
 * Description :  This routine used to Close specified Cinch device  
 * Inputs      :  eCinchType -> Cinch type identifier
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
static HDI_STATUS SHIM_Cinch_Close(SHIM_CINCH_TYPE eCinchType)
{
   HDI_STATUS HdiStatus=OK;

   do
   {
      if(!IS_VALID_CINCH(eCinchType))
      {
         AVOUTPUT_DBG(FEATURE_AVOUTPUT_AVOUTLET,LOG_ERROR,"Invalid Cinch");
         HdiStatus = NOT_OK;
         break;
      }
      HdiStatus = SHIM_AVOUTLET_Close(&g_SHIM_Cinch[eCinchType].fd);
      if(HdiStatus == OK)
      {
         g_SHIM_Cinch[eCinchType].cinch_state=AV_OUTLET_CLOSED;
      }
      else
      {
         AVOUTPUT_DBG(FEATURE_AVOUTPUT_AVOUTLET,LOG_ERROR,"Failed to close Cinch %u", HdiStatus);
      }
   }while(FALSE);

   AVOUTPUT_DBG(FEATURE_AVOUTPUT_AVOUTLET,LOG_FUNCTION_EXIT," Returned value HdiStatus=%u",HdiStatus);
   return HdiStatus;
}

#ifdef SHIM_CONFIG_CVBS_CINCH_SUPPORT
/******************************************************************************
 * Function    :  SHIM_CVBS_Cinch_Init
 * Description :  This routine will initialize the CVBS cinch device data structure
 * Inputs      :  None 
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/

HDI_STATUS SHIM_CVBS_Cinch_Init(void)
{
   HDI_STATUS HdiStatus=OK;

   AVOUTPUT_DBG(FEATURE_AVOUTPUT_AVOUTLET,LOG_FUNCTION_ENTRY,"");

   HdiStatus =SHIM_Cinch_Init(CVBSCINCH_DEVICE,CVBS_CINCH);


   AVOUTPUT_DBG(FEATURE_AVOUTPUT_AVOUTLET,LOG_FUNCTION_EXIT," Returned value HdiStatus=%u",HdiStatus);
   return HdiStatus;
}

/******************************************************************************
 * Function    :  SHIM_CVBS_Cinch_Open
 * Description :  This routine will used to open the CVBS cinch device 
 * Inputs      :  None 
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/

HDI_STATUS SHIM_CVBS_Cinch_Open(void)
{
   HDI_STATUS HdiStatus=OK;

   AVOUTPUT_DBG(FEATURE_AVOUTPUT_AVOUTLET,LOG_FUNCTION_ENTRY,"");

   HdiStatus =SHIM_Cinch_Open(CVBS_CINCH);

   AVOUTPUT_DBG(FEATURE_AVOUTPUT_AVOUTLET,LOG_FUNCTION_EXIT," Returned value HdiStatus=%u",HdiStatus);
   return HdiStatus;
}

/******************************************************************************
 * Function    :  SHIM_CVBS_Cinch_Close
 * Description :  This routine will used to close the CVBS cinch device 
 * Inputs      :  None 
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/

HDI_STATUS SHIM_CVBS_Cinch_Close(void)
{
   HDI_STATUS HdiStatus=OK;

   AVOUTPUT_DBG(FEATURE_AVOUTPUT_AVOUTLET,LOG_FUNCTION_ENTRY,"");

   HdiStatus =SHIM_Cinch_Close(CVBS_CINCH);

   AVOUTPUT_DBG(FEATURE_AVOUTPUT_AVOUTLET,LOG_FUNCTION_EXIT," Returned value HdiStatus=%u",HdiStatus);
   return HdiStatus;
}

#endif

#ifdef SHIM_CONFIG_YUV_CINCH_SUPPORT
/******************************************************************************
 * Function    :  SHIM_YUV_Cinch_Init
 * Description :  This routine will initialize the YUV cinch device data structure
 * Inputs      :  None 
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/

HDI_STATUS SHIM_YUV_Cinch_Init(void)
{
   HDI_STATUS HdiStatus=OK;

   AVOUTPUT_DBG(FEATURE_AVOUTPUT_AVOUTLET,LOG_FUNCTION_ENTRY,"");

   HdiStatus =SHIM_Cinch_Init(YUVCINCH_DEVICE,YUV_CINCH);

   AVOUTPUT_DBG(FEATURE_AVOUTPUT_AVOUTLET,LOG_FUNCTION_EXIT," Returned value HdiStatus=%u",HdiStatus);
   return HdiStatus;
}
/******************************************************************************
 * Function    :  SHIM_YUV_Cinch_Open
 * Description :  This routine will used to open the YUV cinch device 
 * Inputs      :  None 
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/

HDI_STATUS SHIM_YUV_Cinch_Open(void)
{
   HDI_STATUS HdiStatus=OK;

   AVOUTPUT_DBG(FEATURE_AVOUTPUT_AVOUTLET,LOG_FUNCTION_ENTRY,"");

   HdiStatus =SHIM_Cinch_Open(YUV_CINCH);

   AVOUTPUT_DBG(FEATURE_AVOUTPUT_AVOUTLET,LOG_FUNCTION_EXIT," Returned value HdiStatus=%u",HdiStatus);
   return HdiStatus;
}

/******************************************************************************
 * Function    :  SHIM_YUV_Cinch_Close
 * Description :  This routine will used to close the YUV cinch device 
 * Inputs      :  None 
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/

HDI_STATUS SHIM_YUV_Cinch_Close(void)
{
   HDI_STATUS HdiStatus=OK;

   AVOUTPUT_DBG(FEATURE_AVOUTPUT_AVOUTLET,LOG_FUNCTION_ENTRY,"");

   HdiStatus =SHIM_Cinch_Close(YUV_CINCH);

   AVOUTPUT_DBG(FEATURE_AVOUTPUT_AVOUTLET,LOG_FUNCTION_EXIT," Returned value HdiStatus=%u",HdiStatus);
   return HdiStatus;
}
#endif

#ifdef SHIM_CONFIG_S_VIDEO_CINCH_SUPPORT
/******************************************************************************
 * Function    :  SHIM_SVIDEO_Cinch_Init
 * Description :  This routine will initialize the S-Video cinch device data structure
 * Inputs      :  None 
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/

HDI_STATUS SHIM_SVIDEO_Cinch_Init(void)
{
   HDI_STATUS HdiStatus=OK;

   AVOUTPUT_DBG(FEATURE_AVOUTPUT_AVOUTLET,LOG_FUNCTION_ENTRY,"");

   HdiStatus =SHIM_Cinch_Init(SVIDEO_DEVICE,SVIDEO_CINCH);

   AVOUTPUT_DBG(FEATURE_AVOUTPUT_AVOUTLET,LOG_FUNCTION_EXIT," Returned value HdiStatus=%u",HdiStatus);
   return HdiStatus;
}

/******************************************************************************
 * Function    :  SHIM_SVIDEO_Cinch_Open
 * Description :  This routine will used to open the SVIDEO cinch device 
 * Inputs      :  None 
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/

HDI_STATUS SHIM_SVIDEO_Cinch_Open(void)
{
   HDI_STATUS HdiStatus=OK;

   AVOUTPUT_DBG(FEATURE_AVOUTPUT_AVOUTLET,LOG_FUNCTION_ENTRY,"");

   HdiStatus =SHIM_Cinch_Open(SVIDEO_CINCH);

   AVOUTPUT_DBG(FEATURE_AVOUTPUT_AVOUTLET,LOG_FUNCTION_EXIT," Returned value HdiStatus=%u",HdiStatus);
   return HdiStatus;
}

/******************************************************************************
 * Function    :  SHIM_SVIDEO_Cinch_Close
 * Description :  This routine will used to close the SVIDEO cinch device 
 * Inputs      :  None 
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/

HDI_STATUS SHIM_SVIDEO_Cinch_Close(void)
{
   HDI_STATUS HdiStatus=OK;

   AVOUTPUT_DBG(FEATURE_AVOUTPUT_AVOUTLET,LOG_FUNCTION_ENTRY,"");

   HdiStatus =SHIM_Cinch_Close(SVIDEO_CINCH);

   AVOUTPUT_DBG(FEATURE_AVOUTPUT_AVOUTLET,LOG_FUNCTION_EXIT," Returned value HdiStatus=%u",HdiStatus);
   return HdiStatus;
}
#endif


#ifdef STEREO_AUDIO_CINCH_SUPPORTED
/******************************************************************************
 * Function    :  SHIM_STEREO_Cinch_Init
 * Description :  This routine will initialize the Stereo cinch device data structure
 * Inputs      :  None 
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/

HDI_STATUS SHIM_STEREO_Cinch_Init(void)
{
   HDI_STATUS HdiStatus=OK;

   AVOUTPUT_DBG(FEATURE_AVOUTPUT_AVOUTLET,LOG_FUNCTION_ENTRY,"");

   HdiStatus =SHIM_Cinch_Init(STEREOCINCH_DEVICE,STEREO_CINCH);

   AVOUTPUT_DBG(FEATURE_AVOUTPUT_AVOUTLET,LOG_FUNCTION_EXIT," Returned value HdiStatus=%u",HdiStatus);
   return HdiStatus;
}

/******************************************************************************
 * Function    :  SHIM_STEREO_Cinch_Open
 * Description :  This routine will used to open the Stereo cinch device 
 * Inputs      :  None 
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/

HDI_STATUS SHIM_STEREO_Cinch_Open(void)
{
   HDI_STATUS HdiStatus=OK;

   AVOUTPUT_DBG(FEATURE_AVOUTPUT_AVOUTLET,LOG_FUNCTION_ENTRY,"");

   HdiStatus =SHIM_Cinch_Open(STEREO_CINCH);

   AVOUTPUT_DBG(FEATURE_AVOUTPUT_AVOUTLET,LOG_FUNCTION_EXIT," Returned value HdiStatus=%u",HdiStatus);
   return HdiStatus;
}

/******************************************************************************
 * Function    :  SHIM_STEREO_Cinch_Close
 * Description :  This routine will used to close the Stereo cinch device 
 * Inputs      :  None 
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/

HDI_STATUS SHIM_STEREO_Cinch_Close(void)
{
   HDI_STATUS HdiStatus=OK;

   AVOUTPUT_DBG(FEATURE_AVOUTPUT_AVOUTLET,LOG_FUNCTION_ENTRY,"");

   HdiStatus =SHIM_Cinch_Close(STEREO_CINCH);

   AVOUTPUT_DBG(FEATURE_AVOUTPUT_AVOUTLET,LOG_FUNCTION_EXIT," Returned value HdiStatus=%u",HdiStatus);
   return HdiStatus;
}
#endif
/******************************************************************************
 * Function    :  VoOpenAVOutlet
 * Description :  This routine will open the specified AV outlet device and get the capabilities of it.
 * Inputs      :  devName -> AV outlet device name
 *                pFd     -> pointer to hold the opened file descriptor
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/

HDI_STATUS SHIM_AVOUTLET_Open( char *devName,
      int *pFd
      )
{
   HDI_STATUS HdiStatus = OK;
   int rv;
   DeviceName devicename;
   char sourceDev[NDS_MAX_DEV_LENGTH];
   
   AVOUTPUT_DBG(FEATURE_AVOUTPUT_AVOUTLET,LOG_FUNCTION_ENTRY,"Open AVOutlet %s", devName);

   do
   {
      devicename.name = sourceDev;
      devicename.length = NDS_MAX_DEV_LENGTH;

      if(*pFd == -1)
      {
         if((*pFd =AVOUTPUT_AVOUTLET_OPEN(devName, O_RDWR)) == -1)
         {
            AVOUTPUT_DBG(FEATURE_AVOUTPUT_AVOUTLET,LOG_ERROR,"Can't open %s Device,  :Error message :%s (error no = %d)", devName,strerror(errno),errno);
            HdiStatus = NOT_OK;
            break;
         }

         rv =AVOUTPUT_AVOUTLET_IOCTL(*pFd, AVOUTLET_GET_CAPS, &devicename);
         if(rv < 0)
         {
            AVOUTPUT_DBG(FEATURE_AVOUTPUT_AVOUTLET,LOG_ERROR,"AVOUTLET_GET_CAPS ioctl failed, rv = %d,  :Error message :%s (error no = %d)", rv,strerror(errno),errno);
            HdiStatus = NOT_OK;
         }
         else
         {
            AVOUTPUT_DBG(FEATURE_AVOUTPUT_AVOUTLET,LOG_DEBUG_MSG,"AVOUTLET_GET_CAPS, devicename.name = %s, devicename.length = %u",
                  devicename.name, devicename.length);
         }
      }
   
      else
      {
         AVOUTPUT_DBG(FEATURE_AVOUTPUT_AVOUTLET,LOG_DEBUG_MSG,"Device opened already");
      }
   }while(FALSE);

   AVOUTPUT_DBG(FEATURE_AVOUTPUT_AVOUTLET,LOG_FUNCTION_EXIT," Returned value HdiStatus=%u",HdiStatus);
   return HdiStatus;
}

/******************************************************************************
 * Function    :  SHIM_AVOUTLET_Close
 * Description :  This routine will close the specified AV outlet device
 * Inputs      :  pFd   -> pointer to the file descriptor of the AV outlet which is to be closed
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/

HDI_STATUS SHIM_AVOUTLET_Close(int *pFd)
{
   HDI_STATUS HdiStatus = OK;
   int rv;

   AVOUTPUT_DBG(FEATURE_AVOUTPUT_AVOUTLET,LOG_FUNCTION_ENTRY,"");

   if(*pFd != -1)
   {
      rv = AVOUTPUT_AVOUTLET_CLOSE(*pFd);
      if(rv == -1)
      {
         AVOUTPUT_DBG(FEATURE_AVOUTPUT_AVOUTLET,LOG_ERROR," Falied to close AVOutlet :Error message :%s (error no = %d)",strerror(errno),errno);
         HdiStatus = NOT_OK;
      }
      else
      {
         *pFd = -1;
         AVOUTPUT_DBG(FEATURE_AVOUTPUT_AVOUTLET,LOG_DEBUG_MSG,"*******CLOSED AVOUTLET*********");
      
      }
   }
   else
   {
      AVOUTPUT_DBG(FEATURE_AVOUTPUT_AVOUTLET,LOG_ERROR," AV Outlet is already closed");
   }

   AVOUTPUT_DBG(FEATURE_AVOUTPUT_AVOUTLET,LOG_FUNCTION_EXIT," Returned value HdiStatus=%u",HdiStatus);
   return HdiStatus;
}

#endif /* SHIM_AV_OUTLET_SUPPORT */

