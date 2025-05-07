/* ******************************************************************************************
*  Copyright (c) 2011  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
**********************************************************************************************
*
*  File Name       : cdi_hd.c
*  Description     : Hardware adoptation layer based on CDI Spec, Issue 10
*  Author          : MHC-Graphics@nds.com
*  Module/Component: Graphics
*  Date            : 28-05-2011
*********************************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:     $$Author:     $$Date:    $
*
********************************************************************************************** */
#include <stdio.h>	/*sprintf*/
#include <string.h>	/*memset*/
#include <sys/mman.h>	/*for munmap */
#include <unistd.h>
#include <ucos.h>	/*OSQ*/
#include <errno.h>
#include <common.h>
#include <fcntl.h>
#include <poll.h>
#include <decoderstreamformat.h>
#include <iframedecoder.h>
#include <viewport.h>
#include <blitter.h>
#include"type.h"
#include "hditype.h"
#include "hdiosd.h" /* OSD_FORMATS */
#include "apitype.h"
#include "apievent.h"	/* EV_DRAW_STILL_PICTURE_STATUS */
#include "apigui.h" /*  (warning fix) define font styles before including davincifm.h, where the same styles are redefined. We need to do this circus, because we included core header files from Graphics headerfiles (ex. davinci2d.h) */
#include "davinci2d.h"
#include "davincifm.h"
#include "davinciheap.h"
#include "davincidebug.h"
#include "cdi_config.h"
#include "cdi.h"
#include "davinci_iframedecoder.h"
#include "dal_init.h"
#include "dal_surface.h"
#include "cdi_blender.h"
#include "davinciglob.h"
#include "genutil.h"
#include "gfx_core.h"	/*CORE_SetScreenDimension*/
#include "drvvideoout.h" /*For HDI2CDIEnableOSD*/
#include "davinciintraheader.h"
#include "coretask.h"
#ifdef GRAPHICS_IFRAME_CACHE_USED
#include "iframecachemgr.h"
#include "davinciheapcache.h"
#endif

#ifdef REFRESHTASK_ASYN_IFRAME_DECODE
#include "stillplane.h" /*Asynchronous iframe decoding */
#endif
#include "apigui32.h"
#include "graphicobject.h"
#include "covertfp.h"
#include "cdi_blitter.h"	/* cdi_animagik.h*/
#include "osdrenderingmode.h"	/* cdi_animagik.h*/
#ifdef FEATURE_ANIMAGIK
#include "axtype.h" /*apiaxsys.h*/
#include "davincianimagik.h"
#include "cdi_animagik.h"
#endif /* FEATURE_ANIMAGIK */
#include "davinci_surface.h"
#include "cdi_surface.h"
#include "cdi_viewport.h"
#include "cdi_init.h"
#include "davinci_compositor.h"
#include "davinci_iframesurface.h"
#include "plane.h"
#include "dal_plane.h"

#ifdef ENABLE_DV3_OPENGL_MODE
#include "egladapter.h"
#endif

extern WINDOW_MANAGER_CLIENT_ID LGClientID;
extern OS_EVENT *APP_EV_QUEUE;

#ifdef GRAPHICS_IFRAME_CACHE_USED
extern int32_t stillplaneReconfigure(int32_t width, int32_t height);
#endif


/* | Colours | Dibits per Pixel | HDI Bytes per Pixel | Broadcom CDI Surface |
 * |         |(1 dibit = 2 bits)|                     | - Bytes per Pixel    |
 * |---------|------------------|---------------------|----------------------|
 * |       4 |                1 |                0.25 |                   1  |
 * |      16 |                2 |                0.5  |                   1  |
 * |     256 |                4 |                1    |                   1  |
 * |  ARGB32 |               16 |                4    |                   4  |
 */

/*****************************************************************************************/
/****************************************MACROS*******************************************/

/* Define this to enable Refresh Task Debugs
#undef GRAPHICS_ENABLE_REFRESH_TASK_DEBUG
*/

#define CDI_INVALID_DEVICE  (-1)
#ifdef GRAPHICS_ENABLE_REFRESH_TASK_DEBUG
#define REFRESH_TASK_DEBUG(x)  printf x
#else
#define REFRESH_TASK_DEBUG(x)
#endif /*GRAPHICS_ENABLE_REFRESH_TASK_DEBUG*/

#define MfAX_NUM_VIEWPORT (4)

#define IS_INPUT_RESOLUTION_SD \
            ((f_input_resolution == GRAPHICS_RESOLUTION_SD_NTSC || \
              f_input_resolution == GRAPHICS_RESOLUTION_SD_PAL) ? 1:0)

#define IS_INPUT_RESOLUTION_HD \
            ((f_input_resolution == GRAPHICS_RESOLUTION_HD_720p || \
              f_input_resolution == GRAPHICS_RESOLUTION_HD_1080i) ? 1:0)

static uint32_t pixel_format_lookup[DAVINCI_MAX_PIXEL_FORMAT] = {0,
        PIXEL_FORMAT_CLUT_8,
        PIXEL_FORMAT_ARGB_8888_PACKED,
        PIXEL_FORMAT_AYUV_8888_PACKED,
        PIXEL_FORMAT_AYCbCr_8888_PACKED,
        PIXEL_FORMAT_Y4UV2_PLANAR,
        PIXEL_FORMAT_ARGB_4444_PACKED,
        PIXEL_FORMAT_RGB_565_PACKED,
        PIXEL_FORMAT_CbY0CrY1_8888,
        PIXEL_FORMAT_YUV_888 ,
        PIXEL_FORMAT_RGB_888,
        PIXEL_FORMAT_YCbCr_888,
        PIXEL_FORMAT_YUV420_MB,
        PIXEL_FORMAT_YUV422_MB,
        PIXEL_FORMAT_BGR888,
        PIXEL_FORMAT_ARGB_8888_PACKED_PREMULT,
        PIXEL_FORMAT_ARGB_4444_PACKED_PREMULT,
        0xFFFFFFFF,
    };

#define PIXEL_FORMAT_DAVINCI_2_CDI( _X_)  ((_X_) >= DAVINCI_MAX_PIXEL_FORMAT ? -1 : pixel_format_lookup[_X_])

/**********************************MACROS END******************************************/

/*************************************STRUCTURES******************************************/
/*********************************GLOBAL VARIABLES****************************************/
static OSDVIEWPORT f_OSDViewports[MAX_NUM_VIEWPORTS] = {{0}};
static uint32_t f_davinci_cmm_partition_size = 0;
static uint32_t f_davinci_netfront_cmm_partition_size = 0;
static uint32_t f_davinci_watermark_cmm_partition_size = 0;
static DavinciRect f_videoWindowRect = {0};
static uint16_t f_davinci_input_screen_width = 0;
static uint16_t f_davinci_input_screen_height = 0;
static uint16_t f_cdi_surface_hd_width = 0;
static uint16_t f_cdi_surface_hd_height = 0;
static uint16_t f_cdi_viewport_hd_output_window_width = VIEWPORT_GFX_PRIMARY_HD_WIDTH;
static uint16_t f_cdi_viewport_hd_output_window_height = VIEWPORT_GFX_PRIMARY_HD_HEIGHT;

static uint32_t f_input_resolution = 0;
static uint32_t f_output_resolution = 0;
static BOOLEAN f_isHDOSDConfigured = TRUE;
static BOOLEAN f_isSDOSDConfigured = TRUE;
static BOOLEAN f_video_window_set = FALSE;
static BOOLEAN f_video_plane_enabled = FALSE;
OS_EVENT *OSD_EV_QUEUE = NULL;

// Enumeration defined to identify surface, viewport etc.. resolution parameters.
typedef enum _cdi_device_attributes
{
    DAVINCI_INPUT_SCREEN_WIDTH,
    DAVINCI_INPUT_SCREEN_HEIGHT,
    CDI_SURFACE_HD_WIDTH,
    CDI_SURFACE_HD_HEIGHT,
    CDI_VIEWPORT_HD_OUTPUT_WINDOW_WIDTH,
    CDI_VIEWPORT_HD_OUTPUT_WINDOW_HEIGHT
}CDI_DEVICE_ATTRIBUTES;

static void clearPrimaryHDOutputSurface(void);
static void clearBackBuffer(void);
static void clearPrimarySDOutputSurface(void);
static int32_t CdiSetOSDInputOutputwindow(int viewport_fd, DavinciRect *inputViewportWindow, DavinciRect *outputViewportWindow);
static int32_t CdiReconfigureHDOutputSurface(uint16_t width, uint16_t height, uint16_t act_output_scrn_width, uint16_t act_output_scrn_height, uint32_t resolution);

static int32_t CdiChangeInputResolution(uint32_t resolution,uint16_t screen_width,uint16_t screen_height);
void SetIframedecoded(BOOLEAN decoded);
extern int32_t ReConfigureCDISurface(USHORT width,USHORT height) ;
static int32_t CDIClearOSDBuffer(OperationArea opArea, BlitterBufferEx *dstBuffer);

static int32_t OSDViewport_getHDViewportScalingCapabilities(uint16_t* horizontalUpScaleFactor,uint16_t* verticalUpScaleFactor);

// Update resolution parameter width and height value for the selected resolution enum.
static void setCdiDeviceAttributes(CDI_DEVICE_ATTRIBUTES key, uint16_t value)
{
    DBG((CVR_API, MOD_DAL, "ENTRY:setCdiDeviceAttributes CDI_DEVICE_ATTRIBUTES[%d], Value[%d]",key, value));
    switch(key)
    {
        /********************* Davinci Input *********************/
        case DAVINCI_INPUT_SCREEN_WIDTH:
            f_davinci_input_screen_width = value;
        break;

        case DAVINCI_INPUT_SCREEN_HEIGHT:
            f_davinci_input_screen_height = value;
        break;

        /********************* CDI Surface *********************/
        case CDI_SURFACE_HD_WIDTH:
            f_cdi_surface_hd_width = value;
        break;

        case CDI_SURFACE_HD_HEIGHT:
            f_cdi_surface_hd_height = value;
        break;

        /********************* CDI Viewport *********************/
        case CDI_VIEWPORT_HD_OUTPUT_WINDOW_WIDTH:
            f_cdi_viewport_hd_output_window_width = value;
        break;

        case CDI_VIEWPORT_HD_OUTPUT_WINDOW_HEIGHT:
            f_cdi_viewport_hd_output_window_height = value;
        break;

        default:
            DBG((CVR_ERR, MOD_DAL, "setCdiDeviceAttributes wrong CDI_DEVICE_ATTRIBUTES enumeration[%d]", key));
        break;
    }
    DBG((CVR_API, MOD_DAL, "EXIT:setCdiDeviceAttributes"));
}

// Get resolution parameter width and height value for the selected resolution enum.
static uint16_t getCdiDeviceAttributes(CDI_DEVICE_ATTRIBUTES key)
{
    DBG((CVR_API, MOD_DAL, "ENTRY:getCdiDeviceAttributes Dimension[%d]",key));
    uint16_t value = 0;
    switch(key)
    {
        /********************* Davinci Input *********************/
        case DAVINCI_INPUT_SCREEN_WIDTH:
            value = f_davinci_input_screen_width;
        break;

        case DAVINCI_INPUT_SCREEN_HEIGHT:
            value = f_davinci_input_screen_height;
        break;

        /********************* CDI Surface *********************/
        case CDI_SURFACE_HD_WIDTH:
            value = f_cdi_surface_hd_width;
        break;

        case CDI_SURFACE_HD_HEIGHT:
            value = f_cdi_surface_hd_height;
        break;

        /********************* CDI Viewport *********************/
        case CDI_VIEWPORT_HD_OUTPUT_WINDOW_WIDTH:
            value = f_cdi_viewport_hd_output_window_width;
        break;

        case CDI_VIEWPORT_HD_OUTPUT_WINDOW_HEIGHT:
            value = f_cdi_viewport_hd_output_window_height;
        break;

        default:
            DBG((CVR_ERR, MOD_DAL, "getCdiDeviceAttributes wrong CDI_DEVICE_ATTRIBUTES enumeration[%d]", key));
        break;
    }
    DBG((CVR_API, MOD_DAL, "EXIT:getCdiDeviceAttributes Value[%d]", value));
    return value;
}


static uint16_t roundDiv(uint16_t dividend, uint16_t divisor)
{
    uint16_t val = 0;
    if(divisor > 0)
    {
        val = ((dividend % divisor) == 0 ? dividend/divisor : (dividend/divisor)+1);
        DBG((CVR_MJR, MOD_DAL, "dividend[%d] divisor[%d] val[%d]", dividend, divisor, val));
    }
    return val;
}

OS_EVENT* getPointerToOSDEventQueue(void)
{
    return OSD_EV_QUEUE;
}

uint32_t getInputResolution(void)
{
    return f_input_resolution;
}

uint32_t getOutputResolution(void)
{
    return f_output_resolution;
}

BOOLEAN isInputResolutionSD(void)
{
    return (BOOLEAN)IS_INPUT_RESOLUTION_SD;
}
BOOLEAN isInputResolutionHD(void)
{
    return (BOOLEAN)IS_INPUT_RESOLUTION_HD;
}

int32_t getDALPixelFormat(uint32_t davinciPixelFormat)
{
    return PIXEL_FORMAT_DAVINCI_2_CDI(davinciPixelFormat);
}

void OSDViewports_get(OSDVIEWPORT *OSDViewport, uint32_t viewportIndex)
{
    OSDViewport->viewport_fd = f_OSDViewports[viewportIndex].viewport_fd;
    OSDViewport->viewport_num = f_OSDViewports[viewportIndex].viewport_num;
    DBG((CVR_MJR, MOD_DAL, "f_OSDViewports[%d:SD/HD].viewport_fd:%d, viewport_num:%d", viewportIndex, OSDViewport->viewport_fd, OSDViewport->viewport_num));
}

int32_t OSDViewports_set(int i, int viewport_fd, int viewport_num)
{
    if (i >= MAX_NUM_VIEWPORTS)
    {
        return ERR_DAVINCI_BADPARAM;
    }

    f_OSDViewports[i].viewport_fd = viewport_fd;
    f_OSDViewports[i].viewport_num = viewport_num;

    return ERR_DAVINCI_BADPARAM;
}

BOOLEAN isSDOSDConfigured(void)
{
    return f_isSDOSDConfigured;
}

BOOLEAN isVideoplaneEnabled(void)
{
    return f_video_plane_enabled;
}

BOOLEAN isHDOSDConfigured(void)
{
    return f_isHDOSDConfigured;
}
BOOLEAN isVideoWindowSet(void)
{
    return f_video_window_set;
}

DavinciRect getViewportWindowRect(void)
{
    return f_videoWindowRect;
}

int16_t getViewportWindowWidth(void)
{
    return f_videoWindowRect.width;
}

int16_t getViewportWindowX(void)
{
    return f_videoWindowRect.x;
}

int16_t getViewportWindowY(void)
{
    return f_videoWindowRect.y;
}

int16_t getViewportWindowHeight(void)
{
    return f_videoWindowRect.height;
}

uint16_t osdresolution_getInputScreenWidth(void)
{
    return f_davinci_input_screen_width;
}

uint16_t osdresolution_getInputScreenHeight(void)
{
    return f_davinci_input_screen_height;
}

uint16_t osdresolution_getOutputScreenWidth(void)
{
    return f_cdi_surface_hd_width;
}

uint16_t osdresolution_getOutputScreenHeight(void)
{
    return f_cdi_surface_hd_height;
}


uint16_t osdresolution_getActualOutputScreenWidth(void)
{
    return f_cdi_viewport_hd_output_window_width;
}
uint16_t osdresolution_getActualOutputScreenHeight(void)
{
    return f_cdi_viewport_hd_output_window_height;
}

uint16_t CORESetOSDCapability(BOOLEAN osd_625_line, COLOUR_DEPTH colors)
{
    return ERR_DAVINCI_OK;
}

int32_t CDIShadeRect(DavinciCanvas *canvas, int32_t x, int32_t y, uint32_t width, uint32_t height, uint32_t driverColor)
{
    OperationArea opArea = {{{0}}};
    BlitterOperation blitterOp = {0};
    BlitterShadeAreaOperation shadeAreaOp = {{0}};
    uint32_t num_of_operations = 0;
    BlitterBufferEx *ptrbuff = NULL;
    uint32_t status = ERR_DAVINCI_OK;
    BlitterBufferEx dynbuffEx = {0};
	int8_t OSDPixelFormat = 0;
    x+=canvas->driverData->x;
    y+=canvas->driverData->y;

    /*ShadeRect works only for kernel memory. Should not be called for dynamic canvases*/
    opArea.dstArea.dimension.width     = width;
    opArea.dstArea.dimension.height     = height;
    opArea.dstArea.position.x        = x;
    opArea.dstArea.position.y        = y;
    num_of_operations             = 1;

    switch(canvas->driver->type)
    {
        case DRIVER_TYPE_ONSCREEN:
            ptrbuff = surface_getPointerToOnscreenBuffEx();
            break;
        case DRIVER_TYPE_OFFSCREEN:
            ptrbuff = surface_getPointerToOffscreenBuffEx();
            break;
        case DRIVER_TYPE_DYNAMIC:
            /* TODO: Modularise this part of code, so the code does't repeat for DRIVER_TYPE_DYNAMIC and DRIVER_TYPE_VIRTUALONSCREEN cases */
            dynbuffEx.type                          = BLITTER_BUFFER_TYPE_EX_BITMAP;
            dynbuffEx.buffer.surface.surfaceId      = CDI_INVALID_SURFACE;
            dynbuffEx.buffer.bitmap.clut            = 0;
            dynbuffEx.buffer.bitmap.clutPixelFormat = 0;
            canvas->driver->pfGetPointer(canvas, 0, 0, (void **)&dynbuffEx.buffer.bitmap.data, canvas );
            dynbuffEx.buffer.bitmap.dimension.width = canvas->driverData->width;
            dynbuffEx.buffer.bitmap.dimension.height= canvas->driverData->height;
            dynbuffEx.buffer.bitmap.numBytesPerLine = canvas->driverData->width * canvas->driver->pfBytesPerPixel();
            OSDPixelFormat = GenUtil_GetSystemPixelFormat();
            dynbuffEx.buffer.bitmap.pixelFormat = PIXEL_FORMAT_DAVINCI_2_CDI(OSDPixelFormat);
            ptrbuff = &dynbuffEx;
            break ;
        case DRIVER_TYPE_DYNAMIC_SURFACE:
        {
            CDISurface *cdi = (CDISurface*)canvas->driverData->implementationData;
            dynbuffEx.type  = BLITTER_BUFFER_TYPE_EX_BITMAP;
            dynbuffEx.buffer.surface.surfaceId      = CDI_INVALID_SURFACE;
            dynbuffEx.buffer.bitmap.clut            = 0;
            dynbuffEx.buffer.bitmap.clutPixelFormat = 0;
            dynbuffEx.buffer.bitmap.data            = (uint8_t *)cdi->mem[0];
            dynbuffEx.buffer.bitmap.dimension.width = cdi->pixWidth;
            dynbuffEx.buffer.bitmap.dimension.height= cdi->pixHeight;
            dynbuffEx.buffer.bitmap.numBytesPerLine = cdi->pixWidth * canvas->driver->pfBytesPerPixel();
            OSDPixelFormat = GenUtil_GetSystemPixelFormat();
            dynbuffEx.buffer.bitmap.pixelFormat = PIXEL_FORMAT_DAVINCI_2_CDI(OSDPixelFormat);
            ptrbuff = &dynbuffEx;
            DBG((CVR_MJR, MOD_DAL, " Overlay Shade \n "));
        }
        break;
        default:
            DBG((CVR_ERR, MOD_DAL, "FATAL: Unexpected - Unknows Canvas type\n"));
            break;
    }
    if(ptrbuff != NULL)
    {
        blitterOp.parameters = &shadeAreaOp ;
        if((status = blitter_populateOperations(NULL,NULL,ptrbuff,&opArea,driverColor,ALPHA_MAX,
                                              BLITTER_ALPHA_BLEND_SRC_OVER,BLITTER_OPERATION_SHADE_AREA,
                                              &blitterOp)) == ERR_DAVINCI_OK)
        {
            status = blitter_executeOperationList(&blitterOp, num_of_operations);
        }
    }
    return status;
}

#if 0
/*TODO:rm - Only for debug */
printOpArea(char * str, BlitterArea *ba)
{
    printf("%s, x:%d, y:%d, w:%d, h:%d\n",str, ba->position.x, ba->position.y, ba->dimension.width, ba->dimension.height);
}

printBitmap(BlitterBitmapEx *bitmap)
{
    printf("Buffer params: \npixelFormat: %d clutPixelFormat: %d *clut: %p *data: %d numBytesPerLine: %d dimension:width  is %d height is %d\n",bitmap->pixelFormat,bitmap->clutPixelFormat,bitmap->clut, bitmap->data,bitmap->numBytesPerLine,bitmap->dimension.width,bitmap->dimension.height);
}
#endif

void HDSurface_attach(void)
{
    int32_t status = ERR_DAVINCI_FAILED;
    DavinciRect inputViewportWindow = {0};
    DavinciRect outputViewportWindow = {0};
    int8_t primaryHD0SurfaceID = 0;
    DBG((CVR_MJR, MOD_DAL, ""));

    if(!cdiblender_isHDBlenderAvailable())
    {
        DBG((CVR_ERR, MOD_DAL, "HD Blender is not available"));
        return;
    }

    inputViewportWindow.width = getCdiDeviceAttributes(CDI_SURFACE_HD_WIDTH);
    inputViewportWindow.height = getCdiDeviceAttributes(CDI_SURFACE_HD_HEIGHT);
    outputViewportWindow.width = getCdiDeviceAttributes(CDI_VIEWPORT_HD_OUTPUT_WINDOW_WIDTH);
    outputViewportWindow.height = getCdiDeviceAttributes(CDI_VIEWPORT_HD_OUTPUT_WINDOW_HEIGHT);

    DBG((CVR_MJR, MOD_DAL, "Configuring OSD_ VIEWPORT_HD:%d",OSD_VIEWPORT_HD));

    primaryHD0SurfaceID = init_getPrimaryHD0SurfaceID();
    status = CdiAttachViewportAndSurface(OSD_VIEWPORT_HD, primaryHD0SurfaceID, inputViewportWindow, outputViewportWindow);
    DBG((CVR_MJR, MOD_DAL, "Attaching HD Surface Status %s sur_id %d\n", (status == OK ? "Success" : "Failed"), primaryHD0SurfaceID));
}

int32_t CDISetVideoWindowParameters(int32_t x, int32_t y, int32_t width, int32_t height)
{
    int32_t    rv = ERR_DAVINCI_OK;
#ifndef OSD_REFRESH_TIMER_USED
    OS_STATUS os_status = OS_NO_ERR;
#endif
    DavinciRect rectUpdate_video={0,0,0,0};

    cdi_refreshLock(0);
    DBG((CVR_MJR, MOD_DAL, "CDISetVideoWindowParameters \n"));
    y += VIDEO_YCOORD_SHIFT;
    f_video_window_set    = TRUE;

    if(width == 0 && height == 0)/*As per hdi Spec,if width and Height are Zero then output video window has to be full screen*/
    {
        uint16_t ip_width = 0, ip_height = 0, op_width = 0, op_height = 0;

        rv = CDIGetOSDInputOutputDimension(&ip_width, &ip_height, &op_width, &op_height);
        if (rv == ERR_DAVINCI_OK)
        {
            width = ip_width;
            height = ip_height;
            f_video_window_set    = FALSE;
        }
    }
    if(graphicObjectShow == TRUE)
    {
         /* subtitle are active
            there is a shift from full to quarter screen or vice versa
            hence clear the whole screen so that subtitles get cleared from full
            screen while entering quater video screen */
        rectUpdate_video.x = 0;
        rectUpdate_video.y = 0;
        rectUpdate_video.width = getCdiDeviceAttributes(DAVINCI_INPUT_SCREEN_WIDTH);
        rectUpdate_video.height = getCdiDeviceAttributes(DAVINCI_INPUT_SCREEN_HEIGHT);
    }
    else
    {
        /*Adding the rectangle to update*/
        rectUpdate_video.x = MIN_VAL ( x, f_videoWindowRect.x );
        rectUpdate_video.y = MIN_VAL ( y, f_videoWindowRect.y );
        rectUpdate_video.width = (MAX_VAL(x + width - 1, f_videoWindowRect.x + f_videoWindowRect.width - 1 ) ) - rectUpdate_video.x + 1;
        rectUpdate_video.height = (MAX_VAL(y + height - 1, f_videoWindowRect.y + f_videoWindowRect.height - 1 ) ) - rectUpdate_video.y + 1;
    }

    CDI_Update_DirtyRect(rectUpdate_video);
    f_videoWindowRect.x  = x;
    f_videoWindowRect.y  = y;
    f_videoWindowRect.width = width;
    f_videoWindowRect.height = height;

    surface_setOnscreenDirtyStatus(TRUE);
    DBG((CVR_MJR, MOD_DAL, "CDISetVideoWindowParameters:: x %d y %d width %d height %d\n",x,y,width,height));
    cdi_refreshUnLock();

#ifndef OSD_REFRESH_TIMER_USED
    if((os_status = OSQPostPayload(OSD_EV_QUEUE, OSDREFRESH_EV_REFRESH, NULL, 0)) != OS_NO_ERR)
    {
        DBG((CVR_ERR, MOD_DAL, "CDISetVideoWindowParameters: OSDREFRESH_EV_REFRESH posting failed OS_Status - %d\n",os_status));
    }
#endif /* !OSD_REFRESH_TIMER_USED */
 DBG((CVR_MJR, MOD_DAL, "CDISetVideoWindowParameters:: x %d y %d width %d height %d\n",x,y,width,height));

    return rv;
}

void CDISetVideoPlaneStatus(BOOLEAN enablestatus)
{
    DavinciRect rectUpdate_enable = {0,0,0,0};
#ifndef OSD_REFRESH_TIMER_USED
    OS_STATUS os_status = 0;
#endif
    cdi_refreshLock(0);
    f_video_plane_enabled = enablestatus;

    if(f_videoWindowRect.width != 0)
    {
        if(graphicObjectShow == TRUE)
        {
            /* subtitle are running in native mode
            there is a shift from full to quater or vice versa
            hence clear the whole screen so that subtitles get cleared from full
            screen while entering quater video screen */
            rectUpdate_enable.x = 0;
            rectUpdate_enable.y = 0;
            rectUpdate_enable.width = getCdiDeviceAttributes(DAVINCI_INPUT_SCREEN_WIDTH);
            rectUpdate_enable.height = getCdiDeviceAttributes(DAVINCI_INPUT_SCREEN_HEIGHT);
        }
        else
        {
            /*Adding the rectangle to update*/
            rectUpdate_enable.x = f_videoWindowRect.x;
            rectUpdate_enable.y = f_videoWindowRect.y;
            rectUpdate_enable.width = f_videoWindowRect.width;
            rectUpdate_enable.height = f_videoWindowRect.height;
        }
        CDI_Update_DirtyRect(rectUpdate_enable);
        surface_setOnscreenDirtyStatus(TRUE);
#ifndef OSD_REFRESH_TIMER_USED
        if((os_status = OSQPostPayload(OSD_EV_QUEUE, OSDREFRESH_EV_REFRESH, NULL, 0)) != OS_NO_ERR)
        {
            DBG((CVR_ERR, MOD_DAL, "CDISetVideoPlaneStatus(%d):: OSDREFRESH_EV_REFRESH posting failed OS_Status - %d\n", enablestatus, os_status));
        }
        else
        {
            DBG((CVR_MJR, MOD_DAL, "CDISetVideoPlaneStatus(%d)\n",enablestatus));
        }
#else
        DBG((CVR_MJR, MOD_DAL, "CDISetVideoPlaneStatus(%d)\n",enablestatus));
#endif /* !OSD_REFRESH_TIMER_USED */
    }
    cdi_refreshUnLock();
}

int32_t setInputResolution(uint32_t resolution)
{
    int32_t retval = ERR_DAVINCI_OK;
    uint16_t temp_screen_width  = 0;
    uint16_t temp_screen_height = 0;

    DBG((CVR_MJR, MOD_DAL, "setInputResolution: resolution %d\n",resolution));
    switch (resolution)
    {
        case GRAPHICS_RESOLUTION_SD_NTSC:
        {
            temp_screen_width = SD_NTSC_SCREEN_WIDTH;
            temp_screen_height = SD_NTSC_SCREEN_HEIGHT;
            break;
        }
        case GRAPHICS_RESOLUTION_SD_PAL:
        {
            temp_screen_width = SD_PAL_SCREEN_WIDTH;
            temp_screen_height = SD_PAL_SCREEN_HEIGHT;
            break;
        }
#ifdef GRAPHICS_HD_OSD
        case GRAPHICS_RESOLUTION_HD_720p:
        {
            temp_screen_width = HD_720P_SCREEN_WIDTH;
            temp_screen_height = HD_720P_SCREEN_HEIGHT;
            break;
        }
        case GRAPHICS_RESOLUTION_HD_1080i:
        {
            temp_screen_width = HD_1080P_SCREEN_WIDTH;
            temp_screen_height = HD_1080P_SCREEN_HEIGHT;
            break;
        }
#endif
        default:
            retval = ERR_DAVINCI_FAILED;
            break;
    }

    if(retval == ERR_DAVINCI_OK)
    {
        if(cdiblender_isHDBlenderAvailable())
        {
        	clearPrimaryHDOutputSurface(); /* To avoid partial display */
        }

        if(cdiblender_isSDBlenderAvailable())
        {
            clearPrimarySDOutputSurface();
        }

        clearBackBuffer();

        if(f_input_resolution != resolution)
        {
            retval = CdiChangeInputResolution(resolution,temp_screen_width,temp_screen_height);
            if(retval == ERR_DAVINCI_OK)
            {
                if(retval == OK)
                {
                    f_input_resolution        = resolution;
                    setCdiDeviceAttributes(DAVINCI_INPUT_SCREEN_WIDTH, temp_screen_width);
                    setCdiDeviceAttributes(DAVINCI_INPUT_SCREEN_HEIGHT, temp_screen_height);

                    f_video_window_set = FALSE;
                    CORE_SetScreenDimension(getCdiDeviceAttributes(DAVINCI_INPUT_SCREEN_WIDTH), getCdiDeviceAttributes(DAVINCI_INPUT_SCREEN_HEIGHT));
#ifdef FEATURE_ANIMAGIK
                    clearAnimPlane();
#endif /*FEATURE_ANIMAGIK*/
                }
            }
        }
        else
        {
            f_input_resolution        = resolution;
            setCdiDeviceAttributes(DAVINCI_INPUT_SCREEN_WIDTH, temp_screen_width);
            setCdiDeviceAttributes(DAVINCI_INPUT_SCREEN_HEIGHT, temp_screen_height);
            CORE_SetScreenDimension(getCdiDeviceAttributes(DAVINCI_INPUT_SCREEN_WIDTH), getCdiDeviceAttributes(DAVINCI_INPUT_SCREEN_HEIGHT));
        }
        DBG((CVR_MJR, MOD_DAL, "CDISetInputResolution: Resolution - %d retval - %d\n",resolution,retval));

        updateInputOperationArea();

        if(retval == ERR_DAVINCI_OK && f_output_resolution != 0)
        {
            DBG((CVR_MJR, MOD_DAL, "CDISetInputResolution: Forcefully setting the output resolution - so that viewport is configured to the right OSD windows f_output_resolution=%d\n",f_output_resolution));
            retval = setOutputResolution(f_output_resolution);
            if(retval)
                DBG((CVR_ERR, MOD_DAL, "CDISetOutputResolution Failed: Not able to reconfigure the output surface: resolution - %d retval - %d\n",resolution,retval));
        }
    }

    DBG((CVR_MJR, MOD_DAL, "setInputResolution: retval - %d input_resolution - %d f_davinci_input_screen_width - %d f_davinci_input_screen_height - %d\n", retval,f_input_resolution,getCdiDeviceAttributes(DAVINCI_INPUT_SCREEN_WIDTH),getCdiDeviceAttributes(DAVINCI_INPUT_SCREEN_HEIGHT)));
    return retval;
}

int32_t CDISetInputResolution(uint32_t resolution)
{
    OS_STATUS osstatus = OS_NO_ERR;
    OS_EVENT *OSDEventQueue = NULL;
    int32_t status = ERR_DAVINCI_FAILED;

    DBG((CVR_MJR, MOD_DAL, "CDISetInputResolution resolution is %d\n", resolution));

    OSDEventQueue = getPointerToOSDEventQueue();
    osstatus = OSQEasyPostSyncTimeout(&resolution, sizeof(resolution), OSDEventQueue, OSGetTaskID(), OSD_REFRESH_PRIORITY, GRAPHICS_INPUT_RESOLUTION_CHANGE_EVENT, (ULONG *)&status, NULL, 0, 0);
    if (osstatus != OS_NO_ERR)
    {
        DBG((CVR_ERR, MOD_DAL, "CDISetInputResolution:OSQEasyPostSyncTimeout Failed osstatus is %d\n", osstatus));
    }

    DBG((CVR_MJR, MOD_DAL, "CDISetInputResolution status is %d\n", status));
    return status;
}

int32_t CDISetOutputResolution(uint32_t resolution)
{
    OS_STATUS osstatus = OS_NO_ERR;
    OS_EVENT *OSDEventQueue = NULL;
    int32_t status = ERR_DAVINCI_FAILED;

    DBG((CVR_MJR, MOD_DAL, "CDISetOutputResolution resolution is %d\n", resolution));

    OSDEventQueue = getPointerToOSDEventQueue();
    osstatus = OSQEasyPostSyncTimeout(&resolution, sizeof(resolution), OSDEventQueue, OSGetTaskID(), OSD_REFRESH_PRIORITY, GRAPHICS_OUTPUT_RESOLUTION_CHANGE_EVENT, (ULONG *)&status, NULL, 0, 0);
    if (osstatus != OS_NO_ERR)
    {
        DBG((CVR_ERR, MOD_DAL, "CDISetOutputResolution:OSQEasyPostSyncTimeout Failed osstatus is %d\n", osstatus));
    }
    DBG((CVR_MJR, MOD_DAL, "CDISetOutputResolution status is %d\n", status));
    return status;
}

int32_t setOutputResolution(uint32_t resolution)
{
    int32_t retval = ERR_DAVINCI_OK;
    uint16_t temp_screen_width = 0;
    uint16_t temp_screen_height = 0;
    uint16_t temp_actual_output_screen_width = 0;
    uint16_t temp_actual_output_screen_height = 0;
    uint16_t viewportHoriUpScaleFactor = 1; /* 1 means there is no viewport scaling support  from drivers*/
    uint16_t viewportVertUpScaleFactor = 1;
    uint16_t horiScaleFactorRequired = 0;
    uint16_t vertScaleFactorRequired = 0;
    uint16_t isHoriScalingFactorReqMet = 0;
    uint16_t isVertScalingFactorReqMet = 0;

    DBG((CVR_MJR, MOD_DAL, "setOutputResolution resolution is %d\n", resolution));

    if (!cdiblender_isHDBlenderAvailable())
    {
        DBG((CVR_CTN, MOD_DAL, "ERROR: FAILED changing resolution as box doesn't support HDOutput"));
        return ERR_DAVINCI_BADPARAM;
    }
    switch (resolution)
    {
        case GRAPHICS_RESOLUTION_SD_NTSC:
        {
            temp_actual_output_screen_width  = SD_NTSC_SCREEN_WIDTH;
            temp_actual_output_screen_height = SD_NTSC_SCREEN_HEIGHT;
            temp_screen_width  = SD_NTSC_SCREEN_WIDTH;
            temp_screen_height = SD_NTSC_SCREEN_HEIGHT;
            break;
        }
        case GRAPHICS_RESOLUTION_SD_PAL:
        {
            temp_actual_output_screen_width = SD_PAL_SCREEN_WIDTH;
            temp_actual_output_screen_height = SD_PAL_SCREEN_HEIGHT;
            temp_screen_width  = SD_PAL_SCREEN_WIDTH;
            temp_screen_height = SD_PAL_SCREEN_HEIGHT;
            break;
        }
        case GRAPHICS_RESOLUTION_HD_720p:
        {
            temp_actual_output_screen_width  = HD_720P_SCREEN_WIDTH;
            temp_actual_output_screen_height = HD_720P_SCREEN_HEIGHT;

            /* Some of the platform like Zoran does-not support viewport scaling causing performance degradation so keep the ratio 1:1*/
            if (!OSDHDViewport_isHorizontalUpScaleSupported())
            {
                temp_screen_width  = HD_1080P_SCREEN_WIDTH;
            }
            else
            {
                if(IS_INPUT_RESOLUTION_SD)
                {
                    temp_screen_width  = SD_PAL_SCREEN_WIDTH; /* this is to conserve memory */
                }
                else if(f_input_resolution == GRAPHICS_RESOLUTION_HD_720p)
                {
                    temp_screen_width  = HD_720P_SCREEN_WIDTH;
                }
                else if (f_input_resolution == GRAPHICS_RESOLUTION_HD_1080i )
                {
                   temp_screen_width  = HD_1080P_SCREEN_WIDTH;
                }
                else
                {
                    DBG((CVR_ERR, MOD_DAL, "setOutputResolution FAILED - GRAPHICS_RESOLUTION_HD_720p\n"));
                }
             }
#ifdef GRAPHICS_VIEWPORT_SUPPORT_VERTICAL_SCALING
            if (!OSDHDViewport_isVerticalUpScaleSupported())
            {
                 temp_screen_height = HD_720P_SCREEN_HEIGHT;
            }
            else
            {
                if(IS_INPUT_RESOLUTION_SD)
                {
                    temp_screen_height  = SD_PAL_SCREEN_HEIGHT; /* this is to conserve memory */
                }
                else if(f_input_resolution == GRAPHICS_RESOLUTION_HD_720p)
                {
                    temp_screen_height  = HD_720P_SCREEN_HEIGHT;
                }
                else if (f_input_resolution == GRAPHICS_RESOLUTION_HD_1080i )
                {
                    temp_screen_height  = HD_1080P_SCREEN_HEIGHT;
                }
                else
                {
                    DBG((CVR_ERR, MOD_DAL, "setOutputResolution FAILED - GRAPHICS_RESOLUTION_HD_720p\n"));
                }
             }
 #else

       temp_screen_height = HD_720P_SCREEN_HEIGHT;
 #endif
            break;
        }
        case GRAPHICS_RESOLUTION_HD_1080i:
        {
            temp_actual_output_screen_width  = HD_1080P_SCREEN_WIDTH;
            temp_actual_output_screen_height = HD_1080P_SCREEN_HEIGHT;

           /* Some of the platform like Zoran does-not support viewport scaling causing performance degradation so keep the ratio 1:1*/
            if (!OSDHDViewport_isHorizontalUpScaleSupported())
            {
                temp_screen_width = HD_1080P_SCREEN_WIDTH;
            }
            else
            {
                if( IS_INPUT_RESOLUTION_SD )
                {
                    temp_screen_width  = SD_PAL_SCREEN_WIDTH;
                }
                else if(f_input_resolution == GRAPHICS_RESOLUTION_HD_720p)
                {
                    temp_screen_width  = HD_720P_SCREEN_WIDTH; /* Blender can horizontally scale to 1920. So save some memory here */
                }
                else if (f_input_resolution == GRAPHICS_RESOLUTION_HD_1080i )
                {
                    temp_screen_width  = HD_1080P_SCREEN_WIDTH;
                }
                else
                {
                    DBG((CVR_ERR, MOD_DAL, "setOutputResolution FAILED - GRAPHICS_RESOLUTION_HD_1080i\n"));
                }
            }
#ifdef GRAPHICS_VIEWPORT_SUPPORT_VERTICAL_SCALING
            if (!OSDHDViewport_isVerticalUpScaleSupported())
            {
                temp_screen_height = HD_1080P_SCREEN_HEIGHT;
            }
            else
            {
                if( IS_INPUT_RESOLUTION_SD )
                {
                    temp_screen_height  = SD_PAL_SCREEN_HEIGHT;
                }
                else if(f_input_resolution == GRAPHICS_RESOLUTION_HD_720p)
                {
                    temp_screen_height  = HD_720P_SCREEN_HEIGHT; /* viewport can vertically scale to 1920. So save some memory here */
                }
                else if (f_input_resolution == GRAPHICS_RESOLUTION_HD_1080i )
                {
                    temp_screen_height  = HD_1080P_SCREEN_HEIGHT;
                }
                else
                {
                    DBG((CVR_ERR, MOD_DAL, "setOutputResolution FAILED - GRAPHICS_RESOLUTION_HD_1080i\n"));
                }
            }
#else
            temp_screen_height = HD_1080P_SCREEN_HEIGHT;
#endif
            break;
        }

        case GRAPHICS_RESOLUTION_HD_ULTRAP:
        {
            DBG((CVR_MJR, MOD_DAL, "setOutputResolution resolution :: CHANGE RESOLUTION TO ULTRA \n"));
            temp_actual_output_screen_width  = HD_ULTRA_SCREEN_WIDTH;  /* Width  to be considered for viewport output window   */
            temp_actual_output_screen_height = HD_ULTRA_SCREEN_HEIGHT; /* Height to be considered for viewport output window   */

            /* Get the viewport scaling capabilities */
            OSDViewport_getHDViewportScalingCapabilities(&viewportHoriUpScaleFactor, &viewportVertUpScaleFactor);
            DBG((CVR_MJR, MOD_DAL, "setOutputResolution:: Scaling Factor Got HORI[%d] VERT[%d] \n",viewportHoriUpScaleFactor, viewportVertUpScaleFactor));

            if( IS_INPUT_RESOLUTION_SD)
            {
                horiScaleFactorRequired = roundDiv(HD_ULTRA_SCREEN_WIDTH,  SD_PAL_SCREEN_WIDTH);
                vertScaleFactorRequired = roundDiv(HD_ULTRA_SCREEN_HEIGHT, GenUtil_getSDHeight());

                DBG((CVR_MJR, MOD_DAL, "setOutputResolution :: INPUT RESOLUTION IS SD \n"));
                DBG((CVR_MJR, MOD_DAL, "setOutputResolution:: Scaling Factor required HORI[%d] VERT[%d] \n",horiScaleFactorRequired, vertScaleFactorRequired));

                isHoriScalingFactorReqMet = viewportHoriUpScaleFactor >= horiScaleFactorRequired;
                isVertScalingFactorReqMet = viewportVertUpScaleFactor >= vertScaleFactorRequired;

                DBG((CVR_MJR, MOD_DAL, "setOutputResolution :: HORI FACTOR REQUIREMENT MET[%d] VERT FACTOR REQUIREMENT MET[%d] \n",
                                                       isHoriScalingFactorReqMet,isVertScalingFactorReqMet));

                /* Both Vertical and horizontal Scaling are suppoted by viewport  */
                if( isHoriScalingFactorReqMet && isVertScalingFactorReqMet )
                {
                    temp_screen_width  = SD_PAL_SCREEN_WIDTH;
                    temp_screen_height = GenUtil_getSDHeight();
                }
                else /* Either one of them is supported */
                {
                    /* Only horizontal supported  */
                    if(isHoriScalingFactorReqMet)
                    {
                        temp_screen_width  = SD_PAL_SCREEN_WIDTH;
                    }
                    else
                    {
                        temp_screen_width  = roundDiv(HD_ULTRA_SCREEN_WIDTH, viewportHoriUpScaleFactor);
                        DBG((CVR_MJR, MOD_DAL, "setOutputResolution:: temp_screen_width[%d] \n",temp_screen_width));
                    }

                    /* Only vertical supported  */
                    if(isVertScalingFactorReqMet)
                    {
                        temp_screen_height  = GenUtil_getSDHeight();
                    }
                    else
                    {
                        temp_screen_height = roundDiv(HD_ULTRA_SCREEN_HEIGHT, viewportVertUpScaleFactor);
                        DBG((CVR_MJR, MOD_DAL, "setOutputResolution:: temp_screen_width[%d] \n",temp_screen_width));
                    }
                }

            }
            else if(f_input_resolution == GRAPHICS_RESOLUTION_HD_720p)
            {
                horiScaleFactorRequired = roundDiv(HD_ULTRA_SCREEN_WIDTH,  HD_720P_SCREEN_WIDTH);
                vertScaleFactorRequired = roundDiv(HD_ULTRA_SCREEN_HEIGHT, HD_720P_SCREEN_HEIGHT);

                DBG((CVR_MJR, MOD_DAL, "setOutputResolution :: INPUT RESOLUTION IS HD \n"));
                DBG((CVR_MJR, MOD_DAL, "setOutputResolution:: Scaling Factor required HORI[%d] VERT[%d] \n",
                                                   horiScaleFactorRequired, vertScaleFactorRequired));

                isHoriScalingFactorReqMet = viewportHoriUpScaleFactor >= horiScaleFactorRequired;
                isVertScalingFactorReqMet = viewportVertUpScaleFactor >= vertScaleFactorRequired;

                DBG((CVR_MJR, MOD_DAL, "setOutputResolution :: HORI FACTOR REQUIREMENT MET[%d] VERT FACTOR REQUIREMENT MET[%d] \n",
                                            isHoriScalingFactorReqMet,isVertScalingFactorReqMet));

                /* Both Vertical and horizontal Scaling are suppoted by viewport  */
                if( isHoriScalingFactorReqMet && isVertScalingFactorReqMet )
                {
                    temp_screen_width  = HD_720P_SCREEN_WIDTH;
                    temp_screen_height = HD_720P_SCREEN_HEIGHT;
                }
                else
                {
                    /* Only horizontal supported  */
                    if(isHoriScalingFactorReqMet)
                    {
                         temp_screen_width  = HD_720P_SCREEN_WIDTH;
                    }
                    else
                    {
                        temp_screen_width  = roundDiv(HD_ULTRA_SCREEN_WIDTH, viewportHoriUpScaleFactor);
                        DBG((CVR_MJR, MOD_DAL, "setOutputResolution:: temp_screen_width[%d] \n",temp_screen_width));
                    }

                    /* Only  Vertical supported  */
                    if(isVertScalingFactorReqMet)
                    {
                         temp_screen_height  = HD_720P_SCREEN_HEIGHT;
                    }
                    else
                    {
                        temp_screen_height = roundDiv(HD_ULTRA_SCREEN_HEIGHT, viewportVertUpScaleFactor);
                        DBG((CVR_MJR, MOD_DAL, "setOutputResolution:: temp_screen_width[%d] \n",temp_screen_width));
                    }
               }
            }
            else if(f_input_resolution == GRAPHICS_RESOLUTION_HD_1080i)
            {
                horiScaleFactorRequired = roundDiv(HD_ULTRA_SCREEN_WIDTH,  HD_1080P_SCREEN_WIDTH);
                vertScaleFactorRequired = roundDiv(HD_ULTRA_SCREEN_HEIGHT, HD_1080P_SCREEN_HEIGHT);

                DBG((CVR_MJR, MOD_DAL, "setOutputResolution :: INPUT RESOLUTION IS FHD \n"));
                DBG((CVR_MJR, MOD_DAL, "setOutputResolution:: Scaling Factor required HORI[%d] VERT[%d] \n",
                                                   horiScaleFactorRequired, vertScaleFactorRequired));

                isHoriScalingFactorReqMet = viewportHoriUpScaleFactor >= horiScaleFactorRequired;
                isVertScalingFactorReqMet = viewportVertUpScaleFactor >= vertScaleFactorRequired;

                DBG((CVR_MJR, MOD_DAL, "setOutputResolution :: HORI FACTOR REQUIREMENT MET[%d] VERT FACTOR REQUIREMENT MET[%d] \n",
                                            isHoriScalingFactorReqMet,isVertScalingFactorReqMet));

                /* Both Vertical and horizontal Scaling are suppoted by viewport  */
                if( isHoriScalingFactorReqMet && isVertScalingFactorReqMet )
                {
                    temp_screen_width  = HD_1080P_SCREEN_WIDTH;
                    temp_screen_height = HD_1080P_SCREEN_HEIGHT;
                }
                else
                {
                    /* Only horizontal supported  */
                    if(isHoriScalingFactorReqMet)
                    {
                         temp_screen_width  = HD_1080P_SCREEN_WIDTH;
                    }
                    else
                    {
                        temp_screen_width  = roundDiv(HD_ULTRA_SCREEN_WIDTH, viewportHoriUpScaleFactor);
                        DBG((CVR_MJR, MOD_DAL, "setOutputResolution:: temp_screen_width[%d] \n",temp_screen_width));
                    }

                    /* Only  Vertical supported  */
                    if(isVertScalingFactorReqMet)
                    {
                         temp_screen_height  = HD_1080P_SCREEN_HEIGHT;
                    }
                    else
                    {
                        temp_screen_height = roundDiv(HD_ULTRA_SCREEN_HEIGHT, viewportVertUpScaleFactor);
                        DBG((CVR_MJR, MOD_DAL, "setOutputResolution:: temp_screen_width[%d] \n",temp_screen_width));
                    }
               }
            }
            else
            {
                DBG((CVR_ERR, MOD_DAL, "setOutputResolution FAILED - GRAPHICS_RESOLUTION_HD_ULTRAP\n"));
            }

            break;
        }

        default:
            retval = ERR_DAVINCI_FAILED;
            break;
    }

    DBG((CVR_MJR, MOD_DAL, "setOutputResolution: temp_screen_width[%d] temp_screen_height[%d] temp_actual_output_screen_width[%d] temp_actual_output_screen_height[%d]\n",
	       temp_screen_width, temp_screen_height, temp_actual_output_screen_width, temp_actual_output_screen_height));
    if(retval == ERR_DAVINCI_OK)
    {
        if (cdiblender_isHDBlenderAvailable() && f_output_resolution != 0 && (resolution != f_output_resolution || temp_screen_width != getCdiDeviceAttributes(CDI_SURFACE_HD_WIDTH) ))
        {
            retval = CdiReconfigureHDOutputSurface(temp_screen_width, temp_screen_height, temp_actual_output_screen_width,
                                   temp_actual_output_screen_height, resolution);
        }

        if (retval == ERR_DAVINCI_OK)
        {
            f_output_resolution = resolution;
            setCdiDeviceAttributes(CDI_SURFACE_HD_WIDTH, temp_screen_width);
            setCdiDeviceAttributes(CDI_SURFACE_HD_HEIGHT, temp_screen_height);
            setCdiDeviceAttributes(CDI_VIEWPORT_HD_OUTPUT_WINDOW_WIDTH, temp_actual_output_screen_width);
            setCdiDeviceAttributes(CDI_VIEWPORT_HD_OUTPUT_WINDOW_HEIGHT, temp_actual_output_screen_height);

            updateOutputOperationArea();
            DBG((CVR_MJR, MOD_DAL, "setOutputResolution(): resolution %d temp_actual_output_screen_width %d temp_actual_output_screen_height %d", resolution,
                                                                                                                                    temp_actual_output_screen_width,
                                                                                                                                    temp_actual_output_screen_height));
           updateHDSafeArea();
        }
        DBG((CVR_MJR, MOD_DAL, "CDISetOutputResolution: Resolution - %d retval - %d\n",resolution,retval));
    }
    else
    {
        DBG((CVR_ERR, MOD_DAL, "CDISetOutputResolution Failed: Resolution - %d retval - %d\n",resolution,retval));
    }

    DBG((CVR_MJR, MOD_DAL, "setOutputResolution: retval - %d output_resolution - %d f_cdi_viewport_hd_output_window_width - %d f_cdi_viewport_hd_output_window_height - %d f_cdi_surface_hd_width - %d f_cdi_surface_hd_height - %d\n",
            retval,f_output_resolution,getCdiDeviceAttributes(CDI_VIEWPORT_HD_OUTPUT_WINDOW_WIDTH),getCdiDeviceAttributes(CDI_VIEWPORT_HD_OUTPUT_WINDOW_HEIGHT),getCdiDeviceAttributes(CDI_SURFACE_HD_WIDTH),getCdiDeviceAttributes(CDI_SURFACE_HD_HEIGHT)));

    return retval;
}

static int32_t CdiChangeInputResolution(uint32_t resolution,uint16_t screen_width,uint16_t screen_height)
{
    int32_t retval = ERR_DAVINCI_OK;
    Dimension maxdimension = {0,0};
#ifndef GRAPHICS_ENABLE_HDOSD_AUTOFIT_TO_SD
    DavinciRect inputViewportWindow = {0};
    DavinciRect outputViewportWindow = {0};
    inputViewportWindow.width = outputViewportWindow.width = screen_width;
    inputViewportWindow.height = outputViewportWindow.height = screen_height;
#endif

    DBG((CVR_MJR, MOD_DAL, "begins resolution=%d",resolution));
    cdi_viewportLock(0);

    /*Retaining existing flow incase if resolution less than 1080i.*/
    if ( resolution < GRAPHICS_RESOLUTION_HD_1080i)
    {
#ifndef GRAPHICS_IFRAME_CACHE_USED
        retval = iframesurface_reconfigure(screen_width,screen_height);
#else
        retval = stillplaneReconfigure(screen_width, screen_height);
#endif
    }
    else
    {
        iframesurface_getSurfaceDimension(&maxdimension);
        if((screen_width <= maxdimension.width) && (screen_height <= maxdimension.height))
        {
#ifndef GRAPHICS_IFRAME_CACHE_USED
            retval = iframesurface_reconfigure(screen_width,screen_height);
#else
            retval = stillplaneReconfigure(screen_width, screen_height);
#endif
        }
    }

    if(retval != OK)
    {
        DBG((CVR_ERR, MOD_DAL, "CdiReconfigureSurface failed for reconfigure STILL surface retval %d ",retval));
    }

    if (cdiblender_isSDBlenderAvailable())
    {
#ifndef GRAPHICS_ENABLE_HDOSD_AUTOFIT_TO_SD
        if(resolution == GRAPHICS_RESOLUTION_SD_PAL || resolution == GRAPHICS_RESOLUTION_SD_NTSC)

#endif /*!GRAPHICS_ENABLE_HDOSD_AUTOFIT_TO_SD*/
        {
#ifndef GRAPHICS_ENABLE_HDOSD_AUTOFIT_TO_SD
            int8_t primarySDsurfaceID = init_getPrimarySDSurfaceID();

            DBG((CVR_MJR, MOD_DAL, "Configuring OSD_VIEWPORT_SD:%d",OSD_VIEWPORT_SD));
            retval = CdiAttachViewportAndSurface(OSD_VIEWPORT_SD, primarySDsurfaceID, inputViewportWindow, outputViewportWindow);
#ifdef GRAPHICS_ENABLE_VIEWPORT_ANTI_FLICKER_FILTER
            if(retval == ERR_DAVINCI_OK)
            {
                CdiViewportEnableAntiflicker(OSD_VIEWPORT_SD, TRUE);
            }
#endif
            if (retval != OK)
            {
                DBG((CVR_ERR, MOD_DAL, "ERROR: Not able to attach SD surface %d to SD Viewport %d retval %d", OSD_VIEWPORT_SD, primarySDsurfaceID, retval));
            }
            else
#endif /*GRAPHICS_ENABLE_HDOSD_AUTOFIT_TO_SD*/
            if((retval = HDI2CDIEnableOSD(0,f_OSDViewports[OSD_VIEWPORT_SD].viewport_num, TRUE)) != OK)
            {
                DBG((CVR_ERR, MOD_DAL, "ERROR: Not able to enable SD viewport %d in the blender Zlist retval %d",f_OSDViewports[OSD_VIEWPORT_SD].viewport_num,retval));
            }
        }
#ifndef GRAPHICS_ENABLE_HDOSD_AUTOFIT_TO_SD
        else
        {
            DBG((CVR_MJR, MOD_DAL, "Calling: HDI2CDIEnableOSD(0,f_OSDViewports[OSD_VIEWPORT_SD].viewport_num, FALSE)"));
            if((retval = HDI2CDIEnableOSD(0,f_OSDViewports[OSD_VIEWPORT_SD].viewport_num, FALSE)) != OK)
            {
                DBG((CVR_ERR, MOD_DAL, "ERROR:  Not able to disable SD viewport %d in the blender Zlist retval %d",f_OSDViewports[OSD_VIEWPORT_SD].viewport_num,retval));
            }
        }
#endif /* !GRAPHICS_ENABLE_HDOSD_AUTOFIT_TO_SD*/

    } /* SD Blender available */

    if (cdiblender_isHDBlenderAvailable())
    {
        DBG((CVR_MJR, MOD_DAL, "Calling: HDI2CDIEnableOSD(0,f_OSDViewports[OSD_VIEWPORT_HD].viewport_num, TRUE)"));
        retval = HDI2CDIEnableOSD(0,f_OSDViewports[OSD_VIEWPORT_HD].viewport_num, TRUE);
        if (retval != OK)
        {
            DBG((CVR_ERR, MOD_DAL, "ERROR: Not able to enable HD viewport %d in the blender Zlist retval %d",f_OSDViewports[OSD_VIEWPORT_HD].viewport_num,retval));
            /* TODO: Why to ReConfigureCDISurface()?  Return from here */
        }
    }

    /*Reconfiguring DV3 surfaces.*/
    if((retval = ReConfigureCDISurface(screen_width,screen_height)) != OK)
    {
        DBG((CVR_ERR, MOD_DAL, "ERROR: ReConfigureCDISurface failed retval %d",retval));
    }

    DBG((CVR_MJR, MOD_DAL, "returns %d\n",retval));

    cdi_viewportUnLock();
    return retval;
}

int32_t CDIGetInputOutputResolution(uint32_t *ip_res,uint32_t *op_res)
{
    int16_t retval = ERR_DAVINCI_OK;

    if(f_input_resolution != 0 && f_output_resolution != 0 )
    {
        *ip_res = f_input_resolution;
        *op_res = f_output_resolution;
        DBG((CVR_MJR, MOD_DAL, "CDI_GetInputOutputResolution: I/p_Resolution - %d O/p_Resolution - %d\n",f_input_resolution,f_output_resolution));
        retval = ERR_DAVINCI_OK;
    }
    else
    {
        DBG((CVR_ERR, MOD_DAL, "CDI_GetInputOutputResolution: ERROR:: I/p_Resolution - %d O/p_Resolution - %d\n",f_input_resolution,f_output_resolution));
        retval = ERR_DAVINCI_FAILED;
    }
    return retval;
}

int32_t CDIGetOSDInputOutputDimension(uint16_t *ip_width,uint16_t *ip_height,uint16_t *op_width,uint16_t *op_height)
{
    int32_t retval = ERR_DAVINCI_OK;
    uint16_t input_screen_width = getCdiDeviceAttributes(DAVINCI_INPUT_SCREEN_WIDTH);
	uint16_t input_screen_height = getCdiDeviceAttributes(DAVINCI_INPUT_SCREEN_HEIGHT);
	uint16_t cdi_viewport_hdoutput_width = getCdiDeviceAttributes(CDI_VIEWPORT_HD_OUTPUT_WINDOW_WIDTH);
	uint16_t cdi_viewport_hdoutput_height = getCdiDeviceAttributes(CDI_VIEWPORT_HD_OUTPUT_WINDOW_HEIGHT);
	if(input_screen_width != 0 && input_screen_height != 0 && cdi_viewport_hdoutput_width != 0 && cdi_viewport_hdoutput_height != 0)
    {
        *ip_width   = input_screen_width;
        *ip_height  = input_screen_height;
        *op_width   = cdi_viewport_hdoutput_width;
        *op_height  = cdi_viewport_hdoutput_height; /* Change introduced for UltraHD */
        DBG((CVR_MJR, MOD_DAL, "CDIGetOSDInputOutputDimension: I/p_Width - %d I/p_Height - %d O/p_Width - %d O/p_Height - %d\n",*ip_width,*ip_height,*op_width,*op_height));
        retval = ERR_DAVINCI_OK;
    }
#ifdef FEATURE_ANDROID_PROFILE
	else if(input_screen_width != 0 && input_screen_height != 0 )
    {
        /* In case of Android Profiel , Evolution do not contrl the output*/
        *ip_width    = input_screen_width;
        *ip_height    = input_screen_height;
        *op_width    = 0;
        *op_height    = 0;
        DBG((CVR_MJR, MOD_DAL, "CDIGetOSDInputOutputDimension: I/p_Width - %d I/p_Height - %d O/p_Width - %d O/p_Height - %d\n",*ip_width,*ip_height,*op_width,*op_height));
        retval = ERR_DAVINCI_OK;
    }
#endif
    else
    {
        DBG((CVR_ERR, MOD_DAL, "CDIGetOSDInputOutputDimension: ERROR:: I/p_Width - %d I/p_Height - %d O/p_Width - %d O/p_Height - %d\n",ip_width,ip_height,op_width,op_height));
        retval = ERR_DAVINCI_FAILED;
    }

    return retval;
}

static int32_t CdiSetOSDInputOutputwindow(int32_t viewport_fd, DavinciRect *inputViewportWindow, DavinciRect *outputViewportWindow)
{

    int32_t op_code_VIEWPORT_SET_WINDOWS = 0;
    int32_t rv = ERR_DAVINCI_FAILED;

#ifdef  CDI_ISSUE_10_SUPPORT
    ViewportWindowsEx  osdwindow;
    op_code_VIEWPORT_SET_WINDOWS = VIEWPORT_SET_WINDOWS_EX;
    DBG((CVR_MJR, MOD_DAL, " CDI_ISSUE_10_SUPPORT: Using VIEWPORT_SET_WINDOWS_EX"));
    osdwindow.id = VIEWPORT_WINDOW_ID_INPUT | VIEWPORT_WINDOW_ID_OUTPUT;
#else
    ViewportWindows osdwindow;
    op_code_VIEWPORT_SET_WINDOWS = VIEWPORT_SET_WINDOWS;
    DBG((CVR_MJR, MOD_DAL, " CDI issue 10 NOT supported: Using VIEWPORT_SET_WINDOWS"));
#endif

    osdwindow.input.dimension.width     = inputViewportWindow->width;
    osdwindow.input.dimension.height    = inputViewportWindow->height;
    osdwindow.input.type                = SURFACE_WINDOW_COORDINATE_TYPE_PIXEL;
    osdwindow.input.position.x          = inputViewportWindow->x;
    osdwindow.input.position.y          = inputViewportWindow->y;
    osdwindow.output.dimension.width    = outputViewportWindow->width;
    osdwindow.output.dimension.height   = outputViewportWindow->height;
    osdwindow.output.type               = SURFACE_WINDOW_COORDINATE_TYPE_PIXEL;
    osdwindow.output.position.x         = outputViewportWindow->x;
    osdwindow.output.position.y         = outputViewportWindow->y;


    DBG((CVR_MJR, MOD_DAL, "Input: (%d, %d) %dX%d, Output: (%d, %d) %dX%d ",
        inputViewportWindow->x, inputViewportWindow->y, inputViewportWindow->width, inputViewportWindow->height,
        outputViewportWindow->x, outputViewportWindow->y, outputViewportWindow->width, outputViewportWindow->height));

    rv = IOCTL(viewport_fd,op_code_VIEWPORT_SET_WINDOWS,&osdwindow);
    if(rv != CDI_OK)
    {
        DBG((CVR_ERR, MOD_DAL, "CdiSetOSDInputOutputwindow: ioctl VIEWPORT_SET_WINDOWS Failed Errno - %d Ret value - %d\n",errno,rv));
    }
    else
    {
        DBG((CVR_MJR, MOD_DAL, "CdiSetOSDInputOutputwindow: ioctl VIEWPORT_SET_WINDOWS success\n"));
        rv = ERR_DAVINCI_OK;
    }

    return rv;
}
static int32_t CdiReconfigureHDOutputSurface(uint16_t width, uint16_t height, uint16_t act_output_scrn_width, uint16_t act_output_scrn_height, uint32_t resolution)
{
    SurfaceConfiguration config = {0};
    int32_t temp_fd = CDI_INVALID_SURFACE;
    int32_t retval = ERR_DAVINCI_OK;
    DavinciRect inputViewportWindow = {0};
    DavinciRect outputViewportWindow = {0};
    int32_t hd_viewport_fd = CDI_INVALID_SURFACE;
    char name[NDS_MAX_DEV_LENGTH] = {0};
    uint32_t functionalityMask = 0;
    uint8_t globalAlphaMax = 0;
    uint8_t numSurfaceConnections = 0;
    OSDSURFACE OSDsurface = {0};
#ifndef OSD_REFRESH_TIMER_USED
    OS_STATUS os_status = OS_NO_ERR;
#endif
    DavinciRect rectUpdate_HDOut = {0,0,0,0};
    #ifdef GRAPHICS_SYNC_REFRESH_FLIP_MODEL
    OperationArea opArea = {{{0}}};
    #endif /* GRAPHICS_SYNC_REFRESH_FLIP_MODEL */
    int cdiErr = 0;
    int flags = O_RDWR;
#if defined(GRAPHICS_OTT_APPS_DEVICE_SHARING_ENABLED) && defined(O_CLOEXEC)
    flags = flags | O_CLOEXEC;
#endif

    DBG((CVR_MJR, MOD_DAL,">>CdiReconfigureHDOutputSurface :: w:%d h:%d, act_output_scrn_width:%d,act_output_scrn_height %d resolution:%d \n\n ", width, height, act_output_scrn_width,
         act_output_scrn_height, resolution));

    inputViewportWindow.width   = width;
    inputViewportWindow.height  = height;
    outputViewportWindow.width  = act_output_scrn_width;
    outputViewportWindow.height = act_output_scrn_height;
    /* REMOVE THE HD VIEWPORT FROM BLENDER LIST */
    if((retval = HDI2CDIEnableOSD(0,f_OSDViewports[OSD_VIEWPORT_HD].viewport_num, FALSE )) != OK)
    {
        DBG((CVR_ERR, MOD_DAL, " Failed:: Couldn't disable HD viewport. viewport no - %d",f_OSDViewports[0].viewport_num));
        return ERR_DAVINCI_FAILED;
    }

    /* CLOSE THE HD VIEWPORT */
    hd_viewport_fd = f_OSDViewports[OSD_VIEWPORT_HD].viewport_fd;
    cdi_viewportLock(0);
    retval = close(hd_viewport_fd);
    if(retval != CDI_OK)
    {
        DBG((CVR_ERR, MOD_DAL, " Failed:: Not able to close HD viewport fd - %d errno - %d rv - %d",hd_viewport_fd,errno,retval));
        cdi_viewportUnLock();
        return ERR_DAVINCI_FAILED;
    }

    /* RE-CONFIGURE PRIMARY SURFACE 0 */
#ifdef USE_CLUT8
    config.pixelFormat       = PIXEL_FORMAT_CLUT8;
    config.clutFormat        = PIXEL_FORMAT_ARGB32_PACKED;
#else
#ifdef ENABLE_DV3_OPENGL_MODE
    config.pixelFormat       = PIXEL_FORMAT_ABGR_8888_PACKED /* brb - changed for opengle support PIXEL_FORMAT_ARGB_8888_PACKED_PREMULT */;
#else
    config.pixelFormat       = PIXEL_FORMAT_ARGB_8888_PACKED_PREMULT;
#endif
    config.clutFormat        = 0;
#endif

    config.dimension.width  = width;
    config.dimension.height = height;

    surface_getOSDSurfaceParameters(&OSDsurface, OSD_SURFACE_PRIMARY_HD_0);
    DBG((CVR_MJR, MOD_DAL, " for fd - %d",OSDsurface.surface_fd));
    cdiErr = IOCTL(OSDsurface.surface_fd, SURFACE_CONFIGURE, &config);
    if (cdiErr != CDI_OK)
    {
        DBG((CVR_ERR, MOD_DAL, " Failed:: SURFACE_CONFIGURE ioctl failed, errno = %d", errno));
        cdi_viewportUnLock();
        return ERR_DAVINCI_FAILED;
    }
    else
    {
        DBG((CVR_MJR, MOD_DAL, "  OSD_SURFACE_PRIMARY_HD_0 surface configured\n"));
    }
#ifdef GRAPHICS_SYNC_REFRESH_FLIP_MODEL
    surface_getOSDSurfaceParameters(&OSDsurface, OSD_SURFACE_PRIMARY_HD_1);

    /* RE-CONFIGURE PRIMARY SURFACE 1 */
    cdiErr = IOCTL(OSDsurface.surface_fd, SURFACE_CONFIGURE, &config);

    if(cdiErr != CDI_OK)
    {
        DBG((CVR_ERR, MOD_DAL, " OSD_SURFACE_PRIMARY_HD_1 Failed:: SURFACE_CONFIGURE ioctl failed, errno = %d", errno));
        cdi_viewportUnLock();
        return ERR_DAVINCI_FAILED;
    }
    else
    {
        DBG((CVR_MJR, MOD_DAL, "  OSD_SURFACE_PRIMARY_HD_1 surface configured\n"));
    }

    opArea.dstArea.position.x = 0;
    opArea.dstArea.position.y = 0;
    opArea.dstArea.dimension.width = config.dimension.width;
    opArea.dstArea.dimension.height = config.dimension.height;

    DBG((CVR_MJR, MOD_DAL, "clear second PrimaryHDOutputSurface:: PRIMARY HD XYWH[%d %d %d %d]",
                            opArea.dstArea.position.x,
                            opArea.dstArea.position.y,
                            opArea.dstArea.dimension.width,
                            opArea.dstArea.dimension.height));

    CDIClearOSDBuffer(opArea, surface_getPointerToPrimaryHDBuffEx1());
#endif /* GRAPHICS_SYNC_REFRESH_FLIP_MODEL */

    /* RE-OPEN HD VIEWPORT */
    sprintf(name, "%s%u", VIEWPORT_PATH_X, f_OSDViewports[OSD_VIEWPORT_HD].viewport_num);
    temp_fd = open(name, flags);
    if(temp_fd == CDI_INVALID)
    {
        DBG((CVR_ERR, MOD_DAL, " Failed:: Can't open %s Device, errno = %u", name, errno));
        cdi_viewportUnLock();
        return ERR_DAVINCI_FAILED;
    }

    /*Get the viewport capabilities for the above fd */
    if((retval = cdiviewport_getCapabilities(temp_fd, &functionalityMask, &globalAlphaMax, &numSurfaceConnections)) != ERR_DAVINCI_OK)
    {
        DBG((CVR_ERR, MOD_DAL, " Failed:: viewport - %d",f_OSDViewports[0].viewport_num));
        retval = ERR_DAVINCI_FAILED;
    }
#ifdef ENABLE_DV3_OPENGL_MODE
    if(retval == ERR_DAVINCI_OK && (functionalityMask & VIEWPORT_FEATURE_EGL))
#else
    if(retval == ERR_DAVINCI_OK && (functionalityMask & VIEWPORT_FEATURE_GFX))
#endif
    {
        DBG((CVR_MJR, MOD_DAL, ":: Viewport %d is OSD Viewport",f_OSDViewports[OSD_VIEWPORT_HD].viewport_num));
        f_OSDViewports[OSD_VIEWPORT_HD].viewport_fd  = temp_fd;
    }

    /* Clear the HD surface  */
    clearPrimaryHDOutputSurfaceRect(0, 0, config.dimension.width, config.dimension.height);

    /* Attach the viewport to Surface */
    retval = CdiAttachViewportAndSurface(OSD_VIEWPORT_HD, init_getPrimaryHD0SurfaceID(), inputViewportWindow, outputViewportWindow);
    if(retval != OK)
    {
        DBG((CVR_ERR, MOD_DAL, ":: Not able to attach HD viewport %d to HD surface %d retval %d",OSD_VIEWPORT_HD, init_getPrimaryHD0SurfaceID(), retval));
    }

    /* ADD THE HD VIEWPORT FROM BLENDER LIST */
    if((retval = HDI2CDIEnableOSD(0,f_OSDViewports[OSD_VIEWPORT_HD].viewport_num, TRUE)) != OK)
    {
        DBG((CVR_ERR, MOD_DAL, " Failed:: Couldn't enable HD viewport. viewport no - %d",f_OSDViewports[OSD_VIEWPORT_HD].viewport_num));
    }
    cdi_viewportUnLock();


    /*Adding the rectangle to update*/
    rectUpdate_HDOut.x=0;
    rectUpdate_HDOut.y=0;
    rectUpdate_HDOut.width = getCdiDeviceAttributes(DAVINCI_INPUT_SCREEN_WIDTH);
    rectUpdate_HDOut.height = getCdiDeviceAttributes(DAVINCI_INPUT_SCREEN_HEIGHT);
    CDI_Update_DirtyRect(rectUpdate_HDOut);

    /*Set the dirty bit */
    surface_setOnscreenDirtyStatus(TRUE);
#ifndef OSD_REFRESH_TIMER_USED
    if((os_status = OSQPostPayload(OSD_EV_QUEUE, OSDREFRESH_EV_REFRESH, NULL, 0)) != OS_NO_ERR)
    {
        DBG((CVR_ERR, MOD_DAL, "CDISurface_generic_enable:: OSDREFRESH_EV_REFRESH posting failed OS_Status - %d",os_status));
    }
#endif
    return retval;
}

int32_t CdiAttachViewportAndSurface(int8_t viewport_index, int8_t surface_no, DavinciRect inputViewportWindow, DavinciRect outputViewportWindow)
{
    ViewportAttach viewport_attach = {0};
    int32_t status = ERR_DAVINCI_FAILED;
    uint32_t functionalityMask=0;
    uint8_t globalAlphaMax = 0;
    uint8_t numSurfaceConnections = 0;
    uint32_t version = 0;

    viewport_attach.flipFlag    = VIEWPORT_FLIP_NONE;
    viewport_attach.surfaceId    = surface_no;
    DBG((CVR_MJR, MOD_DAL, ">>SurfaceID %d, ViewportID %d, viewportfd:%d\n output x:%d, y:%d, %dX%d\n",viewport_attach.surfaceId,f_OSDViewports[viewport_index].viewport_num, f_OSDViewports[viewport_index].viewport_fd, outputViewportWindow.x, outputViewportWindow.y, outputViewportWindow.width, outputViewportWindow.height));
    DBG((CVR_MJR, MOD_DAL, "f_OSDViewports[OSD_VIEWPORT_ENUM: %d]", viewport_index));

    cdi_viewportLock(0);
    if(f_OSDViewports[viewport_index].viewport_fd != -1 && surface_no != -1)
    {
        if( cdiviewport_getCapabilities(f_OSDViewports[viewport_index].viewport_fd, &functionalityMask, &globalAlphaMax, &numSurfaceConnections) != ERR_DAVINCI_OK)
        {
            DBG((CVR_ERR, MOD_DAL, "ERROR: ioctl VIEWPORT_ATTACH_SURFACE FAILED errno %d",errno));
        }

        if( cdiviewport_getCapabilitiesVersion(f_OSDViewports[viewport_index].viewport_fd, &version) != ERR_DAVINCI_OK)
        {
            DBG((CVR_ERR, MOD_DAL, "ERROR: ioctl VIEWPORT_GET_CAPS_EX_VERSIONS FAILED errno %d",errno));
        }

        status = IOCTL(f_OSDViewports[viewport_index].viewport_fd,VIEWPORT_ATTACH_SURFACE,&viewport_attach);

        if(status != OK)
        {
            status = ERR_DAVINCI_FAILED;
            DBG((CVR_ERR, MOD_DAL, "ERROR: ioctl VIEWPORT_ATTACH_SURFACE FAILED errno %d",errno));
        }
        else
        {
            status = ERR_DAVINCI_OK;
            DBG((CVR_MJR, MOD_DAL, "OK"));
        }
        if(status == ERR_DAVINCI_OK)
        {
            status = CdiSetOSDInputOutputwindow(f_OSDViewports[viewport_index].viewport_fd, &inputViewportWindow, &outputViewportWindow);
            cdiviewport_setHlgGain(f_OSDViewports[viewport_index].viewport_fd, functionalityMask, version);
        }
        DBG((CVR_MJR, MOD_DAL, "<<CdiAttachViewportAndSurface returns status %d",status));
    }
    else
    {
        DBG((CVR_MJR, MOD_DAL, "<<ERROR: Illegal viewport fd or surface number. FAILED!"));
    }
    cdi_viewportUnLock();
    return status;
}
int32_t cdi_getosdformat(uint32_t  *osdformat)
{
    *osdformat = (uint32_t)GenUtil_GetSystemPixelFormat();
    return OK;
}

uint32_t Getosd_bpp(void)
{
    uint32_t osd_Bpp = 4;
    int8_t OSDPixelFormat = GenUtil_GetSystemPixelFormat();
    switch(OSDPixelFormat)
    {
        case DAVINCI_PIXEL_FORMAT_ARGB32_PACKED:
        case DAVINCI_PIXEL_FORMAT_ARGB32_PACKED_PREMULT:
            osd_Bpp = BYTES_PER_PIXEL_ARGB32;
            break;
        case DAVINCI_PIXEL_FORMAT_CLUT8:
            osd_Bpp = BYTES_PER_PIXEL_CLUT8;
            break;
        default:
            break;
    }
    return osd_Bpp;
}

int32_t freezeOSD(void)
{
    DavinciDynamicPlaneNode *plane = NULL;
    osd_surface *OSDOnscreen = surface_getPointerToOnscreenParameters();

    DBG((CVR_MJR, MOD_DAL, "freezeOSD : enter\n"));
    OSDOnscreen->isFrozen = TRUE;
    OSDOnscreen->freezeCount++;
    plane = DavinciPlane_getLoadingPlane();
    if (plane != NULL && OSDOnscreen->freezeCount == 1)
    {
        backupBackbufferToLoadingPlane(plane);
    }
#ifdef ENABLE_DV3_OPENGL_MODE
	/*Bonnie: Added this to avoid the flicker issue during App-Canvas update.
	Need to get the proper fix from Broadcom, as glFinish() should ensure that
	execution of gl commands are complete while getting out of Refresh task.*/
 //   DBG((CVR_ERR, MOD_DAL, "freezeOSD :wsits 50ms to avoid opengl flicker issue\n"));
//	usleep(50000);

	EGLAdapter_lock2kAppCanvas();
#endif
    DBG((CVR_MJR, MOD_DAL, "freezeOSD: ret val = %d\n", ERR_DAVINCI_OK));
    return ERR_DAVINCI_OK;
}

int32_t unfreezeOSD(void)
{
    int32_t rc = ERR_DAVINCI_FAILED;
    osd_surface *OSDOnscreen = surface_getPointerToOnscreenParameters();

    DBG((CVR_MJR, MOD_DAL, "unfreezeOSD : enter\n"));
    if(OSDOnscreen->freezeCount == 0)
    {
        rc = ERR_DAVINCI_NO_ACTION;
    }
    else
    {
        OSDOnscreen->freezeCount--;
        if(OSDOnscreen->freezeCount == 0)
        {
            OSDOnscreen->isFrozen = FALSE;
#ifdef ENABLE_DV3_OPENGL_MODE
            EGLAdapter_unLock2kAppCanvas();
#endif
            if (genutil_getDirtyRectUpdatedCount() > 0) /* Refresh id dirty rectangle is nonzero. Loading plane is a possible usecase */
            {
                OSDOnscreen->dirty = TRUE;
            }
        }
        rc = ERR_DAVINCI_OK;
    }
    DBG((CVR_MJR, MOD_DAL, "unfreezeOSD: ret val = %d\n", rc));
    return rc;
}

#ifdef GRAPHICS_SYNC_REFRESH_FLIP_MODEL
/* Returns file descriptor of HD OSD Viewport */
uint32_t CDIGetHDOSDViewportFD(void)
{
    return f_OSDViewports[OSD_VIEWPORT_HD].viewport_fd;
}
#endif /* GRAPHICS_SYNC_REFRESH_FLIP_MODEL */

/********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : CDIClearOSDBuffer                                                                                           *
 *                                                                                                                              *
 *  Description   : This API shall be used to clear the given OSD buffer with the given rectangle                               *
 *                                                                                                                              *
 *  Returns       : returns the proper error code                                                                               *
 *                                                                                                                              *
 ********************************************************************************************************************************/

static int32_t CDIClearOSDBuffer(OperationArea opArea, BlitterBufferEx *dstBuffer)
{
#ifdef ENABLE_DV3_OPENGL_MODE
	return ERR_DAVINCI_OK;
#endif
    BlitterOperation blitterOp = {0};
    int32_t status = ERR_DAVINCI_FAILED;
    BlitterFillAreaOperation fillAreaOp = {{0}};

    blitterOp.parameters = (void*)&fillAreaOp;
    if ((status = blitter_populateOperations(NULL,NULL,dstBuffer,&opArea,TRANSPARENT_COLOUR,
                                                ALPHA_MAX,0,BLITTER_OPERATION_FILL_AREA,&blitterOp)) == ERR_DAVINCI_OK)
    {
        status = blitter_executeOperationList(&blitterOp, 1);
        DBG((CVR_MJR, MOD_DAL, "cdi_hd.c:: CDIClearOSDBufferr Cleared status[%d]\n", status));
    }
    else
    {
        DBG((CVR_ERR, MOD_DAL, "cdi_hd.c:: CDIClearOSDBufferr Clearing failed \n"));
    }
    return status;
}

/********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : CDIEnableOSDOutput                                                                                          *
 *                                                                                                                              *
 *  Description   : This API shall be used to configure the OSD output behavior.                                                *
 *                                                                                                                              *
 *  Returns       : returns the proper error code                                                                                                         *
 *                                                                                                                              *
 ********************************************************************************************************************************/

int32_t CDIEnableOSDOutput ( int32_t osdOutput, int8_t enable )
{
    int32_t retval = ERR_DAVINCI_BADPARAM;
    int8_t IsInputSucess = TRUE;
    OperationArea opArea = {{{0}}};

    /* Lock the refresh */
    cdi_refreshLock(0);

    /* Validating the input parameteres */
    if ( ( ( osdOutput == CONFIGURE_OSD_OUTPUT_PORT_SD ) || ( osdOutput == CONFIGURE_OSD_OUTPUT_PORT_HD ) )
            && ( ( enable == TRUE ) || ( enable == FALSE ) ) )
    {
        /* Validate the input parameter to check whether the SD AND HD Output are disabled*/
        if ( ( enable == FALSE ) && ( osdOutput == CONFIGURE_OSD_OUTPUT_PORT_SD ) )
        {
            if ( f_isHDOSDConfigured == FALSE )
            {
                IsInputSucess = FALSE;
            }
        }

        if ( ( enable == FALSE ) && ( osdOutput == CONFIGURE_OSD_OUTPUT_PORT_HD ) )
        {
            if ( f_isSDOSDConfigured == FALSE )
            {
                IsInputSucess = FALSE;
            }
        }

        /* Assuming the input parameter is correct */
        if ( IsInputSucess == TRUE )
        {
            /* Set the appropriate value to the appropriate variable */
            if ( osdOutput == CONFIGURE_OSD_OUTPUT_PORT_SD )
            {
                f_isSDOSDConfigured = enable;
            }
            else
            {
                f_isHDOSDConfigured = enable;
            }

            DBG((CVR_MJR, MOD_DAL, "cdi_hd.c:: CDIEnableOSDOutput SDOSD[%d] HDOSD[%d]\n", f_isSDOSDConfigured, f_isHDOSDConfigured ));

            /* Clear the screen if the Output port are disabled */
            if ( f_isSDOSDConfigured == FALSE )
            {
                opArea.dstArea.position.x           = 0;
                opArea.dstArea.position.y           = 0;
                opArea.dstArea.dimension.width      = SD_PAL_SCREEN_WIDTH;
                opArea.dstArea.dimension.height     = GenUtil_getSDHeight();

                /*Clear the screen with the transparent color */
                CDIClearOSDBuffer ( opArea, surface_getPointerToPrimarySDBuffEx() );
            }
            else if ( f_isHDOSDConfigured == FALSE )
            {
                opArea.dstArea.position.x           = 0;
                opArea.dstArea.position.y           = 0;
                opArea.dstArea.dimension.width = INPUT_OSD_MAX_WIDTH;
                opArea.dstArea.dimension.height = INPUT_OSD_MAX_HEIGHT;


#ifndef ENABLE_DV3_OPENGL_MODE
                /*Clear the screen with the transparent color */
                CDIClearOSDBuffer ( opArea, surface_getPointerToPrimaryHDBuffEx0() );
#endif
            }

            surface_setOnscreenDirtyStatus(TRUE);
            retval = ERR_DAVINCI_OK;
        }
        else
        {
            DBG((CVR_ERR, MOD_DAL, "cdi_hd.c:: CDIEnableOSDOutput Input Paramter is Invalid\n" ));
        }
    }
    /* UnLock the refresh before returning */
    cdi_refreshUnLock();

    return retval;
}

/********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : CDIIsOSDOutputEnabled                                                                                       *
 *                                                                                                                              *
 *  Description   : This API shall be used to know whether an OSD output is currently enabled.                                  *
 *                                                                                                                              *
 *  Returns       : returns the proper error code                                                                               *
 *                                                                                                                              *
 ********************************************************************************************************************************/

int32_t CDIIsOSDOutputEnabled (int32_t osdOutput, int8_t * isOSDEnabled)
{
    int32_t retval = ERR_DAVINCI_BADPARAM;

    /* Lock the refresh */
    cdi_refreshLock(0);

    /* Check for the input parameters */
    if ( isOSDEnabled != NULL )
    {
        /* Assign the corresponding values to the output port */
        if ( osdOutput == CONFIGURE_OSD_OUTPUT_PORT_SD )
        {
            /* Assign the SD Ouput Port Value */
            *isOSDEnabled   = f_isSDOSDConfigured;
            retval          = ERR_DAVINCI_OK;
        }
        else if ( osdOutput == CONFIGURE_OSD_OUTPUT_PORT_HD )
        {
            /* Assign the HD Ouput Port Value*/
            *isOSDEnabled   = f_isHDOSDConfigured;
            retval          = ERR_DAVINCI_OK;
        }

        DBG((CVR_MJR, MOD_DAL, "cdi_hd.c:: CDIIsOSDOutputEnabled Viewport[%d] Status[%d]\n", osdOutput, *isOSDEnabled ));
    }
    else
    {
        DBG((CVR_ERR, MOD_DAL, "cdi_hd.c:: CDIIsOSDOutputEnabled Invalid Argument\n"));
    }

    /* UnLock the refresh before returning*/
    cdi_refreshUnLock();
    return retval;
}

static void clearPrimaryHDOutputSurface(void)
{
    OperationArea opArea = {{{0}}};

    opArea.dstArea.position.x = 0;
    opArea.dstArea.position.y = 0;
    opArea.dstArea.dimension.width = getCdiDeviceAttributes(CDI_SURFACE_HD_WIDTH);
    opArea.dstArea.dimension.height = getCdiDeviceAttributes(CDI_SURFACE_HD_HEIGHT);

    DBG((CVR_MJR, MOD_DAL, "clearPrimaryHDOutputSurface:: PRIMARY HD XYWH[%d %d %d %d]\n",
                        opArea.dstArea.position.x,
                        opArea.dstArea.position.y,
                        opArea.dstArea.dimension.width,
                        opArea.dstArea.dimension.height));

#ifndef ENABLE_DV3_OPENGL_MODE
                /*Clear the screen with the transparent color */

    CDIClearOSDBuffer(opArea, surface_getPointerToPrimaryHDBuffEx0());
#endif

}

void clearPrimaryHDOutputSurfaceRect(uint16_t x, uint16_t y, uint16_t width, uint16_t height)
{
    OperationArea opArea = {{{0}}};

    opArea.dstArea.position.x = x;
    opArea.dstArea.position.y = y;
    opArea.dstArea.dimension.width = width;
    opArea.dstArea.dimension.height = height;

    DBG((CVR_MJR, MOD_DAL, "clearPrimaryHDOutputSurface:: PRIMARY HD XYWH[%d %d %d %d]\n",
        opArea.dstArea.position.x,
        opArea.dstArea.position.y,
        opArea.dstArea.dimension.width,
        opArea.dstArea.dimension.height));

#ifndef ENABLE_DV3_OPENGL_MODE
    CDIClearOSDBuffer(opArea, surface_getPointerToPrimaryHDBuffEx0());
#endif
}
#ifdef GRAPHICS_SYNC_REFRESH_FLIP_MODEL
void clearPrimaryHDBuffEx1OutputSurfaceRect(uint16_t x, uint16_t y, uint16_t width, uint16_t height)
{
    OperationArea opArea = {{{0}}};
    opArea.dstArea.position.x = x;
    opArea.dstArea.position.y = y;
    opArea.dstArea.dimension.width = width;
    opArea.dstArea.dimension.height = height;
    DBG((CVR_MJR, MOD_DAL, "clearPrimaryHDBuffEx1OutputSurfaceRect:: PRIMARY HD XYWH[%d %d %d %d]\n",
                                    opArea.dstArea.position.x,
                                    opArea.dstArea.position.y,
                                    opArea.dstArea.dimension.width,
                                    opArea.dstArea.dimension.height));
    CDIClearOSDBuffer(opArea, surface_getPointerToPrimaryHDBuffEx1());
}
#endif
static void clearPrimarySDOutputSurface(void)
{
    OperationArea opArea = {{{0}}};

    opArea.dstArea.position.x = 0;
    opArea.dstArea.position.y = 0;
    opArea.dstArea.dimension.width = SD_PAL_SCREEN_WIDTH;
    opArea.dstArea.dimension.height = GenUtil_getSDHeight(); /* PAL or NTSC ? */

    DBG((CVR_MJR, MOD_DAL, "clearPrimarySDOutputSurface:: PRIMARY SD XYWH[%d %d %d %d]\n",
                        opArea.dstArea.position.x,
                        opArea.dstArea.position.y,
                        opArea.dstArea.dimension.width,
                        opArea.dstArea.dimension.height));

    CDIClearOSDBuffer(opArea, surface_getPointerToPrimarySDBuffEx());
}

void clearPrimarySDOutputSurfaceRect(uint16_t x, uint16_t y, uint16_t width, uint16_t height)
{
    OperationArea opArea = {{{0}}};

    opArea.dstArea.position.x = x;
    opArea.dstArea.position.y = y;
    opArea.dstArea.dimension.width = width;
    opArea.dstArea.dimension.height = height;

    DBG((CVR_MJR, MOD_DAL, "clearPrimarySDOutputSurface:: PRIMARY SD XYWH[%d %d %d %d]\n",
        opArea.dstArea.position.x,
        opArea.dstArea.position.y,
        opArea.dstArea.dimension.width,
        opArea.dstArea.dimension.height));

    CDIClearOSDBuffer(opArea, surface_getPointerToPrimarySDBuffEx());

}

static void clearBackBuffer(void)
{
    OperationArea opArea = {{{0}}};
	BlitterBufferEx* backbuffExPtr = NULL;
    opArea.dstArea.position.x = 0;
    opArea.dstArea.position.y = 0;
    opArea.dstArea.dimension.width = getCdiDeviceAttributes(DAVINCI_INPUT_SCREEN_WIDTH); /* Size is same as onscreen size */
    opArea.dstArea.dimension.height = getCdiDeviceAttributes(DAVINCI_INPUT_SCREEN_HEIGHT);

    DBG((CVR_MJR, MOD_DAL, "clearBackBuffer:: BACKBUFFER XYWH[%d %d %d %d]\n",
                        opArea.dstArea.position.x,
                        opArea.dstArea.position.y,
                        opArea.dstArea.dimension.width,
                        opArea.dstArea.dimension.height));
	backbuffExPtr = init_getPointerToBackbuffEx();
    CDIClearOSDBuffer(opArea, backbuffExPtr);
}

/* Initialize global resolution varibales to deafault values */
void populateDefaultInputOutputResolution(void)
{
    DBG((CVR_MJR, MOD_DAL, ""));

    if (cdiblender_isSDBlenderAvailable())
    {
//TODO need to check whether this change is required with the latest drivers or not.
// If the input resolution and output resolution is not matching then the EPG tries to
// destroy the CDI Surface and reconfigure it again. Since we are creating the EGLWindow
// from CDI surface nothing will be displayed on screen.
#ifdef ENABLE_DV3_OPENGL_MODE
        f_input_resolution = GRAPHICS_RESOLUTION_HD_720p;

        setCdiDeviceAttributes(DAVINCI_INPUT_SCREEN_WIDTH, HD_720P_SCREEN_WIDTH);
        setCdiDeviceAttributes(DAVINCI_INPUT_SCREEN_HEIGHT, HD_720P_SCREEN_HEIGHT);
#else
#ifdef GRAPHICS_SD_VIDEO_STANDARD_NTSC
        f_input_resolution = GRAPHICS_RESOLUTION_SD_NTSC;
#else
        f_input_resolution = GRAPHICS_RESOLUTION_SD_PAL;
#endif
        setCdiDeviceAttributes(DAVINCI_INPUT_SCREEN_WIDTH, SD_PAL_SCREEN_WIDTH);
        setCdiDeviceAttributes(DAVINCI_INPUT_SCREEN_HEIGHT, GenUtil_getSDHeight());
#endif
        if (cdiblender_isHDBlenderAvailable())
        {
#ifdef ENABLE_DV3_OPENGL_MODE
            f_output_resolution = GRAPHICS_RESOLUTION_HD_720p;
            setCdiDeviceAttributes(CDI_SURFACE_HD_WIDTH, HD_720P_SCREEN_WIDTH);
            setCdiDeviceAttributes(CDI_SURFACE_HD_HEIGHT, HD_720P_SCREEN_HEIGHT);
            setCdiDeviceAttributes(CDI_VIEWPORT_HD_OUTPUT_WINDOW_WIDTH, HD_720P_SCREEN_WIDTH);
            setCdiDeviceAttributes(CDI_VIEWPORT_HD_OUTPUT_WINDOW_HEIGHT, HD_720P_SCREEN_HEIGHT);
#else
            f_output_resolution = GRAPHICS_RESOLUTION_HD_1080i;
            setCdiDeviceAttributes(CDI_SURFACE_HD_WIDTH, SD_PAL_SCREEN_WIDTH);
            setCdiDeviceAttributes(CDI_SURFACE_HD_HEIGHT, HD_1080P_SCREEN_HEIGHT);
            setCdiDeviceAttributes(CDI_VIEWPORT_HD_OUTPUT_WINDOW_WIDTH, HD_1080P_SCREEN_WIDTH);
            setCdiDeviceAttributes(CDI_VIEWPORT_HD_OUTPUT_WINDOW_HEIGHT, HD_1080P_SCREEN_HEIGHT);
#endif
            resetHDSafeArea();
        }
        else
        {
#ifdef GRAPHICS_SD_VIDEO_STANDARD_NTSC
            f_output_resolution = GRAPHICS_RESOLUTION_SD_NTSC;
#else
            f_output_resolution = GRAPHICS_RESOLUTION_SD_PAL;
#endif
            setCdiDeviceAttributes(CDI_SURFACE_HD_WIDTH, SD_PAL_SCREEN_WIDTH);
            setCdiDeviceAttributes(CDI_SURFACE_HD_HEIGHT, GenUtil_getSDHeight());
            setCdiDeviceAttributes(CDI_VIEWPORT_HD_OUTPUT_WINDOW_WIDTH, SD_PAL_SCREEN_WIDTH);
            setCdiDeviceAttributes(CDI_VIEWPORT_HD_OUTPUT_WINDOW_HEIGHT, GenUtil_getSDHeight());
        }

        daVinci2D_SetSDOutputArea(0, 0, getCdiDeviceAttributes(DAVINCI_INPUT_SCREEN_WIDTH), getCdiDeviceAttributes(DAVINCI_INPUT_SCREEN_HEIGHT));

    }
    else if (cdiblender_isHDBlenderAvailable())
    {
        f_input_resolution = GRAPHICS_RESOLUTION_HD_720p;
        setCdiDeviceAttributes(DAVINCI_INPUT_SCREEN_WIDTH, HD_720P_SCREEN_WIDTH);
        setCdiDeviceAttributes(DAVINCI_INPUT_SCREEN_HEIGHT, HD_720P_SCREEN_HEIGHT);

        f_output_resolution = GRAPHICS_RESOLUTION_HD_1080i;
        setCdiDeviceAttributes(CDI_SURFACE_HD_WIDTH, HD_720P_SCREEN_WIDTH); /* before upscaling */

#ifdef  GRAPHICS_VIEWPORT_SUPPORT_VERTICAL_SCALING
        if(OSDHDViewport_isVerticalUpScaleSupported())
        {
            setCdiDeviceAttributes(CDI_SURFACE_HD_HEIGHT, HD_720P_SCREEN_HEIGHT);
        }
        else
#endif
        {
            setCdiDeviceAttributes(CDI_SURFACE_HD_HEIGHT, HD_1080P_SCREEN_HEIGHT);
        }
        setCdiDeviceAttributes(CDI_VIEWPORT_HD_OUTPUT_WINDOW_WIDTH, HD_1080P_SCREEN_WIDTH); /* After upscaling at blender level */
        setCdiDeviceAttributes(CDI_VIEWPORT_HD_OUTPUT_WINDOW_HEIGHT, HD_1080P_SCREEN_HEIGHT);
        resetHDSafeArea();
    }
    else
    {
        /* No blenders are availble in Evolution , assume default resolution */
        f_input_resolution = GRAPHICS_RESOLUTION_HD_720p;
        setCdiDeviceAttributes(DAVINCI_INPUT_SCREEN_WIDTH, HD_720P_SCREEN_WIDTH);
        setCdiDeviceAttributes(DAVINCI_INPUT_SCREEN_WIDTH, HD_720P_SCREEN_HEIGHT);
        f_output_resolution = 0;
        setCdiDeviceAttributes(CDI_SURFACE_HD_WIDTH, 0);/* before upscaling */
        setCdiDeviceAttributes(CDI_SURFACE_HD_HEIGHT, 0);
        setCdiDeviceAttributes(CDI_VIEWPORT_HD_OUTPUT_WINDOW_WIDTH, 0);
        setCdiDeviceAttributes(CDI_VIEWPORT_HD_OUTPUT_WINDOW_HEIGHT, 0);
    }
}


/* Graphics heap memory used as CMM Partition */
uint32_t getGraphicsCMMPartitionSize(void)
{
    return f_davinci_cmm_partition_size;
}

void setGraphicsCMMPartitionSize(uint32_t size)
{
    f_davinci_cmm_partition_size = size;
    DBG((CVR_MJR, MOD_DAL, "setGraphicsCMMPartitionSize(%d) (you should see this debug only once)",size));
}

int32_t CDI_SetPixelFormat(uint8_t *driverType, uint32_t  pixelFormat )
{
    int32_t rc = ERR_DAVINCI_BADPARAM;
    if (!strcmp("VISIBLE_SCREEN", (const char *)driverType))
    {
        BlitterBufferEx* ptrBuffEx = surface_getPointerToOnscreenBuffEx();
        ptrBuffEx->buffer.bitmap.pixelFormat = PIXEL_FORMAT_DAVINCI_2_CDI( pixelFormat );
        rc = ERR_DAVINCI_OK;
    }
    else if (!strcmp("OFF_SCREEN", (const char *)driverType))
    {
        BlitterBufferEx* ptrBuffEx = surface_getPointerToOffscreenBuffEx();
        ptrBuffEx->buffer.bitmap.pixelFormat = PIXEL_FORMAT_DAVINCI_2_CDI( pixelFormat );
        rc = ERR_DAVINCI_OK;
    }
    return rc;
}

void OSDViewport_closeAllGfxViewports(void)
{
 /*Close the Graphics Opened and Configured Viewports*/
    int32_t retval = ERR_DAVINCI_OK;

    cdi_viewportLock(0);
    if(f_OSDViewports[OSD_VIEWPORT_HD].viewport_fd != CDI_INVALID_DEVICE )
    {
         HDI2CDIEnableOSD(0,f_OSDViewports[OSD_VIEWPORT_HD].viewport_num, FALSE);
         retval = close(f_OSDViewports[OSD_VIEWPORT_HD].viewport_fd);
         f_OSDViewports[OSD_VIEWPORT_HD].viewport_fd = CDI_INVALID_DEVICE;
         if(retval != CDI_OK)
         {
            DBG((CVR_ERR, MOD_DAL, " Failed:: Not able to close HD viewport with  fd - %d rv - %d. Error Ignored\n",f_OSDViewports[OSD_VIEWPORT_HD].viewport_fd,retval));
         }

    }
    else
    {
        DBG((CVR_ERR, MOD_DAL, "OSDViewport_closeAllGfxViewports() Error Ignored: HD Viewport Already closed. \n"));
    }

     if(f_OSDViewports[OSD_VIEWPORT_SD].viewport_fd != CDI_INVALID_DEVICE )
    {
         HDI2CDIEnableOSD(0,f_OSDViewports[OSD_VIEWPORT_SD].viewport_num, FALSE);
         retval = close(f_OSDViewports[OSD_VIEWPORT_SD].viewport_fd);
         f_OSDViewports[OSD_VIEWPORT_SD].viewport_fd = CDI_INVALID_DEVICE;
         if(retval != CDI_OK)
         {
            DBG((CVR_ERR, MOD_DAL, " Failed:: Not able to close SD viewport with  fd - %d rv - %d. Error Ignored\n",f_OSDViewports[OSD_VIEWPORT_HD].viewport_fd,retval));
         }
    }
    else
    {
        DBG((CVR_ERR, MOD_DAL, "OSDViewport_closeAllGfxViewports() Error Ignored:SD Viewport Already closed. \n"));
    }
    cdi_viewportUnLock();
}
/*Function name: OSDHDViewport_isHorizontalUpScaleSupported
*           if yes/true:  Primary HD surface width can be configured based on input resolution.
*           This is to find whether viewpot can scale Horizontal direction ot not.
*           This function has to be called once the viewport details are populated
*           through "cdiviewport_publishAll"
*/

BOOLEAN OSDHDViewport_isHorizontalUpScaleSupported(void)
{
    int rc = 0;
    ViewportScalingCaps vCaps = {0};
    vCaps.pixelFormat = cdi_getDALOSDPixelFormat();

    cdi_viewportLock(0);
    rc = ioctl(f_OSDViewports[OSD_VIEWPORT_HD].viewport_fd,  VIEWPORT_GET_SCALING_CAPS,  &vCaps);
    cdi_viewportUnLock();

    if (vCaps.horizontalUpScaleFactorMax < 3) /* the factor 1920/720 is 2.66. This is minimum required for supported */
    {
        DBG((CVR_MJR, MOD_DAL, "Horizontal UpScale Not Supported"));
        return FALSE;
    }
    else
    {
        DBG((CVR_MJR, MOD_DAL, "Horizontal UpScale Supported"));
        return TRUE;
    }
}
/*Function name: OSDHDViewport_isVerticalUpScaleSupported
*           This is to find whether viewpot can scale vertical direction ot not.
*           if yes/true:  Primary HD surface height can be configured based on input resolution.
*           This function has to be called once the viewport details are populated
*           through "cdiviewport_publishAll"
*/
BOOLEAN OSDHDViewport_isVerticalUpScaleSupported(void)
{
    int rc = 0;
    ViewportScalingCaps vCaps = {0};
    vCaps.pixelFormat = cdi_getDALOSDPixelFormat();

    cdi_viewportLock(0);
    rc = ioctl(f_OSDViewports[OSD_VIEWPORT_HD].viewport_fd,  VIEWPORT_GET_SCALING_CAPS,  &vCaps);
    cdi_viewportUnLock();

    if (vCaps.verticalUpScaleFactorMax <= 2) /* the factor 1920/720 is 2.66. This is minimum required for supported */
    {
        DBG((CVR_MJR, MOD_DAL, "vertical UpScale Not Supported"));
        return FALSE;
    }
    else
    {
        DBG((CVR_MJR, MOD_DAL, "vertical UpScale Supported"));
        return TRUE;
    }
}

static int32_t OSDViewport_getHDViewportScalingCapabilities( uint16_t* horizontalUpScaleFactor, uint16_t* verticalUpScaleFactor)
{
    int32_t rc = ERR_DAVINCI_OK;
    ViewportScalingCaps vCaps = {0};

    if((NULL == horizontalUpScaleFactor) || (NULL == verticalUpScaleFactor))
    {
        DBG((CVR_ERR, MOD_DAL, "OSDViewport_getHDViewportScalingCapabilities:: INVALID PARAMS "));
        return ERR_DAVINCI_BADPARAM;
    }

    vCaps.pixelFormat = cdi_getDALOSDPixelFormat();
    cdi_viewportLock(0);
    rc = IOCTL(f_OSDViewports[OSD_VIEWPORT_HD].viewport_fd,  VIEWPORT_GET_SCALING_CAPS,  &vCaps);
    cdi_viewportUnLock();
    if(rc != CDI_OK)
    {
        DBG((CVR_ERR, MOD_DAL, "OSDViewport_getHDViewportScalingCapabilities: ioctl VIEWPORT_GET_SCALING_CAPS Failed Errno - %d Ret value - %d\n",errno,rc));
        return ERR_DAVINCI_FAILED;
    }

    *horizontalUpScaleFactor = vCaps.horizontalUpScaleFactorMax;
    *verticalUpScaleFactor   = vCaps.verticalUpScaleFactorMax;

    DBG((CVR_MJR, MOD_DAL, "OSDViewport_getHDViewportScalingCapabilities:: HORI FACTOR MAX[%d] VERT FACTOR MAX[%d]",*horizontalUpScaleFactor, *verticalUpScaleFactor));

    return rc;

}


uint32_t getNetFrontCMMPartitionSize(void)
{
    return f_davinci_netfront_cmm_partition_size;
}

void setNetFrontCMMPartitionSize(uint32_t size)
{
    f_davinci_netfront_cmm_partition_size = size;
    DBG((CVR_MJR, MOD_DAL, "setNetFrontCMMPartitionSize(%d) (you should see this debug only once)",size));
}

uint32_t getWatermarkCMMPartitionSize(void)
{
    return f_davinci_watermark_cmm_partition_size;
}

void setWatermarkCMMPartitionSize(uint32_t size)
{
    f_davinci_watermark_cmm_partition_size = size;
    DBG((CVR_MJR, MOD_DAL, "setWatermarkingCMMPartitionSize(%d) (you should see this debug only once)",size));
}

/*Invalidate the OSD screen ie make full screen refresh forcibily*/
int32_t DAL_InvalidateOSD(void)
{
    DavinciRect dirtyRect = { 0 };

    cdi_refreshLock(0);

    dirtyRect.x      = 0;
    dirtyRect.y      = 0;
    dirtyRect.width  = getCdiDeviceAttributes(DAVINCI_INPUT_SCREEN_WIDTH);
    dirtyRect.height = getCdiDeviceAttributes(DAVINCI_INPUT_SCREEN_HEIGHT);

    /*As it is full screen refresh previous dirty rect is overwritten*/
    genutil_setCurrentDirtyRect(dirtyRect);
    surface_setOnscreenDirtyStatus(TRUE);

    DBG((CVR_MJR, MOD_DAL, "DAL_InvalidateOSD() Invalidate the OSD screen"));
    cdi_refreshUnLock();

    return ERR_DAVINCI_OK;
}

#ifdef GRAPHICS_ENABLE_VIEWPORT_ANTI_FLICKER_FILTER
void CdiViewportEnableAntiflicker(int8_t viewportIndex, uint32_t enableViewPortAntiflickerControl)
{
    uint32_t status = ERR_DAVINCI_OK;
    uint32_t functionalityMask = 0;
    DBG((CVR_MJR, MOD_DAL, "CdiViewportEnableAntiflicker - %d", enableViewPortAntiflickerControl));

    cdi_viewportLock(0);
    if(viewportIndex == OSD_VIEWPORT_SD)
    {
        functionalityMask = getSDViewportCaps();
    }
    if (functionalityMask & VIEWPORT_FEATURE_ANTI_FLICKER_FILTERING)
    {
        status = IOCTL(f_OSDViewports[viewportIndex].viewport_fd, (int)VIEWPORT_ANTI_FLICKER_FILTER_CONTROL, enableViewPortAntiflickerControl);
        DBG((CVR_MJR, MOD_DAL, "CdiViewportEnableAntiflicker applied status - %d", status));
    }
    else
    {
        DBG((CVR_ERR, MOD_DAL, "CdiViewportEnableAntiflicker::fetaure not supported functionalityMask = %x", functionalityMask));
    }
    cdi_viewportUnLock();
}
#endif


BOOLEAN DAL_isScalingPossible(OSD_SURFACE_ENUM srcSurfaceType, int32_t srcWidth,
                           int32_t srcHeight, OSD_SURFACE_ENUM dstSurfaceType, int32_t dstWidth,int32_t dstHeight)
{
    BOOLEAN isScalingSupported = FALSE;
    int32_t srcPixelFormat = GenUtil_GetSystemPixelFormat();
    int32_t dstPixelFormat = GenUtil_GetSystemPixelFormat();

    DBG((CVR_MJR, MOD_DAL, "DAL_isScalingPossible[] - Src Type 0x%x to 0x%x", srcSurfaceType, dstSurfaceType));
    DBG((CVR_MJR, MOD_DAL, "DAL_isScalingPossible[] - %dx%d to %dx%d", srcWidth, srcHeight, dstWidth, dstHeight));


isScalingSupported = Blitter_IsScalingSupported(srcPixelFormat, srcWidth, srcHeight, dstPixelFormat, dstWidth, dstHeight);
    if(FALSE == isScalingSupported)
    {
        DBG((CVR_ERR, MOD_DAL, "Scaling for these values not supported: %dx%d to %dx%d", srcWidth, srcHeight, dstWidth, dstHeight));
    }

    return isScalingSupported;
}

uint32_t DAL_GetBytesPerPixelFromCDIPixelformat(uint32_t cdiPixelFormat)
{
    uint32_t bytesPerPixel = 0;
    DBG((CVR_API, MOD_DAL, "ENTRY:DAL_GetBytesPerPixelFromCDIPixelformat() with cdiPixelFormat = %d",cdiPixelFormat));
    switch(cdiPixelFormat)
    {
        case PIXEL_FORMAT_ARGB_8888_PACKED:
        case PIXEL_FORMAT_ARGB_8888_PACKED_PREMULT:
            bytesPerPixel = BYTES_PER_PIXEL_ARGB32;
            break;
        case PIXEL_FORMAT_ARGB_4444_PACKED:
        case PIXEL_FORMAT_ARGB_4444_PACKED_PREMULT:
            bytesPerPixel = BYTES_PER_PIXEL_ARGB4444;
        case PIXEL_FORMAT_CLUT_8:
            bytesPerPixel = BYTES_PER_PIXEL_CLUT8;
            break;
        default:
            DBG((CVR_WRN, MOD_DAL, "Pixel Format not found"));
    }
    DBG((CVR_API, MOD_DAL, "EXIT:DAL_GetBytesPerPixelFromCDIPixelformat() with BytesPerPixel = %d",bytesPerPixel));
    return bytesPerPixel;
}

void DAL_GetWidthAndHeightForResolution(uint32_t resolution, uint16_t *width, uint16_t *height)
{
    switch (resolution)
    {
        case GRAPHICS_RESOLUTION_SD_NTSC:
        {
            *width = SD_NTSC_SCREEN_WIDTH;
            *height = SD_NTSC_SCREEN_HEIGHT;
            break;
        }
        case GRAPHICS_RESOLUTION_SD_PAL:
        {
            *width = SD_PAL_SCREEN_WIDTH;
            *height = SD_PAL_SCREEN_HEIGHT;
            break;
        }
#ifdef GRAPHICS_HD_OSD
        case GRAPHICS_RESOLUTION_HD_720p:
        {
            *width = HD_720P_SCREEN_WIDTH;
            *height = HD_720P_SCREEN_HEIGHT;
            break;
        }
        case GRAPHICS_RESOLUTION_HD_1080i:
        {
            *width = HD_1080P_SCREEN_WIDTH;
            *height = HD_1080P_SCREEN_HEIGHT;
            break;
        }
#endif
        default:
            DBG((CVR_ERR, MOD_DAL, "ERROR: Couldn't map the resolution"));
            break;
    }

}

