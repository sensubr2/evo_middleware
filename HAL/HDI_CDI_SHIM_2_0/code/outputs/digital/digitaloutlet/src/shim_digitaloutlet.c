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
 *  File Name           :  shim_digitaloutlet.c
 *  Author              :  
 *  Originated          :  
 *
 *  Description         :  Implementation of video digital outlets for Video Output Module
 *
 ******************************************************************************
 *
 *  Modification History  (Ref. CVS for Modification History)
 *  -------------------------------------------------------
 *
 *  $Revision:   1.1  $$Author:   sitaramm  $$Date:   Nov 17 2008 11:00:00  $
 ******************************************************************************/
/* CQ=>ULive00870451-Enhance the SHIM2 debugs for more loglevels and support for induvidually enabling more log levels v1.81  */
/*
	CQ=>ULive00571323 - Dual SPDIF implementation will not work if spdifID = 1 is returned from ioctl_HDMI_GET_CONNECTION_IDS v1.89 
*/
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
#include <digitaloutput.h>
#include "ucos.h"
#include "type.h"
#include "hditype.h"
#include "hdivideo.h"
#include "hdicore.h"
#include "hdievent.h"
#include "swconfig.h"
#include "drvinit.h"
#include "drvvideoout.h"
#include "digitaloutlet.h"
#include "shim_debug.h"
#include "shim_digitaloutlet.h"
#include "shim_output.h"
#include "shim_spdif.h"

extern SHIM_SPDIF_FORMATTER  gSPDIFDevice[];

#define SHIM_ASCII_ZERO  '0'

#ifdef SHIM_DIGITAL_OUTLET_SUPPORT
/******************************************************************************
 * Function    :  SHIM_DIGITAL_OUTLET_Open
 * Description :  This routine will open the specified Digital outlet device and get the capabilities of it.
 * Inputs      :  devName -> Digital outlet device name
 *                pFd     -> pointer to hold the opened file descriptor
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/

HDI_STATUS SHIM_DIGITAL_OUTLET_Open( char *devName,
      int *pFd
      )
{
   HDI_STATUS HdiStatus = OK;
   int rv;
   DeviceName devicename;
   char sourceDev[NDS_MAX_DEV_LENGTH];
   int spdiff_index=0;

   VIDEOOUT_DBG(FEATURE_VIDEOOUT_DIGITAL_OUTLET,LOG_FUNCTION_ENTRY,"Open Digital Outlet %s", devName);

   devicename.name = sourceDev;
   devicename.length = NDS_MAX_DEV_LENGTH;

   if(*pFd == -1)
   {
      if((*pFd =VIDEOOUT_DIGITAL_OUTLET_OPEN(devName, O_RDWR)) == -1)
      {
         VIDEOOUT_DBG(FEATURE_VIDEOOUT_DIGITAL_OUTLET,LOG_ERROR,"Can't open %s Device,  :Error message :%s (error no = %d)", devName,strerror(errno),errno);
         HdiStatus = NOT_OK;
      }
      else
      {
         rv =VIDEOOUT_DIGITAL_OUTLET_IOCTL (*pFd, DIGITAL_OUTLET_GET_CAPS, &devicename);
         if(rv < 0)
         {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_DIGITAL_OUTLET,LOG_ERROR,"DIGITAL_OUTLET_GET_CAPS ioctl failed, rv = %d,  :Error message :%s (error no = %d)", rv,strerror(errno),errno);
            HdiStatus = NOT_OK;
         }
         else
         {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_DIGITAL_OUTLET,LOG_DEBUG_MSG,"Digital outlet %s is connected to devicename.name = %s, devicename.length = %u",
                  devName,devicename.name, devicename.length);
            if (strstr(devicename.name,SPDIF_DEVICE) == NULL)
            {
                VIDEOOUT_DBG(FEATURE_VIDEOOUT_DIGITAL_OUTLET,SHIM_LOG_DEBUG_HIGH,"the device (%s) returned by ioctl DIGITAL_OUTLET_GET_CAPS is not SPDIFF ",devicename.name);
            }
            else
            {
                spdiff_index =  devicename.name[strlen(SPDIF_DEVICE)] - SHIM_ASCII_ZERO;
                if (spdiff_index < SHIM_CONFIG_NUM_SPDIF_DEVICES)
                {
                    gSPDIFDevice[spdiff_index].consumer |= SHIM_SPDIFF_IEC958_ATTACHMENT;
                    VIDEOOUT_DBG(FEATURE_VIDEOOUT_DIGITAL_OUTLET,SHIM_LOG_DEBUG_LOW,"Using spdiff_index : %d for SPDIF Cinches",spdiff_index);
                }
                else
                {
                    VIDEOOUT_DBG(FEATURE_VIDEOOUT_DIGITAL_OUTLET,SHIM_LOG_FATAL,"Invalid spdiff index returned by ioctl DIGITAL_OUTLET_GET_CAPS, spdif index : %d ",spdiff_index);
                }
            }
         }
      }
   }
   VIDEOOUT_DBG(FEATURE_VIDEOOUT_DIGITAL_OUTLET,LOG_FUNCTION_EXIT," Returned value HdiStatus=%u",HdiStatus);
   return HdiStatus;
}

/******************************************************************************
 * Function    :  SHIM_DIGITAL_OUTLET_Close
 * Description :  This routine will close the specified Digital outlet device
 * Inputs      :  pFd   -> pointer to the file descriptor of the Digital outlet which is to be closed
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/

HDI_STATUS SHIM_DIGITAL_OUTLET_Close(int *pFd)
{
   HDI_STATUS HdiStatus = OK;
   int rv;
   VIDEOOUT_DBG(FEATURE_VIDEOOUT_DIGITAL_OUTLET,LOG_FUNCTION_ENTRY,"");
   if(*pFd != -1)
   {
      rv = VIDEOOUT_DIGITAL_OUTLET_CLOSE(*pFd);
      if(rv == -1)
      {
         VIDEOOUT_DBG(FEATURE_VIDEOOUT_DIGITAL_OUTLET,LOG_ERROR,"Failed close Digital Outlet, :Error message :%s (error no = %d)",strerror(errno),errno);
         HdiStatus = NOT_OK;
      }
      else
      {
         *pFd = -1;
      }
   }
   else
   {
      VIDEOOUT_DBG(FEATURE_VIDEOOUT_DIGITAL_OUTLET,LOG_ERROR," Digital Outlet is already closed");
   }

   VIDEOOUT_DBG(FEATURE_VIDEOOUT_DIGITAL_OUTLET,LOG_FUNCTION_EXIT," Returned value HdiStatus=%u",HdiStatus);
   return HdiStatus;
}

#endif /* SHIM_DIGITAL_OUTLET_SUPPORT*/


