/* *************************************************************************************
*  Copyright (c) 2011  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Task/Module Name    :  Davinci
*  File Name           :  cdi_iframesurface.c
*  Description         :  I-frame related functionality in cdi 
*  Author              :  
*  Originated          :  
*
***************************************************************************************
*
*  Last Modification
*  -------------------------------------------------------
*  $Revision:   $$Author: JanakiramR    $$Date:     $
*
***************************************************************************************/
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <stdio.h>
#include <blitter.h>
#include <surface.h>
#include "cdi.h"
#include "dal_init.h"
#include "cdi_init.h"
#include "genutil.h"
#include "cdi_blitter.h"
#include <iframedecoder.h>
#include <poll.h>
#include <common.h>
#include <decoderstreamformat.h> /* Added for STREAM_FORMAT_MPEG_ES for CDI_ISSUE_6 */
#include "davinciconfig.h"
#include "cdi_stillplane.h"

#ifdef GRAPHICS_IFRAME_CACHE_USED
#include "iframecachemgr.h"
#include "davinciheapcache.h"
#include "cdi_iframecache.h"
#endif

#include "davinci_iframedecoder.h"
#include "davinci_iframesurface.h"
#include "davinci_surface.h"
#include "cdi_stillplane.h"
#include "blit_init.h"
#include "cdi_surface.h"
#ifdef ENABLE_DV3_OPENGL_MODE
#include "davinciPixmapMgr.h"
#endif
static int32_t          iframe_surface_fd = CDI_INVALID_SURFACE;
static int8_t           iframe_surface = CDI_INVALID_SURFACE;
static BlitterBufferEx  iframebuffEx = {0};
Dimension iframe_surface_dimension = {0,0};

int32_t iframesurface_attach(uint16_t width, uint16_t height);
int8_t iframesurface_getIFrameSurface(void);

void iframesurface_setSurfaceNumber(int8_t number) /* TODO: Remove this function, and let this module, by itslef find out the surface number */
{
    iframe_surface = number;
}

void iframesurface_setSurfaceFD(int32_t fd) /* TODO: Remove this function, and let this module, by itslef find out the surface_fd */
{
    iframe_surface_fd = fd;
}

int8_t iframesurface_getIFrameSurface(void)
{
    return iframe_surface;
}

void iframesurface_setSurfaceDimension(int32_t width,int32_t  height)
{
    iframe_surface_dimension.width = width;
    iframe_surface_dimension.height = height;
}

void iframesurface_getSurfaceDimension(Dimension *iframe_surf_dimension)
{
    iframe_surf_dimension->width = iframe_surface_dimension.width;
    iframe_surf_dimension->height = iframe_surface_dimension.height;
}

BlitterBufferEx *iframesurface_getSurfaceBlitterBufferEx(void)
{
    return &iframebuffEx;
}

int32_t iframesurface_getSurfaceFD(void)
{
    return iframe_surface_fd;
}

int32_t iframesurface_open(void)
{
    int32_t temp_fd = -1;
    char name[NDS_MAX_DEV_LENGTH] = {0};
    Dimension maxDimension = {0,0};
    BOOLEAN readwrite = FALSE;
    uint16_t retval = ERR_DAVINCI_OK;
    SurfaceCapsV1 caps_surface = {0, 0, 0};
    int flags = O_RDWR;
#if defined(GRAPHICS_OTT_APPS_DEVICE_SHARING_ENABLED) && defined(O_CLOEXEC)
    flags = flags | O_CLOEXEC;
#endif

    DBG((CVR_MJR, MOD_DAL, "iframesurface_open Surface %d Begin\n", iframe_surface));
    if (iframe_surface_fd != CDI_INVALID_SURFACE)
    {
        DBG((CVR_MJR, MOD_DAL, "iframesurface_open Surface %d, surface_fd:%d Already Open\n", iframe_surface, iframe_surface_fd));
    }

    sprintf(name, "%s%u", SURFACE_PATH_X, iframe_surface); 


    temp_fd = open(name, flags);
    if(temp_fd == CDI_INVALID)
    {
        DBG((CVR_ERR, MOD_DAL, "CdiOpenIFrameSurface:: Failed to open surface %d retval=%d", iframe_surface, retval));
        return ERR_DAVINCI_FAILED;
    }

    retval = surface_getInfo(temp_fd, &caps_surface.pixelFormats, &caps_surface.clutFormats,
              &maxDimension, &caps_surface.functionalityMask, &readwrite);

    if(retval != CDI_OK)
    {
        DBG((CVR_ERR, MOD_DAL, "CdiOpenIFrameSurface::   failed for surface %d retval=%d", iframe_surface, retval));
        return ERR_DAVINCI_FAILED;
    }

    if ((caps_surface.functionalityMask & SURFACE_FEATURE_IFRAME) && !((caps_surface.functionalityMask & SURFACE_FEATURE_VIDEO)))
    {
        DBG((CVR_MJR, MOD_DAL, "CdiOpenIFrameSurface:: Surface %d is Iframe Surface\n",iframe_surface));
        //iframe_surface = iframe_surface; // TODO REMOVE THIS 
        iframe_surface_fd = temp_fd;
    }
    else
    {
        retval = ERR_DAVINCI_FAILED;
        DBG((CVR_ERR, MOD_DAL, "CdiOpenIFrameSurface:: FAILED\n"));
    }
    DBG((CVR_MJR, MOD_DAL, "iframesurface_open exit retval=%d \n", retval));
    return retval;
}

void iframesurface_close(void)
{
    /*Close the Iframe surface*/
    if (iframe_surface_fd != CDI_INVALID_SURFACE )
    {
        close(iframe_surface_fd);
        iframe_surface_fd = CDI_INVALID_SURFACE;
    }
    else
    {
        DBG((CVR_ERR, MOD_DAL, "iframesurface_close() Error Ignored: Already closed. \n"));
    }
}

int32_t iframesurface_reconfigure(uint16_t width, uint16_t height)
{
    int32_t                 retval = ERR_DAVINCI_OK;
    uint32_t                pixelFormats;
    uint32_t                 clutFormats;
    uint32_t                functionalityMask;
    Dimension            maxDimension;
    BOOLEAN                 readWrite;
    char                 name[NDS_MAX_DEV_LENGTH];
    int flags = O_RDWR;
#if defined(GRAPHICS_OTT_APPS_DEVICE_SHARING_ENABLED) && defined(O_CLOEXEC)
    flags = flags | O_CLOEXEC;
#endif
    DBG((CVR_MJR, MOD_DAL, "iframesurface_reconfigure enter\n"));

     iframesurface_close();

    sprintf(name, "%s%u", SURFACE_PATH_X, iframe_surface);
    iframe_surface_fd = open(name, flags);
    if(iframe_surface_fd == CDI_INVALID)
    {
        DBG((CVR_ERR, MOD_DAL, "iframesurface_reconfigure:: Failed to open(%s) surface %d retval=%d",name, iframe_surface,retval));
        retval = ERR_DAVINCI_FAILED;
    }

    if((retval = surface_getInfo(iframe_surface_fd, &pixelFormats, &clutFormats, &maxDimension, &functionalityMask, &readWrite)) != ERR_DAVINCI_OK)
    {
        DBG((CVR_ERR, MOD_DAL, "iframesurface_reconfigure:: CdiSurfaceGetInfo failed, result = %d\n", retval));
        return ERR_DAVINCI_FAILED;
    }

    retval |= iframedecoder_close();
    retval |= iframedecoder_open();
    retval |= iframedecoder_configure(STREAM_FORMAT_MPEG_ES);
    
    retval |= iframesurface_attach(width, height);
    DBG((CVR_MJR, MOD_DAL, "Exit iframesurface_reconfigure status=%d  open(%s) \n", retval, name));
    return retval;
}

int32_t iframesurface_new(CDISurface *THIS, int32_t w, int32_t h, int sidx)
{
    int32_t            rc = ERR_DAVINCI_OK;
    uint32_t        pixelFormats = 0;
    uint32_t          clutFormats = 0;
    uint32_t          functionalityMask = 0;
    Dimension     maxDimension;
    BOOLEAN            readWrite = 0;

    DBG((CVR_MJR, MOD_DAL, "iframesurface_new: sidx= %d\n",sidx));

    THIS->pixWidth = w;
    THIS->pixHeight = h;
    THIS->surfaceIdx = sidx;
    THIS->memsize = 0;
    THIS->mem[0] = NULL;
    THIS->bytes_per_pixel = 1; /*NOT OK*/
    THIS->fd = iframe_surface_fd;
    THIS->surfaceId = iframe_surface;

    if((rc = surface_getInfo(iframe_surface_fd, &pixelFormats, &clutFormats, &maxDimension, &functionalityMask, &readWrite)) != ERR_DAVINCI_OK)
    {
        DBG((CVR_ERR, MOD_DAL, "iframesurface_new: surface_getInfo failed, result = %d\n", rc));
        return ERR_DAVINCI_FAILED;
    }

    DBG((CVR_MJR, MOD_DAL, "iframesurface_new:{ Surfacenumber = %u\n  pixelFormat = %x,\n clutFormats = %x,\n  width = %u,\n height = %u,\n readWrtie = %u }\n", THIS->surfaceId,pixelFormats,clutFormats,maxDimension.width,maxDimension.height,readWrite));

        if (pixelFormats & PIXEL_FORMAT_ARGB_8888_PACKED_PREMULT)
        {
            DBG((CVR_MJR, MOD_DAL, "Pixel Format is PIXEL_FORMAT_ARGB32_PACKED\n"));
            THIS->pixelFormat = DAVINCI_PIXEL_FORMAT_ARGB32_PACKED_PREMULT;
        }
        else if (pixelFormats & PIXEL_FORMAT_ARGB32_PACKED)
    {
        DBG((CVR_MJR, MOD_DAL, "Pixel Format is PIXEL_FORMAT_ARGB32_PACKED\n"));
        THIS->pixelFormat = DAVINCI_PIXEL_FORMAT_ARGB32_PACKED;
    }
    else if (pixelFormats & PIXEL_FORMAT_YUV)
    {
        DBG((CVR_MJR, MOD_DAL, "Pixel Format is PIXEL_FORMAT_YUV\n"));
        THIS->pixelFormat = DAVINCI_PIXEL_FORMAT_YUV;
    }
    else if (pixelFormats & PIXEL_FORMAT_CbYCrY)
    {
        DBG((CVR_MJR, MOD_DAL, "Pixel Format is PIXEL_FORMAT_CbYCrY\n"));
        THIS->pixelFormat = DAVINCI_PIXEL_FORMAT_CbYCrY;
    }
    else if (pixelFormats & PIXEL_FORMAT_CLUT8)
    {
        DBG((CVR_MJR, MOD_DAL, "Pixel Format is PIXEL_FORMAT_CLUT8\n"));
        THIS->pixelFormat = DAVINCI_PIXEL_FORMAT_CLUT8;
    }
    else if (pixelFormats & PIXEL_FORMAT_AYUV)
    {
        DBG((CVR_MJR, MOD_DAL, "Pixel Format is PIXEL_FORMAT_AYUV\n"));
        THIS->pixelFormat = DAVINCI_PIXEL_FORMAT_AYUV;
    }
    else if (pixelFormats & PIXEL_FORMAT_AYCbCr)
    {
        DBG((CVR_MJR, MOD_DAL, "Pixel Format is PIXEL_FORMAT_AYCbCr\n"));
        THIS->pixelFormat = DAVINCI_PIXEL_FORMAT_AYCbCr;
    }
    else if (pixelFormats & PIXEL_FORMAT_Y4UV2_PLANAR)
    {
        DBG((CVR_MJR, MOD_DAL, "Pixel Format is PIXEL_FORMAT_Y4UV2_PLANAR\n"));
        THIS->pixelFormat = DAVINCI_PIXEL_FORMAT_Y4UV2_PLANAR;
    }
    else if (pixelFormats & PIXEL_FORMAT_ARGB4444_PACKED)
    {
        DBG((CVR_MJR, MOD_DAL, "Pixel Format is PIXEL_FORMAT_ARGB4444_PACKED\n"));
        THIS->pixelFormat = DAVINCI_PIXEL_FORMAT_ARGB4444_PACKED;
    }
    else if (pixelFormats & PIXEL_FORMAT_RGB565_PACKED)
    {
        DBG((CVR_MJR, MOD_DAL, "Pixel Format is PIXEL_FORMAT_RGB565_PACKED\n"));
        THIS->pixelFormat = DAVINCI_PIXEL_FORMAT_RGB565_PACKED;
    }
    else if (pixelFormats & PIXEL_FORMAT_RGB)
    {
        DBG((CVR_MJR, MOD_DAL, "Pixel Format is PIXEL_FORMAT_RGB\n"));
        THIS->pixelFormat = DAVINCI_PIXEL_FORMAT_RGB;
    }
    else if (pixelFormats & PIXEL_FORMAT_YCbCr)
    {
        DBG((CVR_MJR, MOD_DAL, "Pixel Format is PIXEL_FORMAT_YCbCr\n"));
        THIS->pixelFormat = DAVINCI_PIXEL_FORMAT_YCbCr;
    }
    else if (pixelFormats & PIXEL_FORMAT_YUV420_MB)
    {
        DBG((CVR_MJR, MOD_DAL, "Pixel Format is PIXEL_FORMAT_YUV420_MB\n"));
        THIS->pixelFormat = DAVINCI_PIXEL_FORMAT_YUV420_MB;
    }
    else if (pixelFormats & PIXEL_FORMAT_YUV422_MB)
    {
        DBG((CVR_MJR, MOD_DAL, "Pixel Format is PIXEL_FORMAT_YUV422_MB\n"));
        THIS->pixelFormat = DAVINCI_PIXEL_FORMAT_YUV422_MB;
    }
    else
    {
        DBG((CVR_ERR, MOD_DAL, "****ERROR*******iframesurface_attach: No suitable pixel format found for video surface\n"));
        rc = ERR_DAVINCI_FAILED;
    }
    DBG((CVR_MJR, MOD_DAL, "iframesurface_new exit rc=%d \n",rc));
    return rc;
}

int32_t  iframesurface_clear(uint32_t x, uint32_t y, uint32_t width, uint32_t height,uint32_t argb)
{
    int32_t rc;
    OperationArea opArea;
    BlitterOperation blitterOp = {0};
    BlitterFillAreaOperation  fillAreaOp;
    uint32_t num_of_operations;

    DBG((CVR_MJR, MOD_DAL, "iframesurface_clear ENTER"));
#ifdef GRAPHICS_CDI_DISABLE_INTERMEDIATE_IFRAME_BUFFER
    DBG((CVR_ERR, MOD_DAL, "GRAPHICS_CDI_DISABLE_INTERMEDIATE_IFRAME_BUFFER is enabled Clear on iframe surface is not supported"));
/*Iframe surface has only read access no write access So, clearing is not possible on Iframe surface*/
    return ERR_DAVINCI_NOT_SUPPORTED;
#endif
    opArea.dstArea.dimension.width = width;
    opArea.dstArea.dimension.height = height;
    opArea.dstArea.position.x = x;
    opArea.dstArea.position.y = y;
    num_of_operations = 1;

    if(width <= 0 || height <= 0)
    {
        return ERR_DAVINCI_BADPARAM;
    }
    cdi_refreshLock(0);

#ifdef GRAPHICS_IFRAME_CACHE_USED
    if (iframecache_isCachingRequired())
    {
        rc = iframecache_cachePreviousIFrame();
    }
    iframecache_invalidateIframeProp();
#endif

    blitterOp.parameters = &fillAreaOp;
    rc = blitter_populateOperations(NULL,NULL,stillplane_getPlaneBlitterBufferEx(),&opArea,argb,
                                               ALPHA_MAX,0,BLITTER_OPERATION_FILL_AREA,&blitterOp);
    if (rc == ERR_DAVINCI_OK)
    {
        rc = blitter_executeOperationList(&blitterOp, num_of_operations);
    }

    if(rc == ERR_DAVINCI_OK)
    {
        DavinciRect iFrameRect;
        iFrameRect.x = x;
        iFrameRect.y = y;
        iFrameRect.width = width;
        iFrameRect.height = height;

        CDI_Update_DirtyRect(iFrameRect);
        cdi_triggerRefresh();
    }
    cdi_refreshUnLock();

    DBG((CVR_MJR, MOD_DAL, "iframesurface_clear exit with status 0X%X",rc));
    return rc;
}

/*  Attach surface to the decoder, configure iframeSurface and clear the stillplane 
    TODO: Too many un-related responsibilities to this method. Seperate them and move to respective modules*/
int32_t iframesurface_attach(uint16_t width, uint16_t height)
{
    int32_t                 retval = ERR_DAVINCI_OK;
    DeviceName            devName = {NULL};
    uint32_t                pixelFormats = 0;
    uint32_t                 clutFormats = 0;
    uint32_t                functionalityMask = 0;
    Dimension            maxDimension = {0};
    BOOLEAN                 readWrite = 0;
    uint8_t                 decoder = 0;
    SurfaceConfiguration     surfaceconfig;
    BlitterOperation         blitterOp = {0};
    BlitterFillAreaOperation  fillAreaOp = {{0}};
    BlitterBufferEx            *ptrBuff = NULL;
    OperationArea            temp_opArea = {{{0}}};
    uint32_t                 num_of_ops = 0;
    BlitterBufferEx *stillPlnbuffEx = NULL;

    /*CQ 276506:- For Avoiding the Switch for anti-aliasing support.*/
    Blitter2SrcResizeAndBlendAreaOperationCaps        blitter2SrcResizeAndBlendAreaOperationCaps = {0};
        BlitterOperationCaps                            blitterOperationCaps;

    maxDimension.height = height;
    maxDimension.width = width;

    (iframesurface_getSurfaceBlitterBufferEx())->type = BLITTER_BUFFER_TYPE_EX_SURFACE;
    (iframesurface_getSurfaceBlitterBufferEx())->buffer.surface.surfaceId = iframesurface_getIFrameSurface();

    temp_opArea.dstArea.position.x = temp_opArea.dstArea.position.y = 0;
    temp_opArea.dstArea.dimension.width = width;
    temp_opArea.dstArea.dimension.height = height;

    DBG((CVR_MJR, MOD_DAL, "Enter iframesurface_attach for decoder=%d\n",decoder));
    DBG((CVR_MJR, MOD_DAL, "CdiSetupIframeSurface:: surface number=%d\n",iframesurface_getIFrameSurface()));

    devName.name = (char *) daVinciHEAP_allocate( NDS_MAX_DEV_LENGTH , DAVINCI_HEAP_USER_SCRATCH) ;

    if(devName.name==NULL)
    {
        DBG((CVR_ERR, MOD_DAL, "CdiSetupIframeSurface:: malloc failed\n "));
        return ERR_DAVINCI_FAILED;
    }

    memset(devName.name,0,NDS_MAX_DEV_LENGTH);
    sprintf(devName.name, "%s%u", IFRAME_DECODER_PATH_X,decoder);
    devName.length = strlen(devName.name) + 1;

    if((retval = ioctl(iframesurface_getSurfaceFD(), SURFACE_ATTACH_DECODER, &devName)) != ERR_DAVINCI_OK)
    {
        DBG((CVR_ERR, MOD_DAL, "CdiSetupIframeSurface:: SURFACE_ATTACH_DECODER ioctl failed, retval = %d, errno = %d\n", retval, errno));
        daVinciHEAP_free ( devName.name ) ;
        return ERR_DAVINCI_FAILED;
    }
       daVinciHEAP_free ( devName.name ) ;

    if((retval = surface_getInfo(iframesurface_getSurfaceFD(), &pixelFormats, &clutFormats, &maxDimension, &functionalityMask, &readWrite)) != ERR_DAVINCI_OK)
    {
        DBG((CVR_ERR, MOD_DAL, "CdiSetupIframeSurface:: CdiSurfaceGetInfo failed, result = %d\n", retval));
        return ERR_DAVINCI_FAILED;
    }
#ifdef GRAPHICS_ENABLE_PREMULT
    if (pixelFormats & PIXEL_FORMAT_ARGB_8888_PACKED_PREMULT)
    {
        DBG((CVR_MJR, MOD_DAL, "Pixel Format is PIXEL_FORMAT_ARGB_8888_PACKED_PREMULT\n"));
        surfaceconfig.pixelFormat = PIXEL_FORMAT_ARGB_8888_PACKED_PREMULT;
    }
    else
#endif
    if (pixelFormats & PIXEL_FORMAT_ARGB32_PACKED)
    {
        DBG((CVR_MJR, MOD_DAL, "Pixel Format is PIXEL_FORMAT_ARGB32_PACKED\n"));
        surfaceconfig.pixelFormat = PIXEL_FORMAT_ARGB32_PACKED;
    }
    else if (pixelFormats & PIXEL_FORMAT_YUV)
    {
        DBG((CVR_MJR, MOD_DAL, "Pixel Format is PIXEL_FORMAT_YUV\n"));
        surfaceconfig.pixelFormat = PIXEL_FORMAT_YUV;
    }
    else if (pixelFormats & PIXEL_FORMAT_CbYCrY)
    {
        DBG((CVR_MJR, MOD_DAL, "Pixel Format is PIXEL_FORMAT_CbYCrY\n"));
        surfaceconfig.pixelFormat = PIXEL_FORMAT_CbYCrY;
    }
    else if (pixelFormats & PIXEL_FORMAT_CLUT8)
    {
        DBG((CVR_MJR, MOD_DAL, "Pixel Format is PIXEL_FORMAT_CLUT8\n"));
        surfaceconfig.pixelFormat = PIXEL_FORMAT_CLUT8;
    }
    else if (pixelFormats & PIXEL_FORMAT_AYUV)
    {
        DBG((CVR_MJR, MOD_DAL, "Pixel Format is PIXEL_FORMAT_AYUV\n"));
        surfaceconfig.pixelFormat = PIXEL_FORMAT_AYUV;
    }
    else if (pixelFormats & PIXEL_FORMAT_AYCbCr)
    {
        DBG((CVR_MJR, MOD_DAL, "Pixel Format is PIXEL_FORMAT_AYCbCr\n"));
        surfaceconfig.pixelFormat = PIXEL_FORMAT_AYCbCr;
    }
    else if (pixelFormats & PIXEL_FORMAT_Y4UV2_PLANAR)
    {
        DBG((CVR_MJR, MOD_DAL, "Pixel Format is PIXEL_FORMAT_Y4UV2_PLANAR\n"));
        surfaceconfig.pixelFormat = PIXEL_FORMAT_Y4UV2_PLANAR;
    }
    else if (pixelFormats & PIXEL_FORMAT_ARGB4444_PACKED)
    {
        DBG((CVR_MJR, MOD_DAL, "Pixel Format is PIXEL_FORMAT_ARGB4444_PACKED\n"));
        surfaceconfig.pixelFormat = PIXEL_FORMAT_ARGB4444_PACKED;
    }
    else if (pixelFormats & PIXEL_FORMAT_RGB565_PACKED)
    {
        DBG((CVR_MJR, MOD_DAL, "Pixel Format is PIXEL_FORMAT_RGB565_PACKED\n"));
        surfaceconfig.pixelFormat = PIXEL_FORMAT_RGB565_PACKED;
    }
    else if (pixelFormats & PIXEL_FORMAT_RGB)
    {
        DBG((CVR_MJR, MOD_DAL, "Pixel Format is PIXEL_FORMAT_RGB\n"));
        surfaceconfig.pixelFormat = PIXEL_FORMAT_RGB;
    }
    else if (pixelFormats & PIXEL_FORMAT_YCbCr)
    {
        DBG((CVR_MJR, MOD_DAL, "Pixel Format is PIXEL_FORMAT_YCbCr\n"));
        surfaceconfig.pixelFormat = PIXEL_FORMAT_YCbCr;
    }
    else if (pixelFormats & PIXEL_FORMAT_YUV420_MB)
    {
        DBG((CVR_MJR, MOD_DAL, "Pixel Format is PIXEL_FORMAT_YUV420_MB\n"));
        surfaceconfig.pixelFormat = PIXEL_FORMAT_YUV420_MB;
    }
    else if (pixelFormats & PIXEL_FORMAT_YUV422_MB)
    {
        DBG((CVR_MJR, MOD_DAL, "Pixel Format is PIXEL_FORMAT_YUV422_MB\n"));
        surfaceconfig.pixelFormat = PIXEL_FORMAT_YUV422_MB;
    }
    else
    {
        DBG((CVR_ERR, MOD_DAL, "CdiSetupIframeSurface:: No suitable pixel format found for video surface\n"));
        return ERR_DAVINCI_FAILED;
    }
    surfaceconfig.dimension.width = width;
    surfaceconfig.dimension.height = height;
    DBG((CVR_MJR, MOD_DAL, "CdiSetupIframeSurface:: setting pixelformat=%x for Iframe surface no=%d\n",surfaceconfig.pixelFormat,iframesurface_getIFrameSurface()));

    if((retval = ioctl(iframesurface_getSurfaceFD(), SURFACE_CONFIGURE, &surfaceconfig)) != OK)
    {
        DBG((CVR_ERR, MOD_DAL, "CdiSetupIframeSurface:: SURFACE_CONFIGURE ioctl failed, retval = %d, errno = %d\n", retval, errno));
        retval = ERR_DAVINCI_FAILED;
    }
	#ifndef GRAPHICS_CDI_DISABLE_INTERMEDIATE_IFRAME_BUFFER    
    else
    {    
#ifdef ENABLE_DV3_OPENGL_MODE
        DV3_EGL_SURFACE *stillPlnPixmap = (DV3_EGL_SURFACE*) daVinciPixmapMgr_GetPixmap(PIXMAP_TYPE_STILLPLANE);
#endif

 #ifdef GRAPHICS_IFRAME_CACHE_USED 
	iframecache_cachePreviousIFrame();
	iframecache_setCurrentIframeResourceID(INVALID_RESOURCE_ID); /* cache and do not reuse this iframe  as it is to be cleared below*/ 
#endif	
        stillPlnbuffEx = stillplane_getPlaneBlitterBufferEx();
        stillPlnbuffEx->type = BLITTER_BUFFER_TYPE_EX_BITMAP;
        stillPlnbuffEx->buffer.surface.surfaceId = CDI_INVALID_SURFACE;
        stillPlnbuffEx->buffer.bitmap.clut = 0;
        stillPlnbuffEx->buffer.bitmap.clutPixelFormat = 0;
        stillPlnbuffEx->buffer.bitmap.data = (void *)init_getStillplaneBuffMemPointer();
#ifdef ENABLE_DV3_OPENGL_MODE
        stillPlnbuffEx->buffer.bitmap.dimension.width = stillPlnPixmap->correctedWidth ;
        stillPlnbuffEx->buffer.bitmap.dimension.height = height;
        stillPlnbuffEx->buffer.bitmap.numBytesPerLine = stillPlnPixmap->correctedWidth * BYTES_PER_PIXEL_ARGB32;
#else
        stillPlnbuffEx->buffer.bitmap.dimension.width = width;
        stillPlnbuffEx->buffer.bitmap.dimension.height = height;
        stillPlnbuffEx->buffer.bitmap.numBytesPerLine = width * BYTES_PER_PIXEL_ARGB32;
#endif
        /*CQ 276506:- For Avoiding the Switch for anti-aliasing support.*/
        stillPlnbuffEx->buffer.bitmap.pixelFormat = cdi_getDALOSDPixelFormat();
        blitter2SrcResizeAndBlendAreaOperationCaps.src1Format = cdi_getDALOSDPixelFormat();
        blitter2SrcResizeAndBlendAreaOperationCaps.src2Format = PIXEL_FORMAT_ARGB_8888_PACKED_PREMULT;
        blitter2SrcResizeAndBlendAreaOperationCaps.blendingRule = BLITTER_ALPHA_BLEND_SRC_OVER;
        blitterOperationCaps.operation = BLITTER_OPERATION_2SRC_RESIZE_AND_BLEND_AREA;
        blitterOperationCaps.capability = &blitter2SrcResizeAndBlendAreaOperationCaps;
        retval = blitter_getBlitterOperationCaps(&blitterOperationCaps);
        
        if(retval < 0)
        {
            DBG((CVR_ERR, MOD_DAL, "*E*, BLITTER_GET_OPERATION_CAPS ==> BLITTER_OPERATION_2SRC_RESIZE_AND_BLEND_AREA: ioctl failed, rv = %d, errno = %d\n", retval, errno));
            retval = ERR_DAVINCI_FAILED;
        }
        else
        {
            DBG((CVR_MJR, MOD_DAL, "iframesurface_attach(): Blitter2SrcResizeAndBlendAreaOperationCaps - Src1 Fmt(0x%X) Src1 ClutFmt (0x%X) Src2 Fmt(0x%X) Src2 ClutFmt (0x%X) BlendRule (0x%X) dstNoGlobalBlend (0x%X) dstGlobalBlend (0x%X), H-dwnMax %d, H-UpMax %d, V-dwnMax %d, V-upMax %d\n",
                                        blitter2SrcResizeAndBlendAreaOperationCaps.src1Format,
                                        blitter2SrcResizeAndBlendAreaOperationCaps.src1ClutFormat,
                                        blitter2SrcResizeAndBlendAreaOperationCaps.src2Format,
                                        blitter2SrcResizeAndBlendAreaOperationCaps.src2ClutFormat,
                                        blitter2SrcResizeAndBlendAreaOperationCaps.blendingRule,
                                        blitter2SrcResizeAndBlendAreaOperationCaps.dstFormatsNoGlobalBlending,
                                        blitter2SrcResizeAndBlendAreaOperationCaps.dstFormatsGlobalBlending,
                                        blitter2SrcResizeAndBlendAreaOperationCaps.scalingCaps.horizontalDownScaleFactorMax,
                                        blitter2SrcResizeAndBlendAreaOperationCaps.scalingCaps.horizontalUpScaleFactorMax,
                                        blitter2SrcResizeAndBlendAreaOperationCaps.scalingCaps.verticalDownScaleFactorMax,
                                        blitter2SrcResizeAndBlendAreaOperationCaps.scalingCaps.verticalUpScaleFactorMax));
            if (blitter2SrcResizeAndBlendAreaOperationCaps.dstFormatsGlobalBlending)
            {
                DBG((CVR_MJR, MOD_DAL, "Blitter2SrcResizeAndBlendAreaOperationCaps - PIXEL_FORMAT_ARGB_8888_PACKED_PREMULT Supported\n"));
                stillPlnbuffEx->buffer.bitmap.pixelFormat = PIXEL_FORMAT_ARGB_8888_PACKED_PREMULT ;
            }
        }

        ptrBuff = stillPlnbuffEx;
        retval = ERR_DAVINCI_OK;
    }

#ifdef ENABLE_DV3_OPENGL_MODE
	return retval;
#endif 

    if(ptrBuff != NULL)
    {
        /*Clear the stillplane buff Memory with transparent pixels*/
        num_of_ops = 1;
        blitterOp.parameters = &fillAreaOp ;
        if((retval = blitter_populateOperations(NULL,NULL,ptrBuff,&temp_opArea,TRANSPARENT_COLOUR,
                                                       ALPHA_MAX,0,BLITTER_OPERATION_FILL_AREA,&blitterOp)) == ERR_DAVINCI_OK)
        {
            retval = blitter_executeOperationList(&blitterOp, num_of_ops);
        }
    }
	#endif 
    DBG((CVR_MJR, MOD_DAL, "iframesurface_attach:: { fd = %u\npixelFormat = %x,\nclutFormat = %x,\nwidth = %u,\nheight = %u,\nreadWrtie = %u }\n", iframesurface_getSurfaceFD(),surfaceconfig.pixelFormat,surfaceconfig.clutFormat,surfaceconfig.dimension.width,surfaceconfig.dimension.height,readWrite));
    DBG((CVR_MJR, MOD_DAL, "Exit iframesurface_attach status=%d\n",retval));
    return retval;
}

#ifdef GRAPHICS_IFRAME_CACHE_USED 

int32_t stillplaneReconfigure(int32_t width, int32_t height)
{
          
    DeviceName            devName = {NULL};
    uint32_t                pixelFormats = 0;
    uint32_t                 clutFormats = 0;
    uint32_t                functionalityMask = 0;
    Dimension            maxDimension = {0};
    BOOLEAN                 readWrite = 0;
    uint8_t                 decoder = 0;
    SurfaceConfiguration     surfaceconfig;
    BlitterOperation         blitterOp = {0};
    BlitterFillAreaOperation  fillAreaOp = {{0}};
    OperationArea            temp_opArea = {{{0}}};
    uint32_t                 num_of_ops = 0;

    int32_t                 retval = ERR_DAVINCI_OK;
    BlitterBufferEx            *ptrBuff = NULL;

    BlitterBufferEx *stillPlnbuffEx = NULL;

    Blitter2SrcResizeAndBlendAreaOperationCaps        blitter2SrcResizeAndBlendAreaOperationCaps = {0};
    BlitterOperationCaps                            blitterOperationCaps;


    iframecache_cachePreviousIFrame();
    iframecache_setCurrentIframeResourceID(INVALID_RESOURCE_ID); /* cache and do not reuse this iframe  as it is to be cleared below*/ 

    stillPlnbuffEx = stillplane_getPlaneBlitterBufferEx();
    stillPlnbuffEx->type = BLITTER_BUFFER_TYPE_EX_BITMAP;
    stillPlnbuffEx->buffer.surface.surfaceId = CDI_INVALID_SURFACE;
    stillPlnbuffEx->buffer.bitmap.clut = 0;
    stillPlnbuffEx->buffer.bitmap.clutPixelFormat = 0;
    stillPlnbuffEx->buffer.bitmap.data = (void *)init_getStillplaneBuffMemPointer();
    stillPlnbuffEx->buffer.bitmap.dimension.width = width;
    stillPlnbuffEx->buffer.bitmap.dimension.height = height;
    stillPlnbuffEx->buffer.bitmap.numBytesPerLine = width * BYTES_PER_PIXEL_ARGB32;
    /*CQ 276506:- For Avoiding the Switch for anti-aliasing support.*/
    stillPlnbuffEx->buffer.bitmap.pixelFormat = cdi_getDALOSDPixelFormat();
    blitter2SrcResizeAndBlendAreaOperationCaps.src1Format = cdi_getDALOSDPixelFormat();;
    blitter2SrcResizeAndBlendAreaOperationCaps.src2Format = PIXEL_FORMAT_ARGB_8888_PACKED_PREMULT;
    blitter2SrcResizeAndBlendAreaOperationCaps.blendingRule = BLITTER_ALPHA_BLEND_SRC_OVER;
    blitterOperationCaps.operation = BLITTER_OPERATION_2SRC_RESIZE_AND_BLEND_AREA;
    blitterOperationCaps.capability = &blitter2SrcResizeAndBlendAreaOperationCaps;
    retval = blitter_getBlitterOperationCaps(&blitterOperationCaps);

    if(retval < 0)
    {
        DBG((CVR_ERR, MOD_DAL, "*E*, BLITTER_GET_OPERATION_CAPS ==> BLITTER_OPERATION_2SRC_RESIZE_AND_BLEND_AREA: ioctl failed, rv = %d, errno = %d\n", retval, errno));
        retval = ERR_DAVINCI_FAILED;
    }
    else
    {
        DBG((CVR_MJR, MOD_DAL, "iframesurface_attach(): Blitter2SrcResizeAndBlendAreaOperationCaps - Src1 Fmt(0x%X) Src1 ClutFmt (0x%X) Src2 Fmt(0x%X) Src2 ClutFmt (0x%X) BlendRule (0x%X) dstNoGlobalBlend (0x%X) dstGlobalBlend (0x%X), H-dwnMax %d, H-UpMax %d, V-dwnMax %d, V-upMax %d\n",
                                    blitter2SrcResizeAndBlendAreaOperationCaps.src1Format,
                                    blitter2SrcResizeAndBlendAreaOperationCaps.src1ClutFormat,
                                    blitter2SrcResizeAndBlendAreaOperationCaps.src2Format,
                                    blitter2SrcResizeAndBlendAreaOperationCaps.src2ClutFormat,
                                    blitter2SrcResizeAndBlendAreaOperationCaps.blendingRule,
                                    blitter2SrcResizeAndBlendAreaOperationCaps.dstFormatsNoGlobalBlending,
                                    blitter2SrcResizeAndBlendAreaOperationCaps.dstFormatsGlobalBlending,
                                    blitter2SrcResizeAndBlendAreaOperationCaps.scalingCaps.horizontalDownScaleFactorMax,
                                    blitter2SrcResizeAndBlendAreaOperationCaps.scalingCaps.horizontalUpScaleFactorMax,
                                    blitter2SrcResizeAndBlendAreaOperationCaps.scalingCaps.verticalDownScaleFactorMax,
                                    blitter2SrcResizeAndBlendAreaOperationCaps.scalingCaps.verticalUpScaleFactorMax));
        if (blitter2SrcResizeAndBlendAreaOperationCaps.dstFormatsGlobalBlending)
        {
            DBG((CVR_MJR, MOD_DAL, "Blitter2SrcResizeAndBlendAreaOperationCaps - PIXEL_FORMAT_ARGB_8888_PACKED_PREMULT Supported\n"));
            stillPlnbuffEx->buffer.bitmap.pixelFormat = PIXEL_FORMAT_ARGB_8888_PACKED_PREMULT ;
        }
    }

    ptrBuff = stillPlnbuffEx;
    retval = ERR_DAVINCI_OK;

    /* fille area needs to be filled with width & height */
    temp_opArea.dstArea.dimension.width = width;
    temp_opArea.dstArea.dimension.height = height;

    if(ptrBuff != NULL)
    {
    /*Clear the stillplane buff Memory with transparent pixels*/
    num_of_ops = 1;
    blitterOp.parameters = &fillAreaOp ;
    if((retval = blitter_populateOperations(NULL,NULL,ptrBuff,&temp_opArea,TRANSPARENT_COLOUR,
                                                   ALPHA_MAX,0,BLITTER_OPERATION_FILL_AREA,&blitterOp)) == ERR_DAVINCI_OK)
    {
        retval = blitter_executeOperationList(&blitterOp, num_of_ops);
    }
    }
    DBG((CVR_MJR, MOD_DAL, "stillplaneReconfigure:: { fd = %u\npixelFormat = %x,\nclutFormat = %x,\nwidth = %u,\nheight = %u,\nreadWrtie = %u }\n", iframesurface_getSurfaceFD(),surfaceconfig.pixelFormat,surfaceconfig.clutFormat,surfaceconfig.dimension.width,surfaceconfig.dimension.height,readWrite));
    DBG((CVR_MJR, MOD_DAL, "Exit stillplaneReconfigure status=%d\n",retval));
    return retval;
}
#endif

