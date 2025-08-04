/******************************************************************************
*                    Copyright (c) Synamedia Limited 2019                     *
*                                                                             *
*             P R O P R I E T A R Y & C O N F I D E N T I A L                 *
*******************************************************************************
    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    Synamedia Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with Synamedia Limited.
    Use of this material without an express license from Synamedia Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
**********************************************************************************************
*
*  File Name       : cdi_init.c
*  Description     : It contains cdi_init functions.
*  Author          : MHC-Graphics@nds.com
*  Module/Component: Graphics
*  Date            : 30-06-2011
*********************************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:     $$Author:     $$Date:    $
*
********************************************************************************************** */
#include <sys/types.h>
#include <fcntl.h>
#include<unistd.h>
#include <blitter.h>	/*cdi_init.h*/
#include <surface.h>	/*cdi_init.h*/
#include <iframedecoder.h>
#include <ucos.h>
#include <common.h>
#include <decoderstreamformat.h> /* Added for STREAM_FORMAT_MPEG_ES for CDI_ISSUE_6  */
#include "coretask.h"
#include "hditype.h"   /*For contig_mem.h*/
#include "contig_mem.h"
#include "davinci2d.h"
#include "davincidebug.h"
#include "davinciconfig.h"
#include "davinciglob.h"	/*DAVINCI_MUTEX_WRAP*/
#include "cdi_config.h"
#include "cdi.h"
#include "dal_init.h"
#include "drvvideoout.h"
#include "cdi_surface.h"
#include "api_cmm.h"
#include "davincianimagik.h"
#include "cdi_blitter.h"
#include "osdrenderingmode.h"
#include "cdi_animagik.h"
#include "davinci_compositor.h"
#include "davinci_iframedecoder.h"
#include "davinci_iframesurface.h"
#include "cdi_blitter.h"
#include "blit_init.h"
#include "genutil.h"
#include "cdi_init.h"
#include "cdi_viewport.h"
#include "cdi_blender.h"
#include "genutil.h"
#include "davinci_profiling.h"

#ifdef GRAPHICS_WORKER_THREADS_ENABLE
#include "worker_thread_api.h"
#endif

#ifdef ENABLE_DV3_EGL_ADAPTER
#include "egladapter.h"
#endif /* ENABLE_DV3_EGL_ADAPTER */


#ifdef ENABLE_DV3_OPENGL_MODE
#include "davinciPixmapMgr.h"
#include "gl2.h"
int32_t SetupContigMemPartitionsInOGLMode(uint8_t *contigmem, BOOLEAN initPixmap);
#else
int32_t SetupContigMemPartitions(uint8_t *contigmem);
#endif

#ifdef ENABLE_CONTIGMEM_ANALYSIS
#ifdef MEM_LOGS_TO_FILE
#define MEMORY_ANALYSIS_LOG_FILE_NAME "/mnt/flash/memoryanalysis.log"
#define MEM_ANALYSIS_LOG_TO_FILE(msg, ...)   do {\
                                                void *fp = NULL; \
                                                fp = fopen(MEMORY_ANALYSIS_LOG_FILE_NAME, "ab");\
                                                if(fp!=NULL){ \
                                                    fprintf( \
                                                        fp, \
                                                       msg "\n",\
                                                       ##__VA_ARGS__);\
                                                    fclose(fp);\
                                                } \
                                            } while (0);

#define MEM_ANALYSIS_LOG(param) MEM_ANALYSIS_LOG_TO_FILE param
#else
#define MEM_ANALYSIS_LOG(param) printf param; printf("\n");fflush(0);
#endif
#endif

#ifdef USE_CLUT8
#define SINGLE_SCREENBUFFER_SIZE ((INPUT_OSD_MAX_WIDTH * INPUT_OSD_MAX_HEIGHT * BYTES_PER_PIXEL_CLUT8) + CONTIG_MEMORY_PADDING_PER_SURFACE)
#else
#define SINGLE_SCREENBUFFER_SIZE ((INPUT_OSD_MAX_WIDTH* INPUT_OSD_MAX_HEIGHT* BYTES_PER_PIXEL_ARGB32) + CONTIG_MEMORY_PADDING_PER_SURFACE)
#endif

#define NUMBER_OF_BACKBUFFER_SURFACES (1)
#ifndef GRAPHICS_CDI_DISABLE_INTERMEDIATE_IFRAME_BUFFER
#define NUMBER_OF_IFRAME_SURFACES (1)
#else
#define NUMBER_OF_IFRAME_SURFACES (0)
#endif

#define NUMBER_OF_CONTIG_MEMORY_SURFACES (NUMBER_OF_BACKBUFFER_SURFACES + NUMBER_OF_IFRAME_SURFACES + NUMBER_OF_ANIMATION_PLANES)
#ifndef GRAPHICS_DISABLE_ON_OFF_SCREEN_CONTIGMEM
/* After plane manager changes, onscreen and offscreen are not static. They are dynamically created from CMM when required */
#define ONSCREEN_OFFSCREEN_PLANE_SIZE (2 * SINGLE_SCREENBUFFER_SIZE )
#else
#define ONSCREEN_OFFSCREEN_PLANE_SIZE (0)
#endif
#ifdef ENABLE_DV3_OPENGL_MODE
#define CONTIG_MEM_SIZE (0) /*In OGL mode, all static surfaces are allocated from pixmap not contigmem. */
#else
#define CONTIG_MEM_SIZE (SINGLE_SCREENBUFFER_SIZE * NUMBER_OF_CONTIG_MEMORY_SURFACES)
#endif

#define PALETTE_ENTRY_FOR_CLEAR (0)
#define PALETTE_SIZE_256 (256)

#ifndef GRAPHICS_IFRAME_CACHE_SIZE
#define GRAPHICS_IFRAME_CACHE_SIZE 0
#endif


extern int32_t DavinciPlane_createApplicationPlaneGroup(void *appID, int32_t zOrder);

/************************LOCAL DATA TYPES***********************************/
typedef struct
{
    UBYTE  alpha;
    UBYTE  r;
    UBYTE  g;
    UBYTE  b;
} alpha_rgb_entry;
/************************LOCAL DATA TYPES END***********************************/

/****************************************STATIC VARIABLES*********************************/

#ifdef GRAPHICS_CMM_PARTITION_USED
uint8_t *davinci_cmm_partition = NULL;
#ifdef GRAPHICS_BITMAP_BUFFER_BASE_ALIGNMENT
uint32_t g_bitmapBufferBaseAlignment  =  0;
#endif
#endif
#ifdef GRAPHICS_OTT_APPS_DEVICE_SHARING_ENABLED
static uint8_t f_skipxEGLStreamDeviceTerminate = FALSE;
#endif

#ifdef FEATURE_ANIMAGIK
uint8_t *f_contigmem_animtionBuffEx = NULL;
#endif

#ifdef GRAPHICS_BLITTER_DIMENSIONS_TEST
uint8_t *testmem = NULL;
#endif
static int8_t f_davinciOSDPixelFormat = 0;
static uint8_t *f_contigmem = NULL;

static int32_t setDavinciPixelFormat(uint32_t  srcPixelFormat);


alpha_rgb_entry soft_ui_clut[PALETTE_SIZE_256] = {{0, 0, 0, 0}};

static DAVINCI_MUTEX_WRAP f_OSDRefreshLock = {0};
static DAVINCI_MUTEX_WRAP f_ViewportLock = {0};
static SurfaceCLUT default_surface_clut = {0, 0, NULL};
static int8_t f_primarySDSurfaceID = CDI_INVALID_SURFACE;
static int8_t f_primaryHD0SurfaceID = CDI_INVALID_SURFACE;
static int8_t f_primaryHD1SurfaceID = CDI_INVALID_SURFACE;
static uint8_t *f_mem_offscreen = NULL;
static uint8_t *f_mem_onscreen = NULL;
static uint8_t *f_mem_backBuffEx = NULL;
#ifndef GRAPHICS_CDI_DISABLE_INTERMEDIATE_IFRAME_BUFFER
static uint8_t *f_mem_stillplanebuff = NULL;
#endif
static BlitterBufferEx f_backBuffEx = {0};
static uint32_t f_davinciIFrameCachePartitionSize = GRAPHICS_IFRAME_CACHE_SIZE;
static uint8_t *f_davinciIframeCachePartition = NULL;
static uint8_t *f_davinciNetfrontContigmem = NULL;
static uint8_t *f_davinciWatermarkContigmem = NULL;

/*****************************************STATIC VARIABLES END*********************************/

/***************************STATIC FUNCTION DECL***************************************/
static int32_t OSDInit(void);
static int32_t IFRAMEInit(void);
static void printGraphicsConfiguration(void);
static void createPlaneApplicationGroups(void);
#ifdef ENABLE_CONTIGMEM_ANALYSIS
static void graphicsContigMemBreakup(int totalContigMemorySize);
static void graphicsContigMemLayout(void);
#endif
static int32_t createViewportLock(void);

/***************************STATIC FUNCTION DECL END*****************************************************/

uint32_t init_getDavinciIFrameCachePartitionSize(void)
{
    return f_davinciIFrameCachePartitionSize;
}

uint8_t* init_getDavinciIframeCachePartition(void)
{
   return f_davinciIframeCachePartition;
}

BlitterBufferEx* init_getPointerToBackbuffEx(void)
{
    return &f_backBuffEx;
}

SurfaceCLUT* init_getPointerToDefaultSurfaceClut()
{
    return &default_surface_clut;
}

uint8_t* init_getOnscreenMemPointer()
{
    return f_mem_onscreen;
}

uint8_t* init_getOffscreenMemPointer()
{
    return f_mem_offscreen;
}

#ifdef FEATURE_ANIMAGIK
uint8_t* init_getAnimtionBuffExContigmemPointer()
{
    return f_contigmem_animtionBuffEx;
}
#endif

#ifndef GRAPHICS_CDI_DISABLE_INTERMEDIATE_IFRAME_BUFFER
uint8_t* init_getStillplaneBuffMemPointer()
{
    return f_mem_stillplanebuff;
}
#endif
uint8_t* init_getBackbuffExMemPointer()
{
    return f_mem_backBuffEx;
}

int8_t init_getPrimarySDSurfaceID(void)
{
    return f_primarySDSurfaceID;
}

int8_t init_getPrimaryHD0SurfaceID(void)
{
    return f_primaryHD0SurfaceID;
}

void init_setPrimaryHD0SurfaceID(int8_t SurfaceID)
{
    f_primaryHD0SurfaceID = SurfaceID;
}

int8_t init_getPrimaryHD1SurfaceID(void)
{
    return f_primaryHD1SurfaceID ;
}

void init_setPrimaryHD1SurfaceID(int8_t SurfaceID)
{
    f_primaryHD1SurfaceID = SurfaceID;

}

int32_t cdi_refreshLock(uint16_t timeout)
{
    return(daVinciGLOB_OSWrapMutexSemWait(&f_OSDRefreshLock, timeout));
}

uint8_t* getNetfrontClientContigMemory(void)
{
    return f_davinciNetfrontContigmem;
}

uint8_t* getWatermarkClientContigMemory(void)
{
    return f_davinciWatermarkContigmem;
}

int32_t cdi_refreshUnLock( void )
{
    return (daVinciGLOB_OSWrapMutexSemSignal(&f_OSDRefreshLock));
}

int32_t cdi_viewportLock(uint16_t timeout)
{
    return(daVinciGLOB_OSWrapMutexSemWait(&f_ViewportLock, timeout));
}

int32_t cdi_viewportUnLock( void )
{
    return (daVinciGLOB_OSWrapMutexSemSignal(&f_ViewportLock));
}

int32_t cdi_start( int32_t *pwidth, int32_t *pheight,uint8_t bFillSurface)
{
    int32_t rc = ERR_DAVINCI_OK;
    OSDVIEWPORT OSDViewport = {0};

    DBG((CVR_MJR, MOD_DAL, ">>"));

    pwidth[0] = osdresolution_getInputScreenWidth();
    pheight[0] = osdresolution_getInputScreenHeight();

    if (cdiblender_isSDBlenderAvailable())
    {
        OSDViewports_get(&OSDViewport, OSD_VIEWPORT_SD);
        DBG((CVR_MJR, MOD_DAL, "OSD_VIEWPORT_SD"));

	/*Viewport can be attached to the blender only after blender is created and configured...*/
#ifndef GRAPHICS_ENABLE_HDOSD_AUTOFIT_TO_SD
        if (isInputResolutionSD())
#endif /*GRAPHICS_ENABLE_HDOSD_AUTOFIT_TO_SD*/
        {
            cdi_viewportLock(0);
            rc = HDI2CDIEnableOSD(0, OSDViewport.viewport_num, TRUE);
            cdi_viewportUnLock();
            if (rc != OK)
            {
                DBG((CVR_ERR, MOD_DAL, "Cdi_start: Failed to enable SD Viewport rc %d\n",rc));
            }
        }
    }

    if (cdiblender_isHDBlenderAvailable())
    {
        OSDViewports_get(&OSDViewport, OSD_VIEWPORT_HD);
        DBG((CVR_MJR, MOD_DAL, "OSD_VIEWPORT_HD"));
        cdi_viewportLock(0);
        rc = HDI2CDIEnableOSD(0, OSDViewport.viewport_num, TRUE);
        cdi_viewportUnLock();
        if (rc != OK)
        {
            DBG((CVR_ERR, MOD_DAL, "Failed to enable HD Viewport rc %d\n",rc));
        }
   }
    DBG((CVR_MJR, MOD_DAL, "<<returns rc %d\n",rc));
    return rc;
}

#ifndef FEATURE_ANDROID_PROFILE
/*
    Identify the GFX Surfaces, IFrame Surface and GFX Viewports.
    Populate the indentified surfaces and viewports to the global variables being used by the rest of the cdi modules.
*/
static int32_t identifyGfxSurfacesAndGfxViewports(void)
{
	int32_t ret = ERR_DAVINCI_OK;
    SurfaceList surfaceList = {0};
    ViewportList viewportList = {0};
    BlenderList blenderList = {0};

    ViewportInfo *viewportInfo = NULL;

    DBG((CVR_API, MOD_DAL, ""));

    ret = cdisurface_getAllSurfacesCapabilities(&surfaceList);
    ret |= cdiviewport_getAllViewportsCapabilities(&viewportList);
    ret |= cdiblender_getAllBlendersCapabilities(&blenderList);

    cdiblender_setPlatformResolutionCapabilities(&blenderList);

    DAVINCI_ASSERT(ret == 0);

    if (cdiblender_isHDBlenderAvailable())
    {
        /* Select Viewports with DECREASING resolutions */
#ifdef ENABLE_DV3_OPENGL_MODE
        ret = cdiviewport_identifyViewport(&viewportList, &blenderList, VIEWPORT_FEATURE_EGL, RESOLUTION_HD_1080P);
#else
        ret = cdiviewport_identifyViewport(&viewportList, &blenderList, VIEWPORT_FEATURE_GFX, RESOLUTION_HD_1080P);
#endif
    }

    if (cdiblender_isSDBlenderAvailable())
    {
        ret |= cdiviewport_identifyViewport(&viewportList, &blenderList, VIEWPORT_FEATURE_GFX, RESOLUTION_SD);
    }

    if(ret)
    {
        DBG((CVR_FTL, MOD_DAL, "At lease one of the viewport selections failed. ret == %x", ret));
    }

    if (cdiblender_isHDBlenderAvailable())
    {
        ret = cdisurface_identify(&surfaceList, SURFACE_FEATURE_IFRAME, SURFACE_IFRAME_HD_WIDTH, SURFACE_IFRAME_HD_HEIGHT, NULL);
    }
    else
    {
        ret = cdisurface_identify(&surfaceList, SURFACE_FEATURE_IFRAME, SURFACE_IFRAME_SD_WIDTH, SURFACE_IFRAME_SD_HEIGHT, NULL);
    }

    /* Identify GFX surfaces with DECREASING resolutions */
    if (cdiblender_isHDBlenderAvailable())
    {
#ifdef ENABLE_DV3_OPENGL_MODE
        viewportInfo = cdiviewport_getSelectedViewport(&viewportList, VIEWPORT_FEATURE_EGL, RESOLUTION_HD_1080P);
        ret |= cdisurface_identify(&surfaceList, SURFACE_FEATURE_EGL, SURFACE_GFX_PRIMARY_HD_WIDTH, SURFACE_GFX_PRIMARY_HD_HEIGHT, viewportInfo);
#else
        viewportInfo = cdiviewport_getSelectedViewport(&viewportList, VIEWPORT_FEATURE_GFX, RESOLUTION_HD_1080P);
        ret |= cdisurface_identify(&surfaceList, SURFACE_FEATURE_GFX, SURFACE_GFX_PRIMARY_HD_WIDTH, SURFACE_GFX_PRIMARY_HD_HEIGHT, viewportInfo);

#ifdef  GRAPHICS_SYNC_REFRESH_FLIP_MODEL /*Flip model not handled in opengl mode. */
		ret = cdisurface_identify(&surfaceList, SURFACE_FEATURE_GFX, SURFACE_GFX_PRIMARY_HD_WIDTH, SURFACE_GFX_PRIMARY_HD_HEIGHT, viewportInfo); /* This surface shall not be used untill GRAPHICS_SYNC_REFRESH_FLIP_MODEL is defined */
		if (ret)
		{
			DBG((CVR_FTL, MOD_DAL, "Second HD Surface selection failed. ret == %x. GRAPHICS_SYNC_REFRESH_FLIP_MODEL won't work", ret));
		}
#endif

#endif
        if (ret)
        {
            DBG((CVR_FTL, MOD_DAL, "At lease HD_0 Surface selection failed. ret == %x", ret));
        }


    }

    if (cdiblender_isSDBlenderAvailable())
    {

        viewportInfo = cdiviewport_getSelectedViewport(&viewportList, VIEWPORT_FEATURE_GFX, RESOLUTION_SD);
        ret = cdisurface_identify(&surfaceList, SURFACE_FEATURE_GFX, SURFACE_GFX_PRIMARY_SD_WIDTH, SURFACE_GFX_PRIMARY_SD_HEIGHT, viewportInfo);
        if(ret)
        {
            DBG((CVR_FTL, MOD_DAL, "SD surface selection failed. ret == %x", ret));
        }
	}

    cdisurface_closeDiscardedSurfaces(&surfaceList); /* Graphics doesn't handle Video Surfaces */
    cdiviewport_closeDiscardedViewports(&viewportList); /* Graphics doesn't handle Video Surfaces */
    if(ret)
    {
        DBG((CVR_FTL, MOD_DAL, "ERROR: Video Surfaces or Viewports Could not be closed %x", ret));
    }

    ret = cdisurface_publishAll(&surfaceList, &viewportList);
    ret |= cdiviewport_publishAll(&viewportList);
    if(ret)
    {
        DBG((CVR_ERR, MOD_DAL, "ERROR: Surfaces or Viewports Could not be published (Global variables might be invalid - expect a crash soon) ret:%x", ret));
    }
    return ret;
}
#endif
static void printGraphicsConfiguration(void)
{
    DBG((CVR_MJR, MOD_DAL, ">>GRAPHICS CONFIGURATIONS"));

#ifdef GRAPHICS_SYNC_REFRESH_BLIT_MODEL
    DBG((CVR_MJR, MOD_DAL, "GRAPHICS_SYNC_REFRESH_BLIT_MODEL - ON"));
    DBG((CVR_MJR, MOD_DAL, "GRAPHICS_SYNC_REFRESH_WAIT_TIME_IN_VSYNCS : VAL:%d", GRAPHICS_SYNC_REFRESH_WAIT_TIME_IN_VSYNCS));
#endif

#ifdef GRAPHICS_SYNC_REFRESH_FLIP_MODEL
    DBG((CVR_MJR, MOD_DAL, "GRAPHICS_SYNC_REFRESH_FLIP_MODEL - ON"));
#endif

#ifdef FEATURE_ANIMAGIK
    DBG((CVR_MJR, MOD_DAL, "FEATURE_ANIMAGIK - ON"));
#endif

#ifdef GRAPHICS_CMM_PARTITION_USED
    DBG((CVR_MJR, MOD_DAL, "GRAPHICS_CMM_PARTITION_USED - ON"));
#endif

#ifndef GRAPHICS_ENABLE_HDOSD_AUTOFIT_TO_SD
    DBG((CVR_MJR, MOD_DAL, "GRAPHICS_ENABLE_HDOSD_AUTOFIT_TO_SD - ON"));
#endif

#ifdef GRAPHICS_SD_VIDEO_STANDARD_NTSC
    DBG((CVR_MJR, MOD_DAL, "GRAPHICS_SD_VIDEO_STANDARD_NTSC - ON"));
#endif

#ifdef  CDI_ISSUE_10_SUPPORT
    DBG((CVR_MJR, MOD_DAL, "CDI_ISSUE_10_SUPPORT - ON"));
#endif

#ifdef GRAPHICS_HD_OSD
    DBG((CVR_MJR, MOD_DAL, "GRAPHICS_HD_OSD - ON"));
#endif

#ifdef REFRESHTASK_ASYN_IFRAME_DECODE
    DBG((CVR_MJR, MOD_DAL, "REFRESHTASK_ASYN_IFRAME_DECODE - ON"));
#endif

#ifdef GRAPHICS_IFRAME_CACHE_USED
    DBG((CVR_MJR, MOD_DAL, "GRAPHICS_IFRAME_CACHE_USED - ON"));
#endif

#ifdef GRAPHICS_TWO_SURFACE_MODEL
    DBG((CVR_MJR, MOD_DAL, "GRAPHICS_TWO_SURFACE_MODEL - ON"));
#endif

#ifdef GRAPHICS_DEBUG
    DBG((CVR_MJR, MOD_DAL, "GRAPHICS_DEBUG - ON"));
#endif

#ifdef GRAPHICS_ENABLE_PREMULT
    DBG((CVR_MJR, MOD_DAL, "GRAPHICS_ENABLE_PREMULT - ON"));
#endif

#ifdef GRAPHICS_VIDEO_OSD_ALIGNMENT
    DBG((CVR_MJR, MOD_DAL, "GRAPHICS_VIDEO_OSD_ALIGNMENT - ON"));
#endif

#ifdef GRAPHICS_DYNAMIC_CANVAS_PROFILING
    DBG((CVR_MJR, MOD_DAL, "GRAPHICS_DYNAMIC_CANVAS_PROFILING - ON"));
#endif

#ifdef GRAPHICS_GLYPH_CACHE_L1
    DBG((CVR_MJR, MOD_DAL, "GRAPHICS_GLYPH_CACHE_L1 - ON"));
#endif

#ifdef GRAPHICS_VIRTUAL_SCREEN
    DBG((CVR_MJR, MOD_DAL, "GRAPHICS_VIRTUAL_SCREEN - ON"));
#endif

#ifdef OSD_REFRESH_TIMER_USED
    DBG((CVR_MJR, MOD_DAL, "OSD_REFRESH_TIMER_USED - ON"));
#endif

#ifdef OSD_REFRESH_RATE_CORRECTION
    DBG((CVR_MJR, MOD_DAL, "OSD_REFRESH_RATE_CORRECTION - ON"));
#endif

#ifdef GRAPHICS_GO_RENDER_MODE_AUTO
    DBG((CVR_MJR, MOD_DAL, "GRAPHICS_GO_RENDER_MODE_AUTO - ON"));
#endif

#ifdef GRAPHICS_USE_MEMCPY
    DBG((CVR_MJR, MOD_DAL, "GRAPHICS_USE_MEMCPY - ON"));
#endif

#ifdef GRAPHICS_PLATFORM_CDI
    DBG((CVR_MJR, MOD_DAL, "GRAPHICS_PLATFORM_CDI - ON"));
#endif

#ifdef GRAPHICS_ENABLE_MEMORY_CACHE
    DBG((CVR_MJR, MOD_DAL, "GRAPHICS_ENABLE_MEMORY_CACHE - ON because PLATFORM_GRAPHICS_CPU_CACHE is ON"));
#endif

#ifdef GRAPHICS_ALWAYS_ACTIVE
    DBG((CVR_MJR, MOD_DAL, "GRAPHICS_ALWAYS_ACTIVE - ON because FEATURE_EPG_FREEZE_ON_ITV_TRANSITION is on)"));
#endif

#ifdef OSD_WRAPPER_USED
    DBG((CVR_MJR, MOD_DAL, "OSD_WRAPPER_USED - ON"));
#endif

#ifdef CDI_IMPLEMENTATION
    DBG((CVR_MJR, MOD_DAL, "CDI_IMPLEMENTATION - ON"));
#endif

#ifdef STBS_PLATFORM
    DBG((CVR_MJR, MOD_DAL, "STBS_PLATFORM - ON"));
#endif

#ifdef GRAPHICS_DV3_USED
    DBG((CVR_MJR, MOD_DAL, "GRAPHICS_DV3_USED - ON"));
#endif

#ifdef ALLOW_BLIT_TRANSPARENT_BLEND
    DBG((CVR_MJR, MOD_DAL, "ALLOW_BLIT_TRANSPARENT_BLEND - ON"));
#endif

#ifdef HDI_IMPLEMENTATION
    DBG((CVR_MJR, MOD_DAL, "HDI_IMPLEMENTATION - ON"));
#endif

#ifdef VIDEO_DECODER_FROM_DAVINCI
    DBG((CVR_MJR, MOD_DAL, "VIDEO_DECODER_FROM_DAVINCI - ON"));
#endif

#ifdef GRAPHICS_ADVANCED_BLITTER_SUPPORT
    DBG((CVR_MJR, MOD_DAL, "GRAPHICS_ADVANCED_BLITTER_SUPPORT - ON"));
#endif

#ifdef GRAPHICS_CMM_PARTITION_USED
    DBG((CVR_MJR, MOD_DAL, "GRAPHICS_CMM_PARTITION_USED - ON"));
#endif

#ifdef CPU_BIG_ENDIAN
    DBG((CVR_MJR, MOD_DAL, "CPU_BIG_ENDIAN - ON"));
#endif

#ifdef CPU_LITTLE_ENDIAN
    DBG((CVR_MJR, MOD_DAL, "CPU_LITTLE_ENDIAN - ON"));
#endif

#ifdef HD_GRAPHICS
    DBG((CVR_MJR, MOD_DAL, "HD_GRAPHICS - ON"));
#endif

#ifdef CUSTOM_MAX_STRING_BUFFER_SIZE
    DBG((CVR_MJR, MOD_DAL, "CUSTOM_MAX_STRING_BUFFER_SIZE - %d", CUSTOM_MAX_STRING_BUFFER_SIZE));
#endif

#ifdef GRAPHICS_USE_GLOBAL_METRICS_FOR_GLYPH_HEIGHT
    DBG((CVR_MJR, MOD_DAL, "GRAPHICS_USE_GLOBAL_METRICS_FOR_GLYPH_HEIGHT - ON"));
#endif

#ifdef GRAPHICS_PANORAMA_RIGHT_TO_LEFT_LANG_SUPPORT
    DBG((CVR_MJR, MOD_DAL, "GRAPHICS_PANORAMA_RIGHT_TO_LEFT_LANG_SUPPORT - ON"));
#endif

#ifdef GRAPHICS_FONT_HINTING_AUTO
    DBG((CVR_MJR, MOD_DAL, "GRAPHICS_FONT_HINTING_AUTO - ON"));
#endif

#ifdef GRAPHICS_SD_VIDEO_STANDARD_PAL
    DBG((CVR_MJR, MOD_DAL, "GRAPHICS_SD_VIDEO_STANDARD_PAL - ON"));
#endif

#ifdef GRAPHICS_SD_VIDEO_STANDARD_NTSC
    DBG((CVR_MJR, MOD_DAL, "GRAPHICS_SD_VIDEO_STANDARD_NTSC - ON"));
#endif

#ifdef GRAPHICS_OSD_PIXEL_FORMAT
    DBG((CVR_MJR, MOD_DAL, "GRAPHICS_OSD_PIXEL_FORMAT:0x%x ", GRAPHICS_OSD_PIXEL_FORMAT));
#endif

#ifdef GRAPHICS_FONT_ASCENT_PERCENTAGE_WRT_BITMAP_FONT_LINES
    DBG((CVR_MJR, MOD_DAL, "GRAPHICS_FONT_ASCENT_PERCENTAGE_WRT_BITMAP_FONT_LINES - %d", GRAPHICS_FONT_ASCENT_PERCENTAGE_WRT_BITMAP_FONT_LINES));
#endif

#ifdef GRAPHICS_UNDERLINE_OFFSET
    DBG((CVR_MJR, MOD_DAL, "GRAPHICS_UNDERLINE_OFFSET - %d", GRAPHICS_UNDERLINE_OFFSET));
#endif

#ifdef GRAPHICS_UNDERLINE_POINTSIZE_OFFSET
    DBG((CVR_MJR, MOD_DAL, "GRAPHICS_UNDERLINE_POINTSIZE_OFFSET - %d", GRAPHICS_UNDERLINE_POINTSIZE_OFFSET));
#endif

#ifdef GRAPHICS_SET_AUTO_KERNING
    DBG((CVR_MJR, MOD_DAL, "GRAPHICS_SET_AUTO_KERNING - ON"));
#endif

#ifdef GRAPHICS_SET_YALLIGN
    DBG((CVR_MJR, MOD_DAL, "GRAPHICS_SET_YALLIGN - ON"));
#endif

#ifdef GRAPHICS_CANVAS_CACHE_RESERVED_SIZE
    DBG((CVR_MJR, MOD_DAL, "GRAPHICS_CANVAS_CACHE_RESERVED_SIZE %d BYTES", GRAPHICS_CANVAS_CACHE_RESERVED_SIZE));
#endif

#ifdef GRAPHICS_MAX_CACHE_PARTITIONS
    DBG((CVR_MJR, MOD_DAL, "GRAPHICS_MAX_CACHE_PARTITIONS %d ", GRAPHICS_MAX_CACHE_PARTITIONS));
#endif
#ifdef GRAPHICS_CACHE_PARTITION_0_SIZE
    DBG((CVR_MJR, MOD_DAL, "GRAPHICS_CACHE_PARTITION_0_SIZE %d ", GRAPHICS_CACHE_PARTITION_0_SIZE));
#endif
#ifdef GRAPHICS_CACHE_PARTITION_1_SIZE
    DBG((CVR_MJR, MOD_DAL, "GRAPHICS_CACHE_PARTITION_1_SIZE %d ", GRAPHICS_CACHE_PARTITION_1_SIZE));
#endif
#ifdef GRAPHICS_CACHE_PARTITION_2_SIZE
    DBG((CVR_MJR, MOD_DAL, "GRAPHICS_CACHE_PARTITION_2_SIZE %d ", GRAPHICS_CACHE_PARTITION_2_SIZE));
#endif
#ifdef GRAPHICS_CACHE_PARTITION_3_SIZE
    DBG((CVR_MJR, MOD_DAL, "GRAPHICS_CACHE_PARTITION_3_SIZE %d ", GRAPHICS_CACHE_PARTITION_3_SIZE));
#endif
#ifdef GRAPHICS_UNKNOWN_CHARACTER
    DBG((CVR_MJR, MOD_DAL, "GRAPHICS_UNKNOWN_CHARACTER: '%c'  (value 0x%x)", (char)GRAPHICS_UNKNOWN_CHARACTER, (int)GRAPHICS_UNKNOWN_CHARACTER));
#endif

#ifdef GRAPHICS_ENABLE_MEMORY_CACHE
    DBG((CVR_MJR, MOD_DAL, "GRAPHICS_ENABLE_MEMORY_CACHE - ON"));
#endif

#ifdef GRAPHICS_HW_BLITTER_THRESHOLD
    DBG((CVR_MJR, MOD_DAL, "GRAPHICS_HW_BLITTER_THRESHOLD: %d", GRAPHICS_HW_BLITTER_THRESHOLD));
#endif

#ifdef GRAPHICS_CMM_MEMORY_SIZE
        DBG((CVR_MJR, MOD_DAL, "GRAPHICS_CMM_MEMORY_SIZE: %d", GRAPHICS_CMM_MEMORY_SIZE));
#endif

#ifdef GRAPHICS_HW_FILL_THRESHOLD
        DBG((CVR_MJR, MOD_DAL, "GRAPHICS_HW_FILL_THRESHOLD: %d", GRAPHICS_HW_FILL_THRESHOLD));
#endif

#ifdef GRAPHICS_IFRAME_CACHE_SIZE
        DBG((CVR_MJR, MOD_DAL, "GRAPHICS_IFRAME_CACHE_SIZE: %d", GRAPHICS_IFRAME_CACHE_SIZE));
#endif

#ifdef MAX_OPERATION_FOR_BLITTER_LIST
        DBG((CVR_MJR, MOD_DAL, "MAX_OPERATION_FOR_BLITTER_LIST: %d", MAX_OPERATION_FOR_BLITTER_LIST));
#endif

#ifdef MAX_NO_OF_BATCHBLIT_CLIENT
        DBG((CVR_MJR, MOD_DAL, "MAX_NO_OF_BATCHBLIT_CLIENT: %d", MAX_NO_OF_BATCHBLIT_CLIENT));
#endif

#ifdef GRAPHICS_IFRAME_CACHE_USED
        DBG((CVR_MJR, MOD_DAL, "GRAPHICS_IFRAME_CACHE_USED - on"));
#endif

#ifdef GRAPHICS_DEBUG_USE_PRINTF
    DBG((CVR_MJR, MOD_DAL, "GRAPHICS_DEBUG_USE_PRINTF - ON"));
#endif

#ifdef GRAPHICS_COMPACTION_THROUGH_BLITTER
    DBG((CVR_MJR, MOD_DAL, "GRAPHICS_COMPACTION_THROUGH_BLITTER - ON"));
#endif

#ifdef GRAPHICS_BLITTER_MAX_WIDTH
        DBG((CVR_MJR, MOD_DAL, "GRAPHICS_BLITTER_MAX_WIDTH: %d", GRAPHICS_BLITTER_MAX_WIDTH));
#endif

#ifdef GRAPHICS_BLITTER_MAX_HEIGHT
        DBG((CVR_MJR, MOD_DAL, "GRAPHICS_BLITTER_MAX_HEIGHT: %d", GRAPHICS_BLITTER_MAX_HEIGHT));
#endif

#ifdef GRAPHICS_BLITTER_DIMENSIONS_TEST
    DBG((CVR_MJR, MOD_DAL, "GRAPHICS_BLITTER_DIMENSIONS_TEST - ON"));
#endif

#ifdef PLATFORM_GRAPHICS_BLITTER_MAX_WIDTH_TEST
    DBG((CVR_MJR, MOD_DAL, "PLATFORM_GRAPHICS_BLITTER_MAX_WIDTH_TEST - ON"));
#endif

#ifdef GRAPHICS_BLITTER_MAX_HEIGHT_TEST
    DBG((CVR_MJR, MOD_DAL, "GRAPHICS_BLITTER_MAX_HEIGHT_TEST - ON"));
#endif

#ifdef DAVINCI_DEBUG_USE_COMPONENT_DEBUG_MATRIX
    DBG((CVR_MJR, MOD_DAL, "DAVINCI_DEBUG_USE_COMPONENT_DEBUG_MATRIX - ON"));
#else
#ifdef DAVINCI_DEBUG_MODULE_DAL
            DBG((CVR_MJR, MOD_DAL, "DAVINCI_DEBUG_MODULE_DAL - ON"));
#endif
#ifdef DAVINCI_DEBUG_MODULE_DV3
            DBG((CVR_MJR, MOD_DAL, "DAVINCI_DEBUG_MODULE_DV3 - ON"));
#endif
#ifdef DAVINCI_DEBUG_MODULE_FONTENGINE
            DBG((CVR_MJR, MOD_DAL, "DAVINCI_DEBUG_MODULE_FONTENGINE - ON"));
#endif
#ifdef DAVINCI_DEBUG_MODULE_IMAGE_DECODER
            DBG((CVR_MJR, MOD_DAL, "DAVINCI_DEBUG_MODULE_IMAGE_DECODER - ON"));
#endif
#ifdef DAVINCI_DEBUG_MODULE_LEGACY
            DBG((CVR_MJR, MOD_DAL, "DAVINCI_DEBUG_MODULE_LEGACY - ON"));
#endif
#ifdef DAVINCI_DEBUG_MODULE_SUBTITLE
            DBG((CVR_MJR, MOD_DAL, "DAVINCI_DEBUG_MODULE_SUBTITLE - ON"));
#endif
#ifdef DAVINCI_DEBUG_MODULE_MEMORY
            DBG((CVR_MJR, MOD_DAL, "DAVINCI_DEBUG_MODULE_MEMORY - ON"));
#endif

#ifdef DAVINCI_DEBUG_SEVERITY_FATAL
    DBG((CVR_MJR, MOD_DAL, "DAVINCI_DEBUG_SEVERITY_FATAL - ON"));
#endif

#ifdef DAVINCI_DEBUG_SEVERITY_ERROR
    DBG((CVR_MJR, MOD_DAL, "DAVINCI_DEBUG_SEVERITY_ERROR - ON"));
#endif

#ifdef DAVINCI_DEBUG_SEVERITY_WARNING
    DBG((CVR_MJR, MOD_DAL, "DAVINCI_DEBUG_SEVERITY_WARNING - ON"));
#endif

#ifdef DAVINCI_DEBUG_SEVERITY_CAUTION
    DBG((CVR_MJR, MOD_DAL, "DAVINCI_DEBUG_SEVERITY_CAUTION - ON"));
#endif

#ifdef DAVINCI_DEBUG_SEVERITY_MILESTONE
    DBG((CVR_MJR, MOD_DAL, "DAVINCI_DEBUG_SEVERITY_MILESTONE - ON"));
#endif

#ifdef DAVINCI_DEBUG_SEVERITY_FREQUENT
    DBG((CVR_MJR, MOD_DAL, "DAVINCI_DEBUG_SEVERITY_FREQUENT - ON"));
#endif

#ifdef DAVINCI_DEBUG_SEVERITY_TRACE
    DBG((CVR_MJR, MOD_DAL, "DAVINCI_DEBUG_SEVERITY_TRACE - ON"));
#endif
#ifdef GRAPHICS_CDI_DISABLE_INTERMEDIATE_IFRAME_BUFFER
    DBG((CVR_MJR, MOD_DAL, "GRAPHICS_CDI_DISABLE_INTERMEDIATE_IFRAME_BUFFER - ON"));
#endif
#endif /* End of GRAPHICS_DEBUG_USE_PRINTF */

    DBG((CVR_MJR, MOD_DAL, "<<GRAPHICS CONFIGURATIONS"));

}

static uint16_t load_default_clut(void)
{
    uint16_t result = ERR_DAVINCI_OK;
    uint32_t clut_index = 0;
	const alpha_rgb_entry default_ui_clut[PALETTE_SIZE_256] =
    {
        /* Alpha, R, G, B */
        {   0, 251,   0, 255 }, /* 000 */
        {   0,   0,   0,   1 }, /* 001 */
        { 204,  50,  68, 122 }, /* 002 */
        { 204,  42,  56,  98 }, /* 003 */
        { 204,  34,  44,  76 }, /* 004 */
        { 204,  16,  24,  44 }, /* 005 */
        { 204,  16,  24,  44 }, /* 006 */
        { 204,   2,   2,   2 }, /* 007 */
        { 255, 124, 124, 124 }, /* 008 */
        { 255, 106, 120, 149 }, /* 009 */
        { 255,  18,  22,  42 }, /* 010 */
        { 255, 120,  94,  34 }, /* 011 */
        { 255,  46,  36,  16 }, /* 012 */
        { 255,  62,  48,  16 }, /* 013 */
        { 255,  90,  70,  24 }, /* 014 */
        { 255, 106,  82,  28 }, /* 015 */
        { 255,  54,  56,  66 }, /* 016 */
        { 255,  78,  68,  56 }, /* 017 */
        { 255, 100,  82,  44 }, /* 018 */
        { 255,  80,  96, 141 }, /* 019 */
        { 255,  32,  38,  56 }, /* 020 */
        { 255,  40,  48,  72 }, /* 021 */
        { 255,  60,  72, 106 }, /* 022 */
        { 255,  38,  48,  88 }, /* 023 */
        { 255,  56,  78, 137 }, /* 024 */
        { 255,  72,  92, 141 }, /* 025 */
        { 255,  46,  66, 118 }, /* 026 */
        { 255,  80,  88, 102 }, /* 027 */
        { 255,  26,  34,  70 }, /* 028 */
        { 255,  54,  64,  96 }, /* 029 */
        { 255,  18,  30,  68 }, /* 030 */
        { 255,  16,  28,  62 }, /* 031 */
        { 255,   8,  10,  16 }, /* 032 */
        { 255, 100, 100, 100 }, /* 033 */
        { 255,  66,  66,  66 }, /* 034 */
        { 255,  34,  34,  34 }, /* 035 */
        { 255, 116, 116,  50 }, /* 036 */
        { 255,  22,  86,  54 }, /* 037 */
        { 255, 128,  46,  48 }, /* 038 */
        { 255, 131,  72,  34 }, /* 039 */
        { 255,   0,   0,   0 }, /* 040 */
        { 255, 255, 255, 255 }, /* 041 */
        { 255, 255, 255, 204 }, /* 042 */
        { 255, 255, 255, 153 }, /* 043 */
        { 255, 255, 255, 102 }, /* 044 */
        { 255, 255, 255,  51 }, /* 045 */
        { 255, 255, 255,   0 }, /* 046 */
        { 255, 255, 204, 255 }, /* 047 */
        { 255, 255, 204, 204 }, /* 048 */
        { 255, 255, 204, 153 }, /* 049 */
        { 255, 255, 204, 102 }, /* 050 */
        { 255, 255, 204,  51 }, /* 051 */
        { 255, 255, 204,   0 }, /* 052 */
        { 255, 255, 153, 255 }, /* 053 */
        { 255, 255, 153, 204 }, /* 054 */
        { 255, 255, 153, 153 }, /* 055 */
        { 255, 255, 153, 102 }, /* 056 */
        { 255, 255, 153,  51 }, /* 057 */
        { 255, 255, 153,   0 }, /* 058 */
        { 255, 255, 102, 255 }, /* 059 */
        { 255, 255, 102, 204 }, /* 060 */
        { 255, 255, 102, 153 }, /* 061 */
        { 255, 255, 102, 102 }, /* 062 */
        { 255, 255, 102,  51 }, /* 063 */
        { 255, 255, 102,   0 }, /* 064 */
        { 255, 255,  51, 255 }, /* 065 */
        { 255, 255,  51, 204 }, /* 066 */
        { 255, 255,  51, 153 }, /* 067 */
        { 255, 255,  51, 102 }, /* 068 */
        { 255, 255,  51,  51 }, /* 069 */
        { 255, 255,  51,   0 }, /* 070 */
        { 255, 255,   0, 255 }, /* 071 */
        { 255, 255,   0, 204 }, /* 072 */
        { 255, 255,   0, 153 }, /* 073 */
        { 255, 255,   0, 102 }, /* 074 */
        { 255, 255,   0,  51 }, /* 075 */
        { 255, 255,   0,   0 }, /* 076 */
        { 255, 204, 255, 255 }, /* 077 */
        { 255, 204, 255, 204 }, /* 078 */
        { 255, 204, 255, 153 }, /* 079 */
        { 255, 204, 255, 102 }, /* 080 */
        { 255, 204, 255,  51 }, /* 081 */
        { 255, 204, 255,   0 }, /* 082 */
        { 255, 204, 204, 255 }, /* 083 */
        { 255, 204, 204, 204 }, /* 084 */
        { 255, 204, 204, 153 }, /* 085 */
        { 255, 204, 204, 102 }, /* 086 */
        { 255, 204, 204,  51 }, /* 087 */
        { 255, 204, 204,   0 }, /* 088 */
        { 255, 204, 153, 255 }, /* 089 */
        { 255, 204, 153, 204 }, /* 090 */
        { 255, 204, 153, 153 }, /* 091 */
        { 255, 204, 153, 102 }, /* 092 */
        { 255, 204, 153,  51 }, /* 093 */
        { 255, 204, 153,   0 }, /* 094 */
        { 255, 204, 102, 255 }, /* 095 */
        { 255, 204, 102, 204 }, /* 096 */
        { 255, 204, 102, 153 }, /* 097 */
        { 255, 204, 102, 102 }, /* 098 */
        { 255, 204, 102,  51 }, /* 099 */
        { 255, 204, 102,   0 }, /* 100 */
        { 255, 204,  51, 255 }, /* 101 */
        { 255, 204,  51, 204 }, /* 102 */
        { 255, 204,  51, 153 }, /* 103 */
        { 255, 204,  51, 102 }, /* 104 */
        { 255, 204,  51,  51 }, /* 105 */
        { 255, 204,  51,   0 }, /* 106 */
        { 255, 204,   0, 255 }, /* 107 */
        { 255, 204,   0, 204 }, /* 108 */
        { 255, 204,   0, 153 }, /* 109 */
        { 255, 204,   0, 102 }, /* 110 */
        { 255, 204,   0,  51 }, /* 111 */
        { 255, 204,   0,   0 }, /* 112 */
        { 255, 153, 255, 255 }, /* 113 */
        { 255, 153, 255, 204 }, /* 114 */
        { 255, 153, 255, 153 }, /* 115 */
        { 255, 153, 255, 102 }, /* 116 */
        { 255, 153, 255,  51 }, /* 117 */
        { 255, 153, 255,   0 }, /* 118 */
        { 255, 153, 204, 255 }, /* 119 */
        { 255, 153, 204, 204 }, /* 120 */
        { 255, 153, 204, 153 }, /* 121 */
        { 255, 153, 204, 102 }, /* 122 */
        { 255, 153, 204,  51 }, /* 123 */
        { 255, 153, 204,   0 }, /* 124 */
        { 255, 153, 153, 255 }, /* 125 */
        { 255, 153, 153, 204 }, /* 126 */
        { 255, 153, 153, 153 }, /* 127 */
        { 255, 153, 153, 102 }, /* 128 */
        { 255, 153, 153,  51 }, /* 129 */
        { 255, 153, 153,   0 }, /* 130 */
        { 255, 153, 102, 255 }, /* 131 */
        { 255, 153, 102, 204 }, /* 132 */
        { 255, 153, 102, 153 }, /* 133 */
        { 255, 153, 102, 102 }, /* 134 */
        { 255, 153, 102,  51 }, /* 135 */
        { 255, 153, 102,   0 }, /* 136 */
        { 255, 153,  51, 255 }, /* 137 */
        { 255, 153,  51, 204 }, /* 138 */
        { 255, 153,  51, 153 }, /* 139 */
        { 255, 153,  51, 102 }, /* 140 */
        { 255, 153,  51,  51 }, /* 141 */
        { 255, 153,  51,   0 }, /* 142 */
        { 255, 153,   0, 255 }, /* 143 */
        { 255, 153,   0, 204 }, /* 144 */
        { 255, 153,   0, 153 }, /* 145 */
        { 255, 153,   0, 102 }, /* 146 */
        { 255, 153,   0,  51 }, /* 147 */
        { 255, 153,   0,   0 }, /* 148 */
        { 255, 102, 255, 255 }, /* 149 */
        { 255, 102, 255, 204 }, /* 150 */
        { 255, 102, 255, 153 }, /* 151 */
        { 255, 102, 255, 102 }, /* 152 */
        { 255, 102, 255,  51 }, /* 153 */
        { 255, 102, 255,   0 }, /* 154 */
        { 255, 102, 204, 255 }, /* 155 */
        { 255, 102, 204, 204 }, /* 156 */
        { 255, 102, 204, 153 }, /* 157 */
        { 255, 102, 204, 102 }, /* 158 */
        { 255, 102, 204,  51 }, /* 159 */
        { 255, 102, 204,   0 }, /* 160 */
        { 255, 102, 153, 255 }, /* 161 */
        { 255, 102, 153, 204 }, /* 162 */
        { 255, 102, 153, 153 }, /* 163 */
        { 255, 102, 153, 102 }, /* 164 */
        { 255, 102, 153,  51 }, /* 165 */
        { 255, 102, 153,   0 }, /* 166 */
        { 255, 102, 102, 255 }, /* 167 */
        { 255, 102, 102, 204 }, /* 168 */
        { 255, 102, 102, 153 }, /* 169 */
        { 255, 102, 102, 102 }, /* 170 */
        { 255, 102, 102,  51 }, /* 171 */
        { 255, 102, 102,   0 }, /* 172 */
        { 255, 102,  51, 255 }, /* 173 */
        { 255, 102,  51, 204 }, /* 174 */
        { 255, 102,  51, 153 }, /* 175 */
        { 255, 102,  51, 102 }, /* 176 */
        { 255, 102,  51,  51 }, /* 177 */
        { 255, 102,  51,   0 }, /* 178 */
        { 255, 102,   0, 255 }, /* 179 */
        { 255, 102,   0, 204 }, /* 180 */
        { 255, 102,   0, 153 }, /* 181 */
        { 255, 102,   0, 102 }, /* 182 */
        { 255, 102,   0,  51 }, /* 183 */
        { 255, 102,   0,   0 }, /* 184 */
        { 255,  51, 255, 255 }, /* 185 */
        { 255,  51, 255, 204 }, /* 186 */
        { 255,  51, 255, 153 }, /* 187 */
        { 255,  51, 255, 102 }, /* 188 */
        { 255,  51, 255,  51 }, /* 189 */
        { 255,  51, 255,   0 }, /* 190 */
        { 255,  51, 204, 255 }, /* 191 */
        { 255,  51, 204, 204 }, /* 192 */
        { 255,  51, 204, 153 }, /* 193 */
        { 255,  51, 204, 102 }, /* 194 */
        { 255,  51, 204,  51 }, /* 195 */
        { 255,  51, 204,   0 }, /* 196 */
        { 255,  51, 153, 255 }, /* 197 */
        { 255,  51, 153, 204 }, /* 198 */
        { 255,  51, 153, 153 }, /* 199 */
        { 255,  51, 153, 102 }, /* 200 */
        { 255,  51, 153,  51 }, /* 201 */
        { 255,  51, 153,   0 }, /* 202 */
        { 255,  51, 102, 255 }, /* 203 */
        { 255,  51, 102, 204 }, /* 204 */
        { 255,  51, 102, 153 }, /* 205 */
        { 255,  51, 102, 102 }, /* 206 */
        { 255,  51, 102,  51 }, /* 207 */
        { 255,  51, 102,   0 }, /* 208 */
        { 255,  51,  51, 255 }, /* 209 */
        { 255,  51,  51, 204 }, /* 210 */
        { 255,  51,  51, 153 }, /* 211 */
        { 255,  51,  51, 102 }, /* 212 */
        { 255,  51,  51,  51 }, /* 213 */
        { 255,  51,  51,   0 }, /* 214 */
        { 255,  51,   0, 255 }, /* 215 */
        { 255,  51,   0, 204 }, /* 216 */
        { 255,  51,   0, 153 }, /* 217 */
        { 255,  51,   0, 102 }, /* 218 */
        { 255,  51,   0,  51 }, /* 219 */
        { 255,  51,   0,   0 }, /* 220 */
        { 255,   0, 255, 255 }, /* 221 */
        { 255,   0, 255, 204 }, /* 222 */
        { 255,   0, 255, 153 }, /* 223 */
        { 255,   0, 255, 102 }, /* 224 */
        { 255,   0, 255,  51 }, /* 225 */
        { 255,   0, 255,   0 }, /* 226 */
        { 255,   0, 204, 255 }, /* 227 */
        { 255,   0, 204, 204 }, /* 228 */
        { 255,   0, 204, 153 }, /* 229 */
        { 255,   0, 204, 102 }, /* 230 */
        { 255,   0, 204,  51 }, /* 231 */
        { 255,   0, 204,   0 }, /* 232 */
        { 255,   0, 153, 255 }, /* 233 */
        { 255,   0, 153, 204 }, /* 234 */
        { 255,   0, 153, 153 }, /* 235 */
        { 255,   0, 153, 102 }, /* 236 */
        { 255,   0, 153,  51 }, /* 237 */
        { 255,   0, 153,   0 }, /* 238 */
        { 255,   0, 102, 255 }, /* 239 */
        { 255,   0, 102, 204 }, /* 240 */
        { 255,   0, 102, 153 }, /* 241 */
        { 255,   0, 102, 102 }, /* 242 */
        { 255,   0, 102,  51 }, /* 243 */
        { 255,   0, 102,   0 }, /* 244 */
        { 255,   0,  51, 255 }, /* 245 */
        { 255,   0,  51, 204 }, /* 246 */
        { 255,   0,  51, 153 }, /* 247 */
        { 255,   0,  51, 102 }, /* 248 */
        { 255,   0,  51,  51 }, /* 249 */
        { 255,   0,  51,   0 }, /* 250 */
        { 255,   0,   0, 255 }, /* 251 */
        { 255,   0,   0, 204 }, /* 252 */
        { 255,   0,   0, 153 }, /* 253 */
        { 255,   0,   0, 102 }, /* 254 */
        { 255,   0,   0,  51 }  /* 255 */
    };
    clut_index = 0;
    while(clut_index < PALETTE_SIZE_256)
    {
        soft_ui_clut[clut_index].alpha     = default_ui_clut[clut_index].alpha;
        soft_ui_clut[clut_index].r         = default_ui_clut[clut_index].r;
        soft_ui_clut[clut_index].g         = default_ui_clut[clut_index].g;
        soft_ui_clut[clut_index].b         = default_ui_clut[clut_index].b;
        clut_index++;
    }
    return result;
}

/**
 * graphics device init, currenly manages only blitter
 */
int32_t graphicsDevicesInit(void)
{
   int32_t rc = ERR_DAVINCI_OK;

   rc = Blitter_Init();
   if(rc != ERR_DAVINCI_OK)
   {
       DBG((CVR_FTL, MOD_DAL, "Blitter Initialisation and Capability failed rc=%x\n", rc));
   }

   setDavinciPixelFormat(Blitter_GetSourcePixelFormat());
   return rc;
}
/******************************************************************************
 * Function:      CDIReopenGraphicsContigMemoryDevice
 * Inputs:        None
 * Ouputs:        None
 * Returns:       status
 *                ERR_DAVINCI_OK/ERR_DAVINCI_BADPARAM/ERR_DAVINCI_NOMEM
 * Description:  This function will calculate required contig memory size
 *               +reopens contig memory device
 *               +init cached canvas partition
 *               + request CMM to manage contig memory
 *******************************************************************************/
int32_t CDIReopenGraphicsContigMemoryDevice(void)
{
    int32_t status = ERR_DAVINCI_OK;

    /* calculate required Graphics Contig memory and open contig device
            with that size*/
    status = CDIGraphicsCalculateAndOpenContigMemoryDevice(&f_contigmem);
    DBG((CVR_WRN, MOD_DAL, "CDIGraphicsCalculateAndOpenContigMemoryDevicestatus = %X\n", status));
    if(status == ERR_DAVINCI_OK)
    {
#ifdef ENABLE_DV3_OPENGL_MODE
        status = SetupContigMemPartitionsInOGLMode(f_contigmem, FALSE);
        DBG((CVR_WRN, MOD_DAL, "SetupContigMemPartitionsInOGLMode = %X, initPixmap 0X%X\n", status, FALSE));
#else
        status = SetupContigMemPartitions(f_contigmem);
        DBG((CVR_WRN, MOD_DAL, "SetupContigMemPartitions = %X\n", status));
#endif
    }
    return status;
}
/******************************************************************************
 * Function:      CDIGraphicsCloseContigMemoryDevice
 * Inputs:        None
 * Ouputs:        None
 * Returns:       None
 * Description:   closes contig memory device
 *******************************************************************************/
void CDIGraphicsCloseContigMemoryDevice(void)
{
    int32_t status = ERR_DAVINCI_OK;

    /* close contig memory device*/
    status = ContigMsync();
    DBG((CVR_WRN, MOD_DAL, "ContigMsync = %X\n", status));
    ContigFree(f_contigmem);
    f_contigmem = NULL;
    status = SHIMCloseContigMemoryDevice();
    DBG((CVR_WRN, MOD_DAL, "SHIMCloseContigMemoryDevice = %X\n", status));
    DBG((CVR_WRN, MOD_DAL, "CDIGraphicsCloseContigMemoryDevice = %X\n", status));
}
/******************************************************************************
 * Function:      CDIGraphicsCalculateAndOpenContigMemoryDevice
 * Inputs:        None
 * Ouputs:        *contigmem
 * Returns:       status
 *                ERR_DAVINCI_OK/ERR_DAVINCI_BADPARAM/ERR_DAVINCI_NOMEM
 * Description:  This function will calculate required contig memory size
 *                + requests Shim to open contig memory device with required
 *                  memory size..
 *******************************************************************************/
int32_t CDIGraphicsCalculateAndOpenContigMemoryDevice(uint8_t **contigmem)
{
    int32_t status = ERR_DAVINCI_OK;
    int totalContigMemorySize = 0;
    uint32_t baseAlignment = 0;
#ifdef GRAPHICS_BITMAP_BUFFER_BASE_ALIGNMENT
    uint32_t Xalignment, Yalignment, bytesPerLine;

    Blitter_GetFormatConstraints(DAVINCI_PIXEL_FORMAT_ARGB32_PACKED_PREMULT,
                                    &Xalignment, &Yalignment,
                                    &baseAlignment, &bytesPerLine);
    DBG((CVR_MJR, MOD_DAL, "CDIGraphicsCalculateAndOpenContigMemoryDevice():\
            Blitter_GetFormatConstraints():Xalignment %d, Yalignment %d, \
            baseAlignment %d, bytesPerLine %d", Xalignment, Yalignment,
                                            baseAlignment, bytesPerLine));
    g_bitmapBufferBaseAlignment  = baseAlignment;
#endif/*GRAPHICS_BITMAP_BUFFER_BASE_ALIGNMENT*/
    if(contigmem == NULL)
    {
        DBG((CVR_ERR, MOD_DAL, "contigmem == NULL, input ERR_DAVINCI_BADPARAM\n"));
        status = ERR_DAVINCI_BADPARAM;
    }
    else
    {
        setGraphicsCMMPartitionSize(GRAPHICS_CMM_MEMORY_SIZE +
                                    GRAPHICS_CANVAS_CACHE_RESERVED_SIZE  +
                                    ONSCREEN_OFFSCREEN_PLANE_SIZE +
                                    GRAPHICS_NETFLIX_PIXMAP_CONTIG_MEM_SIZE +
                                    GRAPHICS_WEBKIT_PIXMAP_CONTIG_MEM_SIZE
                                        );

        setNetFrontCMMPartitionSize(GRAPHICS_NETFRONT_MEMORY_SIZE);

        setWatermarkCMMPartitionSize(GRAPHICS_WATERMARK_MEMORY_SIZE);

        DBG((CVR_MJR, MOD_DAL, "Setup ON SCREEN and OFF SCREEN OSD Surfaces \n \
                CMM Partition Size:%d", getGraphicsCMMPartitionSize()));
        /* Setup Contiguous memory. Always create the contig mem buffer in HD
            size, thus we maintain same pointers both in HD and SD */
        totalContigMemorySize = CONTIG_MEM_SIZE +
                                /* for onscreen, offscreen etc. */
                                getGraphicsCMMPartitionSize() +
                                /* for dynamic canvas and planes */+
                                init_getDavinciIFrameCachePartitionSize() +
                                getNetFrontCMMPartitionSize()+
                                getWatermarkCMMPartitionSize()+
                                baseAlignment;

        PROFILING_SET_TOTAL_CONTIG_MEM_SIZE(totalContigMemorySize);

        status = ContigMemoryInit((size_t)totalContigMemorySize);
        if(status == ERR_DAVINCI_OK)
        {
            *contigmem = (uint8_t *)ContigMalloc((size_t)totalContigMemorySize);
            DBG((CVR_MJR, MOD_DAL, "ContigMemoryInit: status = %d, size = %d:\
                   Pointer:%p\n", status, totalContigMemorySize, *contigmem));
#ifdef ENABLE_CONTIGMEM_ANALYSIS
           graphicsContigMemBreakup(totalContigMemorySize);
#endif
#ifdef GRAPHICS_BITMAP_BUFFER_BASE_ALIGNMENT
            if(*contigmem)
            {
              /*Alignening cotig memory address to platforms baseAlignment,
                so that the screen buffers like back buffer, Iframe also
                aumatically aligned to baseAlignment, (this is done as per CDI) */
                if( baseAlignment && (((uint32_t)*contigmem) % baseAlignment))
                {
                    *contigmem = *contigmem +
                                (baseAlignment -
                                    (((uint32_t)*contigmem) % baseAlignment));
                }
            }
            else
            {
                DBG((CVR_ERR, MOD_DAL, "ContigMalloc: failed"));
                status = ERR_DAVINCI_NOMEM;
                SHIMCloseContigMemoryDevice();
            }
#endif/*GRAPHICS_BITMAP_BUFFER_BASE_ALIGNMENT*/
        }
        else
        {
            DBG((CVR_ERR, MOD_DAL, "ContigMemoryInit: failed HDI_STATUS 0X%X",
                                                                    status));
            status = ERR_DAVINCI_NOMEM;
        }
    }
    DBG((CVR_MJR, MOD_DAL, "CDIGraphicsCalculateAndOpenContigMemoryDevice: \
                        status =%X\n", status));
    return status;
}
int32_t graphicsContigMemInit(void)
{
    int32_t status = ERR_DAVINCI_OK;

    status = CDIGraphicsCalculateAndOpenContigMemoryDevice(&f_contigmem);
#ifdef GRAPHICS_BLITTER_DIMENSIONS_TEST
    /* Store contigmem pointer in a global variable.The global variable will be
        used by Graphics Test code to get the width/height threshold for blitter*/
    testmem = f_contigmem;
    /* Call Graphics test code to get the max width that Blitter can take*/
#ifdef GRAPHICS_BLITTER_MAX_WIDTH_TEST
    BlitterCopyAreaRectWidthThresholdTest();
#endif
    /* Call Graphics test code to get the max height that Blitter can take*/
#ifdef GRAPHICS_BLITTER_MAX_HEIGHT_TEST
    BlitterCopyAreaRectHeightThresholdTest();
#endif
#endif
    if(status == ERR_DAVINCI_OK)
    {
#ifdef ENABLE_DV3_OPENGL_MODE
        status = SetupContigMemPartitionsInOGLMode(f_contigmem, TRUE);
#else
        status = SetupContigMemPartitions(f_contigmem);
#endif
    }
    DBG( (CVR_MJR, MOD_DAL, "graphicsContigMemInit: finished  with *** %s***\n",
            (status == ERR_DAVINCI_OK ? "NO ERRORS" : "ERRORS")) );

#ifdef ENABLE_CONTIGMEM_ANALYSIS
    graphicsContigMemLayout();
#endif
    return status;
}


int32_t CDIGraphicsDevices_Init(void)
{
    int32_t rc = ERR_DAVINCI_OK;
    OS_EVENT *cdirefresh_lock = NULL;


#ifdef DAVINCI_DEBUG_RUNTIME_SUPPORT
    davinciDebug_init();
#endif

#if defined (FEATURE_CMAF_2_0) && defined (ADVANCE_KEY_EVENT) && defined(ENABLE_DV3_OPENGL_MULTI_PROC_MODE)
    GFXIPCServer_populateAdvanceKeyList();
#endif

#ifdef DAVINCI_ENABLE_CANVAS_VALIDATION
    davinciDebug_enableCanvasValidation();
#endif

    printGraphicsConfiguration();

    DBG((CVR_MJR, MOD_DAL, ">>CDIGraphicsInit(): I'm in HD mode. I'm built with GRAPHICS_ISSUE6_AMD3_SUPPORT\n"));

    /* START - create cdiRefresh semaphore, which would be used by refresh task and onscreen */
    cdirefresh_lock = OSSemCreate(1);
    if(cdirefresh_lock == NULL)
    {
        rc = ERR_DAVINCI_FAILED;
        DBG((CVR_ERR, MOD_DAL, "CDIGraphicsInit() Unable to create semaphore cdirefresh_lock\n"));
        return rc;
    }
    f_OSDRefreshLock.ownedTaskID = DAVINCI_INVALID_TASK_ID;
    f_OSDRefreshLock.lockCount = 0;
    f_OSDRefreshLock.sem = cdirefresh_lock;
    /* END - create cdiRefresh semaphore */

    rc = createViewportLock();
   if(rc != ERR_DAVINCI_OK)
   {
       DBG((CVR_ERR, MOD_DAL, "CDIGraphicsInit() Unable to create semaphore createViewportLock\n"));
       return rc;
   }

   graphicsDevicesInit();
   identifyGfxSurfacesAndGfxViewports();
   graphicsContigMemInit();


    populateDefaultInputOutputResolution();
    updateInputOperationArea();
    updateOutputOperationArea();
    /* Create default  app list for plane management */
    createPlaneApplicationGroups();


    rc = OSDInit();


#ifdef GRAPHICS_SYNC_REFRESH_FLIP_MODEL
    rc = OSDFlip_InitTask();
#endif /* GRAPHICS_SYNC_REFRESH_FLIP_MODEL */

    OSDRenderingMode_Init();
#ifdef FEATURE_ANIMAGIK
    rc |= InitAnimationEngine();/* AnimEng: Initialization */
#endif

    if (rc != ERR_DAVINCI_OK)
    {
        DBG((CVR_FTL, MOD_DAL, "CDIGraphicsInit Failed: rc: %d\n", rc));
    }
    DBG((CVR_MJR, MOD_DAL, "<<CDIGraphicsInit Completed rc=%d\n",rc));

#ifdef GRAPHICS_MULTIPROCESS_FRAMEWORK
    extern STATUS APIDavinci_RegisterInterfaceWithMWIPCServer(void);
    rc = APIDavinci_RegisterInterfaceWithMWIPCServer();
    if( rc != OK)
    {
        DBG((CVR_ERR, MOD_SRV, "APIDavinci_RegisterInterfaceWithMWIPCServer FAILED - error:%d", rc));
    }
#endif

#ifdef GRAPHICS_WORKER_THREADS_ENABLE
    rc = WorkerThread_Init();
    if (rc != ERR_DAVINCI_OK)
    {
        DBG((CVR_FTL, MOD_DAL, "Worker Thread could not be created. status = %d",rc));
    }
#endif

/***************** Load Default CLUT (to H/W)***************************************/
    if(rc == ERR_DAVINCI_OK)
    {
        default_surface_clut.firstIndex = 0;
        default_surface_clut.lastIndex  = PALETTE_SIZE_256 - 1; /* 0 to PALETTE_SIZE_256 */
        default_surface_clut.clut       = (const uint32_t*)(&soft_ui_clut);
        soft_ui_clut[PALETTE_ENTRY_FOR_CLEAR].alpha = 0; /* must be clear/transparent */
    }

    rc = load_default_clut(); /* Load our Local CLUT8 to ARGB32 Palette into soft_ui_clut[] */

#ifdef FEATURE_ANDROID_PROFILE
        /* Release the semaphore to indicate Graphics init is done */
        OSSemPost(android_sync_sem);
#endif

    return rc;
}

int32_t cdi_stop( void )
{
    DBG((CVR_MJR, MOD_DAL, "cdi_stop "));
    iframedecoder_close();
    DBG((CVR_MJR, MOD_DAL, "cdi_stop - status:0x%0X", ERR_DAVINCI_OK));
    return ERR_DAVINCI_OK;
}

/*SetupConfigMem*/
int32_t SetupContigMemPartitions(uint8_t *contigmem)
{
    int32_t status = ERR_DAVINCI_OK;

    if(contigmem != NULL)
    {
        /* Initialise Graphics Cache Partition memory pointer,
        This pointer will be used to cache the resources(for e.g iframe) */
#ifdef GRAPHICS_CMM_PARTITION_USED
        davinci_cmm_partition = contigmem + CONTIG_MEM_SIZE;
#endif
        f_davinciIframeCachePartition = contigmem + CONTIG_MEM_SIZE + getGraphicsCMMPartitionSize();
        f_davinciNetfrontContigmem = contigmem + CONTIG_MEM_SIZE  + getGraphicsCMMPartitionSize() +  init_getDavinciIFrameCachePartitionSize();
        f_davinciWatermarkContigmem = contigmem + CONTIG_MEM_SIZE  + getGraphicsCMMPartitionSize() +  init_getDavinciIFrameCachePartitionSize() + getNetFrontCMMPartitionSize();
        DBG((CVR_MJR, MOD_DAL, "init_getDavinciIFrameCachePartitionSize() -0X%x,davinciIframeCachePartition -0X%x \n", init_getDavinciIFrameCachePartitionSize(),f_davinciIframeCachePartition));
#ifndef GRAPHICS_CDI_DISABLE_INTERMEDIATE_IFRAME_BUFFER
        f_mem_stillplanebuff  = contigmem;
        f_mem_backBuffEx = f_mem_stillplanebuff + SINGLE_SCREENBUFFER_SIZE;
#else
        f_mem_backBuffEx = contigmem;
#endif
        DBG((CVR_MJR, MOD_DAL, "OSDInit: contigmem_onscreen 0X%x f_mem_offscreen 0X%x  contigmem_backBuffEx 0X%x\n",f_mem_onscreen,f_mem_offscreen,f_mem_backBuffEx));

        f_backBuffEx.type = BLITTER_BUFFER_TYPE_EX_BITMAP;
        f_backBuffEx.buffer.surface.surfaceId       = CDI_INVALID_SURFACE;
        f_backBuffEx.buffer.bitmap.clut             = 0;
        f_backBuffEx.buffer.bitmap.clutPixelFormat  = 0;
        f_backBuffEx.buffer.bitmap.data             = (void *)f_mem_backBuffEx;
        f_backBuffEx.buffer.bitmap.dimension.width  = INPUT_OSD_MAX_WIDTH;
        f_backBuffEx.buffer.bitmap.dimension.height = INPUT_OSD_MAX_HEIGHT;
        f_backBuffEx.buffer.bitmap.numBytesPerLine  = INPUT_OSD_MAX_WIDTH * BYTES_PER_PIXEL_ARGB32;
        f_backBuffEx.buffer.bitmap.pixelFormat      = PIXEL_FORMAT_ARGB_8888_PACKED_PREMULT;

#ifdef FEATURE_ANIMAGIK
        if(isAnimationPlaneRequired())
            f_contigmem_animtionBuffEx = f_mem_backBuffEx + SINGLE_SCREENBUFFER_SIZE;
#endif
    }
    else
    {
        DBG((CVR_FTL, MOD_DAL, "OSDInit: ContigMalloc failed - NO DRIVER MEMORY\n"));
        status = ERR_DAVINCI_NOMEM;
    }
    return status;
}

#ifdef ENABLE_DV3_OPENGL_MODE
int32_t SetupContigMemPartitionsInOGLMode(uint8_t *contigmem, BOOLEAN initPixmap)
{
    int32_t status = ERR_DAVINCI_OK;
    EGLAD_STATUS eglStatus = EGLAD_STATUS_ERROR;

    if(contigmem != NULL)
    {
        if(initPixmap ==  TRUE)
        {
            status = daVinciPixmapMgr_Init();
            if (status == ERR_DAVINCI_OK)
            {
                DBG((CVR_MJR, MOD_DAL, "cdi_init.c : PixmapMgrInit is success \n"));
            }
            else
            {
                 EGLAdapter_Term();
                 DBG((CVR_ERR, MOD_DAL, "cdi_init.c : PixmapMgrInit failed \n"));
                return status;
            }
            EGLAdapter_DetachContext();
        }
    /* Initialise Graphics Cache Partition memory pointer,
       This pointer will be used to cache the resources(for e.g iframe) 	  */

#ifdef GRAPHICS_CMM_PARTITION_USED
        davinci_cmm_partition = contigmem + CONTIG_MEM_SIZE;
#endif
        f_davinciIframeCachePartition = contigmem + CONTIG_MEM_SIZE + getGraphicsCMMPartitionSize();
        f_davinciNetfrontContigmem = contigmem + CONTIG_MEM_SIZE  + getGraphicsCMMPartitionSize() +  init_getDavinciIFrameCachePartitionSize();
        f_davinciWatermarkContigmem = contigmem + CONTIG_MEM_SIZE  + getGraphicsCMMPartitionSize() +  init_getDavinciIFrameCachePartitionSize() + getNetFrontCMMPartitionSize();
        DBG((CVR_MJR, MOD_DAL, "init_getDavinciIFrameCachePartitionSize() -0X%x,davinciIframeCachePartition -0X%x \n", init_getDavinciIFrameCachePartitionSize(),f_davinciIframeCachePartition));

        if(initPixmap ==  TRUE)
        {
            DV3_EGL_SURFACE *bbPixmap = (DV3_EGL_SURFACE*) daVinciPixmapMgr_GetPixmap(PIXMAP_TYPE_BACKBUFFER);
            DV3_EGL_SURFACE *stillPlanePixmap = (DV3_EGL_SURFACE*) daVinciPixmapMgr_GetPixmap(PIXMAP_TYPE_STILLPLANE);
            if(!bbPixmap->mappedAddress)
            {
                DBG((CVR_ERR, MOD_DAL, "Invalid Pixmap Adrs for backbuffer or still plane \n"));
                return ERR_DAVINCI;
            }

            if (!stillPlanePixmap->mappedAddress)
            {
                DBG((CVR_ERR, MOD_DAL, "Invalid Pixmap Adrs for Stillplane \n"));
                return ERR_DAVINCI;
            }
            f_mem_stillplanebuff  = stillPlanePixmap->mappedAddress;
            f_mem_backBuffEx	  = bbPixmap->mappedAddress;

            DV3_EGL_SURFACE *onscreenPixmap = (DV3_EGL_SURFACE*) daVinciPixmapMgr_GetPixmap(PIXMAP_TYPE_ONSCREEN);
            if(!onscreenPixmap->mappedAddress)
            {
                DBG((CVR_ERR, MOD_DAL, "Invalid Pixmap Adrs for onscreen or still plane \n"));
                return ERR_DAVINCI;
            }

            /* TODO: Creation of on and offscreen needs to be avoided. Since with the introduction of planes these screen
                    * will get created by AppMgr.
                    */
            f_mem_onscreen = onscreenPixmap->mappedAddress;

            DV3_EGL_SURFACE *offscreenPixmap = (DV3_EGL_SURFACE*) daVinciPixmapMgr_GetPixmap(PIXMAP_TYPE_OFFSCREEN);
            if(!offscreenPixmap->mappedAddress)
            {
                DBG((CVR_ERR, MOD_DAL, "Invalid Pixmap Adrs for offscrn or still plane \n"));
                return ERR_DAVINCI;
            }

            f_mem_offscreen = offscreenPixmap->mappedAddress;

            DBG((CVR_MJR, MOD_DAL, "OSDInit: contigmem_onscreen 0X%x f_mem_offscreen 0X%x contigmem_stillplanebuff 0X%x contigmem_backBuffEx 0X%x\n",f_mem_onscreen,f_mem_offscreen,f_mem_stillplanebuff,f_mem_backBuffEx));

            f_backBuffEx.type = BLITTER_BUFFER_TYPE_EX_BITMAP;
            f_backBuffEx.buffer.surface.surfaceId           = CDI_INVALID_SURFACE;
            f_backBuffEx.buffer.bitmap.clut                 = 0;
            f_backBuffEx.buffer.bitmap.clutPixelFormat      = 0;
            f_backBuffEx.buffer.bitmap.data                 = (void *)f_mem_backBuffEx;
            f_backBuffEx.buffer.bitmap.numBytesPerLine      = bbPixmap->pitchOrStride;
            f_backBuffEx.buffer.bitmap.dimension.width      = bbPixmap->correctedWidth;
            f_backBuffEx.buffer.bitmap.dimension.height     = bbPixmap->correctedHeight;
            f_backBuffEx.buffer.bitmap.pixelFormat          = PIXEL_FORMAT_ARGB_8888_PACKED_PREMULT;

#if 0
            if(isAnimationPlaneRequired())
                f_contigmem_animtionBuffEx = f_mem_backBuffEx + SINGLE_SCREENBUFFER_SIZE;
#endif
        }
    }
    else
    {
        DBG((CVR_FTL, MOD_DAL, "OSDInit: ContigMalloc failed - NO DRIVER MEMORY\n"));
        status = ERR_DAVINCI_NOMEM;
    }
    return status;
}
#endif // ENABLE_DV3_OPENGL_MODE



static int32_t IFRAMEInit(void)
{
    int32_t status = ERR_DAVINCI_OK;

    status = iframedecoder_open();
    status |= iframedecoder_configure(STREAM_FORMAT_MPEG_ES);
    status |= iframesurface_attach(osdresolution_getInputScreenWidth(), osdresolution_getInputScreenHeight());

    DBG((CVR_MJR, MOD_DAL, "IFRAMEInit: IFRAMEInit() finished  with *** %s***\n",(status == ERR_DAVINCI_OK? "NO ERRORS" : "ERRORS")));

	return status;
}


static int32_t OSDInit(void)
{
    int32_t status = ERR_DAVINCI_OK;
    DavinciRect inputSDViewportWindow = {0};
    DavinciRect outputSDViewportWindow = {0}; /* HD Devices might not be ready by this time, so do not intialize HD */
    DavinciRect inputHDViewportWindow = {0, 0, SURFACE_GFX_PRIMARY_HD_WIDTH, SURFACE_GFX_PRIMARY_HD_HEIGHT};
    DavinciRect outputHDViewportWindow = {0, 0, VIEWPORT_GFX_PRIMARY_HD_WIDTH, VIEWPORT_GFX_PRIMARY_HD_HEIGHT};
    uint32_t SDOSDPrimary0SurfaceIndex = 0;


    inputSDViewportWindow.width = (int16_t)SD_PAL_SCREEN_WIDTH;
    inputSDViewportWindow.height = (int16_t)GenUtil_getSDHeight();

    /* For SD View port , input and output window are same */
    outputSDViewportWindow.width = inputSDViewportWindow.width;
    outputSDViewportWindow.height = inputSDViewportWindow.height;

    /* The input window of the HD Viewport should be the default start up output resolution */
    inputHDViewportWindow.width = (int16_t)osdresolution_getOutputScreenWidth();
    inputHDViewportWindow.height = (int16_t)osdresolution_getOutputScreenHeight();
    outputHDViewportWindow.width = (int16_t)osdresolution_getActualOutputScreenWidth();
    outputHDViewportWindow.height = (int16_t)osdresolution_getActualOutputScreenHeight();

    if (cdiblender_isSDBlenderAvailable())
    {
        SDOSDPrimary0SurfaceIndex = surface_getSDOSDPrimary0SurfaceIndex();
        status = open_and_configure_surface(SDOSDPrimary0SurfaceIndex, &f_primarySDSurfaceID);
        if(status != ERR_DAVINCI_OK)
        {
             DBG((CVR_FTL, MOD_DAL, "SD Could not be configured. status = %d",status));
        }
    }

    if (cdiblender_isHDBlenderAvailable())
    {
        status = open_and_configure_surface(OSD_SURFACE_PRIMARY_HD_0, &f_primaryHD0SurfaceID);  /* Return status of open and configure functions handled together below */

        if(status != ERR_DAVINCI_OK)
        {
             DBG((CVR_FTL, MOD_DAL, "OSD_SURFACE_PRIMARY_HD_0 Could not be configured. status = %d",status));
        }

#ifdef GRAPHICS_SYNC_REFRESH_FLIP_MODEL
        status = open_and_configure_surface(OSD_SURFACE_PRIMARY_HD_1, &f_primaryHD1SurfaceID );  /* Create a second HD primary surface, which will be used by viewportflip*/

        if(status != ERR_DAVINCI_OK)
        {
             DBG((CVR_ERR, MOD_DAL, "OSD_SURFACE_PRIMARY_HD_1 (for GRAPHICS_SYNC_REFRESH_FLIP_MODEL) Could not be configured. status = %d",status));
        }
#endif

    }

#ifndef GRAPHICS_ENABLE_HDOSD_AUTOFIT_TO_SD
    if(isInputResolutionSD() && cdiblender_isSDBlenderAvailable())
#else
    if(cdiblender_isSDBlenderAvailable())
#endif
    {
        DBG((CVR_MJR, MOD_DAL, "Configuring OSD_VIEWPORT_SD:%d",OSD_VIEWPORT_SD));
        status = CdiAttachViewportAndSurface(OSD_VIEWPORT_SD, f_primarySDSurfaceID, inputSDViewportWindow, outputSDViewportWindow );
#ifdef GRAPHICS_ENABLE_VIEWPORT_ANTI_FLICKER_FILTER
        if (status == ERR_DAVINCI_OK)
        {
            CdiViewportEnableAntiflicker(OSD_VIEWPORT_SD, TRUE);
        }
#endif
    }

    if(cdiblender_isHDBlenderAvailable())
    {
        DBG((CVR_MJR, MOD_DAL, "Configuring OSD_VIEWPORT_HD:%d",OSD_VIEWPORT_HD));
        status = CdiAttachViewportAndSurface(OSD_VIEWPORT_HD, f_primaryHD0SurfaceID, inputHDViewportWindow, outputHDViewportWindow );
    }


#ifdef ENABLE_DV3_EGL_ADAPTER
#ifdef GRAPHICS_OTT_APPS_DEVICE_SHARING_ENABLED
    if(CDIGetskipxEGLStreamDeviceTerminateStatus() == FALSE)
#endif
    {
       if(EGLAD_STATUS_OK != EGLAdapter_Init(init_getPrimaryHD0SurfaceID(), init_getPrimarySDSurfaceID(), 0))
       {
           DBG((CVR_ERR, MOD_DAL, "cdi_init.c : EGLAdapter_Init failed \n"));
           status = ERR_DAVINCI_FAILED;
       }
    }
#endif /* ENABLE_DV3_EGL_ADAPTER */

    /* GRAPHICS_IFRAME_CACHE_USED is enabled than iframe decoder open
     * whenever I frame decoding initiated,no need open iframe in bootup itself
     * This will free-up some of driver memory and gives better bootup optimization
     */
#if !defined (GRAPHICS_IFRAME_CACHE_USED)
	status |= IFRAMEInit();
#endif /* !defined (GRAPHICS_IFRAME_CACHE_USED) */

    DBG((CVR_MJR, MOD_DAL, "OSDInit: OSDInit() finished  with *** %s***\n",(status == ERR_DAVINCI_OK? "NO ERRORS" : "ERRORS")));
    return status;
}


static int32_t setDavinciPixelFormat(uint32_t  srcPixelFormat)
{
    /* Select the internal cdi clut pixel format */
#ifdef GRAPHICS_ENABLE_PREMULT
    if (srcPixelFormat & PIXEL_FORMAT_ARGB_8888_PACKED_PREMULT)
    {
        f_davinciOSDPixelFormat = DAVINCI_PIXEL_FORMAT_ARGB32_PACKED_PREMULT;
    }
    else
#endif /* GRAPHICS_ENABLE_PREMULT */
    if(srcPixelFormat & PIXEL_FORMAT_ARGB_8888_PACKED)
    {
        f_davinciOSDPixelFormat = DAVINCI_PIXEL_FORMAT_ARGB32_PACKED;
    }
    else if(srcPixelFormat & PIXEL_FORMAT_ARGB_4444_PACKED)
    {
        f_davinciOSDPixelFormat = DAVINCI_PIXEL_FORMAT_ARGB4444_PACKED;
    }
    else if(srcPixelFormat & PIXEL_FORMAT_CLUT_8)
    {
        f_davinciOSDPixelFormat = DAVINCI_PIXEL_FORMAT_CLUT8;
    }
    else
    {
        DBG((CVR_ERR, MOD_DAL, "setDavinciPixelFormat(): Blitter does not support ARGB_8888 / ARGB_8888_PREMULT / 4444/ CLUT8\n"));
    }

    return BLITTER_ERR_OK;

}

uint32_t cdi_getDALOSDPixelFormat(void)
{
    return getDALPixelFormat(f_davinciOSDPixelFormat);
}

int8_t GenUtil_GetSystemPixelFormat(void)
{
  return f_davinciOSDPixelFormat;
}

PROFILING_GET_CMM_GRAPHICS_INTERNAL_MEMORY_DETAILS;

#if defined (GRAPHICS_CONFIG_POWER_MANAGEMENT_SUPPORT) || defined (GRAPHICS_OTT_APPS_DEVICE_SHARING_ENABLED)
/* The below function closes all the cdi devices used by graphics.
 Caution::In future if any new cdi device is added, it has to be added here to be closed
 */
 #ifdef GRAPHICS_OTT_APPS_DEVICE_SHARING_ENABLED
int32_t CDIGetskipxEGLStreamDeviceTerminateStatus(void)
{

    DBG((CVR_API, MOD_DAL, "CDIGetskipxEGLStreamDeviceTerminateStatus = %d\n", f_skipxEGLStreamDeviceTerminate));
    return f_skipxEGLStreamDeviceTerminate;
}
void CDISetskipxEGLStreamDeviceTerminateStatus(int32_t skipTerminateStatus)
{
    f_skipxEGLStreamDeviceTerminate = skipTerminateStatus;
    DBG((CVR_API, MOD_DAL, "CDISetskipxEGLStreamDeviceTerminateStatus = %d\n", f_skipxEGLStreamDeviceTerminate));
}
#endif /*GRAPHICS_OTT_APPS_DEVICE_SHARING_ENABLED*/
void CDIGraphicsDevices_DeInit(void)
{
    /* EGLAdapterInit is done in OSD_Init. */
#ifdef ENABLE_DV3_EGL_ADAPTER
#ifdef GRAPHICS_OTT_APPS_DEVICE_SHARING_ENABLED
    if(CDIGetskipxEGLStreamDeviceTerminateStatus() == FALSE)
#endif/* GRAPHICS_OTT_APPS_DEVICE_SHARING_ENABLED */
    {
        EGLAdapter_Term();
    }
#endif /* ENABLE_DV3_EGL_ADAPTER */

    iframedecoder_close();/* Close the contig memory device*/
    iframesurface_close();/* Close the contig memory device*/

    OSDViewport_closeAllGfxViewports();/* Close all the cdi viewports opened by the Graphics component*/
    cdisurface_closeAllGfxSurfaces();/* Close all the cdi surfaces opend and configured by Graphics component*/
    Blitter_DeInit();/* Close the Blitter device*/

}
#endif //#if defined (GRAPHICS_CONFIG_POWER_MANAGEMENT_SUPPORT) || defined (GRAPHICS_OTT_APPS_DEVICE_SHARING_ENABLED)

static void createPlaneApplicationGroups(void)
{
    DavinciPlane_createApplicationPlaneGroup((void *)DAVINCI_APP_ID_ONSCREEN, DAVINCI_APP_ZORDER_ONSCREEN);
    DavinciPlane_createApplicationPlaneGroup((void *)DAVINCI_APP_ID_EPG, DAVINCI_APP_ZORDER_EPG);
    DavinciPlane_createApplicationPlaneGroup((void *)DAVINCI_APP_ID_OVERLAY, DAVINCI_APP_ZORDER_OVERLAY);
    DavinciPlane_createApplicationPlaneGroup((void *)DAVINCI_APP_ID_OVERT_FP, DAVINCI_APP_ZORDER_OVERT_FP);
    DavinciPlane_createApplicationPlaneGroup((void *)DAVINCI_APP_ID_UNFREEZABLE, DAVINCI_APP_ZORDER_UNFREEZABLE);
    DavinciPlane_createApplicationPlaneGroup((void *)DAVINCI_APP_ID_SUBTITLE, DAVINCI_APP_ZORDER_COVERT_SUBTITLE);
#ifdef GRAPHICS_MULTIPROCESS_FRAMEWORK
    DavinciPlane_createApplicationPlaneGroup((void *)DAVINCI_APP_ID_IPC_CLIENT, DAVINCI_APP_ZORDER_IPC_CLIENT);
#endif
    /* Created separate watermark clients to display watermark behind or front of EPG */
    DavinciPlane_createApplicationPlaneGroup((void *)DAVINCI_APP_ID_WATERMARK_CLIENT_1, DAVINCI_APP_ZORDER_WATERMARK_CLIENT_1);
    DavinciPlane_createApplicationPlaneGroup((void *)DAVINCI_APP_ID_WATERMARK_CLIENT_2, DAVINCI_APP_ZORDER_WATERMARK_CLIENT_2);
    DavinciPlane_createApplicationPlaneGroup((void *)DAVINCI_APP_ID_COVERT_FP, DAVINCI_APP_ZORDER_COVERT_FP);
}

#if defined (GRAPHICS_CONFIG_POWER_MANAGEMENT_SUPPORT) || defined (GRAPHICS_OTT_APPS_DEVICE_SHARING_ENABLED)
/* when the box comes out of passive standby suspend mode to normal standby/active mode,
 * or switched from thirdparty app to epgapp again,
 * all graphics devices are being opened based on boot up caps.
 */
int32_t CDIGraphicsInitOnPowerSaveModeOff(void)
{
    int32_t rc = ERR_DAVINCI_OK;
    int32_t  dummyWidth = 0;
    int32_t  dummyHeight = 0;

    rc = graphicsDevicesInit();
    if(rc != ERR_DAVINCI_OK)
    {
        DBG((CVR_FTL, MOD_DAL, "graphicsDevicesInit failed rc=%x\n", rc));
        return rc;
    }
    /* Open all the GFX surfaces - Surface - Iframe, Surface - HD and Surface - SD */
    rc = openGfxAndIFrameSurface();
    if(rc != ERR_DAVINCI_OK)
    {
        DBG((CVR_FTL, MOD_DAL, "Opening of GFX or/and IFrame Surface Failed. status = %d",
                rc));
    }

    /* Open all the GFX viewports - Viewport - HD and Viewport - SD*/
    rc = openGfxViewports();
    if(rc != ERR_DAVINCI_OK)
    {
        DBG((CVR_FTL, MOD_DAL, "Opening of GFX Viewport Failed. status = %d", rc));
    }


    rc = OSDInit();
    if(rc != ERR_DAVINCI_OK)
    {
        DBG((CVR_FTL, MOD_DAL, "OSDInit rc=%x\n", rc));
    }


    rc = cdi_start(&dummyWidth, &dummyHeight, 1);

    /* Updating the Dirty Rectangle after StandBy Mode */
    surface_setOnscreenDirtyStatus(TRUE);

    return rc;
}
#endif  /* #if defined (GRAPHICS_CONFIG_POWER_MANAGEMENT_SUPPORT) || defined (GRAPHICS_OTT_APPS_DEVICE_SHARING_ENABLED) */

#ifdef ENABLE_CONTIGMEM_ANALYSIS
static void graphicsContigMemBreakup (int totalContigMemorySize)
{
    MEM_ANALYSIS_LOG(("\n\n\n%s %d by T:%d> INPUT_OSD_MAX_WIDTH = %d pixels\n",__FUNCTION__,__LINE__,OSGetTaskID(),INPUT_OSD_MAX_WIDTH));
    MEM_ANALYSIS_LOG(("\n%s %d by T:%d> INPUT_OSD_MAX_HEIGHT = %d pixels\n",__FUNCTION__,__LINE__,OSGetTaskID(),INPUT_OSD_MAX_HEIGHT));
#ifdef USE_CLUT8
    MEM_ANALYSIS_LOG(("\n%s %d by T:%d> BYTES_PER_PIXEL_CLUT8 = %d bytes\n",__FUNCTION__,__LINE__,OSGetTaskID(),BYTES_PER_PIXEL_CLUT8));
#else
    MEM_ANALYSIS_LOG(("\n%s %d by T:%d> BYTES_PER_PIXEL_ARGB32 = %d bytes\n",__FUNCTION__,__LINE__,OSGetTaskID(),BYTES_PER_PIXEL_ARGB32));
#endif
    MEM_ANALYSIS_LOG(("\n%s %d by T:%d> CONTIG_MEMORY_PADDING_PER_SURFACE = %d bytes\n",__FUNCTION__,__LINE__,OSGetTaskID(),CONTIG_MEMORY_PADDING_PER_SURFACE));
    MEM_ANALYSIS_LOG(("\n%s %d by T:%d> SINGLE_SCREENBUFFER_SIZE = %d bytes\n",__FUNCTION__,__LINE__,OSGetTaskID(),SINGLE_SCREENBUFFER_SIZE));
    MEM_ANALYSIS_LOG(("\n%s %d by T:%d> NUMBER_OF_BACKBUFFER_SURFACES = %d\n",__FUNCTION__,__LINE__,OSGetTaskID(),NUMBER_OF_BACKBUFFER_SURFACES));
    MEM_ANALYSIS_LOG(("\n%s %d by T:%d> NUMBER_OF_IFRAME_SURFACES = %d\n",__FUNCTION__,__LINE__,OSGetTaskID(),NUMBER_OF_IFRAME_SURFACES));
    MEM_ANALYSIS_LOG(("\n%s %d by T:%d> NUMBER_OF_ANIMATION_PLANES = %d\n",__FUNCTION__,__LINE__,OSGetTaskID(),NUMBER_OF_ANIMATION_PLANES));
    MEM_ANALYSIS_LOG(("\n%s %d by T:%d> NUMBER_OF_CONTIG_MEMORY_SURFACES = %d\n",__FUNCTION__,__LINE__,OSGetTaskID(),NUMBER_OF_CONTIG_MEMORY_SURFACES));
    MEM_ANALYSIS_LOG(("\n%s %d by T:%d> CONTIG_MEM_SIZE = %d bytes\n",__FUNCTION__,__LINE__,OSGetTaskID(),CONTIG_MEM_SIZE));
    MEM_ANALYSIS_LOG(("\n%s %d by T:%d> ONSCREEN_OFFSCREEN_PLANE_SIZE = %d bytes\n",__FUNCTION__,__LINE__,OSGetTaskID(),ONSCREEN_OFFSCREEN_PLANE_SIZE));
#ifdef GRAPHICS_IFRAME_CACHE_SIZE
    MEM_ANALYSIS_LOG(("\n%s %d by T:%d> GRAPHICS_IFRAME_CACHE_SIZE = %d bytes\n",__FUNCTION__,__LINE__,OSGetTaskID(),GRAPHICS_IFRAME_CACHE_SIZE));
#endif
#ifdef GRAPHICS_CANVAS_CACHE_RESERVED_SIZE
    MEM_ANALYSIS_LOG(("\n%s %d by T:%d> GRAPHICS_CANVAS_CACHE_RESERVED_SIZE = %d bytes\n",__FUNCTION__,__LINE__,OSGetTaskID(),GRAPHICS_CANVAS_CACHE_RESERVED_SIZE));
#endif
#ifdef GRAPHICS_CMM_MEMORY_SIZE
    MEM_ANALYSIS_LOG(("\n%s %d by T:%d> GRAPHICS_CMM_MEMORY_SIZE = %d bytes\n",__FUNCTION__,__LINE__,OSGetTaskID(),GRAPHICS_CMM_MEMORY_SIZE));
#endif
#ifdef GRAPHICS_NETFRONT_MEMORY_SIZE
    MEM_ANALYSIS_LOG(("\n%s %d by T:%d> GRAPHICS_NETFRONT_MEMORY_SIZE = %d bytes\n",__FUNCTION__,__LINE__,OSGetTaskID(),GRAPHICS_NETFRONT_MEMORY_SIZE));
#endif
#ifdef GRAPHICS_WEBKIT_PIXMAP_CONTIG_MEM_SIZE
    MEM_ANALYSIS_LOG(("\n%s %d by T:%d> GRAPHICS_WEBKIT_PIXMAP_CONTIG_MEM_SIZE = %d bytes\n",__FUNCTION__,__LINE__,OSGetTaskID(),GRAPHICS_WEBKIT_PIXMAP_CONTIG_MEM_SIZE));
#endif
#ifdef ifdef GRAPHICS_NETFLIX_PIXMAP_CONTIG_MEM_SIZE
    MEM_ANALYSIS_LOG(("\n%s %d by T:%d> GRAPHICS_NETFLIX_PIXMAP_CONTIG_MEM_SIZE = %d bytes\n",__FUNCTION__,__LINE__,OSGetTaskID(),GRAPHICS_NETFLIX_PIXMAP_CONTIG_MEM_SIZE));
#endif
#ifdef GRAPHICS_WATERMARK_MEMORY_SIZE
    MEM_ANALYSIS_LOG(("\n%s %d by T:%d> GRAPHICS_WATERMARK_MEMORY_SIZE = %d bytes\n",__FUNCTION__,__LINE__,OSGetTaskID(),GRAPHICS_WATERMARK_MEMORY_SIZE));
#endif
    MEM_ANALYSIS_LOG(("\n%s %d by T:%d> Total Requested Contiguous Memory = %d bytes\n",__FUNCTION__,__LINE__,OSGetTaskID(),totalContigMemorySize));
}


static void graphicsContigMemLayout (void)
{
#ifndef ENABLE_DV3_OPENGL_MODE
#ifndef GRAPHICS_CDI_DISABLE_INTERMEDIATE_IFRAME_BUFFER
    MEM_ANALYSIS_LOG(("\n\n\n%s %d by T:%d> f_mem_stillplanebuff = 0x%X\n",__FUNCTION__,__LINE__,OSGetTaskID(),f_mem_stillplanebuff));
#endif
    MEM_ANALYSIS_LOG(("\n\n\n%s %d by T:%d> f_mem_backBuffEx = 0x%X\n",__FUNCTION__,__LINE__,OSGetTaskID(),f_mem_backBuffEx));
#ifdef FEATURE_ANIMAGIK
if(isAnimationPlaneRequired())
    MEM_ANALYSIS_LOG(("\n\n\n%s %d by T:%d> f_contigmem_animtionBuffEx = 0x%X\n",__FUNCTION__,__LINE__,OSGetTaskID(),f_contigmem_animtionBuffEx));
#endif
#ifdef GRAPHICS_CMM_PARTITION_USED
    MEM_ANALYSIS_LOG(("\n\n\n%s %d by T:%d> davinci_cmm_partition = 0x%X\n",__FUNCTION__,__LINE__,OSGetTaskID(),davinci_cmm_partition));
#endif
    MEM_ANALYSIS_LOG(("\n\n\n%s %d by T:%d> f_davinciIframeCachePartition = 0x%X\n",__FUNCTION__,__LINE__,OSGetTaskID(),f_davinciIframeCachePartition));
    MEM_ANALYSIS_LOG(("\n\n\n%s %d by T:%d> f_davinciNetfrontContigmem = 0x%X\n",__FUNCTION__,__LINE__,OSGetTaskID(),f_davinciNetfrontContigmem));
    MEM_ANALYSIS_LOG(("\n\n\n%s %d by T:%d> f_davinciWatermarkContigmem = 0x%X\n",__FUNCTION__,__LINE__,OSGetTaskID(),f_davinciWatermarkContigmem));
#else
    MEM_ANALYSIS_LOG(("\n\n\n%s %d by T:%d> f_mem_stillplanebuff = 0x%X\n",__FUNCTION__,__LINE__,OSGetTaskID(),f_mem_stillplanebuff));
    MEM_ANALYSIS_LOG(("\n\n\n%s %d by T:%d> f_mem_backBuffEx = 0x%X\n",__FUNCTION__,__LINE__,OSGetTaskID(),f_mem_backBuffEx));
    MEM_ANALYSIS_LOG(("\n\n\n%s %d by T:%d> f_mem_onscreen = 0x%X\n",__FUNCTION__,__LINE__,OSGetTaskID(),f_mem_onscreen));
    MEM_ANALYSIS_LOG(("\n\n\n%s %d by T:%d> f_mem_offscreen = 0x%X\n",__FUNCTION__,__LINE__,OSGetTaskID(),f_mem_offscreen));
#ifdef GRAPHICS_CMM_PARTITION_USED
    MEM_ANALYSIS_LOG(("\n\n\n%s %d by T:%d> davinci_cmm_partition = 0x%X\n",__FUNCTION__,__LINE__,OSGetTaskID(),davinci_cmm_partition));
#endif
    MEM_ANALYSIS_LOG(("\n\n\n%s %d by T:%d> f_davinciIframeCachePartition = 0x%X\n",__FUNCTION__,__LINE__,OSGetTaskID(),f_davinciIframeCachePartition));
    MEM_ANALYSIS_LOG(("\n\n\n%s %d by T:%d> f_davinciNetfrontContigmem = 0x%X\n",__FUNCTION__,__LINE__,OSGetTaskID(),f_davinciNetfrontContigmem));
    MEM_ANALYSIS_LOG(("\n\n\n%s %d by T:%d> f_davinciWatermarkContigmem = 0x%X\n",__FUNCTION__,__LINE__,OSGetTaskID(),f_davinciWatermarkContigmem));
#endif
}
#endif

/* This is to avoid accessing Viewpot from multiple thread/tasks*/
static int32_t createViewportLock(void)
{
    OS_EVENT *cdiViewport_lock = OSSemCreate(1);
    int32_t rc = ERR_DAVINCI_FAILED;

    if(cdiViewport_lock != NULL)
    {
        f_ViewportLock.ownedTaskID = DAVINCI_INVALID_TASK_ID;
        f_ViewportLock.lockCount = 0;
        f_ViewportLock.sem = cdiViewport_lock;
        /* END - create cdiViewport semaphore */
        rc = ERR_DAVINCI_OK;
    }
    else
    {
        DBG((CVR_ERR, MOD_DAL, "CDIGraphicsInit() Unable to create semaphore cdiviewport_lock\n"));
    }
    return rc;
}

