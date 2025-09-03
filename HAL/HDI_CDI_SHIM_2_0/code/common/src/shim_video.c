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
 *  File Name           :  shim_video.c
 *  Author              :
 *  Originated          :  17/08/2005
 *
 *  Description         :  Implementation of Video Output Module
 *
 ******************************************************************************
 *
 *  Modification History  (Ref. CVS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.2  $$Author:   vinayv  $$Date:   Oct 11 2006 15:21:58  $
 *
 *  $Revision:   1.3  $$Author:   sitaramm  $$Date:   Nov 17 2008 11:00:00  $
 *
 ******************************************************************************/
/*
CQ=>ULive00621527--SHIM 2.0:: Feature diversity changes to be implemented in main stream
CQ=>ULive00619865 - Signature difference in the CORE and Shim components for the API  prototype HDISetHDConstrainedImageSize.
CQ=>ULive00654639 - CLONE of 647493: [HDDVR] Black screen with audio in background is heard when Changing the TV source input - v1.18
CQ=>ULive00621471 - CIT feature Implementation - v1.23
CQ=>ULive00621482 - Aspect Ratio Refactoring in Evolution - v1.45
CQ=>ULive00789163 - AV gets shrunk while changing resolution after reboot. - v1.68
CQ=>ULive00857488-Compilation warnings are observed in SHIM v1.72
CQ=>ULive00863867 -Compatibility of SHIM code for both Little and big endian - v1.76
CQ=>ULive00874053 - Video of the Current tuned service is not properly scaled (Only half Video is seen) in the PIG window of the Menu.-v1.80
CQ=>ULive00870451-Enhance the SHIM2 debugs for more loglevels and support for induvidually enabling more log levels v1.81
CQ=>ULive00880457-DENC Configuration error for one denc input for  SD v1.84
CQ=>ULive00884629-Segregation of interface entry/exit logs from internal entry exit logs v1.87
CQ=>ULive00884205 - Regression: Video does not scale in Quarter window in HD output[HDMI], on selecting 576i/p resolution from HD setup v1.87
CQ=>ULive00899271-New DENC configuration DENC_SD_YUV_CVBS and DENC_HD_YUV_SD_CVBS needed in SHIM..v1.92
CQ=>ULive00872470: constraining video output on analog ports whenever CIT bit is enabled for an AV service -v1.98
CQ=>ULive00965710 - hdcp video seen on NON-HDCP COMPLIANT TV - v2.00
CQ=>ULive00967548-video loss observed for  NON-HDCP enabled  services  on  NON-HDCP COMPLINAT  TV v2.02, 2.04
Changing the log level appropriately to avoid un-necessary ERROR prints - v2.07
CQ=>ULive00999159 - SD video loss on standby In/out -v2.19
CQ=>ULive01127736-provide closed caption data to CORE and insert the CC data on VBI v2.50
CQ=>ULive01148252 - SHIM2.0 changes to support boxes with only HD ports and NO analog ports - v2.53
CQ=>ULive01253333 - Add new swconfig file,folder and resolve issues seen during Integration for GET 7230 IP/Cable platforms - v2.60
CQ=>ULive001257275 - Xdebug support for SHIM subcomponents v2.63
Image constrain issue on GET HD Zapper 7230.
CQ=>ULive01265647 - SHIM Power management via power helper support v2.73
CQ=>ULive01150354 - Closed caption insertion on VBI v2.76
CQ=>ULive01274982 - Close funtions needs to be implemenated for CDI devices opened by SHIM - v2.82
CQ=>ULive01269175 - Unable to see output on CVBS & flicker during channel change due to change of viewport configuration in Issue 18 drivers v2.86
CQ=>ULive01300518 - SHIM changes to support new denc mode configuration [SHIM_CONFIG_DENC_CONFIG_MODE=DENC_SD_RGB_CVBS] - CI_245
CQ=>ULive01466563 - AV on analog port with CIT bit - CI_257
CQ=>ULive01302682 - SD ports need to retain the states in standby in/out scenarios v3.31_CI_263 , v3.32_CI_264
ULive01254835       - Fixing the compilation issue CI_266
CQ=>ULive01267629 - Implement the PIP feature in SHIM CI_284 (warnings removal)
CQ=>ULive01471055 - HDMI start fails after soft reboot CI_303
CQ=>ULive01302682: SD ports need to retain the states in standby in/out scenarios CI_304
Warning removal CQ used => ULive01497154 CI_308
CQ=>ULive01480384: Component Output should support 1080i resolution CI_312
CQ=>ULive01923314=>CLONE of 1719758: [CompQC][DVRLite] - A/V is not coming out after changing the resolution from 720p to 1080i CI_419
CQ=>ULive01923299=>CLONE of 1754838: Audio drop Issue observed only with Sony TV CI_419
CQ=>ULive02061761 - Display Welcome Image using drivers CI_475
CQ=>ULive01502019-Implement the Passive Standby Suspend feature CI_501
CQ=>ULive02248962- 4k resolution Support from SHIM CI_515
CQ=>ULive02369824 - Interfce to Core to enable and Disbale Blender(HDISHIMEnableVideoport) CI_524_10
CQ=>ULive02380547 - CLONE of 1747241: [SHIM]Power management Passive standby suspend support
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
#include <common.h>
#include <signal.h>
#include <surface.h>
#include <blender.h>
#include <denc.h>
#include <vbi.h>
#include <avmixer.h>
#include <avoutlet.h>
#include <digitaloutput.h>
#include <clocksync.h>
#include "ucos.h"
#include "type.h"
#include "hditype.h"
#include "hdisys.h"
#include "hdivideo.h"
#include "hdicore.h"
#include "hdievent.h"
#include "swconfig.h"
#include "drvinit.h"
#include "drvvideoout.h"
#include "digitaloutlet.h"
#include "shim_decoder.h"
#include "shim_debug.h"
#include "shim_viewport.h"
#include "shim_surface.h"
#include "shim_blender.h"
#include "shim_avmixer.h"
#include "shim_denc.h"
#include "shim_buffer_manager.h"

#include "shim_vbi.h"
#include "shim_avoutlet.h"
#include "shim_video_out.h"
#include "hdishim_av.h"

#ifdef SHIM_CONFIG_USR_IO_FP_TEXT_DISPLAY_SUPPORT
#include "shim_textdisplay.h"
#endif

#ifdef SHIM_ENABLE_XDEBUG_SUPPORT
#include "xdebug_ng.h"
#endif


#ifdef SHIM_ENABLE_XDEBUG_SUPPORT
XDEBUG_DEFINE_VAR(VOUT_SHIM)
XDEBUG_DEFINE_FILE("shim_video.c", VOUT_SHIM)
static const char *shim_ver = "VOUT_SHIM 2.0";

SHIM_XDebugLog(videoout,VOUT_SHIM)
#endif
extern OPERATING_MODES f_operatingMode;
extern BOOLEAN IsBoxWakupFromPstandbySuspend;
/*There is no device involved in power helper but to maintain the HDI spec this is needed*/
#define SHIM_POWER_HELPER_NUMBER_OF_DEVICES  1

extern SHIM_BLENDER_t g_SHIM_blenders[MAX_NUM_BLENDERS];

extern SHIM_VIEWPORT_t g_SHIM_viewports[MAX_NUM_VIEWPORT];
extern SHIM_AVMIXER_t g_SHIM_avmixer;

#ifdef SHIM_DENC_SUPPORT
extern SHIM_DENC_t g_SHIM_denc;
#endif

extern HDI_STATUS SHIMControlVBIDevice(int vbi_index,AV_PORT port);

extern HDI_STATUS setupVBIDevice(int vbi_index, AV_PORT port);

/*Shim defaults for Constrain images*/
HD_RESOLUTION g_constrainResolution[MAX_NUM_BLENDERS];/*structure to hold the horizontal and vertical pixel value to apply constrain on a particular blender*/

#ifdef SHIM_CONFIG_USR_IO_FP_TEXT_DISPLAY_SUPPORT
extern SHIM_USERIO_FPTEXTDISPLAY_DEVICE  gfpTextDisplay;
#endif
/* Store these locally for efficiency */
DECODER_OUTPUT_CAPABILITY g_SHIM_decOpCaps;

USHORT g_SHIM_reservedPorts;

OS_EVENT *video_mod_sem = NULL;

/* Function Declaration */
static HDI_STATUS SHIM_VIDEOOUT_Device_Init(void);
HDI_STATUS SHIM_VIDEOOUT_Device_Setup(void);
static HDI_STATUS GetHDStandard( HD_RESOLUTION *pResolution,
                                 VIDEO_SCAN_MODE scan_mode,
                                 int32_t *pDencStd,
                                 SHIM_DISPLAY_RESOLUTION *disp_resolution
                               );
#ifndef ASPECT_RATIO_REFACTORING
extern HDI_STATUS SHIM_AspectRatioSetup(void);
#endif /*ASPECT_RATIO_REFACTORING*/
extern HDI_STATUS GetVideoStatus(DEVICE_NO decoder, VIDEO_STATUS *pVideoStatus,VIDEO_SCAN_MODE *scan_mode, VIDEO_HDR_PARAMS *hdr_params);
extern HDI_STATUS ReMod_OperationMode(OPERATING_MODES opMod);
extern HDI_STATUS SHIM_SetScartVideoFormat(int scart ,SCART_VIDEO_FORMATS ScartVideoFormat);
extern HDI_STATUS SHIM_VIEWPORT_ReconfigureWindows(DEVICE_NO decoder,uint8_t viewport);
HDI_STATUS SHIM_ConstrainImageSize(DEVICE_NO decoder,BOOLEAN constrain,uint8_t viewport,uint8_t blender);
HDI_STATUS SHIM_ReconfigureScartVideoformat(void);
#if defined (SHIM_CONFIG_PASSIVE_STANDBY_SUPPORT) && !defined (SHIM_CONFIG_POWER_HELPER_SUPPORT)
extern HDI_STATUS SHIMGetNumOfPowerDevices(DEVICE_NO *num_devices_p);
extern HDI_STATUS SHIMGetPowerDeviceCapability(DEVICE_NO deviceNo,
                                   HDI_DEVICE_CAPABILITY *capability_p);
#endif /*SHIM_CONFIG_PASSIVE_STANDBY_SUPPORT && ! SHIM_CONFIG_POWER_HELPER_SUPPORT*/

#ifdef SHIM_CONFIG_POWER_HELPER_SUPPORT
extern HDI_STATUS SHIMPowerGetCapability(HDI_DEVICE_CAPABILITY *capability_p);
#endif /* SHIM_CONFIG_POWER_HELPER_SUPPORT */

extern int32_t  SHIM_GetVBIIndexByPort(AV_PORT port);
extern int32_t  SHIM_GetVBIIndexByBlender(uint32_t  blender_con);
extern HDI_STATUS SHIM_CloseVBIDevice(int vbi_index);
extern int32_t SHIM_GetYPrPbPortConfiguration(void);
extern HDI_STATUS SHIM_DencConfigureHDInputIndex (uint32_t dencStd, SHIM_DISPLAY_RESOLUTION disp_resolution);
HDI_STATUS SHIMOpenAllSDCinch(void);
HDI_STATUS SHIMCloseAllSDCinch(void);

HDI_STATUS SHIM_ConfigureVBIDevices(void);



#ifdef SHIM_VIDEOOUT_SUPPORT
/******************************************************************************
 * Function    :  SHIM_VIDEOOUT_Device_Init
 * Description :  This routine initializes all devices of the VIDEOOUT module.
 * Inputs      :  None
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/

static HDI_STATUS SHIM_VIDEOOUT_Device_Init(void)
{
    HDI_STATUS HdiStatus =OK;

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_INTERNAL_ENTRY,"");

    do
    {
        g_SHIM_decOpCaps.capability = 0;
        g_SHIM_reservedPorts =0;

        /* By default SD port is assumed to be present in the build */
        g_SHIM_reservedPorts |= SD_PORT_BIT;

        video_mod_sem=OSSemCreate(1);
        if(video_mod_sem==NULL)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR,"Failed to create semaphore");
            HdiStatus=NOT_OK;
            break;
        }

        HdiStatus = SHIM_SURFACE_Init();
        if(HdiStatus !=OK)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR,"Failed to Initialize Surface Device");
            break;
        }

        HdiStatus = SHIM_VIEWPORT_Init();
        if(HdiStatus !=OK)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR,"Failed to Initialize Viewport Device");
            break;
        }

        HdiStatus = SHIM_BLENDER_Init();
        if(HdiStatus !=OK)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR,"Failed to Initialize Blender Device");
            break;
        }

#ifdef SHIM_AVMIXER_SUPPORT
        HdiStatus = SHIM_AVMIXER_Init();
        if(HdiStatus !=OK)
        {
           VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR,"Failed to Initialize AVMixer Device");
           break;
        }
#endif

#ifdef SHIM_DENC_SUPPORT
        HdiStatus = SHIM_DENC_Init();
        if(HdiStatus !=OK)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR,"Failed to Initialize DENC Device");
            break;
        }
#endif

#ifdef SHIM_VBI_SUPPORT
        HdiStatus = SHIM_VBI_Init();
        if(HdiStatus !=OK)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR,"Failed to Initialize VBI Device");
            break;
        }
#endif

#if defined(SHIM_HDMI_SUPPORT)
        HdiStatus = SHIM_HDMI_Init();
        if(HdiStatus !=OK)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR,"Failed to Initialize HDMI Device");
            break;
        }
#endif

#ifdef SHIM_CONFIG_CVBS_CINCH_SUPPORT
        HdiStatus = SHIM_CVBS_Cinch_Init();
        if(HdiStatus !=OK)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR,"Failed to Initialize CVBS Cinch Device");
            break;
        }
#endif

#ifdef SHIM_CONFIG_YUV_CINCH_SUPPORT
        HdiStatus = SHIM_YUV_Cinch_Init();
        if(HdiStatus !=OK)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR,"Failed to Initialize YUV Cinch Device");
            break;
        }
#endif

#ifdef SHIM_CONFIG_S_VIDEO_CINCH_SUPPORT
        HdiStatus = SHIM_SVIDEO_Cinch_Init();
        if(HdiStatus !=OK)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR,"Failed to Initialize S-Video Cinch Device");
            break;
        }
#endif

    }while(FALSE);

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_INTERNAL_EXIT," Returned value HdiStatus=%u",HdiStatus);
    return HdiStatus;
}

/******************************************************************************
 * Function    :  SHIM_VIDEOOUT_Device_Setup
 * Description :  This API setup the devices like Surface, Viewport, Blender, DENC, VBI, HDMI and AVMixer
 * Inputs      :  None
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/

HDI_STATUS SHIM_VIDEOOUT_Device_Setup(void)
{
    HDI_STATUS HdiStatus =OK;

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_INTERNAL_ENTRY,"");

    do
    {
        /*Initialize the Data structure of  all  supported devices according to profile*/

        HdiStatus = SHIM_SURFACE_Setup();
        if(HdiStatus != OK)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR,"Surface Setup failed and status %u", HdiStatus);
            break;
        }

        HdiStatus = SHIM_VIEWPORT_Setup();
        if(HdiStatus != OK)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR,"Viewport Setup failed and status %u", HdiStatus);
            break;
        }

        /* Call set display format for the video surface connection for surface device and
        * viewport device will be made from respective modules
        */

        HdiStatus =SHIM_BLENDER_Setup();
        if(HdiStatus != OK)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR,"blender Setup failed and status %u***", HdiStatus);
            break;
        }
        if( !IsBoxWakupFromPstandbySuspend )
	   {
#ifndef ASPECT_RATIO_REFACTORING
        HdiStatus = SHIM_AspectRatioSetup();
        if(HdiStatus != OK)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR,"Failed to Setup Aspect ratio default configuration %u***", HdiStatus);
            break;
        }
#endif /*ASPECT_RATIO_REFACTORING*/
	   }
#ifdef SHIM_AVMIXER_SUPPORT
        HdiStatus = SHIM_AVMIXER_Setup(AVMIXER_DEVICE, &g_SHIM_avmixer);

        if(HdiStatus != OK)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR,"AVMixer setup failed status %u***", HdiStatus);
        }
#endif

	  if( !IsBoxWakupFromPstandbySuspend )
	  {
#ifdef SHIM_DENC_SUPPORT
        HdiStatus =SHIM_DENC_Setup(DENC_DEVICE, &g_SHIM_denc);
        if(HdiStatus != OK)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR,"*Failed to Setup DENC Interface status %u***", HdiStatus);
            break;
        }

        /* Capabilities and Have to be reserved when HDI API is invoked */
        g_SHIM_decOpCaps.capability |= SD_PORT_BIT;
#ifdef SHIM_CONFIG_YUV_CINCH_SUPPORT

#ifdef ASPECT_RATIO_REFACTORING
        if(SHIM_GetYPrPbPortConfiguration () == SHIM_HD_YUV_COMPONENT)
        {
            g_SHIM_decOpCaps.capability |= YPrPb_PORT_BIT;
        }
#else
        g_SHIM_decOpCaps.capability |= YPrPb_PORT_BIT;
#endif /* ASPECT_RATIO_REFACTORING */

#endif /* #ifdef SHIM_CONFIG_YUV_CINCH_SUPPORT */

#endif /* SHIM_DENC_SUPPORT */

#ifdef SHIM_VBI_SUPPORT
        HdiStatus =SHIM_VBI_Setup();
        if(HdiStatus != OK)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR,"VBI Setup failed status %u***", HdiStatus);
        }
#endif  /* SHIM_VBI_SUPPORT  */
	  }
#ifdef SHIM_HDMI_SUPPORT
        HdiStatus =SHIM_HDMI_Setup();
        if(HdiStatus != OK)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR,"HDMI device setup failed status %u***", HdiStatus);
            break;
        }

        g_SHIM_decOpCaps.capability |= HDMI_PORT_BIT;
#endif  /* SHIM_HDMI_SUPPORT */

    }while(FALSE);

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_INTERNAL_EXIT," Returned value HdiStatus=%u",HdiStatus);
    return HdiStatus;
}

/******************************************************************************
 * Function    :  VOInit
 * Description :  This API Initialise and setup the devices like Surface, Viewport, Blender, DENC, VBI, HDMI, AVMixer and AV outlets.
 *         NOTE: this must be called before any other VideoOut functions
 * Inputs      :  None
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/

HDI_STATUS VOInit(void)
{
    HDI_STATUS HdiStatus =OK;

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_INTERNAL_ENTRY,"");

    if(NULL != video_mod_sem)
    {
    	  VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_DEBUG_HIGH,"VOInit done already");
    	  return OK;
    }

    /*Initialize All Data structures of all supported devices according to profile*/
    HdiStatus = SHIM_VIDEOOUT_Device_Init();
    if(HdiStatus == OK)
    {
        HdiStatus = SHIM_VIDEOOUT_Device_Setup();
        if(HdiStatus !=OK)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR,"SHIM_VIDEOOUT_Device_Setup failed");
            HdiStatus = NOT_OK;
        }
    }
    else
    {
        VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR,"SHIM_VIDEOOUT_Device_Init failed");
        HdiStatus = NOT_OK;
    }

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_INTERNAL_EXIT," Returned value HdiStatus=%u",HdiStatus);
    return HdiStatus;
}
/******************************************************************************
 * Function    :  VOExit
 * Description :  This routine has to close all the VideoOut devices and should release resources
 * Inputs      :  None
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
HDI_STATUS VOExit(void)
{
    HDI_STATUS HdiStatus = OK;

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_INTERNAL_ENTRY,"");


#ifdef SHIM_AVMIXER_SUPPORT
    HdiStatus = SHIM_AVMIXER_DeInit();
    if(HdiStatus !=OK)
    {
        VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR," Failed to release AVMixer device");
    }
#endif


    HdiStatus = SHIM_BLENDER_Deinit();
    if(HdiStatus !=OK)
    {
        VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR," Failed to release Blender device");
    }

    HdiStatus = SHIM_VIEWPORT_DeInit();
    if(HdiStatus !=OK)
    {
        VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR," Failed to release Viewport device");
    }

    HdiStatus = SHIM_SURFACE_DeInit() ;
    if(HdiStatus !=OK)
    {
        VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR," Failed to release Surface device");
    }

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_INTERNAL_EXIT," Returned value HdiStatus=%u",HdiStatus);
    return HdiStatus;

}

HDI_STATUS SHIMCloseAllSDCinch(void)
{
    HDI_STATUS HdiStatus = OK;

    do
     {
#ifdef  SHIM_CONFIG_CVBS_CINCH_SUPPORT

        HdiStatus = SHIM_CVBS_Cinch_Close();
        if(HdiStatus != OK)
        {

            VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR,"Failed to close CVBS Cinch %u", HdiStatus);
        }
#endif


#ifdef SHIM_CONFIG_S_VIDEO_CINCH_SUPPORT

        HdiStatus = SHIM_SVIDEO_Cinch_Close();
        if(HdiStatus != OK)
        {

            VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR,"Failed to close Svideo outlet %u", HdiStatus);
        }
#endif
#ifdef SHIM_CONFIG_YUV_CINCH_SUPPORT
        if(SHIM_GetYPrPbPortConfiguration()==SHIM_SD_YUV_COMPONENT)
        {
            HdiStatus = SHIM_YUV_Cinch_Close();
            if(HdiStatus != OK)
            {

                VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR,"Failed to close YUV Cinch  %u", HdiStatus);
            }
        }
#endif
     }while(0);

    return HdiStatus;
}

HDI_STATUS SHIMOpenAllSDCinch(void)
{
    HDI_STATUS HdiStatus = OK;

    #ifdef  SHIM_CONFIG_CVBS_CINCH_SUPPORT

    HdiStatus = SHIM_CVBS_Cinch_Open();
    if(HdiStatus != OK)
    {

        VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR,"Failed to open CVBS Cinch %u", HdiStatus);
    }
#endif


#ifdef SHIM_CONFIG_S_VIDEO_CINCH_SUPPORT


    HdiStatus = SHIM_SVIDEO_Cinch_Open();
    if(HdiStatus != OK)
    {

        VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR,"Failed to open Svideo outlet %u", HdiStatus);
    }
#endif
#ifdef SHIM_CONFIG_YUV_CINCH_SUPPORT
        if(SHIM_GetYPrPbPortConfiguration()==SHIM_SD_YUV_COMPONENT)
        {
    HdiStatus = SHIM_YUV_Cinch_Open();
    if(HdiStatus != OK)
    {

        VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR,"Failed to open YUV Cinch  %u", HdiStatus);
    }
       }
#endif
    return HdiStatus;

}

/******************************************************************************
 * Function    :  VOSetOpMode
 * Description :  This routine handles the Set-Top-Box operating mode and will be invoked whenever there is change in the mode.
 * Inputs      :  mode   -> Indicates operation mode is whether Normal or Standby
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/

HDI_STATUS VOSetOpMode(OPERATING_MODES mode)
{
    HDI_STATUS HdiStatus = OK;
    HDI_STATUS ret_val = OK;


    VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_INTERNAL_ENTRY,"opearting mode = %d (1 = STANDBY, 0 = NORMAL)",mode);

    switch(mode)
    {
        case NORMAL_MODE:
         /* Open All AV outlets supported */

#ifdef SHIM_HDMI_SUPPORT
#if defined (SHIM_CONFIG_PASSIVE_STANDBY_SUPPORT) && !defined (SHIM_CONFIG_POWER_HELPER_SUPPORT)
            /* if((g_SHIM_reservedPorts&HDMI_PORT_BIT)) */
            /* The above condition is commented due to the following CQ ULive02400574
              * When HDMI is connected and powered is 0(when TV is turned off), the HDMI port will be disabled.
              * Then if box is put to standby and TV is turned on. The Get HDMI status Query will not happen as box is in standby.
              * When waking up from standby and TV is on case, the above condition failes and box will not have the HDMI output.
              */
#endif
            {
                HdiStatus = SHIM_HDMI_HandleOpMode(mode);
                if(HdiStatus != OK)
                {
                    ret_val = HdiStatus;
                    VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR,"SHIM_HDMI_HandleOpMode NORMAL returned %u", HdiStatus);
                }
            }

#endif /* SHIM_HDMI_SUPPORT */
#ifdef SHIM_DENC_SUPPORT
#ifdef SHIM_CONFIG_PORT_BLOCK
            if((g_SHIM_reservedPorts&SD_PORT_BIT)||(g_SHIM_reservedPorts&YPrPb_PORT_BIT))
#endif
            {
                HdiStatus = SHIMOperateDENC(mode);
                if(HdiStatus != OK)
                {
                    ret_val = HdiStatus;
                    VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR,"SHIMOperateDENC TURN_ON returned %u", HdiStatus);
                }
            }
#endif

#ifdef SHIM_VBI_SUPPORT
#ifdef SHIM_CONFIG_PORT_BLOCK
            if((g_SHIM_reservedPorts&SD_PORT_BIT)||(g_SHIM_reservedPorts&YPrPb_PORT_BIT))
#endif
            {
                HdiStatus = SHIMOperateVBI(mode);
                if(HdiStatus != OK)
                {
                    ret_val = HdiStatus;
                    VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR,"SHIMOperateVBI TURN_ON returned %u", HdiStatus);
                }
            }
#endif

            if((g_SHIM_reservedPorts&SD_PORT_BIT))
            {
                HdiStatus = SHIMOpenAllSDCinch();
                if(HdiStatus != OK)
                {
                    ret_val = HdiStatus;
                    VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR,"Open All Cinch failed %u", HdiStatus);
                }

            }
#ifdef SHIM_CONFIG_YUV_CINCH_SUPPORT
            if((g_SHIM_reservedPorts&YPrPb_PORT_BIT))
            {
                HdiStatus = SHIM_YUV_Cinch_Open();
                if(HdiStatus!=OK)
                {

                    VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR,"Open YUV Cinch failed %u", HdiStatus);
                }
            }
#endif

#ifdef SHIM_CONFIG_RFMOD_SUPPORT
            HdiStatus = ReMod_OperationMode(NORMAL_MODE);
            if(HdiStatus != OK)
            {
                ret_val = HdiStatus;
                VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR,"ReMod_OperationMode returned %u", HdiStatus);
            }
#endif
         break;

        case STANDBY_MODE:
        case SHUTDOWN_MODE:
	   case PASSIVE_STANDBY_MODE:

         /* Close All AV outlets opened */
            if((g_SHIM_reservedPorts&SD_PORT_BIT))
            {
                 HdiStatus=SHIMCloseAllSDCinch();
                 if(HdiStatus !=OK)
                 {
                    ret_val = HdiStatus;
                    VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR,"Closing of all cinches failed %u", HdiStatus);
                 }

            }
#ifdef SHIM_CONFIG_YUV_CINCH_SUPPORT
          if((g_SHIM_reservedPorts&YPrPb_PORT_BIT))
          {
              HdiStatus = SHIM_YUV_Cinch_Close();
              if(HdiStatus!=OK)
              {

                  VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR,"Close YUV Cinch failed %u", HdiStatus);
              }
          }
#endif


#ifdef SHIM_CONFIG_RFMOD_SUPPORT
            HdiStatus = ReMod_OperationMode(STANDBY_MODE);
            if(HdiStatus != OK)
            {
                ret_val = HdiStatus;
                VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR,"ReMod_OperationMode returned %u", HdiStatus);
            }
#endif

#ifdef SHIM_HDMI_SUPPORT
            HdiStatus = SHIM_HDMI_HandleOpMode(mode);
            if(HdiStatus != OK)
            {
                ret_val = HdiStatus;
                VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR,"SHIM_HDMI_HandleOpMode STANNDBYreturned %u", HdiStatus);
            }

#endif /* SHIM_HDMI_SUPPORT */


#ifdef SHIM_VBI_SUPPORT
            HdiStatus = SHIMOperateVBI(mode);
            if(HdiStatus != OK)
            {
                ret_val = HdiStatus;
                VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR,"SHIMOperateVBI TURN_ON returned %u", HdiStatus);
            }
#endif


 #ifdef SHIM_DENC_SUPPORT
            HdiStatus = SHIMOperateDENC(mode);
            if(HdiStatus != OK)
            {
                ret_val = HdiStatus;
                VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR,"SHIMOperateDENC TURN_OFF returned %u", HdiStatus);
            }
#endif
            break;
      default:
            /* Consider SHUTDOWN mode */
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR,"Invalid Mode of operation and Mode :%d",mode);
            HdiStatus = PARAMETER_ERROR;
            break;
    }

    /* REVISIT -Avoiding I/O Error in accessing outlet devices MSRAM */
    OSTimeDly(1);

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_INTERNAL_EXIT," Returned value HdiStatus=%u",HdiStatus);
    return HdiStatus;
}

/******************************************************************************
 * Function    :  VOGetDecoderOutputCapabilities
 * Description :  This API used to get decoder output capabilities
 * Inputs      :  pDecOpCaps   -> pointer to the structure to hold the decoder output capabilities
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/

HDI_STATUS VOGetDecoderOutputCapabilities(DECODER_OUTPUT_CAPABILITY *pDecOpCaps)
{
    VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_INTERNAL_ENTRY,"");

    /* REVISIT for Semaphore acquisition */
    *pDecOpCaps = g_SHIM_decOpCaps;

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_INTERNAL_EXIT,"");
    return OK;
}

/******************************************************************************
 * Function    :  GetHDStandard
 * Description :  This routine used to get the HD standard and DENC standard for the specified resolution and scan_mode
 * Inputs      :  pResolution  -> pointer to the structure, which has the resolution parameters
 *                scan_mode    -> indicates the mode of scan i.e Progressive or interlaced
 *                pDencStd     -> pointer to hold DENC standard
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/

static HDI_STATUS GetHDStandard( HD_RESOLUTION *pResolution,
                                 VIDEO_SCAN_MODE scan_mode,
                                 int32_t *pDencStd,
                                 SHIM_DISPLAY_RESOLUTION *disp_resolution
                               )
{
    HDI_STATUS HdiStatus = OK;

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_INTERNAL_ENTRY,"For horizontal=%u, vertical=%u, scan_rate=%u, scan_mode=%d",
                pResolution->horizontal, pResolution->vertical, pResolution->scan_rate, scan_mode);

    if (pResolution->vertical > 1080)
    {
        VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_INTERNAL_EXIT,"Denc Standard and display resolution not possible for Resolutions greater than 1080p");
        return HdiStatus;
    }


    if((pResolution->horizontal == 640) && (pResolution->vertical == 480) &&
         (pResolution->scan_rate == FREQ_60) && (scan_mode == PROGRESSIVE))
    {
        *pDencStd = DENC_VT_640x480_P_60;
        *disp_resolution = DISP_UNKNOWN_RESOLUTION;
    }
    else if((pResolution->horizontal == 720) && (pResolution->vertical == 480))
    {
        if(scan_mode == PROGRESSIVE)
        {
            if(pResolution->scan_rate == FREQ_30)
            {
                *pDencStd = DENC_VT_720x480_P_5994;
                *disp_resolution = DISP_720X480P_60Hz;
            }
            else if(pResolution->scan_rate == FREQ_5994)
            {
                *pDencStd = DENC_VT_720x480_P_5994;
                *disp_resolution = DISP_720X480P_60Hz;
            }
            else if(pResolution->scan_rate == FREQ_60)
            {
                *pDencStd = DENC_VT_720x480_P_60;
                *disp_resolution = DISP_720X480P_60Hz;
            }
            else
            {
                VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_DEBUG_HIGH,"720x480 no Scan Rate match");
                HdiStatus = HARDWARE_RESTRICTION;
            }
        }
        else if  (scan_mode == INTERLACED)
        {
            if(pResolution->scan_rate == FREQ_5994)
            {
                *pDencStd = DENC_VT_720x480_I_5994;
                *disp_resolution = DISP_720X480I_60Hz;
            }
            else if(pResolution->scan_rate == FREQ_60)
            {
                *pDencStd = DENC_VT_720x480_I_60;
                *disp_resolution = DISP_720X480I_60Hz;
            }
            else
            {
                VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_DEBUG_HIGH,"720x480 no sacn rate match");
                HdiStatus = HARDWARE_RESTRICTION;
            }
        }
        else
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_DEBUG_HIGH,"720x480 no sacn modematch");
            HdiStatus = HARDWARE_RESTRICTION;
        }
    }
    else if((pResolution->horizontal == 720) && (pResolution->vertical == 483) &&
         (pResolution->scan_rate == FREQ_5994) && (scan_mode == PROGRESSIVE))
    {
        *pDencStd = DENC_VT_720x483_P_5994;
        *disp_resolution = DISP_720X480P_60Hz;
    }
    else if((pResolution->horizontal == 720) && (pResolution->vertical == 576) &&
         (pResolution->scan_rate == FREQ_50))
    {
        if(scan_mode == PROGRESSIVE)
        {
            *pDencStd = DENC_VT_720x576_P_50;
            *disp_resolution = DISP_720X576P_50Hz;
        }
        else if(scan_mode == INTERLACED)
        {
            *pDencStd = DENC_VT_720x576_I_50;
            *disp_resolution = DISP_720X576I_50Hz;
        }
        else
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_DEBUG_HIGH,"720x576 no scan mode match");
            HdiStatus = HARDWARE_RESTRICTION;
        }
    }
    else if((pResolution->horizontal == 1280) && (pResolution->vertical == 720))
    {
        if(scan_mode == PROGRESSIVE)
        {
            switch(pResolution->scan_rate)
            {
                case FREQ_5994:
                    *pDencStd = DENC_VT_1280x720_P_5994;
                    *disp_resolution = DISP_1280X720P_60Hz;
                    break;
                case FREQ_2997:
                    *pDencStd = DENC_VT_1280x720_P_2997;
                    *disp_resolution = DISP_UNKNOWN_RESOLUTION;
                    break;
                case FREQ_2398:
                    *pDencStd = DENC_VT_1280x720_P_2398;
                    *disp_resolution = DISP_UNKNOWN_RESOLUTION;
                    break;
                case FREQ_60:
                    *pDencStd = DENC_VT_1280x720_P_60;
                    *disp_resolution = DISP_1280X720P_60Hz;
                    break;
                case FREQ_50:
                    *pDencStd = DENC_VT_1280x720_P_50;
                    *disp_resolution = DISP_1280X720P_50Hz;
                    break;
                case FREQ_30:
                    *pDencStd = DENC_VT_1280x720_P_30;
                    *disp_resolution = DISP_UNKNOWN_RESOLUTION;
                    break;
                case FREQ_25:
                    *pDencStd = DENC_VT_1280x720_P_25;
                    *disp_resolution = DISP_UNKNOWN_RESOLUTION;
                    break;
                case FREQ_24:
                    *pDencStd = DENC_VT_1280x720_P_24;
                    *disp_resolution = DISP_UNKNOWN_RESOLUTION;
                    break;
                default:
                    VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_DEBUG_HIGH,"1280x720 no frequency match");
                    HdiStatus = HARDWARE_RESTRICTION;
                    break;
            }
        }
        else
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_DEBUG_HIGH,"1280x720 no othermatch");
            HdiStatus = HARDWARE_RESTRICTION;
        }
    }
    else if((pResolution->horizontal == 1920) && (pResolution->vertical == 1080))
    {
        if(scan_mode == PROGRESSIVE)
        {
            *disp_resolution = DISP_UNKNOWN_RESOLUTION;
            switch(pResolution->scan_rate)
            {
                case FREQ_5994:
                    *pDencStd = DENC_VT_1920x1080_P_5994;

                    break;
                case FREQ_2997:
                    *pDencStd = DENC_VT_1920x1080_P_2997;
                    break;
                case FREQ_2398:
                    *pDencStd = DENC_VT_1920x1080_P_2398;
                    break;
                case FREQ_60:
                    *pDencStd = DENC_VT_1920x1080_P_60;
                    break;
                case FREQ_50:
                    *pDencStd = DENC_VT_1920x1080_P_50;
                    break;
                case FREQ_30:
                    *pDencStd = DENC_VT_1920x1080_P_30;
                    break;
                case FREQ_25:
                    *pDencStd = DENC_VT_1920x1080_P_25;
                    break;
                case FREQ_24:
                    *pDencStd = DENC_VT_1920x1080_P_24;
                    break;
                default:
                    VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_DEBUG_HIGH,"1920x1080 no frequency match");
                    HdiStatus = HARDWARE_RESTRICTION;
                    break;
            }
        }
        else if(scan_mode == INTERLACED)
        {
            switch(pResolution->scan_rate)
            {
                case FREQ_5994:
                    *pDencStd = DENC_VT_1920x1080_I_5994;
                    *disp_resolution = DISP_1920X1080I_60Hz;
                    break;
                case FREQ_60:
                    *pDencStd = DENC_VT_1920x1080_I_60;
                    *disp_resolution = DISP_1920X1080I_60Hz;
                    break;
                case FREQ_50:
                    *pDencStd = DENC_VT_1920x1080_I_50;
                    *disp_resolution = DISP_1920X1080I_50Hz;
                    break;
                default:
                    VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_DEBUG_HIGH,"1920x1080 no frequency match");
                    HdiStatus = HARDWARE_RESTRICTION;
                    break;
            }
        }
        else
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_DEBUG_HIGH,"1920x1080 no scan modematch");
            HdiStatus = HARDWARE_RESTRICTION;
        }
    }
    else
    {
        VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_DEBUG_HIGH,"GetHDStandard: other no  match");
        HdiStatus = HARDWARE_RESTRICTION;
    }

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_INTERNAL_EXIT," Returned value HdiStatus=%u",HdiStatus);
    return HdiStatus;
}




/******************/
/* HDTV Functions */
/******************/

/******************************************************************************
 * Function    :  HDIReserveHDPortXt
 * Description :  This routine enables Core to request the use of physical port
 * Inputs      :  decoder   -> decoder identifier
 *                port      -> port identifier
 *                reserve   -> Flag indicator whether port has to be reserved or released
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/

HDI_STATUS HDIReserveHDPortXt ( DEVICE_NO decoder,
                                AV_PORT port,
                                BOOLEAN reserve
                              )
{
    HDI_STATUS HdiStatus = OK;
    USHORT portBit;
    UBYTE  os_err;
    int ret_val;
#ifdef SHIM_CONFIG_PORT_BLOCK
    int idx=0;
#endif

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_INTERFACE_ENTRY,"For decoder=%d port=%d reserve=%d",decoder,port,reserve);
    do
    {
        if(!IS_BOOL(reserve))
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR," Parameter Error (reserve)");
            HdiStatus = PARAMETER_ERROR;
            break;
        }

        if(!IS_AV_PORT(port) || !IS_VALID_VIDEO_DECODER(decoder))
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR,"Parameter Error (Port/decoder)");
            HdiStatus = PARAMETER_ERROR;
            break;
        }

        portBit = AV_PORT_TO_BIT(port);

        if(!(g_SHIM_decOpCaps.capability & portBit))
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR,"The requested port is not available");
            HdiStatus =  HARDWARE_RESTRICTION;
            break;
        }

        OSSemPend(video_mod_sem,OS_NO_TIMEOUT,& os_err);
        if(os_err!=OS_NO_ERR)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR,"Failed to acquire semaphore");
            HdiStatus=NOT_OK;
            break;
        }

        if(reserve == TRUE)
        {
            switch(port)
            {

                case DVI:
                case HDMI:
#ifdef SHIM_HDMI_SUPPORT
                    HdiStatus = SHIM_HDMI_ReservePort(TRUE);
                    if ( HdiStatus != OK )
                    {
                        VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR," Failed to reserve HDMI port and returned = %u",HdiStatus);
                    }
                    else
                    {
                        g_SHIM_reservedPorts |= portBit;
                    }
#ifdef SHIM_HDCP_ALWAYS_ON
           HDIEnableHDCPXt(decoder,port);
#endif
#else
                    HdiStatus=HARDWARE_RESTRICTION;
#endif
                    break;

                case RGBHV:
#ifdef SHIM_DENC_SUPPORT
                     if ((SHIM_GetYPrPbPortConfiguration() != SHIM_NO_YUV_COMPONENT))
                    {
                        VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_WARNING,"required denc mode not suported for port=%d",port);
                        HdiStatus =NOT_OK;
                    }
                    else
                    {
                        g_SHIM_reservedPorts |= portBit;
                        HdiStatus = OK;
                    }
                    break;
#endif

                case YPrPb:
#ifdef SHIM_DENC_SUPPORT
                    if((SHIM_GetYPrPbPortConfiguration()!= SHIM_HD_YUV_COMPONENT))
                    {
                        VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_WARNING,"required denc mode not suported for port=%d",port);

                    }
                    if(f_operatingMode!=STANDBY_MODE)
                    {
#ifdef SHIM_CONFIG_YUV_CINCH_SUPPORT
                        HdiStatus=SHIM_YUV_Cinch_Open();
                        if(HdiStatus!=OK)
                        {
                           VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_WARNING,"Opening of YUV Cinch failed",port);
                        }
#endif
#ifdef SHIM_CONFIG_PORT_BLOCK /*Specific to StartTV */
                           if(g_SHIM_denc.fd!=-1)
                        {
                            if(g_SHIM_reservedPorts&SD_PORT_BIT)
                            {
                               HdiStatus=setupSuperDencConfig_Ex(DENC_HD_YUV_SD_CVBS);
                            }
                            else
                            {
                                HdiStatus=setupSuperDencConfig_Ex(DENC_HD_YUV);
                            }
                            if(HdiStatus!=OK)
                            {
                                VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_WARNING,"setupSuperDencConfig failed");
                            }
                        }
                        else
                        {
                            g_SHIM_denc.output_mode = DENC_HD_YUV;
                            HdiStatus = SHIM_DENC_Setup(DENC_DEVICE, &g_SHIM_denc);
                            if(HdiStatus != OK)
                            {
                                VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR,"Failed to setup DENC and returned %u", HdiStatus);
                            }
                            HdiStatus = SHIM_ConfigureVBIDevices();
                            if(HdiStatus != OK)
                            {
                                VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR,"Failed to open CVBS Cinch %u", HdiStatus);
                            }
                        }
#endif
                        VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_DEBUG_HIGH,"g_SHIM_denc.fdis %d",g_SHIM_denc.fd);
                    }
                    else
                    {
                        VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR,"STAND BY MODE");
                    }
                    g_SHIM_reservedPorts|= portBit;
#else
                    VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR,"DENC not supported,SHIM_DENC_SUPPORT macro not defined");
                    HdiStatus=HARDWARE_RESTRICTION;
#endif  /* SHIM_DENC_SUPPORT */
                    break;
                case SD:
#ifdef SHIM_DENC_SUPPORT
                   /*Fix me we need to take care if there is only one blender
                     and requirement is both for hd and sd*/

                    HdiStatus = SHIMOpenAllSDCinch();
                    if(HdiStatus != OK)
                    {
                        ret_val = HdiStatus;
                        VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR,"Open All Cinch failed %u", HdiStatus);
                    }
#ifdef SHIM_CONFIG_PORT_BLOCK /*Specific to StartTV */

                    if (g_SHIM_denc.fd!=-1)
                    {
                        if(g_SHIM_reservedPorts&YPrPb_PORT_BIT)
                        {
                            HdiStatus=setupSuperDencConfig_Ex(DENC_HD_YUV_SD_CVBS);
                            if(HdiStatus != OK)
                               {
                                  VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR,"setupSuperDencConfig failed %u", HdiStatus);
                              }
                        }
                        else
                        {
                            HdiStatus=setupSuperDencConfig_Ex(DENC_SD_CVBS);
                            if(HdiStatus != OK)
                               {
                                  VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR,"setupSuperDencConfig failed %u", HdiStatus);
                              }
                        }
                    }
                    else
                    {
                        g_SHIM_denc.output_mode = DENC_SD_CVBS;
                        HdiStatus = SHIM_DENC_Setup(DENC_DEVICE, &g_SHIM_denc);
                        if(HdiStatus != OK)
                        {
                            VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR,"Failed to setup DENC and returned %u", HdiStatus);
                        }
                        HdiStatus = SHIM_ConfigureVBIDevices();
                        if(HdiStatus != OK)
                        {
                            VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR,"Failed to open CVBS Cinch %u", HdiStatus);
                        }
                    }

#endif
                    g_SHIM_reservedPorts |= portBit;
                    HdiStatus = OK;
#else
                    HdiStatus=HARDWARE_RESTRICTION;
#endif /* SHIM_DENC_SUPPORT */
                    break;

                default:
                    HdiStatus = PARAMETER_ERROR;
                    break;
            }
        }
        else
        {
            switch(port)
            {

                case DVI:
                case HDMI:
#ifdef SHIM_HDMI_SUPPORT
                    HdiStatus = SHIM_HDMI_ReservePort(reserve);
                    if ( HdiStatus != OK )
                    {
                        VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR," Failed to release HDMI port and returned = %u",HdiStatus);
                    }
                    else
                    {
                        g_SHIM_reservedPorts &= ~portBit;
                    }
#else
                    HdiStatus=HARDWARE_RESTRICTION;
#endif /* SHIM_HDMI_SUPPORT */
                    break;
                case RGBHV:
                      HdiStatus =OK;
                    g_SHIM_reservedPorts &= ~portBit;
                    break;
                case YPrPb:
#ifdef SHIM_DENC_SUPPORT

#ifdef SHIM_CONFIG_YUV_CINCH_SUPPORT

                    HdiStatus=SHIM_YUV_Cinch_Close();
                    if(HdiStatus!=OK)
                    {
                        VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_WARNING,"Opening of YUV Cinch failed",port);
                    }
 #endif
 #ifdef SHIM_CONFIG_PORT_BLOCK /*Specific to StartTV */
                    if(g_SHIM_reservedPorts&SD_PORT_BIT)
                    {
                        HdiStatus=setupSuperDencConfig_Ex(DENC_SD_CVBS);
                        if(HdiStatus!=OK)
                        {
                            VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_WARNING,"setupSuperDencConfig failed");
                        }
                    }
                    else
                    {
                        for (idx=0;idx<MAX_NO_VBI_DEVICES;idx++  )
                        {
                            /*In case of the two vbi device present Considering 1 as vbi device connected to HD denc*/
                            HdiStatus =  SHIM_CloseVBIDevice(idx);
                            if(HdiStatus !=OK)
                            {
                               VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR,"Failed to close VBI Device");
                            }
                        }
                        if(g_SHIM_denc.fd != -1)
                        {
                            g_SHIM_denc.denc_state = DENC_CLOSED;
                            close(g_SHIM_denc.fd);
                            g_SHIM_denc.fd = -1;
                            HdiStatus = OK;
                        }

                    }

#endif
                    g_SHIM_reservedPorts &= ~portBit;
                    break;
#else
                    HdiStatus=HARDWARE_RESTRICTION;
#endif  /* SHIM_DENC_SUPPORT */
                    break;
                case SD:
#ifdef SHIM_DENC_SUPPORT
                    HdiStatus = SHIMCloseAllSDCinch();
                    if(HdiStatus != OK)
                    {
                        ret_val = HdiStatus;
                        VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR,"Failed to close All Cinches %u", HdiStatus);
                    }
#ifdef SHIM_CONFIG_PORT_BLOCK /*Specific to StartTV */
                    if (g_SHIM_reservedPorts & YPrPb_PORT_BIT)
                    {
                        HdiStatus=setupSuperDencConfig_Ex(DENC_HD_YUV);
                        if(HdiStatus!=OK)
                        {
                            VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_WARNING,"setupSuperDencConfig failed");
                        }
                    }
                    else
                    {
                        for (idx=0;idx<MAX_NO_VBI_DEVICES;idx++  )
                        {
                            /*In case of the two vbi device present Considering 1 as vbi device connected to HD denc*/
                            HdiStatus =  SHIM_CloseVBIDevice(idx);
                            if(HdiStatus !=OK)
                            {
                               VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR,"Failed to close VBI Device");
                            }
                        }
                        if(g_SHIM_denc.fd != -1)
                        {
                            g_SHIM_denc.denc_state = DENC_CLOSED;
                            close(g_SHIM_denc.fd);
                            g_SHIM_denc.fd = -1;
                            HdiStatus = OK;
                        }
                    }

#endif
                    g_SHIM_reservedPorts &= ~portBit;
#else
                    HdiStatus=HARDWARE_RESTRICTION;
#endif /* SHIM_DENC_SUPPORT */
                    break;
                default:
                    HdiStatus = PARAMETER_ERROR;
                    break;
            }
        }
        OSSemPost(video_mod_sem);
    }while(FALSE);

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_INTERFACE_EXIT,"Returned value HdiStatus=%u",HdiStatus);
    return HdiStatus;
}

/******************************************************************************
 * Function    :  HDISHIMEnableVideoport
 * Description :  This API enables the Core to enable and disble Belnder
 * Inputs      :  port       -> Intended physical output
 *                Boolean  -> enable/disable
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
HDI_STATUS HDISHIMEnableVideoport (AV_PORT port,BOOLEAN enable)
{
    uint8_t blender_id;
    HDI_STATUS HdiStatus = NOT_OK;

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_INTERFACE_ENTRY,"For port %d, enable=%d", port, enable);

    switch(port)
    {
        case HDMI:
            HdiStatus = SHIM_BLENDER_GetHDBlenderID(&blender_id);
        break;
        case SD:
            HdiStatus = SHIM_BLENDER_GetSDBlenderID(&blender_id);
        break;
        default:
            HdiStatus = PARAMETER_ERROR;
        break;
    }
    if(HdiStatus == OK)
    {
        HdiStatus = VoEnableBlenderConnections(blender_id,enable);
    }
    VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_INTERFACE_EXIT,"Returned value HdiStatus=%u",HdiStatus);
    return HdiStatus;
}

/******************************************************************************
 * Function    :  HDISetHDResolutionXt
 * Description :  This API enables the Core to set the output resolution of physical output
 * Inputs      :  decoder    -> decoder identifier
 *                port       -> Intended physical output
 *                resolution -> pointer to the structure contains resolution information like Horizontal and vertical pixels,scan rate.
 *                scan_mode  -> video scan mode (interlaced or progressive)
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/

HDI_STATUS HDISetHDResolutionXt ( DEVICE_NO decoder,
                                  AV_PORT port,
                                  HD_RESOLUTION *resolution,
                                  VIDEO_SCAN_MODE scan_mode
                                )
{
    HDI_STATUS HdiStatus = NOT_OK;
    uint32_t  dencStd = -1;

    Dimension canvasDimension;
    uint8_t blender_id,viewport;
    UBYTE err;
    SHIM_SCAN_PARAM scan_param;


    SHIM_DISPLAY_RESOLUTION disp_resolution = DISP_UNKNOWN_RESOLUTION;

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_INTERFACE_ENTRY,"For port %d, horizontal=%u, vertical=%u, scan_rate=%u", port, resolution->horizontal, resolution->vertical, resolution->scan_rate);
    do
    {
        if( !IS_VALID_VIDEO_DECODER(decoder) || !IS_AV_PORT(port) )
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR,"Decoder or port Parameter Error");
            HdiStatus = PARAMETER_ERROR;
            break;
        }

        if (port == SD)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR,"Trying to set resolution on SD Port");
            break;
        }
        if(resolution == NULL)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR,"resolution Parameter Error");
            HdiStatus = PARAMETER_ERROR;
            break;
        }
        if((scan_mode != PROGRESSIVE) && (scan_mode !=INTERLACED))
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR,"Scan mode Parameter Error");
            HdiStatus = PARAMETER_ERROR;
            break;
        }

        /* insert CDI stuff here */

        if(!(g_SHIM_reservedPorts & AV_PORT_TO_BIT(port)))
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR,"requested port is not reserved");
            HdiStatus = PORT_ERROR;
            break;
        }


        /* Convert the resolution and scan_mode into HD_STANDARD_* */
        HdiStatus = GetHDStandard(resolution, scan_mode, (int32_t *)&dencStd,&disp_resolution);
        if(HdiStatus != OK)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR," Failed to get HDStandard returned %u", HdiStatus);
            break;
        }

        HdiStatus = SHIM_BLENDER_GetHDBlenderID(&blender_id);
        if(HdiStatus !=OK)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"Failed to get HD Blender Id");
            break;
        }




        scan_param.scan_rate = resolution->scan_rate;
        scan_param.scan_mode = scan_mode;

        switch(port)
        {

            case DVI:
            case HDMI:
#ifdef SHIM_HDMI_SUPPORT

                /* Resolution changes works when Blender dimension configured before configuring HDMI */
                canvasDimension.width = resolution->horizontal;
                canvasDimension.height = resolution->vertical;

                HdiStatus = VoBlenderSetCanvasDimensions(blender_id, &canvasDimension,&scan_param);
                if(HdiStatus != OK)
                {
                    VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR," Failed to set Blender Canvas Dimensions returned %u", HdiStatus);
                    HdiStatus = NOT_OK;
                    break;
                }

                HdiStatus = SHIM_HDMI_SetHDResolution(resolution, scan_mode);
                if(HdiStatus != OK)
                {
                    VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR," Failed to set HDMI resolution and returned %u", HdiStatus);
                    HdiStatus = NOT_OK;
                }
#else
                HdiStatus=PORT_ERROR;
#endif  /* SHIM_HDMI_SUPPORT */
                break;
            case YPrPb:
#ifdef SHIM_DENC_SUPPORT
                HdiStatus = SHIM_DencConfigureHDInputIndex(dencStd,disp_resolution);
                if (HdiStatus != OK)
                {
                    VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR," Failed to set HD resolution on denc %u", HdiStatus);
                    HdiStatus = NOT_OK;
                }
#else
                HdiStatus=PORT_ERROR;
#endif /* SHIM_DENC_SUPPORT */
                break;
            case SD:
#ifdef SHIM_DENC_SUPPORT
            //HDISetVideoStandard will be used for this

#else
                HdiStatus=PORT_ERROR;
#endif
                break;

            default:
                HdiStatus = PARAMETER_ERROR;
                break;
        }

        if(HdiStatus == OK)
        {
            if(port != YPrPb
#ifdef SHIM_CONFIG_DENC_CONFIG_MODE
               || (SHIM_GetYPrPbPortConfiguration() == SHIM_HD_YUV_COMPONENT)
#endif
               )
            {
                canvasDimension.width = resolution->horizontal;
                canvasDimension.height = resolution->vertical;

                HdiStatus = VoBlenderSetCanvasDimensions(blender_id, &canvasDimension,&scan_param);
                if(HdiStatus != OK)
                {
                    VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR," Failed to set Blender Canvas Dimensions returned %u", HdiStatus);
                    HdiStatus = NOT_OK;
                    break;
                }

                HdiStatus = SHIM_VIEWPORT_GetHDViewportID(decoder, &viewport);

                if(HdiStatus==OK)
                {
                    OSSemPend(g_SHIM_viewports[viewport].viewport_sem,OS_NO_TIMEOUT,&err);
                    if(err!=OS_NO_ERR)
                    {
                        VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"Failed to acquire semaphore for viewport %d",viewport);
                        HdiStatus=NOT_OK;
                        break;
                    }

                    HdiStatus=SHIM_VIEWPORT_ReconfigureWindows(decoder, viewport);

                    if(HdiStatus!=OK)
                    {
                            VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,LOG_ERROR,"SHIM_OutputWindowReconfigure Failed for viewport  :%d ", viewport);
                    }
                    OSSemPost(g_SHIM_viewports[viewport].viewport_sem);
                }
                else
                {
                    VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR,"SHIM_VIEWPORT_GetHDViewportID Failed for viewport  :%d ", viewport);
                    HdiStatus=NOT_OK;
                    break;
                }
#ifdef SHIM_DENC_SUPPORT
                OSSemPend(video_mod_sem,OS_NO_TIMEOUT,&err);
                if(err!=OS_NO_ERR)
                {
                    VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR,"Failed to acquire semaphore");
                    HdiStatus=NOT_OK;
                    break;
                }
                g_SHIM_denc.hd_inputConfig.videoTiming = dencStd;

                OSSemPost(video_mod_sem);
#endif /* SHIM_DENC_SUPPORT */
            }

        }


    }while(FALSE);



    VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_INTERFACE_EXIT,"Returned value HdiStatus=%u",HdiStatus);
    return HdiStatus;
}


/******************************************************************************
 * Function    :  HDIGetHDVideoStatusXt
 * Description :  This routine enables the core to obtain the status and information about High Definition video decoding and output.
 * Inputs      :  decoder      -> decoder device identifier
 *                port         -> physical output identifier
 *                resolution   -> pointer to the structure contains resolution information like Horizontal and vertical pixels,scan rate.
 *                aspect_ratio -> pointer to structure to copy Aspect ratio information
 *                scan_mode    -> pointer to structure to copy video scan mode (interlaced or progressive)
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/

HDI_STATUS HDIGetHDVideoStatusXt ( DEVICE_NO decoder,
      AV_PORT port,
      HD_RESOLUTION *resolution,
      ASPECT_RATIOS *aspect_ratio,
      VIDEO_SCAN_MODE *scan_mode
      )
{
    HDI_STATUS HdiStatus = OK;
    VIDEO_STATUS pVideoStatus;
    VIDEO_HDR_PARAMS hdr_params;
    UBYTE err;

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_INTERFACE_ENTRY,"For port %d",port);

    do
    {
#if defined(SHIM_HDMI_SUPPORT)
        HdiStatus = FEATURE_NOT_SUPPORTED;
        break;
#endif /* SHIM_HDMI_SUPPORT */

        if(!IS_AV_PORT(port) || !IS_VALID_VIDEO_DECODER(decoder))
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR," Decoder parameter error");
            HdiStatus = PARAMETER_ERROR;
            break;
        }

        if((resolution == NULL) || (aspect_ratio == NULL) || (scan_mode == NULL))
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR,"parameter error");
            HdiStatus = PARAMETER_ERROR;
            break;
        }

      /* insert CDI stuff here */

        if(!(g_SHIM_reservedPorts & AV_PORT_TO_BIT(port)))
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR,"requested port is not reserved");
            HdiStatus = PORT_ERROR;
            break;
        }
        OSSemPend(video_mod_sem,OS_NO_TIMEOUT,&err);
        if(err!=OS_NO_ERR)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR,"Failed to acquire semaphore");
            HdiStatus=NOT_OK;
            break;
        }
        HdiStatus=GetVideoStatus(decoder, & pVideoStatus,scan_mode, &hdr_params);
        if(HdiStatus==OK)
        {
            if(pVideoStatus.horz_size==0)
            {
                /*Set the default to make core happy
                this is the case for the begining*/
                resolution->horizontal=MAX_HD_RESOLUTION_WIDTH;
            }
            if(pVideoStatus.vert_size==0)
            {
                resolution->vertical=MAX_HD_RESOLUTION_HEIGHT;
            }

            resolution->scan_rate=pVideoStatus.frame_rate;   /*Is it the frame scan rate*/
            *aspect_ratio=pVideoStatus.pel_aspect_ratio;
        }
        OSSemPost(video_mod_sem);
    }while(FALSE);

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_INTERFACE_EXIT,"Returned value HdiStatus=%u",HdiStatus);
    return HdiStatus;
}

/******************************************************************************
 * Function    :  HDISetHDConstrainedImageSize -->This API is obslete and replaced by HDISetHDConstrainedImageSizeXt()if CIT feature is enabled
 * Description :  This routine is used to set the maximum number of pixels for Constrained Image.
 * Inputs      :  horizontal  -> maximum number of horizontal pixels
 *                vertical    -> maximum number of vertical pixels
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/

HDI_STATUS HDISetHDConstrainedImageSize( USHORT horizontal,
      USHORT vertical
      )
{
    UBYTE err;
    uint8_t blender;
    HDI_STATUS HdiStatus = OK;

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_INTERFACE_ENTRY,"For horizontal :%u and vertical :%u",horizontal,vertical);

    do
    {
        HdiStatus = SHIM_BLENDER_GetHDBlenderID(&blender);/*get HD blender id for digitalports*/
        if(HdiStatus!=OK)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR,"SHIM_BLENDER_GetHDBlenderID failed");
            HdiStatus=NOT_OK;
            break;
        }
        if((horizontal > g_SHIM_blenders[blender].dimension.width)||(vertical > g_SHIM_blenders[blender].dimension.height))
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR,"parameter error");
            HdiStatus = PARAMETER_ERROR;
            break;
        }

        OSSemPend(video_mod_sem,OS_NO_TIMEOUT,&err);
        if(err!=OS_NO_ERR)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR,"Failed to acquire semaphore");
            HdiStatus=NOT_OK;
            break;
        }
        g_constrainResolution[blender].horizontal = horizontal;/*filling the horizontal and vertical pixel values based on the blender on which they are to be applied*/
        g_constrainResolution[blender].vertical = vertical;
        err=(UBYTE) OSSemPost(video_mod_sem);
        if (err!=OS_NO_ERR)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR,"OSSemPost failed");
            HdiStatus= NOT_OK;
        }
    }while(FALSE);
    VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_INTERFACE_EXIT,"");
    return OK;
}
/******************************************************************************
 * Function    :  HDISetHDConstrainedImageSizeXt
 * Description :  This routine is used to set the maximum number of pixels for Constrained Image on a particular port.
 * Inputs      :  decoder -> decoder number
 *                port    -> port number on which image should be constrained
 *                horizontal  -> maximum number of horizontal pixels
 *                vertical    -> maximum number of vertical pixels

 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
                  FEATURE_NOT_SUPPORTED for SD and RGB ports
 ******************************************************************************/

HDI_STATUS HDISetHDConstrainedImageSizeXt( DEVICE_NO decoder,AV_PORT port,USHORT horizontal,
      USHORT vertical
      )
{
    UBYTE err;
    uint8_t blender;
    HDI_STATUS HdiStatus = OK;

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_INTERFACE_ENTRY,"decoder=%d,port no=%d, horizontal :%u and vertical :%u",decoder,port,horizontal,vertical);
    do
    {
        if( !IS_VALID_VIDEO_DECODER(decoder) || !IS_AV_PORT(port))
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR,"Decoder or port Parameter Error");
            HdiStatus = PARAMETER_ERROR;
            break;
        }
        OSSemPend(video_mod_sem,OS_NO_TIMEOUT,&err);
        if(err!=OS_NO_ERR)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR,"Failed to acquire semaphore");
            HdiStatus=NOT_OK;
            break;
        }
        if(port==SD || port==RGBHV)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR,"invalid ports for setting image constrain");
            HdiStatus=FEATURE_NOT_SUPPORTED;
        }
        else if(port==YPrPb)
        {
#ifdef SHIM_CONFIG_DENC_CONFIG_MODE
            if ((SHIM_CONFIG_DENC_CONFIG_MODE==DENC_SD_RGB_YC_CVBS) || (SHIM_CONFIG_DENC_CONFIG_MODE==DENC_SD_RGB_CVBS))
            {
                VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR,"component port not available");
                HdiStatus=NOT_OK;
            }
            else
            {
              if(SHIM_CONFIG_DENC_CONFIG_MODE==DENC_HD_YUV_SD_CVBS_YC || SHIM_CONFIG_DENC_CONFIG_MODE==DENC_HD_YUV_SD_CVBS)
                {
                    VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_DEBUG_MED,"component port on HD, but querying for SD blender since video should be constrained on analog ports");
                }
            /*since we need to disable all analog ports on CIT enable, so querying for SD blender ID*/
                HdiStatus = SHIM_BLENDER_GetSDBlenderID(&blender);/*get SD blender id for analog ports*/
                if(HdiStatus!=OK)
                {
                    VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR,"SHIM_BLENDER_GetSDBlenderID failed");
                }
                else
                {
                    if((horizontal > g_SHIM_blenders[blender].dimension.width)||(vertical > g_SHIM_blenders[blender].dimension.height))
                    {
                        VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR,"parameter error");
                        HdiStatus = PARAMETER_ERROR;
                    }
                }
            }

#else
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_DEBUG_MED," Since denc is not present returning FEATURE_NOT_SUPPORTED for YPbPr port ");
            HdiStatus=FEATURE_NOT_SUPPORTED;

#endif /* SHIM_CONFIG_DENC_CONFIG_MODE */
        }
        else
        {
            /*enter here when port is HDMI/DVI*/
            HdiStatus = SHIM_BLENDER_GetHDBlenderID(&blender);/*get HD blender id for digitalports*/
            if(HdiStatus!=OK)
            {
                VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR,"SHIM_BLENDER_GetHDBlenderID failed");
            }
            else
            {
                if((horizontal > g_SHIM_blenders[blender].dimension.width)||(vertical > g_SHIM_blenders[blender].dimension.height))
                {
                    VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR,"parameter error");
                    HdiStatus = PARAMETER_ERROR;
                }
            }
        }

        if(HdiStatus==OK)
        {
            g_constrainResolution[blender].horizontal = horizontal;/*filling the horizontal and vertical pixel values based on the blender on which they are to be applied*/
            g_constrainResolution[blender].vertical = vertical;
        }
        err=(UBYTE)OSSemPost(video_mod_sem);
        if (err!=OS_NO_ERR)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR,"OSSemPost failed");
            HdiStatus= NOT_OK;
        }
    }while(FALSE);

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_INTERFACE_EXIT,"HdiStatus=%d",HdiStatus);
    return HdiStatus;
}

/******************************************************************************
 * Function    :  HDIConstrainHDImageSizeXt
 * Description :  This routine signals the drivers to constrain the image size
 * Inputs      :  decoder        -> decoder device identifier
 *                port           -> physical output identifier
 *                constrain      -> Flag to indicate whether the Image should be constrained
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/

HDI_STATUS HDIConstrainHDImageSizeXt( DEVICE_NO decoder,
      AV_PORT port,
      BOOLEAN constrain
      )
{
    HDI_STATUS HdiStatus = OK;
    uint8_t blender ,viewport;

    /* TBD - The SHIM Configuration shall be enabled once the scenarios pertaining to CIT is frozen */
#ifdef SHIM_CONFIG_DENC_CONFIG_MODE_CHANGE_ON_CIT
    BOOLEAN isScartReconfigureNeeded=FALSE;/*flag to indicate if scart reconfiguration is needed after denc reconfiguration*/
#endif
    VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_INTERFACE_ENTRY,"For decoder :%d, port [%d] constrain=%d",decoder,port,constrain);
    do
    {
        if( !IS_VALID_VIDEO_DECODER(decoder) || !IS_AV_PORT(port))
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR,"Decoder or port Parameter Error");
            HdiStatus = PARAMETER_ERROR;
            break;
        }
        if(!IS_BOOL(constrain))
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR,"constrain parameter error");
            HdiStatus = PARAMETER_ERROR;
            break;
        }
#ifdef SHIM_CONFIG_DENC_CONFIG_MODE
        if((port != YPrPb) && !(g_SHIM_reservedPorts & AV_PORT_TO_BIT(port)))
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR,"Requested port is not reserved");
            HdiStatus = PORT_ERROR;
            break;
        }
        else if((port == YPrPb) && ((SHIM_CONFIG_DENC_CONFIG_MODE ==DENC_SD_RGB_YC_CVBS) || (SHIM_CONFIG_DENC_CONFIG_MODE == DENC_SD_RGB_CVBS)))
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR,"YPrPb port not configured to proper DENC mode");
            HdiStatus = PORT_ERROR;
            break;
        }
        else
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_DEBUG_MED,"supported output mode =%d",g_SHIM_denc.output_mode);
        }
#endif /* SHIM_CONFIG_DENC_CONFIG_MODE */
        if(port == SD || port==RGBHV)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR,"This feature is not supported for SD outputs");
            HdiStatus = FEATURE_NOT_SUPPORTED;
            break;
        }
        else if (port == YPrPb)
        {
#ifdef SHIM_CONFIG_DENC_CONFIG_MODE
            if(constrain)
            {

#ifdef SHIM_CONFIG_DENC_CONFIG_MODE_CHANGE_ON_CIT
                g_SHIM_denc.b_is_cit_set = TRUE;   /* This flag has to be set before invoking setupSuperDencConfig () */
                VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_DEBUG_MED,"CIT bit Enabled. So Constrain the Image");

                if (g_SHIM_denc.output_mode == DENC_HD_YUV_SD_CVBS_YC)
                {
                    HdiStatus = setupSuperDencConfig(DENC_SD_YUV_CVBS_YC);
                    isScartReconfigureNeeded=TRUE;
                }
                else if(g_SHIM_denc.output_mode == DENC_HD_YUV_SD_CVBS)
                {
                    HdiStatus = setupSuperDencConfig(DENC_SD_YUV_CVBS);
                    isScartReconfigureNeeded=TRUE;
                }
                else
                {
                    VIDEOOUT_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_DEBUG_HIGH,"DENC already on SD so no need to reconfigure it");
                }

                if(HdiStatus !=OK)
                {
                    VIDEOOUT_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_ERROR,"Failed to Set the Denc Configuration");
                    break;
                }
                if(isScartReconfigureNeeded)
                {
                    HdiStatus=SHIM_ReconfigureScartVideoformat();
                    if(HdiStatus !=OK)
                    {
                        VIDEOOUT_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_ERROR," scart  ReConfiguration failed");
                        break;
                    }
                    else
                    {
                        isScartReconfigureNeeded=FALSE;
                    }
                 }
#endif  /* SHIM_CONFIG_DENC_CONFIG_MODE_CHANGE_ON_CIT */
                HdiStatus = SHIM_VIEWPORT_GetSDViewportID(decoder, &viewport);
                if(HdiStatus !=OK)
                {
                    VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"Failed to get SD Viewport  Id");
                    break;
                }
                HdiStatus = SHIM_BLENDER_GetSDBlenderID(&blender);
                if(HdiStatus !=OK)
                {
                    VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"Failed to get SD Blender Id");
                    break;
                }

                HdiStatus= SHIM_ConstrainImageSize(decoder, constrain,viewport,blender);
                if(HdiStatus==OK)
                {
                    VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_DEBUG_MED,"SHIM_ConstrainImageSize successful for blender %d",blender);
                }
                else
                {
                    VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR,"SHIM_ConstrainImageSize failed for blender %d",blender);
                    break;
                }
            }
            else
            {
#ifdef SHIM_CONFIG_DENC_CONFIG_MODE_CHANGE_ON_CIT
                g_SHIM_denc.b_is_cit_set = FALSE;
                if (SHIM_GetYPrPbPortConfiguration () !=SHIM_SD_YUV_COMPONENT)
                {
                    if(SHIM_CONFIG_DENC_CONFIG_MODE==DENC_HD_YUV_SD_CVBS_YC)
                    {
                        HdiStatus = setupSuperDencConfig(DENC_HD_YUV_SD_CVBS_YC);
                        isScartReconfigureNeeded=TRUE;
                    }
                    else if(SHIM_CONFIG_DENC_CONFIG_MODE==DENC_HD_YUV_SD_CVBS)
                    {
                        HdiStatus = setupSuperDencConfig(DENC_HD_YUV_SD_CVBS);
                        isScartReconfigureNeeded=TRUE;
                    }
                    else
                    {
                        VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_DEBUG_MED,"no need to reconfigure the DENC since the configuration is SD");
                    }

                    if(HdiStatus !=OK)
                    {
                        VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"Failed to Set the Denc Configuration");
                        break;
                    }
                }
                else
                {
                    VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_DEBUG_HIGH,"Settings not applied. Current mode is : %d", g_SHIM_denc.output_mode);
                }

                if(isScartReconfigureNeeded)
                {
                    HdiStatus=SHIM_ReconfigureScartVideoformat();
                    if(HdiStatus !=OK)
                    {
                        VIDEOOUT_DBG(FEATURE_DENC_CONFIG,SHIM_LOG_ERROR," scart  ReConfiguration failed");
                        break;
                    }
                    else
                    {
                        isScartReconfigureNeeded=FALSE;
                    }
                }
#endif  /* SHIM_CONFIG_DENC_CONFIG_MODE_CHANGE_ON_CIT */
                VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_DEBUG_HIGH,"CIT Disabled.");
                HdiStatus = SHIM_VIEWPORT_GetSDViewportID(decoder, &viewport);
                if(HdiStatus !=OK)
                {
                    VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"Failed to get SD Viewport  Id");
                    break;
                }
                HdiStatus = SHIM_BLENDER_GetSDBlenderID(&blender);
                if(HdiStatus !=OK)
                {
                    VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"Failed to get SD Blender Id");
                    break;
                }

                HdiStatus= SHIM_ConstrainImageSize(decoder, constrain,viewport,blender);
                if(HdiStatus==OK)
                {
                    VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_DEBUG_HIGH,"SHIM_ConstrainImageSize successful for blender %d",blender);
                }
                else
                {
                    VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR,"SHIM_ConstrainImageSize failed for blender %d",blender);
                    break;
                }
            }
#endif /* SHIM_CONFIG_DENC_CONFIG_MODE  */
        }/*port==YPrPb*/

        else
        {
            HdiStatus = SHIM_VIEWPORT_GetHDViewportID(decoder, &viewport);
            if(HdiStatus !=OK)
            {
                VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"Failed to get HD Viewport  Id");
                break;
            }
            HdiStatus = SHIM_BLENDER_GetHDBlenderID(&blender);
            if(HdiStatus !=OK)
            {
                VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"Failed to get HD Blender Id");
                break;
            }

            HdiStatus=SHIM_ConstrainImageSize(decoder, constrain,viewport,blender);
            if(HdiStatus==OK)
            {
                VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_DEBUG_HIGH,"SHIM_ConstrainImageSize successful for blender %d",blender);
            }
            else
            {
                VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR,"SHIM_ConstrainImageSize failed for blender %d",blender);
            }
        }
   }while(FALSE);

   VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_INTERFACE_EXIT,"Returned value HdiStatus=%u",HdiStatus);
   return HdiStatus;

}
/******************************************************************************
 * Function    :  SHIM_ConstrainImageSize
 * Description :  This routine signals the drivers to constrain the image size on SD/HD based on blender device passed
 * Inputs      :  constrain -> Flag to indicate whether the Image should be constrained
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
HDI_STATUS SHIM_ConstrainImageSize(DEVICE_NO decoder,BOOLEAN constrain,uint8_t viewport,uint8_t blender)
{
    HDI_STATUS HdiStatus=OK;

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_INTERNAL_ENTRY,"constrain=%d",constrain);
    do
    {
        if ((g_constrainResolution[blender].horizontal != 0) && (g_constrainResolution[blender].vertical != 0))
        {
            HdiStatus = SHIM_VIEWPORT_SetConstrainImageWindow(decoder,viewport,blender,constrain);
            if(HdiStatus !=OK)
            {
                VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR,"Failed to set ConstrainImageWindow");
                HdiStatus = NOT_OK;
            }

            if(g_SHIM_blenders[blender].usBlender_Flags & VIDEO_BLANKED)
            {
                VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_DEBUG_MED," blender %d ",blender);
                g_SHIM_blenders[blender].pzlist[g_SHIM_viewports[viewport].zlist_position]=g_SHIM_viewports[viewport].videoBlankConstrainViewport;
                setBlenderZLists(blender, g_SHIM_blenders[blender].pzlist);
                g_SHIM_blenders[blender].usBlender_Flags &= (~VIDEO_BLANKED);
            }
        }
            /* If Constrained image size is NOT set means Blank the video */
        else
        {
            if(constrain)
            {
                if(g_SHIM_blenders[blender].usBlender_Flags & VIDEO_BLANKED)
                {
                    VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR,"video already blanked for blender[%d]",blender);
                    break;
                }
                /* On SD blender if image constraint is on to Blank the video don't enable Video */
                g_SHIM_viewports[viewport].videoBlankConstrainViewport =g_SHIM_blenders[blender].pzlist[g_SHIM_viewports[viewport].zlist_position];
                g_SHIM_blenders[blender].pzlist[g_SHIM_viewports[viewport].zlist_position]=BLENDER_ZLIST_ENTRY_NULL;

                setBlenderZLists(blender, g_SHIM_blenders[blender].pzlist);

                g_SHIM_blenders[blender].usBlender_Flags |= VIDEO_BLANKED;
            }
            else
            {
                VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_DEBUG_MED," Enable Video");
                if(blender==SD_BLENDER)
                {
                    if(!(g_SHIM_blenders[blender].usBlender_Flags & VIDEO_BLANKED))
                    {
                        VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR,"video already unblanked for blender[%d]",blender);
                        break;
                    }
                    if(g_SHIM_blenders[blender].usBlender_Flags & VIDEO_CONSTRAINED)
                    {
                        VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_DEBUG_HIGH," image constrained for blender %d :%d",blender);
                        HdiStatus = SHIM_VIEWPORT_SetConstrainImageWindow(decoder,viewport,blender,constrain);
                        if(HdiStatus !=OK)
                        {
                            VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR,"Failed to set ConstrainImageWindow for SD");
                            HdiStatus = NOT_OK;
                        }
                    }

                    g_SHIM_blenders[blender].pzlist[g_SHIM_viewports[viewport].zlist_position]=g_SHIM_viewports[viewport].videoBlankConstrainViewport;

                    setBlenderZLists(blender, g_SHIM_blenders[blender].pzlist);
                    g_SHIM_blenders[blender].usBlender_Flags &= (~VIDEO_BLANKED);
                }
                else if(!SHIM_HDMI_Get_StandByMode_Status())
                {
                    if(!(g_SHIM_blenders[blender].usBlender_Flags & VIDEO_BLANKED))
                    {
                        VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR,"video already unblanked for blender[%d]",blender);
                        break;
                    }
                    if(g_SHIM_blenders[blender].usBlender_Flags & VIDEO_CONSTRAINED)
                    {
                        HdiStatus = SHIM_VIEWPORT_SetConstrainImageWindow(decoder,viewport,blender,constrain);
                        if(HdiStatus !=OK)
                        {
                            VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR,"Failed to set ConstrainImageWindow ");
                            HdiStatus = NOT_OK;
                        }
                    }

                    g_SHIM_blenders[blender].pzlist[g_SHIM_viewports[viewport].zlist_position]=g_SHIM_viewports[viewport].videoBlankConstrainViewport;

                    setBlenderZLists(blender, g_SHIM_blenders[blender].pzlist);
                    g_SHIM_blenders[blender].usBlender_Flags &= (~VIDEO_BLANKED);
                }
                else
                {
                        /* Revisit to validate the scenario */
                    VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR,"Constrain flag is disabled and HDMI device is in standby mode");
                    g_SHIM_blenders[blender].pzlist[0]=g_SHIM_viewports[viewport].videoBlankConstrainViewport;
                    g_SHIM_blenders[blender].usBlender_Flags &= (~VIDEO_BLANKED);
                    g_SHIM_blenders[blender].usBlender_Flags &= (~VIDEO_CONSTRAINED);
                }
            }
        }
    }while(FALSE);
    VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_INTERNAL_EXIT,"HdiStatus=%d",HdiStatus);
    return HdiStatus;
}

HDI_STATUS SHIM_ReconfigureScartVideoformat(void)
{
    HDI_STATUS HdiStatus=OK;
    VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_INTERNAL_ENTRY," ");

#ifdef SHIM_CONFIG_NUM_SCART_DEVICES    /* The code under this macro is an workaround to avoid the AV loss on SCART output */
    HdiStatus = SHIM_SetScartVideoFormat(0,1);
    if(HdiStatus !=OK)
    {
        VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"Failed to Set the TV Scart Format");
    }
#if SHIM_CONFIG_NUM_SCART_DEVICES == 2  /* Apply the video format to VCR SCART only if available */
    HdiStatus = SHIM_SetScartVideoFormat(1,1);
    if(HdiStatus !=OK)
    {
        VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"Failed to Set the VCR Scart Format");
    }
#endif
#endif

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_INTERNAL_EXIT,"HdiStatus=%d",HdiStatus);
    return HdiStatus;
}

/*****************/
/* Mixer Control */
/*****************/

/******************************************************************************
 * Function    :  HDISetMixScreenOffsetXt
 * Description :  This routine enables the Core to control the screen positioning on the TV
 * Inputs      :  device     ->decoder device identifier
 *                horizontal -> horizontal shift value in pixels
 *                vertical   -> vertical shift value in pixels
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/

HDI_STATUS HDISetMixScreenOffsetXt ( DEVICE_NO device,
      BYTE horizontal,
      BYTE vertical
      )
{
    HDI_STATUS HdiStatus = OK;

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_INTERFACE_ENTRY,"For device :%d",device);

    /* do parameter checking here */
    do
    {
        if(device >= MAX_NUM_AV_DECODERS)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR,"Invalid devoce identifier");
            HdiStatus = PARAMETER_ERROR;
            break;
        }
        /* TODO -REVISIT to provide the Functionality  MSRAM*/
        HdiStatus = FEATURE_NOT_SUPPORTED;
        /* insert CDI stuff here */
    }while(FALSE);

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_INTERFACE_EXIT,"Returned value HdiStatus=%u",HdiStatus);
    return HdiStatus;
}

/******************************************************************************
 * Function    :  SHIM_AV_Get_Decoder_Port_Status
 * Description :  This routine is used to obtain the status of the decoder output capability for the specified port
 * Inputs      :  port -> physical output identifier
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/

BOOLEAN SHIM_AV_Get_Decoder_Port_Status(AV_PORT port)
{
    bool bPortStatus = false;

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_INTERNAL_ENTRY,"For port :%d",port);

    /* REVISIT for semaphore protection MSRAM */
    bPortStatus =g_SHIM_decOpCaps.capability & AV_PORT_TO_BIT(port);

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_INTERNAL_EXIT,"Returned value Decoder Port Status=%d",bPortStatus);
    return bPortStatus ;
}

/******************************************************************************
 * Function    :  SHIM_AV_Get_Port_Reserve_Status
 * Description :  This routine is used to obtain whether the specified port is reserved
 * Inputs      :  port -> physical output identifier
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/

BOOLEAN SHIM_AV_Get_Port_Reserve_Status(AV_PORT port)
{
    bool bPortReserveStatus = false;

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_INTERNAL_ENTRY,"For port :%d",port);
    /* REVISIT for semaphore protection MSRAM */
    bPortReserveStatus =g_SHIM_reservedPorts & AV_PORT_TO_BIT(port);

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_INTERNAL_EXIT,"Returned value Decoder Port Status=%d",bPortReserveStatus);
    return bPortReserveStatus;
}

/******************************************************************************
 * Function    :  yuv_to_rgb
 * Description :  This routine is used to convert a YUV (3 x 8 bit) value to a RGB (3 x 8 bit) value.
 *          Palette entries from core come down as YUV, but the Broadcom drivers only support ARGB32.
 * Inputs      :  y   -> luminance component of the video signal
 *                u   -> colour difference component of the video signal
 *                v   -> colour difference component of the video signal
 *                r   -> pointer to hold 8-bit red component of video signal
 *                g   -> pointer to hold 8-bit green component of video signal
 *                b   -> pointer to hold 8-bit blue component of video signal
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/

HDI_STATUS yuv_to_rgb( uint8_t  y,
      uint8_t  u,
      uint8_t  v,
      uint8_t *r,
      uint8_t *g,
      uint8_t *b
      )
{
    HDI_STATUS HdiStatus = OK;
    int32_t r32 = 0;
    int32_t g32 = 0;
    int32_t b32 = 0;
    int32_t y32;
    int32_t u32;
    int32_t v32;

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_INTERNAL_ENTRY,"");

   /******************************************************************************
    *  Algorithm to convert YUV to RGB and RGB to YUV
    *
    *  R = Y + 1.402(V - 128)
    *  G = Y - 0.34414(U - 128) - 0.71414(V - 128)
    *  B = Y + 1.772(U - 128)
    *
    *  Y = 0.299 R + 0.587 G + 0.114 B
    *  U = 0.564 (B - Y)
    *  V = 0.713 (R - Y)
    *
    ******************************************************************************/

   /* RED */
   /*******/
    y32 = (int32_t) y;
    u32 = (int32_t) u;
    v32 = (int32_t) v;

    v32 *= 359;
    v32 = (v32 >> 8);
    r32 = y32 + v32 - 180;

    if(r32 > 255)
    {
        r32 = 255;
    }
    else if(r32 < 0)
    {
        r32 = 0;
    }
    *r = (uint8_t)r32;

    /* GREEN */
    /*********/
    y32 = (int32_t) y;
    u32 = (int32_t) u;
    v32 = (int32_t) v;

    u32 *= 88;
    u32 = (u32 >> 8);
    v32 *= 183;
    v32 = (v32 >> 8);
    g32 = y32 - u32 - v32 + 135;
    if(g32 > 255)
    {
        g32 = 255;
    }
    else if(g32 < 0)
    {
        g32 = 0;
    }
    *g = (uint8_t)g32;

    /* BLUE */
    /********/
    y32 = (int32_t) y;
    u32 = (int32_t) u;
    v32 = (int32_t) v;

    u32 *= 454;
    u32 = (u32 >> 8);
    b32 = y32 + u32 - 227;
    if(b32 > 255)
    {
        b32 = 255;
    }
    else if(b32 < 0)
    {
        b32 = 0;
    }
    *b = (uint8_t)b32;

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_DEBUG_HIGH,"YUV=%3d,%3d,%3d RGB=%3d,%3d,%3d)",y,u,v,*r,*g,*b);

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_INTERNAL_EXIT,"Returned value HdiStatus=%u",HdiStatus);
    return HdiStatus;
}

#ifdef SHIM_HDMI_DEVICE_DIAGNOSTICS_SUPPORT

/******************************************************************************
* HDI_STATUS HDIGetNumberOfDevices (HDI_DEVICE_NAME device_name,
                                  DEVICE_NO *num_devices_p)
** FUNCTION: Informs  the number of devices available for the specificed device name
* INPUTS:   device name
* OUTPUTS:  number of device available
* RETURNS:  HDI status code
******************************************************************************/
HDI_STATUS HDIGetNumberOfDevices (HDI_DEVICE_NAME device_name,
                                  DEVICE_NO *num_devices_p)
{
    HDI_STATUS uiHdiStatus=FEATURE_NOT_SUPPORTED;

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_INTERFACE_ENTRY,"device =%d",device_name);
    if(num_devices_p == NULL)
    {
        VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR," parameter error");
        return PARAMETER_ERROR;
    }

    /* Initially set the num_devices as zero */
    *num_devices_p = 0;

    switch(device_name)
    {
#ifdef SHIM_HDMI_SUPPORT
        case HDI_DEVICE_HDMI:
            uiHdiStatus = SHIM_HDMI_GetNumberofDevices(num_devices_p);
            break;
#endif
#ifdef SHIM_CONFIG_USR_IO_FP_TEXT_DISPLAY_SUPPORT
        case HDI_DEVICE_TEXT_DISPLAY:
            *num_devices_p = MAX_FP_TEXTDISPLAY_PANELS;
            uiHdiStatus = OK;
            break;
#endif
#ifdef SHIM_CONFIG_PASSIVE_STANDBY_SUPPORT
        case HDI_DEVICE_POWER:
#ifndef SHIM_CONFIG_POWER_HELPER_SUPPORT
            uiHdiStatus =SHIMGetNumOfPowerDevices(num_devices_p);
#elif defined(SHIM_CONFIG_POWER_HELPER_SUPPORT)
        *num_devices_p     = SHIM_POWER_HELPER_NUMBER_OF_DEVICES;
#endif /*SHIM_CONFIG_POWER_HELPER_SUPPORT*/
            break;
#endif

#ifdef SHIM_CONFIG_NUM_IPFRONTEND_DEVICES
            case HDI_DEVICE_IP_FRONT_END:
            *num_devices_p= SHIM_CONFIG_NUM_IPFRONTEND_DEVICES;
                  uiHdiStatus = OK;
            break;
#endif
#ifdef SHIM_CONFIG_NUM_MEMORYFRONTEND_DEVICES
            case HDI_DEVICE_MEMORY_FRONT_END:
            *num_devices_p= SHIM_CONFIG_NUM_MEMORYFRONTEND_DEVICES; /* SHIM_CONFIG_NUM_MEMORYFRONTEND_DEVICES - new config to be added */
                  uiHdiStatus = OK;
            break;
#endif
        default:
            *num_devices_p = 0;
            uiHdiStatus = FEATURE_NOT_SUPPORTED;
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_WARNING,"device is not supported");
            break;
    }

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_INTERFACE_EXIT,"status=%d\r\n",uiHdiStatus);
    return uiHdiStatus;
}

/******************************************************************************
* HDI_STATUS HDIGetDeviceCapability (HDI_DEVICE_NAME device_name, DEVICE_NO device_no,
                                   HDI_DEVICE_CAPABILITY *capability_p)
** FUNCTION: Informs  the device capabilities for the given device instance
* INPUTS:   device name and device number
* OUTPUTS:  specificied device capabilities
* RETURNS:  HDI status code
******************************************************************************/
HDI_STATUS HDIGetDeviceCapability (HDI_DEVICE_NAME device_name,
                                   DEVICE_NO device_no,
                                   HDI_DEVICE_CAPABILITY *capability_p)
{
    HDI_STATUS uiHdiStatus=OK;

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_INTERFACE_ENTRY,"device =%d, device number :%d",device_name,device_no);
    if(capability_p == NULL )
    {
        VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR,"capability_p parameter error");
        return PARAMETER_ERROR;
    }

    switch(device_name)
    {
        case HDI_DEVICE_HDMI:
        {
#ifdef SHIM_HDMI_SUPPORT
            uiHdiStatus = SHIM_HDMI_GetDeviceCapability(device_no, capability_p);

#else
            uiHdiStatus = FEATURE_NOT_SUPPORTED;
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR,"HDMI device not supported");
#endif
            break;
        }

#ifdef SHIM_CONFIG_USR_IO_FP_TEXT_DISPLAY_SUPPORT
        case HDI_DEVICE_TEXT_DISPLAY:
        {
            ULONG  supportedCharsets;

            SHIMReturnSupportedCharacterSets(&supportedCharsets);
            capability_p->version = TEXT_DISPLAY_HARDWARE_VERSION;
            capability_p->device_info.text_display_info_v1.supported_charset = supportedCharsets ;
            capability_p->device_info.text_display_info_v1.number_of_rows = gfpTextDisplay.caps.numRowsOfUnits;
            capability_p->device_info.text_display_info_v1.number_of_units_in_row = gfpTextDisplay.caps.numUnitsInRow;
            capability_p->device_info.text_display_info_v1.reserved = 0;
        }
#else
        uiHdiStatus = FEATURE_NOT_SUPPORTED;
        VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR,"Text Display device is not supported");
#endif
        break;


        case HDI_DEVICE_POWER:
#ifdef SHIM_CONFIG_PASSIVE_STANDBY_SUPPORT
#ifndef SHIM_CONFIG_POWER_HELPER_SUPPORT
            uiHdiStatus= SHIMGetPowerDeviceCapability(device_no, capability_p);
#elif defined(SHIM_CONFIG_POWER_HELPER_SUPPORT)
        uiHdiStatus=  SHIMPowerGetCapability(capability_p);
#else
            uiHdiStatus = FEATURE_NOT_SUPPORTED;
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR,"Power device is not supported");
#endif
#endif
            break;

        default:
            uiHdiStatus = FEATURE_NOT_SUPPORTED;
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR,"device is not supported");
            break;
    }

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_INTERFACE_EXIT, "status=%d",uiHdiStatus);
    return uiHdiStatus;
}

#endif /*SHIM_HDMI_DEVICE_DIAGNOSTICS_SUPPORT*/
#endif /* SHIM_VIDEOOUT_SUPPORT */
