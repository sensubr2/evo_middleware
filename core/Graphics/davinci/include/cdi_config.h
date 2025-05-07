/* ******************************************************************************************
*  Copyright (c) 2012  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published, adapted
*  or reproduced in any form or disclosed or issued to any third party.
**********************************************************************************************
*
*  File Name       : cdi_viewport.h
*  Description     : It contains prototypes for viewport functions
*  Author          : Janakiram Raghumandala
*  Module/Component: Graphics
*  Date            : 30-01-2012
*********************************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision: 1    $$Author: janakiramr     $$Date: 30-01-2012   $
*
********************************************************************************************** */
#ifndef CDI_CONFIG_H_INCLUDED
#define CDI_CONFIG_H_INCLUDED

#ifndef NDS_MAX_DEV_LENGTH 
#define NDS_MAX_DEV_LENGTH (64U)  /* TODO: Use the definition of common.h and avoid this redefinition */
#endif

/*  NDS DEVICE PATHS */
#define IFRAME_DECODER_PATH_X "/dev/nds/iframedecoder"
#define BLENDER_PATH_X "/dev/nds/blender"
#define VIEWPORT_PATH_X "/dev/nds/viewport"
#define SURFACE_PATH_X "/dev/nds/surface"

#ifdef PLATFORM_NUM_SURFACES
#define MAX_NUM_SURFACES PLATFORM_NUM_SURFACES 
#else
#define MAX_NUM_SURFACES (10) 
#endif

#ifdef PLATFORM_NUM_VIEWPORTS
#define MAX_NUM_VIEWPORTS PLATFORM_NUM_VIEWPORTS
#else
#define MAX_NUM_VIEWPORTS (6)  /* BCM7425, BCM7230 etc have six viewports. We need to open them all to probe for OSD Viewports */
#endif


#ifdef PLATFORM_NUM_BLENDERS
#define MAX_NUM_BLENDERS PLATFORM_NUM_BLENDERS
#else
#define MAX_NUM_BLENDERS (2)
#endif


/* DIMENSIONS OF VIDEO STANDARDS */
#define SD_SCREEN_HEIGHT_NTSC480 480
#define SD_SCREEN_HEIGHT_PAL576 576

#if GRAPHICS_HD_OSD_INPUT_RESOLUTION == 1080
#define SURFACE_GFX_PRIMARY_HD_WIDTH (1920)
#define SURFACE_GFX_PRIMARY_HD_HEIGHT (1080)
#else
#define SURFACE_GFX_PRIMARY_HD_WIDTH (1280)
#if defined GRAPHICS_VIEWPORT_SUPPORT_VERTICAL_SCALING
#define SURFACE_GFX_PRIMARY_HD_HEIGHT (720)
#else
#define SURFACE_GFX_PRIMARY_HD_HEIGHT (1080)
#endif

#endif

#define SURFACE_IFRAME_HD_WIDTH (1280)
#define SURFACE_IFRAME_HD_HEIGHT (720)

#define SURFACE_GFX_PRIMARY_SD_WIDTH (720)
#define SURFACE_IFRAME_SD_WIDTH (720)

#ifdef GRAPHICS_SD_VIDEO_STANDARD_NTSC
#define SURFACE_GFX_PRIMARY_SD_HEIGHT (SD_SCREEN_HEIGHT_NTSC480)
#define SURFACE_IFRAME_SD_HEIGHT (SD_SCREEN_HEIGHT_NTSC480)
#else
#define SURFACE_GFX_PRIMARY_SD_HEIGHT (SD_SCREEN_HEIGHT_PAL576)
#define SURFACE_IFRAME_SD_HEIGHT (SD_SCREEN_HEIGHT_PAL576)
#endif   

#define VIEWPORT_GFX_PRIMARY_SD_WIDTH SURFACE_GFX_PRIMARY_SD_WIDTH
#define VIEWPORT_GFX_PRIMARY_SD_HEIGHT SURFACE_GFX_PRIMARY_SD_HEIGHT

#define VIEWPORT_GFX_PRIMARY_HD_WIDTH (1920)
#define VIEWPORT_GFX_PRIMARY_HD_HEIGHT (1080)

#define BLENDER_HD_WIDTH (1920)
#define BLENDER_HD_HEIGHT (1080)

#define OUTPUT_1080i50_REFRESH_RATE (50)
#define HD_BLENDER_REFRESH_RATE OUTPUT_1080i50_REFRESH_RATE
#define TIME_IN_MS_BETWEEN_TWO_HD_BLENDER_VSYNCS ((ULONG)(1000/HD_BLENDER_REFRESH_RATE))

#define NUMBER_OF_MILLISECONDS_PER_OS_TICK (10) /* REMEMBER change this if target */
#ifndef GRAPHICS_OSDREFRESHTASK_MIN_WAIT_TIME_IN_MS
#define GRAPHICS_OSDREFRESHTASK_MIN_WAIT_TIME_IN_MS (5)
#endif
#ifdef GRAPHICS_SYNC_REFRESH_BLIT_MODEL	
    #define GRAPHICS_REFRESH_DELAY (TIME_IN_MS_BETWEEN_TWO_HD_BLENDER_VSYNCS * GRAPHICS_SYNC_REFRESH_WAIT_TIME_IN_VSYNCS) /* TODO: VSYNC time is not constant. It changes with resolution. TIME_BETWEEN_TWO_HD_BLENDER_VSYNCS is 20 for 1080i50 */
#else
#    ifdef OSD_REFRESH_TIMER_USED
        #define GRAPHICS_REFRESH_DELAY (OSD_REFRESH_TIMEOUT * NUMBER_OF_MILLISECONDS_PER_OS_TICK) /* 1 tick = 10 ms */
#    else
        #define GRAPHICS_REFRESH_DELAY 30 /* TODO: What to do if refresh task task doesn't run on timer */
#    endif
#endif    

#endif

