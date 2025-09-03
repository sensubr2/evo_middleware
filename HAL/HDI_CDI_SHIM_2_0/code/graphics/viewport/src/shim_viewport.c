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
 *  File Name           :  shim_viewport.c
 *  Author              :
 *  Originated          :  17/08/2005
 *
 *  Description         :  Implementation of viewport device component for Video Output Module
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
CQ=>ULive00645700 - NDS LAB -- HD output seems to be coming in Y Pb Pr port - Version 1.17
CQ=>ULive00675789 - CLONE of 674409: [EVO SAT PVR][DBS LIVE] HDCP - No video on component output on disconnecting the HDMI cable when inva v1.27
CQ=>ULive00677475 =>Porting SHIM2.0 for Indovision project supporting only SD video no HD.
CQ=>ULive00652912: Sometimes Review buffer doesnot split at all , when we pause the Live channel. v1.38
CQ=>ULive00621482 - Aspect Ratio Refactoring in Evolution - v1.45
CQ=>ULive00758287 - Removal of warnings from SHIM2.0 - v1.66
CQ=>ULive00714934 - LLT Support - problems with viewports - v1.67
CQ=>ULive00857488-Compilation warnings are observed in SHIM v1.72
CQ=>ULive00863867 -Compatibility of SHIM code for both Little and big endian - v1.76
CQ=>ULive00865827-Compiltion warnings seen on DBS platforms v1.78
CQ=>ULive00874053 :Video of the Current tuned service is not properly scaled (Only half Video is seen) in the PIG window of the Menu.-v1.80
CQ=>ULive00870451-Enhance the SHIM2 debugs for more loglevels and support for induvidually enabling more log levels v1.81
CQ=>ULive00884629-Segregation of interface entry/exit logs from internal entry exit logs v1.87
CQ=>ULive00899271-New DENC configuration DENC_SD_YUV_CVBS and DENC_HD_YUV_SD_CVBS needed in SHIM..v1.92
CQ=>ULive00872470-CLONE of 865544: constraining video output on analog ports whenever CIT bit is enabled for an AV service -v1.98
CQ=>ULive00964382 - CIT settings gets overriden with FULL screen params on tuning to CIT enabled service - v1.99
CQ=>ULive00969456 - Video in PIG window is not resized, when CIT bit is set v2.04
Changing the log level appropriately to avoid un-necessary ERROR prints - v2.07
CQ=>ULive01123501-Surface and Viewport Capapility V2 has to be used v2.49
CQ=>ULive01131235-Enhance CGMS support for 576p and NTSC standards 2.50
CQ=>ULive01148252 - SHIM2.0 changes to support boxes with only HD ports and NO analog ports - v2.53
CQ=> ULive01269175 - Unable to see output on CVBS & flicker during channel change due to change of viewport configuration in Issue 18 drivers v2.86
CQ=>ULive01291349 - [Telmex] No OSDs on Component/Composite Port - vCI_228
CQ=>ULive01267629 - Implement the PIP feature in SHIM CI_284
CQ=> ULive01504469 - Channel  change happening in PiP window CI_315
CQ=>ULive01715865-[PIP] - Audio loss is seen on catch upto live when PIP is in progress CI_344
CQ=>ULive01741319 - Initial SHIM transcoding changes CI_373
CQ=>ULive01755435 - CDI Issue 20 changes to support blender capability versions. CI_393
CQ=>ULive01506568 - Transcoding support in SHIM CI_397
CQ=>ULive01924342 Video expands and same video is displayed in all 4 quad windows in Actve Cooking interactve application after streaming. CI_429
CQ=> ULive01939003 - PDL->Trailer playback is happening in full screen in composite o/p after streaming is stopped.CI_434
CQ=>ULive01949258 - Avoid setBlenderZLists for SD blender when transcoding starts CI_448
CQ=>ULive01502019-Implement the Passive Standby Suspend feature CI_507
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
#include <denc.h>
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
#include "shim_decoder.h"
#include "shim_surface.h"
#include "shim_blender.h"
#include "shim_aspectratio.h"
#include "shim_viewport.h"
#include "shim_denc.h"
#include "shim_videodecoder.h"
#ifdef ENABLE_SECURE_DATA
#include "apitype.h"
#include "coretask.h"
#include "apisvm.h"
#include "ap_mw_client_event.h"
#endif

extern SHIM_DECODER_CONTEXT gSHIMDecoderContext[];
extern SHIM_SURFACE_t g_SHIM_surfaces[];
extern SHIM_BLENDER_t g_SHIM_blenders[];
extern USHORT g_SHIM_reservedPorts;
extern HD_RESOLUTION g_constrainResolution[];
extern SHIM_VIDEO_DECODER   gVideoDecoder[];
extern BOOLEAN IsBoxWakupFromPstandbySuspend;
SHIM_VIEWPORT_t g_SHIM_viewports[MAX_NUM_VIEWPORT];
extern BOOLEAN gIsDeviceShared;

uint8_t g_current_viewport= 0;

#ifdef SHIM_VIEWPORT_SUPPORT
/* Proc Interface  Registered Handler */
void SHIM_VIEWPORT_proc_read_handler(char *buf,unsigned int buffer_size, char *arglist);
#ifdef SHIM_TRANSCODING_FEATURE
extern SHIM_TRANSCODER_INFO   gTransCodeInfo[];
#endif
/* Viewport private function prototypes */
static HDI_STATUS SHIM_VIEWPORT_Device_Init(uint8_t viewport_no);
HDI_STATUS SHIM_VIEWPORT_Device_Close(int viewport_no);
HDI_STATUS SHIM_VIEWPORT_Device_Open( int viewport,char *path);

static HDI_STATUS SHIM_VIEWPORT_CalculateWindows(DEVICE_NO decoder, uint8_t viewport, ViewportWindowsEx *pConfigWindows);
static HDI_STATUS SHIM_VIEWPORT_ValidateWindows(DEVICE_NO decoder, uint8_t viewport, ViewportWindowsEx *pConfigWindows);
static HDI_STATUS SHIM_VIEWPORT_ApplyWindows(DEVICE_NO decoder, uint8_t viewport, ViewportWindowsEx ConfigWindows);

static HDI_STATUS SHIM_VIEWPORT_GetCapability( uint8_t viewport, uint8_t *Viewport_Index, uint8_t *isVideoViewport);
static HDI_STATUS SHIM_VIEWPORT_GetSurfaceConIDs(uint8_t viewport);

HDI_STATUS SHIM_BlankallViewports(bool blank);
HDI_STATUS SHIM_enableBlenderZlist(int blender, bool enable);
HDI_STATUS SHIM_VIEWPORT_ReconfigureWindows(DEVICE_NO decoder, uint8_t viewport);
extern int32_t SHIM_GetYPrPbPortConfiguration(void);
HDI_STATUS VoDeattachViewportToSurface( int Surfaceid, int viewportid);
HDI_STATUS VoViewSetPort( uint8_t viewport, int blender_idx);
HDI_STATUS SHIM_TRANSCODER_VIEWPORT_SetWindows(DEVICE_NO decoder, uint8_t viewport,int blender);
HDI_STATUS VoClearViewportFromSurfaces( int surface, int viewport );
HDI_STATUS VoRemoveViewportRefFromSurface(int surface,int viewport);
HDI_STATUS HDISHIM_BlenderZlistPIPOverOSD( BOOLEAN enable );

/******************************************************************************
 * Function    :  SHIM_VIEWPORT_Device_Open
 * Description :  This routine will open the viewport device and Caller has to ensure that viewport device is supported
 * Inputs      :  viewport   -> viewport Device number to be opened
 *                path       -> viewport Device name to be opened
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
HDI_STATUS SHIM_VIEWPORT_Device_Open( int viewport,
      char *path
      )
{
    HDI_STATUS HdiStatus=OK;
    int flags = O_RDWR;
#if defined(SHIM_OTT_APPS_DEVICE_SHARING_ENABLED) && defined(O_CLOEXEC)
    flags = flags | O_CLOEXEC;
#endif

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_INTERNAL_ENTRY,"For viewport_no=%d and path=%s",viewport,path);

    if(g_SHIM_viewports[viewport].viewport_state>=VIEWPORT_OPENED)
    {
        VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"*** Viewport Device is already opened***");
        HdiStatus=NOT_OK;
    }
    else
    {
        if((g_SHIM_viewports[viewport].fd = VIDEOOUT_VIEWPORT_OPEN(path, flags)) == -1)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_WARNING,"***Can't open %s Device,  :Error message :%s (error no = %d)", path,strerror(errno),errno);
            HdiStatus=NOT_OK;
        }
        else
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_DEBUG_HIGH,"Opened Viewport %d successfully",viewport);
            g_SHIM_viewports[viewport].viewport_state=VIEWPORT_OPENED;
        }
    }

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_INTERNAL_EXIT,"HdiStatus=%u",HdiStatus);
    return HdiStatus;
}

/******************************************************************************
 * Function    :  SHIM_VIEWPORT_Device_Close
 * Description :  This routine will close the viewport device and Caller has to ensure that surface device is supported
 * Inputs      :  viewport_no   -> viewport Device number to be closed
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
HDI_STATUS SHIM_VIEWPORT_Device_Close(int viewport_no)
{
    HDI_STATUS HdiStatus=OK;
    
    VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_DEBUG_HIGH,"For viewport_no=%d",viewport_no);

    if(g_SHIM_viewports[viewport_no].viewport_state>=VIEWPORT_OPENED)
    {
        if(VIDEOOUT_VIEWPORT_CLOSE(g_SHIM_viewports[viewport_no].fd) == -1)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"***Can't close  Device %d :Error message :%s (error no = %d)", viewport_no,strerror(errno),errno);
            HdiStatus=NOT_OK;
        }
        else
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_DEBUG_HIGH,"Closed Viewport %d successfully",viewport_no);
            g_SHIM_viewports[viewport_no].fd = -1;
            g_SHIM_viewports[viewport_no].viewport_state=VIEWPORT_CLOSED;
        }
    }
    else
    {
        VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"*** Viewport Device is not opened***");
        HdiStatus=NOT_OK;
    }

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_INTERNAL_EXIT,"HdiStatus=%u",HdiStatus);
    return HdiStatus;
}

/******************************************************************************
 * Function    :  SHIM_VIEWPORT_GetCapability
 * Description :  This routine will get the viewport device capability. Caller has to ensure that viewport device is supported.
 *         Always latest version capabilities will be quiried.
 * Inputs      :  viewport         -> Viewport device number for which capabilities have to be retreived
 *                Viewport_Index   -> pointer to hold Index of the opened Viewport device
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
static HDI_STATUS SHIM_VIEWPORT_GetCapability( uint8_t viewport,
      uint8_t *Viewport_Index, uint8_t *isVideoViewport
      )
{
    HDI_STATUS HdiStatus=OK;
    uint32_t  version;
    uint32_t    functionalityMask = 0;

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_INTERNAL_ENTRY,"For viewport %d",viewport);

    do
    {
        if(g_SHIM_viewports[viewport].viewport_state!=VIEWPORT_OPENED)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"***ViewPortDevice is not opened and current state= %d required state=%d***",g_SHIM_viewports[viewport].viewport_state,VIEWPORT_OPENED);
            HdiStatus=NOT_OK;
            break;
        }

        if(VIDEOOUT_VIEWPORT_IOCTL(g_SHIM_viewports[viewport].fd,VIEWPORT_GET_CAPS_EX_VERSIONS,&version)==-1)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"***VIEWPORT_GET_CAPS_EX_VERSIONS failed for viewport_no %d",viewport);
            HdiStatus=NOT_OK;
            break;
        }

        VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_DEBUG_HIGH," viewport_No %d supports capablity version=%d",viewport,version);
        if(version==VIEWPORT_CAP_V1)
        {
            g_SHIM_viewports[viewport].caps.version=VIEWPORT_CAP_V1;
            g_SHIM_viewports[viewport].caps.capabilitySize=sizeof(ViewportCapsV1);
        }
        /* TODO - Revisit the order of checking once most of the project supports V2 Caps */
        else if (version==VIEWPORT_CAP_V2)
        {
            g_SHIM_viewports[viewport].caps.version=VIEWPORT_CAP_V2;
            g_SHIM_viewports[viewport].caps.capabilitySize=sizeof(ViewportCapsV2);
        }
        else if (version==VIEWPORT_CAP_V3)
        {
            g_SHIM_viewports[viewport].caps.version=VIEWPORT_CAP_V3;
            g_SHIM_viewports[viewport].caps.capabilitySize=sizeof(ViewportCapsV3);
        }
        else if (version==VIEWPORT_CAP_V4)
        {
            g_SHIM_viewports[viewport].caps.version=VIEWPORT_CAP_V4;
            g_SHIM_viewports[viewport].caps.capabilitySize=sizeof(ViewportCapsV4);
        }
        else if (version==VIEWPORT_CAP_V5)
        {
            g_SHIM_viewports[viewport].caps.version=VIEWPORT_CAP_V5;
            g_SHIM_viewports[viewport].caps.capabilitySize=sizeof(ViewportCapsV5);
        }
        else
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"Invalid viewport capablity version %#x for viewport=%d ",version,viewport );
            HdiStatus=NOT_OK;
            break;
        }

        g_SHIM_viewports[viewport].caps.capability=malloc(g_SHIM_viewports[viewport].caps.capabilitySize);

        if(!g_SHIM_viewports[viewport].caps.capability)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"***Failed to allocate memory for viewport %d to extract capabilities",viewport);
            HdiStatus=NOT_OK;
            break;
        }
        if(VIDEOOUT_VIEWPORT_IOCTL(g_SHIM_viewports[viewport].fd,VIEWPORT_GET_CAPS_EX,&g_SHIM_viewports[viewport].caps)==-1)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_DEBUG_HIGH,"***VIEWPORT_GET_CAPS_EX failed for viewport %d",viewport);
            HdiStatus=NOT_OK;
            break;
        }

        VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_DEBUG_HIGH,"ViewPort Device %d capablity ",viewport);

        if(version==VIEWPORT_CAP_V1)
        {
            functionalityMask=((ViewportCapsV1*)(g_SHIM_viewports[viewport].caps.capability))->functionalityMask;
            g_SHIM_viewports[viewport].globalAlphaMax=((ViewportCapsV1*)(g_SHIM_viewports[viewport].caps.capability))->globalAlphaMax;
            g_SHIM_viewports[viewport].numSurfaceConnections=((ViewportCapsV1*)(g_SHIM_viewports[viewport].caps.capability))->numSurfaceConnections;
        }
        else if (version==VIEWPORT_CAP_V2)
        {
            functionalityMask=((ViewportCapsV2*)(g_SHIM_viewports[viewport].caps.capability))->functionalityMask;
            g_SHIM_viewports[viewport].globalAlphaMax=((ViewportCapsV2*)(g_SHIM_viewports[viewport].caps.capability))->globalAlphaMax;
            g_SHIM_viewports[viewport].numSurfaceConnections=((ViewportCapsV2*)(g_SHIM_viewports[viewport].caps.capability))->numSurfaceConnections;

            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_DEBUG_HIGH,"inputWindowResolutionMax => height = %d , width = %d",
                        ((ViewportCapsV2*)(g_SHIM_viewports[viewport].caps.capability))->inputWindowResolutionMax.height,
                        ((ViewportCapsV2*)(g_SHIM_viewports[viewport].caps.capability))->inputWindowResolutionMax.width);

            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_DEBUG_HIGH,"inputWindowResolutionMin => height = %d , width = %d",
                        ((ViewportCapsV2*)(g_SHIM_viewports[viewport].caps.capability))->inputWindowResolutionMin.height,
                        ((ViewportCapsV2*)(g_SHIM_viewports[viewport].caps.capability))->inputWindowResolutionMin.width);
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_DEBUG_HIGH,"outputWindowResolutionMax => height = %d , width = %d",
                        ((ViewportCapsV2*)(g_SHIM_viewports[viewport].caps.capability))->outputWindowResolutionMax.height,
                        ((ViewportCapsV2*)(g_SHIM_viewports[viewport].caps.capability))->outputWindowResolutionMax.width);
        }
        
        else if (version==VIEWPORT_CAP_V3)
        {
            functionalityMask=((ViewportCapsV3*)(g_SHIM_viewports[viewport].caps.capability))->functionalityMask;
            g_SHIM_viewports[viewport].globalAlphaMax=((ViewportCapsV3*)(g_SHIM_viewports[viewport].caps.capability))->globalAlphaMax;
            g_SHIM_viewports[viewport].numSurfaceConnections=((ViewportCapsV3*)(g_SHIM_viewports[viewport].caps.capability))->numSurfaceConnections;

            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_DEBUG_HIGH,"inputWindowResolutionMax => height = %d , width = %d",
                        ((ViewportCapsV3*)(g_SHIM_viewports[viewport].caps.capability))->inputWindowResolutionMax.height,
                        ((ViewportCapsV3*)(g_SHIM_viewports[viewport].caps.capability))->inputWindowResolutionMax.width);

            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_DEBUG_HIGH,"inputWindowResolutionMin => height = %d , width = %d",
                        ((ViewportCapsV3*)(g_SHIM_viewports[viewport].caps.capability))->inputWindowResolutionMin.height,
                        ((ViewportCapsV3*)(g_SHIM_viewports[viewport].caps.capability))->inputWindowResolutionMin.width);
            
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_DEBUG_HIGH,"outputWindowResolutionMax => height = %d , width = %d",
                        ((ViewportCapsV3*)(g_SHIM_viewports[viewport].caps.capability))->outputWindowResolutionMax.height,
                        ((ViewportCapsV3*)(g_SHIM_viewports[viewport].caps.capability))->outputWindowResolutionMax.width);
        
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_DEBUG_HIGH,"saturationDefault = %d ",
                        ((ViewportCapsV3*)(g_SHIM_viewports[viewport].caps.capability))->saturationDefault);
                       
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_DEBUG_HIGH,"brightnessDefault = %d ",
                                    ((ViewportCapsV3*)(g_SHIM_viewports[viewport].caps.capability))->brightnessDefault);

            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_DEBUG_HIGH,"hueDefault = %d ",
                                                ((ViewportCapsV3*)(g_SHIM_viewports[viewport].caps.capability))->hueDefault);

        }
        else if (version==VIEWPORT_CAP_V4)
        {
            functionalityMask=((ViewportCapsV4*)(g_SHIM_viewports[viewport].caps.capability))->functionalityMask;
            g_SHIM_viewports[viewport].globalAlphaMax=((ViewportCapsV4*)(g_SHIM_viewports[viewport].caps.capability))->globalAlphaMax;
            g_SHIM_viewports[viewport].numSurfaceConnections=((ViewportCapsV4*)(g_SHIM_viewports[viewport].caps.capability))->numSurfaceConnections;

            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_DEBUG_HIGH,"inputWindowResolutionMax => height = %d , width = %d",
                        ((ViewportCapsV4*)(g_SHIM_viewports[viewport].caps.capability))->inputWindowResolutionMax.height,
                        ((ViewportCapsV4*)(g_SHIM_viewports[viewport].caps.capability))->inputWindowResolutionMax.width);

            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_DEBUG_HIGH,"inputWindowResolutionMin => height = %d , width = %d",
                        ((ViewportCapsV4*)(g_SHIM_viewports[viewport].caps.capability))->inputWindowResolutionMin.height,
                        ((ViewportCapsV4*)(g_SHIM_viewports[viewport].caps.capability))->inputWindowResolutionMin.width);
            
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_DEBUG_HIGH,"outputWindowResolutionMax => height = %d , width = %d",
                        ((ViewportCapsV4*)(g_SHIM_viewports[viewport].caps.capability))->outputWindowResolutionMax.height,
                        ((ViewportCapsV4*)(g_SHIM_viewports[viewport].caps.capability))->outputWindowResolutionMax.width);

            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_DEBUG_HIGH,"saturationDefault = %d ",
                        ((ViewportCapsV4*)(g_SHIM_viewports[viewport].caps.capability))->saturationDefault);

            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_DEBUG_HIGH,"brightnessDefault = %d ",
                                    ((ViewportCapsV4*)(g_SHIM_viewports[viewport].caps.capability))->brightnessDefault);

            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_DEBUG_HIGH,"hueDefault = %d ",
                                                ((ViewportCapsV4*)(g_SHIM_viewports[viewport].caps.capability))->hueDefault);
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_DEBUG_HIGH,"hdrTypesGFXClientAdjust = %d ",
                                                ((ViewportCapsV4*)(g_SHIM_viewports[viewport].caps.capability))->hdrTypesGFXClientAdjust);
        }
        else if (version==VIEWPORT_CAP_V5)
        {
            functionalityMask=((ViewportCapsV5*)(g_SHIM_viewports[viewport].caps.capability))->functionalityMask;
            g_SHIM_viewports[viewport].globalAlphaMax=((ViewportCapsV5*)(g_SHIM_viewports[viewport].caps.capability))->globalAlphaMax;
            g_SHIM_viewports[viewport].numSurfaceConnections=((ViewportCapsV5*)(g_SHIM_viewports[viewport].caps.capability))->numSurfaceConnections;

            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_DEBUG_HIGH,"inputWindowResolutionMax => height = %d , width = %d",
                        ((ViewportCapsV5*)(g_SHIM_viewports[viewport].caps.capability))->inputWindowResolutionMax.height,
                        ((ViewportCapsV5*)(g_SHIM_viewports[viewport].caps.capability))->inputWindowResolutionMax.width);

            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_DEBUG_HIGH,"inputWindowResolutionMin => height = %d , width = %d",
                        ((ViewportCapsV5*)(g_SHIM_viewports[viewport].caps.capability))->inputWindowResolutionMin.height,
                        ((ViewportCapsV5*)(g_SHIM_viewports[viewport].caps.capability))->inputWindowResolutionMin.width);
            
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_DEBUG_HIGH,"outputWindowResolutionMax => height = %d , width = %d",
                        ((ViewportCapsV5*)(g_SHIM_viewports[viewport].caps.capability))->outputWindowResolutionMax.height,
                        ((ViewportCapsV5*)(g_SHIM_viewports[viewport].caps.capability))->outputWindowResolutionMax.width);
            
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_DEBUG_HIGH,"outputWindowResolutionMin => height = %d , width = %d",
                        ((ViewportCapsV5*)(g_SHIM_viewports[viewport].caps.capability))->outputWindowResolutionMin.height,
                        ((ViewportCapsV5*)(g_SHIM_viewports[viewport].caps.capability))->outputWindowResolutionMin.width);

            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_DEBUG_HIGH,"saturationDefault = %d ",
                        ((ViewportCapsV5*)(g_SHIM_viewports[viewport].caps.capability))->saturationDefault);

            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_DEBUG_HIGH,"brightnessDefault = %d ",
                        ((ViewportCapsV5*)(g_SHIM_viewports[viewport].caps.capability))->brightnessDefault);

            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_DEBUG_HIGH,"hueDefault = %d ",
                        ((ViewportCapsV5*)(g_SHIM_viewports[viewport].caps.capability))->hueDefault);
                        
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_DEBUG_HIGH,"hdrTypesGFXClientAdjust = %d ",
                        ((ViewportCapsV5*)(g_SHIM_viewports[viewport].caps.capability))->hdrTypesGFXClientAdjust);
        }

        VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_DEBUG_HIGH,"functionalityMask=0x%x, globalAlphaMax= 0x%x numSurfaceConnections=%d ",
                    functionalityMask, g_SHIM_viewports[viewport].globalAlphaMax,g_SHIM_viewports[viewport].numSurfaceConnections);

        /*We will maintain only video viewport and can be more than one
           for the case when viewports are capable of still and video both
        */

        if(functionalityMask & VIEWPORT_FEATURE_VIDEO)
        {
            g_SHIM_viewports[viewport].index=*Viewport_Index;
            g_SHIM_viewports[viewport].type=VO_VIEWPORT_VIDEO;
            g_SHIM_viewports[viewport].is_degraded = (functionalityMask & VIEWPORT_FEATURE_DEGRADED_QUALITY) ? true :false; 
            g_SHIM_viewports[viewport].is_used = TRUE;
            *isVideoViewport =  VO_VIEWPORT_VIDEO;
            
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_DEBUG_HIGH,"viewport no %d ------> video viewport ",viewport);
            (*Viewport_Index)++;             
        }
        else
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"***Other than Video VIEWPORT viewport_no %d",viewport);
            if ( NULL != g_SHIM_viewports[viewport].caps.capability )
            {
                 free( g_SHIM_viewports[viewport].caps.capability );
                 g_SHIM_viewports[viewport].caps.capability = NULL;
            }
            g_SHIM_viewports[viewport].type=VO_VIEWPORT_OSD;
            if(SHIM_VIEWPORT_Device_Close(viewport) ==OK)
            {
               VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_DEBUG_HIGH,"Closed viewport %d successfully",viewport);
            }
            else
            {
               VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_DEBUG_HIGH,"Failed to Close viewport %d ",viewport);
            }
        }
    }while(FALSE);

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_INTERNAL_EXIT,"HdiStatus=%u",HdiStatus);
    return HdiStatus;
}

/******************************************************************************
 * Function    :  SHIM_VIEWPORT_GetSurfaceConIDs
 * Description :  This routine will get the surface connections Id which can be connected to the specified viewport
 * Inputs      :  viewport   -> viewport identifier for which connection Ids to be retreived
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
static HDI_STATUS SHIM_VIEWPORT_GetSurfaceConIDs(uint8_t viewport)
{
    HDI_STATUS HdiStatus=OK;
    int numSurfaceConnections,i,j;
    int surfaceid;

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_INTERNAL_ENTRY,"For viewport %d",viewport);

    do
    {
        if(g_SHIM_viewports[viewport].viewport_state!=VIEWPORT_OPENED)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"***ViewPort Device is not opened current state= %d required state=%d***",g_SHIM_viewports[viewport].viewport_state,VIEWPORT_OPENED);
            HdiStatus=HARDWARE_RESTRICTION;
            break;
        }

        numSurfaceConnections=g_SHIM_viewports[viewport].numSurfaceConnections;
#if defined (SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT) || defined (SHIM_OTT_APPS_DEVICE_SHARING_ENABLED)
        if( NULL == g_SHIM_viewports[viewport].surfaceconnectionids )
#endif /* SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT */
        {
        g_SHIM_viewports[viewport].surfaceconnectionids=malloc(numSurfaceConnections*sizeof(int));
        }

        if(!g_SHIM_viewports[viewport].surfaceconnectionids)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"***Failed to allocate memory to extract viewport %d surface connection Ids",viewport);
            HdiStatus=NOT_OK;
            break;
        }
        
        if(VIDEOOUT_VIEWPORT_IOCTL(g_SHIM_viewports[viewport].fd,VIEWPORT_GET_SURFACE_CONNECTION_IDS,g_SHIM_viewports[viewport].surfaceconnectionids)==-1)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"***VIEWPORT_GET_SURFACE_CONNECTION_IDS failed for viewport_no %d",viewport);
            HdiStatus=NOT_OK;
            break;
        }
        
        VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_DEBUG_HIGH," Got VIEWPORT SURFACE CONNECTION_IDS for %d numSurfaceConnections:%d",viewport, numSurfaceConnections);

        for(i=0;i<numSurfaceConnections;++i)
        {
            surfaceid=g_SHIM_viewports[viewport].surfaceconnectionids[i];
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_DEBUG_HIGH,"viewport %d can be connected to surface %d",viewport,surfaceid);

            if((surfaceid < MAX_NUM_SURFACES)  &&  (g_SHIM_surfaces[surfaceid].surface_state !=SURFACE_CLOSED))
            {
                if((g_SHIM_viewports[viewport].type==VO_VIEWPORT_VIDEO)
                  && (g_SHIM_surfaces[surfaceid].type==VO_SURFACE_VIDEO))
                {
                    j=g_SHIM_surfaces[surfaceid].num_viewport;
                    g_SHIM_surfaces[surfaceid].viewport[j]=viewport;
                    g_SHIM_surfaces[surfaceid].num_viewport++;

                    VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_DEBUG_HIGH,"SURFACE[%d].viewport[%d]= %d ",surfaceid,j,viewport);
                }
                else
                {
                    VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_DEBUG_HIGH,"SURFACE (%d) and its type(%d), viewport (%d) and its type (%d) ",
                     surfaceid,g_SHIM_surfaces[surfaceid].type,viewport,g_SHIM_viewports[viewport].type);
                }
            }
        }
    }while(FALSE);

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_INTERNAL_EXIT,"HdiStatus=%u",HdiStatus);
    return HdiStatus;
}

/******************************************************************************
 * Function    :  SHIM_VIEWPORT_Device_Init
 * Description :  This routine will initialize the specified viewport device data structure instance
 * Inputs      :  viewport_no   -> viewport identifier
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
static HDI_STATUS SHIM_VIEWPORT_Device_Init(uint8_t viewport_no)
{
    HDI_STATUS HdiStatus=OK;
    uint8_t ucBlenderCnt;

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_INTERNAL_ENTRY,"For viewport=%d",viewport_no);
    do
    {
        g_SHIM_viewports[viewport_no].viewport_sem=OSSemCreate(1);

        if(g_SHIM_viewports[viewport_no].viewport_sem==NULL)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"***Failed to create semaphore for viewport  %d***",viewport_no);
            HdiStatus=NOT_OK;
            break;
        }
        g_SHIM_viewports[viewport_no].fd=-1;
        g_SHIM_viewports[viewport_no].viewport_state=VIEWPORT_CLOSED;
        g_SHIM_viewports[viewport_no].index=-1;
        g_SHIM_viewports[viewport_no].type=VO_VIEWPORT_ILLEGAL;
        g_SHIM_viewports[viewport_no].caps.capability=NULL;
        g_SHIM_viewports[viewport_no].caps.capabilitySize=0;
        g_SHIM_viewports[viewport_no].num_blender =0;
        g_SHIM_viewports[viewport_no].VideoStandardType = VIEWPORT_VIDEO_STANDARD_NONE;
        g_SHIM_viewports[viewport_no].manual_pan_val = 0;
        g_SHIM_viewports[viewport_no].usViewport_Flags =0;

        g_SHIM_viewports[viewport_no].windows.output.dimension.height=0;
        g_SHIM_viewports[viewport_no].windows.output.dimension.width=0;
        g_SHIM_viewports[viewport_no].windows.input.dimension.height=0;
        g_SHIM_viewports[viewport_no].windows.input.dimension.width=0;

        g_SHIM_viewports[viewport_no].is_used = FALSE;
        g_SHIM_viewports[viewport_no].is_primary = FALSE;        
        g_SHIM_viewports[viewport_no].is_degraded = FALSE;
        g_SHIM_viewports[viewport_no].zlist_position = 0;
        g_SHIM_viewports[viewport_no].connected_surface_id = -1;
        
        for(ucBlenderCnt=0;ucBlenderCnt<MAX_NUM_BLENDERS;++ucBlenderCnt)
        {
            g_SHIM_viewports[viewport_no].blender[ucBlenderCnt]=-1;
        }
    }while(FALSE);

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_INTERNAL_EXIT," Returned value HdiStatus=%u",HdiStatus);
    return HdiStatus;
}

/******************************************************************************
 * Function    :  SHIM_VIEWPORT_Init
 * Description :  This routine intialize all the available Viewport device instances
 * Inputs      :  None
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
HDI_STATUS SHIM_VIEWPORT_Init(void)
{
    HDI_STATUS HdiStatus =OK;
    uint8_t ucDevCnt;
    PROC_REGISTRY p = {"Viewport", SHIM_VIEWPORT_proc_read_handler,DEFAULT_PROC_BUFFER};
    int iRetVal;

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_INTERNAL_ENTRY,"");

    /* Register with the proc interface an handler to the Viewport device */
    iRetVal = proc_register_hndlr(&p);
    if(iRetVal !=0)
    {
        VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"Failed to Register Viewport device Proc Handler ");
    }

    for (ucDevCnt = 0; ucDevCnt < MAX_NUM_VIEWPORT; ucDevCnt++)
    {
        HdiStatus = SHIM_VIEWPORT_Device_Init(ucDevCnt);

        if(HdiStatus !=OK)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"Failed to Initialize Viewport Device :%u",ucDevCnt);
            break;
        }
    }
    
    if(HdiStatus == OK)
    {
        VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_DEBUG_HIGH,"Initialized Viewport Device successfully");
    }

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_INTERNAL_EXIT," Returned value HdiStatus=%u",HdiStatus);
    return HdiStatus;
}

/******************************************************************************
 * Function    :  SHIM_VIEWPORT_Setup
 * Description :  This routine will setup all the supported viewport devices (i.e open the device and retrieve its capabilities)
 * Inputs      :  None
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
HDI_STATUS SHIM_VIEWPORT_Setup(void)
{
    HDI_STATUS HdiStatus = OK;
    uint8_t ucDevCnt, ucViewPort_index =0, isVideoViewport;

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_INTERNAL_ENTRY,"");

    /* REVISIT  the following hack Dependency on Graphics */

    for (ucDevCnt= 0; ucDevCnt< MAX_NUM_VIEWPORT; ucDevCnt++) /* && ucViewPort_index < SHIM_VIDEO_VIEWPORT_MAX */
    {
#if defined (SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT) || defined (SHIM_OTT_APPS_DEVICE_SHARING_ENABLED)
        if( (IsBoxWakupFromPstandbySuspend) || (gIsDeviceShared == TRUE))
            {
                  if( VO_VIEWPORT_VIDEO == g_SHIM_viewports[ucDevCnt].type )
                  {
                    sprintf(g_SHIM_viewports[ucDevCnt].name, "%s%u", VIEWPORT_DEVICE_X, ucDevCnt);
                    HdiStatus =SHIM_VIEWPORT_Device_Open(ucDevCnt,g_SHIM_viewports[ucDevCnt].name);
                    if(HdiStatus !=OK)
                    {
                        VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"Failed to open viewport device %u  No.ofViewports found[%d]",ucDevCnt, ucViewPort_index);                
                        continue;
                    }
                    ++ucViewPort_index;
                    VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_DEBUG_HIGH,"viewport no %d ------> video viewport ",ucDevCnt);
              }
            }
            else        
#endif /*SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT*/         
            {
        sprintf(g_SHIM_viewports[ucDevCnt].name, "%s%u", VIEWPORT_DEVICE_X, ucDevCnt);
        HdiStatus =SHIM_VIEWPORT_Device_Open(ucDevCnt,g_SHIM_viewports[ucDevCnt].name);
        
        if(HdiStatus !=OK)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"Failed to open viewport device %u  No.ofViewports found[%d]",ucDevCnt, ucViewPort_index);

         g_SHIM_viewports[ucDevCnt].type=VO_VIEWPORT_OSD;
           if(ucViewPort_index != 0 )
        {
            HdiStatus = OK;
        }
           continue;
        }
        isVideoViewport =  VO_VIEWPORT_ILLEGAL;

        HdiStatus = SHIM_VIEWPORT_GetCapability(ucDevCnt,&ucViewPort_index, &isVideoViewport);
        if(HdiStatus !=OK)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"Failed to get Viewport capabilities %u",HdiStatus);
            HdiStatus =NOT_OK;
            break;
        }

       if (isVideoViewport == VO_VIEWPORT_VIDEO) /* VEDHA - added this condition to avoid malloc of numSurfaceConnections for the non-video viewports */
        {
            HdiStatus = SHIM_VIEWPORT_GetSurfaceConIDs(ucDevCnt); 
            if ( HdiStatus ==  HARDWARE_RESTRICTION)
            {
                VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,LOG_WARNING,"Continue to other viewports %u",HdiStatus);
                continue;
            }
            else if(HdiStatus !=OK)
            {
                VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"Failed to get Viewport Surface connection Ids %u",HdiStatus);
                HdiStatus =NOT_OK;
                break;
                   }
            }
        }
    }

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_INTERNAL_EXIT," Returned value HdiStatus=%u",HdiStatus);
    return HdiStatus;
}

/******************************************************************************
 * Function    :  SHIM_VIEWPORT_DeInit
 * Description :  This routine release all the resources of viewport device instances
 * Inputs      :  None
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
HDI_STATUS SHIM_VIEWPORT_DeInit(void)
{
    HDI_STATUS HdiStatus =OK;
    uint8_t ucDevCnt;

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_INTERNAL_ENTRY,"");

    for (ucDevCnt = 0; ucDevCnt < MAX_NUM_VIEWPORT; ucDevCnt++)
    {
        HdiStatus = SHIM_VIEWPORT_Device_Close(ucDevCnt);

        if(HdiStatus !=OK)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"Failed to close Viewport Device :%u",ucDevCnt);
            continue;
        } 

        g_SHIM_viewports[ucDevCnt].usViewport_Flags =0;
        g_SHIM_viewports[ucDevCnt].is_used = FALSE;

        g_SHIM_viewports[ucDevCnt].windows.output.dimension.height=0;
        g_SHIM_viewports[ucDevCnt].windows.output.dimension.width=0;
        g_SHIM_viewports[ucDevCnt].windows.input.dimension.height=0;
        g_SHIM_viewports[ucDevCnt].windows.input.dimension.width=0;

        g_SHIM_viewports[ucDevCnt].CurrentWindows.output.dimension.height=0;
        g_SHIM_viewports[ucDevCnt].CurrentWindows.output.dimension.width=0;
        g_SHIM_viewports[ucDevCnt].CurrentWindows.input.dimension.height=0;
        g_SHIM_viewports[ucDevCnt].CurrentWindows.input.dimension.width=0;

        g_SHIM_viewports[ucDevCnt].connected_surface_id = -1;

    }
    
    if(HdiStatus == OK)
    {
        VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"Released Viewport Device successfully");
    }

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_INTERNAL_EXIT," Returned value HdiStatus=%u",HdiStatus);
    return HdiStatus;
}
/******************************************************************************
 * Function    :  VoViewPortEnable
 * Description :  This routine will set the blender zlist, which is capable of enable the specified viewport
 *         This function will not work for the OSD enabling because we are not maintaining the graphics viiwport states
 * Inputs      :  viewport  -> viewport identifier
 *                enable    -> Flag to set zlist with viewport or NULL entry
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/

HDI_STATUS VoViewPortEnable( uint8_t viewport, bool enable)
{
    HDI_STATUS HdiStatus = OK;
    int i,blender;
    uint8_t zlist_value;
    UBYTE err;
    int setzlist=false;

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_INTERNAL_ENTRY,"For viewport %u enable %u", viewport, enable);

    do
    {
        if(viewport>=MAX_NUM_VIEWPORT)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR," parameter error");
            HdiStatus=NOT_OK;
            break;
        }
        
        if(g_SHIM_viewports[viewport].viewport_state==VIEWPORT_ATTACHED)
        {
            for(i=0;i<g_SHIM_viewports[viewport].num_blender;++i)
            {
                setzlist=true;
                blender=g_SHIM_viewports[viewport].blender[i];

                VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_DEBUG_HIGH,"blender:%d",blender);

                if(setzlist)
                {
                    OSSemPend(g_SHIM_blenders[blender].blender_sem,OS_NO_TIMEOUT,&err);
                    if(enable)
                    {
#ifndef   SHIM_HD_VIDEO_NOT_SUPPORTED
                        /* On HD blender if image constraint is on to Blank the video don't enable Video */
                        if ((blender == HD_BLENDER) 
                           && (g_SHIM_blenders[blender].usBlender_Flags & VIDEO_BLANKED) 
                           && (g_SHIM_viewports[viewport].VideoStandardType==HD_VIDEO_VIEWPORT))
                        {
                            g_SHIM_viewports[viewport].videoBlankConstrainViewport = viewport;
                            zlist_value=BLENDER_ZLIST_ENTRY_NULL;
                        }
                        else
#endif/*SHIM_HD_VIDEO_NOT_SUPPORTED*/
                        {
                            zlist_value=viewport;
                        }

                        if ((blender == SD_BLENDER)
                           &&(g_SHIM_blenders[blender].usBlender_Flags & VIDEO_BLANKED)
                           && (g_SHIM_viewports[viewport].VideoStandardType==SD_VIDEO_VIEWPORT))
                        {
                            g_SHIM_viewports[viewport].videoBlankConstrainViewport = viewport;
                            zlist_value=BLENDER_ZLIST_ENTRY_NULL;
                        }
                    }
                    else
                    {
#ifndef SHIM_HD_VIDEO_NOT_SUPPORTED
                        /* On HD blender if image constraint is on to Blank the video don't enable Video */
                        if ((blender == HD_BLENDER) 
                           && (g_SHIM_blenders[blender].usBlender_Flags & VIDEO_BLANKED)
                           && (g_SHIM_viewports[viewport].VideoStandardType==HD_VIDEO_VIEWPORT))
                        {
                            g_SHIM_viewports[viewport].videoBlankConstrainViewport = BLENDER_ZLIST_ENTRY_NULL;
                        }
#endif /*SHIM_HD_VIDEO_NOT_SUPPORTED*/
                        /* On SD blender if image constraint is on to Blank the video don't enable Video */
                        if ((blender == SD_BLENDER)
                           &&(g_SHIM_blenders[blender].usBlender_Flags & VIDEO_BLANKED)
                           && (g_SHIM_viewports[viewport].VideoStandardType==SD_VIDEO_VIEWPORT))
                        {
                            g_SHIM_viewports[viewport].videoBlankConstrainViewport = BLENDER_ZLIST_ENTRY_NULL;
                        }
                        zlist_value=BLENDER_ZLIST_ENTRY_NULL;
                    }

/* the order of zlist for Viewports are already fixed using SHIM_GetBlenderViewportConnections*/
#if 0
                    switch(g_SHIM_viewports[viewport].type)
                    {
                      /*Only two view port is allowed*/
                    case VO_VIEWPORT_VIDEO:
                        g_SHIM_blenders[blender].pzlist[g_SHIM_viewports[viewport].zlist_position]=zlist_value;
                        break;
                    case VO_VIEWPORT_OSD:
                        g_SHIM_blenders[blender].pzlist[1]=zlist_value; /* TBD - Remove the hardcode */
                        break;
                    default:
                        VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"Invalid view port type");
                        HdiStatus=NOT_OK;
                        break;
                    }
#else
                    VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_DEBUG_HIGH,"viewport type[%d] zlist_position[%d] zlist_value[%d]",
                            g_SHIM_viewports[viewport].type, g_SHIM_viewports[viewport].zlist_position,zlist_value);
                  g_SHIM_blenders[blender].pzlist[g_SHIM_viewports[viewport].zlist_position]=zlist_value;
#endif

                    HdiStatus=setBlenderZLists(blender,g_SHIM_blenders[blender].pzlist);
                    OSSemPost(g_SHIM_blenders[blender].blender_sem);
                }
            }
        }
        else
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_DEBUG_HIGH,"viewport is not in attached state");
        }
    }while(FALSE);

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_INTERNAL_EXIT," Returned value HdiStatus=%u",HdiStatus);
    return HdiStatus;
}

HDI_STATUS HDISHIM_BlenderZlistPIPOverOSD( BOOLEAN enable )
{
    int viewport_idx;
    int viewportID;
    uint32_t blender_idx = 0;
    SHIM_VIEWPORT_t *viewport;
    uint8_t   numViewports =0;

    uint32_t graphicsViewPortZListPosition = 0;
    uint32_t graphicsViewPortZListPositionBits = 0;
    int32_t  graphicsViewPortID = -1;
    uint32_t pipViewPortZListPosition = 0;
    uint32_t pipViewPortZListPositionBits = 0;
    int32_t  pipViewPortID = -1;
    uint8_t  temp_bzlist;
    HDI_STATUS HdiStatus = OK;
    UBYTE err;

    for (blender_idx=0;blender_idx<SHIM_VIDEO_BLENDER_MAX;blender_idx++)
    {
        OSSemPend(g_SHIM_blenders[blender_idx].blender_sem,OS_NO_TIMEOUT,&err);
        if(err!=OS_NO_ERR)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"Failed to acquire semaphore for blender=%d",blender_idx);
            HdiStatus =NOT_OK;
            break;
        }

        //Get the number of viewports for the current blender
        if(g_SHIM_blenders[blender_idx].caps.version == BLENDER_CAP_V1)
        {
            numViewports = ((BlenderCapsV1*)(g_SHIM_blenders[blender_idx].caps.capability))->numViewports;
        }
#ifdef BLENDER_CAP_V2
        else if(g_SHIM_blenders[blender_idx].caps.version == BLENDER_CAP_V2)
        {
            numViewports = ((BlenderCapsV2*)(g_SHIM_blenders[blender_idx].caps.capability))->numViewports;
        }
#endif /*BLENDER_CAP_V2*/

        //Find graphics and PIP viewports for the current blender
        for (viewport_idx=0;viewport_idx <numViewports;viewport_idx++)
        {
            viewportID= g_SHIM_blenders[blender_idx].pzlistPos[viewport_idx].viewportId;
            viewport = &g_SHIM_viewports[viewportID];
            if ((viewport->type == VO_VIEWPORT_OSD))/* Graphics viewport, Currently more than one graphics viewport is not considered!! */
            {
                //Note down the zlist position of graphics viewport and its allowed bits
                graphicsViewPortID = viewportID;
                graphicsViewPortZListPositionBits = g_SHIM_blenders[blender_idx].pzlistPos[viewport_idx].zlistPositions;
                graphicsViewPortZListPosition = viewport->zlist_position;
            }
            if ((viewport->type == VO_VIEWPORT_VIDEO) && viewport->is_degraded)/* PIP video viewport */
            {
                //Note down the zlist position of PIP viewport and its allowed bits
                pipViewPortID = viewportID;
                pipViewPortZListPositionBits = g_SHIM_blenders[blender_idx].pzlistPos[viewport_idx].zlistPositions;
                pipViewPortZListPosition = viewport->zlist_position;
            }
        }
        //Interchange PIP and OSD
        if((graphicsViewPortID != -1) && (pipViewPortID != -1))
        {
            //Act on EnablePIPoverOSD request only if graphics position is above PIP in zlist
            //Act on DisablePIPoverOSD request only if graphics position is below PIP in zlist
            if( ((enable == TRUE) && (graphicsViewPortZListPosition > pipViewPortZListPosition)) ||
                    ((enable == FALSE) && (pipViewPortZListPosition > graphicsViewPortZListPosition)) )
            {
                //Check if the drivers support the change of zlist position
                if( ((1<<pipViewPortZListPosition) & graphicsViewPortZListPositionBits) && 
                        ((1<<graphicsViewPortZListPosition) & pipViewPortZListPositionBits) )
                {
                    g_SHIM_viewports[graphicsViewPortID].zlist_position = pipViewPortZListPosition;
                    g_SHIM_viewports[pipViewPortID].zlist_position = graphicsViewPortZListPosition;
                    temp_bzlist = g_SHIM_blenders[blender_idx].pzlist[pipViewPortZListPosition];
                    g_SHIM_blenders[blender_idx].pzlist[pipViewPortZListPosition] = g_SHIM_blenders[blender_idx].pzlist[graphicsViewPortZListPosition];
                    g_SHIM_blenders[blender_idx].pzlist[graphicsViewPortZListPosition] = temp_bzlist;
                    //Set the changed zlist to drivers
                    HdiStatus=setBlenderZLists(blender_idx,g_SHIM_blenders[blender_idx].pzlist);
                }
            }
        }
        OSSemPost(g_SHIM_blenders[blender_idx].blender_sem);
    }
    return HdiStatus;
}

HDI_STATUS VoViewSetPort( uint8_t viewport, int blender_idx)
{

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_INTERNAL_ENTRY,"For viewport %u blender_idx %u", viewport, blender_idx);

     g_SHIM_blenders[blender_idx].pzlist[g_SHIM_viewports[viewport].zlist_position]=viewport;
   

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_INTERNAL_EXIT,"");
      
   return OK;
}


/******************************************************************************
 * Function    :  VoViewPortVideoBlank
 * Description :  This API controls Viewport Blanking capability
 * Inputs      :  viewport  -> viewport identifier
 *                blank     -> flag to indicate blank/unblank
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
HDI_STATUS VoViewPortVideoBlank( uint8_t viewport, bool blank)
{
    HDI_STATUS HdiStatus = OK;
    int rv;
    int blankControl;
    UBYTE err;

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_INTERNAL_ENTRY,"For viewport =%d enable=%d ",viewport,blank);

    do
    {
        if((g_SHIM_viewports[viewport].type != VO_VIEWPORT_VIDEO)  ||( viewport >= MAX_NUM_VIEWPORT))
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"parameter error");
            HdiStatus =PARAMETER_ERROR;
            break;
        }

        OSSemPend(g_SHIM_viewports[viewport].viewport_sem,OS_NO_TIMEOUT, &err);
        if(err!=OS_NO_ERR)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"Failed to acquire semaphore for viewport=%d",viewport);
            HdiStatus =NOT_OK;
            break;
        }

        if(blank == (g_SHIM_viewports[viewport].usViewport_Flags & VIEWPORT_BLANKED))
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_DEBUG_HIGH,"Already in blank State");
        }
        else
        {
            if(blank)
            {
                blankControl = 1;
            }
            else
            {
                blankControl = 0;
            }
            rv = VIDEOOUT_VIEWPORT_IOCTL(g_SHIM_viewports[viewport].fd, VIEWPORT_VIDEO_BLANKING_CONTROL, blankControl);
            if(rv < 0)
            {
                VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"VIEWPORT_VIDEO_BLANKING_CONTROL ioctl failed, rv = %d, :Error message :%s (error no = %d)", rv,strerror(errno),errno);
                HdiStatus = NOT_OK;
            }
            else
            {
                if(blank)
                {
                    g_SHIM_viewports[viewport].usViewport_Flags |= VIEWPORT_BLANKED;
                }
                else
                {
                    g_SHIM_viewports[viewport].usViewport_Flags &= (~VIEWPORT_BLANKED);
                }

                VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_DEBUG_HIGH,"Blanked the video successfully");
            }

        }
        OSSemPost(g_SHIM_viewports[viewport].viewport_sem);


    }while(FALSE);
    VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_INTERNAL_EXIT," Returned value HdiStatus=%u",HdiStatus);
    return HdiStatus;
}

#if 0
/******************************************************************************
 * Function    :  VoAttachViewportToSurface
 * Description :  This routine will attach the specified surface device to the viewport provided and
 *          which may replace the existing surface if any.
 * Inputs      :  viewport_attach -> structure, which contains surface information to be attached.
 *                viewportid      -> viewport identifier
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
HDI_STATUS VoAttachViewportToSurface( ViewportAttach viewport_attach, int viewportid)
{
    HDI_STATUS HdiStatus=OK;
    UBYTE err;
    int rv;
    int attachedViewportIndex;
    
    VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_INTERNAL_ENTRY,"For surface id %d viewportid=%d",
        viewport_attach.surfaceId,viewportid);
    do
    {
        if(viewportid>=MAX_NUM_VIEWPORT)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"Invalid Viewport Id");
            HdiStatus = PARAMETER_ERROR;
            break;
        }

        /*Each surface has to call this function if it wants to attach the viewport to particular surface*/
        OSSemPend(g_SHIM_viewports[viewportid].viewport_sem,OS_NO_TIMEOUT,&err);
        if(err!=OS_NO_ERR)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"Failed to acquire semaphore for viewport %d",viewportid);
            HdiStatus=NOT_OK;
            break;
        }

        if((rv=VIDEOOUT_VIEWPORT_IOCTL(g_SHIM_viewports[viewportid].fd,VIEWPORT_ATTACH_SURFACE,&viewport_attach))==-1)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"ioctl VIEWPORT_ATTACH_SURFACE failed Error Msg :%s (err no=%d)",strerror(errno),errno);
            HdiStatus=NOT_OK;
        }
        else
        {
            g_SHIM_viewports[viewportid].viewport_state = VIEWPORT_ATTACHED;
        }

        g_SHIM_viewports[viewportid].is_used = TRUE;
        
        VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_DEBUG_LOW,"before: surface id [%d] viewportid[%d] is_used[%d] num_attachedViewport[%d]",
         viewport_attach.surfaceId, viewportid, g_SHIM_viewports[viewportid].is_used, g_SHIM_surfaces[viewport_attach.surfaceId].num_attachedViewport);
        
        attachedViewportIndex = g_SHIM_surfaces[viewport_attach.surfaceId].num_attachedViewport;
        g_SHIM_surfaces[viewport_attach.surfaceId].attachedViewport[attachedViewportIndex] = viewportid;
        ++g_SHIM_surfaces[viewport_attach.surfaceId].num_attachedViewport;        

        VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_DEBUG_LOW,"after: surface id [%d] viewportid[%d] num_attachedViewport[%d]",
         viewport_attach.surfaceId, viewportid, g_SHIM_surfaces[viewport_attach.surfaceId].num_attachedViewport);
        
        OSSemPost(g_SHIM_viewports[viewportid].viewport_sem);
    }while(FALSE);

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_INTERNAL_EXIT," Returned value HdiStatus=%u",HdiStatus);
    return HdiStatus;
}
#endif/*#if 0*/

/******************************************************************************
 * Function    :  VoAttachViewportAndUpdateToSurface
 * Description :  This routine will attach the specified surface device to the viewport provided and
 *          which may replace the existing surface if any.
 * Inputs      :  viewport_attach -> structure, which contains surface information to be attached.
 *                viewportid      -> viewport identifier
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
HDI_STATUS VoAttachViewportAndUpdateToSurface( ViewportAttach viewport_attach, int viewportid,int attachViewportIndex)
{
    HDI_STATUS HdiStatus=OK;
    UBYTE err;
    int rv;
        
    VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_INTERNAL_ENTRY,"For surface id %d viewportid=%d",
        viewport_attach.surfaceId,viewportid);
    do
    {
        if(viewportid >= MAX_NUM_VIEWPORT)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"Invalid Viewport Id");
            HdiStatus = PARAMETER_ERROR;
            break;
        }

        /*Each surface has to call this function if it wants to attach the viewport to particular surface*/
        OSSemPend(g_SHIM_viewports[viewportid].viewport_sem,OS_NO_TIMEOUT,&err);
        if(err!=OS_NO_ERR)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"Failed to acquire semaphore for viewport %d",viewportid);
            HdiStatus=NOT_OK;
            break;
        }

        if((rv=VIDEOOUT_VIEWPORT_IOCTL(g_SHIM_viewports[viewportid].fd,VIEWPORT_ATTACH_SURFACE,&viewport_attach))==-1)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"ioctl VIEWPORT_ATTACH_SURFACE failed Error Msg :%s (err no=%d)",strerror(errno),errno);
            HdiStatus=NOT_OK;
        }
        else
        {
            g_SHIM_viewports[viewportid].viewport_state = VIEWPORT_ATTACHED;
            /*The viewport is removed from other surface references*/
            VoClearViewportFromSurfaces(viewport_attach.surfaceId, viewportid);
        }

        g_SHIM_viewports[viewportid].is_used = TRUE;
        g_SHIM_viewports[viewportid].connected_surface_id = viewport_attach.surfaceId;
        /*In case of no previous attachment between the surface and viewport*/
#if 0
        if ( attachViewportIndex == -1 )
        {
            attachViewportIndex = g_SHIM_surfaces[viewport_attach.surfaceId].num_attachedViewport;
            ++g_SHIM_surfaces[viewport_attach.surfaceId].num_attachedViewport;
        }
#endif      
        g_SHIM_surfaces[viewport_attach.surfaceId].attachedViewport[attachViewportIndex] = viewportid;    /* replace with new viewport id */

        VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_DEBUG_LOW,"surface id [%d] viewportid[%d]",
                         viewport_attach.surfaceId, viewportid);
        
        OSSemPost(g_SHIM_viewports[viewportid].viewport_sem);
    }while(FALSE);

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_INTERNAL_EXIT," Returned value HdiStatus=%u",HdiStatus);
    return HdiStatus;
}

HDI_STATUS VoClearViewportFromSurfaces( int surface, int viewport )
{
   int surfcount;

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_INTERNAL_ENTRY,"For surface id %d viewportid=%d",
        surface,viewport);   

   for (surfcount = 0;surfcount < MAX_NUM_SURFACES;++surfcount)
   {
      if (surfcount != surface)
      {
         VoRemoveViewportRefFromSurface(surfcount, viewport);
      }
   }

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_INTERNAL_EXIT," Returned value HdiStatus=OK");   

   return OK;
}


HDI_STATUS VoRemoveViewportRefFromSurface(int surface,int viewport)
{
   int count,tempcount;
   
         for(count = 0;count < g_SHIM_surfaces[ surface ].num_attachedViewport; ++count)
         {
            if (g_SHIM_surfaces[ surface ].attachedViewport[count] == viewport)
            {
               tempcount = g_SHIM_surfaces[ surface ].num_attachedViewport -1 -count;

               if ( tempcount != 0 )
               {
                  memcpy(&g_SHIM_surfaces[ surface ].attachedViewport[count],&g_SHIM_surfaces[ surface ].attachedViewport[count+1],sizeof(int) * tempcount);                  
               }
               else
               {
                  g_SHIM_surfaces[ surface ].attachedViewport[count] = VO_VIEWPORT_ILLEGAL;
               }
               --g_SHIM_surfaces[ surface ].num_attachedViewport;
            }
         }

         return OK;
}

HDI_STATUS VoDeattachViewportToSurface( int Surfaceid, int viewportid)
{
    HDI_STATUS HdiStatus=OK;
    UBYTE err;

    
    VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_INTERNAL_ENTRY,"For surface id %d viewportid=%d",
        Surfaceid,viewportid);
    do
    {
        if(viewportid>=MAX_NUM_VIEWPORT)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"Invalid Viewport Id");
            HdiStatus = PARAMETER_ERROR;
            break;
        }

        /*Each surface has to call this function if it wants to attach the viewport to particular surface*/
        OSSemPend(g_SHIM_viewports[viewportid].viewport_sem,OS_NO_TIMEOUT,&err);
        if(err!=OS_NO_ERR)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"Failed to acquire semaphore for viewport %d",viewportid);
            HdiStatus=NOT_OK;
            break;
        }

        g_SHIM_viewports[viewportid].is_used = FALSE;
        g_SHIM_viewports[viewportid].connected_surface_id = -1;
        
        VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_DEBUG_LOW,"before: surface id [%d] viewportid[%d] is_used[%d] num_attachedViewport[%d]",
         Surfaceid, viewportid, g_SHIM_viewports[viewportid].is_used, g_SHIM_surfaces[Surfaceid].num_attachedViewport);
        
        VoRemoveViewportRefFromSurface(Surfaceid, viewportid);

        VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_DEBUG_LOW,"after: surface id [%d] viewportid[%d] num_attachedViewport[%d]",
         Surfaceid, viewportid, g_SHIM_surfaces[Surfaceid].num_attachedViewport);
        
        OSSemPost(g_SHIM_viewports[viewportid].viewport_sem);
    }while(FALSE);

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_INTERNAL_EXIT," Returned value HdiStatus=%u",HdiStatus);
    return HdiStatus;
}



void VoUpdateViewportToSwap( int surfaceId,int viewportid)
{
    g_SHIM_surfaces[surfaceId].swapAttachedViewport[g_SHIM_surfaces[surfaceId].num_swapAttachedViewport] = viewportid;  
    ++g_SHIM_surfaces[surfaceId].num_swapAttachedViewport;
}

void VoUpdateSwappedViewport(int surfaceId)
{
    int attachedViewportIndex, count = 0;

    for(attachedViewportIndex = 0; attachedViewportIndex < g_SHIM_surfaces[surfaceId].num_swapAttachedViewport; attachedViewportIndex++)
    {
        g_SHIM_surfaces[surfaceId].attachedViewport[attachedViewportIndex] =    g_SHIM_surfaces[surfaceId].swapAttachedViewport[attachedViewportIndex]; 
        ++count;
    }
    
    for(attachedViewportIndex = 0; attachedViewportIndex < count; attachedViewportIndex++)
    {
        --g_SHIM_surfaces[surfaceId].num_swapAttachedViewport;
    }        
}

HDI_STATUS VoCheckIfPrimaryStatusOfDecoder(uint8_t decoderPrimaryStatus, int viewportid)
{
    if(decoderPrimaryStatus == g_SHIM_viewports[viewportid].is_primary)
    {
        VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_DEBUG_HIGH,"VoCheckIfPrimaryStatusOfDecoder: status Matched!! PrimaryStatus[0/1]:%d, viewportid:%d",decoderPrimaryStatus,viewportid);

        if(g_SHIM_viewports[viewportid].viewport_state == VIEWPORT_ATTACHED)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_DEBUG_HIGH,"VoCheckIfPrimaryStatusOfDecoder: VIEWPORT_ATTACHED!!viewportid:%d",viewportid);
        }

        return OK;
    }
    VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_DEBUG_HIGH,"VoCheckIfPrimaryStatusOfDecoder: status not Matched!! PrimaryStatus[0/1]:%d, viewportid:%d",decoderPrimaryStatus,viewportid);
    return NOT_OK;
}


HDI_STATUS VoReAttachViewportToSurface( ViewportAttach viewport_attach, int viewportid)
{
    HDI_STATUS HdiStatus=OK;
    UBYTE err;
    int rv;
    
    VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_INTERNAL_ENTRY,"For surface id %d viewportid=%d",viewport_attach.surfaceId,viewportid);
    do
    {
        if(viewportid >= MAX_NUM_VIEWPORT)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"Invalid Viewport Id");
        }

        /*Each surface has to call this function if it wants to attach the viewport to particular surface*/
        OSSemPend(g_SHIM_viewports[viewportid].viewport_sem,OS_NO_TIMEOUT,&err);
        if(err!=OS_NO_ERR)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"Failed to acquire semaphore for viewport %d",viewportid);
            HdiStatus=NOT_OK;
            break;
        }

        if((rv=VIDEOOUT_VIEWPORT_IOCTL(g_SHIM_viewports[viewportid].fd,VIEWPORT_ATTACH_SURFACE,&viewport_attach))==-1)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"ioctl VIEWPORT_ATTACH_SURFACE failed Error Msg :%s (err no=%d)",strerror(errno),errno);
            HdiStatus=NOT_OK;
        }
        else
        {
            g_SHIM_viewports[viewportid].viewport_state = VIEWPORT_ATTACHED;
            g_SHIM_viewports[viewportid].connected_surface_id = viewport_attach.surfaceId;
        }
        
        OSSemPost(g_SHIM_viewports[viewportid].viewport_sem);
    }while(FALSE);

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_INTERNAL_EXIT," Returned value HdiStatus=%u",HdiStatus);
    return HdiStatus;
}

/******************************************************************************
 * Function    :  SHIM_enableBlenderZlist
 * Description :
 * Inputs      :  blender number and enable/disable flag
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
HDI_STATUS SHIM_enableBlenderZlist(int blender, bool enable)
{
    int i=0;
    uint8_t *zlist;
    int retval=OK;
    int zlist_depth=-1;
    UBYTE err;

    OSSemPend(g_SHIM_blenders[blender].blender_sem,OS_NO_TIMEOUT,&err);
    if(err!=OS_NO_ERR)
    {
        retval=NOT_OK;
    }
    else
    {
        if(enable==FALSE)
        {

        if(g_SHIM_blenders[blender].caps.version==BLENDER_CAP_V1)
        {
                    zlist_depth=((BlenderCapsV1 *)(g_SHIM_blenders[blender].caps.capability))->zListDepth;
        }
#ifdef      BLENDER_CAP_V2
            else if(g_SHIM_blenders[blender].caps.version==BLENDER_CAP_V2)
        {
                    zlist_depth=((BlenderCapsV2 *)(g_SHIM_blenders[blender].caps.capability))->zListDepth;
        }
#endif /*BLENDER_CAP_V2*/
            zlist=malloc(sizeof(uint8_t)*zlist_depth);
            if(zlist==NULL)
            {
                VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"blankallViewports :  malloc failed \n");
                retval =NOT_OK;
            }

            if(retval==OK)
            {
                for(i=0;i<zlist_depth;++i)
                {
                    zlist[i] =BLENDER_ZLIST_ENTRY_NULL;
                }

                /*   retval= setZlist(f_blenders[blender].fd,zlist);*/
                retval=setBlenderZLists(blender,zlist);
                if(retval != OK)
                {
                    VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"blankallViewports: setBlenderZLists failed  blender %d\n",blender);
                }
                free(zlist);
            }
        }
        else
        {
            zlist=g_SHIM_blenders[blender].pzlist;
            retval= setBlenderZLists(blender,zlist);
            if(retval != OK)
            {
                VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"blankallViewports: setBlenderZLists failed  blender %d\n",blender);
            }
        }
    }
    OSSemPost(g_SHIM_blenders[blender].blender_sem);

    return retval;
}
/******************************************************************************
 * Function    :  SHIM_blankallViewports
 * Description :  This routine used to set all the planes need to be enabled/disabled...hence remove/add viewports from both of the zlists
 * Inputs      :  blank flag
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/

HDI_STATUS SHIM_BlankallViewports(bool blank)
{
    int blender_no;
    HDI_STATUS retval=OK;
    bool enable;

    enable=!blank;

    for(blender_no=0;blender_no<SHIM_VIDEO_BLENDER_MAX;blender_no++)
    {
        retval = SHIM_enableBlenderZlist(blender_no,enable);
        if(retval!=OK)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"blankallViewports : SHIM_enableBlenderZlist failed blender=%d enable=%d \n");
            break;
        }
    }

    return retval;

}
/******************************************************************************
 * Function    :  SHIM_VIEWPORT_ReconfigureWindows
 * Description :  This routine used to reconfigure the output window on resolution change
 * Inputs      :  viewport   -> viewport identifier
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/

HDI_STATUS SHIM_VIEWPORT_ReconfigureWindows(DEVICE_NO decoder, uint8_t viewport)
{
    HDI_STATUS HdiStatus=OK;

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_INTERNAL_ENTRY,"viewport=%d",viewport);

    g_SHIM_viewports[viewport].usViewport_Flags |= VIEWPORT_WINDOW_RECONFIGURE;
    HdiStatus = SHIM_VIEWPORT_SetWindows(decoder, viewport);
    if(HdiStatus != OK)
    {
        VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,LOG_WARNING,"SHIM_VIEWPORT_SetWindows  returned with hdi status :%u ", HdiStatus);
    }
    VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_INTERNAL_EXIT,"HdiStatus=%lu",HdiStatus);
    return HdiStatus;
}
/******************************************************************************
 * Function    :  SHIM_VIEWPORT_SetWindows
 * Description :  This routine used to set input and output window parameters of the specified viewport
 * Inputs      :  viewport   -> viewport identifier
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/

HDI_STATUS SHIM_VIEWPORT_SetWindows(DEVICE_NO decoder, uint8_t viewport)
{
    HDI_STATUS HdiStatus = OK;
    ViewportWindowsEx defaultWindows;
    ViewportWindowsEx ConfigWindows;
    uint8_t blender;

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_INTERNAL_ENTRY,"For viewport %d", viewport);
    do
    {
        switch(g_SHIM_viewports[viewport].VideoStandardType)
        {
            case HD_VIDEO_VIEWPORT:
                HdiStatus = SHIM_BLENDER_GetHDBlenderID(&blender);
                break;
            case SD_VIDEO_VIEWPORT:
                HdiStatus = SHIM_BLENDER_GetSDBlenderID(&blender);
                break;
            default:
                HdiStatus =NOT_OK;
                break;
        }

        if( HdiStatus != OK)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"Invalid BlenderID or Viewport Video Standard = %d",
                g_SHIM_viewports[viewport].VideoStandardType);
            break;
        }

        if((g_SHIM_viewports[viewport].usViewport_Flags & VIEWPORT_INPUT_WINDOW_ENABLED) 
            && (g_SHIM_viewports[viewport].usViewport_Flags & VIEWPORT_INPUT_WINDOW_SET))
        {
            ConfigWindows.input = g_SHIM_viewports[viewport].windows.input;
        }
        else
        {
            defaultWindows.input.type = SURFACE_WINDOW_COORDINATE_TYPE_SCALAR;
            defaultWindows.input.position.x = 0;
            defaultWindows.input.position.y = 0;
            defaultWindows.input.dimension.width = WINDOW_100_PERCENT;
            defaultWindows.input.dimension.height = WINDOW_100_PERCENT;

            ConfigWindows.input = defaultWindows.input;
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_DEBUG_HIGH,"Input window not enabled, hence applying the default window size ");
            HdiStatus = NO_INPUT_WINDOW;
        }

        if((g_SHIM_viewports[viewport].usViewport_Flags & VIEWPORT_OUTPUT_WINDOW_ENABLED) 
            && (g_SHIM_viewports[viewport].usViewport_Flags & VIEWPORT_OUTPUT_WINDOW_SET))
        {
            ConfigWindows.output = g_SHIM_viewports[viewport].windows.output;
        }
        else
        {
            defaultWindows.output.type = SURFACE_WINDOW_COORDINATE_TYPE_PIXEL;
            defaultWindows.output.position.x = 0;
            defaultWindows.output.position.y = 0;
            defaultWindows.output.dimension.width =  g_SHIM_blenders[blender].dimension.width;
            defaultWindows.output.dimension.height = g_SHIM_blenders[blender].dimension.height;

            ConfigWindows.output = defaultWindows.output;

            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_DEBUG_HIGH,"Output window not enabled, hence applying the default window size ");
            HdiStatus |= NO_OUTPUT_WINDOW;
        }

        HdiStatus = SHIM_VIEWPORT_CalculateWindows(decoder, viewport, &ConfigWindows);
        if(HdiStatus != OK)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"Failed to calculate windows for viewport %d",viewport);
            break;
        }
        
        HdiStatus = SHIM_VIEWPORT_ValidateWindows(decoder, viewport, &ConfigWindows);
        if( HdiStatus != OK)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_DEBUG_HIGH,
                " Same as the existing windows and no need to configure them for viewport %d",viewport);
            HdiStatus = OK; /* We have to return OK, if there is no change in the window size */
            break;
        }

        /* TBD - Shall check for the constrain set on the viewport. Currently applying the viewport to
        avoid breaking up of the existing implementation */
        HdiStatus = SHIM_VIEWPORT_ApplyWindows(decoder, viewport,ConfigWindows);
        if(HdiStatus != OK)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"SHIM_VIEWPORT_ApplyWindows failed for viewport=%d",viewport);
        }
    }while(FALSE);

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_INTERNAL_EXIT," Returned value HdiStatus=%u",HdiStatus);
    return HdiStatus;
}

HDI_STATUS SHIM_TRANSCODER_VIEWPORT_SetWindows(DEVICE_NO decoder, uint8_t viewport,int blender)
{
    HDI_STATUS HdiStatus = OK;
    ViewportWindowsEx ConfigWindows;
    int rv;

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_INTERNAL_ENTRY,"For viewport %d", viewport);

    /*Configure the needed flags here*/  
    g_SHIM_viewports[viewport].usViewport_Flags |= VIEWPORT_WINDOW_ID_INPUT | VIEWPORT_WINDOW_ID_OUTPUT; //VIEWPORT_WINDOW_RECONFIGURE;

    /*When the Output aspect ratio is configured from CORE for transcoder this has to be changed accordingly*/  
    g_SHIM_viewports[viewport].TV_aspectRatio = gVideoDecoder[decoder].videoStatus.pel_aspect_ratio;

    
    do
    {
            ConfigWindows.input.type = SURFACE_WINDOW_COORDINATE_TYPE_SCALAR;
            ConfigWindows.input.position.x = 0;
            ConfigWindows.input.position.y = 0;
            ConfigWindows.input.dimension.width = WINDOW_100_PERCENT;
            ConfigWindows.input.dimension.height = WINDOW_100_PERCENT;

            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_DEBUG_HIGH,"input window applying the default window size ");

            ConfigWindows.output.type = SURFACE_WINDOW_COORDINATE_TYPE_PIXEL;
            ConfigWindows.output.position.x = 0;
            ConfigWindows.output.position.y = 0;
            ConfigWindows.output.dimension.width = g_SHIM_blenders[blender].dimension.width;
            ConfigWindows.output.dimension.height = g_SHIM_blenders[blender].dimension.height;

            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_DEBUG_HIGH,"Output window applying the default window size ");

        HdiStatus = SHIM_VIEWPORT_CalculateWindows(decoder, viewport, &ConfigWindows);
        if(HdiStatus != OK)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"Failed to calculate windows for viewport %d",viewport);
            break;
        }
        
        HdiStatus = SHIM_VIEWPORT_ValidateWindows(decoder, viewport, &ConfigWindows);
        if( HdiStatus != OK)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_DEBUG_HIGH,
                " Same as the existing windows and no need to configure them for viewport %d",viewport);
            HdiStatus = OK; /* We have to return OK, if there is no change in the window size */
            break;
        }
        ConfigWindows.id = VIEWPORT_WINDOW_ID_INPUT | VIEWPORT_WINDOW_ID_OUTPUT;

  VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_INTERNAL_ENTRY,"viewport=%d id:%d",viewport,ConfigWindows.id);
    rv = VIDEOOUT_VIEWPORT_IOCTL (g_SHIM_viewports[viewport].fd, VIEWPORT_SET_WINDOWS_EX, &ConfigWindows);
    if(rv < 0)
        {
        VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"VIEWPORT_SET_WINDOWS ioctl failed, rv = %d, :Error message :%s (error no = %d)", rv, strerror(errno),errno);
        HdiStatus = NOT_OK;
        }
    else
    {
        VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_DEBUG_HIGH,"input = {\n  type=%#x,\n  x=%u,\n  y=%u,\n  width=%u,\n  height=%u\n  }\n",
        ConfigWindows.input.type,
        ConfigWindows.input.position.x, ConfigWindows.input.position.y,
        ConfigWindows.input.dimension.width, ConfigWindows.input.dimension.height);
        VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_DEBUG_HIGH,"output = {\n  type=%#x,\n  x=%u,\n  y=%u,\n  width=%u,\n  height=%u\n  }\n",
        ConfigWindows.output.type,
        ConfigWindows.output.position.x, ConfigWindows.output.position.y,
        ConfigWindows.output.dimension.width, ConfigWindows.output.dimension.height);
    }
    VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_INTERNAL_EXIT," Returned value HdiStatus=%u",HdiStatus);
    }while(FALSE);

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_INTERNAL_EXIT," Returned value HdiStatus=%u",HdiStatus);
    return HdiStatus;
}


/******************************************************************************
 * Function    :  SHIM_VIEWPORT_CalculateWindows
 * Description :  This routine used to set input and output window parameters of the specified viewport
 * Inputs      :  viewport   -> viewport identifier
 *                pConfigWindows -> pointer to the Windows structure which have to be re calculated based on the video display format
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/

static HDI_STATUS SHIM_VIEWPORT_CalculateWindows(DEVICE_NO decoder, uint8_t viewport, ViewportWindowsEx *pConfigWindows)
{
    HDI_STATUS HdiStatus = OK;
    ASPECT_RATIOS InputVideoAR;

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_INTERNAL_ENTRY,"For viewport %d", viewport);

    HdiStatus = SHIMGetCurrentVideoAspectRatio(decoder,&InputVideoAR);
    if(HdiStatus != OK)
    {
        VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"Failed to get Input Video Aspect Ratio");
        InputVideoAR = g_SHIM_viewports[viewport].TV_aspectRatio;
    }

    if(InputVideoAR != g_SHIM_viewports[viewport].TV_aspectRatio)
    {
        if((InputVideoAR == AR4_3)
            &&(g_SHIM_viewports[viewport].usDisplay_Format_Flags & VIEWPORT_PILLARBOX_ENABLED)
#ifndef ASPECT_RATIO_REFACTORING
#ifdef SHIM_CONFIG_DISABLE_ASPECT_RATIO_SETTINGS_IN_PIGWINDOW
            && !(g_SHIM_viewports[viewport].usViewport_Flags & VIEWPORT_OUTPUT_WINDOW_ENABLED)
#endif
#endif /*ASPECT_RATIO_REFACTORING*/
        )
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_DEBUG_HIGH,"Pillar Box Display Format");
            pConfigWindows->output.position.x +=  (pConfigWindows->output.dimension.width/8);
            pConfigWindows->output.dimension.width -= (pConfigWindows->output.dimension.width)/4;
        }
        else if((InputVideoAR == AR16_9)
            &&(g_SHIM_viewports[viewport].usDisplay_Format_Flags & VIEWPORT_LETTERBOX_ENABLED)
#ifndef ASPECT_RATIO_REFACTORING
#ifdef SHIM_CONFIG_DISABLE_ASPECT_RATIO_SETTINGS_IN_PIGWINDOW
            && !(g_SHIM_viewports[viewport].usViewport_Flags & VIEWPORT_OUTPUT_WINDOW_ENABLED)
#endif
#endif /*ASPECT_RATIO_REFACTORING*/
             )
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_DEBUG_HIGH,"LetterBox Display Format");
            pConfigWindows->output.position.y +=  (pConfigWindows->output.dimension.height/8);
            pConfigWindows->output.dimension.height -= (pConfigWindows->output.dimension.height)/4;
        }
#ifndef ASPECT_RATIO_REFACTORING
        else if((InputVideoAR == AR16_9)
            &&(g_SHIM_viewports[viewport].usDisplay_Format_Flags & VIEWPORT_MAN_PANSCAN_ENABLED)
             )
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_DEBUG_HIGH,"Man Pan Scan Display Format");

            /*Input will change according to Man pan Scan value*/
            /* Considered Man pan Scan value as 100 */

            pConfigWindows->input.type = SURFACE_WINDOW_COORDINATE_TYPE_SCALAR;
            pConfigWindows->input.position.x = 0;
            pConfigWindows->input.position.y = 0;
            pConfigWindows->input.dimension.width = WINDOW_100_PERCENT;
            pConfigWindows->input.dimension.height = WINDOW_100_PERCENT;
        }
#endif /*ASPECT_RATIO_REFACTORING*/
        else
        {
            /* REVISIT to support VERTICAL Strech and other MSRAM*/
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_DEBUG_HIGH,"Display No Reformat");
        }
    }
    else
    {
        VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_DEBUG_HIGH,"Input video and TV aspect ratio are same and so No need to recalculate the windows");
    }

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_INTERNAL_EXIT," Returned value HdiStatus=%u",HdiStatus);
    return HdiStatus;
}
/******************************************************************************
 * Function    :  SHIM_VIEWPORT_ValidateWindows
 * Description :  This routine used to validate input and output windows for the specified viewport before set.
 *                 If they are different from the current displaying windows
 * Inputs      :  viewport       -> viewport identifier
 *                pConfigWindows -> pointer to the Windows structure which have to be validated before applying
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/

static HDI_STATUS SHIM_VIEWPORT_ValidateWindows(DEVICE_NO decoder, uint8_t viewport, ViewportWindowsEx *pConfigWindows)
{
    HDI_STATUS HdiStatus = OK;
    ViewportWindowsEx PresentWindows;

    PresentWindows  = g_SHIM_viewports[viewport].CurrentWindows;

    pConfigWindows->id = 0;

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_INTERNAL_ENTRY," For Viewport :%d",viewport);

    if((pConfigWindows->input.type == PresentWindows.input.type) &&
            (pConfigWindows->input.position.x == PresentWindows.input.position.x) &&
            (pConfigWindows->input.position.y == PresentWindows.input.position.y) &&
            (pConfigWindows->input.dimension.width == PresentWindows.input.dimension.width) &&
            (pConfigWindows->input.dimension.height == PresentWindows.input.dimension.height)
        )
    {
         VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_DEBUG_HIGH,"The Input windows configuration is already set");
         HdiStatus =NOT_OK;
    }
    else
    {
         pConfigWindows->id |= VIEWPORT_WINDOW_ID_INPUT ;
         VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_DEBUG_HIGH,"The Input window configuration has changed");
         HdiStatus =OK;
    }

    if( (pConfigWindows->output.type == PresentWindows.output.type) &&
         (pConfigWindows->output.position.x == PresentWindows.output.position.x) &&
         (pConfigWindows->output.position.y == PresentWindows.output.position.y) &&
         (pConfigWindows->output.dimension.width == PresentWindows.output.dimension.width) &&
         (pConfigWindows->output.dimension.height == PresentWindows.output.dimension.height) && !(g_SHIM_viewports[viewport].usViewport_Flags & VIEWPORT_WINDOW_RECONFIGURE)
     )
    {
        VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_DEBUG_HIGH,"The Output window configuration is already set");
        if(!(pConfigWindows->id & VIEWPORT_WINDOW_ID_INPUT))
        {
            HdiStatus =NOT_OK;
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"Both input and output window parameters are not changed");
        }
        else
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_DEBUG_HIGH,"The Output window configuration has changed");
            HdiStatus =OK;
        }
    }
    else
    {
        pConfigWindows->id |= VIEWPORT_WINDOW_ID_OUTPUT;
        if(g_SHIM_viewports[viewport].usViewport_Flags & VIEWPORT_WINDOW_RECONFIGURE)
        {
            g_SHIM_viewports[viewport].usViewport_Flags &= (~VIEWPORT_WINDOW_RECONFIGURE);/*clearing the flag after reconfiguring the window*/
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_DEBUG_HIGH,"resetting VIEWPORT_WINDOW_RECONFIGURE flag");
        }

        VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_DEBUG_HIGH,"The Output window configuration has changed");
        HdiStatus =OK;
    }

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_INTERNAL_EXIT," Returned value HdiStatus=%u",HdiStatus);
    return HdiStatus;
}

/******************************************************************************
 * Function    :  SHIM_VIEWPORT_Reset_Windows
 * Description :  This routine used to reset input and output windows.
 * Note        :  This function should be used only in tevel(security component)context
 * Inputs      :  viewport -> viewport identifier
               :  window_id -> Window id to be reset
 * Ouputs      :  None
 * Returns     :  SD_API_STATUS_OK on success
 *             :  SHIM_APV_API_STATUS_PLATFORM_ERROR on failure
 ******************************************************************************/
SHIM_APV_API_STATUS SHIM_VIEWPORT_Reset_Windows(uint8_t viewport, uint8_t window_id)
{
    SHIM_APV_API_STATUS sd_api_status = SHIM_APV_API_STATUS_OK;
    ViewportWindowsEx ConfigWindows = {0};
    int rv = 0;

    /*get current windows setting from global storage*/
    ConfigWindows = g_SHIM_viewports[viewport].CurrentWindows;
    ConfigWindows.id = window_id;

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_DEBUG_HIGH,"input = {\n  type=%#x,\n  x=%u,\n  y=%u,\n  width=%u,\n  height=%u\n  }\n",
    ConfigWindows.input.type,
    ConfigWindows.input.position.x, ConfigWindows.input.position.y,
    ConfigWindows.input.dimension.width, ConfigWindows.input.dimension.height);

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_DEBUG_HIGH,"output = {\n  type=%#x,\n  x=%u,\n  y=%u,\n  width=%u,\n  height=%u\n  }\n",
    ConfigWindows.output.type,
    ConfigWindows.output.position.x, ConfigWindows.output.position.y,
    ConfigWindows.output.dimension.width, ConfigWindows.output.dimension.height);

    rv = VIDEOOUT_VIEWPORT_IOCTL(g_SHIM_viewports[viewport].fd, VIEWPORT_SET_WINDOWS_EX, &ConfigWindows);
    if(rv < 0)
    {
        sd_api_status = SHIM_APV_API_STATUS_PLATFORM_ERROR;
        VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"VIEWPORT_SET_WINDOWS ioctl failed, rv = %d, :Error message :%s (error no = %d)", rv, strerror(errno),errno);
    }
    else
    {
        /* No Caching the windows configuration applied */
        VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_DEBUG_HIGH,"input = {\n  type=%#x,\n  x=%u,\n  y=%u,\n  width=%u,\n  height=%u\n  }\n",
        ConfigWindows.input.type,
        ConfigWindows.input.position.x, ConfigWindows.input.position.y,
        ConfigWindows.input.dimension.width, ConfigWindows.input.dimension.height);

        VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_DEBUG_HIGH,"output = {\n  type=%#x,\n  x=%u,\n  y=%u,\n  width=%u,\n  height=%u\n  }\n",
        ConfigWindows.output.type,
        ConfigWindows.output.position.x, ConfigWindows.output.position.y,
        ConfigWindows.output.dimension.width, ConfigWindows.output.dimension.height);
    }
	return sd_api_status;
}

/******************************************************************************
 * Function    :  SHIM_VIEWPORT_Override_ApplyWindows
 * Description :  This routine used to set input and output windows for the specified viewport
 * Note        :  This function should be used only in tevel(security component)context
 * Inputs      :  viewport   -> viewport identifier
 *                ConfigWindows -> pointer to the Windows structure, which is to be applied
 * Ouputs      :  None
 * Returns     :  SD_API_STATUS_OK on success
 *             :  SHIM_APV_API_STATUS_PLATFORM_ERROR on failure
 ******************************************************************************/
SHIM_APV_API_STATUS SHIM_VIEWPORT_Override_ApplyWindows(ViewportWindowsEx *ConfigWindows, uint8_t viewport)
{
    SHIM_APV_API_STATUS sd_api_status = SHIM_APV_API_STATUS_OK;
    int rv = 0;

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_DEBUG_HIGH,"input = {\n  type=%#x,\n  x=%u,\n  y=%u,\n  width=%u,\n  height=%u\n  }\n",
    ConfigWindows->input.type,
    ConfigWindows->input.position.x, ConfigWindows->input.position.y,
    ConfigWindows->input.dimension.width, ConfigWindows->input.dimension.height);

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_DEBUG_HIGH,"output = {\n  type=%#x,\n  x=%u,\n  y=%u,\n  width=%u,\n  height=%u\n  }\n",
    ConfigWindows->output.type,
    ConfigWindows->output.position.x, ConfigWindows->output.position.y,
    ConfigWindows->output.dimension.width, ConfigWindows->output.dimension.height);

    rv = VIDEOOUT_VIEWPORT_IOCTL(g_SHIM_viewports[viewport].fd, VIEWPORT_SET_WINDOWS_EX, ConfigWindows);
    if(rv < 0)
    {
        sd_api_status = SHIM_APV_API_STATUS_PLATFORM_ERROR;
        VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_DEBUG_HIGH,"\nSoftDisruption >>>> ioctl failed, rv = %d, :Error message :%s (error no = %d)\n", rv, strerror(errno),errno);
    }
    else
    {
         /* No Caching the windows configuration applied */
        VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_DEBUG_HIGH,"input = {\n  type=%#x,\n  x=%u,\n  y=%u,\n  width=%u,\n  height=%u\n  }\n",
        ConfigWindows->input.type,
        ConfigWindows->input.position.x, ConfigWindows->input.position.y,
        ConfigWindows->input.dimension.width, ConfigWindows->input.dimension.height);

        VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_DEBUG_HIGH,"output = {\n  type=%#x,\n  x=%u,\n  y=%u,\n  width=%u,\n  height=%u\n  }\n",
        ConfigWindows->output.type,
        ConfigWindows->output.position.x, ConfigWindows->output.position.y,
        ConfigWindows->output.dimension.width, ConfigWindows->output.dimension.height);
    }
    return sd_api_status;
}

/******************************************************************************
 * Function    :  SHIM_VIEWPORT_ApplyWindows
 * Description :  This routine used to set input and output windows for the specified viewport
 * Inputs      :  viewport   -> viewport identifier
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
static HDI_STATUS SHIM_VIEWPORT_ApplyWindows(DEVICE_NO decoder, uint8_t viewport, ViewportWindowsEx ConfigWindows)
{
    HDI_STATUS HdiStatus = OK;
    int rv;
#ifdef ENABLE_SECURE_DATA
    uint8_t BlenderID = BLENDER_VIDEO_STANDARD_NONE;
    SHIM_VIEWPORT_sd_t SDWndInfo = {0};
#endif

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_INTERNAL_ENTRY,"viewport=%d id:%d",viewport,ConfigWindows.id);
#ifdef SHIM_TRANSCODING_FEATURE

    if(gTransCodeInfo[0].xconnection ==XCONNECTION_INVALID ||g_SHIM_viewports[viewport].VideoStandardType==HD_VIDEO_VIEWPORT )
#endif
    {
        rv = VIDEOOUT_VIEWPORT_IOCTL (g_SHIM_viewports[viewport].fd, VIEWPORT_SET_WINDOWS_EX, &ConfigWindows);
        if(rv < 0)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"VIEWPORT_SET_WINDOWS ioctl failed, rv = %d, :Error message :%s (error no = %d)", rv, strerror(errno),errno);
            HdiStatus = NOT_OK;
        }   
        else
        {
            /* Caching the windows configuration applied */
            g_SHIM_viewports[viewport].CurrentWindows = ConfigWindows;

#ifdef ENABLE_SECURE_DATA
            g_current_viewport = viewport;

            switch(g_SHIM_viewports[viewport].VideoStandardType)
            {
                case HD_VIDEO_VIEWPORT:
                    HdiStatus = SHIM_BLENDER_GetHDBlenderID(&BlenderID);
                    break;
                case SD_VIDEO_VIEWPORT:
                    HdiStatus = SHIM_BLENDER_GetSDBlenderID(&BlenderID);
                    break;
                default:
                    HdiStatus =NOT_OK;
                    break;
            }
            SDWndInfo.viewport = viewport;
            SDWndInfo.BlenderId = BlenderID;
            SDWndInfo.CurrentWindows = ConfigWindows;

            if ( OK == OSQEasyPost(&SDWndInfo,
                                sizeof(SDWndInfo),
                                MW_CLIENT_EV_QUEUE,
                                OSGetTaskID(),
                                MW_CLIENT_TASK,
                                MW_CLIENT_EV_WINDOW_CONFIG))
            {
                VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_DEBUG_HIGH," Return value is SUCCESS");
            }
            else
            {
                VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR," Return value is FAILED !");
            }
#endif /* ENABLE_SECURE_DATA */

            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_DEBUG_HIGH,"input = {\n  type=%#x,\n  x=%u,\n  y=%u,\n  width=%u,\n  height=%u\n  }\n",
            ConfigWindows.input.type,
            ConfigWindows.input.position.x, ConfigWindows.input.position.y,
            ConfigWindows.input.dimension.width, ConfigWindows.input.dimension.height);

            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_DEBUG_HIGH,"output = {\n  type=%#x,\n  x=%u,\n  y=%u,\n  width=%u,\n  height=%u\n  }\n",
            ConfigWindows.output.type,
            ConfigWindows.output.position.x, ConfigWindows.output.position.y,
            ConfigWindows.output.dimension.width, ConfigWindows.output.dimension.height);
        }
    }
#ifdef SHIM_TRANSCODING_FEATURE

else
    
    {
                /* Caching the windows configuration applied */
                g_SHIM_viewports[viewport].CurrentWindows = ConfigWindows;
    
                VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_DEBUG_HIGH,"input = {\n  type=%#x,\n  x=%u,\n  y=%u,\n  width=%u,\n  height=%u\n  }\n",
                ConfigWindows.input.type,
                ConfigWindows.input.position.x, ConfigWindows.input.position.y,
                ConfigWindows.input.dimension.width, ConfigWindows.input.dimension.height);
    
                VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_DEBUG_HIGH,"output = {\n  type=%#x,\n  x=%u,\n  y=%u,\n  width=%u,\n  height=%u\n  }\n",
                ConfigWindows.output.type,
                ConfigWindows.output.position.x, ConfigWindows.output.position.y,
                ConfigWindows.output.dimension.width, ConfigWindows.output.dimension.height);
    }
#endif


    VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_INTERNAL_EXIT," Returned value HdiStatus=%u",HdiStatus);
    return HdiStatus;
}

/******************************************************************************
 * Function    :  SHIM_VIEWPORT_SetConstrainImageWindow
 * Description :  This routine used to set ConstrainedImage input and output windows for the specified viewport
 * Inputs      :  viewport   -> viewport identifier
 *                blender    -> blender identifier
 *                constrain      -> Flag to indicate whether the Image should be constrained
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
HDI_STATUS SHIM_VIEWPORT_SetConstrainImageWindow(DEVICE_NO decoder,uint8_t viewport,
      uint8_t blender,
      BOOLEAN constrain
      )
{
    HDI_STATUS HdiStatus = OK;
    UBYTE err;
    ViewportWindowsEx ConstrainImageWindow;
    VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_INTERNAL_ENTRY,"constrain=%d,blender=%d,viewport=%d",constrain,blender,viewport);
    do
    {
        ConstrainImageWindow.input.type = SURFACE_WINDOW_COORDINATE_TYPE_SCALAR;
        ConstrainImageWindow.input.position.x = 0;
        ConstrainImageWindow.input.position.y = 0;
        ConstrainImageWindow.input.dimension.width = WINDOW_100_PERCENT;
        ConstrainImageWindow.input.dimension.height = WINDOW_100_PERCENT;
        
        OSSemPend(g_SHIM_viewports[viewport].viewport_sem,OS_NO_TIMEOUT,&err);//g_SHIM_blenders[blender].blender_sem ??
        if(err!=OS_NO_ERR)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,LOG_ERROR," failed to acquire semaphore for viewport %d",viewport);
            HdiStatus=NOT_OK;
            break;
        }
        
        ConstrainImageWindow.output.type = SURFACE_WINDOW_COORDINATE_TYPE_PIXEL;
        
        if(constrain)
        {
            if(g_SHIM_blenders[blender].usBlender_Flags & VIDEO_CONSTRAINED)
            {
                VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,LOG_ERROR,"video already constrained for blender %d",blender);
            }
            else
            {
                ConstrainImageWindow.output.dimension.width = g_constrainResolution[blender].horizontal;
                ConstrainImageWindow.output.dimension.height = g_constrainResolution[blender].vertical;
                ConstrainImageWindow.output.position.x = (g_SHIM_blenders[blender].dimension.width/2) - (ConstrainImageWindow.output.dimension.width/2);
                ConstrainImageWindow.output.position.y = (g_SHIM_blenders[blender].dimension.height/2) - (ConstrainImageWindow.output.dimension.height/2);
                ConstrainImageWindow.id = VIEWPORT_WINDOW_ID_INPUT | VIEWPORT_WINDOW_ID_OUTPUT;
                 HdiStatus = SHIM_VIEWPORT_ApplyWindows(decoder, viewport,ConstrainImageWindow);
                if(HdiStatus!=OK)
                {
                    VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,LOG_ERROR,"SHIM_VIEWPORT_SetWindows failed ");
                }
                else
                {
                    g_SHIM_blenders[blender].usBlender_Flags |=VIDEO_CONSTRAINED;
                }
            }
        }
        else
        {
            if(!(g_SHIM_blenders[blender].usBlender_Flags & VIDEO_CONSTRAINED))
            {
                VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,LOG_ERROR,"video already unconstrained for blender %d",blender);
            }
            else
            {
                g_SHIM_blenders[blender].usBlender_Flags &=(~VIDEO_CONSTRAINED);

                HdiStatus=SHIM_VIEWPORT_SetWindows(decoder, viewport);
                if(HdiStatus!=OK)
                {
                    VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"SHIM_VIEWPORT_SetWindows failed ");
                }
            }
        }
        
        err=(UBYTE) OSSemPost(g_SHIM_viewports[viewport].viewport_sem);
        if (err!=OS_NO_ERR)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_REST_ALL,SHIM_LOG_ERROR,"OSSemPost failed");
            HdiStatus= NOT_OK;
        }
    }while(0);

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_INTERNAL_EXIT," Returned value HdiStatus=%u",HdiStatus);
    return HdiStatus;
}

/******************************************************************************
 * Function    :  SHIM_VIEWPORT_GetSDViewportID
 * Description :  This routine used to query the SD Viewportdevice identifier
 * Inputs      :  pSDViewportId_p -> pointer to hold SD Viewport ID
Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/

HDI_STATUS SHIM_VIEWPORT_GetSDViewportID(DEVICE_NO decoder, uint8_t *pSDViewportId_p)
{
    HDI_STATUS HdiStatus =NOT_OK;
    int viewport_idx, tmp_viewport_idx, surface;
    
    VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_INTERNAL_ENTRY,"");

    if (!IS_VALID_VIDEO_DECODER(decoder))
    {
        VIDEODECODER_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,
            "Invalid decoder id passed %d. (Max Decoders available = %d)",(int)decoder,MAX_NO_VIDEO_DECODER);
        return PARAMETER_ERROR;
    }    

    surface = gVideoDecoder[decoder].videoSurfaceNumber;
    
    VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,SHIM_LOG_DEBUG_HIGH,"decoder[%d] surface[%d] num_attachedViewport[%d]",
                decoder, surface, g_SHIM_surfaces[surface].num_attachedViewport);
    
    for (viewport_idx=0; viewport_idx<g_SHIM_surfaces[surface].num_attachedViewport;++viewport_idx)
    {
        tmp_viewport_idx = g_SHIM_surfaces[surface].attachedViewport[viewport_idx];
        
        VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,SHIM_LOG_DEBUG_HIGH,"idx[%d]: viewport[%d] blender[%u] isPrimary-video[%u]",
                viewport_idx, tmp_viewport_idx, g_SHIM_viewports[tmp_viewport_idx].blender[0],                  
                gVideoDecoder[decoder].isPrimaryVideo);
    
        if ( g_SHIM_viewports[tmp_viewport_idx].VideoStandardType == SD_VIDEO_VIEWPORT)
        {
            *pSDViewportId_p = tmp_viewport_idx; 
            HdiStatus = OK;
            break;
        }
    }    
   
    if(HdiStatus == OK)
    {
        VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_DEBUG_HIGH,"SD Viewport ID :%u",*pSDViewportId_p);
    }

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_INTERNAL_EXIT," Returned value HdiStatus=%u",HdiStatus);
    return HdiStatus;
}
/******************************************************************************
 * Function    :  SHIM_VIEWPORT_GetHDViewportID
 * Description :  This routine used to query the SD Viewport device identifier
 * Inputs      :   pHDViewportId_p -> pointer to hold HD ViewportID
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/

HDI_STATUS SHIM_VIEWPORT_GetHDViewportID(DEVICE_NO decoder, uint8_t *pHDViewportId_p)
{   
    HDI_STATUS HdiStatus =NOT_OK;
    int viewport_idx, tmp_viewport_idx, surface;

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_INTERNAL_ENTRY,"");

    if (!IS_VALID_VIDEO_DECODER(decoder))
    {
        VIDEODECODER_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,
            "Invalid decoder id passed %d. (Max Decoders available = %d)",(int)decoder,MAX_NO_VIDEO_DECODER);
        return PARAMETER_ERROR;
    }    

    surface = gVideoDecoder[decoder].videoSurfaceNumber;

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,SHIM_LOG_DEBUG_HIGH,"decoder[%d] surface[%d] num_attachedViewport[%d]",
                decoder,surface, g_SHIM_surfaces[surface].num_attachedViewport);

    for (viewport_idx=0; viewport_idx<g_SHIM_surfaces[surface].num_attachedViewport;++viewport_idx)
    {
        tmp_viewport_idx = g_SHIM_surfaces[surface].attachedViewport[viewport_idx];
        
        VIDEOOUT_DBG(FEATURE_VIDEOOUT_SURFACE,SHIM_LOG_DEBUG_HIGH,"idx[%d]: viewport[%d] blender[%u] isPrimary-video[%u]",
                viewport_idx, tmp_viewport_idx, g_SHIM_viewports[tmp_viewport_idx].blender[0],                  
                gVideoDecoder[decoder].isPrimaryVideo);
    
        if ( g_SHIM_viewports[tmp_viewport_idx].VideoStandardType == HD_VIDEO_VIEWPORT)
        {
            *pHDViewportId_p = tmp_viewport_idx; 
            HdiStatus = OK;            
            break;
        }
    }

    if(HdiStatus == OK)
    {
        VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_DEBUG_HIGH,"HD Viewport Id :%u",*pHDViewportId_p);
    }

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_INTERNAL_EXIT," Returned value HdiStatus=%u",HdiStatus);
    return HdiStatus;
}

#ifdef NOT_USED /* MSRAM */
/******************************************************************************
 * Function    :  VoSetOSDInputOutPutwindow
 * Description :  This routine Set the OSD input and out window for the specified vieport.
 *         This API is not required as per CDI spec for OSD or video viewport but for STBS we need it
 * Inputs      :  viewport   -> Viewport Identifier
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
void VoSetOSDInputOutPutwindow(int viewport)
{
    ViewportWindowsEx osdwindow;

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_INTERNAL_ENTRY,"For viewport :%d",viewport);

    osdwindow.id=VIEWPORT_WINDOW_ID_INPUT | VIEWPORT_WINDOW_ID_OUTPUT;

    osdwindow.input.dimension.height=576;
    osdwindow.input.dimension.width=720;
    osdwindow.input.type=SURFACE_WINDOW_COORDINATE_TYPE_PIXEL;
    osdwindow.input.position.x=0;
    osdwindow.input.position.y=0;


    osdwindow.output.dimension.height=576;
    //  osdwindow.output.dimension.width=1920;
    osdwindow.output.dimension.width=720;
    osdwindow.output.type=SURFACE_WINDOW_COORDINATE_TYPE_PIXEL;
    osdwindow.output.position.x=0;
    osdwindow.output.position.y=0;

    VIDEOOUT_VIEWPORT_IOCTL(g_SHIM_viewports[viewport].fd,VIEWPORT_SET_WINDOWS_EX,&osdwindow);
        
    VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_INTERNAL_EXIT,"");
    return;
}
#endif /* NOT_USED */

/**************************************/
/* HDI Video Output Control Functions */
/**************************************/
/* This API is obsolete for Dual display set top box .We cannot
   do valid parameter checking because height and width can vary depending on the
   different tv connected to it. This API does not have port information so we cannot make
   proper decision on which display this functionality will be achieved*/

/******************************************************************************
 * Function    :  HDISetInputVideoWindowXt
 * Description :  This allows the core to specify the area of incoming video to be displayed for the specified decoder.
 * Inputs      :  decoder  -> decoder identifier
 *         pan_horz -> Horizontal point in the incoming video which corresponds
 *                   to the top left hand corner of the area to be displayed
 *                pan_vert -> Vertical point in the incoming video which corresponds
 *                   to the top left hand corner of the area to be displayed
 *               width    -> Width of the area to be displayed
 *                height   -> Height of the area to be displayed
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/

HDI_STATUS HDISetInputVideoWindowXt( DEVICE_NO decoder,
      USHORT pan_horz,
      USHORT pan_vert,
      USHORT width,
      USHORT height
      )
{

#ifdef ASPECT_RATIO_REFACTORING
    VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,LOG_WARNING,"Status: FEATURE_NOT_SUPPORTED");
    return FEATURE_NOT_SUPPORTED;
#else
    HDI_STATUS HdiStatus = OK;
    UBYTE err;
    uint8_t  viewport;

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_INTERFACE_ENTRY,"For logical Decoder=%d pan_horz=%d pan_vert=%d width=%d height=%d",
                                    decoder,pan_horz,pan_vert,width,height);

    if (!IS_VALID_LOGICAL_DECODER(decoder))
    {
        VIDEODECODER_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"Invalid logical decoder id passed %d",
                                                    (int)decoder);
        return PARAMETER_ERROR;
    }
   
    decoder = gSHIMDecoderContext[decoder].decoderContext.VideoDecoderNr; 

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_DEBUG_HIGH,"For phyDecoder=%d pan_horz=%d pan_vert=%d width=%d height=%d",
                                    decoder,pan_horz,pan_vert,width,height);

    do
    {
        if(!IS_VALID_VIDEO_DECODER(decoder))
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR," Decoder Parameter Error");
            HdiStatus = PARAMETER_ERROR;
            break;
        }

        if((uint32_t)pan_horz + (uint32_t)width > (WINDOW_100_PERCENT + 1) ||
            (uint32_t)pan_vert + (uint32_t)height > (WINDOW_100_PERCENT+1))
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"Parameter Error");
            HdiStatus = PARAMETER_ERROR;
            break;
        }

        HdiStatus = SHIM_DENC_GetViewportID(decoder, SD, &viewport);
        if(HdiStatus !=OK)
        {
            HdiStatus =PORT_ERROR;
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"Failed to get SD Viewport Id ");
            break;
        }

        VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_DEBUG_HIGH,"viewport Id:%u",viewport);

        OSSemPend(g_SHIM_viewports[viewport].viewport_sem,OS_NO_TIMEOUT,&err);
        if(err!=OS_NO_ERR)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"Failed to acquire semaphore for viewport %d",viewport);
            HdiStatus=NOT_OK;
            break;
        }

        g_SHIM_viewports[viewport].windows.input.type = SURFACE_WINDOW_COORDINATE_TYPE_SCALAR;
        g_SHIM_viewports[viewport].windows.input.position.x = (uint32_t)pan_horz;
        g_SHIM_viewports[viewport].windows.input.position.y = (uint32_t)pan_vert;
        g_SHIM_viewports[viewport].windows.input.dimension.width = (uint32_t)width;
        g_SHIM_viewports[viewport].windows.input.dimension.height = (uint32_t)height;
        g_SHIM_viewports[viewport].usViewport_Flags |= VIEWPORT_INPUT_WINDOW_SET ;
        HdiStatus = SHIM_VIEWPORT_SetWindows(decoder, viewport);

        OSSemPost(g_SHIM_viewports[viewport].viewport_sem);

    }while(FALSE);

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_INTERFACE_EXIT," Returned value HdiStatus=%u",HdiStatus);
    return HdiStatus;
#endif /* ASPECT_RATIO_REFACTORING */
}

/******************************************************************************
 * Function    :  HDISetHDInputVideoWindowXt
 * Description :  This allows the core to specify the area of incoming video to be displayed for the specified decoder and port.
 * Inputs      :  decoder  -> decoder identifier
 *         port     -> port identifier
 *         pan_horz -> Horizontal point in the incoming video which corresponds
 *                   to the top left hand corner of the area to be displayed
 *                pan_vert -> Vertical point in the incoming video which corresponds
 *                   to the top left hand corner of the area to be displayed
 *               width    -> Width of the area to be displayed
 *                height   -> Height of the area to be displayed
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/

HDI_STATUS HDISetHDInputVideoWindowXt( DEVICE_NO decoder,
      AV_PORT   port,
      USHORT pan_horz,
      USHORT pan_vert,
      USHORT width,
      USHORT height
      )
{
    HDI_STATUS HdiStatus = OK;
    UBYTE err;
    uint8_t viewport;
    
    VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_INTERFACE_ENTRY,"For logical Decoder=%d port=%d pan_horz=%d pan_vert=%d width=%d height=%d",
                                                            decoder,port,pan_horz,pan_vert,width,height);
    
    if (!IS_VALID_LOGICAL_DECODER(decoder))
    {
        VIDEODECODER_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"Invalid logical decoder id passed %d",
                                                    (int)decoder);
        return PARAMETER_ERROR;
    }

    decoder     = gSHIMDecoderContext[decoder].decoderContext.VideoDecoderNr; 

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_DEBUG_HIGH,"For phyDecoder=%d port=%d pan_horz=%d pan_vert=%d width=%d height=%d",
                                                            decoder,port,pan_horz,pan_vert,width,height);
    
    do
    {
        if(!IS_VALID_VIDEO_DECODER(decoder))
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR," decoder Parameter Error");
            HdiStatus = PARAMETER_ERROR;
            break;
        }

        if((uint32_t)pan_horz + (uint32_t)width > (WINDOW_100_PERCENT + 1) ||
            (uint32_t)pan_vert + (uint32_t)height > (WINDOW_100_PERCENT + 1))
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"Parameter Error");
            HdiStatus = PARAMETER_ERROR;
            break;
        }
        if(!(g_SHIM_reservedPorts & AV_PORT_TO_BIT(port)))
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"Port is not reserved");
            HdiStatus=PORT_ERROR;
            break;
        }
        switch(port)
        { 
#ifdef SHIM_CONFIG_DENC_CONFIG_MODE         
        case SD:
        case RGBHV:
        case YPrPb:
#ifndef ASPECT_RATIO_REFACTORING
            if(port == YPrPb)
            {
                if(SHIM_GetYPrPbPortConfiguration() != SHIM_HD_YUV_COMPONENT)
                {
                    VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"HDISetHDInputVideoWindowXt : HD YPrPb Port is not enabled\n");
                    return OK;
                }
            }
#endif /* ASPECT_RATIO_REFACTORING */
            HdiStatus = SHIM_DENC_GetViewportID(decoder, port, &viewport);
            if(HdiStatus !=OK)
            {
               HdiStatus =PORT_ERROR;
               VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"Failed to get Viewport Id ");
            }
            break;
#endif /* SHIM_CONFIG_DENC_CONFIG_MODE  */            
        case DVI:
        case HDMI:

            HdiStatus = SHIM_VIEWPORT_GetHDViewportID(decoder, &viewport);
            if(HdiStatus !=OK)
            {
               VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"Failed to get HD Viewport  Id");
            }
            break;
        default:
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"Port not supported by hardware");
            HdiStatus = HARDWARE_RESTRICTION;
        }

        if(HdiStatus==OK)
        {

            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_DEBUG_HIGH," Viewport Id:%u",viewport);
            OSSemPend(g_SHIM_viewports[viewport].viewport_sem,OS_NO_TIMEOUT,&err);
            if(err!=OS_NO_ERR)
            {
                VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"Failed to acquire semaphore for viewport %d",viewport);
                HdiStatus=NOT_OK;
                break;
            }

            g_SHIM_viewports[viewport].windows.input.type = SURFACE_WINDOW_COORDINATE_TYPE_SCALAR;
            g_SHIM_viewports[viewport].windows.input.position.x = (uint32_t)pan_horz;
            g_SHIM_viewports[viewport].windows.input.position.y = (uint32_t)pan_vert;
            g_SHIM_viewports[viewport].windows.input.dimension.width = (uint32_t)width;
            g_SHIM_viewports[viewport].windows.input.dimension.height = (uint32_t)height;
            g_SHIM_viewports[viewport].usViewport_Flags |= VIEWPORT_INPUT_WINDOW_SET ;

            HdiStatus = SHIM_VIEWPORT_SetWindows(decoder, viewport);
            OSSemPost(g_SHIM_viewports[viewport].viewport_sem);
        }

    }while(FALSE);

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_INTERFACE_EXIT," Returned value HdiStatus=%u",HdiStatus);
    return HdiStatus;
}

/* This API is obsolete for Dual display set top box .We cannot
   do valid parameter checking because height and width can vary depending on the
   different tv connected to it. This API does not have port information so we cannot make
   proper decision on which display this functionality will be achieved*/

/******************************************************************************
 * Function    :  HDISetOutputVideoWindowXt
 * Description :  This allows the core to specify where on the TV display to show the incoming video for the specified decoder.
 * Inputs      :  decoder -> decoder identifier
 *         x       -> Absolute x coordinate (in pixels) of the top left hand corner of the output window
 *                y       -> Absolute y coordinate (in pixels) of the top left hand corner of the output window
 *                width   -> Width (in pixels) of the output window
 *                height  -> Height (in pixels) of the output window
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/

HDI_STATUS HDISetOutputVideoWindowXt( DEVICE_NO decoder,
      USHORT x,
      USHORT y,
      USHORT width,
      USHORT height
      )
{
#ifdef ASPECT_RATIO_REFACTORING
    VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,LOG_WARNING,"Status: FEATURE_NOT_SUPPORTED");
    return FEATURE_NOT_SUPPORTED;
#else
    HDI_STATUS HdiStatus = OK;
    UBYTE err;
    uint8_t viewport, blender;

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_INTERFACE_ENTRY,"For logical Decoder=%d x=%d y=%d width=%d height=%d",decoder,x,y,width,height);
    
    if (!IS_VALID_LOGICAL_DECODER(decoder))
    {
        VIDEODECODER_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"Invalid logical decoder id passed %d",
                                                    (int)decoder);
        return PARAMETER_ERROR;
    }

    decoder     = gSHIMDecoderContext[decoder].decoderContext.VideoDecoderNr; 

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_DEBUG_HIGH,"For phyDecoder=%d x=%d y=%d width=%d height=%d",decoder,x,y,width,height);
    
    do
    {
        if(!IS_VALID_VIDEO_DECODER(decoder))
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"decoder Parameter Error");
            HdiStatus = PARAMETER_ERROR;
            break;
        }

        HdiStatus = SHIM_DENC_GetViewportID(decoder, SD, &viewport);
        if(HdiStatus !=OK)
        {       
            HdiStatus =PORT_ERROR;                
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"Failed to get SD Viewport Id ");
            break;          
        }


        HdiStatus = SHIM_BLENDER_GetSDBlenderID(&blender);
        if(HdiStatus !=OK)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"Failed to get SD Blender ID");
            break;
        }
        VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_DEBUG_HIGH," Blender Id:%u and viewport Id:%u",blender,viewport);

        OSSemPend(g_SHIM_viewports[viewport].viewport_sem,OS_NO_TIMEOUT,&err);
        if(err!=OS_NO_ERR)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"Failed to acquire semaphore for viewport %d",viewport);
            HdiStatus=NOT_OK;
            break;
        }
        VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_DEBUG_HIGH,"viewport id for windowing =%d",viewport);
        if((width==0) && (height==0))
        {
            width=g_SHIM_blenders[blender].dimension.width;
            height=g_SHIM_blenders[blender].dimension.height;
        }
        g_SHIM_viewports[viewport].windows.output.type = SURFACE_WINDOW_COORDINATE_TYPE_PIXEL;
        g_SHIM_viewports[viewport].windows.output.position.x = x;
        g_SHIM_viewports[viewport].windows.output.position.y = y;
        g_SHIM_viewports[viewport].windows.output.dimension.width = width;
        g_SHIM_viewports[viewport].windows.output.dimension.height = height;
        g_SHIM_viewports[viewport].usViewport_Flags |= VIEWPORT_OUTPUT_WINDOW_SET ;

        HdiStatus = SHIM_VIEWPORT_SetWindows(decoder, viewport);
        OSSemPost(g_SHIM_viewports[viewport].viewport_sem);
    }while(FALSE);

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_INTERFACE_EXIT," Returned value HdiStatus=%u",HdiStatus);
    return HdiStatus;
#endif /* ASPECT_RATIO_REFACTORING */
}

/******************************************************************************
 * Function    :  HDISetHDOutputVideoWindowXt
 * Description :  This allows the core to specify where on the TV display to show the incoming video for the specified decoder and port.
 * Inputs      :  decoder  -> Decoder identifier
 *         port     -> port identifier
 *         x        -> Absolute x coordinate (in pixels) of the top left hand corner of the output window
 *                y        -> Absolute y coordinate (in pixels) of the top left hand corner of the output window
 *               width    -> Width of the area to be displayed
 *                height   -> Height of the area to be displayed
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/

HDI_STATUS HDISetHDOutputVideoWindowXt( DEVICE_NO decoder,
      AV_PORT port,
      USHORT x,
      USHORT y,
      USHORT width,
      USHORT height
      )
{
    HDI_STATUS HdiStatus = OK;
    UBYTE err;
    uint8_t viewport, blender;

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_INTERFACE_ENTRY,"For logical Decoder=%d port=%d x=%d y=%d width=%d height=%d",
                            decoder,port,x,y,width,height);
    
    if (!IS_VALID_LOGICAL_DECODER(decoder))
    {
        VIDEODECODER_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"Invalid logical decoder id passed %d",
                                                    (int)decoder);
        return PARAMETER_ERROR;
    }
    
    decoder     = gSHIMDecoderContext[decoder].decoderContext.VideoDecoderNr; 

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_DEBUG_HIGH,"For phyDecoder=%d port=%d x=%d y=%d width=%d height=%d",
                            decoder,port,x,y,width,height);
    
    do
    {
        if(!IS_VALID_VIDEO_DECODER(decoder))
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"Parameter Error");
            HdiStatus = PARAMETER_ERROR;
            break;
        }

        if(!(g_SHIM_reservedPorts & AV_PORT_TO_BIT(port)))
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"Port is not reserved");
            HdiStatus=PORT_ERROR;
            break;
        }
        switch(port)
        {
#ifdef SHIM_CONFIG_DENC_CONFIG_MODE         
        case SD:
        case RGBHV:
        case YPrPb:
#ifndef ASPECT_RATIO_REFACTORING
             if(port == YPrPb)
                   {
                if(SHIM_GetYPrPbPortConfiguration() != SHIM_HD_YUV_COMPONENT)
                   {
                     VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"HDISetHDOutputVideoWindowXt : HD YPrPb Port is not enabled\n");
                     return OK;
                   }
              }
#endif /* ASPECT_RATIO_REFACTORING */
            HdiStatus = SHIM_DENC_GetViewportID(decoder, port,  &viewport);
            if(HdiStatus !=OK)
            {
               HdiStatus =PORT_ERROR;
               VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"Failed to get Viewport Id ");
            }
            break;
#endif /* SHIM_CONFIG_DENC_CONFIG_MODE  */            
        case DVI:
        case HDMI:

            HdiStatus = SHIM_VIEWPORT_GetHDViewportID(decoder, &viewport);
            if(HdiStatus !=OK)
            {
               VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"Failed to get HD Viewport  Id");
            }
            break;
        default:
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"Port not supported by hardware");
            HdiStatus = HARDWARE_RESTRICTION;
        }
        if(HdiStatus==OK)
        {
            OSSemPend(g_SHIM_viewports[viewport].viewport_sem,OS_NO_TIMEOUT,&err);
            if(err!=OS_NO_ERR)
            {
                VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"Failed to acquire semaphore for viewport %d",viewport);
                HdiStatus=NOT_OK;
                break;
            }

            switch(g_SHIM_viewports[viewport].VideoStandardType)
            {
            case HD_VIDEO_VIEWPORT:
               HdiStatus = SHIM_BLENDER_GetHDBlenderID(&blender);
               break;
            case SD_VIDEO_VIEWPORT:
               HdiStatus = SHIM_BLENDER_GetSDBlenderID(&blender);
               break;
            default:
               HdiStatus =NOT_OK;
               VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"Invalid Viewport Video Standard");
               break;

            }

            if(HdiStatus == OK)
            {
                
                VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_DEBUG_HIGH," Blender Id:%u and viewport Id:%u",blender,viewport);
         VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_DEBUG_HIGH,"g_SHIM_blenders[blender].dimension.width is %d***g_SHIM_blenders[blender].dimension.height is %d",g_SHIM_blenders[blender].dimension.width,g_SHIM_blenders[blender].dimension.height);
#ifdef SHIM_TRANSCODING_FEATURE             
        if(g_SHIM_viewports[viewport].VideoStandardType!=SD_VIDEO_VIEWPORT)
#endif        
        {
                    if((x+width) > g_SHIM_blenders[blender].dimension.width ||(y+ height) > g_SHIM_blenders[blender].dimension.height)
                    {
                        VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_WARNING," Parameter Error But returning success ");
                        OSSemPost(g_SHIM_viewports[viewport].viewport_sem);
                        VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_INTERFACE_EXIT," Returning value HdiStatus=%u",HdiStatus);
                        return HdiStatus;
                    }

                    if((width==0) && (height==0))
                    {
                       width=g_SHIM_blenders[blender].dimension.width;
                       height=g_SHIM_blenders[blender].dimension.height;
                    }
        }

        
                VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_DEBUG_HIGH,"viewport id for windowing =%d",viewport);
        
                g_SHIM_viewports[viewport].windows.output.type = SURFACE_WINDOW_COORDINATE_TYPE_PIXEL;
                g_SHIM_viewports[viewport].windows.output.position.x = x;
                g_SHIM_viewports[viewport].windows.output.position.y = y;
                g_SHIM_viewports[viewport].windows.output.dimension.width = width;
                g_SHIM_viewports[viewport].windows.output.dimension.height = height;
                g_SHIM_viewports[viewport].usViewport_Flags |= VIEWPORT_OUTPUT_WINDOW_SET ;
                HdiStatus = SHIM_VIEWPORT_SetWindows(decoder, viewport);
            }
            OSSemPost(g_SHIM_viewports[viewport].viewport_sem);
        }
    }while(FALSE);

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_INTERFACE_EXIT," Returned value HdiStatus=%u",HdiStatus);
    return HdiStatus;
}

/* This API is obsolete for Dual display set top box .We cannot
   do valid parameter checking because height and width can vary depending on the
   different tv connected to it. This API does not have port information so we cannot make
   proper decision on which display this functionality will be achieved*/

/******************************************************************************
 * Function    :  HDIMoveOutputVideoWindowXt
 * Description :  This allows the core to move the current output window to the specified
 *           position in the specified number of steps for the specified decoder.
 * Inputs      :  decoder -> decoder identifier
 *         x       -> Absolute x coordinate (in pixels) of the top left hand corner
 *                   of the output window
 *                y       -> Absolute y coordinate (in pixels) of the top left hand corner
 *                   of the output window
 *                width   -> Width (in pixels) of the output window
 *                height  -> Height (in pixels) of the output window
 *                steps   -> Number of steps taken for the transition
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/

HDI_STATUS HDIMoveOutputVideoWindowXt( DEVICE_NO decoder,
      USHORT x,
      USHORT y,
      USHORT width,
      USHORT height,
      USHORT steps
      )
{
#ifdef ASPECT_RATIO_REFACTORING
    VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,LOG_WARNING,"Status: FEATURE_NOT_SUPPORTED");
    return FEATURE_NOT_SUPPORTED;
#else
    HDI_STATUS HdiStatus = OK;
    uint8_t viewport,blender ;
    int i;
    int32_t xStep;
    int32_t yStep;
    int32_t widthStep;
    int32_t heightStep;
    UBYTE err;

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_INTERFACE_ENTRY,"For logical Decoder=%d x=%d y=%d width=%d height=%d step=%d",
                                                decoder,x,y,width,height,steps);

    if (!IS_VALID_LOGICAL_DECODER(decoder))
    {
        VIDEODECODER_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"Invalid logical decoder id passed %d",
                                                    (int)decoder);
        return PARAMETER_ERROR;
    }

    decoder     = gSHIMDecoderContext[decoder].decoderContext.VideoDecoderNr; 

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_DEBUG_HIGH,"For phyDecoder=%d x=%d y=%d width=%d height=%d step=%d",
                                                decoder,x,y,width,height,steps);    
    do
    {
        if(!IS_VALID_VIDEO_DECODER(decoder)
            ||(steps <=0)) 
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR," Parameter Error");
            HdiStatus =PARAMETER_ERROR;
            break;
        }
        HdiStatus = SHIM_DENC_GetViewportID(decoder, SD, &viewport);
        if(HdiStatus !=OK)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"Failed to get SD Viewport Id ");
            break;
        }
        HdiStatus = SHIM_BLENDER_GetSDBlenderID(&blender);
        if(HdiStatus !=OK)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"Failed to get SD Blender ID");
            break;
        }
        OSSemPend(g_SHIM_viewports[viewport].viewport_sem,OS_NO_TIMEOUT,&err);
        if(err!=OS_NO_ERR)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"Failed to acquire semaphore for viewport %d",viewport);
            HdiStatus=NOT_OK;
            break;
        }

        VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_DEBUG_HIGH," Blender Id:%u and viewport Id:%u",blender,viewport);

        g_SHIM_viewports[viewport].windows.output.type = SURFACE_WINDOW_COORDINATE_TYPE_PIXEL;
        if((width==0) && (height==0))
        {
            width=g_SHIM_blenders[blender].dimension.width;
            height=g_SHIM_blenders[blender].dimension.height;
        }

        xStep = x/steps;
        yStep = y/steps;
        widthStep = width/steps;
        heightStep = height/steps;

        for(i = 0; i < steps; i++)
        {
            /* Update the output video window */
            g_SHIM_viewports[viewport].windows.output.position.x += xStep;
            g_SHIM_viewports[viewport].windows.output.position.y += yStep;
            g_SHIM_viewports[viewport].windows.output.dimension.width += widthStep;
            g_SHIM_viewports[viewport].windows.output.dimension.height += heightStep;
            g_SHIM_viewports[viewport].usViewport_Flags |= VIEWPORT_OUTPUT_WINDOW_SET ;

            HdiStatus = SHIM_VIEWPORT_SetWindows(decoder, viewport);

            OSTimeDly(WINDOW_MOVE_DELAY);
        }
        OSSemPost(g_SHIM_viewports[viewport].viewport_sem);
    }while(FALSE);

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_INTERFACE_EXIT," Returned value HdiStatus=%u",HdiStatus);
    return HdiStatus;
#endif /* ASPECT_RATIO_REFACTORING */
}

/******************************************************************************
 * Function    :  HDIMoveHDOutputVideoWindowXt
 * Description :  This allows the core to move the current output window to the specified
 *                   position in the specified number of steps for the specified decoder and port.
 * Inputs      :  decoder -> decoder identifier
 *                port    -> port identifier
 *         x       -> Absolute x coordinate (in pixels) of the top left hand corner
 *                   of the output window
 *                y       -> Absolute y coordinate (in pixels) of the top left hand corner
 *                   of the output window
 *                width   -> Width (in pixels) of the output window
 *                height  -> Height (in pixels) of the output window
 *                steps   -> Number of steps taken for the transition
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/

HDI_STATUS HDIMoveHDOutputVideoWindowXt ( DEVICE_NO decoder,
      AV_PORT port,
      USHORT x,
      USHORT y,
      USHORT width,
      USHORT height,
      USHORT steps
      )
{
    HDI_STATUS HdiStatus = OK;
    uint8_t viewport,blender;
#ifdef REVISIT
    int i;
    int32_t xStep;
    int32_t yStep;
    int32_t widthStep;
    int32_t heightStep;
#endif
    UBYTE err;

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_INTERFACE_ENTRY,"For logical Decoder=%d port=%d x=%d y=%d width=%d height=%d step=%d",
                                        decoder,port,x,y,width,height,steps);
    
    if (!IS_VALID_LOGICAL_DECODER(decoder))
    {
        VIDEODECODER_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"Invalid logical decoder id passed %d",
                                                    (int)decoder);
        return PARAMETER_ERROR;
    }

    decoder     = gSHIMDecoderContext[decoder].decoderContext.VideoDecoderNr; 

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_DEBUG_HIGH,"For phyDecoder=%d port=%d x=%d y=%d width=%d height=%d step=%d",
                                        decoder,port,x,y,width,height,steps);
    
    do
    {
        if(!IS_VALID_VIDEO_DECODER(decoder)
            || (steps <=0) ) 
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"Decoder Parameter Error");
            HdiStatus =PARAMETER_ERROR;
            break;
        }
        if(!(g_SHIM_reservedPorts & AV_PORT_TO_BIT(port)))
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"Port is not reserved");
            HdiStatus = PORT_ERROR;
            break;
        }
        switch(port)
        {
#ifdef SHIM_CONFIG_DENC_CONFIG_MODE         
        case SD:
        case RGBHV:
        case YPrPb:
#ifndef ASPECT_RATIO_REFACTORING
            if(port == YPrPb)
            {
                if(SHIM_GetYPrPbPortConfiguration() != SHIM_HD_YUV_COMPONENT)
                {
                    VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"HDIMoveHDOutputVideoWindowXt : HD YPrPb Port is not enabled\n");
                    return OK;
                }
            }
#endif /* ASPECT_RATIO_REFACTORING */
            HdiStatus = SHIM_DENC_GetViewportID(decoder, port,  &viewport);
            if(HdiStatus !=OK)
            {
               VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"Failed to get Viewport Id ");
            }
            break;
#endif /* SHIM_CONFIG_DENC_CONFIG_MODE  */            
        case DVI:
        case HDMI:

            HdiStatus = SHIM_VIEWPORT_GetHDViewportID(decoder, &viewport);
            if(HdiStatus !=OK)
            {
               VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"Failed to get HD Viewport  Id");
            }
            break;
        default:
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"Port not supported by hardware");
            HdiStatus = HARDWARE_RESTRICTION;
        }

        if(HdiStatus==OK)
        {
            OSSemPend(g_SHIM_viewports[viewport].viewport_sem,OS_NO_TIMEOUT,&err);
            if(err!=OS_NO_ERR)
            {
                VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"Failed to acquire semaphore for viewport %d",viewport);
                HdiStatus=NOT_OK;
                break;
            }

            switch(g_SHIM_viewports[viewport].VideoStandardType)
            {
            case HD_VIDEO_VIEWPORT:
                HdiStatus = SHIM_BLENDER_GetHDBlenderID(&blender);
                break;
            case SD_VIDEO_VIEWPORT:
                HdiStatus = SHIM_BLENDER_GetSDBlenderID(&blender);
                break;
            default:
                HdiStatus =NOT_OK;
                VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"Invalid Viewport Video Standard");
                break;

            }

            if(HdiStatus == OK)
            {
                VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_DEBUG_HIGH," Blender Id:%u and viewport Id:%u",blender,viewport);
                if((x+width) > g_SHIM_blenders[blender].dimension.width ||(y+ height) > g_SHIM_blenders[blender].dimension.height)
                {
                   VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"Parameter Error ");
                   HdiStatus = PARAMETER_ERROR;
                   break;
                }

                if((width==0) && (height==0))
                {
                   width=g_SHIM_blenders[blender].dimension.width;
                   height=g_SHIM_blenders[blender].dimension.height;
                }

                g_SHIM_viewports[viewport].windows.output.type = SURFACE_WINDOW_COORDINATE_TYPE_PIXEL;

                VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_DEBUG_HIGH,"viewport id for windowing =%d",viewport);

                g_SHIM_viewports[viewport].windows.output.position.x = x;
                g_SHIM_viewports[viewport].windows.output.position.y = y;
                g_SHIM_viewports[viewport].windows.output.dimension.width = width;
                g_SHIM_viewports[viewport].windows.output.dimension.height = height;
                g_SHIM_viewports[viewport].usViewport_Flags |= VIEWPORT_OUTPUT_WINDOW_SET;
                HdiStatus = SHIM_VIEWPORT_SetWindows(decoder, viewport);

#ifdef REVISIT

                if(!(g_SHIM_viewports[viewport].usViewport_Flags & VIEWPORT_OUTPUT_WINDOW_ENABLED))
                {

                    VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_DEBUG_HIGH,"viewport id for windowing =%d",viewport);

                    g_SHIM_viewports[viewport].windows.output.position.x = x;
                    g_SHIM_viewports[viewport].windows.output.position.y = y;
                    g_SHIM_viewports[viewport].windows.output.dimension.width = width;
                    g_SHIM_viewports[viewport].windows.output.dimension.height = height;
                    g_SHIM_viewports[viewport].usViewport_Flags |= VIEWPORT_OUTPUT_WINDOW_SET;
                    HdiStatus = SHIM_VIEWPORT_SetWindows(decoder, viewport);

                }
                else
                {
                    xStep = x / steps;
                    yStep = y / steps;
                    widthStep = width / steps;
                    heightStep = height / steps;

                    for(i = 0; i < steps; i++)
                    {
                        /* Update the output video window */
                        g_SHIM_viewports[viewport].windows.output.position.x += xStep;
                        g_SHIM_viewports[viewport].windows.output.position.y += yStep;
                        g_SHIM_viewports[viewport].windows.output.dimension.width += widthStep;
                        g_SHIM_viewports[viewport].windows.output.dimension.height += heightStep;
                        g_SHIM_viewports[viewport].usViewport_Flags |= VIEWPORT_OUTPUT_WINDOW_SET ;

                        HdiStatus = SHIM_VIEWPORT_SetWindows(decoder, viewport);

                        OSTimeDly(WINDOW_MOVE_DELAY);
                    }
                }
#endif /* REVISIT */
            }
            OSSemPost(g_SHIM_viewports[viewport].viewport_sem);
        }
    }while(FALSE);

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_INTERFACE_EXIT," Returned value HdiStatus=%u",HdiStatus);
    return HdiStatus;
}

/* This API is obsolete for Dual display set top box .We cannot
   do valid parameter checking because height and width can vary depending on the
   different tv connected to it. This API does not have port information so we cannot make
   proper decision on which display this functionality will be achieved*/
/******************************************************************************
 * Function    :  HDIEnableIOVideoWindowsXt
 * Description :  This allows the core to enable or disable the input and output video windows for the specified decoder.
 * Inputs      :  decoder       -> decoder identifier
 *                input_enable  -> Indicates whether or not the input video window should be enabled
 *                output_enable -> Indicates whether or not the output video window should be enabled
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 *                NO_INPUT_WINDOW/NO_OUTPUT_WINDOW - If window is enabled, but window dimensions are not set.
 ******************************************************************************/

HDI_STATUS HDIEnableIOVideoWindowsXt( DEVICE_NO decoder,
      BOOLEAN input_enable,
      BOOLEAN output_enable
      )
{
#ifdef ASPECT_RATIO_REFACTORING
    VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,LOG_WARNING,"Status: FEATURE_NOT_SUPPORTED");
    return FEATURE_NOT_SUPPORTED;
#else
    HDI_STATUS HdiStatus = OK;
    UBYTE err;
    uint8_t viewport;

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_INTERFACE_ENTRY,"For logical decoder=%d input_enable=%d output_enable=%d",
                                                decoder,input_enable,output_enable);
    
    if (!IS_VALID_LOGICAL_DECODER(decoder))
    {
        VIDEODECODER_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"Invalid logical decoder id passed %d",
                                                    (int)decoder);
        return PARAMETER_ERROR;
    }

    decoder     = gSHIMDecoderContext[decoder].decoderContext.VideoDecoderNr; 
    
    VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_INTERFACE_ENTRY,"For phyDecoder=%d input_enable=%d output_enable=%d",
                                                decoder,input_enable,output_enable);
    
    do
    {
        if(!IS_VALID_VIDEO_DECODER(decoder))
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"Decoder Parameter Error");
            HdiStatus = PARAMETER_ERROR;
            break;
        }

        if((!IS_BOOL(input_enable)) || (!IS_BOOL(output_enable)))
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR," Parameter Error");
            HdiStatus = PARAMETER_ERROR;
            break;
        }
        HdiStatus = SHIM_DENC_GetViewportID(decoder, SD, &viewport);
        if(HdiStatus !=OK)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"Failed to get SD Viewport Id ");
            break;
        }
        VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_DEBUG_HIGH," Viewport Id:%u",viewport);

        OSSemPend(g_SHIM_viewports[viewport].viewport_sem,OS_NO_TIMEOUT,&err);
        if(err!=OS_NO_ERR)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"Failed to acquire semaphore for viewport %d",viewport);
            HdiStatus=NOT_OK;
            break;
        }

#ifdef HDI_SPEC_VALIDATION
        /* If input_enable is set to true, but input window is not set, then we have to return NO_INPUT_WINDOW */
        if ((input_enable) && !(g_SHIM_viewports[viewport].usViewport_Flags & VIEWPORT_INPUT_WINDOW_SET))
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"Input_enable set, but input window is not set for viewport (%d). Returning NO_INPUT_WINDOW\r\n",viewport);
            OSSemPost(g_SHIM_viewports[viewport].viewport_sem);
            HdiStatus = NO_INPUT_WINDOW;
            break;
        }

        /* If input_enable is set to false and input window is not set, then we have to return OK */
        if (!(input_enable) && !(g_SHIM_viewports[viewport].usViewport_Flags & VIEWPORT_INPUT_WINDOW_SET))
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_DEBUG_HIGH,"Input_enable is disabled and input window is not set for viewport (%d). Returning OK \r\n",viewport);
            OSSemPost(g_SHIM_viewports[viewport].viewport_sem);
            HdiStatus = OK;
            break;
        }

        /* If output_enable is set to true, but output window is not set, then we have to return NO_INPUT_WINDOW */
        if ((output_enable) && !(g_SHIM_viewports[viewport].usViewport_Flags & VIEWPORT_OUTPUT_WINDOW_SET))
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"Output_enable is set, but output window is not set for viewport (%d). Returning NO_OUTPUT_WINDOW\r\n",viewport);
            OSSemPost(g_SHIM_viewports[viewport].viewport_sem);
            HdiStatus = NO_OUTPUT_WINDOW;
            break;
        }

        /* If output_enable is set to false and output window is not set, then we have to return OK */
        if (!(output_enable) && !(g_SHIM_viewports[viewport].usViewport_Flags & VIEWPORT_OUTPUT_WINDOW_SET))
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_DEBUG_HIGH,"Output_enable is disabled and output window is not set for viewport (%d). Returning OK \r\n",viewport);
            OSSemPost(g_SHIM_viewports[viewport].viewport_sem);
            HdiStatus = OK;
            break;
        }
#endif
        if(input_enable)
        {
            /* If input_enable is true and input window is set, we have to enable the input video window */
            g_SHIM_viewports[viewport].usViewport_Flags |= VIEWPORT_INPUT_WINDOW_ENABLED ;
        }
        else
        {
            /* If input_enable is false and input window is set, we have to disable the input video window */
            g_SHIM_viewports[viewport].usViewport_Flags &= (~VIEWPORT_INPUT_WINDOW_ENABLED) ;
        }

        if(output_enable)
        {
            /* If output_enable is true and output window is set, we have to enable the output video window */
            g_SHIM_viewports[viewport].usViewport_Flags |= VIEWPORT_OUTPUT_WINDOW_ENABLED ;
        }
        else
        {
            /* If output_enable is false and output window is set, we have to disable the output video window */
            g_SHIM_viewports[viewport].usViewport_Flags &= (~VIEWPORT_OUTPUT_WINDOW_ENABLED) ;
        }

        HdiStatus = SHIM_VIEWPORT_SetWindows(decoder, viewport);
        OSSemPost(g_SHIM_viewports[viewport].viewport_sem);
    }while(FALSE);

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_INTERFACE_EXIT," Returned value HdiStatus=%u",HdiStatus);
    return HdiStatus;
#endif /* ASPECT_RATIO_REFACTORING */
}
/******************************************************************************
 * Function    :  HDIEnableHDIOVideoWindowsXt
 * Description :  This allows the core to enable or disable the input and output video windows for the specified decoder and port.
 * Inputs      :  decoder       -> decoder identifier
 *         port          -> port identifier
 *                input_enable  -> Indicates whether or not the input video window should be enabled
 *                output_enable -> Indicates whether or not the output video window should be enabled
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 *                NO_INPUT_WINDOW/NO_OUTPUT_WINDOW - If window is enabled, but window dimensions are not set.
 ******************************************************************************/

HDI_STATUS HDIEnableHDIOVideoWindowsXt( DEVICE_NO decoder,
      AV_PORT port,
      BOOLEAN input_enable,
      BOOLEAN output_enable
      )
{
    HDI_STATUS HdiStatus = OK;
    UBYTE err;
    uint8_t viewport;

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_INTERFACE_ENTRY,"For logical decoder=%d port=%d input_enable=%d output_enable=%d",
                    decoder,port,input_enable,output_enable);

    if (!IS_VALID_LOGICAL_DECODER(decoder))
    {
        VIDEODECODER_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"Invalid logical decoder id passed %d",
                                                    (int)decoder);
        return PARAMETER_ERROR;
    }

    decoder     = gSHIMDecoderContext[decoder].decoderContext.VideoDecoderNr; 

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_DEBUG_HIGH,"For phydecoder=%d port=%d input_enable=%d output_enable=%d",
                    decoder,port,input_enable,output_enable);

    do
    {
        if(!IS_VALID_VIDEO_DECODER(decoder))
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"Decoder Parameter Error");
            HdiStatus = PARAMETER_ERROR;
            break;
        }

        if((!IS_BOOL(input_enable)) || (!IS_BOOL(output_enable)))
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"Parameter Error");
            HdiStatus = PARAMETER_ERROR;
            break;
        }
        if(!(g_SHIM_reservedPorts & AV_PORT_TO_BIT(port)))
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"Port is not reserved");
            HdiStatus = PORT_ERROR;
            break;
        }
        switch(port)
        {
#ifdef SHIM_CONFIG_DENC_CONFIG_MODE         
        case SD:
        case RGBHV:
        case YPrPb:
#ifndef ASPECT_RATIO_REFACTORING
            if(port == YPrPb)
            {
                if(SHIM_GetYPrPbPortConfiguration() != SHIM_HD_YUV_COMPONENT)
                {
                    VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"HDIEnableHDIOVideoWindowsXt : HD YPrPb Port is not enabled\n");
                    return OK;
                }
            }
#endif /* ASPECT_RATIO_REFACTORING */
            HdiStatus = SHIM_DENC_GetViewportID(decoder, port,  &viewport);
            if(HdiStatus !=OK)
            {
                VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"Failed to get Viewport Id ");
                HdiStatus=PORT_ERROR;

            }
            break;
#endif /* SHIM_CONFIG_DENC_CONFIG_MODE  */            
        case DVI:
        case HDMI:
            HdiStatus = SHIM_VIEWPORT_GetHDViewportID(decoder, &viewport);
            if(HdiStatus !=OK)
            {
               VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"Failed to get HD Viewport  Id");
            }
            break;
        default:
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"Port not supported by hardware");
            HdiStatus = HARDWARE_RESTRICTION;
        }

        if(HdiStatus == OK)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_DEBUG_HIGH,"Viewport Id:%u",viewport);
            OSSemPend(g_SHIM_viewports[viewport].viewport_sem,OS_NO_TIMEOUT,&err);
            if(err!=OS_NO_ERR)
            {
                VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"Failed to acquire semaphore for viewport %d",viewport);
                HdiStatus=NOT_OK;
                break;
            }
#ifdef HDI_SPEC_VALIDATION
            /* If input_enable is set to true, but input window is not set, then we have to return NO_INPUT_WINDOW */
            if ((input_enable) && !(g_SHIM_viewports[viewport].usViewport_Flags & VIEWPORT_INPUT_WINDOW_SET))
            {
                VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"Input_enable set, but input window is not set for viewport (%d). Returning NO_INPUT_WINDOW\r\n",viewport);
                OSSemPost(g_SHIM_viewports[viewport].viewport_sem);
                HdiStatus = NO_INPUT_WINDOW;
                break;
            }

            /* If input_enable is set to false and input window is not set, then we have to return OK */
            if (!(input_enable) && !(g_SHIM_viewports[viewport].usViewport_Flags & VIEWPORT_INPUT_WINDOW_SET))
            {
                VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_DEBUG_HIGH,"Input_enable is disabled and input window is not set for viewport (%d). Returning OK \r\n",viewport);
                OSSemPost(g_SHIM_viewports[viewport].viewport_sem);
                HdiStatus = OK;
                break;
            }

            /* If output_enable is set to true, but output window is not set, then we have to return NO_INPUT_WINDOW */
            if ((output_enable) && !(g_SHIM_viewports[viewport].usViewport_Flags & VIEWPORT_OUTPUT_WINDOW_SET))
            {
                VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"Output_enable is set, but output window is not set for viewport (%d). Returning NO_OUTPUT_WINDOW\r\n",viewport);
                OSSemPost(g_SHIM_viewports[viewport].viewport_sem);
                HdiStatus = NO_OUTPUT_WINDOW;
                break;
            }

            /* If output_enable is set to false and output window is not set, then we have to return OK */
            if (!(output_enable) && !(g_SHIM_viewports[viewport].usViewport_Flags & VIEWPORT_OUTPUT_WINDOW_SET))
            {
                VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_DEBUG_HIGH,"Output_enable is disabled and output window is not set for viewport (%d). Returning OK \r\n",viewport);
                OSSemPost(g_SHIM_viewports[viewport].viewport_sem);
                HdiStatus = OK;
                break;
            }
#endif
            if(input_enable)
            {
                /* If input_enable is true and input window is set, we have to enable the input video window */
                g_SHIM_viewports[viewport].usViewport_Flags |= VIEWPORT_INPUT_WINDOW_ENABLED ;
            }
            else
            {
                /* If input_enable is false and input window is set, we have to disable the input video window */
                g_SHIM_viewports[viewport].usViewport_Flags &= (~VIEWPORT_INPUT_WINDOW_ENABLED) ;
            }

            if(output_enable)
            {
                /* If output_enable is true and output window is set, we have to enable the output video window */
                g_SHIM_viewports[viewport].usViewport_Flags |= VIEWPORT_OUTPUT_WINDOW_ENABLED ;
            }
            else
            {
                /* If output_enable is false and output window is set, we have to disable the output video window */
                g_SHIM_viewports[viewport].usViewport_Flags &= (~VIEWPORT_OUTPUT_WINDOW_ENABLED) ;
            }

            HdiStatus = SHIM_VIEWPORT_SetWindows(decoder, viewport);
            OSSemPost(g_SHIM_viewports[viewport].viewport_sem);
        }
    }while(FALSE);

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_INTERFACE_EXIT," Returned value HdiStatus=%u",HdiStatus);
    return HdiStatus;
}

/******************************************************************************
 * Function    :  HDISetVideoPlaneFadeXt
 * Description :  This allows the core to control the transparency level of the video plane.
 * Inputs      :  decoder            -> decoder identifier
 *         video_transparency -> Required transparency level for the video plane
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/

HDI_STATUS HDISetVideoPlaneFadeXt( DEVICE_NO decoder,
      UBYTE video_transparency
      )
{
    HDI_STATUS HdiStatus = OK;
    int rv=-1;
    uint8_t pSurfaceNumber;
    int numviewports;
    int viewport[MAX_NUM_VIEWPORT],i;
    UBYTE err;

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_INTERFACE_ENTRY,"For logical decoder:%d transparency value=%d", decoder, video_transparency);
   
    if (!IS_VALID_LOGICAL_DECODER(decoder))
    {
        VIDEODECODER_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"Invalid logical decoder id passed %d",
                                                    (int)decoder);
        return PARAMETER_ERROR;
    }

    decoder     = gSHIMDecoderContext[decoder].decoderContext.VideoDecoderNr; 
    
    VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_DEBUG_HIGH,"For phyDecoder:%d transparency value=%d", decoder, video_transparency);
    
    do
    {
        /* do parameter checking here */
        if(!IS_VALID_VIDEO_DECODER(decoder)  )
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"decoder parameter error");
            HdiStatus = PARAMETER_ERROR;
            break;
        }
        HdiStatus = VoSurfaceGetSurfaceNumber(VO_SURFACE_VIDEO, decoder, &pSurfaceNumber);
        if(HdiStatus !=OK)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR," Failed to get Surface");
            break;
        }

        HdiStatus = VoGetViewPortIds(viewport, pSurfaceNumber, &numviewports);
        if(HdiStatus !=OK)
        {
            VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"failed to get ViewPort Ids");
            break;
        }

        for(i=0;i<numviewports;++i)
        {
            /* REVISIT for the error handling in the loop -MSRAM*/
            if(g_SHIM_viewports[viewport[i]].viewport_state==VIEWPORT_ATTACHED)
            {
                if(g_SHIM_viewports[viewport[i]].globalAlphaMax < video_transparency)
                {
                    VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"parameter error");
                    HdiStatus=PARAMETER_ERROR;
                    break;
                }

                OSSemPend(g_SHIM_viewports[viewport[i]].viewport_sem,OS_NO_TIMEOUT,&err);
                if(err!=OS_NO_ERR)
                {
                    VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"Failed to acquire viewport semaphore");
                    HdiStatus=NOT_OK;
                    break;
                }
                rv =VIDEOOUT_VIEWPORT_IOCTL (g_SHIM_viewports[viewport[i]].fd, VIEWPORT_SET_GLOBAL_ALPHA, &video_transparency);
                OSSemPost(g_SHIM_viewports[viewport[i]].viewport_sem);
                if (rv == -1)
                {
                    VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"VIEWPORT_SET_GLOBAL_ALPHA failed");
                    HdiStatus=NOT_OK;
                    break;
                }
            }
        }
    }while(FALSE);

    VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_INTERFACE_EXIT," Returned value HdiStatus=%u",HdiStatus);
    return HdiStatus ;
}

/******************************************************************************
 * Function:      SHIM_VIEWPORT_proc_read_handler
 * Inputs:         buffer into which the Viewport device details have to be copied
 * Ouputs:        None
 * Returns:       None
 * Description:  This is the registered handler with the proc interface provided in SHIM for Viewport device.
 *                    This would be invoked when the user is interested in the state of the Viewport device.
 ******************************************************************************/
void SHIM_VIEWPORT_proc_read_handler(char *buf,unsigned int buffer_size, char *arglist)
{
    int i,buf_len=0;

    for (i=0;i<MAX_NUM_VIEWPORT;i++)
    {
        buf_len += sprintf(buf+buf_len,"Viewport Device: %d \r\n",i);
        buf_len += sprintf(buf+buf_len,"\t State: %d \r\n",g_SHIM_viewports[i].viewport_state);
        buf_len += sprintf(buf+buf_len,"\t Type: %d \r\n",g_SHIM_viewports[i].type);

        /* Revisit for Capabilities and other */

        buf_len += sprintf(buf+buf_len,"\t TV AspectRatio %s \r\n",(g_SHIM_viewports[i].TV_aspectRatio == AR16_9)?"16:9":"4:3");

        buf_len += sprintf(buf+buf_len,"\t Viewport Blank Status: %s \r\n",(g_SHIM_viewports[i].usViewport_Flags & VIEWPORT_BLANKED)?"BLANKED":"UN_BLANKED");
        buf_len += sprintf(buf+buf_len,"\t Viewport INPUT WINDOW: %s \r\n",(g_SHIM_viewports[i].usViewport_Flags & VIEWPORT_INPUT_WINDOW_ENABLED)?"ENABLED":"DISABLED");
        buf_len += sprintf(buf+buf_len,"\t Viewport INPUT WINDOW: %s \r\n",(g_SHIM_viewports[i].usViewport_Flags & VIEWPORT_INPUT_WINDOW_SET)?"SET":"UN_SET");
        buf_len += sprintf(buf+buf_len,"\t Viewport OUTPUT WINDOW: %s \r\n",(g_SHIM_viewports[i].usViewport_Flags & VIEWPORT_OUTPUT_WINDOW_ENABLED)?"ENABLED":"DISABLED");
        buf_len += sprintf(buf+buf_len,"\t Viewport OUTPUT WINDOW: %s \r\n",(g_SHIM_viewports[i].usViewport_Flags & VIEWPORT_OUTPUT_WINDOW_SET)?"SET":"UN_SET");

        buf_len += sprintf(buf+buf_len,"\t Video Display Format Flags: %d \r\n",g_SHIM_viewports[i].usDisplay_Format_Flags);
        if(g_SHIM_viewports[i].usDisplay_Format_Flags & VIEWPORT_PILLARBOX_ENABLED )
        {
            buf_len += sprintf(buf+buf_len,"\t VideoDisplayFormat: PILLARBOX \r\n");
        }
        if(g_SHIM_viewports[i].usDisplay_Format_Flags & VIEWPORT_LETTERBOX_ENABLED )
        {
            buf_len += sprintf(buf+buf_len,"\t VideoDisplayFormat: LETTERBOX \r\n");
        }
        if(g_SHIM_viewports[i].usDisplay_Format_Flags & VIEWPORT_MAN_PANSCAN_ENABLED )
        {
            buf_len += sprintf(buf+buf_len,"\t VideoDisplayFormat: MAN_PANSCAN \r\n");
        }
    }
    return;
}

#endif /* SHIM_VIEWPORT_SUPPORT*/
