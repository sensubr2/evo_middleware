/* ****************************************************************************

      Q U I C K S I L V E R   ( c ) 2 0 0 4   N D S   L t d

  Project:          daVinci CDI
  Component:        daVinci Graphics Library for CDI Builds
  CVS Module        middleware/davinciCDI

  $Id: daVinciAPI_SingleProcess.c,v 1.21 2005/10/12 07:41:23 dykes Exp $

*************************************************************************** */
#define DAVINCI_DEBUG_TRACE_ERRORS
/* #define DAVINCI_DEBUG_TRACE_CALLS */
/* #define DAVINCI_DEBUG_PROFILE_CALLS */

#include <stdlib.h>
#include <stddef.h>
#include <string.h>
#include "type.h"
#include "ucos.h"
#include "apitype.h"
#include "xtvtypes.h"
#include "device.h"
#include "apisvm.h"
#include "apihdtv.h"
#include "davinciapi.h"
#include "davinciconfig.h"
#include "davinciglob.h"
#include "davinci2d.h"
#include "softwarerender.h"
#include "davinciwm.h"
#include "davincifm.h"
#include "davinciheap.h"
#include "api_cmm.h"
#include "davincidebug.h"
#include "cdi.h"
#include "plane.h"
#include "dal_plane.h"
#ifdef GRAPHICS_IFRAME_CACHE_USED
#include "davinciheapcache.h"
#endif
#ifdef FEATURE_ANIMAGIK
#include "axtype.h"
#include "davincianimagik.h"
#endif /* FEATURE_ANIMAGIK */
#include "asyncimagedecode.h"

#include "davinci_profiling.h"
#include "davinci_canvascache.h"

#ifdef DV3_IMAGE_LOGGER
#include "imagelogger.h"
#endif

#ifdef GRAPHICS_CMM_PARTITION_USED
#if !defined (GRAPHICS_ADVANCED_BLITTER_SUPPORT) && !defined(CDI_IMPLEMENTATION)
static uint8_t davinci_cmm_partition[(GRAPHICS_CMM_MEMORY_SIZE + GRAPHICS_CANVAS_CACHE_RESERVED_SIZE)];
#else
extern uint8_t *davinci_cmm_partition;
#endif
#endif


 /* Local Prototypes
 ******************************************************************************/

typedef struct {
    char    *res_str;
    int      format;
} COLDEPTH;

static void osd_update( void *mem, int size );

/* HD Support */
/* Default Graphics resolution will be either PAL or NTSC */
static int16_t   f_enVideoResolution =

#ifdef NTSC_LINE_STANDARD_SUPPORTED    /* TODO: Need to make this dynamic in STB ??? */
    GRAPHICS_RESOLUTION_SD_NTSC;
#else
    GRAPHICS_RESOLUTION_SD_PAL;
#endif


static const char *daVinci_errors[] = {
    "OK",
    "NOMEM",
    "BADPARAM",
    "BADDRIVER",
    "SCREENSIZE",
    "NOFONT",
    "IMAGE_DECODE",
    "BLIT_ROTATION_NOT_SUPPORTED",
    "BLIT_SOURCE_SIZE_ERROR",
    "BLIT_SCALING_NOT_SUPPORTED",
    "UNIMPLEMENTED",
    "READPOINTER_ALLREADY_SET",
    "NOT_EXCLUSIVE",
    "NO_ACTION",
    "BLOCKED_BY_EXCLUSIVE_APP",
    "BAD_LAYER_CELL_SIZE",
    "BAD_LAYER_SEQUENCE",
    "BAD_WINDOW_HANDLE",
    "GLYPH_TOO_BIG",
    "NOT_SUPPORTED",
    "BUSY",
    "NOACCESS",
    "TOO_MANY_WINDOWS",
    "IS_PAINTING",
    "ILLEGAL_POSITION",
    "ILLEGAL_SIZE",
    "ILLEGAL_RESIZE",
    "WINDOW_AS_SOURCE_ILLEGAL",
    "TOO_MANY_CLIENTS",
};

const char *daVinci3_errorstr(int32_t err)
{
    if(err == ERR_DAVINCI_OK)
        return "OK";
    else if(err == ERR_DAVINCI_FAILED)
        return "FAILED";
    else if(err > ERR_DAVINCI && err <= ERR_DAVINCI_TOO_MANY_CLIENTS)
        return daVinci_errors[err - ERR_DAVINCI];
    return "UNKNOWN";
}

/* ***************************************************************************
*************************************************************************** */

/* ***************************************************************************

  Font Manager Memory Interface

*************************************************************************** */

static
void *fm_alloc( int32_t size )
{
    return daVinciHEAP_allocate( size, DAVINCI_HEAP_USER_FONT_MANAGER );
}

static
void *fm_realloc( void *base, int32_t size )
{
    return daVinciHEAP_reallocate( base, size );
}

static
void fm_free( void *p )
{
    daVinciHEAP_free( p );
}

static
FM_MEM_TAG fm_get( int32_t size )
{
    return (FM_MEM_TAG)daVinciHEAP_allocateMoveableBlock( size, DAVINCI_HEAP_USER_FONT_MANAGER );
}

static
void fm_release( FM_MEM_TAG tag )
{
    daVinciHEAP_releaseMoveableBlock( (DAVINCI_MEM_HANDLE)tag );
}

static
void *fm_lock( FM_MEM_TAG tag )
{
    return daVinciHEAP_lock( (DAVINCI_MEM_HANDLE)tag );
}

static
void fm_unlock( FM_MEM_TAG tag )
{
    daVinciHEAP_unlock( (DAVINCI_MEM_HANDLE)tag );
}

static
FontManagerMemoryInterface  fmint   =   {   fm_alloc, fm_realloc, fm_free,
                                            fm_get, fm_release, fm_lock,
                                            fm_unlock };

/* ***************************************************************************

  System Level  : TODO

  When we go multiprocess, most of the code below belongs
  in the engine, not the wrapper.

*************************************************************************** */

uint8_t  *daVinciHeap     = NULL;
uint32_t  daVinciHeapSize = 0;

uint8_t fontFusionAntiAliasEffort = 5;   /* GREY_SCALE_BITMAP_HIGH_QUALITY */

static int32_t   numClients      = 0;

DaVinciPersonality davinci_personality =    {
        0,      /* no flags */
        0, 0,   /* use denc0 blender0 */
        NULL,   /* cb denc_info */
        NULL,   /* get enable stat cb */
        NULL,   /* set enable stat cb */
        NULL,   /* iframe decode cb */
        NULL,
        NULL,
        {
            { /* still plane */ 1,  NULL, NULL, NULL, NULL, NULL, NULL, NULL },
            { /* video plane */ -1, NULL, NULL, NULL, NULL, NULL, NULL, NULL }, /* TODO: temporarily disable access to videoplane */
            { /* osd plane   */ 1,  osd_update, NULL, NULL, NULL, NULL, NULL, NULL },
            { /* osd2 plane  */ 1,  NULL, NULL, NULL, NULL, NULL, NULL, NULL }
        }
};

int32_t daVinci3_DescribePersonality( DaVinciPersonality *p )
{
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    DBG((CVR_API, MOD_DV3, "daVinci3_DescribePersonality"));
    if ( numClients )
    {
        PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
        PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_DescribePersonality,diff_time);
        return ERR_DAVINCI_FAILED;
    }
    if ( p != NULL )
    {
        /* TODO: Validate personality */
        memcpy( &davinci_personality, p, sizeof(DaVinciPersonality) );
    }
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_DescribePersonality,diff_time);
    return 0;
}

/* reads config file, allocates memory, sets order that resolutions
   are searched for */
/* Returns ERR_DAVINCI_OK if OK, otherwise error code */
int32_t daVinci3_DynamicMemConfig (BOOLEAN initScratchMemory)
{
    #ifdef GRAPHICS_IFRAME_CACHE_USED
    uint32_t iframeCachePartitionSize = 0;
    uint8_t *iframeCachePartition = NULL;
    #endif
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    DBG((CVR_API, MOD_DV3, "daVinci3_DynamicMemConfig"));

    #ifdef GRAPHICS_IFRAME_CACHE_USED
    iframeCachePartitionSize = init_getDavinciIFrameCachePartitionSize();
    iframeCachePartition = init_getDavinciIframeCachePartition();
    #endif
    if(initScratchMemory == TRUE)
    {
        /* if already initialised, return OK */
        if (daVinciHeapSize != 0)
        {
            PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
            PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_DynamicMemConfig,diff_time);
            return ERR_DAVINCI_OK;
        }
        daVinciHeapSize = DAVINCI_HEAP_MAX;
#ifdef ENABLE_TRUE_COLOR_GLYPH
        /* If ENABLE_TRUE_COLOR_GLYPH is enabled, Glyph weight will be 32 and it requires more memory. (3 * 12000)/100 = 360K */
        daVinciHEAP_start( (void *)daVinciHeap, daVinciHeapSize, ( DAVINCI_HEAP_SCRATCH_RATIO_FOR_TRUE_COLOR_GLYPH * daVinciHeapSize ) / 100 );
#else
        daVinciHEAP_start( (void *)daVinciHeap, daVinciHeapSize, ( DAVINCI_HEAP_SCRATCH_RATIO * daVinciHeapSize ) / 100 );
#endif
    }

#ifdef GRAPHICS_CMM_PARTITION_USED
    if(davinci_cmm_partition != NULL && getGraphicsCMMPartitionSize() > 0)
    {
        daVinciHEAP_RequestPartition((int)getGraphicsCMMPartitionSize(), (void*)davinci_cmm_partition);
        DavinciCanvasCache_initPartition();
#if !defined(DAVINCI_DYNAMIC_OSD_PLANES) && defined(CDI_IMPLEMENTATION)     /* ToDo : Remove this once plane manager becomes stable */
        DAL_createStaticOSDSurfaces(INPUT_OSD_MAX_WIDTH, INPUT_OSD_MAX_HEIGHT);
#endif
    }
    else
    {
        DBG((CVR_FTL, MOD_DV3, "Graphics CMM Partition could not be configured"));
    }
#endif

#ifdef GRAPHICS_IFRAME_CACHE_USED
    if ((iframeCachePartition != NULL) && (iframeCachePartitionSize != 0))
    {
        daVinciHeapCache_Init(iframeCachePartitionSize, iframeCachePartition);
    }
#endif

    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_DynamicMemConfig,diff_time);
    return ERR_DAVINCI_OK;
}

int32_t daVinci3_ReleaseDynamicCMMPartition( WINDOW_MANAGER_CLIENT_ID clientID)
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);

    DBG((CVR_API, MOD_DV3, "daVinci3_ReleaseDynamicCMMPartition"));
    status = daVinciGLOB_Lock( clientID );
    if ( status == ERR_DAVINCI_OK )
    {
        daVinciHEAP_ReleasePartition();
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_ReleaseDynamicCMMPartition - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_DynamicMemConfig, diff_time);
    return status;
}

#ifdef GRAPHICS_IFRAME_CACHE_USED
int32_t daVinci3_ReleaseIframeCachePartition( WINDOW_MANAGER_CLIENT_ID clientID)
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);

    DBG((CVR_API, MOD_DV3, "daVinci3_ReleaseIframeCachePartition"));
    status = daVinciGLOB_Lock( clientID );
    if ( status == ERR_DAVINCI_OK )
    {
        daVinciHeapCache_Shutdown();
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_ReleaseIframeCachePartition - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_DynamicMemConfig, diff_time);
    return status;
}
#endif

int32_t daVinci3_ConnectApplication( WINDOW_MANAGER_CLIENT_ID *pID )
{
    int32_t rc  =   ERR_DAVINCI_BADPARAM;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    DBG((CVR_API, MOD_DV3, "daVinci3_ConnectApplication"));
    /*daVinci3_Init();*/

    if ( pID != NULL )
    {
        if (numClients < DAVINCI_MAX_CLIENTS)
        {
            numClients++;
            pID[0] = (WINDOW_MANAGER_CLIENT_ID)numClients;
            daVinciGLOB_SetFeaturesMask( *pID, 0 );   /* reset the features mask */
            if ( numClients == 1 )
            {
                /* First time up - setup Engine */
                rc = daVinciGLOB_Boot();
                if (rc == ERR_DAVINCI_OK)
                {
                    /*daVinciHEAP_start( (void *)daVinciHeap, daVinciHeapSize, ( DAVINCI_HEAP_SCRATCH_RATIO * daVinciHeapSize ) / 100 );*/

                    rc = daVinci2D_ConnectAdapter();
                    if (rc == ERR_DAVINCI_OK)
                    {
#ifdef DAVINCI_WM
                        rc = daVinciWM_StartEngine();
#endif
                        if (rc == ERR_DAVINCI_OK)
                        {
                            rc = daVinciGLOB_Lock( pID[0] );    /* TODO: SYSTEM ID not user surely */
                            if ( rc == ERR_DAVINCI_OK )
                            {
                                rc = daVinciFM_initialise( &fmint );
                                if (rc == ERR_DAVINCI_OK)
                                {
                                    rc = daVinciFM_connectClient();
                                }
                                daVinciGLOB_Unlock();
                            }
                        }
                    }
                }
            }
            daVinci3_DynamicMemConfig(TRUE);
            rc = ERR_DAVINCI_OK;
        }
        else
        {
            rc = ERR_DAVINCI_TOO_MANY_CLIENTS;
        }
    }
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_ConnectApplication,diff_time);




    return rc;
}

int32_t daVinci3_DisconnectApplication( WINDOW_MANAGER_CLIENT_ID id )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    DBG((CVR_API, MOD_DV3, "daVinci3_DisconnectApplication"));
    status = daVinciGLOB_Lock( id );
    if ( status == ERR_DAVINCI_OK )
    {
#ifdef DAVINCI_WM
        daVinciWM_DisconnectClient();
#endif
        daVinci2D_DisconnectClient();

        numClients--;
        if ( numClients == 0 )
        {
            /* Strange, we init this once , but deinit multiple times ! */
            daVinciFM_disconnectClient();
#ifdef DAVINCI_WM
            daVinciWM_StopEngine();
#endif
            daVinci2D_DisconnectAdapter();
            daVinciHEAP_destroy();
        }
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_DescribePersonality - status:0x%0X", ERR_DAVINCI_OK));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_DisconnectApplication,diff_time);
    return ERR_DAVINCI_OK;
}

int32_t daVinci3_ControlFeatures(WINDOW_MANAGER_CLIENT_ID id,
                                 uint32_t featuresMask)
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    DBG((CVR_API, MOD_DV3, "daVinci3_ControlFeatures"));
    status = daVinciGLOB_Lock( id );
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinciGLOB_SetFeaturesMask( id, featuresMask );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_ControlFeatures - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_ControlFeatures,diff_time);
    return status;
}

/* ***************************************************************************

  Font Registration

*************************************************************************** */

int32_t daVinci3_RegisterFont(  WINDOW_MANAGER_CLIENT_ID clientID,
                                uint16_t *fontName, uint16_t *fontFamily,
                                void *fontData, uint32_t fontDataLen,
                                int32_t isFlashFileData, hDavinciFontFile *pReference,uint8_t  char_set, uint32_t font_type, uint32_t fontStyle)
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);

    DBG((CVR_API, MOD_DV3, "daVinci3_RegisterFont"));

    status = daVinciGLOB_Lock( clientID );
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinciFM_registerFont( fontName, fontFamily, fontData, fontDataLen,
                                         isFlashFileData, (FontTag *)pReference ,char_set, font_type,fontStyle);
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_RegisterFont - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_RegisterFont,diff_time);
    return status;
}

int32_t daVinci3_UnregisterFont( WINDOW_MANAGER_CLIENT_ID clientID, hDavinciFontFile reference )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);

    DBG((CVR_API, MOD_DV3, "daVinci3_UnregisterFont"));
    status = daVinciGLOB_Lock( clientID );
    if ( status == ERR_DAVINCI_OK )
    {
        /* we have a lock on window manager and 2d engine */
        status = daVinciFM_unRegisterFont( (FontTag)reference );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_UnregisterFont - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_UnregisterFont,diff_time);
    return status;
}

/* ***************************************************************************

  2D Graphics / Window Manager : Exclusive Mode

*************************************************************************** */

int32_t daVinci3_GetExclusiveMode( WINDOW_MANAGER_CLIENT_ID clientID )
{
#ifdef DAVINCI_WM
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);

    DBG((CVR_API, MOD_DV3, "daVinci3_GetExclusiveMode"));
    status = daVinciGLOB_Lock( clientID );
    if ( status == ERR_DAVINCI_OK )
    {
        /* we have a lock on window manager and 2d engine */
        status = daVinciWM_GetExclusiveMode();
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_GetExclusiveMode - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_GetExclusiveMode,diff_time);
    return status;
#else
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    DBG((CVR_API, MOD_DV3, "daVinci3_GetExclusiveMode"));
    DBG((CVR_API, MOD_DV3, "daVinci3_GetExclusiveMode - status:0x%0X", ERR_DAVINCI_OK));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_GetExclusiveMode,diff_time);
return ERR_DAVINCI_OK;
#endif
}

int32_t daVinci3_ReleaseExclusiveMode( WINDOW_MANAGER_CLIENT_ID clientID )
{
#ifdef DAVINCI_WM
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_ReleaseExclusiveMode"));
    if (status == ERR_DAVINCI_OK)
    {
        /* we have a lock on window manager and 2d engine */
        status = daVinciWM_ReleaseExclusiveMode();
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_ReleaseExclusiveMode - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_GetExclusiveMode,diff_time);
    return status;
#else
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    DBG((CVR_API, MOD_DV3, "daVinci3_ReleaseExclusiveMode"));
    DBG((CVR_API, MOD_DV3, "daVinci3_ReleaseExclusiveMode - status:0x%0X", ERR_DAVINCI_OK));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_ReleaseExclusiveMode,diff_time);
return ERR_DAVINCI_OK;
#endif
}

int32_t daVinci3_ScreenFlip( WINDOW_MANAGER_CLIENT_ID clientID )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_ScreenFlip"));
    if ( status == ERR_DAVINCI_OK )
    {
        /* we have a lock on window manager and 2d engine */
        status = daVinci2D_ScreenFlip();
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_ScreenFlip - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_ScreenFlip,diff_time);
    return status;
}

int32_t daVinci3_CheckExclusiveMode( WINDOW_MANAGER_CLIENT_ID clientID )
{
#ifdef DAVINCI_WM
    int32_t rc = 0;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    DBG((CVR_API, MOD_DV3, "daVinci3_CheckExclusiveMode"));
    if ( daVinciGLOB_Lock( clientID ) == ERR_DAVINCI_OK )
    {
        /* we have a lock on window manager and 2d engine */
        rc = (daVinciWM_EnsureExclusive() == ERR_DAVINCI_OK ) ? 1 : 0;
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_CheckExclusiveMode - status:0x%0X", rc));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_CheckExclusiveMode,diff_time);
    return rc;
#else
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    DBG((CVR_API, MOD_DV3, "daVinci3_CheckExclusiveMode"));
    DBG((CVR_API, MOD_DV3, "daVinci3_CheckExclusiveMode - status:0x%0X", ERR_DAVINCI_OK));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_CheckExclusiveMode,diff_time);
    return ERR_DAVINCI_OK;
#endif
}

/* ***************************************************************************

  2D Graphics : Canvas Creation and Control

*************************************************************************** */

int32_t daVinci3_CreateCanvas(  WINDOW_MANAGER_CLIENT_ID clientID,
                                char *driverType, int32_t x, int32_t y,
                                int32_t width, int32_t height,
                                hDavinciCanvas *returnResult )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);

    DBG((CVR_API, MOD_DV3, "daVinci3_CreateCanvas"));

    status = daVinciGLOB_Lock( clientID );

    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_CreateCanvas( (uint8_t *)driverType, x, y, width, height, (DavinciCanvas **)returnResult );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_CreateCanvas - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_CREATE_CANVAS,diff_time);
    return status;
}

int32_t daVinci3_DestroyCanvas( WINDOW_MANAGER_CLIENT_ID clientID,
                                hDavinciCanvas *canvas )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);

    DBG((CVR_API, MOD_DV3, "daVinci3_DestroyCanvas"));

    status = daVinciGLOB_Lock( clientID );

    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_DestroyCanvas( (DavinciCanvas **)canvas );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_DestroyCanvas - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_DestroyCanvas,diff_time);
    return status;
}

int32_t daVinci3_CloneCanvas(   WINDOW_MANAGER_CLIENT_ID clientID,
                                hDavinciCanvas source, hDavinciCanvas *returnResult )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);

    DBG((CVR_API, MOD_DV3, "daVinci3_CloneCanvas"));

    status = daVinciGLOB_Lock( clientID );

    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_CloneCanvas( (DavinciCanvas*)source, (DavinciCanvas**)returnResult );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_CloneCanvas - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_CloneCanvas,diff_time);
    return status;
}

int32_t daVinci3_Sync(  WINDOW_MANAGER_CLIENT_ID clientID,
                        hDavinciCanvas canvas )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);

    DBG((CVR_API, MOD_DV3, "daVinci3_Sync"));

    status = daVinciGLOB_Lock( clientID );

    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_Sync( (DavinciCanvas *)canvas );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_Sync - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_Sync,diff_time);
    return status;
}

/* ***************************************************************************

  2D Graphics : Images

*************************************************************************** */

int32_t daVinci3_CreateCanvasFromImageData(WINDOW_MANAGER_CLIENT_ID clientID,
                                           char *driverName, uint8_t *imageData,
                                           int32_t imageDataLen,
                                           hDavinciCanvas *returnResult)
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);

    DBG((CVR_API, MOD_DV3, "daVinci3_CreateCanvasFromImageData"));

    status = daVinciGLOB_Lock( clientID );

    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_CreateCanvasFromImageData( (uint8_t *)driverName, imageData, imageDataLen, (DavinciCanvas **)returnResult );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_CreateCanvasFromImageData - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_CREATE_CANVAS_FROM_IMAGE_DATA,diff_time);
    return status;
}

/*daVinci3_CreateCanvasFromImageDataWithPaletteInfo:
 * Takes an extra parameter 'palleteSource' which specifies which palette to use while decoding- System palette or image palette.
 */
int32_t daVinci3_CreateCanvasFromImageDataWithPaletteInfo(WINDOW_MANAGER_CLIENT_ID clientID,
                                           char *driverName, uint8_t *imageData,
                                           int32_t imageDataLen,uint8_t palleteSource,
                                           hDavinciCanvas *returnResult)
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);

    DBG((CVR_API, MOD_DV3, "daVinci3_CreateCanvasFromImageDataWithPaletteInfo"));

    status = daVinciGLOB_Lock( clientID );

    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_CreateCanvasFromImageDataWithPaletteInfo( (uint8_t *)driverName, imageData, imageDataLen, palleteSource, (DavinciCanvas **)returnResult );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_CreateCanvasFromImageDataWithPaletteInfo - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_CreateCanvasImageWithSystemPalette,diff_time);
    return status;
}


int32_t daVinci3_CreateCanvasFromImageDataEx(WINDOW_MANAGER_CLIENT_ID clientID,
                                           char *driverName, uint8_t *imageData,int32_t imageDataLen,
                                           int32_t canvasWidth,int32_t canvasHeight,
                                           hDavinciCanvas *returnResult)
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);

    DBG((CVR_API, MOD_DV3, "CreateCanvasFromImageDataEx"));

    status = daVinciGLOB_Lock( clientID );

    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_CreateCanvasFromImageDataEx( (uint8_t *)driverName, imageData,
                                imageDataLen,canvasWidth,canvasHeight, (DavinciCanvas **)returnResult );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "CreateCanvasFromImageDataEx - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_CreateCanvasFromImageDataEx,diff_time);
    return status;
}

int32_t daVinci3_CreateCachedCanvasFromImageData(WINDOW_MANAGER_CLIENT_ID clientID, hDavinciCacheImageData cacheImageData)
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_CreateCachedCanvasFromImageData"));

    if (status == ERR_DAVINCI_OK)
    {
    	status = daVinci2D_CreateCachedCanvasFromImageData((DavinciCacheImageData*)cacheImageData);
    	daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_CreateCachedCanvasFromImageData - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_CREATE_CACHED_CANVAS,diff_time);
    return status;
}

int32_t daVinci3_GetCachedCanvas(WINDOW_MANAGER_CLIENT_ID clientID,
										hCachedCanvasIdentifier attributes,
										hDavinciCanvas *returnResult)
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_GetCachedCanvas"));

    if (status == ERR_DAVINCI_OK)
    {
    	status = daVinci2D_GetCachedCanvas((CachedCanvasIdentifier*) attributes, (DavinciCanvas **)returnResult);
    	daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_GetCachedCanvas - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_GET_CACHED_CANVAS,diff_time);
    return status;
}


/*daVinci3_CreateCachedCanvasFromImageDataWithPaletteInfo:
 * Takes an extra parameter 'palleteSource' which specifies which palette to use while decoding- System palette or image palette.
 */
int32_t daVinci3_CreateCachedCanvasFromImageDataWithPaletteInfo(WINDOW_MANAGER_CLIENT_ID clientID,
                                                char *driverName, uint8_t *imageData, int32_t imageDataLen,
                                                uint32_t cachePartitionID, uint32_t cacheID, uint32_t cachePriority,
                                                uint8_t palleteSource,hDavinciCanvas *returnResult)
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_CreateCachedCanvasFromImageDataWithPaletteInfo"));

    if (status != ERR_DAVINCI_OK)
        return ERR_DAVINCI_FAILED;

    status = daVinci2D_CreateCachedCanvasFromImageDataWithPaletteInfo((uint8_t *)driverName, imageData, imageDataLen, cachePartitionID, cacheID, cachePriority, palleteSource, (DavinciCanvas **)returnResult);
    daVinciGLOB_Unlock();

    DBG((CVR_API, MOD_DV3, "daVinci3_CreateCachedCanvasFromImageDataWithPaletteInfo - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_CreateCachedCanvasImageWithSystemPalette,diff_time);
    return status;
}

int32_t daVinci3_PurgeCanvasCache(WINDOW_MANAGER_CLIENT_ID clientID, hDavinciCacheImageList cacheImageList)
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);

    DBG((CVR_API, MOD_CHE, "daVinci3_PurgeCanvasCache"));

    status = daVinciGLOB_Lock( clientID );

    if (status != ERR_DAVINCI_OK)
    {
        return ERR_DAVINCI_FAILED;
    }

    status = DavinciCanvasCache_purgeCanvasCache((DavinciCacheImageList*)cacheImageList);
    daVinciGLOB_Unlock();

    DBG((CVR_API, MOD_CHE, "daVinci3_PurgeCanvasCache - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_PurgeCanavsCache,diff_time);
    return status;
}

int32_t daVinci3_PurgeAllCanvasCache(WINDOW_MANAGER_CLIENT_ID clientID)
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_PurgeAllCanvasCache"));
    if (status == ERR_DAVINCI_OK)
    {
        DavinciCanvasCache_purgeAllCanvasCachePartition();
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_PurgeAllCanvasCache - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_PurgeCanavsCache,diff_time);
    return status;
}

int32_t daVinci3_DrawImage(WINDOW_MANAGER_CLIENT_ID clientID,
                           hDavinciCanvas canvas, uint8_t *data, int32_t len,
                           int32_t x, int32_t y, int32_t w, int32_t h,
                           uint32_t mode)
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_DrawImage"));
    if (status == ERR_DAVINCI_OK)
    {
        status = daVinci2D_DrawImage(canvas, data, len, x, y, w, h, mode);
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_DrawImage - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_DRAW_IMAGE,diff_time);
    return status;
}

int32_t daVinci3_GetImageSize(WINDOW_MANAGER_CLIENT_ID clientID,
                              uint8_t *data, int32_t len,
                              int32_t *w, int32_t *h)
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_GetImageSize"));
    if (status == ERR_DAVINCI_OK)
    {
        status = daVinci2D_GetImageSize(data, len, w, h);
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_GetImageSize - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_GetImageSize,diff_time);
    return status;
}

/* ***************************************************************************

  2D Graphics : Font Creation and Control

*************************************************************************** */

int32_t daVinci3_CreateFont(    WINDOW_MANAGER_CLIENT_ID clientID,
                                uint16_t *name, uint32_t pointSize, hDavinciFont *returnResult )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_CreateFont"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_CreateFont( name, pointSize, (DavinciFont **)returnResult );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_CreateFont - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_CreateFont,diff_time);
    return status;
}

int32_t daVinci3_DestroyFont(   WINDOW_MANAGER_CLIENT_ID clientID,
                                hDavinciFont *font )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_DestroyFont"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_DestroyFont( (DavinciFont **)font );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_DestroyFont - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_DestroyFont,diff_time);
    return status;
}

int32_t daVinci3_FillFontMetrics(   WINDOW_MANAGER_CLIENT_ID clientID,
                                    hDavinciFont font, DaVinciFontMetrics *metrics )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_FillFontMetrics"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_FillFontMetrics( (DavinciFont *)font, metrics );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_FillFontMetrics - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_FillFontMetrics,diff_time);
    return status;
}


int32_t daVinci3_ModifyFontStyle(   WINDOW_MANAGER_CLIENT_ID clientID,
                                    hDavinciFont font, int32_t stylesToAdd,
                                    int32_t stylesToRemove, uint32_t newPointSize )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_ModifyFontStyle"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_ModifyFontStyle( (DavinciFont *)font, stylesToAdd, stylesToRemove, newPointSize );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_ModifyFontStyle - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_ModifyFontStyle,diff_time);
    return status;
}

int32_t daVinci3_ApplyFontStyle( WINDOW_MANAGER_CLIENT_ID clientID,
                                    hDavinciFont font, FontFormatProperties *fontFormatProperties )
{
    int32_t status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_ApplyFontStyle"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_ApplyFontStyle( (DavinciFont *)font, fontFormatProperties);
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_ApplyFontStyle - status:0x%0X", status));
    return status;
}


int32_t daVinci3_GetFontFormatProperties( WINDOW_MANAGER_CLIENT_ID clientID,
                                    hDavinciFont font, FontFormatProperties *fontFormatProperties )
{
    int32_t status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_GetFontFormatProperties"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_GetFontFormatProperties( (DavinciFont *)font, fontFormatProperties);
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_GetFontFormatProperties - status:0x%0X", status));
    return status;
}

/* ***************************************************************************

  2D Graphics : Properties

*************************************************************************** */

int32_t daVinci3_SetFont(   WINDOW_MANAGER_CLIENT_ID clientID,
                            hDavinciCanvas canvas, hDavinciFont font )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_SetFont"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_SetFont( (DavinciCanvas *)canvas, (DavinciFont*)font );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_SetFont - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_SetFont,diff_time);
    return status;
}

int32_t daVinci3_SetFontEx(WINDOW_MANAGER_CLIENT_ID clientID,
                            hDavinciCanvas canvas, hDavinciFont *fontList ,int32_t listSize)
{
    int32_t status = ERR_DAVINCI_BADPARAM;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    DBG((CVR_API, MOD_DV3, "daVinci3_SetFontEx"));
    status = daVinciGLOB_Lock(clientID);
    if (status == ERR_DAVINCI_OK)
    {
        status = daVinci2D_SetFontEx( (DavinciCanvas *)canvas, (DavinciFont**)fontList, listSize);
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_SetFontEx - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_SetFontEx,diff_time);
    return status;
}
int32_t daVinci3_mapScripts(WINDOW_MANAGER_CLIENT_ID clientID, hDavinciFont fontReference, int32_t *scriptList, int32_t listSize)
{
    int32_t status = ERR_DAVINCI_BADPARAM;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    DBG((CVR_API, MOD_DV3, "daVinci3_mapScripts"));
    status = daVinciGLOB_Lock(clientID);
    if (status == ERR_DAVINCI_OK)
    {
        status = daVinciFM_mapScripts( (DavinciFont *)fontReference, scriptList, listSize);
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_mapScripts - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_mapScripts,diff_time);
    return status;
}
int32_t daVinci3_getScriptId(WINDOW_MANAGER_CLIENT_ID clientID, char *isoString, int32_t *scriptId)
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_getScriptId"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinciFM_getScriptId((uint8_t*)isoString,(uint32_t *)scriptId);
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_getScriptId - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_getScriptId,diff_time);
    return status;
}
int32_t daVinci3_getMaxNumberOfScalableFonts(WINDOW_MANAGER_CLIENT_ID clientID, uint16_t *num)
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_getMaxNumberOfScalableFonts"));
    if ( status == ERR_DAVINCI_OK )
    {
        *num = daVinciFM_getMaxNumberOfScalableFonts();
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_getMaxNumberOfScalableFonts - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_getMaxNumberOfScalableFonts,diff_time);
    return status;
}
int32_t daVinci3_GetFont(   WINDOW_MANAGER_CLIENT_ID clientID,
                            hDavinciCanvas canvas, hDavinciFont *font )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_GetFont"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_GetFont( (DavinciCanvas *)canvas, (DavinciFont**)font );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_GetFont - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_GetFont,diff_time);
    return status;
}

int32_t daVinci3_SetLineWidth(  WINDOW_MANAGER_CLIENT_ID clientID,
                                hDavinciCanvas canvas, int32_t width )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_SetLineWidth"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_SetLineWidth( (DavinciCanvas *)canvas, width );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_SetLineWidth - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_SetLineWidth,diff_time);
    return status;
}

int32_t daVinci3_EnableTextAliasing(    WINDOW_MANAGER_CLIENT_ID clientID,
                                        hDavinciCanvas canvas, BOOLEAN enable )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    /* Deprecated --> use daVinci3_SetTextAliasing */
    DBG((CVR_API, MOD_DV3, "daVinci3_EnableTextAliasing"));
    status = daVinci3_SetTextAliasingMode( clientID, canvas, (enable == TRUE ? ANTIALIASING_NORMAL : ANTIALIASING_NONE));

    DBG((CVR_API, MOD_DV3, "daVinci3_EnableTextAliasing - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_EnableTextAliasing,diff_time);
    return status;
}

int32_t daVinci3_SetTextAliasingMode(  WINDOW_MANAGER_CLIENT_ID clientID,
                                       hDavinciCanvas canvas, uint32_t enable )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_SetTextAliasingMode"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_SetTextAliasingMode( (DavinciCanvas *)canvas, enable );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_SetTextAliasingMode - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_SetTextAliasingMode,diff_time);
    return status;
}

int32_t daVinci3_GetLineWidth(  WINDOW_MANAGER_CLIENT_ID clientID,
                                hDavinciCanvas canvas, int32_t *returnResult )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_GetLineWidth"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_GetLineWidth( (DavinciCanvas *)canvas, returnResult );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_GetLineWidth - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_GetLineWidth,diff_time);
    return status;
}

int32_t daVinci3_SetGraphicColorARGB(   WINDOW_MANAGER_CLIENT_ID clientID,
                                        hDavinciCanvas canvas, uint32_t rgba )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_SetGraphicColorARGB"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_SetGraphicColorARGB( (DavinciCanvas *)canvas, rgba );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_SetGraphicColorARGB - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_SetGraphicColorARGB,diff_time);
    return status;
}

int32_t daVinci3_GetGraphicColorARGB(   WINDOW_MANAGER_CLIENT_ID clientID,
                                        hDavinciCanvas canvas, uint32_t *returnResult )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_GetGraphicColorARGB"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_GetGraphicColorARGB( (DavinciCanvas *)canvas, returnResult );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_GetGraphicColorARGB - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_GetGraphicColorARGB,diff_time);
    return status;
}

int32_t daVinci3_SetBrushColorARGB( WINDOW_MANAGER_CLIENT_ID clientID,
                                    hDavinciCanvas canvas, uint32_t rgba )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_SetBrushColorARGB"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_SetBrushColorARGB( (DavinciCanvas *)canvas, rgba );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_SetBrushColorARGB - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_SetBrushColorARGB,diff_time);
    return status;
}

int32_t daVinci3_GetBrushColorARGB( WINDOW_MANAGER_CLIENT_ID clientID,
                                    hDavinciCanvas canvas, uint32_t *returnResult )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_GetBrushColorARGB"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_GetBrushColorARGB( (DavinciCanvas *)canvas, returnResult );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_GetBrushColorARGB - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_GetBrushColorARGB,diff_time);
    return status;
}

int32_t daVinci3_SetTextColorARGB(  WINDOW_MANAGER_CLIENT_ID clientID,
                                    hDavinciCanvas canvas, uint32_t rgba )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_SetTextColorARGB"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_SetTextColorARGB( (DavinciCanvas *)canvas, rgba );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_SetTextColorARGB - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_SetTextColorARGB,diff_time);
    return status;
}

int32_t daVinci3_GetTextColorARGB(  WINDOW_MANAGER_CLIENT_ID clientID,
                                    hDavinciCanvas canvas, uint32_t *returnResult )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_GetTextColorARGB"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_GetTextColorARGB( (DavinciCanvas *)canvas, returnResult );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_GetTextColorARGB - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_GetTextColorARGB,diff_time);
    return status;
}

int32_t daVinci3_SetTextBackColorARGB(  WINDOW_MANAGER_CLIENT_ID clientID,
                                        hDavinciCanvas canvas, uint32_t rgba )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_SetTextBackColorARGB"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_SetTextBackColorARGB( (DavinciCanvas *)canvas, rgba );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_SetTextBackColorARGB - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_SetTextBackColorARGB,diff_time);
    return status;
}

int32_t daVinci3_GetTextBackColorARGB(  WINDOW_MANAGER_CLIENT_ID clientID,
                                        hDavinciCanvas canvas, uint32_t *returnResult )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_GetTextBackColorARGB"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_GetTextBackColorARGB( (DavinciCanvas *)canvas, returnResult );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_GetTextBackColorARGB - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_GetTextBackColorARGB,diff_time);
    return status;
}

int32_t daVinci3_SetTextShadowColorARGB(    WINDOW_MANAGER_CLIENT_ID clientID,
                                            hDavinciCanvas canvas, uint32_t rgba )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_SetTextShadowColorARGB"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_SetTextShadowColorARGB( (DavinciCanvas *)canvas, rgba );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_SetTextShadowColorARGB - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_SetTextShadowColorARGB,diff_time);
    return status;
}

int32_t daVinci3_GetTextShadowColorARGB(    WINDOW_MANAGER_CLIENT_ID clientID,
                                            hDavinciCanvas canvas, uint32_t *returnResult )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_GetTextShadowColorARGB"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_GetTextShadowColorARGB( (DavinciCanvas *)canvas, returnResult );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_GetTextShadowColorARGB - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_GetTextShadowColorARGB,diff_time);
    return status;
}

int32_t daVinci3_SetTextMode(   WINDOW_MANAGER_CLIENT_ID clientID,
                                hDavinciCanvas canvas, uint32_t mode )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_SetTextMode"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_SetTextMode( (DavinciCanvas *)canvas, mode );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_SetTextMode - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_SetTextMode,diff_time);
    return status;
}

int32_t daVinci3_GetTextMode(   WINDOW_MANAGER_CLIENT_ID clientID,
                                hDavinciCanvas canvas, uint32_t *returnResult )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_GetTextMode"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_GetTextMode( (DavinciCanvas *)canvas, returnResult );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_GetTextMode - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_GetTextMode,diff_time);
    return status;
}

int32_t daVinci3_SetXORMode(    WINDOW_MANAGER_CLIENT_ID clientID,
                                hDavinciCanvas canvas, uint32_t mode )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_SetXORMode"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_SetXORMode( (DavinciCanvas *)canvas, mode );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_SetXORMode - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_SetXORMode,diff_time);
    return status;
}

int32_t daVinci3_UnsetXORMode(  WINDOW_MANAGER_CLIENT_ID clientID,
                                hDavinciCanvas canvas )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_UnsetXORMode"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_UnsetXORMode( (DavinciCanvas *)canvas );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_UnsetXORMode - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_UnsetXORMode,diff_time);
    return status;
}

/************************************************************************************************************************************
 *                                                                                                                                  *
 *                                                                                                                                  *
 *  Function Name : daVinci3_GetOSDFormat                                                                    *
 *                                                                                                                                  *
 *  Description   : API to Get the OSD Format.                                                                *
 *  Parameters    :                                                                                                          *
 *                  1> For Caller Identification (till now we have only one caller )                *
 *                  2> A pointer to memory Location to hold the OSD Format                              *
 *  Returns       : Returns appropriate Davinci Error Code                                                   *
 *                                                                                                                                  *
 *  Disclaimer: None                                                            *
 *   *                                                                                                                                  *
 ************************************************************************************************************************************/

int32_t daVinci3_GetOSDFormat(  WINDOW_MANAGER_CLIENT_ID clientID,uint32_t *OSD_Format)
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_GetOSDFormat"));
    if ( status == ERR_DAVINCI_OK  && OSD_Format != NULL)
    {
          status = daVinci2D_GetOSDFormat(OSD_Format);
        daVinciGLOB_Unlock();
        }
    DBG((CVR_API, MOD_DV3, "daVinci3_GetOSDFormat - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_GetOSDFormat,diff_time);
    return status;
}

/************************************************************************************************************************************
 *                                                                                                                                  *
 *                                                                                                                                  *
 *  Function Name : daVinci3_OnscreenLock                                                                      *
 *                                                                                                                                  *
 *  Description   : API to Lock the OnScreen Canvas.                                                        *
 *  Parameters    :                                                                                                                 *
 *                  1> For Caller Identification (till now we have only one caller )                *
 *                  2> time for Timeout in Ticks( If passed as 0, then infinte Timeout)                                                            *
 *  Returns       : Returns appropriate Davinci Error Code                                                                          *
 *                                                                                                                                  *
 *  Disclaimer:If application is using this API to Lock the OnScreen. Internally this API locks the memory for Onscreen Canvas*
 *  it is the responsibility of application to release lock  by calling daVinci3_OnscreenUnlock() *
 *   *                                                                                                                                  *
 ************************************************************************************************************************************/
int32_t daVinci3_OnscreenLock(WINDOW_MANAGER_CLIENT_ID clientID,uint16_t timeout)
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    DBG((CVR_API, MOD_DV3, "daVinci3_OnscreenLock"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_OnscreenLock(timeout);
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_OnscreenLock - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_OnscreenLock,diff_time);
    return status;
}

/************************************************************************************************************************************
 *                                                                                                                                  *
 *                                                                                                                                  *
 *  Function Name : daVinci3_OnscreenUnlock                                                                      *
 *                                                                                                                                  *
 *  Description   : API to UnLock the OnScreen Canvas.                                                        *
 *  Parameters    :                                                                                                                 *
 *                  1> For Caller Identification (till now we have only one caller )                *
 *  *  Returns       : Returns appropriate Davinci Error Code                                                                          *
 *                                                                                                                                  *
 *  Disclaimer:If application is using this API to Lock the OnScreen. Internally this API locks the memory for Onscreen Canvas*
 *  it is the responsibility of application to release lock  by calling daVinci3_OnscreenUnlock() *
 *   *                                                                                                                                  *
 ************************************************************************************************************************************/
int32_t daVinci3_OnscreenUnlock(  WINDOW_MANAGER_CLIENT_ID clientID)
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    DBG((CVR_API, MOD_DV3, "daVinci3_OnscreenUnlock"));
    if ( status == ERR_DAVINCI_OK )
    {
        status=daVinci2D_OnscreenUnLock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_OnscreenUnlock - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_OnscreenUnlock,diff_time);
    return status;
}

/* ***************************************************************************

  2D Graphics : User Clipping

*************************************************************************** */

int32_t daVinci3_GetRealCanvasDimensions(   WINDOW_MANAGER_CLIENT_ID clientID,
                                            hDavinciCanvas canvas, int32_t *width, int32_t *height )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_GetRealCanvasDimensions"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_GetRealCanvasDimensions( (DavinciCanvas *)canvas, width, height );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_GetRealCanvasDimensions - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_GetRealCanvasDimensions,diff_time);
    return status;
}

int32_t daVinci3_TranslateCanvasOrigin( WINDOW_MANAGER_CLIENT_ID clientID,
                                        hDavinciCanvas canvas, int32_t dx, int32_t dy )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_TranslateCanvasOrigin"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_TranslateCanvasOrigin( (DavinciCanvas *)canvas, dx, dy );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_TranslateCanvasOrigin - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_TranslateCanvasOrigin,diff_time);
    return status;
}

int32_t daVinci3_ResetClipArea( WINDOW_MANAGER_CLIENT_ID clientID,
                                hDavinciCanvas canvas )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_ResetClipArea"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_ResetClipArea( (DavinciCanvas *)canvas );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_ResetClipArea - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_ResetClipArea,diff_time);
    return status;
}

int32_t daVinci3_GetClip(   WINDOW_MANAGER_CLIENT_ID clientID,
                            hDavinciCanvas canvas, int32_t *x, int32_t *y, int32_t *w, int32_t *h, int32_t *present )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_GetClip"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_GetClip( (DavinciCanvas *)canvas, x, y, w, h, present );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_GetClip - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_GetClip,diff_time);
    return status;
}

int32_t daVinci3_SetClip(   WINDOW_MANAGER_CLIENT_ID clientID,
                            hDavinciCanvas canvas, int32_t x, int32_t y, int32_t w, int32_t h )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_SetClip"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_SetClip( (DavinciCanvas *)canvas, x, y, w, h );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_SetClip - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_SetClip,diff_time);
    return status;
}

int32_t daVinci3_IntersectClipArea( WINDOW_MANAGER_CLIENT_ID clientID,
                                    hDavinciCanvas canvas, int32_t x, int32_t y, int32_t w, int32_t h )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_IntersectClipArea"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_IntersectClipArea( (DavinciCanvas *)canvas, x, y, w, h );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_IntersectClipArea - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_IntersectClipArea,diff_time);
    return status;
}

/* ***************************************************************************

  2D Graphics : Primitives

*************************************************************************** */

int32_t daVinci3_DrawRect(  WINDOW_MANAGER_CLIENT_ID clientID,
                            hDavinciCanvas canvas, int32_t x, int32_t y, int32_t width, int32_t height )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_DrawRect"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_DrawRect( (DavinciCanvas*)canvas, x, y, width, height );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_DrawRect - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_DRAW_RECT,diff_time);
    PROFILING_UPDATE_FILL_NODE(OPERATION_DRAW_RECT);
    return status;
}

int32_t daVinci3_FillRect(  WINDOW_MANAGER_CLIENT_ID clientID,
                            hDavinciCanvas canvas, int32_t x, int32_t y, int32_t width, int32_t height )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_FillRect"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_FillRect( (DavinciCanvas*)canvas, x, y, width, height );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_FillRect - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_FILL_RECT,diff_time);
    PROFILING_UPDATE_FILL_NODE(OPERATION_FILL_RECT);
    return status;
}

int32_t daVinci3_ClearRect( WINDOW_MANAGER_CLIENT_ID clientID,
                            hDavinciCanvas canvas, int32_t x, int32_t y, int32_t width, int32_t height )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_ClearRect"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_ClearRect( (DavinciCanvas*)canvas, x, y, width, height );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_ClearRect - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_CLEAR_RECT,diff_time);
    PROFILING_UPDATE_FILL_NODE(OPERATION_CLEAR_RECT);
    return status;
}

int32_t daVinci3_DrawLine(  WINDOW_MANAGER_CLIENT_ID clientID,
                            hDavinciCanvas canvas, int32_t x1, int32_t y1, int32_t x2, int32_t y2 )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_DrawLine"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_DrawLine( (DavinciCanvas*)canvas, x1, y1, x2, y2 );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_DrawLine - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_DrawLine,diff_time);
    return status;
}

int32_t daVinci3_DrawPolyLine(  WINDOW_MANAGER_CLIENT_ID clientID,
                                hDavinciCanvas canvas, int32_t nPoints, int32_t *xData, int32_t *yData, int32_t bClose )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_DrawPolyLine"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_DrawPolyLine( (DavinciCanvas*)canvas, nPoints, xData, yData, bClose );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_DrawPolyLine - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_DrawPolyLine,diff_time);
    return status;
}

int32_t daVinci3_DrawArc(   WINDOW_MANAGER_CLIENT_ID clientID,
                            hDavinciCanvas canvas, int32_t x, int32_t y, int32_t width, int32_t height, int32_t startAngle, int32_t arcAngle )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_DrawArc"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_DrawArc( (DavinciCanvas*)canvas, x, y, width, height, startAngle, arcAngle );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_DrawArc - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_DrawArc,diff_time);
    return status;
}

int32_t daVinci3_FillArc(   WINDOW_MANAGER_CLIENT_ID clientID,
                            hDavinciCanvas canvas, int32_t x, int32_t y, int32_t width, int32_t height, int32_t startAngle, int32_t arcAngle )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_FillArc"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_FillArc( (DavinciCanvas*)canvas, x, y, width, height, startAngle, arcAngle );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_FillArc - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_FillArc,diff_time);
    return status;
}

int32_t daVinci3_DrawPolygon(   WINDOW_MANAGER_CLIENT_ID clientID,
                                hDavinciCanvas canvas, int32_t nPoints, int32_t *xData, int32_t *yData )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_DrawPolygon"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_DrawPolygon( (DavinciCanvas*)canvas, nPoints, xData, yData );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_DrawPolygon - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_DrawPolygon,diff_time);
    return status;
}

int32_t daVinci3_AdjustBrightness(WINDOW_MANAGER_CLIENT_ID clientID,
                                  hDavinciCanvas canvas, int32_t x, int32_t y,
                                  int32_t width, int32_t height, int32_t amt)
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_AdjustBrightness"));
    if (status == ERR_DAVINCI_OK)
    {
        status = daVinci2D_AdjustBrightness(canvas, x, y, width, height, amt);
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_AdjustBrightness - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_AdjustBrightness,diff_time);
    return status;
}

int32_t daVinci3_ShadeRect(WINDOW_MANAGER_CLIENT_ID clientID,hDavinciCanvas canvas,
                           int32_t x,int32_t y,int32_t width,int32_t height)
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_ShadeRect"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_ShadeRect((DavinciCanvas*)canvas, x, y, width, height);
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_ShadeRect - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_ShadeRect,diff_time);
    return status;
}

/* ***************************************************************************

  2D Graphics : Text

*************************************************************************** */


int32_t daVinci3_DrawText(  WINDOW_MANAGER_CLIENT_ID clientID,
                            hDavinciCanvas canvas, uint16_t *string, int32_t x, int32_t y )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_DrawText"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_DrawText( (DavinciCanvas*)canvas, string, x, y );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_DrawText - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_DRAWTEXT,diff_time);
    return status;
}

int32_t daVinci3_DrawTextFitWidth(  WINDOW_MANAGER_CLIENT_ID clientID,
                            hDavinciCanvas canvas, uint16_t *string, int32_t x, int32_t y, int32_t fitwidth, uint16_t *suffix )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_DrawText"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_DrawTextFitWidth( (DavinciCanvas*)canvas, string, x, y, fitwidth, suffix);
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_DrawText - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_DRAWTEXT_FITWIDTH,diff_time);
    return status;
}

int32_t daVinci3_FontStringDimension(   WINDOW_MANAGER_CLIENT_ID clientID,
                                    hDavinciCanvas canvas, uint16_t *string, int32_t *width, int32_t *height)
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_FontStringDimension"));
    if (status == ERR_DAVINCI_OK)
    {
        status = daVinci2D_FontStringDimension((DavinciCanvas*)canvas, string, width, height);
        daVinciGLOB_Unlock();
    }

    DBG((CVR_API, MOD_DV3, "daVinci3_FontStringDimension - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_FontStringDimension,diff_time);
    return status;
}

int32_t daVinci3_FontStringWidth(   WINDOW_MANAGER_CLIENT_ID clientID,
                                    hDavinciFont font, uint16_t *string, int32_t *result )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_FontStringWidth"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_FontStringWidth( (DavinciFont *)font, string, result );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_FontStringWidth - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_FontStringWidth,diff_time);
    return status;
}

int32_t daVinci3_FontCharWidth(   WINDOW_MANAGER_CLIENT_ID clientID,
                                    hDavinciFont font, uint16_t char16, int32_t *result )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_FontCharWidth"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_FontCharWidth( (DavinciFont *)font, char16, result );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_FontCharWidth - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_FontCharWidth,diff_time);
    return status;
}

/* ***************************************************************************

  2D Graphics : Blits and Copies

*************************************************************************** */
int32_t daVinci3_Blit(  WINDOW_MANAGER_CLIENT_ID clientID,
                        hDavinciCanvas canvas, int32_t dx1, int32_t dy1, int32_t dx2, int32_t dy2,
                        hDavinciCanvas source, int32_t sx1, int32_t sy1, int32_t sx2, int32_t sy2,
                        uint32_t blitParam, uint32_t blitMode )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_Blit"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_Blit( (DavinciCanvas*)canvas, dx1, dy1, dx2, dy2,
                                 (DavinciCanvas*)source, sx1, sy1, sx2, sy2,
                                 blitParam, blitMode );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_Blit - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_BLIT,diff_time);
    PROFILING_UPDATE_BLIT_NODE;
    return status;
}

int32_t daVinci3_BlitFromSurfaceToCanvas(WINDOW_MANAGER_CLIENT_ID clientID, hDavinciBlitDataParams src,
                                         hDavinciCanvas dst, DavinciRect *dstOpArea,
                                         ULONG blitParam, ULONG blitMode)
{
    int32_t status = ERR_DAVINCI_OK;
    DBG((CVR_API, MOD_DV3, "Enter"));
    /*
     * Currently Profiling is not handled since call is made from different client
     * TODO: Profiling might be added in the future.
     */
    status = daVinciGLOB_Lock( clientID );
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_BlitFromSurfaceToCanvas((DavinciBlitDataParams*)src,
                                         (DavinciCanvas*)dst, dstOpArea,
                                         blitParam, blitMode);
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "Exit: status:0x%0X", status));
    return status;
}

int32_t daVinci3_BlitPaletteImageData2D(WINDOW_MANAGER_CLIENT_ID clientID,
                                        hDavinciCanvas canvas,
                                        int32_t dx1, int32_t dy1,
                                        int32_t dx2, int32_t dy2,
                                        uint8_t *data, uint32_t pixelWidth,
                                        uint32_t pitch, uint32_t height,
                                        uint32_t blitParam, uint32_t blitMode,
                                        uint32_t *palette)
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_BlitPaletteImageData2D"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_BlitPaletteImageData2D(canvas, dx1, dy1, dx2, dy2,
                                                  data, pixelWidth, pitch,
                                                  height, blitParam, blitMode,
                                                  palette);
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_BlitPaletteImageData2D - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_BlitPaletteImageData2D,diff_time);
    return status;
}

int32_t daVinci3_ConvertTrueColortoSystemColor(WINDOW_MANAGER_CLIENT_ID clientID, hDavinciCanvas canvas, uint32_t argb, uint32_t *SysColor  )
{
    int32_t status =ERR_DAVINCI_FAILED;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    DBG((CVR_API, MOD_DV3, "daVinci3_ConvertTrueColortoSystemColor"));
    status = daVinciGLOB_Lock( clientID );
    if ( status == ERR_DAVINCI_OK )
    {
        status= daVinci2D_ConvertTrueColortoSystemColor(( DavinciCanvas *)canvas, argb, SysColor);
        daVinciGLOB_Unlock();
    }
    else
    {
        DBG((CVR_FRQ, MOD_DV3, "daVinci3_ConvertTrueColortoSystemColor failed" ));
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_ConvertTrueColortoSystemColor - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_ConvertTrueColortoSystemColor,diff_time);
    return status;
}

int32_t daVinci3_ScaleAndBlitBuffer(  WINDOW_MANAGER_CLIENT_ID clientID, hDavinciCanvas *source,hDavinciCanvas *dest,  LONG sx, LONG sy, LONG sw, LONG sh,
                     LONG dx, LONG dy,USHORT dw, USHORT dh)
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_ScaleAndBlitBuffer"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_ScaleAndBlitBuffer( (DavinciCanvas *)source, (DavinciCanvas *)dest,  sx,  sy,  sw,  sh,  dx,  dy,  dw,  dh);

        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_ScaleAndBlitBuffer - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_ScaleAndBlitBuffer,diff_time);
    return status;

}
/* ***************************************************************************

  2D Graphics : Pixel Access

*************************************************************************** */

int32_t daVinci3_PixelVisible(  WINDOW_MANAGER_CLIENT_ID clientID,
                                hDavinciCanvas canvas, int32_t x, int32_t y, int32_t *result )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_PixelVisible"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_PixelVisible( (DavinciCanvas*)canvas, x, y, result );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_PixelVisible - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_PixelVisible,diff_time);
    return status;
}

int32_t daVinci3_SetColorTestAllowance( WINDOW_MANAGER_CLIENT_ID clientID,
                                        hDavinciCanvas canvas, uint8_t red, uint8_t green, uint8_t blue, uint8_t alpha )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_SetColorTestAllowance"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_SetColorTestAllowance( (DavinciCanvas*)canvas, red, green, blue, alpha );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_SetColorTestAllowance - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_SetColorTestAllowance,diff_time);
    return status;
}

int32_t daVinci3_GetColorTestAllowance( WINDOW_MANAGER_CLIENT_ID clientID,
                                        hDavinciCanvas canvas, uint8_t *red, uint8_t *green, uint8_t *blue, uint8_t *alpha )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_GetColorTestAllowance"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_GetColorTestAllowance( (DavinciCanvas*)canvas, red, green, blue,alpha );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_GetColorTestAllowance - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_GetColorTestAllowance,diff_time);
    return status;
}

int32_t daVinci3_GetPixel(  WINDOW_MANAGER_CLIENT_ID clientID,
                            hDavinciCanvas canvas, int32_t x, int32_t y, uint32_t *result )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_GetPixel"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_GetPixel( (DavinciCanvas*)canvas, x, y, result );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_GetPixel - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_GetPixel,diff_time);
    return status;
}

int32_t daVinci3_TestPixel( WINDOW_MANAGER_CLIENT_ID clientID,
                            hDavinciCanvas canvas, int32_t x, int32_t y, uint32_t rgba, int32_t *result )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_TestPixel"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_TestPixel( (DavinciCanvas*)canvas, x, y, rgba, result );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_TestPixel - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_TestPixel,diff_time);
    return status;
}

int32_t daVinci3_GetCanvasBytesPerPixel(WINDOW_MANAGER_CLIENT_ID clientID, hDavinciCanvas canvas,uint32_t *result)
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_GetCanvasBytesPerPixel"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_GetCanvasBytesPerPixel( (DavinciCanvas*)canvas, result);
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_GetCanvasBytesPerPixel - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_GetCanvasBytesPerPixel,diff_time);
    return status;
}
/* ***************************************************************************

  2D Graphics : Palette

*************************************************************************** */

int32_t daVinci3_ResetPalette( WINDOW_MANAGER_CLIENT_ID clientID )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_ResetPalette"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_ResetPalette();
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_ResetPalette - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_ResetPalette,diff_time);
    return status;
}

int32_t daVinci3_SetPaletteRange(   WINDOW_MANAGER_CLIENT_ID clientID,
                                    int32_t firstIndex, int32_t lastIndex, uint32_t *argbs )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_SetPaletteRange"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_SetPaletteRange( firstIndex, lastIndex, argbs );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_SetPaletteRange - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_SetPaletteRange,diff_time);
    return status;
}

int32_t daVinci3_RemapCanvas( WINDOW_MANAGER_CLIENT_ID clientID,
                               hDavinciCanvas canvas,
                               uint32_t numEntries, uint32_t *table )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_RemapCanvas"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_RemapCanvas( (DavinciCanvas*)canvas, numEntries, table );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_RemapCanvas - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_RemapCanvas,diff_time);
    return status;
}


#ifdef DAVINCI_WM

/* ***************************************************************************

  Window Manager : Windows

*************************************************************************** */

int32_t daVinci3_CreateWindow(WINDOW_MANAGER_CLIENT_ID clientID,
                              char *driver,
                              hDavinciWindow parent,
                              int32_t x, int32_t y,
                              int32_t w, int32_t h,
                              uint32_t flags,
                              hDavinciWindow *result)
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_CreateWindow"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinciWM_CreateWindow(driver, parent, x, y, w, h, flags,
                                        result);
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_CreateWindow - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_CreateWindow,diff_time);
    return status;
}

int32_t daVinci3_DestroyWindow( WINDOW_MANAGER_CLIENT_ID clientID,
                                hDavinciWindow *pWindow )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_DestroyWindow"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinciWM_DestroyWindow( pWindow );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_DestroyWindow - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_DestroyWindow,diff_time);
    return status;
}

int32_t daVinci3_ShowWindow(    WINDOW_MANAGER_CLIENT_ID clientID,
                                hDavinciWindow window )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_ShowWindow"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinciWM_ShowWindow( window );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_ShowWindow - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_ShowWindow,diff_time);
    return status;
}

int32_t daVinci3_HideWindow(    WINDOW_MANAGER_CLIENT_ID clientID,
                                hDavinciWindow window )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_HideWindow"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinciWM_HideWindow( window );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_HideWindow - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_HideWindow,diff_time);
    return status;
}

int32_t daVinci3_MoveWindow(    WINDOW_MANAGER_CLIENT_ID clientID,
                                hDavinciWindow window, int32_t x, int32_t y, int32_t w, int32_t h )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_MoveWindow"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinciWM_MoveWindow( window, x, y, w, h );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_MoveWindow - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_MoveWindow,diff_time);
    return status;
}

int32_t daVinci3_GetWindowPos(  WINDOW_MANAGER_CLIENT_ID clientID,
                                hDavinciWindow window, int32_t *px, int32_t *py, int32_t *pw, int32_t *ph )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_GetWindowPos"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinciWM_GetWindowPos( window, px, py, pw, ph );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_GetWindowPos - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_GetWindowPos,diff_time);
    return status;
}

int32_t daVinci3_Repaint(   WINDOW_MANAGER_CLIENT_ID clientID,
                            hDavinciWindow window )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_Repaint"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinciWM_Repaint( window );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_Repaint - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_Repaint,diff_time);
    return status;
}

int32_t daVinci3_GetActiveWindow(   WINDOW_MANAGER_CLIENT_ID clientID,
                                    hDavinciWindow *presult )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_GetActiveWindow"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinciWM_GetActiveWindow( presult );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_GetActiveWindow - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_GetActiveWindow,diff_time);
    return status;
}

int32_t daVinci3_ActivateWindow(    WINDOW_MANAGER_CLIENT_ID clientID,
                                    hDavinciWindow window )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_ActivateWindow"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinciWM_ActivateWindow( window );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_ActivateWindow - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_ActivateWindow,diff_time);
    return status;
}

int32_t daVinci3_DestroyAllWindowsForClient( WINDOW_MANAGER_CLIENT_ID clientID )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_DestroyAllWindowsForClient"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinciWM_DestroyAllWindowsForClient();
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_DestroyAllWindowsForClient - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_DestroyAllWindowsForClient,diff_time);
    return status;
}

int32_t daVinci3_BeginPaint( WINDOW_MANAGER_CLIENT_ID clientID, hDavinciWindow window, hDavinciCanvas *pCanvas, int32_t *px, int32_t *py, int32_t *pw, int32_t *ph )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_BeginPaint"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinciWM_BeginPaint( window, pCanvas, px, py, pw, ph );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_BeginPaint - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_BeginPaint,diff_time);
    return status;
}

int32_t daVinci3_EndPaint( WINDOW_MANAGER_CLIENT_ID clientID, hDavinciWindow window )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_EndPaint"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinciWM_EndPaint( window );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_EndPaint - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_EndPaint,diff_time);
    return status;
}

int32_t daVinci3_WindowNavigate( WINDOW_MANAGER_CLIENT_ID id, int32_t type, int32_t flags )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_WindowNavigate"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinciWM_Navigate( type, flags );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_WindowNavigate - status:0x%0X", status ));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_WindowNavigate,diff_time);
    return status ;
}

int32_t daVinci3_NextWindow(WINDOW_MANAGER_CLIENT_ID id, hDavinciWindow w,
                            hDavinciWindow *nw)
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_NextWindow"));
    if(status == ERR_DAVINCI_OK)
    {
        status = daVinciWM_NextWindow(w, nw);
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_NextWindow - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_NextWindow,diff_time);
    return status;
}

/* ***************************************************************************

  Window Manager : Events

*************************************************************************** */

int32_t daVinci3_GetNextEvent(  WINDOW_MANAGER_CLIENT_ID clientID,
                                DaVinciEvent *returnStructure )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_GetNextEvent"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinciWM_GetNextEvent( returnStructure );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_GetNextEvent - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_GetNextEvent,diff_time);
    return status;
}

int32_t daVinci3_PushStoredKeyPressEvent(   WINDOW_MANAGER_CLIENT_ID clientID,
                                            uint32_t keycode )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_PushStoredKeyPressEvent"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinciWM_PushStoredKeyPressEvent( keycode );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_PushStoredKeyPressEvent - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_PushStoredKeyPressEvent,diff_time);
    return status;
}

int32_t daVinci3_SendStoredKeyPressEvents(  WINDOW_MANAGER_CLIENT_ID clientID )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_SendStoredKeyPressEvents"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinciWM_SendStoredKeyPressEvents();
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_SendStoredKeyPressEvents - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_SendStoredKeyPressEvents,diff_time);
    return status;
}

int32_t daVinci3_SetKeyRepeatPeriod( WINDOW_MANAGER_CLIENT_ID clientID,
                                      int32_t repeatPeriodMillis )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_SetKeyRepeatPeriod"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinciWM_SetKeyRepeatPeriod( repeatPeriodMillis );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_SetKeyRepeatPeriod - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_SetKeyRepeatPeriod,diff_time);
    return status;
}

int32_t daVinci3_SendEvent( WINDOW_MANAGER_CLIENT_ID clientID,DaVinciEvent *event,int send_all_windows )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_SendEvent"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinciWM_SendEvent( event, send_all_windows );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_SendEvent - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_SendEvent,diff_time);
    return status;
}

int32_t daVinci3_SetEventHandler(WINDOW_MANAGER_CLIENT_ID clientID,
                                 DaVinciEventHandler evh)
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_SetEventHandler"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinciWM_SetEventHandler(evh);
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_SetEventHandler - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_SetEventHandler,diff_time);
    return status;
}

/* ***************************************************************************

  UI

*************************************************************************** */

int32_t daVinci3_SendKeyEvent( uint8_t type, uint8_t index, BOOLEAN is_cooked, BOOLEAN is_down, uint16_t code )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    /* Hmm, do I need a lock here -- probably in multiprocess */
    status = daVinciWM_SendKeyEvent( type, index, is_cooked, is_down, code );
    DBG((CVR_API, MOD_DV3, "daVinci3_SendKeyEvent"));
    DBG((CVR_API, MOD_DV3, "daVinci3_SendKeyEvent - status:0x%0X", status ));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_SendKeyEvent,diff_time);
    return status ;
}

#endif

/* ***************************************************************************

  2D Graphics : Layers (Sprites)

*************************************************************************** */

int32_t daVinci3_CreateLayer(   WINDOW_MANAGER_CLIENT_ID clientID,
                                uint8_t *imageData, int32_t imageDataLen, hDavinciLayer *pResult )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_CreateLayer"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_CreateMultiPartLayer( imageData, imageDataLen, -1, -1, (DavinciLayer **)pResult );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_CreateLayer - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_CreateLayer,diff_time);
    return status;
}

int32_t daVinci3_CreateMultiPartLayer(  WINDOW_MANAGER_CLIENT_ID clientID,
                                        uint8_t *imageData, int32_t imageDataLen, int32_t frameWidth, int32_t frameHeight, hDavinciLayer *pResult )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_CreateMultiPartLayer"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_CreateMultiPartLayer( imageData, imageDataLen, frameWidth, frameHeight, (DavinciLayer **)pResult );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_CreateMultiPartLayer - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_CreateMultiPartLayer,diff_time);
    return status;
}

int32_t daVinci3_DestroyLayer(  WINDOW_MANAGER_CLIENT_ID clientID,
                                hDavinciLayer *layer )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_DestroyLayer"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_DestroyLayer( (DavinciLayer **)layer );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_DestroyLayer - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_DestroyLayer,diff_time);
    return status;
}

int32_t daVinci3_GetLayerTotalFrames(   WINDOW_MANAGER_CLIENT_ID clientID,
                                        hDavinciLayer layer, int32_t *result )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_GetLayerTotalFrames"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_GetLayerTotalFrames( (DavinciLayer *)layer, result );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_GetLayerTotalFrames - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_GetLayerTotalFrames,diff_time);
    return status;
}

int32_t daVinci3_SetLayerAnimationSequence( WINDOW_MANAGER_CLIENT_ID clientID,
                                            hDavinciLayer layer, int32_t numFrames, int32_t *sequence )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_SetLayerAnimationSequence"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_SetLayerAnimationSequence( (DavinciLayer *)layer, numFrames, sequence );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_SetLayerAnimationSequence - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_SetLayerAnimationSequence,diff_time);
    return status;
}

int32_t daVinci3_GetLayerAnimationSequenceLength(   WINDOW_MANAGER_CLIENT_ID clientID,
                                                    hDavinciLayer layer, int32_t *result )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_GetLayerAnimationSequenceLength"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_GetLayerAnimationSequenceLength( (DavinciLayer *)layer, result );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_GetLayerAnimationSequenceLength - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_GetLayerAnimationSequenceLength,diff_time);
    return status;
}

int32_t daVinci3_GetLayerAnimationSequenceIndex(    WINDOW_MANAGER_CLIENT_ID clientID,
                                                    hDavinciLayer layer, int32_t *result )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_GetLayerAnimationSequenceIndex"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_GetLayerAnimationSequenceIndex( (DavinciLayer *)layer, result );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_GetLayerAnimationSequenceIndex - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_GetLayerAnimationSequenceIndex,diff_time);
    return status;
}

int32_t daVinci3_SetLayerAnimationSequenceIndex(    WINDOW_MANAGER_CLIENT_ID clientID,
                                                    hDavinciLayer layer, int32_t sequence_index )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_SetLayerAnimationSequenceIndex"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_SetLayerAnimationSequenceIndex( (DavinciLayer *)layer, sequence_index );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_SetLayerAnimationSequenceIndex - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_SetLayerAnimationSequenceIndex,diff_time);
    return status;
}

int32_t daVinci3_LayerAnimationNext(    WINDOW_MANAGER_CLIENT_ID clientID,
                                        hDavinciLayer layer )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_LayerAnimationNext"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_LayerAnimationNext( (DavinciLayer *)layer );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_LayerAnimationNext - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_LayerAnimationNext,diff_time);
    return status;
}

int32_t daVinci3_LayerAnimationPrevious(    WINDOW_MANAGER_CLIENT_ID clientID,
                                            hDavinciLayer layer )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_LayerAnimationPrevious"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_LayerAnimationPrevious( (DavinciLayer *)layer );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_LayerAnimationPrevious - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_LayerAnimationPrevious,diff_time);
    return status;
}

int32_t daVinci3_SetLayerReferencePoint(    WINDOW_MANAGER_CLIENT_ID clientID,
                                            hDavinciLayer layer, int32_t x, int32_t y )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_SetLayerReferencePoint"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_SetLayerReferencePoint( (DavinciLayer *)layer, x, y );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_SetLayerReferencePoint - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_SetLayerReferencePoint,diff_time);
    return status;
}

int32_t daVinci3_GetLayerReferencePoint(    WINDOW_MANAGER_CLIENT_ID clientID,
                                            hDavinciLayer layer, int32_t *px, int32_t *py )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_GetLayerReferencePoint"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_GetLayerReferencePoint( (DavinciLayer *)layer, px, py );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_GetLayerReferencePoint - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_GetLayerReferencePoint,diff_time);
    return status;
}

int32_t daVinci3_SetLayerPosition(  WINDOW_MANAGER_CLIENT_ID clientID,
                                    hDavinciLayer layer, int32_t x, int32_t y )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_SetLayerPosition"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_SetLayerPosition( (DavinciLayer *)layer, x, y );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_SetLayerPosition - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_SetLayerPosition,diff_time);
    return status;
}

int32_t daVinci3_GetLayerPosition(  WINDOW_MANAGER_CLIENT_ID clientID,
                                    hDavinciLayer layer, int32_t *px, int32_t *py )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_GetLayerPosition"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_GetLayerPosition( (DavinciLayer *)layer, px, py );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_GetLayerPosition - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_GetLayerPosition,diff_time);
    return status;
}

int32_t daVinci3_SetLayerPositionByReference(   WINDOW_MANAGER_CLIENT_ID clientID,
                                                hDavinciLayer layer, int32_t x, int32_t y )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_SetLayerPositionByReference"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_SetLayerPositionByReference( (DavinciLayer *)layer, x, y );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_SetLayerPositionByReference - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_SetLayerPositionByReference,diff_time);
    return status;
}

int32_t daVinci3_GetLayerPositionByReference(   WINDOW_MANAGER_CLIENT_ID clientID,
                                                hDavinciLayer layer, int32_t *px, int32_t *py )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_GetLayerPositionByReference"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_GetLayerPositionByReference( (DavinciLayer *)layer, px, py );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_GetLayerPositionByReference - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_GetLayerPositionByReference,diff_time);
    return status;
}

int32_t daVinci3_RenderLayer(   WINDOW_MANAGER_CLIENT_ID clientID,
                                hDavinciLayer layer, hDavinciCanvas canvas )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_RenderLayer"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_RenderLayer( (DavinciLayer *)layer, (DavinciCanvas *)canvas );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_RenderLayer - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_RenderLayer,diff_time);
    return status;
}

int32_t daVinci3_GetLayerLastRenderRect(    WINDOW_MANAGER_CLIENT_ID clientID,
                                            hDavinciLayer layer, int32_t *x, int32_t *y, int32_t *w, int32_t *h )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_GetLayerLastRenderRect"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_GetLayerLastRenderRect( (DavinciLayer *)layer, x,y,w,h );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_GetLayerLastRenderRect - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_GetLayerLastRenderRect,diff_time);
    return status;
}

int32_t daVinci3_SetLayerTransform( WINDOW_MANAGER_CLIENT_ID clientID,
                                    hDavinciLayer layer, int32_t transform )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_SetLayerTransform"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_SetLayerTransform( (DavinciLayer *)layer, transform );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_SetLayerTransform - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_SetLayerTransform,diff_time);
    return status;
}

int32_t daVinci3_GetLayerFrameSize( WINDOW_MANAGER_CLIENT_ID clientID,
                                    hDavinciLayer layer, int32_t *pwidth, int32_t *pheight )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_GetLayerFrameSize"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_GetLayerFrameSize( (DavinciLayer *)layer, pwidth, pheight );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_GetLayerFrameSize - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_GetLayerFrameSize,diff_time);
    return status;
}

int32_t daVinci3_GetLayerVisibleFlag(   WINDOW_MANAGER_CLIENT_ID clientID,
                                        hDavinciLayer layer, int32_t *presult )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_GetLayerVisibleFlag"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_GetLayerVisibleFlag( (DavinciLayer *)layer, presult );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_GetLayerVisibleFlag - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_GetLayerVisibleFlag,diff_time);
    return status;
}

int32_t daVinci3_SetLayerVisibleFlag(   WINDOW_MANAGER_CLIENT_ID clientID,
                                        hDavinciLayer layer, int32_t flag )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_SetLayerVisibleFlag"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_SetLayerVisibleFlag( (DavinciLayer *)layer, flag );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_SetLayerVisibleFlag - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_SetLayerVisibleFlag,diff_time);
    return status;
}

/* ***************************************************************************

  2D Graphics : TiledLayers (maps)

*************************************************************************** */

int32_t daVinci3_CreateTiledLayer(  WINDOW_MANAGER_CLIENT_ID clientID,
                                    uint8_t *imageData, int32_t imageDataLen,
                                    int32_t tileWidth, int32_t tileHeight,
                                    int32_t mapColumns, int32_t mapRows, int32_t *mapData, hDavinciTiledLayer *pResult )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_CreateTiledLayer"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_CreateTiledLayer( imageData, imageDataLen, tileWidth, tileHeight, mapColumns, mapRows, mapData, (DavinciTiledLayer **)pResult );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_CreateTiledLayer - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_CreateTiledLayer,diff_time);
    return status;
}

int32_t daVinci3_DestroyTiledLayer( WINDOW_MANAGER_CLIENT_ID clientID,
                                    hDavinciTiledLayer *pLayer )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_DestroyTiledLayer"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_DestroyTiledLayer( (DavinciTiledLayer **)pLayer );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_DestroyTiledLayer - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_DestroyTiledLayer,diff_time);
    return status;
}

int32_t daVinci3_SetTiledLayerPosition( WINDOW_MANAGER_CLIENT_ID clientID,
                                        hDavinciTiledLayer layer, int32_t x, int32_t y )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_SetTiledLayerPosition"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_SetTiledLayerPosition( (DavinciTiledLayer *)layer, x, y );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_SetTiledLayerPosition - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_SetTiledLayerPosition,diff_time);
    return status;
}

int32_t daVinci3_GetTiledLayerPosition( WINDOW_MANAGER_CLIENT_ID clientID,
                                        hDavinciTiledLayer layer, int32_t *px, int32_t *py )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_GetTiledLayerPosition"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_GetTiledLayerPosition( (DavinciTiledLayer *)layer, px, py );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_GetTiledLayerPosition - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_GetTiledLayerPosition,diff_time);
    return status;
}

int32_t daVinci3_RenderTiledLayer(  WINDOW_MANAGER_CLIENT_ID clientID,
                                    hDavinciTiledLayer layer, hDavinciCanvas canvas, int32_t justCopy )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_RenderTiledLayer"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_RenderTiledLayer( (DavinciTiledLayer *)layer, (DavinciCanvas *)canvas, justCopy );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_RenderTiledLayer - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_RenderTiledLayer,diff_time);
    return status;
}

int32_t daVinci3_GetTiledLayerWorldSize(    WINDOW_MANAGER_CLIENT_ID clientID,
                                            hDavinciTiledLayer layer, int32_t *pwidth, int32_t *pheight )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_GetTiledLayerWorldSize"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_GetTiledLayerWorldSize( (DavinciTiledLayer*)layer, pwidth, pheight );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_GetTiledLayerWorldSize - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_GetTiledLayerWorldSize,diff_time);
    return status;
}

int32_t daVinci3_GetTiledLayerVisibleFlag(  WINDOW_MANAGER_CLIENT_ID clientID,
                                            hDavinciLayer layer, int32_t *presult )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_GetTiledLayerVisibleFlag"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_GetTiledLayerVisibleFlag( (DavinciTiledLayer*)layer, presult );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_GetTiledLayerVisibleFlag - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_GetTiledLayerVisibleFlag,diff_time);
    return status;
}

int32_t daVinci3_SetTiledLayerVisibleFlag(  WINDOW_MANAGER_CLIENT_ID clientID,
                                            hDavinciLayer layer, int32_t flag )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_SetTiledLayerVisibleFlag"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_SetTiledLayerVisibleFlag( (DavinciTiledLayer*)layer, flag );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_SetTiledLayerVisibleFlag - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_SetTiledLayerVisibleFlag,diff_time);
    return status;
}

/* ***************************************************************************

  OSD Control

*************************************************************************** */

int32_t daVinci3_EnableOSD(WINDOW_MANAGER_CLIENT_ID clientID, int32_t osd,
                           BOOLEAN enable )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_EnableOSD"));
    if (status == ERR_DAVINCI_OK)
    {
        status = daVinci2D_EnableOSD(osd, enable);
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_EnableOSD - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_EnableOSD,diff_time);
    return status;
}

/* ***************************************************************************

  Still Plane Control

*************************************************************************** */

int32_t daVinci3_EnableStillPlane(  WINDOW_MANAGER_CLIENT_ID clientID,
                                    BOOLEAN enable )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_EnableStillPlane"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_EnableStillPlane( enable );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_EnableStillPlane - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_EnableStillPlane,diff_time);
    return status;
}

int32_t daVinci3_GetStillPlaneEnableStatus( WINDOW_MANAGER_CLIENT_ID clientID,
                                            BOOLEAN *res )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_GetStillPlaneEnableStatus"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_GetStillPlaneEnableStatus( res );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_GetStillPlaneEnableStatus - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_GetStillPlaneEnableStatus,diff_time);
    return status;
}

int32_t daVinci3_SetStillMixWeight( WINDOW_MANAGER_CLIENT_ID clientID,
                                    uint8_t alpha )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_SetStillMixWeight"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_SetStillMixWeight( alpha );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_SetStillMixWeight - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_SetStillMixWeight,diff_time);
    return status;
}

int32_t daVinci3_GetStillMixWeight( WINDOW_MANAGER_CLIENT_ID clientID,
                                    uint8_t *res )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_GetStillMixWeight"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_GetStillMixWeight( res );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_GetStillMixWeight - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_GetStillMixWeight,diff_time);
    return status;
}

int32_t daVinci3_SetStillInputWindow(   WINDOW_MANAGER_CLIENT_ID clientID,
                                        int32_t x, int32_t y, int32_t width, int32_t height )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_SetStillInputWindow"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_SetStillInputWindow( x, y, width, height );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_SetStillInputWindow - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_SetStillInputWindow,diff_time);
    return status;
}

int32_t daVinci3_GetStillInputWindow(   WINDOW_MANAGER_CLIENT_ID clientID,
                                        int32_t *px, int32_t *py, int32_t *pwidth, int32_t *pheight )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_GetStillInputWindow"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_GetStillInputWindow( px, py, pwidth, pheight );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_GetStillInputWindow - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_GetStillInputWindow,diff_time);
    return status;
}

int32_t daVinci3_SetStillOutputWindow(  WINDOW_MANAGER_CLIENT_ID clientID,
                                        int32_t x, int32_t y, int32_t width, int32_t height )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_SetStillOutputWindow"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_SetStillOutputWindow( x, y, width, height );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_SetStillOutputWindow - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_SetStillOutputWindow,diff_time);
    return status;
}

int32_t daVinci3_GetStillOutputWindow(  WINDOW_MANAGER_CLIENT_ID clientID,
                                        int32_t *px, int32_t *py, int32_t *pwidth, int32_t *pheight )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_GetStillOutputWindow"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_GetStillOutputWindow( px, py, pwidth, pheight );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_GetStillOutputWindow - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_GetStillOutputWindow,diff_time);
    return status;
}

int32_t daVinci3_GetStillPlaneDimensions(   WINDOW_MANAGER_CLIENT_ID clientID,
                                            int32_t *pwidth, int32_t *pheight )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_GetStillPlaneDimensions"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_GetStillPlaneDimensions( pwidth, pheight );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_GetStillPlaneDimensions - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_GetStillPlaneDimensions,diff_time);
    return status;
}

/* ***************************************************************************

    int32_t status = daVinciGLOB_Lock( clientID );
    int32_t status = daVinciGLOB_Lock( clientID );
    int32_t status = daVinciGLOB_Lock( clientID );
    int32_t status = daVinciGLOB_Lock( clientID );
    int32_t status = daVinciGLOB_Lock( clientID );
    int32_t status = daVinciGLOB_Lock( clientID );
    int32_t status = daVinciGLOB_Lock( clientID );
    int32_t status = daVinciGLOB_Lock( clientID );
    int32_t status = daVinciGLOB_Lock( clientID );
    IFrame Support

*************************************************************************** */

int32_t daVinci3_DecodeIFrame(  WINDOW_MANAGER_CLIENT_ID clientID,
                                hDavinciCanvas canvas,
                                int32_t x, int32_t y, void *data, uint32_t len )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_DecodeIFrame"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_DecodeIFrame( (DavinciCanvas *)canvas, x, y, data, len );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_DecodeIFrame - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_IFRAME_DECODING,diff_time);
    return status;
}

/* ***************************************************************************

    Hi Definition

*************************************************************************** */

int32_t daVinci3_SetInputResolution(  WINDOW_MANAGER_CLIENT_ID clientID,
                                      uint32_t resolution)
{
#ifndef WIN32
    int32_t status = daVinciGLOB_Lock( clientID );
#else
    int32_t status = ERR_DAVINCI_OK;
#endif
    int16_t tempResolution = f_enVideoResolution;
	PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
	PROFILING_GET_START_TIME(prev_time);
    DBG((CVR_API, MOD_DV3, "daVinci3_SetInputResolution"));
    if ( status == ERR_DAVINCI_OK )
    {
        f_enVideoResolution = resolution;

        status = daVinci2D_SetInputResolution( resolution );

        if (status != ERR_DAVINCI_OK)
            f_enVideoResolution = tempResolution;

    }
#ifndef WIN32
    daVinciGLOB_Unlock();
#endif
    DBG((CVR_API, MOD_DV3, "daVinci3_SetInputResolution - status:0x%0X", status));
PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_SetInputResolution,diff_time);
return status;
}

int32_t daVinci3_SetOutputResolution(  WINDOW_MANAGER_CLIENT_ID clientID,
                                      uint32_t resolution)
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_SetOutputResolution"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_SetOutputResolution( resolution );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_SetOutputResolution - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_SetOutputResolution,diff_time);
    return status;
}

/* *******************************************************************************
 *
 * osd_update
 *
 * Call msync to commit the osd changes in the device driver
 *
 ****************************************************************************** */
static void osd_update( void *mem, int size )
{
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    DBG((CVR_API, MOD_DV3, "osd_update"));
    DBG((CVR_API, MOD_DV3, "<<osd_update - stubbed"));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_osd_update,diff_time);
}

int32_t daVinci3_GetGlobalPaletteIndexForColor( WINDOW_MANAGER_CLIENT_ID clientID, uint32_t argb, uint32_t *palette_index)
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_GetGlobalPaletteIndexForColor"));
    if ( status == ERR_DAVINCI_OK )
    {
        *palette_index = daVinci2D_DriverHook_getGlobalPaletteIndexForColor(argb);
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_GetGlobalPaletteIndexForColor - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_GetGlobalPaletteIndexForColor,diff_time);
    return status;
}

uint32_t daVinci3_ARGB2AYUV(uint32_t argb)
{
    return ARGB2AYUV(argb);
}

uint32_t daVinci3_AYUV2ARGB(uint32_t ayuv)
{
    return AYUV2ARGB(ayuv);
}

/* daVinci APIs for stop/start of refresh operation */
void daVinci3_LockOSD(void)
{
    int32_t status = ERR_DAVINCI_OK;
    WINDOW_MANAGER_CLIENT_ID clientID = 1;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    if ( status == ERR_DAVINCI_OK )
    {
        daVinci2D_LockOSD();
        daVinciGLOB_Unlock();
    }
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_LockOSD,diff_time);
}

void daVinci3_UnLockOSD(void)
{
    int32_t status = ERR_DAVINCI_OK;
    WINDOW_MANAGER_CLIENT_ID clientID = 1;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    if ( status == ERR_DAVINCI_OK )
    {
        daVinci2D_UnLockOSD();
        daVinciGLOB_Unlock();
    }
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_UnLockOSD,diff_time);
}


/*HD TV Implementations*/

/************************************************************************
*
* Function Name:     daVinci3_GetCurrentOSDWidth
*
* Input Parameters:  None
*
* Output Parameters: Current input resolution width.
*
* Description:       This function returns the watching input resolution width.
*
*************************************************************************/

int16_t daVinci3_GetCurrentOSDWidth()
{
    USHORT u16Width;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);

    switch(f_enVideoResolution)
    {
        case GRAPHICS_RESOLUTION_SD_NTSC:
        case GRAPHICS_RESOLUTION_SD_PAL:
        {
            u16Width = VIDEO_HORIZONTAL_RESOLUTION_720;
        }
        break;
        case GRAPHICS_RESOLUTION_HD_720p:
        {
            u16Width = VIDEO_HORIZONTAL_RESOLUTION_1280;
        }
        break;
        case GRAPHICS_RESOLUTION_HD_1080i:
        {
            u16Width = VIDEO_HORIZONTAL_RESOLUTION_1920;
        }
        break;
        default:
        {
            u16Width = VIDEO_HORIZONTAL_RESOLUTION_720;
        }

    }
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_GetCurrentOSDWidth,diff_time);
    return u16Width;
}


/************************************************************************
*
* Function Name:     daVinci3_GetCurrentOSDHeight
*
* Input Parameters:  None
*
* Output Parameters: Current input resolution Height.
*
* Description:       This function returns the watching input resolution height.
*
*************************************************************************/

int16_t daVinci3_GetCurrentOSDHeight()
{
    USHORT u16Height;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);

    switch(f_enVideoResolution)
    {
        case GRAPHICS_RESOLUTION_SD_NTSC:
        {
            u16Height = VIDEO_VERTICAL_RESOLUTION_480;
        }
        break;
        case GRAPHICS_RESOLUTION_SD_PAL:
        {
            u16Height = VIDEO_VERTICAL_RESOLUTION_576;
        }
        break;
        case GRAPHICS_RESOLUTION_HD_720p:
        {
            u16Height = VIDEO_VERTICAL_RESOLUTION_720;
        }
        break;
        case GRAPHICS_RESOLUTION_HD_1080i:
        {
            u16Height = VIDEO_VERTICAL_RESOLUTION_1080;
        }
        break;
        default:
        {
            u16Height = VIDEO_VERTICAL_RESOLUTION_576;
        }

    }
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_GetCurrentOSDHeight,diff_time);
    return u16Height;
}

/*    gets the watching display resolution (OSD).  */
int32_t daVinci3_GetInputResolution( WINDOW_MANAGER_CLIENT_ID clientID, USHORT* pu16Resolution)
{
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    if(pu16Resolution != NULL)
    {
        *pu16Resolution = f_enVideoResolution;
        PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
        PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_GetGlobalPaletteIndexForColor,diff_time);
        return ERR_DAVINCI_OK;
    }
    else
    {
        PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
        PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_GetInputResolution,diff_time);
        return ERR_DAVINCI_BADPARAM;
    }
}

/******************************************
    READING OPERATIONS,
    first used by GIF
******************************************/
int32_t daVinci3_ReadBlock(WINDOW_MANAGER_CLIENT_ID clientID, hDavinciCanvas hcanvas, int32_t x, int32_t y,  int32_t width, int32_t height, void *buffer, uint32_t mode)
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_ReadBlock"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_ReadBlock(hcanvas, x, y, width, height, buffer, mode);
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_ReadBlock - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_ReadBlock,diff_time);
    return status;
}

int32_t daVinci3_DrawBlock(WINDOW_MANAGER_CLIENT_ID clientID, hDavinciCanvas hcanvas, int32_t x, int32_t y, int32_t width, int32_t height, void *buffer, uint32_t mode )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_DrawRow"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_DrawBlock( hcanvas, x, y, width, height, buffer, mode );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_DrawRow - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_DrawBlock,diff_time);
    return status;
}

#ifdef GIF_ROW_ACCESS_TO_SURFACE_ENABLED
int32_t daVinci3_ReadRow(WINDOW_MANAGER_CLIENT_ID clientID, hDavinciCanvas hcanvas, int32_t x, int32_t y, void *buffer, int32_t num_pixels)
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_ReadRow"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_ReadRow(hcanvas, x, y, buffer, num_pixels);
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_ReadRow - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_ReadRow,diff_time);
    return status;
}
#endif

/* This is used by interlaced GIF Images */
int32_t daVinci3_DrawRow(WINDOW_MANAGER_CLIENT_ID clientID, hDavinciCanvas hcanvas, int32_t x, int32_t y, int32_t width, void *buffer, uint32_t mode )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_DrawRow"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_DrawRow( hcanvas, x, y, width, buffer, mode );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_DrawRow - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_DrawRow,diff_time);
    return status;
}

int32_t daVinci3_GetCanvasDriverName(WINDOW_MANAGER_CLIENT_ID clientID, hDavinciCanvas hcanvas, uint8_t **driverName)
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_GetCanvasDriverName"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2d_GetCanvasDriverName(hcanvas, driverName);
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_GetCanvasDriverName - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_GetCanvasDriverName,diff_time);
    return status;
}

/************************************************************************************************************************************
 *                                                                                                                                  *
 *                                                                                                                                  *
 *  Function Name : daVinci3_GetSurfaceMemory                                                                                       *
 *                                                                                                                                  *
 *  Description   : API to get the surface memory pointer for the input canvas passed                                               *
 *  Parameters    :                                                                                                                 *
 *                  1> in   the canvas whose memory poiter is requested                                                             *
 *                  2> out  the memory associated with the input canvas                                                             *
 *  Returns       : Returns appropriate Davinci Error Code                                                                          *
 *                                                                                                                                  *
 *  Disclaimer:If application is using this API to get the surface memory. Internally this API locks the memory and give the        *
 *  associated pointer to application. If the canvas is onscreen, it is the responsibility of application to release memory  by     *
 *  calling daVinci3_ReleaseSurfaceMemory  and update the onscreen content to primary  by calling daVinci3_UpdateSurface            *
 *  as refresh task is blocked due to locking of onscreen canvas.                                                                   *
 *                                                                                                                                  *
 ************************************************************************************************************************************/

int32_t daVinci3_GetSurfaceMemory(WINDOW_MANAGER_CLIENT_ID clientID, hDavinciCanvas *pHCanvas, UBYTE **pSurfaceMem)
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_GetSurfaceMemory"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_GetSurfaceMemory((DavinciCanvas*)pHCanvas,  pSurfaceMem);
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_GetSurfaceMemory - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_GetSurfaceMemory,diff_time);
    return status;
}


/************************************************************************************************************************************
 *                                                                                                                                  *
 *  Function Name : daVinci3_ReleaseSurfaceMemory                                                                                   *
 *                                                                                                                                  *
 *  Description   : API to unlock the canvas  that was locked by daVinci3_GetSurfaceMemory                                          *
 *  Parameters    :                                                                                                                 *
 *                  1> in   the surface whose pixel format needs to be changed                                                      *
 *                  2> in   the  pixel format to be set                                                                             *
 *  Returns       : Returns appropriate Davinci Error Code                                                                          *
 *                                                                                                                                  *
 ************************************************************************************************************************************/

int32_t daVinci3_ReleaseSurfaceMemory(WINDOW_MANAGER_CLIENT_ID clientID, hDavinciCanvas *pHCanvas)
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_ReleaseSurfaceMemory"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_ReleaseSurfaceMemory((DavinciCanvas *)pHCanvas);
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_ReleaseSurfaceMemory - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_ReleaseSurfaceMemory,diff_time);
    return status;
}

/************************************************************************************************************************************
 *                                                                                                                                  *
 *  Function Name : daVinci3_UpdateSurface                                                                                          *
 *                                                                                                                                  *
 *  Description   : API to flush the contents of the canvas to the display device.                                                  *
 *                  The updation is applicable only for OnScreen surface.                                                           *
 *  Parameters    :                                                                                                                 *
 *                  1> in   the onscreen or offscreen canvas                                                                        *
 *                  2> in   x,y,w,h the area parameter to be updated                                                                *
 *  Returns       : Returns appropriate Davinci Error Code                                                                          *
 *                                                                                                                                  *
 ************************************************************************************************************************************/


int32_t daVinci3_UpdateSurface(WINDOW_MANAGER_CLIENT_ID clientID, hDavinciCanvas * pHCanvas, int32_t x, int32_t y, int32_t w, int32_t h)
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_UpdateSurface"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_UpdateSurface((DavinciCanvas*)pHCanvas, x, y, w, h);
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_UpdateSurface - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_UpdateSurface,diff_time);
    return status;
}


/************************************************************************************************************************************
 *                                                                                                                                  *
 *  Function Name : daVinci3_SetPixelFormat                                                                                         *
 *                                                                                                                                  *
 *  Description   : This function is to support pixel format on CDI platform with latest drivers.                                   *
 *                  The supported pixel formats are                                                                                 *
 *                  PIXEL_FORMAT_ARGB_8888_PACKED_PREMULT   (0x00004000U)                                                           *
 *                  PIXEL_FORMAT_ARGB_8888_PACKED           (0x00000002U)                                                           *
 *                  The  above defines are present in Graphics.h in cdi/include.                                                    *
 *                                                                                                                                  *
 *  Parameters    :                                                                                                                 *
 *                  1> in   the surface whose pixel format needs to be changed                                                      *
 *                  2> in   the  pixel format to be set                                                                             *
 *  Returns       : Returns appropriate Davinci Error Code                                                                          *
 *                                                                                                                                  *
 ************************************************************************************************************************************/


int32_t daVinci3_SetPixelFormat(WINDOW_MANAGER_CLIENT_ID clientID, uint8_t *driverType, uint32_t  pixelFormat )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_SetPixelFormat"));
    if ( status == ERR_DAVINCI_OK )
    {
       status = daVinci2d_SetPixelFormat(driverType,  pixelFormat );
       daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_SetPixelFormat - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_SetPixelFormat,diff_time);
    return status;
}

int32_t daVinci3_CreateFontEx(WINDOW_MANAGER_CLIENT_ID clientID,
                                             hDavinciFontList fontNames, uint32_t fontStyle,
                                             uint32_t pointSize, uint8_t charSet,  hDavinciFont *returnResult )

{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_CreateFontEx"));
    if ( status == ERR_DAVINCI_OK )
    {
      status = daVinci2D_CreateFontEx( (FONT_NAME_LIST *)fontNames,
                                    fontStyle, pointSize, charSet,
                                     (DavinciFont **)returnResult );
      daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_CreateFontEx - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_CreateFontEx,diff_time);
    return status;
}

int32_t daVinci3_CreateFontV1(WINDOW_MANAGER_CLIENT_ID clientID, hDavinciFontList fontData)
{
    int32_t status = daVinciGLOB_Lock(clientID);
    DBG((CVR_API, MOD_FON, "daVinci3_CreateFontV1"));
    if ( status == ERR_DAVINCI_OK )
    {
      status = daVinci2D_CreateFontV1(fontData);
      daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_FON, "daVinci3_CreateFontV1 - status:0x%0X", status));
    return status;
}
/************************************************************************************************************************************
 *                                                                                                                                  *
 *  Function Name : daVinci3_CopyPixels                                                                                             *
 *                                                                                                                                  *
 *  Description   : This function is to provide a generic  copy between Bitmap and Canvases                                         *
 *                                                                                                                                  *
 *                                                                                                                                  *
 *  Parameters    : 1> in   the Source Structure to Read                                                                            *
 *                  2> in   the Destination Structure to write                                                                      *
 *                  The structure is defined as                                                                                     *
 *                                                                                                                                  *
 *                   typedef struct davinci_blit_param                                                                              *
 *                   {                                                                                                              *
 *                       SHORT                       x;      Note-x,y,width,height represents the area to be used for update        *
 *                       SHORT                       y;                                                                             *
 *                       USHORT                      width;                                                                         *
 *                       USHORT                      height;                                                                        *
 *                       DavinciBufferType           buffer_type;                                                                   *
 *                       DavinciMemoryBuffer         memory_buffer;                                                                 *
 *                   }DavinciBlitParam;                                                                                             *
 *  Returns       : Returns appropriate Davinci Error Code                                                                          *
 *                                                                                                                                  *
 ************************************************************************************************************************************/

int32_t daVinci3_CopyPixels(WINDOW_MANAGER_CLIENT_ID clientID, hDavinciBlitParam src, hDavinciBlitParam dst)
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_CopyPixels"));
    if( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_CopyPixels( src, dst);
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_CopyPixels - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_CopyPixels,diff_time);
    return status;
}
int32_t daVinci3_GetFreeMemory(WINDOW_MANAGER_CLIENT_ID clientID,uint32_t *free_mem)
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_GetFreeMemory"));
    if( status == ERR_DAVINCI_OK )
    {
        status = daVinciHEAP_GetFreeCMM_Memory( free_mem );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_GetFreeMemory - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_GetFreeMemory,diff_time);
    return status;
}
int32_t daVinci3_GetTotalMemory(WINDOW_MANAGER_CLIENT_ID clientID,uint32_t *total_mem)
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_GetTotalMemory"));
    if( status == ERR_DAVINCI_OK )
    {
        status=daVinciHEAP_GetTotalCMM_Memory( total_mem );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_GetTotalMemory - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_GetTotalMemory,diff_time);
    return status;

}
int32_t daVinci3_GetUnfragMemory(WINDOW_MANAGER_CLIENT_ID clientID, uint32_t *unfrag_memory)
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_GetUnfragMemory"));
    if( status == ERR_DAVINCI_OK )
    {
        status=daVinciHEAP_GetUnfragCMM_Memory(unfrag_memory);
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_GetUnfragMemory - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_GetUnfragMemory,diff_time);
    return status;
}

/************************************************************************************************************************************
 *                                                                                                                                  *
 *  Function Name : daVinci3_EnableOSDOutput                                                                                        *
 *                                                                                                                                  *
 *  Description   : This API shall be used to configure the OSD output behavior.                                                    *
 *  Parameters    :                                                                                                                 *
 *                  @clientID         -  Window Client ID                                                                           *
 *                  @osdOutput(Input) -  Possible Values are :                                                                      *
 *                                       CONFIGURE_OSD_OUTPUT_PORT_SD,                                                              *
 *                                       CONFIGURE_OSD_OUTPUT_PORT_HD                                                               *
 *                  @enable(Input)    -  Possible Values are :                                                                      *
 *                                       TRUE,                                                                                      *
 *                                       FALSE.                                                                                     *
 *  Returns       : Returns appropriate Davinci Error Code                                                                          *
 *                                                                                                                                  *
 ************************************************************************************************************************************/

int32_t daVinci3_EnableOSDOutput(WINDOW_MANAGER_CLIENT_ID clientID, int32_t osdOutput, int8_t enable )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_EnableOSDOutput"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_EnableOSDOutput( osdOutput, enable );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_EnableOSDOutput - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_EnableOSDOutput,diff_time);
    return status;
}

/************************************************************************************************************************************
 *                                                                                                                                  *
 *  Function Name : daVinci3_IsOSDOutputEnabled                                                                                     *
 *                                                                                                                                  *
 *  Description   : This API shall be used to know whether an OSD output is currently enabled.                                      *
 *  Parameters    :                                                                                                                 *
 *                  @clientID         -  Window Client ID                                                                           *
 *                  @osdOutput(Input) -  Possible Values are :                                                                      *
 *                                       CONFIGURE_OSD_OUTPUT_PORT_SD,                                                              *
 *                                       CONFIGURE_OSD_OUTPUT_PORT_HD                                                               *
 *                  @enable(Output)   -  Possible Values are :                                                                      *
 *                                       TRUE,                                                                                      *
 *                                       FALSE.                                                                                     *
 *  Returns       : Returns appropriate Davinci Error Code                                                                          *
 *                                                                                                                                  *
 ************************************************************************************************************************************/

int32_t daVinci3_IsOSDOutputEnabled ( WINDOW_MANAGER_CLIENT_ID clientID, int32_t osdOutput, int8_t * isOSDEnabled  )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_IsOSDOutputEnabled"));
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_IsOSDOutputEnabled( osdOutput, isOSDEnabled );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_IsOSDOutputEnabled - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_IsOSDOutputEnabled,diff_time);
    return status;
}
/********************************************************************************************************************************
 *
 *  Function Name : daVinci3_GetFontCharacterEncoding
 *
 *  Description   : API to get Character Encoding type of the font
 *
 *  Parameters    : 1>  _in_ hDavinciFont font
 *                  2> _out_ uint8_t result
 *
 *  Returns       : Returns status as OK if successful or ERR_DAVINCI_BADPARAM/ERR_DAVINCI_NOFONT otherwise.
 *
 ********************************************************************************************************************************/

int32_t daVinci3_GetFontCharacterEncoding(WINDOW_MANAGER_CLIENT_ID clientID, hDavinciFont font, uint8_t *result)
{
    int32_t status = ERR_DAVINCI_BADPARAM;
    DavinciFont *davinciFont = (DavinciFont *)font;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    DBG((CVR_API, MOD_DV3, "daVinci3_GetFontCharacterEncoding"));
    if(davinciFont != NULL && result != NULL)
   {
        status = daVinciGLOB_Lock( clientID );
        if ( status == ERR_DAVINCI_OK )
        {
            if((void *)(davinciFont->nativeFont) != NULL)
            {
                    status = daVinciFM_GetFontCharacterEncoding((FontTag)davinciFont->nativeFont, result );
            }
            else
            {
                status = ERR_DAVINCI_NOFONT;
            }
            daVinciGLOB_Unlock();
        }
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_GetFontCharacterEncoding - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_GetFontCharacterEncoding,diff_time);
    return status;
}



/********************************************************************************************************************************
 *
 *  Function Name : daVinci3_GetFontEngineType
 *
 *  Description   : API to get font engine used for the given font
 *
 *  Parameters    : 1>  _in_ hDavinciFont font
 *                  2> _out_ u32 result
 *
 *  Returns       : Returns status as OK if successful or ERR_DAVINCI_BADPARAM/ERR_DAVINCI_NOFONT otherwise.
 *
 ********************************************************************************************************************************/

int32_t daVinci3_GetFontEngineType(WINDOW_MANAGER_CLIENT_ID clientID, hDavinciFont font, uint32_t *result)
{
    int32_t status = ERR_DAVINCI_BADPARAM;
    DavinciFont *davinciFont = (DavinciFont *)font;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    DBG((CVR_API, MOD_DV3, "daVinci3_GetFontEngineType"));
    if(davinciFont != NULL && result != NULL)
   {
        status = daVinciGLOB_Lock( clientID );
        if ( status == ERR_DAVINCI_OK )
        {
            if((void *)(davinciFont->nativeFont) != NULL)
            {
                    status = daVinciFM_GetFontEngineType((FontTag)davinciFont->nativeFont, result );
            }
            else
            {
                status = ERR_DAVINCI_NOFONT;
            }
            daVinciGLOB_Unlock();
        }
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_GetFontEngineType - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_GetFontEngineType,diff_time);
    return status;
}

/************************************************************************************************************************************
 *  Function Name : daVinci3_GetImageInfo                                                                                           *
 *                                                                                                                                  *
 *  Description   : This API is used to get the image info from given image data                                                    *
 *  Parameters    :                                                                                                                 *
 *                  @imageData(Input)                                                                                               *
 *                                                                                                                                  *
 *                  @imageDataLen(Input) - Length of image data                                                                     *
 *                                                                                                                                  *
 *                  @imageInfo(output) - Contains image information(imagetype, width, height...)
 *
 *  Returns       : Returns appropriate Davinci Error Code                                                                          *
 ************************************************************************************************************************************/
int32_t daVinci3_GetImageInfo(WINDOW_MANAGER_CLIENT_ID clientID,
                                uint8_t *imageData,
                                int32_t imageDataLen,
                                DavinciImageInfo *imageInfo)
{
    int32_t status = ERR_DAVINCI_BADPARAM;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    DBG((CVR_API, MOD_DV3, "daVinci3_GetImageInfo"));
    if((imageData != NULL) && (imageInfo != NULL))
    {
        status = daVinciGLOB_Lock( clientID );
        if ( status == ERR_DAVINCI_OK )
        {
            status = daVinci2D_GetImageInfo(imageData, imageDataLen, imageInfo);
            daVinciGLOB_Unlock();
        }
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_GetImageInfo - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_GetImageInfo,diff_time);
    return status;
}

int32_t daVinci3_NotifyOutputVideoWindowParams(WINDOW_MANAGER_CLIENT_ID clientID, int32_t x, int32_t y, int32_t width, int32_t height)
{
    int32_t status = ERR_DAVINCI_BADPARAM;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    DBG((CVR_API, MOD_DV3, "daVinci3_NotifyOutputVideoWindowParams"));
    status = daVinciGLOB_Lock( clientID );
    if (status == ERR_DAVINCI_OK)
    {
        status = davinci2D_NotifyOutputVideoWindowParams(x, y, width, height);
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_NotifyOutputVideoWindowParams - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_NotifyOutputVideoWindowParams,diff_time);
    return status;
}

int32_t daVinci3_NotifyVideoPlaneStatus(WINDOW_MANAGER_CLIENT_ID clientID, BOOLEAN enabled)
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock(clientID);
    DBG((CVR_API, MOD_DV3, "daVinci3_NotifyVideoPlaneStatus"));
    if (status == ERR_DAVINCI_OK)
    {
        status = davinci2D_NotifyVideoPlaneStatus(enabled);
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_NotifyVideoPlaneStatus - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_NotifyVideoPlaneStatus,diff_time);
    return status;
}
int32_t daVinci3_CreatePlane(WINDOW_MANAGER_CLIENT_ID clientID, DavinciPlaneParams *planeParams, void **planeID)
{
    int32_t  status = 0;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    daVinciGLOB_Lock(clientID);
    DBG((CVR_API, MOD_DV3, "daVinci3_CreatePlane"));
    if (status == ERR_DAVINCI_OK)
    {
        status = DavinciPlane_Create(planeParams, planeID);
        daVinciGLOB_Unlock();
    }
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_CreatePlane,diff_time);
    return status;
}

int32_t daVinci3_DestroyPlane(WINDOW_MANAGER_CLIENT_ID clientID, void *planeID)
{
    int32_t status = 0 ;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    daVinciGLOB_Lock(clientID);
    DBG((CVR_API, MOD_DV3, "daVinci3_DestroyPlane"));
    if (status == ERR_DAVINCI_OK)
    {
        status = DavinciPlane_Destroy(planeID);
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_DestroyPlane - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_DestroyPlane,diff_time);
    return status;
}

int32_t daVinci3_SetVisibility(WINDOW_MANAGER_CLIENT_ID clientID, void *planeID, BOOLEAN visibility)
{
    int32_t status = 0 ;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    daVinciGLOB_Lock(clientID);
    DBG((CVR_API, MOD_DV3, "daVinci3_SetVisibility"));
    if (status == ERR_DAVINCI_OK)
    {
        status = DavinciPlane_SetVisibility(planeID, visibility);
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_SetVisibility - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_SetVisibility,diff_time);
    return status;
}

int32_t daVinci3_SetZOrder(WINDOW_MANAGER_CLIENT_ID clientID, void *planeID, int32_t zOrder)
{
    int32_t status = 0;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    daVinciGLOB_Lock(clientID);
    DBG((CVR_API, MOD_DV3, "daVinci3_SetZOrder"));
    if (status == ERR_DAVINCI_OK)
    {
        status = DavinciPlane_SetZOrder(planeID, zOrder);
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_SetZOrder - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_SetZOrder,diff_time);
    return status;
}

int32_t daVinci3_SetGlobalAlpha(WINDOW_MANAGER_CLIENT_ID clientID, void *planeID, uint8_t globalAlpha)
{
    int32_t status = 0;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    daVinciGLOB_Lock(clientID);
    DBG((CVR_API, MOD_DV3, "daVinci3_SetGlobalAlpha"));
    if (status == ERR_DAVINCI_OK)
    {
        status = DavinciPlane_SetGlobalAlpha(planeID, globalAlpha);
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_SetGlobalAlpha - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_SetGlobalAlpha,diff_time);
    return status;
}
int32_t daVinci3_SetPosition(WINDOW_MANAGER_CLIENT_ID clientID, void *planeID, int16_t x, int16_t y)
{
    int32_t status = 0;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    daVinciGLOB_Lock(clientID);
    DBG((CVR_API, MOD_DV3, "daVinci3_SetPosition"));
    if (status == ERR_DAVINCI_OK)
    {
        status = DavinciPlane_SetPosition(planeID, x, y);
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_SetPosition - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_SetPosition,diff_time);
    return status;
}

int32_t daVinci3_BringToFront(WINDOW_MANAGER_CLIENT_ID clientID, void *planeID,  int32_t *newZOrder)
{
    int32_t status = 0;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    daVinciGLOB_Lock(clientID);
    DBG((CVR_API, MOD_DV3, "daVinci3_BringToFront"));
    if (status == ERR_DAVINCI_OK)
    {
        status = DavinciPlane_BringToFront(planeID, newZOrder);
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_BringToFront - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_BringToFront,diff_time);
    return status;
}

int32_t daVinci3_SendToBack(WINDOW_MANAGER_CLIENT_ID clientID, void *planeID,  int32_t *newZOrder)
{
    int32_t status = 0;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    daVinciGLOB_Lock(clientID);
    DBG((CVR_API, MOD_DV3, "daVinci3_SendToBack"));
    if (status == ERR_DAVINCI_OK)
    {
        status = DavinciPlane_SendToBack(planeID, newZOrder);
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_SendToBack - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_SendToBack,diff_time);
    return status;
}

int32_t daVinci3_SetPlaneColor(WINDOW_MANAGER_CLIENT_ID clientID, void *planeID, uint32_t color)
{
    int32_t status = 0;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    daVinciGLOB_Lock(clientID);
    DBG((CVR_API, MOD_DV3, "daVinci3_SetPlaneColor"));
    if (status == ERR_DAVINCI_OK)
    {
        status = DavinciPlane_SetColor(planeID, color);
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_SetPlaneColor - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_SetPlaneColor,diff_time);
    return status;
}

int32_t daVinci3_MakePlaneFreezable(WINDOW_MANAGER_CLIENT_ID clientID, void *planeID, BOOLEAN enable)
{
    int32_t status = 0;
    status = daVinciGLOB_Lock(clientID);
    DBG((CVR_API, MOD_DV3, "daVinci3_makePlaneFreezable"));
    if (status == ERR_DAVINCI_OK)
    {
        status = DavinciPlane_MakePlaneFreezable(planeID, enable);
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_makePlaneFreezable - status:0x%0X", status));
    return status;
}
int32_t daVinci3_FreezePlane(WINDOW_MANAGER_CLIENT_ID clientID, void *planeID)
{
    int32_t status = 0;
    status = daVinciGLOB_Lock(clientID);
    DBG((CVR_API, MOD_DV3, "daVinci3_FreezePlane"));
    if (status == ERR_DAVINCI_OK)
    {
        status = DavinciPlane_FreezePlane(planeID);
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_FreezePlane - status:0x%0X", status));
    return status;
}
int32_t daVinci3_UnFreezePlane(WINDOW_MANAGER_CLIENT_ID clientID, void *planeID)
{
    int32_t status = 0;
    status = daVinciGLOB_Lock(clientID);
    DBG((CVR_API, MOD_DV3, "daVinci3_UnFreezePlane"));
    if (status == ERR_DAVINCI_OK)
    {
        status = DavinciPlane_UnFreezePlane(planeID);
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_UnFreezePlane - status:0x%0X", status));
    return status;
}
int32_t daVinci3_GetPlaneParameters(WINDOW_MANAGER_CLIENT_ID clientID,void *planeID, DavinciPlaneParams *outPlaneParams)
{
    int32_t status = ERR_DAVINCI_BADPARAM;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    DBG((CVR_API, MOD_DV3, "daVinci3_GetPlaneParameters"));
    status = daVinciGLOB_Lock(clientID);
    if (status == ERR_DAVINCI_OK)
    {
        if (planeID != NULL && outPlaneParams != NULL)
        {
            status = DavinciPlane_GetParameters(planeID, outPlaneParams);
        }
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_GetPlaneParameters - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_GetPlaneParameters,diff_time);
    return status;
}

int32_t daVinci3_GetPlaneIDFromSurfacePlaneName(WINDOW_MANAGER_CLIENT_ID clientID, uint8_t *name, void **planeID)
{
    int32_t status = ERR_DAVINCI_BADPARAM;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    DBG((CVR_API, MOD_DV3, "daVinci3_GetPlaneIDFromSurfacePlaneName"));
    status = daVinciGLOB_Lock(clientID);
    if (status == ERR_DAVINCI_OK)
    {
        if (name != NULL && planeID != NULL)
        {
            *planeID = DavinciPlane_getPlaneIDFromSurfacePlaneName(name);
        }
        else
        {
            status = ERR_DAVINCI_BADPARAM;
        }
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_GetPlaneIDFromSurfacePlaneName - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_GetPlaneIDFromSurfacePlaneName,diff_time);
    return status;
}

int32_t daVinci3_SetPlaneParams(WINDOW_MANAGER_CLIENT_ID clientID, DavinciPlaneParams *planeParams, void *planeID , DAVINCI_PLANEPARAMS_PROP_ID *planeParamId)
{
    int32_t  status = ERR_DAVINCI_BADPARAM;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock(clientID);
    DBG((CVR_API, MOD_DV3, "daVinci3_SetPlaneParams"));
    if (status == ERR_DAVINCI_OK)
    {
        status = DavinciPlane_SetPlaneParams(planeParams, planeID, planeParamId);
        daVinciGLOB_Unlock();
    }
	DBG((CVR_API, MOD_DV3, "daVinci3_SetPlaneParams - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_SetPlaneParams,diff_time);
    return status;
}
/**
 * Decode the provided image asynchronously on to the dynamic canvas.
 *
 * @param   clientID For Caller Identification
 * @param    imageRequestData Pointer containing the request data.
 *
 * @return  A status code.
 *
 * @status  Implemented..
 */
int32_t daVinci3_AsyncImageDecodeOnCanvas(WINDOW_MANAGER_CLIENT_ID clientID,
                                hDavinciAsyncImageDecodeData imageRequestData,
                                uint32_t *requestID)
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_AsyncImageDecodeOnCanvas"));

    if (status != ERR_DAVINCI_OK)
        return ERR_DAVINCI_FAILED;

    status = asyncImageDecoder_decode((AsyncImageRequestData*)imageRequestData,
                                       requestID);

    daVinciGLOB_Unlock();

    DBG((CVR_API, MOD_DV3, "daVinci3_AsyncImageDecodeOnCanvas - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_AsyncImageDecodeOnCanvas,diff_time);
    return status;
}

/**
 * Cancel the decode operation.
 *
 * @param   clientID For Caller Identification
 * @param   requestId unique identifier for the async imade decode request.
 *
 * @return  A status code.
 *
 * @status  Implemented.
 */
int32_t daVinci3_AsyncImageDecodeCancel(WINDOW_MANAGER_CLIENT_ID clientID,
                                       uint32_t requestID)
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_AsyncImageDecodeCancel"));

    if (status != ERR_DAVINCI_OK)
        return ERR_DAVINCI_FAILED;

    status = asyncImageDecoder_cancel(requestID);

    daVinciGLOB_Unlock();

    DBG((CVR_API, MOD_DV3, "daVinci3_AsyncImageDecodeCancel - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_AsyncImageDecodeCancel,diff_time);
    return status;
}

int32_t daVinci3_SetTextAttributes(WINDOW_MANAGER_CLIENT_ID clientID, hDavinciCanvas canvas, TextAttributesArgs* textAttributes)
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_SetTextAttributes"));
    if (status == ERR_DAVINCI_OK)
    {
        davinci2D_SetTextAttributes((DavinciCanvas *)canvas, textAttributes);
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_SetTextAttributes - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_SetTextAttributes,diff_time);
    return status;
}


/******************************************************************************************
 *  Function Name : daVinci3_BeginBatchBlit                                               *
 *  Description   : This API is used to begin the batch blit                              *
 *  Parameters    : @clientID - For Caller Identification                                 *
 *  Returns       : Returns appropriate Davinci Error Code                                *
 ******************************************************************************************/

int32_t daVinci3_BeginBatchBlit (WINDOW_MANAGER_CLIENT_ID clientID)
{
    int32_t status = ERR_DAVINCI_BADPARAM;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    DBG((CVR_API, MOD_DV3, "daVinci3_BeginBatchBlit"));

    status = daVinciGLOB_Lock(clientID);
    if (status == ERR_DAVINCI_OK)
    {
        status = daVinci2D_BeginBatchBlit();
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_BeginBatchBlit - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_BeginBatchBlit,diff_time);
    return status;
}

/********************************************************************************************
 *  Function Name : APIDavinci_EndBatchBlit                                                 *
 *  Description   : This API is used to end the batch blitand render the list               *
 *  Parameters    : @clientID - For Caller Identification                                   *
 *  Returns       : Returns appropriate Davinci Error Code                                  *
 ********************************************************************************************/

int32_t daVinci3_EndBatchBlit (WINDOW_MANAGER_CLIENT_ID clientID)
{
    int32_t status = ERR_DAVINCI_BADPARAM;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    DBG((CVR_API, MOD_DV3, "daVinci3_EndBatchBlit"));

    status = daVinciGLOB_Lock(clientID);
    if (status == ERR_DAVINCI_OK)
    {
        status = daVinci2D_EndBatchBlit();
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_EndBatchBlit - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_EndBatchBlit,diff_time);
    return status;
}

#ifdef ENABLE_GRAPHICS_PROFILING
void daVinci3_EnableGraphicsProfiling(void)
{
    int32_t status = ERR_DAVINCI_OK;
    WINDOW_MANAGER_CLIENT_ID clientID = 1;
    DBG((CVR_API, MOD_DV3, "daVinci3_EnableGraphicsProfiling"));
    status = daVinciGLOB_Lock( clientID );
    if (status == ERR_DAVINCI_OK)
    {
       daVinci2D_EnableGraphicsProfiling();
       daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_EnableGraphicsProfiling"));
}

void daVinci3_DisableGraphicsProfiling(void)
{
    int32_t status = ERR_DAVINCI_OK;
    WINDOW_MANAGER_CLIENT_ID clientID = 1;
    DBG((CVR_API, MOD_DV3, "daVinci3_DisableGraphicsProfiling"));
    status = daVinciGLOB_Lock( clientID );
    if (status == ERR_DAVINCI_OK)
    {
    daVinci2D_DisableGraphicsProfiling();
       daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_DisableGraphicsProfiling"));
}

void daVinci3_PrintGraphicsProfilingData(void)
{
    int32_t status = ERR_DAVINCI_OK;
    WINDOW_MANAGER_CLIENT_ID clientID = 1;
    DBG((CVR_API, MOD_DV3, "daVinci3_PrintGraphicsProfilingData"));
    status = daVinciGLOB_Lock( clientID );
    if (status == ERR_DAVINCI_OK)
    {
    daVinci2D_PrintGraphicsProfilingData();
       daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_PrintGraphicsProfilingData"));
}

void daVinci3_ClearGraphicsProfilingData(void)
{
    int32_t status = ERR_DAVINCI_OK;
    WINDOW_MANAGER_CLIENT_ID clientID = 1;
    DBG((CVR_API, MOD_DV3, "daVinci3_ClearGraphicsProfilingData"));
    status = daVinciGLOB_Lock( clientID );
    if (status == ERR_DAVINCI_OK)
    {
    daVinci2D_ClearGraphicsProfilingData();
       daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_ClearGraphicsProfilingData"));
}
#endif

int32_t daVinci3_BlitOnStillplane(WINDOW_MANAGER_CLIENT_ID clientID, hDavinciCanvas canvas, int32_t sX, int32_t sY, int32_t sW, int32_t sH, int32_t dX, int32_t dY, int32_t dW, int32_t dH, int32_t globalAlpha)
{
    int32_t status;
    status = daVinciGLOB_Lock(clientID);
    if (status != ERR_DAVINCI_OK)
        return status;

    status = daVinci2D_BlitOnStillPlane(canvas, sX, sY, sW, sH, dX, dY, dW, dH, globalAlpha);

    if (status != 0)
    {
		DBG((CVR_ERR, MOD_DV3, "FAILED daVinci2D_BlitOnStillPlane: status:%d\n sX:%d, sY:%d, sW:%d, sH:%d, dX:%d, dY:%d, dW:%d, dH:%d",status, sX, sY, sW, sH, dX, dY, dW, dH));
    }

    daVinciGLOB_Unlock();

    return status;
}
int32_t daVinci3_SetStillPlaneZOrder(WINDOW_MANAGER_CLIENT_ID clientID, STILLPLANE_ZORDER zOrder)
{
    return daVinci2D_SetStillPlaneZOrder(zOrder);
}

/*******************************************************************************
 *  Function Name : daVinci3_GetGraphicsMemory                                                                  *
 *                                                                                                                                       *
 *  Description      : This API shall be used to get the start address of the netfront partition in     *
 *                          contig* mem.                                                                                          *
 *  Parameters     : @clientID -  For Caller Identification                                                          *
 *                          @memClientID(Input)  - This enum value will indicate the  specific client.     *
 *                          @pGraphicsMem(Output) -Pointer containing the start address  of the          *
 *                              netfront partition from contig mem.In case if  allocation fails or if the size *
 *                              is not defined by the  project it will be returned as NULL and the STATUS  *
 *                              will be not ok.                                                                                     *
 *                                                                                                                                       *
 *  Returns       : Returns appropriate Davinci Error Code                                                        *
 *                                                                                                                                       *
 ******************************************************************************/
int32_t daVinci3_GetGraphicsMemory(WINDOW_MANAGER_CLIENT_ID clientID,
                                  DavinciGraphicsMemoryClient memClientID,
                                  DavinciGraphicsMemory* pGraphicsMem)
{
    int32_t status = ERR_DAVINCI_BADPARAM;
    DBG((CVR_API, MOD_DV3, "daVinci3_GetGraphicsMemory ENTRY "));

    status = daVinciGLOB_Lock(clientID);
    if (status == ERR_DAVINCI_OK)
    {
        status = daVinci2D_GetGraphicsMemory(memClientID, pGraphicsMem);
        daVinciGLOB_Unlock();
    }

    DBG((CVR_API, MOD_DV3, "daVinci3_GetGraphicsMemory - EXIT with status:0x%x", status));
    return status;
}

int32_t daVinci3_InvalidateOSD (WINDOW_MANAGER_CLIENT_ID clientID)
{
    int32_t status = ERR_DAVINCI_BADPARAM;
    DBG((CVR_API, MOD_DV3, "daVinci3_InvalidateOSD ENTRY"));

    status = daVinciGLOB_Lock(clientID);
    if (status == ERR_DAVINCI_OK)
    {
       status =  daVinci2D_InvalidateOSD();
       daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_InvalidateOSD - EXIT status:0x%X", status));
    return status;
}

int32_t daVinci3_GetTextAttributes(WINDOW_MANAGER_CLIENT_ID clientID, hDavinciCanvas canvas, TextAttributesArgs* textAttributes)
{
	int32_t status = daVinciGLOB_Lock(clientID);
	PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
	PROFILING_GET_START_TIME(prev_time);
	DBG((CVR_API, MOD_DV3, "daVinci3_GetTextAttributes"));
	if (status == ERR_DAVINCI_OK)
	{
		davinci2D_GetTextAttributes((DavinciCanvas *)canvas, textAttributes);
		daVinciGLOB_Unlock();
	}
	DBG((CVR_API, MOD_DV3, "daVinci3_GetTextAttributes - status:0x%0X", status));
	PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
	PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_GetTextAttributes,diff_time);
	return status;
}

#if defined(WIN32) || defined(MHDK_STBS)
int32_t daVinci3_GetCanvasScanLineAsABGR(WINDOW_MANAGER_CLIENT_ID clientID,hDavinciCanvas canvas, uint32_t lineNo, uint32_t *abgrScanLine)
{
    int32_t status = ERR_DAVINCI_BADPARAM;
    DBG((CVR_API, MOD_DV3, "daVinci3_GetCanvasScanLineAsABGR ENTRY"));

    status = daVinciGLOB_Lock(clientID);
    if (status == ERR_DAVINCI_OK)
    {
       status =  davinci2D_GetCanvasScanLineAsABGR((DavinciCanvas *)canvas,lineNo,abgrScanLine);
       daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_GetCanvasScanLineAsABGR - EXIT status:0x%X", status));
    return status;

}
#endif

int32_t daVinci3_DecodeImageOnClientBuffer( WINDOW_MANAGER_CLIENT_ID clientID, hDavinciImageDataParam imageParams)
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    status = daVinciGLOB_Lock( clientID );
    DBG((CVR_API, MOD_DV3, "daVinci3_DecodeImageOnClientBuffer"));
    if( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_DecodeImageOnClientBuffer(imageParams);
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_DecodeImageOnClientBuffer - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_DecodeImageOnClientBuffer,diff_time);
    return status;
}

int32_t daVinci3_GetCanvasType(   WINDOW_MANAGER_CLIENT_ID clientID,
                            hDavinciCanvas canvas, UBYTE** canvasType)
{
	int32_t status = ERR_DAVINCI_BADPARAM;
	DBG((CVR_API, MOD_DV3, "daVinci3_GetCanvasType ENTRY"));

	status = daVinciGLOB_Lock(clientID);
	if (status == ERR_DAVINCI_OK)
	{
		status = davinci2D_GetCanvasType((DavinciCanvas *)canvas, canvasType);
		daVinciGLOB_Unlock();
	}
	DBG((CVR_API, MOD_DV3, "daVinci3_GetCanvasType - EXIT status:0x%X", status));
	return status;
}

int32_t daVinci3_GetCanvasName(   WINDOW_MANAGER_CLIENT_ID clientID,
                            hDavinciCanvas canvas, UBYTE** canvasName)
{
	int32_t status = ERR_DAVINCI_BADPARAM;
	DBG((CVR_API, MOD_DV3, "daVinci3_GetCanvasName ENTRY"));

	status = daVinciGLOB_Lock(clientID);
	if (status == ERR_DAVINCI_OK)
	{
		status = davinci2D_GetCanvasName((DavinciCanvas *)canvas, canvasName);
		daVinciGLOB_Unlock();
	}
	DBG((CVR_API, MOD_DV3, "daVinci3_GetCanvasName - EXIT status:0x%X", status));
	return status;
}

int32_t daVinci3_GetCanvasPosition(   WINDOW_MANAGER_CLIENT_ID clientID,
                                            hDavinciCanvas canvas, int32_t *xcoord, int32_t *ycoord )
{
    int32_t status = ERR_DAVINCI_BADPARAM;
    DBG((CVR_API, MOD_DV3, "daVinci3_GetCanvasPosition"));
    status = daVinciGLOB_Lock( clientID );
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_GetCanvasPosition( (DavinciCanvas *)canvas, xcoord, ycoord );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_GetCanvasPosition - status:0x%0X", status));
    return status;
}
int32_t daVinci3_SetSDOutputArea(WINDOW_MANAGER_CLIENT_ID clientID, uint16_t  x, uint16_t y, uint16_t width, uint16_t height)
{
    int32_t status = ERR_DAVINCI_OK;

    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);

    DBG((CVR_API, MOD_DV3, "daVinci3_SetSDOutputArea [X Y W H] [%d %d %d %d]",
           x, y, width, height));

    status = daVinciGLOB_Lock( clientID );
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_SetSDOutputArea(x, y, width, height);
        daVinciGLOB_Unlock();
    }

    DBG((CVR_API, MOD_DV3, "daVinci3_SetSDOutputArea - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_SetSDOutputArea,diff_time);

    return status;
}

int32_t  daVinci3_SetFingerprintSafeArea(WINDOW_MANAGER_CLIENT_ID clientID, FingerprintSafeArea *safeArea)
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    DBG((CVR_API, MOD_DV3, "daVinci3_SetFingerprintSafeArea"));

    status = daVinciGLOB_Lock(clientID);
    if (status == ERR_DAVINCI_OK)
    {
#ifdef GRAPHICS_NATIVE_FP
        status = daVinciFingerPrintSetSafeArea(safeArea);
#endif
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_SetFingerprintSafeArea - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_SetFingerprintSafeArea,diff_time);
    return status;
}

int32_t daVinci3_GetFontID(WINDOW_MANAGER_CLIENT_ID clientID, hDavinciFont fontReference, int32_t* fontID )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    DBG((CVR_API, MOD_DV3, "daVinci3_GetFontID"));
    status = daVinciGLOB_Lock(clientID);
    if (status == ERR_DAVINCI_OK)
    {
        status = daVinciFM_getFontId( ((DavinciFont *)fontReference)->nativeFont, fontID);
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_GetFontID - fontID:0x%0X", fontID));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_GetFontID,diff_time);
    return status;
}

int32_t daVinci3_GetMultiFontStringDimension(   WINDOW_MANAGER_CLIENT_ID clientID,
                                    hDavinciMultifontInfo multifontInfo, uint16_t *string, int32_t *width, int32_t *height )
{
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    DBG((CVR_API, MOD_DV3, "daVinci3_GetMultiFontStringDimension"));
    status = daVinciGLOB_Lock( clientID );
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_GetMultiFontStringDimension( (DavinciMultifontInfo*)multifontInfo, string, width, height );
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_GetMultiFontStringDimension - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_MultiFontStringDimension,diff_time);
    return status;
}

int32_t daVinci3_SetUnicodeRange(WINDOW_MANAGER_CLIENT_ID clientID,
                            hDavinciCanvas canvas, DavinciFontUnicodeRangeInfo* unicodeRangeInfo)
{
    int32_t status = ERR_DAVINCI_BADPARAM;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    DBG((CVR_API, MOD_DV3, "daVinci3_SetUnicodeRange"));
    status = daVinciGLOB_Lock(clientID);
    if (status == ERR_DAVINCI_OK)
    {
        status = daVinci2D_SetUnicodeRange( (DavinciCanvas *)canvas, unicodeRangeInfo);
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_SetUnicodeRange - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_SetUnicodeRange,diff_time);
    return status;
}

#ifdef DV3_IMAGE_LOGGER
int32_t daVinci3_CaptureOSD(WINDOW_MANAGER_CLIENT_ID clientID, uint8_t *fileName, int16_t x, int16_t y, int16_t width, int16_t height)
{
    int32_t status = ERR_DAVINCI_OK;
    DBG((CVR_API, MOD_DV3, "daVinci3_CaptureOSD"));
    status = daVinciGLOB_Lock( clientID );
    if ( status == ERR_DAVINCI_OK )
    {
        status = ImageLogger_CaptureImageFromBackBuffer(fileName, x, y, width, height);
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_CaptureOSD - status:0x%0X", status));
    return status;
}

int32_t daVinci3_CompareImage(WINDOW_MANAGER_CLIENT_ID clientID, uint8_t *fileName, int16_t x, int16_t y, int16_t width, int16_t height,
                                      uint16_t tolerance, BOOLEAN *compareStatus)
{
    int32_t status = ERR_DAVINCI_OK;
    DBG((CVR_API, MOD_DV3, "daVinci3_CompareImage"));
    status = daVinciGLOB_Lock( clientID );
    if ( status == ERR_DAVINCI_OK )
    {
        status = ImageLogger_CompareImage(fileName, x, y, width, height, tolerance, compareStatus);
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_CompareImage - status:0x%0X", status));
    return status;
}

#endif

int32_t daVinci3_LinkFont(WINDOW_MANAGER_CLIENT_ID clientID, hDavinciFontFile font)
{
    int32_t status = ERR_DAVINCI_BADPARAM;

    DBG((CVR_API, MOD_DV3, "daVinci3_LinkFont"));

    status = daVinciGLOB_Lock( clientID );

    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinciFM_LinkUnlinkFont((FontTag)font, FALSE);
        daVinciGLOB_Unlock();
    }

    DBG((CVR_API, MOD_DV3, "daVinci3_LinkFont - status:0x%0X", status));
    return status;
}

int32_t daVinci3_UnLinkFont(WINDOW_MANAGER_CLIENT_ID clientID, hDavinciFontFile font)
{
    int32_t status = ERR_DAVINCI_BADPARAM;

    DBG((CVR_API, MOD_DV3, "daVinci3_UnLinkFont"));

    status = daVinciGLOB_Lock( clientID );

    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinciFM_LinkUnlinkFont((FontTag)font, TRUE);
        daVinciGLOB_Unlock();
    }

    DBG((CVR_API, MOD_DV3, "daVinci3_UnLinkFont - status:0x%0X", status));
    return status;
}

int32_t daVinci3_UpdateFontScriptList(WINDOW_MANAGER_CLIENT_ID clientID, hFontNameList fontNames)
{
    int32_t status = ERR_DAVINCI_BADPARAM;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    DBG((CVR_API, MOD_DV3, "daVinci3_UpdateFontScriptList"));
    status = daVinciGLOB_Lock(clientID);
    if (status == ERR_DAVINCI_OK)
    {
        status = daVinciFM_UpdateFontScriptList((FONT_NAME_LIST * )fontNames);
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_UpdateFontScriptList - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_mapScripts,diff_time);
    return status;
}
/*****************************************************************************
 *  Function Name : daVinci3_SetSDSafeAreaPercentage             *
 *                                                                           *
 *  Description   : This API shall be used to set the SD safe area with the given*
 *                          safe area percentage.                           *
 *  Parameters    : @sdSafeAreaPercentage                                      *
 *                                                                           *
 *  Returns       : Returns appropriate Davinci Error Code                   *
 *                                                                           *
 ******************************************************************************/
int32_t daVinci3_SetSDSafeAreaPercentage(WINDOW_MANAGER_CLIENT_ID clientID, uint16_t sdSafeAreaPercentage)
{
    int32_t status = ERR_DAVINCI_BADPARAM;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    DBG((CVR_API, MOD_DV3, "daVinci3_SetSDSafeAreaPercentage"));
    status = daVinciGLOB_Lock(clientID);
    if (status == ERR_DAVINCI_OK)
    {
        status = daVinci2D_SetSDSafeAreaPercentage(sdSafeAreaPercentage);
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_SetSDSafeAreaPercentage - status:0x%0X, sdSafeAreaPercentage %d", status, sdSafeAreaPercentage));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_SetHDSafeArea,diff_time);
    return status;
}
/*****************************************************************************
 *  Function Name : daVinci3_GetSDSafeAreaPercentage             *
 *                                                                           *
 *  Description   : This API shall be used to get the SD safe area percentage.                           *
 *  Parameters    : @sdSafeAreaPercentage                                      *
 *                                                                           *
 *  Returns       : Returns appropriate Davinci Error Code                   *
 *                                                                           *
 ******************************************************************************/
int32_t daVinci3_GetSDSafeAreaPercentage(WINDOW_MANAGER_CLIENT_ID clientID, uint16_t *sdSafeAreaPercentage)
{
    int32_t status = ERR_DAVINCI_BADPARAM;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    DBG((CVR_API, MOD_DV3, "daVinci3_GetSDSafeAreaPercentage"));
    status = daVinciGLOB_Lock(clientID);
    if (status == ERR_DAVINCI_OK && sdSafeAreaPercentage != NULL)
    {
        status = daVinci2D_GetSDSafeAreaPercentage(sdSafeAreaPercentage);
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_GetSDSafeAreaPercentage - status:0x%0X, hdSafeAreaPercentage %d", status, sdSafeAreaPercentage));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_SetHDSafeArea,diff_time);
    return status;
}
/*****************************************************************************
 *  Function Name : daVinci3_SetHDSafeAreaPercentage             *
 *                                                                           *
 *  Description   : This API shall be used to set the HD safe area with the given*
 *                          safe area percentage.                           *
 *......................HDMI does not have safe area concept, but some Tv`s are cropping display area.*
 *......................so this provision gives user to set his desired safe area through user setting...*
 *  Parameters    : @hdSafeAreaPercentage                                      *
 *                                                                           *
 *  Returns       : Returns appropriate Davinci Error Code                   *
 *                                                                           *
 ******************************************************************************/
int32_t daVinci3_SetHDSafeAreaPercentage(WINDOW_MANAGER_CLIENT_ID clientID, uint16_t  hdSafeAreaPercentage)
{
    int32_t status = ERR_DAVINCI_BADPARAM;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    DBG((CVR_API, MOD_DV3, "daVinci3_SetHDSafeAreaPercentage"));
    status = daVinciGLOB_Lock(clientID);
    if (status == ERR_DAVINCI_OK)
    {
        status = daVinci2D_SetHDSafeAreaPercentage(hdSafeAreaPercentage);
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_SetHDSafeAreaPercentage - status:0x%0X, hdSafeAreaPercentage %d", status, hdSafeAreaPercentage));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_SetHDSafeArea,diff_time);
    return status;
}
/*****************************************************************************
 *  Function Name : daVinci3_GetHDSafeAreaPercentage             *
 *                                                                           *
 *  Description   : This API shall be used to get the HD safe area percentage.                           *
 *......................HDMI does not have safe area concept, but some Tv`s are cropping display area.*
 *......................so this provision gives user to set his desired safe area through user setting...*
 *  Parameters    : @hdSafeAreaPercentage                                      *
 *                                                                           *
 *  Returns       : Returns appropriate Davinci Error Code                   *
 *                                                                           *
 ******************************************************************************/
int32_t daVinci3_GetHDSafeAreaPercentage(WINDOW_MANAGER_CLIENT_ID clientID, uint16_t *hdSafeAreaPercentage)
{
    int32_t status = ERR_DAVINCI_BADPARAM;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    DBG((CVR_API, MOD_DV3, "daVinci3_GetHDSafeAreaPercentage"));
    status = daVinciGLOB_Lock(clientID);
    if (status == ERR_DAVINCI_OK && hdSafeAreaPercentage != NULL)
    {
        status = daVinci2D_GetHDSafeAreaPercentage(hdSafeAreaPercentage);
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_GetHDSafeAreaPercentage - status:0x%0X, hdSafeAreaPercentage %d", status, hdSafeAreaPercentage));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_SetHDSafeArea,diff_time);
    return status;
}

/*****************************************************************************
 *  Function Name : daVinci3_HDOSDFlip                                     *
 *  Description   : This API shall be used to post HD OSD flip event to Graphics refresh task   *
 *  Parameters    : @enable -  signifies whether to enable or disable flip                         *
 *  Returns       : Returns appropriate Davinci Error Code                   *
 ******************************************************************************/
int32_t daVinci3_HDOSDFlip(WINDOW_MANAGER_CLIENT_ID clientID, uint8_t enable)
{
    int32_t status = ERR_DAVINCI_BADPARAM;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    DBG((CVR_API, MOD_DV3, "daVinci3_HDOSDFlip"));
    status = daVinciGLOB_Lock(clientID);
    if (status == ERR_DAVINCI_OK )
    {
        status = daVinci2D_HDOSDFlip(enable);
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_HDOSDFlip - status:0x%0X, enable %d", status, enable));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_HDOSDFlip,diff_time);
    return status;
}
