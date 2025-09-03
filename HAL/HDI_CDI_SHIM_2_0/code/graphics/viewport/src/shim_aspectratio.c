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
 *  File Name           :  shim_aspectratio.c
 *  Author              :  
 *  Originated          :  17/08/2005
 *
 *  Description         :  Implementation of Aspect ratio component for Video Output Module
 *
 ******************************************************************************
 *
 *  Modification History  (Ref. CVS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.2  $$Author:   vinayv  $$Date:   Oct 11 2006 15:21:58  $
 *
 *   $Revision:   1.3  $$Author:   sitaramm  $$Date:   Nov 17 2008 11:00:00  $
 *
 ******************************************************************************/
/*
CQ=>ULive00621482 - Aspect Ratio Refactoring in Evolution - v1.45 
CQ=>ULive00857488-Compilation warnings are observed in SHIM v1.72 
CQ=>ULive00874053: Video of the Current tuned service is not properly scaled (Only half Video is seen) in the PIG window of the Menu.-v1.80
CQ=>ULive00884629-Segregation of interface entry/exit logs from internal entry exit logs v1.87
CQ=>ULive01148252 - SHIM2.0 changes to support boxes with only HD ports and NO analog ports - v2.53 
CQ=> ULive01269175 - Unable to see output on CVBS & flicker during channel change due to change of viewport configuration in Issue 18 drivers v2.86
CQ=>ULive01267629 - Implement the PIP feature in SHIM CI_284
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
#include <viewport.h>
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
#include "shim_decoder.h"
#include "shim_viewport.h"
#include "shim_blender.h"
#include "shim_aspectratio.h"

extern SHIM_BLENDER_t g_SHIM_blenders[];
extern SHIM_VIEWPORT_t g_SHIM_viewports[];
extern SHIM_DECODER_CONTEXT gSHIMDecoderContext[];

extern USHORT g_SHIM_reservedPorts;

#ifndef ASPECT_RATIO_REFACTORING				
void SHIMHandleSDAspectRatio(DEVICE_NO decoder);
HDI_STATUS SHIM_AspectRatioSetup(void);
#endif /* ASPECT_RATIO_REFACTORING */

#ifdef SHIM_ASPECT_RATIO_SUPPORT

/**************************************/
/* HDI Functions */
/**************************************/
/******************************************************************************
 * Function    :  HDISetTVAspectRatioXt
 * Description :  This allows the core to inform the driver of the aspect ratio of
 *                the TV display being used with the STB and set it to the specified decoder.
 * Inputs      :  decoder    -> decoder identifier
 *         TV_display -> Aspect ratio of TV display being used by the STB
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/

HDI_STATUS HDISetTVAspectRatioXt( DEVICE_NO decoder,TV_ASPECT_RATIOS TV_display)
{
#ifdef ASPECT_RATIO_REFACTORING
	   VIDEOOUT_DBG(FEATURE_VIDEOOUT_ASPECTRATIO,SHIM_LOG_WARNING,"Status: FEATURE_NOT_SUPPORTED");
	   return FEATURE_NOT_SUPPORTED;
#else 
   uint8_t  viewport;
   UBYTE err=OS_NO_ERR;
   HDI_STATUS HdiStatus=OK;

   /*These are only SD related calls -REVISIT MSRAM*/
   VIDEOOUT_DBG(FEATURE_VIDEOOUT_ASPECTRATIO,SHIM_LOG_INTERFACE_ENTRY,"logical-decoder[%d]", decoder);

   if (!IS_VALID_LOGICAL_DECODER(decoder))
   {
   	VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"Invalid logical decoder id passed %d",
															(int)decoder);
   	return PARAMETER_ERROR;
   }

    decoder	= gSHIMDecoderContext[decoder].decoderContext.VideoDecoderNr; 
    
   do
   {
      switch(TV_display)
      {
         case TV_4_3:
            break;
            /*Parameter error for the following aspect ratio for sd output*/
         case TV_16_9:
         case TV_ALL_RATIOS:
            break;
         default:
            HdiStatus = PARAMETER_ERROR;
            break;
      }
      
      if(HdiStatus ==OK)
      {
         HdiStatus = SHIM_DENC_GetViewportID(decoder, SD, &viewport);
         
         if(HdiStatus !=OK)
         {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_ASPECTRATIO,SHIM_LOG_ERROR,"Failed to get Viewport Id ");
            break;
         }
         
         VIDEOOUT_DBG(FEATURE_VIDEOOUT_ASPECTRATIO,SHIM_LOG_DEBUG_HIGH," viewport Id:%u",viewport);
         
         OSSemPend(g_SHIM_viewports[viewport].viewport_sem,OS_NO_TIMEOUT,&err);

         if(err!=OS_NO_ERR)
         {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_ASPECTRATIO,SHIM_LOG_ERROR,"Failed to acquire semaphore for viewport %d",viewport);
            HdiStatus=NOT_OK;
            break;
         }
         
         if(TV_display == TV_4_3)
         {
            g_SHIM_viewports[viewport].TV_aspectRatio = AR4_3;
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_ASPECTRATIO,SHIM_LOG_DEBUG_HIGH,"Setting AspectRatio AR4_3");
         }
         else
         {
            g_SHIM_viewports[viewport].TV_aspectRatio = AR16_9;
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_ASPECTRATIO,SHIM_LOG_DEBUG_HIGH,"Setting AspectRatio AR16_9");
         }

         HdiStatus = SHIM_VIEWPORT_SetWindows(decoder, viewport);
         OSSemPost(g_SHIM_viewports[viewport].viewport_sem);
      }
   }while(FALSE);

   VIDEOOUT_DBG(FEATURE_VIDEOOUT_ASPECTRATIO,SHIM_LOG_INTERFACE_EXIT," Returned value HdiStatus=%u",HdiStatus);
   return HdiStatus;
#endif /* ASPECT_RATIO_REFACTORING */
}

/******************************************************************************
 * Function    :  HDIEnablePillarBoxModeXt
 * Description :  This allows the core to specify whether a 4:3 image should be displayed
 *                on a 16:9 aspect ratio TV in Pillarbox format
 * Inputs      :  decoder        -> decoder identifier
 *                pillarbox_mode -> on/off
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/

HDI_STATUS HDIEnablePillarBoxModeXt ( DEVICE_NO decoder,
      BOOLEAN pillarbox_mode
      )
{
#ifdef ASPECT_RATIO_REFACTORING
   VIDEOOUT_DBG(FEATURE_VIDEOOUT_ASPECTRATIO,SHIM_LOG_WARNING,"Status: FEATURE_NOT_SUPPORTED");
   return FEATURE_NOT_SUPPORTED;
#else
   uint8_t viewport;
   UBYTE err;
   HDI_STATUS HdiStatus=OK;

   VIDEOOUT_DBG(FEATURE_VIDEOOUT_ASPECTRATIO,SHIM_LOG_INTERFACE_ENTRY,"For pillarbox_mode[%d] logical-decoder[%d]", pillarbox_mode, decoder );

   if (!IS_VALID_LOGICAL_DECODER(decoder))
   {
   	VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"Invalid logical decoder id passed %d",
															(int)decoder);
   	return PARAMETER_ERROR;
   }

   decoder	= gSHIMDecoderContext[decoder].decoderContext.VideoDecoderNr; 

   do
   {
      /* do parameter checking here */
      if(!IS_BOOL(pillarbox_mode))
      {
         HdiStatus = PARAMETER_ERROR;
      }
      HdiStatus = SHIM_DENC_GetViewportID(decoder, SD, &viewport);
      if(HdiStatus !=OK)
      {
         VIDEOOUT_DBG(FEATURE_VIDEOOUT_ASPECTRATIO,SHIM_LOG_ERROR,"Failed to get Viewport Id ");
         break;
      }
      VIDEOOUT_DBG(FEATURE_VIDEOOUT_ASPECTRATIO,SHIM_LOG_DEBUG_HIGH," viewport Id:%u ",viewport);
      OSSemPend(g_SHIM_viewports[viewport].viewport_sem,OS_NO_TIMEOUT,&err);
      if(err!=OS_NO_ERR)
      {
         VIDEOOUT_DBG(FEATURE_VIDEOOUT_ASPECTRATIO,SHIM_LOG_ERROR,"Failed to acquire semaphore for viewport %d",viewport);
         HdiStatus=NOT_OK;
         break;
      }

      /* Clearing the flags Before setting the Pillarbox display Format Flag */
      g_SHIM_viewports[viewport].usDisplay_Format_Flags =0;
      if(pillarbox_mode)
      {
         VIDEOOUT_DBG(FEATURE_VIDEOOUT_ASPECTRATIO,SHIM_LOG_DEBUG_HIGH,"Pillarbox Format is enabled");
         g_SHIM_viewports[viewport].usDisplay_Format_Flags |= VIEWPORT_PILLARBOX_ENABLED ;
      }
      else
      {
         VIDEOOUT_DBG(FEATURE_VIDEOOUT_ASPECTRATIO,SHIM_LOG_DEBUG_HIGH,"Pillarbox Format is disabled");
      }

      HdiStatus = SHIM_VIEWPORT_SetWindows(decoder, viewport);
      OSSemPost(g_SHIM_viewports[viewport].viewport_sem);

   }while(FALSE);
   VIDEOOUT_DBG(FEATURE_VIDEOOUT_ASPECTRATIO,SHIM_LOG_INTERFACE_EXIT," Returned value HdiStatus=%u",HdiStatus);
   return HdiStatus;
#endif /* ASPECT_RATIO_REFACTORING */
}

/******************************************************************************
 * Function    :  HDIEnableLetterboxModeXt
 * Description :  This allows the core to specify whether a 16:9 image should be displayed
 *                on a 4:3 aspect ratio TV in letterbox format or panned.
 * Inputs      :  decoder        -> decoder identifier
 *         letterbox_mode -> Specifies either letterbox or panning display format
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/

HDI_STATUS HDIEnableLetterboxModeXt( DEVICE_NO decoder, 
      BOOLEAN letterbox_mode
      )
{
#ifdef ASPECT_RATIO_REFACTORING
		   VIDEOOUT_DBG(FEATURE_VIDEOOUT_ASPECTRATIO,SHIM_LOG_WARNING,"Status: FEATURE_NOT_SUPPORTED");
		   return FEATURE_NOT_SUPPORTED;
#else
   uint8_t viewport;
   UBYTE err;
   HDI_STATUS HdiStatus=OK;

   VIDEOOUT_DBG(FEATURE_VIDEOOUT_ASPECTRATIO,SHIM_LOG_INTERFACE_ENTRY,"For logical-decoder[%d] and letterbox mode[%d]",decoder,letterbox_mode);

   if (!IS_VALID_LOGICAL_DECODER(decoder))
   {
   	VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"Invalid logical decoder id passed %d",
															(int)decoder);
   	return PARAMETER_ERROR;
   }

   decoder	= gSHIMDecoderContext[decoder].decoderContext.VideoDecoderNr;    
    
   do
   {
      /* do parameter checking here */
      if(!IS_BOOL(letterbox_mode))
      {
         HdiStatus = PARAMETER_ERROR;
         break;
      }
      
      HdiStatus = SHIM_DENC_GetViewportID(decoder, SD, &viewport);
      if(HdiStatus !=OK)
      {
         VIDEOOUT_DBG(FEATURE_VIDEOOUT_ASPECTRATIO,SHIM_LOG_ERROR,"Failed to get Viewport Id ");
         break;
      }
      
      VIDEOOUT_DBG(FEATURE_VIDEOOUT_ASPECTRATIO,SHIM_LOG_DEBUG_HIGH," viewport Id:%u ",viewport);
      OSSemPend(g_SHIM_viewports[viewport].viewport_sem,OS_NO_TIMEOUT,&err);
      
      if(err!=OS_NO_ERR)
      {
         VIDEOOUT_DBG(FEATURE_VIDEOOUT_ASPECTRATIO,SHIM_LOG_ERROR,"Failed to acquire semaphore for viewport %d",viewport);
         HdiStatus=NOT_OK;
         break;
      }

      /* Clearing the flags Before setting the Pillarbox display Format Flag */
      g_SHIM_viewports[viewport].usDisplay_Format_Flags =0;
      if(letterbox_mode)
      {
         VIDEOOUT_DBG(FEATURE_VIDEOOUT_ASPECTRATIO,SHIM_LOG_DEBUG_HIGH,"Letterbox Format is enabled");
         g_SHIM_viewports[viewport].usDisplay_Format_Flags |= VIEWPORT_LETTERBOX_ENABLED ;
      }
      else
      {
         VIDEOOUT_DBG(FEATURE_VIDEOOUT_ASPECTRATIO,SHIM_LOG_DEBUG_HIGH,"Letterbox Format is disabled");
      }
      
      HdiStatus = SHIM_VIEWPORT_SetWindows(decoder, viewport);

      OSSemPost(g_SHIM_viewports[viewport].viewport_sem);
   }while(FALSE);

   VIDEOOUT_DBG(FEATURE_VIDEOOUT_ASPECTRATIO,SHIM_LOG_INTERFACE_EXIT," Returned value HdiStatus=%u",HdiStatus);
   return HdiStatus;
#endif /* ASPECT_RATIO_REFACTORING */
}

/******************************************************************************
 * Function    :  HDISetManualPanXt
 * Description :  This allows the core to specify the pan value to be applied to a
 *           16:9 encoded video signal.
 * Inputs      :  decoder  -> decoder identifier
 *                pan      -> Pan value to be applied to a 16:9 encoded signal
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
HDI_STATUS HDISetManualPanXt( DEVICE_NO decoder, UBYTE pan)
{
#ifdef ASPECT_RATIO_REFACTORING
		   VIDEOOUT_DBG(FEATURE_VIDEOOUT_ASPECTRATIO,SHIM_LOG_WARNING,"Status: FEATURE_NOT_SUPPORTED");
		   return FEATURE_NOT_SUPPORTED;
#else
   UBYTE err;
   HDI_STATUS HdiStatus=OK;
   uint8_t viewport;

   VIDEOOUT_DBG(FEATURE_VIDEOOUT_ASPECTRATIO,SHIM_LOG_INTERFACE_ENTRY,"For logical-decoder[%d] pan=%d",decoder, pan);

   if (!IS_VALID_LOGICAL_DECODER(decoder))
   {
   	VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"Invalid logical decoder id passed %d",
															(int)decoder);
   	return PARAMETER_ERROR;
   }

   decoder	= gSHIMDecoderContext[decoder].decoderContext.VideoDecoderNr;    

   do
   {
      if(pan > 100)
      {
         HdiStatus = PARAMETER_ERROR;
         break;
      }
      
      HdiStatus = SHIM_DENC_GetViewportID(decoder, SD, &viewport);
      if(HdiStatus !=OK)
      {
         VIDEOOUT_DBG(FEATURE_VIDEOOUT_ASPECTRATIO,SHIM_LOG_ERROR,"Failed to get Viewport Id ");
         break;
      }
      
      VIDEOOUT_DBG(FEATURE_VIDEOOUT_ASPECTRATIO,SHIM_LOG_DEBUG_HIGH," viewport Id:%u",viewport);
      OSSemPend(g_SHIM_viewports[viewport].viewport_sem,OS_NO_TIMEOUT,&err);
      
      if(err!=OS_NO_ERR)
      {
         VIDEOOUT_DBG(FEATURE_VIDEOOUT_ASPECTRATIO,SHIM_LOG_ERROR,"Failed to acquire semaphore for viewport %d",viewport);
         HdiStatus=NOT_OK;
         break;
      }
      
      g_SHIM_viewports[viewport].manual_pan_val=pan;
      OSSemPost(g_SHIM_viewports[viewport].viewport_sem);
   }while(FALSE);

   VIDEOOUT_DBG(FEATURE_VIDEOOUT_ASPECTRATIO,SHIM_LOG_INTERFACE_EXIT,"");
   return OK;
#endif /* ASPECT_RATIO_REFACTORING */
}

/******************************************************************************
 * Function    :  HDIEnableManualPanningXt
 * Description :  This allows the core to override automatic panning and enable manual control.
 * Inputs      :  decoder    -> decoder identifier
 *                manual_pan -> Indicates whether or not manual panning should be enabled
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/

HDI_STATUS HDIEnableManualPanningXt( DEVICE_NO decoder,
      BOOLEAN manual_pan
      )
{
#ifdef ASPECT_RATIO_REFACTORING
		   VIDEOOUT_DBG(FEATURE_VIDEOOUT_ASPECTRATIO,SHIM_LOG_WARNING,"Status: FEATURE_NOT_SUPPORTED");
		   return FEATURE_NOT_SUPPORTED;
#else
   HDI_STATUS HdiStatus = OK;
   UBYTE err;
   uint8_t viewport;

   VIDEOOUT_DBG(FEATURE_VIDEOOUT_ASPECTRATIO,SHIM_LOG_INTERFACE_ENTRY,"For logical-decoder[%d] manual_pan=%d",decoder, manual_pan);

   if (!IS_VALID_LOGICAL_DECODER(decoder))
   {
   	VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"Invalid logical decoder id passed %d",
															(int)decoder);
   	return PARAMETER_ERROR;
   }

   decoder	= gSHIMDecoderContext[decoder].decoderContext.VideoDecoderNr;    
   
   do
   {
      if(!IS_BOOL(manual_pan))
      {
         HdiStatus = PARAMETER_ERROR;
         break;
      }
      HdiStatus = SHIM_DENC_GetViewportID(decoder, SD, &viewport);
      if(HdiStatus !=OK)
      {
         VIDEOOUT_DBG(FEATURE_VIDEOOUT_ASPECTRATIO,SHIM_LOG_ERROR,"Failed to get Viewport Id ");
         break;
      }
      VIDEOOUT_DBG(FEATURE_VIDEOOUT_ASPECTRATIO,SHIM_LOG_DEBUG_HIGH," viewport Id:%u",viewport);
      OSSemPend(g_SHIM_viewports[viewport].viewport_sem,OS_NO_TIMEOUT,&err);
      if(err!=OS_NO_ERR)
      {
         VIDEOOUT_DBG(FEATURE_VIDEOOUT_ASPECTRATIO,SHIM_LOG_ERROR,"Failed to acquire semaphore for viewport %d",viewport);
         HdiStatus=NOT_OK;
         break;
      }
      if((manual_pan==TRUE) && (g_SHIM_viewports[viewport].manual_pan_val == -1))
      {
         HdiStatus = NO_PAN_VALUE;

      }
      else
      {

         /* Clearing the flags Before setting the Pillarbox display Format Flag */
         g_SHIM_viewports[viewport].usDisplay_Format_Flags =0;
         if(manual_pan)
         {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_ASPECTRATIO,SHIM_LOG_DEBUG_HIGH,"Manual PanScan conrol is enabled");
            g_SHIM_viewports[viewport].usDisplay_Format_Flags |= VIEWPORT_MAN_PANSCAN_ENABLED ;
         }
         else
         {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_ASPECTRATIO,SHIM_LOG_DEBUG_HIGH,"Manual PanScan conrol disabled");
         }

         HdiStatus = SHIM_VIEWPORT_SetWindows(decoder, viewport);
      }
      OSSemPost(g_SHIM_viewports[viewport].viewport_sem);


   }while(FALSE);
   VIDEOOUT_DBG(FEATURE_VIDEOOUT_ASPECTRATIO,SHIM_LOG_INTERFACE_EXIT,"Returned value HdiStatus =%u",HdiStatus);
   return HdiStatus;
#endif /* ASPECT_RATIO_REFACTORING */
}

/******************************************************************************
 * Function    :  HDISetHDTVAspectRatioXt
 * Description :  This API enables the core to set the Aspect ratio of the specified decoder and port
 * Inputs      :  decoder    -> decoder device identifier
 *                port       -> physical output identifier
 *                ratio      -> Aspect ratio information
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/

HDI_STATUS HDISetHDTVAspectRatioXt ( DEVICE_NO decoder,
      AV_PORT port,
      ASPECT_RATIOS ratio
      )
{
   HDI_STATUS HdiStatus = OK;
   UBYTE err;
   uint8_t viewport;

   VIDEOOUT_DBG(FEATURE_VIDEOOUT_ASPECTRATIO,SHIM_LOG_INTERFACE_ENTRY,"For logical-decoder[%d] port[%d] aspect ratio[%d]",decoder,port,ratio);

   if (!IS_VALID_LOGICAL_DECODER(decoder))
   {
   	VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"Invalid logical decoder id passed %d",
															(int)decoder);
   	return PARAMETER_ERROR;
   }

   decoder	= gSHIMDecoderContext[decoder].decoderContext.VideoDecoderNr;    

   do
   {
      if( !IS_VALID_VIDEO_DECODER(decoder) || !IS_AV_PORT(port) )
      {
         VIDEOOUT_DBG(FEATURE_VIDEOOUT_ASPECTRATIO,SHIM_LOG_ERROR,"Decoder or port Parameter Error");
         HdiStatus = PARAMETER_ERROR;
         break;
      }

      if((ratio != AR16_9 ) && (ratio != AR4_3))
      {
         VIDEOOUT_DBG(FEATURE_VIDEOOUT_ASPECTRATIO,SHIM_LOG_ERROR,"aspect parameter error");
         return PARAMETER_ERROR;
      }

      /* insert CDI stuff here */

      if(!(g_SHIM_reservedPorts & AV_PORT_TO_BIT(port)))
      {
         VIDEOOUT_DBG(FEATURE_VIDEOOUT_ASPECTRATIO,SHIM_LOG_ERROR,"requested port is not reserved");
         HdiStatus = PORT_ERROR;  
         break;
      }
      switch(port)
      {
         case DVI:   
         case HDMI:

            HdiStatus = SHIM_VIEWPORT_GetHDViewportID(decoder, &viewport);
            if(HdiStatus !=OK)
            {
               VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"Failed to get HD Viewport  Id");
            }
            break;
#ifdef SHIM_CONFIG_DENC_CONFIG_MODE            
         case SD:
         case RGBHV:
         case YPrPb:
            HdiStatus = SHIM_DENC_GetViewportID(decoder, port,  &viewport);
            if(HdiStatus !=OK)
            {
               VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"Failed to get Viewport Id ");
            }
            break;
#endif /* SHIM_CONFIG_DENC_CONFIG_MODE */
         default:
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"Port not supported by hardware");
            HdiStatus = HARDWARE_RESTRICTION;
      }
      if(HdiStatus == OK)
      {
         VIDEOOUT_DBG(FEATURE_VIDEOOUT_ASPECTRATIO,SHIM_LOG_DEBUG_HIGH," viewport Id:%u ",viewport);
         OSSemPend(g_SHIM_viewports[viewport].viewport_sem,OS_NO_TIMEOUT,&err);
         if(err!=OS_NO_ERR)
         {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_ASPECTRATIO,SHIM_LOG_ERROR,"Failed to acquire semaphore");
            HdiStatus=NOT_OK;
            break;
         }
         g_SHIM_viewports[viewport].TV_aspectRatio = ratio;

         HdiStatus = SHIM_VIEWPORT_SetWindows(decoder, viewport);
         OSSemPost(g_SHIM_viewports[viewport].viewport_sem);
      }
   }while(FALSE);

   VIDEOOUT_DBG(FEATURE_VIDEOOUT_ASPECTRATIO,SHIM_LOG_INTERFACE_EXIT,"Returned value HdiStatus=%u",HdiStatus);
   return HdiStatus;
}

/******************************************************************************
 * Function    :  HDIEnableHDLetterPillarboxXt
 * Description :  This allows the core to specify whether a 4:3 image should be displayed
 *                on a 16:9 aspect ratio TV in Pillarbox format and alsoo specify whether a 16:9 image should be displayed
 *                on a 4:3 aspect ratio TV in letterbox format or panned.
 * Description :  
 * Inputs      :  decoder        -> decoder identifier
 *                port           -> physical output
 *         letterbox_mode -> Specifies either letterbox or panning display format
 *                pillarbox_mode -> specifies pillarbox mode enabled or disabled
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
HDI_STATUS HDIEnableHDLetterPillarboxXt ( DEVICE_NO decoder,
      AV_PORT port,
      BOOLEAN letterbox_mode,
      BOOLEAN pillarbox_mode
      )
{
   HDI_STATUS HdiStatus = OK;
   uint8_t viewport;
   UBYTE err;

   VIDEOOUT_DBG(FEATURE_VIDEOOUT_ASPECTRATIO,SHIM_LOG_INTERFACE_ENTRY,"For decoder[%d] port=%d lettlerbox=%d pillerbox=%d",decoder,port,letterbox_mode,pillarbox_mode);

   if (!IS_VALID_LOGICAL_DECODER(decoder))
   {
   	VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"Invalid logical decoder id passed %d",
															(int)decoder);
   	return PARAMETER_ERROR;
   }

   decoder	= gSHIMDecoderContext[decoder].decoderContext.VideoDecoderNr; 

   do
   {
      if( !IS_VALID_VIDEO_DECODER(decoder) || !IS_AV_PORT(port) )
      {
         VIDEOOUT_DBG(FEATURE_VIDEOOUT_ASPECTRATIO,SHIM_LOG_ERROR,"Decoder or port Parameter Error");
         HdiStatus = PARAMETER_ERROR;
         break;
      }
      
      if((!IS_BOOL(letterbox_mode) || (!IS_BOOL(pillarbox_mode))))
      {
         VIDEOOUT_DBG(FEATURE_VIDEOOUT_ASPECTRATIO,SHIM_LOG_ERROR,"parameter error: either of letterbox mode or pillarbox mode set ");
         HdiStatus = PARAMETER_ERROR;
         break;
      }
      
      if((letterbox_mode) && (pillarbox_mode))
      {
         VIDEOOUT_DBG(FEATURE_VIDEOOUT_ASPECTRATIO,SHIM_LOG_ERROR,"Both letterbox mode and pillarbox mode should not be set ");
         HdiStatus = PARAMETER_ERROR;
         break;
      }
      
      /* insert CDI stuff here */
      if(!(g_SHIM_reservedPorts & AV_PORT_TO_BIT(port)))
      {
         HdiStatus = PORT_ERROR;
         VIDEOOUT_DBG(FEATURE_VIDEOOUT_ASPECTRATIO,SHIM_LOG_ERROR,"requested port is not reserved");
         break;
      }

      switch(port)
      {
         case DVI:   
         case HDMI:
            HdiStatus = SHIM_VIEWPORT_GetHDViewportID(decoder, &viewport);
            if(HdiStatus !=OK)
            {
               VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"Failed to get HD Viewport  Id");
            }
            break;
#ifdef SHIM_CONFIG_DENC_CONFIG_MODE            
         case RGBHV:
         case YPrPb:
         case SD:
            HdiStatus = SHIM_DENC_GetViewportID(decoder, port,  &viewport);
            if(HdiStatus !=OK)
            {
               VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"Failed to get Viewport Id ");
            }
            break;
#endif /* SHIM_CONFIG_DENC_CONFIG_MODE */
         default:
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"Port not supported by hardware");
            HdiStatus = HARDWARE_RESTRICTION;
      }
      
      if(HdiStatus == OK)
      {
         VIDEOOUT_DBG(FEATURE_VIDEOOUT_ASPECTRATIO,SHIM_LOG_DEBUG_HIGH," viewport Id:%u ",viewport);
         OSSemPend(g_SHIM_viewports[viewport].viewport_sem,OS_NO_TIMEOUT,&err);
         if(err!=OS_NO_ERR)
         {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_ASPECTRATIO,SHIM_LOG_ERROR,"Failed to acquire semaphore for viewport %d",viewport);
            HdiStatus=NOT_OK;
            break;
         }

         /* Clearing the flags Before setting the Pillarbox display Format Flag */
         g_SHIM_viewports[viewport].usDisplay_Format_Flags =0;
         
         if(pillarbox_mode)
         {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_ASPECTRATIO,SHIM_LOG_DEBUG_HIGH,"Pillarbox Format is enabled");
            g_SHIM_viewports[viewport].usDisplay_Format_Flags |= VIEWPORT_PILLARBOX_ENABLED ;
         }
         else
         {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_ASPECTRATIO,SHIM_LOG_DEBUG_HIGH,"Pillarbox Format is disabled");
         }
         
         if(letterbox_mode)
         {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_ASPECTRATIO,SHIM_LOG_DEBUG_HIGH,"Letterbox Format is enabled");
            g_SHIM_viewports[viewport].usDisplay_Format_Flags |= VIEWPORT_LETTERBOX_ENABLED ;
         }
         else
         {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_ASPECTRATIO,SHIM_LOG_DEBUG_HIGH,"Letterbox Format is disabled");
         }

         HdiStatus = SHIM_VIEWPORT_SetWindows(decoder, viewport);
         OSSemPost(g_SHIM_viewports[viewport].viewport_sem);
      }

   }while(FALSE);

   VIDEOOUT_DBG(FEATURE_VIDEOOUT_ASPECTRATIO,SHIM_LOG_INTERFACE_EXIT,"Returned value HdiStatus=%u",HdiStatus);
   return HdiStatus;
}

#ifndef ASPECT_RATIO_REFACTORING
/******************************************************************************
 * Function    :  SHIMHandleSDAspectRatio
 * Description :  This API would be called to set the aspect ratio on the SD Viewport whenever there 
 *                     is a change in the input video aspect ratio. We are doing this because CORE is not setting 
 *                     the aspect ratio on the SD viewport.
 * Inputs       :  None
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                    NOT_OK on Failure
 ******************************************************************************/
void SHIMHandleSDAspectRatio(DEVICE_NO decoder)
{
   HDI_STATUS HdiStatus = OK;
   uint8_t viewport;

   VIDEOOUT_DBG(FEATURE_VIDEOOUT_ASPECTRATIO,SHIM_LOG_INTERNAL_ENTRY,"decoder[%d]", decoder);
   
   HdiStatus = SHIM_DENC_GetViewportID(decoder, SD,  &viewport);
   if(HdiStatus !=OK)
   {
       VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"Failed to get Viewport Id ");
    }
    VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_DEBUG_HIGH," Now calling set viewport windows on SD Viewport. viewport = %d",viewport);
    HdiStatus = SHIM_VIEWPORT_SetWindows(decoder, viewport);
   VIDEOOUT_DBG(FEATURE_VIDEOOUT_ASPECTRATIO,SHIM_LOG_INTERNAL_EXIT,"HdiStatus = %d ",HdiStatus); 
   return;
 }

/******************************************************************************
 * Function    :  SHIM_AspectRatioSetup
 * Description :  This API would be called to initialize the default variables related to aspect ratio settings.
 * Inputs       :  None
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                    NOT_OK on Failure
 ******************************************************************************/
HDI_STATUS SHIM_AspectRatioSetup(void)
{
   HDI_STATUS HdiStatus = OK;
   uint8_t viewport;
   uint8_t decoder_idx;

   VIDEOOUT_DBG(FEATURE_VIDEOOUT_ASPECTRATIO,SHIM_LOG_INTERNAL_ENTRY," ");

    for (decoder_idx=0;decoder_idx<MAX_NO_VIDEO_DECODER; ++decoder_idx)
    {
	   HdiStatus = SHIM_VIEWPORT_GetSDViewportID(decoder_idx, &viewport);
   if(HdiStatus !=OK)
   {
	       VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_DEBUG_HIGH,"Failed to get Viewport Id");
	       continue;
    }

    /* By default when the box is up, TV Type would be selected as SD (4:3) with display format as Letter Box. 
    Today core is not calling HDIEnableLetterBoxModeXt during bootup, hence we are setting this as default */
    g_SHIM_viewports[viewport].usDisplay_Format_Flags |= VIEWPORT_LETTERBOX_ENABLED ;
    }

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_ASPECTRATIO,SHIM_LOG_INTERNAL_EXIT,"HdiStatus = %d ",HdiStatus);    
    return HdiStatus;    
}
#endif /* ASPECT_RATIO_REFACTORING */

#endif  /* SHIM_ASPECT_RATIO_SUPPORT */
