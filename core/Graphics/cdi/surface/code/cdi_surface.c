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
*  File Name       : cdi_surface.c
*  Description     : It contains surface functions
*  Author          : IshaB@nds.com
*  Module/Component: Graphics
*  Date            : 30-06-2011
*********************************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:     $$Author: janakiramr@nds.com    $$Date: 30-01-2012   $
*
********************************************************************************************** */
#include <sys/types.h>
#include <sys/mman.h>
#include <fcntl.h>
#include<unistd.h>
#include<string.h>
#include <surface.h>
#include <common.h>    /*Required for real function*/
#include <errno.h>    /*Required for real function*/
#include "davinci2d.h"
#include "osd_argb32.h"
#include "osd_argb32premult.h"
#include "osd_argb4444.h"
#include "osd_yuv.h"
#include "osd_yuv32.h"
#include "osd_clut8.h"
#include "davinciapi.h"
#include <blitter.h>
#include "cdi_blitter.h"
#include <stdio.h>
#include "time.h"
#include "davinci2d.h"
#include "davinciheap.h"
#include <fcntl.h>
#include <surface.h>
#include <blitter.h>
#include "davincidebug.h"
#include "cdi_config.h"
#include "cdi.h"
#include "davincidriver_proc.h"
#include "cdi_surface.h"
#include "cdi_viewport.h"
#include "dal_init.h"
#include "dal_surface.h"
#include "cdi_blender.h"
#include "cdi_blitter.h"
#include "cdi_init.h"
#include "graphicsstub.h"
#include "dynamicargb32common.h"
#include "genutil.h"
#include "davinci_iframesurface.h"
#include "plane.h"
#include "dal_plane.h"
#include "viewport.h"

#ifdef ENABLE_DV3_OPENGL_MODE
#include "davinciPixmapMgr.h"
#define DV3_OPENGL_STATIC_BUFFER_MAX_ALIGNED_WIDTH (2048)
#endif


#define MAX_SURFACES_FOR_SET_CLUT (8)
#ifndef OSD_REFRESH_TIMER_USED
extern OS_EVENT *OSD_EV_QUEUE;
#endif
/**************************STATIC VARIABLES**************************************/
#ifdef GRAPHICS_SYNC_REFRESH_FLIP_MODEL
static BlitterBufferEx f_primaryHDBuffEx1 = {0};
#endif /*GRAPHICS_SYNC_REFRESH_FLIP_MODEL*/

static OSDSURFACE f_OSDSurfaces[MAX_NUM_SURFACES] = {{-1,0,NULL,0,0,0}};
static osd_surface f_onscreen = {0,NULL,0,0};
static osd_surface f_offscreen = {0,NULL,0,0};
static BOOLEAN  f_StillPlaneEnabled  = FALSE;
static BlitterBufferEx f_offScreenBuffEx = {0}, f_onScreenBuffEx = {0};
static BlitterBufferEx f_primarySDBuffEx = {0}, f_primaryHDBuffEx0 = {0};
static uint8_t  f_numSurfacesForSetClut = 0;
static uint8_t  f_surfacesForSetClut[MAX_SURFACES_FOR_SET_CLUT] = {0};
/***************************STATIC VARIABLES END*********************************************************************************/

OSDSURFACE *cdisurface_getOSDSurface(int i)
{
    if (i < MAX_NUM_SURFACES)
    {
        return &f_OSDSurfaces[i];
    }
    else
    {
        return (OSDSURFACE *)NULL;
    }
}

/* *******************************************************************************
 *
 * Generic daVinci Driver creation from surface.
 *
 * Can handle the following surface formats ( in order of preference ) :-
 *
 * PIXEL_FORMAT_ARGB32_PACKED   -   memory mapped framebuffer
 * PIXEL_FORMAT_CLUT8           -   memory mapped framebuffer
 * PIXEL_FORMAT_ARGB32_PACKED   -   file system interface
 * PIXEL_FORMAT_CLUT8           -   file system interface
 *
 ****************************************************************************** */
static void zap( CDISurface *THIS )
{
    if ( THIS->fd != CDI_INVALID_SURFACE ) removeFDFromSetClutList( THIS->fd );
    if ( THIS->mem != NULL )
    {
        /* if we have a pointer, but size is empty, then
         * it's a "fake" screen from the personality */
        if ( THIS->memsize != 0 )
            munmap( THIS->mem, THIS->memsize );
    }
    if (THIS->fd != CDI_INVALID_SURFACE)
    {
        close( THIS->fd );
    }
    if ( THIS->readModifyWriteBuffer != NULL ) daVinciHEAP_free( THIS->readModifyWriteBuffer );
    THIS->mem[0] = NULL;
    THIS->memsize = 0;
    THIS->fd = CDI_INVALID_SURFACE;
}

uint32_t surface_getSDOSDPrimary0SurfaceIndex(void)
{
    return OSD_SURFACE_PRIMARY_SD_0;
}

void surface_getOSDSurfaceParameters(OSDSURFACE *outOSDsurface, uint32_t OSDSurfaceIndex)
{
    outOSDsurface->pBaseAddr = f_OSDSurfaces[OSDSurfaceIndex].pBaseAddr;
    outOSDsurface->size = f_OSDSurfaces[OSDSurfaceIndex].size;
    outOSDsurface->surface_fd = f_OSDSurfaces[OSDSurfaceIndex].surface_fd;
    outOSDsurface->surface_num = f_OSDSurfaces[OSDSurfaceIndex].surface_num;
    outOSDsurface->viewport_fd = f_OSDSurfaces[OSDSurfaceIndex].viewport_fd;
    outOSDsurface->viewport_num = f_OSDSurfaces[OSDSurfaceIndex].viewport_num;
}

BOOLEAN surface_isStillplaneEnabled(void)
{
    return f_StillPlaneEnabled;
}

osd_surface* surface_getPointerToOnscreenParameters(void)
{
    return &f_onscreen;
}

void surface_setOnscreenDirtyStatus(BOOLEAN dirty)
{
    f_onscreen.dirty = dirty;
}

/*TODO:MV this to OSDflip.c*/
#ifdef GRAPHICS_SYNC_REFRESH_FLIP_MODEL
BlitterBufferEx* surface_getPointerToPrimaryHDBuffEx1(void)
{
    return &f_primaryHDBuffEx1;
}

void surface_setPrimaryHDBuffEx1(BlitterBufferEx *tempBuffEx)
{
    f_primaryHDBuffEx1 = *tempBuffEx;
}
#endif

BlitterBufferEx* surface_getPointerToPrimarySDBuffEx(void)
{
    return &f_primarySDBuffEx;
}

BlitterBufferEx* surface_getPointerToPrimaryHDBuffEx0(void)
{
    return &f_primaryHDBuffEx0;
}

void surface_setPrimaryHDBuffEx0(BlitterBufferEx *tempSDBuffEx)
{
    f_primaryHDBuffEx0 = *tempSDBuffEx;
}

BlitterBufferEx* surface_getPointerToOnscreenBuffEx(void)
{
    return &f_onScreenBuffEx;
}

BlitterBufferEx* surface_getPointerToOffscreenBuffEx(void)
{
    return &f_offScreenBuffEx;
}

static
void addSurfaceToSetClutList(int surfaceid)
{
    f_surfacesForSetClut[ f_numSurfacesForSetClut++ ] = surfaceid;
}

void cdisurface_closeDiscardedSurfaces(SurfaceList *surfaceList)
{
    int i = 0;
    int status = 0;
    for (i = 0; i < surfaceList->size; i++)
    {
        if (surfaceList->surface[i].state == DEVICE_STATE_NONE && surfaceList->surface[i].fd != 0)
        {
            DBG((CVR_MJR, MOD_DAL, "%s (fd:%d) is being closed", surfaceList->surface[i].path, surfaceList->surface[i].fd));
            status = close(surfaceList->surface[i].fd);
            if (status != 0)
            {
                DBG((CVR_FTL, MOD_DAL, "ERROR: %s (fd:%d) COULD NOT BE CLOSED", surfaceList->surface[i].path, surfaceList->surface[i].fd));
            }
            surfaceList->surface[i].fd = 0;
            surfaceList->surface[i].state = DEVICE_STATE_CLOSED; /* Continue to close other devices */
        }
    }
}

static BOOLEAN ensureListed(int surfaceID, ViewportInfo *viewport)
{
    if (viewport == NULL)
        return TRUE; /* Don't care */
    else
    {
        return doesSurfaceExist(surfaceID, viewport->numSurfaceConnections, &viewport->surfaceConnectionID[0]);
    }

}
int32_t cdisurface_identify(SurfaceList *surfaceList, int surfaceFeature, int32_t width, int32_t height, ViewportInfo *viewport)
{
    int i = 0;
    int selectedIndex = -1;
    int32_t rc = ERR_DAVINCI_FAILED;
    DBG((CVR_MJR, MOD_DAL, ">> surfaceList->size:%d, fea:0x%X, w:%d, h:%d", surfaceList->size, surfaceFeature, width, height));
    for (i = 0; i < surfaceList->size; i++)
    {
        if ((surfaceList->surface[i].state == DEVICE_STATE_NONE) &&
            (surfaceList->surface[i].functionalityMask & surfaceFeature) &&
            (surfaceList->surface[i].maxWidth >= width) &&
            (surfaceList->surface[i].maxHeight >= height) &&
            (ensureListed(surfaceList->surface[i].id, viewport))
           )
        {
            selectedIndex = i;
            if (surfaceList->surface[i].maxWidth == width && surfaceList->surface[i].maxHeight == height)
            {
                break;
            }
        }
    }

    if (selectedIndex != -1)
    {
        surfaceList->surface[selectedIndex].state = DEVICE_STATE_SELECTED;
        surfaceList->surface[selectedIndex].deviceType = surfaceFeature;
        rc = ERR_DAVINCI_OK;
        DBG((CVR_MJR, MOD_DAL, "<<Selected Surface: fd:%d, id:%d, functionality:0x%X (GFX/IFRAME etc.)", surfaceList->surface[i].fd, surfaceList->surface[i].id, surfaceFeature));
    }

    DBG((CVR_MJR, MOD_DAL, "<<rc:0x%X", rc));
    return rc;
}

static uint32_t publishGFXSurface(SurfaceList *surfaceList, ViewportInfo *viewportInfo, int reservedSlot, int maxWidth, int maxHeight, int surfaceFeature)
{
    int i = 0;
    DBG((CVR_MJR, MOD_DAL, ">> maxWidth:%D,  maxHeight:%d", maxWidth, maxHeight));
    for (i = 0; i < surfaceList->size; i++)
    {
        if (surfaceList->surface[i].state == DEVICE_STATE_SELECTED &&
            surfaceList->surface[i].functionalityMask & surfaceFeature &&
            surfaceList->surface[i].maxWidth >= maxWidth &&
            surfaceList->surface[i].maxHeight >= maxHeight &&
            doesSurfaceExist(surfaceList->surface[i].id, (int)viewportInfo->numSurfaceConnections, &viewportInfo->surfaceConnectionID[0])
            )
        {
            surfaceList->surface[i].state = DEVICE_STATE_RESERVED;
            f_OSDSurfaces[reservedSlot].surface_fd = surfaceList->surface[i].fd;
            f_OSDSurfaces[reservedSlot].surface_num = surfaceList->surface[i].id;

            DBG((CVR_MJR, MOD_DAL, "<<OK :f_OSDSurfaces[%d] fd:%d id:%d ", reservedSlot, f_OSDSurfaces[reservedSlot].surface_fd, f_OSDSurfaces[reservedSlot].surface_num));
            return ERR_DAVINCI_OK;
        }
    }


    DBG((CVR_MJR, MOD_DAL, "<<publishGFXSurface - FAILED"));
    return ERR_DAVINCI_FAILED;
}

static uint32_t publishIFRAMESurface(SurfaceList *surfaceList)
{

    int i = 0;
    for (i = 0; i < surfaceList->size; i++)
    {
        if (surfaceList->surface[i].state == DEVICE_STATE_SELECTED &&
            surfaceList->surface[i].functionalityMask & SURFACE_FEATURE_IFRAME)
        {
            surfaceList->surface[i].state = DEVICE_STATE_RESERVED;
            iframesurface_setSurfaceFD(surfaceList->surface[i].fd);
            iframesurface_setSurfaceNumber(surfaceList->surface[i].id);
            DBG((CVR_MJR, MOD_DAL, "<<OK : fd:%d id:%d ", surfaceList->surface[i].fd, surfaceList->surface[i].id));
			iframesurface_setSurfaceDimension(surfaceList->surface[i].maxWidth,surfaceList->surface[i].maxHeight);
            return ERR_DAVINCI_OK;
        }
    }
    return ERR_DAVINCI_FAILED;
}

int32_t cdisurface_publishAll(SurfaceList *surfaceList, ViewportList *viewportList)
{
    publishIFRAMESurface(surfaceList);

    if (cdiblender_isHDBlenderAvailable())
    {
        publishGFXSurface(
                            surfaceList,
                            cdiviewport_getGFXViewport(viewportList, RESOLUTION_HD_1080P, DV3_HD_VIEWPORT_FEATURE_TYPE),
                            OSD_SURFACE_PRIMARY_HD_0,
                            1280,
                            720,
                            DV3_HD_SURFACE_FEATURE_TYPE);

#ifdef GRAPHICS_SYNC_REFRESH_FLIP_MODEL
        publishGFXSurface(
             surfaceList,
             cdiviewport_getGFXViewport(viewportList, RESOLUTION_HD_1080P, DV3_HD_VIEWPORT_FEATURE_TYPE),
             OSD_SURFACE_PRIMARY_HD_1,
             1280,
             720,
             DV3_HD_SURFACE_FEATURE_TYPE); /* HD Primary for Flip to resolve Tearing Artefact */
#endif
    }

    if (cdiblender_isSDBlenderAvailable())
    {
        publishGFXSurface(
                  surfaceList,
                  cdiviewport_getGFXViewport(viewportList, RESOLUTION_SD, DV3_SD_VIEWPORT_FEATURE_TYPE),
                  OSD_SURFACE_PRIMARY_SD_0,
                  720,
                  GenUtil_getSDHeight(),
                  DV3_SD_SURFACE_FEATURE_TYPE);
    }

    return ERR_DAVINCI_OK;
}

#ifndef FEATURE_ANDROID_PROFILE
int32_t cdisurface_getAllSurfacesCapabilities(SurfaceList *surfaceList)
{
    int32_t retval = ERR_DAVINCI_OK;
    uint8_t i = 0;
    char surfaceName[NDS_MAX_DEV_LENGTH] = {0};
    uint32_t pixelFormats = 0, clutFormats = 0, functionalityMask = 0;
    Dimension maxDimension = {0,0};
    BOOLEAN readwrite = FALSE;
    int flags = O_RDWR;
#if defined(GRAPHICS_OTT_APPS_DEVICE_SHARING_ENABLED) && defined(O_CLOEXEC)
    flags = flags | O_CLOEXEC;
#endif
    DBG((CVR_MJR, MOD_DAL, ">>"));
    if (surfaceList == NULL)
    {
        DBG((CVR_ERR, MOD_DAL, "surfaceList is NULL  ERR_DAVINCI_BADPARAM"));
        return ERR_DAVINCI_BADPARAM;
    }
    surfaceList->size = 0;

    for (i = 0; ((i < MAX_NUM_SURFACES) && (retval == ERR_DAVINCI_OK)); i++)
    {
        int32_t fd = CDI_INVALID_SURFACE;
        sprintf(surfaceName, "%s%u", SURFACE_PATH_X, i);

        fd = open(surfaceName, flags);
        DBG((CVR_MJR, MOD_DAL, "open(%s) - O_RDWR",surfaceName));
        if(fd == CDI_INVALID)
        {
            DBG((CVR_ERR, MOD_DAL, "Failed to open surface %d retval=%d",i,retval));
            break; /* Done with reading the surfaces */
        }

        retval = surface_getInfo(fd, &pixelFormats, &clutFormats,
                &maxDimension, &functionalityMask, &readwrite);

        if(retval != CDI_OK)
        {
            DBG((CVR_FTL, MOD_DAL, "Failed to get CAPS: %s, error:0x%x \n",surfaceName,retval));
            close(fd);
            continue;
        }

        surfaceList->surface[surfaceList->size].id = i;
        strcpy(surfaceList->surface[surfaceList->size].path, surfaceName);
        surfaceList->surface[surfaceList->size].fd = fd;
        surfaceList->surface[surfaceList->size].functionalityMask = functionalityMask;
        surfaceList->surface[surfaceList->size].maxWidth = maxDimension.width;
        surfaceList->surface[surfaceList->size].maxHeight = maxDimension.height;

        surfaceList->size ++;
    }

    if (surfaceList->size == 0)
    {
        DBG((CVR_FTL, MOD_DAL, "<<No valid surfaces present. None of the surfaces could be opened"));
        return ERR_DAVINCI_FAILED; /* No valid surfaces present */
    }
    else
    {
        DBG((CVR_MJR, MOD_DAL, "<<%d surfaces were opened\n", surfaceList->size));
        return ERR_DAVINCI_OK;
    }
}
#endif

#ifdef SURFACE_CAP_V1
static int populateSurfaceInfoV1(int32_t fd, uint32_t *pPixelFormats,uint32_t *pClutFormats,
                       Dimension *pMaxDimension,uint32_t *functionalityMask,BOOLEAN *pReadWrite)
{
    int32_t retval = ERR_DAVINCI_FAILED;
    SurfaceCapsEx capsEx = {0, NULL, 0};
    SurfaceCapsV1 capsV1 = {0};

    capsEx.version = SURFACE_CAP_V1;
    capsEx.capabilitySize = sizeof(capsV1);
    capsEx.capability = &capsV1;

    retval = IOCTL(fd, SURFACE_GET_CAPS_EX, &capsEx);

    if (retval != 0)
    {
        DBG((CVR_ERR, MOD_DAL, "SURFACE_CAP_V1 - IOCTL SURFACE_GET_CAPS_EX failed for fd %d rc 0x%X errno = %d ",fd,retval,errno));
        return retval;
    }

    *pPixelFormats = capsV1.pixelFormats;
    *pClutFormats = capsV1.clutFormats;
    *functionalityMask = capsV1.functionalityMask;
    pMaxDimension->width = SURFACE_GFX_PRIMARY_HD_WIDTH;
    pMaxDimension->height = SURFACE_GFX_PRIMARY_HD_HEIGHT;

    DBG((CVR_MJR, MOD_DAL, "SURFACE_CAP_V1 - ASSUMING MAX Dimension 1280x1080 as SURFACE_CAP_V1 doesn't have a dimension caps"));
    DBG((CVR_MJR, MOD_DAL, "PixelFormat = 0x08%X \nClutFormat = 0x08%X", *pPixelFormats,*pClutFormats));

    if(capsV1.functionalityMask & (SURFACE_FEATURE_READ_ACCESS | SURFACE_FEATURE_WRITE_ACCESS))
    {
        *pReadWrite = TRUE;
    }
    else
    {
        *pReadWrite = FALSE;
    }

    return retval;
}
#endif

#ifdef SURFACE_CAP_V2
static int32_t populateSurfaceInfoV2(int32_t fd, uint32_t *pPixelFormats,uint32_t *pClutFormats,
                       Dimension *pMaxDimension,uint32_t *functionalityMask,BOOLEAN *pReadWrite)
{
    int32_t retval = ERR_DAVINCI_FAILED;
    SurfaceCapsEx capsEx = {0, NULL, 0};
    SurfaceCapsV2 capsV2 = {0};

    capsEx.version = SURFACE_CAP_V2;
    capsEx.capabilitySize = sizeof(capsV2);
    capsEx.capability = &capsV2;

    retval = IOCTL(fd, SURFACE_GET_CAPS_EX, &capsEx);

    if (retval != 0)
    {
        DBG((CVR_ERR, MOD_DAL, "SURFACE_CAP_V2 - IOCTL SURFACE_GET_CAPS_EX failed for fd %d rc 0x%X errno = %d ",fd,retval,errno));
        return retval;
    }

    *pPixelFormats = capsV2.pixelFormats;
    *pClutFormats = capsV2.clutFormats;
    *functionalityMask = capsV2.functionalityMask;
    pMaxDimension->width = capsV2.resolutionMax.width;
    pMaxDimension->height = capsV2.resolutionMax.height;

    if(capsV2.functionalityMask & (SURFACE_FEATURE_READ_ACCESS | SURFACE_FEATURE_WRITE_ACCESS))
    {
        *pReadWrite = TRUE;
    }
    else
    {
        *pReadWrite = FALSE;
    }

    return retval;
}
#endif

static int32_t populateSurfaceInfoVUnsupported(int32_t fd, uint32_t *pPixelFormats,uint32_t *pClutFormats,
                       Dimension *pMaxDimension,uint32_t *functionalityMask,BOOLEAN *pReadWrite)
{
    DBG((CVR_ERR, MOD_DAL, "SURFACE_CAP_Vx: Unsupported Version!!"));
    return ERR_DAVINCI_NOT_SUPPORTED;
}

int32_t surface_getInfo(int32_t fd, uint32_t *pPixelFormats,uint32_t *pClutFormats,
                           Dimension *pMaxDimension,uint32_t *functionalityMask,BOOLEAN *pReadWrite)
{
    int32_t retval = ERR_DAVINCI_FAILED;
    uint32_t version = 0;
    int32_t (*populateSurfaceInfo)(int32_t fd_, uint32_t *pPixelFormats_,uint32_t *pClutFormats_, Dimension *pMaxDimension_,uint32_t *functionalityMask_,BOOLEAN *pReadWrite_);

    DBG((CVR_API, MOD_DAL, "SURFACE_GET_CAPS_EX_VERSIONS on fd %d",fd));
    retval = IOCTL(fd, SURFACE_GET_CAPS_EX_VERSIONS, &version);
    if (retval != 0)
    {
        DBG((CVR_ERR, MOD_DAL, "ioctl SURFACE_GET_CAPS_EX_VERSIONS failed  rc:%d errno:%d\n", retval, errno));
        return retval;
    }

    DBG((CVR_MJR, MOD_DAL, "SURFACE_GET_CAPS_EX - capablity version=%d",version));

    switch (version)
    {
#ifdef SURFACE_CAP_V1
        case SURFACE_CAP_V1:
            populateSurfaceInfo = populateSurfaceInfoV1;
            break;
#endif

#ifdef SURFACE_CAP_V2
        case SURFACE_CAP_V2:
            populateSurfaceInfo = populateSurfaceInfoV2;
            break;
#endif
        default:
            DBG((CVR_ERR, MOD_DAL, "ERROR: Unsupported Version:0x%x !!", version));
            populateSurfaceInfo = populateSurfaceInfoVUnsupported;
    }

    retval = populateSurfaceInfo(fd, pPixelFormats, pClutFormats, pMaxDimension, functionalityMask, pReadWrite);

    DBG((CVR_MJR, MOD_DAL, "Dimension %dx%d, PixelFormat:0x08%X ClutFormat:0x08%X, functionalityMask:%X",
        pMaxDimension->width, pMaxDimension->height, *pPixelFormats,*pClutFormats, *functionalityMask));

    return retval;
}

int32_t CDISurface_finalize(CDISurface *THIS)
{
    zap(THIS);
    return ERR_DAVINCI_OK;
}

static
int32_t generic_releasePointer(    DavinciCanvas *canvas)
{
    if(canvas->driverData->getPointerCount == 0)
    {
        return ERR_DAVINCI_OK;  /* Already zero.Prevent rollover */
    }
    canvas->driverData->getPointerCount--;
    if ( ( canvas->driverData->readCache == NULL ) &&
         ( canvas->driverData->readLine != NULL ) )
    {
        if ( canvas->driverData->readLine != ((CDISurface *)(canvas->driverData->implementationData))->readModifyWriteBuffer)
        {
            daVinciHEAP_free( canvas->driverData->readLine);
            canvas->driverData->readLine = NULL;
        }
    }
    if (canvas->driverData->getPointerCount == 0)
    {
        canvas->driverData->readLine = NULL;
        canvas->driverData->readCache = NULL;
    }
    return ERR_DAVINCI_OK;
}

static
int32_t mapped_WriteBackPointer( DavinciCanvas *canvas )
{
    /* Pretty easy when we're mapped */
    return generic_releasePointer( canvas );
}

static
int32_t nonmapped_WriteBackPointer( DavinciCanvas *canvas )
{
    CDISurface *cdi = (CDISurface*)canvas->driverData->implementationData;
    void *data = (void *)canvas->driverData->readLine;
    int32_t x = canvas->driverData->cachePtrX;
    int32_t y = canvas->driverData->cachePtrY;
    int32_t pixels = canvas->driverData->width - canvas->driverData->cachePtrX;
    int32_t bpp = canvas->driver->pfBytesPerPixel();

    x+=canvas->driverData->x;
    y+=canvas->driverData->y;

    lseek( cdi->fd, (cdi->pixWidth * cdi->bytes_per_pixel * y) + (x*bpp), SEEK_SET );
    write( cdi->fd, data, pixels * bpp );

    return generic_releasePointer( canvas );
}

int32_t open_and_configure_surface(uint8_t surfaceindexEnum, int8_t* surfacenum)
{
     SurfaceCapsV1 caps_surface = {0, 0, 0};
     Dimension max_dimension ={0,0};
     BOOLEAN temp_bool = FALSE;
     SurfaceConfiguration config = {0};
     OperationArea opArea = {{{0}}};
     BlitterOperation blitterOp = {0};
     BlitterFillAreaOperation fillAreaOp = {{0}};
     uint32_t num_of_operations = 0;
     BlitterBufferEx *ptrbuff = NULL;
     int32_t status = ERR_DAVINCI_FAILED;
     int cdiErr = 0;
    *surfacenum = f_OSDSurfaces[surfaceindexEnum].surface_num;

    DBG((CVR_MJR, MOD_DAL, ">>f_OSDSurfaces[surfaceindexEnum:%d] CDI_surface_id %d, fd:%d", surfaceindexEnum, *surfacenum, f_OSDSurfaces[surfaceindexEnum].surface_fd));

    if(surface_getInfo(f_OSDSurfaces[surfaceindexEnum].surface_fd,&caps_surface.pixelFormats,&caps_surface.clutFormats,&max_dimension,&caps_surface.functionalityMask,&temp_bool) != ERR_DAVINCI_OK)
    {
        DBG((CVR_ERR, MOD_DAL, "CdiSurfaceGetInfo NOT OK for surface index= %d", surfaceindexEnum));
        return ERR_DAVINCI_FAILED;
    }

#ifdef USE_CLUT8
    config.pixelFormat      = PIXEL_FORMAT_CLUT8;/* FIXME - Get Preferred Format */
    config.clutFormat       = PIXEL_FORMAT_ARGB32_PACKED;
    DBG((CVR_MJR, MOD_DAL, "pixelFormat PIXEL_FORMAT_CLUT8, clutformat:PIXEL_FORMAT_ARGB32_PACKED selected"));
#else /* Use ARGB32_PACKED rather than CLUT8 */
#ifdef ENABLE_DV3_OPENGL_MODE
    if(OSD_SURFACE_PRIMARY_HD_0 == surfaceindexEnum)
    {
        config.pixelFormat      = PIXEL_FORMAT_ABGR_8888_PACKED; /* PIXEL_FORMAT_ABGR_8888_PACKED  brb changed to support opengl - PIXEL_FORMAT_ARGB_8888_PACKED_PREMULT */
         DBG((CVR_MJR, MOD_DAL, " Configure surface: OSD_SURFACE_PRIMARY_HD_0: ID[%d] FD[%d] expect ABGR8888 pixelformat[0x%x]",
                f_OSDSurfaces[surfaceindexEnum].surface_num,
                f_OSDSurfaces[surfaceindexEnum].surface_fd,
                config.pixelFormat));
    }
    else
#endif
    {
    config.pixelFormat      = PIXEL_FORMAT_ARGB_8888_PACKED_PREMULT;
    DBG((CVR_MJR, MOD_DAL, "pixelFormat PIXEL_FORMAT_ARGB_8888_PACKED_PREMULT selected"));
    }
    config.clutFormat       = 0;
#endif /* #ifdef CLUT8_WORKS #else */

    if(surfaceindexEnum == OSD_SURFACE_PRIMARY_SD_0 || surfaceindexEnum == OSD_SURFACE_PRIMARY_SD_1)
    {
        config.dimension.width  = SD_PAL_SCREEN_WIDTH;
        config.dimension.height = GenUtil_getSDHeight();
        DBG((CVR_MJR, MOD_DAL, "OSD_SURFACE_PRIMARY_SD_0/1: SurfaceIndex - %d width - %d height - %d",surfaceindexEnum,config.dimension.width, config.dimension.height));
    }
    else if ((cdiblender_isHDBlenderAvailable()) && ((surfaceindexEnum == OSD_SURFACE_PRIMARY_HD_0) || (surfaceindexEnum == OSD_SURFACE_PRIMARY_HD_1)))
    {
        /* Recommendation: The below can be  configured during bootup for the global variable width*/
        if (!OSDHDViewport_isHorizontalUpScaleSupported())
        {
           config.dimension.width = HD_1080P_SCREEN_WIDTH;
           config.dimension.height = osdresolution_getOutputScreenHeight();
        }
        else
        {
           config.dimension.width = osdresolution_getOutputScreenWidth();
           config.dimension.height = osdresolution_getOutputScreenHeight();
        }
       DBG((CVR_MJR, MOD_DAL, "OSD_SURFACE_PRIMARY_HD_0/1: SurfaceIndex - %d width - %d height - %d",surfaceindexEnum,config.dimension.width, config.dimension.height));
    }
    else
    {
        DBG((CVR_ERR, MOD_DAL, "ERROR: surface index %d is not valid",surfaceindexEnum));
        return ERR_DAVINCI_FAILED;
    }

    DBG((CVR_MJR, MOD_DAL, "config.dimension: %dX%d", config.dimension.width, config.dimension.height));
    cdiErr = IOCTL(f_OSDSurfaces[surfaceindexEnum].surface_fd, SURFACE_CONFIGURE, &config);
    if(cdiErr != ERR_DAVINCI_OK)
    {
        DBG((CVR_ERR, MOD_DAL, "SURFACE_CONFIGURE ioctl failed, errno = %d", errno));
        return ERR_DAVINCI_FAILED;
    }
    if(config.pixelFormat == PIXEL_FORMAT_CLUT8)
    {

        cdiErr = IOCTL(f_OSDSurfaces[surfaceindexEnum].surface_fd, SURFACE_SET_CLUT, init_getPointerToDefaultSurfaceClut());
        if(cdiErr != ERR_DAVINCI_OK)
        {
            DBG((CVR_ERR, MOD_DAL, "SURFACE_SET_CLUT ioctl failed errno = %d", errno));
            return ERR_DAVINCI_FAILED;
        }
    }
    else
    {
        DBG((CVR_MJR, MOD_DAL, "CLUT is not set as it is not CLUT8 format"));
    }

    DBG((CVR_MJR, MOD_DAL, "Clearing surface..."));
    opArea.dstArea.dimension.width    = config.dimension.width;
    opArea.dstArea.dimension.height    = config.dimension.height;
    opArea.dstArea.position.x        = 0;
    opArea.dstArea.position.y        = 0;
    num_of_operations                = 1;

    switch (surfaceindexEnum)
    {
        case OSD_SURFACE_PRIMARY_SD_0:
            {
                f_primarySDBuffEx.type                      = BLITTER_BUFFER_TYPE_EX_SURFACE;
                f_primarySDBuffEx.buffer.surface.surfaceId = *surfacenum;
                ptrbuff = &f_primarySDBuffEx;
                DBG((CVR_MJR, MOD_DAL, "OSD_SURFACE_PRIMARY_SD_0: Populating f_primarySDBuffEx structure src_id %d",f_primarySDBuffEx.buffer.surface.surfaceId));
                break;
            }
        case OSD_SURFACE_PRIMARY_HD_0:
            {
                f_primaryHDBuffEx0.type                     = BLITTER_BUFFER_TYPE_EX_SURFACE;
                f_primaryHDBuffEx0.buffer.surface.surfaceId = *surfacenum;
                ptrbuff = &f_primaryHDBuffEx0;
                DBG((CVR_MJR, MOD_DAL, "OSD_SURFACE_PRIMARY_HD_0: Populating primaryHDBuffEx0 structure src_id %d",f_primaryHDBuffEx0.buffer.surface.surfaceId));
                break;
            }
#ifdef GRAPHICS_SYNC_REFRESH_FLIP_MODEL
        case OSD_SURFACE_PRIMARY_HD_1:
            {
                f_primaryHDBuffEx1.type                     = BLITTER_BUFFER_TYPE_EX_SURFACE;
                f_primaryHDBuffEx1.buffer.surface.surfaceId = *surfacenum;
                ptrbuff = &f_primaryHDBuffEx1;
                DBG((CVR_MJR, MOD_DAL, "OSD_SURFACE_PRIMARY_HD_1: Populating primaryHDBuffEx1 structure src_id %d\n",f_primaryHDBuffEx1.buffer.surface.surfaceId));
                break;
            }
#endif  /*GRAPHICS_SYNC_REFRESH_FLIP_MODEL */
        default:
                DBG((CVR_CTN, MOD_DAL, "CAUTION: SURFACE NOT RECOGNIZED - surfaceindexEnum:%d", surfaceindexEnum));
            break;
    }
#ifdef ENABLE_DV3_OPENGL_MODE
	return ERR_DAVINCI_OK;
#endif

    if(ptrbuff != NULL)
    {
        blitterOp.parameters = &fillAreaOp ;
        if((status = blitter_populateOperations(NULL,NULL,ptrbuff,&opArea,TRANSPARENT_COLOUR,
                                                   ALPHA_MAX,0,BLITTER_OPERATION_FILL_AREA,&blitterOp)) == ERR_DAVINCI_OK)
        {
            status = blitter_executeOperationList(&blitterOp, num_of_operations);
        }

        if(status != ERR_DAVINCI_OK)
        {
            DBG((CVR_ERR, MOD_DAL, "ERROR: FAILED!! Unable to clear the buffer: surface index %d, status:%d\n",surfaceindexEnum, status));
        }
    }

    DBG((CVR_MJR, MOD_DAL, "max dimension width  = %d",max_dimension.width));
    DBG((CVR_MJR, MOD_DAL, "max dimension height = %d",max_dimension.height));

    DBG((CVR_MJR, MOD_DAL, "caps pixelFormats = 0x%X",caps_surface.pixelFormats));
    DBG((CVR_MJR, MOD_DAL, "caps clutFormats  = 0x%X",caps_surface.clutFormats));
    DBG((CVR_MJR, MOD_DAL, "caps functionalityMask = 0x%X",surfaceindexEnum,caps_surface.functionalityMask));

    DBG((CVR_MJR, MOD_DAL, "config clutFormat = 0x%X",config.clutFormat));
    DBG((CVR_MJR, MOD_DAL, "config pixelFormat = 0x%X",config.pixelFormat));
    DBG((CVR_MJR, MOD_DAL, "config dimension %dx%d",config.dimension.width, config.dimension.height));

    return ERR_DAVINCI_OK;
}

static
int32_t _registerPalette(   uint8_t firstColor, uint8_t lastColor,
                            uint8_t *alpha, uint8_t *red, uint8_t *green, uint8_t *blue )
{
    SurfaceCLUT clut = {0, 0, NULL};
    int i,count = (int)lastColor;
    static uint32_t argb[ 256 ] = {0};
    uint32_t rv = ERR_DAVINCI_OK;
    uint32_t fd = CDI_INVALID_SURFACE;

    clut.firstIndex = firstColor;
    clut.lastIndex = lastColor;
    clut.clut = argb;

    count-=(int)firstColor;
    count++;

    for ( i = 0; i < count; i ++ )
    {
        argb[i] = ( (*alpha++ ) << 24 );
        argb[i]|= ( (*red++   ) << 16 );
        argb[i]|= ( (*green++ ) <<  8 );
        argb[i]|= ( (*blue++  )       );
    }


    for ( count = 0; count < f_numSurfacesForSetClut; count ++ )
    {
        fd = f_OSDSurfaces[count].surface_fd;
        rv = IOCTL(fd, SURFACE_SET_CLUT, &clut);
        if((rv != OK))
        {
            DBG((CVR_ERR, MOD_DAL, "_registerPalette: SURFACE_SET_CLUT ioctl failed, rv = %d, errno = %d\n", rv, errno));
            rv = ERR_DAVINCI_FAILED;
        }
    }

    return rv;

}

void removeFDFromSetClutList( int fd )
{
    int i = 0;
    if (f_numSurfacesForSetClut > MAX_SURFACES_FOR_SET_CLUT)
    {
        return;
    }
    for ( i = 0; i < f_numSurfacesForSetClut; i ++ )
    {
        if ( f_surfacesForSetClut[i] == fd )
        {
            for ( ; i < f_numSurfacesForSetClut - 1; i ++ )
            {
                f_surfacesForSetClut[i] = f_surfacesForSetClut[i+1];
            }
            f_numSurfacesForSetClut--;
            break;
        }
    }
}
DRIVER_PROC_ADJUSTBRIGHTNESS CDISurface_proc_AdjustBrightness(CDISurface *THIS)
{

    DBG((CVR_MJR, MOD_DAL, "THIS->surfaceIdx: %d,THIS->pixelFormat: %d ",THIS->surfaceIdx,THIS->pixelFormat));
    switch(THIS->surfaceIdx)
    {
        case STILL_INDEX:
        case VIDEO_INDEX:
        return stub_AdjustBrightness;

        case OSD1_P0_INDEX:
        case OSD1_P1_INDEX:
        case OSD2_P0_INDEX:
        case OSD2_P1_INDEX:
        case DYNAMIC_PLANE_TYPE_INDEX:
        switch(THIS->pixelFormat)
        {
            case DAVINCI_PIXEL_FORMAT_CLUT8:
                return map_clut8_AdjustBrightness;

            case DAVINCI_PIXEL_FORMAT_ARGB32_PACKED:
                if (THIS->mem != NULL)
                return map_argb32_AdjustBrightness;
                break;
            case DAVINCI_PIXEL_FORMAT_ARGB32_PACKED_PREMULT:
                if (THIS->mem != NULL)
                return mapARGB32PremultAdjustBrightness;
                break;
            case DAVINCI_PIXEL_FORMAT_AYUV:
                if (THIS->mem != NULL)
                return map_ayuv32_AdjustBrightness;
                break;
        }
    }

    DBG((CVR_ERR, MOD_DAL, "ERROR: No suitable AdjustBrightness proc for surface %d, pixel format %d", THIS->surfaceIdx, THIS->pixelFormat));
    return stub_AdjustBrightness;
}
DRIVER_PROC_BLIT CDISurface_proc_Blit(CDISurface *cdi)
{
    return (DRIVER_PROC_BLIT)CDIBlit;
}
DRIVER_PROC_SHADEAREA CDISurface_proc_ShadeRect(CDISurface *THIS)
{
    return (DRIVER_PROC_SHADEAREA)CDIShadeRect;
}
/*******************************************************************************************
 * Called by stillplane, videoplane or osd to initialise a surface structure . e.g. osd1
 *
 * Params:  THIS        An empty surface structure
 *          w, h        Surface size
 *          sidx        STILL = 0, VIDEO = 1, OSD1 = 2, OSD2 = 3
 *                      Index into surface_list, blender Z position and
 *                      davinci_personality.surfaces
 *
 *******************************************************************************************/
int32_t CDISurface_new( CDISurface *THIS, int32_t w, int32_t h, int sidx )
{
    int32_t rc = ERR_DAVINCI_OK;
    BlitterOperation blitterOp = {0};
    BlitterFillAreaOperation fillAreaOp = {{0}};
    BlitterBufferEx *ptrBuff = NULL;
    OperationArea temp_opArea = {{{0}}};
    uint32_t num_of_ops = 0;

    DBG((CVR_MJR, MOD_DAL, "\nCDISurface_new: sidx= %d\n",sidx));

    THIS->pixWidth        = w;
    THIS->pixHeight            = h;
    THIS->surfaceIdx        = sidx;
    THIS->memsize        = 0;
    THIS->mem[0]        = NULL;

#ifdef USE_CLUT8
    THIS->pixelFormat        = DAVINCI_PIXEL_FORMAT_CLUT8;
    THIS->bytes_per_pixel    = BYTES_PER_PIXEL_CLUT8;
#else
    THIS->pixelFormat = GenUtil_GetSystemPixelFormat();
    THIS->bytes_per_pixel = BYTES_PER_PIXEL_ARGB32;
#endif
    THIS->fd             = CDI_INVALID_SURFACE;
    temp_opArea.dstArea.position.x   = temp_opArea.dstArea.position.y  = 0;
    temp_opArea.dstArea.dimension.width        = w;
    temp_opArea.dstArea.dimension.height    = h;

    switch (sidx)
    {
        case STILL_INDEX:
            DBG((CVR_MJR, MOD_DAL, "CDISurface_new:: STILL_INDEX\n"));
//TODO:: Need to check whether to really override w or not
#ifdef ENABLE_DV3_OPENGL_MODE
            w = DV3_OPENGL_STATIC_BUFFER_MAX_ALIGNED_WIDTH;
#endif
            rc = iframesurface_new( THIS, w, h, sidx );
            break;

        case VIDEO_INDEX:
            /*Fix Me*/
            DBG((CVR_MJR, MOD_DAL, "CDISurface_new: VIDEO_INDEX\n"));
            rc = ERR_DAVINCI_OK;
            break;

        case OSD1_P1_INDEX:
            {
                DBG((CVR_MJR, MOD_DAL, "CDISurface_new:: OSD1_P1_INDEX\n"));
                THIS->mem[0] = (void *)init_getOffscreenMemPointer();
                f_offscreen.mem = THIS->mem[0];
                /*Create a virtual surface*/
#ifdef ENABLE_DV3_OPENGL_MODE
            	w = OFFSCREEN_PIXMAP_WIDTH;//bonnie opengl change
            	THIS->pixWidth        = w;
            	THIS->pixHeight            = h;
                THIS->stride = w * THIS->bytes_per_pixel; //osdresolution_getInputScreenWidth() ;
#else
                THIS->stride = osdresolution_getInputScreenWidth() ;
#endif

                THIS->memsize = w * h * THIS->bytes_per_pixel ;
                f_offScreenBuffEx.type = BLITTER_BUFFER_TYPE_EX_BITMAP;
                f_offScreenBuffEx.buffer.surface.surfaceId = CDI_INVALID_SURFACE;
                f_offScreenBuffEx.buffer.bitmap.clut = 0;
                f_offScreenBuffEx.buffer.bitmap.clutPixelFormat = 0;
                f_offScreenBuffEx.buffer.bitmap.data = (void *)init_getOffscreenMemPointer();
                f_offScreenBuffEx.buffer.bitmap.dimension.width = w;
                f_offScreenBuffEx.buffer.bitmap.dimension.height = h;
                f_offScreenBuffEx.buffer.bitmap.numBytesPerLine = w * THIS->bytes_per_pixel;
                f_offScreenBuffEx.buffer.bitmap.pixelFormat = getDALPixelFormat(THIS->pixelFormat);
                ptrBuff = &f_offScreenBuffEx;

                DBG((CVR_MJR, MOD_DAL, "Index = %d Mem = %x, MemSize=%d",sidx, THIS->mem[0],THIS->memsize));
                rc = ERR_DAVINCI_OK;
                break;
            }
        case OSD1_P0_INDEX:
            {
                DBG((CVR_MJR, MOD_DAL, "CDISurface_new:: OSD1_P0_INDEX\n"));
                THIS->mem[0]    = (void *)init_getOnscreenMemPointer();
                f_onscreen.mem    = THIS->mem[0];

#ifdef ENABLE_DV3_OPENGL_MODE
             	w = ONSCREEN_PIXMAP_WIDTH;//bonnie opengl change
             	THIS->pixWidth        = w;
             	THIS->pixHeight       = h;

                THIS->memsize    = w * h * THIS->bytes_per_pixel ;
                THIS->stride = w * THIS->bytes_per_pixel;/*osdresolution_getInputScreenWidth();*/

#else
                THIS->memsize    = osdresolution_getInputScreenWidth() * osdresolution_getInputScreenHeight() * THIS->bytes_per_pixel ;
                THIS->stride = osdresolution_getInputScreenWidth();
#endif

                f_onScreenBuffEx.type = BLITTER_BUFFER_TYPE_EX_BITMAP;
                f_onScreenBuffEx.buffer.surface.surfaceId         = CDI_INVALID_SURFACE;
                f_onScreenBuffEx.buffer.bitmap.clut                = 0;
                f_onScreenBuffEx.buffer.bitmap.clutPixelFormat    = 0;
                f_onScreenBuffEx.buffer.bitmap.data                = (void *)init_getOnscreenMemPointer();
                f_onScreenBuffEx.buffer.bitmap.dimension.width    = w;
                f_onScreenBuffEx.buffer.bitmap.dimension.height    = h;
                f_onScreenBuffEx.buffer.bitmap.numBytesPerLine    = w * THIS->bytes_per_pixel;
                f_onScreenBuffEx.buffer.bitmap.pixelFormat = getDALPixelFormat(THIS->pixelFormat);
                ptrBuff = &f_onScreenBuffEx;

                DBG((CVR_MJR, MOD_DAL, "Index = %d Mem = %x, MemSize=%d",sidx, THIS->mem[0],THIS->memsize));
                rc = ERR_DAVINCI_OK;
                break;
            }
        case OSD2_P0_INDEX:
        case OSD2_P1_INDEX:
            rc = ERR_DAVINCI_OK;
            DBG((CVR_MJR, MOD_DAL, "Surfaces not supported as of now\n"));
            break;

        case DYNAMIC_PLANE_TYPE_INDEX:
            THIS->memsize = w * h * THIS->bytes_per_pixel;
#ifdef ENABLE_DV3_OPENGL_MODE
            THIS->stride = w * THIS->bytes_per_pixel;
#else
            THIS->stride = w;
#endif
           // THIS->mem[0] = daVinciHEAP_lock(THIS->bmhandle);
            DBG((CVR_MJR, MOD_DAL, "Index = %d Mem = %x, MemSize=%d", sidx, THIS->mem[0], THIS->memsize));
            rc = ERR_DAVINCI_OK;
            break;
        default:
            DAVINCI_ASSERT(sidx < MAX_SURFACE_INDEX);
            break;
    }
// TODO: To check whether this is necessary or not.
#ifdef ENABLE_DV3_OPENGL_MODE
	return rc;
#endif

    if(ptrBuff != NULL)
    {
        /*Clear the Offscreen/Onscreen Memory with transparent pixels*/
        num_of_ops = 1;
        blitterOp.parameters = &fillAreaOp ;
        if((rc = blitter_populateOperations(NULL,NULL,ptrBuff,&temp_opArea,TRANSPARENT_COLOUR,
                                              ALPHA_MAX,0,BLITTER_OPERATION_FILL_AREA,&blitterOp)) == ERR_DAVINCI_OK)
        {

            rc = blitter_executeOperationList(&blitterOp, num_of_ops);
        }
        else
            DBG((CVR_ERR, MOD_DAL, "Clearing failed: index %d\n",sidx));
    }

    if ( ( rc == ERR_DAVINCI_OK ) || ( rc == ERR_DAVINCI_NOACCESS ) )
    {
        rc = rc;
    }
    else
    {
        zap( THIS );
    }


    return rc;
}
DRIVER_PROC_REGISTER_PALETTE CDISurface_proc_RegisterPalette( CDISurface *THIS )
{
    if (THIS->pixelFormat == DAVINCI_PIXEL_FORMAT_CLUT8 )
    {
        addSurfaceToSetClutList(THIS->surfaceId);
        return (DRIVER_PROC_REGISTER_PALETTE)_registerPalette;
    }
    else
    {
        return NULL;
    }
}
DRIVER_PROC_TODRIVERCOLOR CDISurface_proc_ToDriverColor( CDISurface *THIS )
{
    switch( THIS->pixelFormat )
    {
    case 0:     /* no pixel format for surface, just give it a useable stub */
        return (DRIVER_PROC_TODRIVERCOLOR)argb32_ToDriverColor;
    case DAVINCI_PIXEL_FORMAT_CLUT8:
        return (DRIVER_PROC_TODRIVERCOLOR)clut8_ToDriverColor;
    case DAVINCI_PIXEL_FORMAT_ARGB32_PACKED:
        return (DRIVER_PROC_TODRIVERCOLOR)argb32_ToDriverColor;
    case DAVINCI_PIXEL_FORMAT_ARGB32_PACKED_PREMULT:
        return (DRIVER_PROC_TODRIVERCOLOR)argb32ToPremultDriverColor;
    case DAVINCI_PIXEL_FORMAT_YUV:
        return (DRIVER_PROC_TODRIVERCOLOR)yuv_ToDriverColor;
    case DAVINCI_PIXEL_FORMAT_ARGB4444_PACKED:
        return (DRIVER_PROC_TODRIVERCOLOR)argb4444_ToDriverColor;
    default:
        DBG((CVR_ERR, MOD_DAL, "ERROR: No suitable ToDriverColor proc for pixel format %d\n", THIS->pixelFormat ));
        return (DRIVER_PROC_TODRIVERCOLOR)stub_ToDriverColor;
    }
}

uint32_t DAL_toPlatformColor(uint32_t argbColor)
{
    uint32_t returnColor = 0;
    uint32_t pixelFormat = 0;

    daVinci2D_GetOSDFormat(&pixelFormat);
    switch(pixelFormat)
    {
        case DAVINCI_PIXEL_FORMAT_CLUT8:
            returnColor = clut8_ToDriverColor(NULL, argbColor);
            break;
        case DAVINCI_PIXEL_FORMAT_ARGB32_PACKED:
            returnColor = argb32_ToDriverColor(NULL, argbColor);
            break;
        case DAVINCI_PIXEL_FORMAT_ARGB32_PACKED_PREMULT:
            returnColor = argb32ToPremultDriverColor(NULL, argbColor);
            break;
        case DAVINCI_PIXEL_FORMAT_YUV:
            returnColor = yuv_ToDriverColor(NULL, argbColor);
            break;
        case DAVINCI_PIXEL_FORMAT_ARGB4444_PACKED:
            returnColor = argb4444_ToDriverColor(NULL, argbColor);
            break;
        default:
            DBG((CVR_ERR, MOD_DAL, "ERROR: Pixel format not supported %d\n", pixelFormat));
            returnColor = 0;
    }
    return returnColor;
}
 DRIVER_PROC_FROMDRIVERCOLOR CDISurface_proc_FromDriverColor( CDISurface *THIS )
{
    switch( THIS->pixelFormat )
    {
    case 0:     /* no pixel format for surface, just give it a useable stub */
        return (DRIVER_PROC_FROMDRIVERCOLOR)argb32_FromDriverColor;
    case DAVINCI_PIXEL_FORMAT_CLUT8:
        return (DRIVER_PROC_FROMDRIVERCOLOR)clut8_FromDriverColor;
    case DAVINCI_PIXEL_FORMAT_ARGB32_PACKED:
        return (DRIVER_PROC_FROMDRIVERCOLOR)argb32_FromDriverColor;
    case DAVINCI_PIXEL_FORMAT_ARGB32_PACKED_PREMULT:
        return (DRIVER_PROC_FROMDRIVERCOLOR)argb32FromPremultDriverColor;
    case DAVINCI_PIXEL_FORMAT_YUV:
        return (DRIVER_PROC_FROMDRIVERCOLOR)yuv_FromDriverColor;
    case DAVINCI_PIXEL_FORMAT_ARGB4444_PACKED:
        return (DRIVER_PROC_FROMDRIVERCOLOR)argb4444_FromDriverColor;
    default:
        DBG((CVR_ERR, MOD_DAL, "ERROR: No suitable FromDriverColor proc for pixel format %d\n", THIS->pixelFormat ));
        return (DRIVER_PROC_FROMDRIVERCOLOR)stub_FromDriverColor;
    }
}

DRIVER_PROC_FILL2D CDISurface_proc_Fill2D( CDISurface *THIS )
{
    switch( THIS->pixelFormat )
    {
    case DAVINCI_PIXEL_FORMAT_CLUT8:
        if ( THIS->mem == NULL )
            return (DRIVER_PROC_FILL2D)clut8_Fill2D;
        else
            return (DRIVER_PROC_FILL2D)map_clut8_Fill2D;
    case DAVINCI_PIXEL_FORMAT_ARGB32_PACKED:
    case DAVINCI_PIXEL_FORMAT_ARGB32_PACKED_PREMULT:
        if ( THIS->mem == NULL )
            return (DRIVER_PROC_FILL2D)argb32_Fill2D;
        else
            return (DRIVER_PROC_FILL2D)map_argb32_Fill2D;
    case DAVINCI_PIXEL_FORMAT_YUV:
        if ( THIS->mem == NULL )
            return (DRIVER_PROC_FILL2D)yuv_Fill2D;
        else
            return (DRIVER_PROC_FILL2D)map_yuv_Fill2D;
    case DAVINCI_PIXEL_FORMAT_ARGB4444_PACKED:
        if ( THIS->mem == NULL )
            return (DRIVER_PROC_FILL2D)argb4444_Fill2D;
        else
            return (DRIVER_PROC_FILL2D)map_argb4444_Fill2D;
    default:
        DBG((CVR_ERR, MOD_DAL, "ERROR: No suitable Fill2D proc for pixel format %d\n",
                    THIS->pixelFormat ));
        return (DRIVER_PROC_FILL2D)stub_Fill2D;
    }
}



DRIVER_PROC_WRITE_8BPP_SCANLINE CDISurface_proc_Write8BPPScanline( CDISurface *THIS )
{
    switch( THIS->pixelFormat )
    {
    case DAVINCI_PIXEL_FORMAT_CLUT8:
        if ( THIS->mem == NULL )
            return (DRIVER_PROC_WRITE_8BPP_SCANLINE)clut8_Write8BPPScanline;
        else
            return (DRIVER_PROC_WRITE_8BPP_SCANLINE)map_clut8_Write8BPPScanline;
    case DAVINCI_PIXEL_FORMAT_ARGB32_PACKED:
        if ( THIS->mem == NULL )
            return (DRIVER_PROC_WRITE_8BPP_SCANLINE)argb32_Write8BPPScanline;
        else
            return (DRIVER_PROC_WRITE_8BPP_SCANLINE)map_argb32_Write8BPPScanline;
    case DAVINCI_PIXEL_FORMAT_ARGB32_PACKED_PREMULT:
        if ( THIS->mem == NULL )
            return (DRIVER_PROC_WRITE_8BPP_SCANLINE)argb32PremultWrite8BPPScanline;
        else
            return (DRIVER_PROC_WRITE_8BPP_SCANLINE)mapARGB32PremultWrite8BPPScanline;
    case DAVINCI_PIXEL_FORMAT_YUV:
        if ( THIS->mem == NULL )
            return (DRIVER_PROC_WRITE_8BPP_SCANLINE)yuv_Write8BPPScanline;
        else
            return (DRIVER_PROC_WRITE_8BPP_SCANLINE)map_yuv_Write8BPPScanline;
    case DAVINCI_PIXEL_FORMAT_ARGB4444_PACKED:
        if ( THIS->mem == NULL )
            return (DRIVER_PROC_WRITE_8BPP_SCANLINE)argb4444_Write8BPPScanline;
        else
            return (DRIVER_PROC_WRITE_8BPP_SCANLINE)map_argb4444_Write8BPPScanline;
    default:
        DBG((CVR_ERR, MOD_DAL, "ERROR: No suitable Write8BPPScanline proc for pixel format %d\n",
                    THIS->pixelFormat ));
        return (DRIVER_PROC_WRITE_8BPP_SCANLINE)stub_Write8BPPScanline;
    }
}

DRIVER_PROC_GETPOINTER CDISurface_proc_GetPointer( CDISurface *THIS )
{
    switch( THIS->pixelFormat )
    {
    case DAVINCI_PIXEL_FORMAT_CLUT8:
        if ( THIS->mem == NULL )
            return (DRIVER_PROC_GETPOINTER)clut8_GetPointer;
        else
            return (DRIVER_PROC_GETPOINTER)map_clut8_GetPointer;
    case DAVINCI_PIXEL_FORMAT_ARGB32_PACKED:
    case DAVINCI_PIXEL_FORMAT_ARGB32_PACKED_PREMULT:
        if ( THIS->mem == NULL )
            return (DRIVER_PROC_GETPOINTER)argb32_GetPointer;
        else
            return (DRIVER_PROC_GETPOINTER)map_argb32_GetPointer;
    case DAVINCI_PIXEL_FORMAT_YUV:
        if ( THIS->mem == NULL )
            return (DRIVER_PROC_GETPOINTER)yuv_GetPointer;
        else
            return (DRIVER_PROC_GETPOINTER)map_yuv_GetPointer;
    case DAVINCI_PIXEL_FORMAT_ARGB4444_PACKED:
        if ( THIS->mem == NULL )
            return (DRIVER_PROC_GETPOINTER)argb4444_GetPointer;
        else
            return (DRIVER_PROC_GETPOINTER)map_argb4444_GetPointer;
    default:
        DBG((CVR_ERR, MOD_DAL, "ERROR: No suitable GetPointer proc for pixel format %d\n",
                    THIS->pixelFormat ));
        return (DRIVER_PROC_GETPOINTER)stub_GetPointer;
    }
}

/* *******************************************************************************
 *
 * Generic scanline buffer release.
 *
 * Supports all pixel formats and mapping types - completely generic.
 *
 ****************************************************************************** */

DRIVER_PROC_RELEASEPOINTER CDISurface_proc_ReleasePointer( CDISurface *THIS )
{
    return (DRIVER_PROC_RELEASEPOINTER)generic_releasePointer;
}

/* *******************************************************************************
 *
 * Writeback Pointer
 *
 ****************************************************************************** */


DRIVER_PROC_WRITEBACKPOINTER CDISurface_proc_WriteBackPointer( CDISurface *THIS )
{
    if ( THIS->mem == NULL ) return (DRIVER_PROC_WRITEBACKPOINTER)nonmapped_WriteBackPointer;
    else                     return (DRIVER_PROC_WRITEBACKPOINTER)mapped_WriteBackPointer;
}
DRIVER_PROC_WRITEIMAGELINE CDISurface_proc_WriteImageLine( CDISurface *THIS )
{
    switch( THIS->pixelFormat )
    {
    case DAVINCI_PIXEL_FORMAT_CLUT8:
        if ( THIS->mem == NULL )
            return (DRIVER_PROC_WRITEIMAGELINE)clut8_WriteImageLine;
        else
            return (DRIVER_PROC_WRITEIMAGELINE)map_clut8_WriteImageLine;
    case DAVINCI_PIXEL_FORMAT_ARGB32_PACKED:
        if ( THIS->mem == NULL )
            return (DRIVER_PROC_WRITEIMAGELINE)argb32_WriteImageLine;
        else
            return (DRIVER_PROC_WRITEIMAGELINE)map_argb32_WriteImageLine;
    case DAVINCI_PIXEL_FORMAT_ARGB32_PACKED_PREMULT:
        if ( THIS->mem == NULL )
            return (DRIVER_PROC_WRITEIMAGELINE)argb32PremultWriteImageLine;
        else
            return (DRIVER_PROC_WRITEIMAGELINE)mapARGB32PremultWriteImageLine;
    case DAVINCI_PIXEL_FORMAT_YUV:
        if ( THIS->mem == NULL )
            return (DRIVER_PROC_WRITEIMAGELINE)yuv_WriteImageLine;
        else
            return (DRIVER_PROC_WRITEIMAGELINE)map_yuv_WriteImageLine;
    case DAVINCI_PIXEL_FORMAT_ARGB4444_PACKED:
        if ( THIS->mem == NULL )
            return (DRIVER_PROC_WRITEIMAGELINE)argb4444_WriteImageLine;
        else
            return (DRIVER_PROC_WRITEIMAGELINE)map_argb4444_WriteImageLine;
    default:
        DBG((CVR_ERR, MOD_DAL, "ERROR: No suitable WriteImageLine proc for pixel format %d\n",
                    THIS->pixelFormat ));
        return (DRIVER_PROC_WRITEIMAGELINE)stub_WriteImageLine;
    }
}

DRIVER_PROC_BLENDIMAGE CDISurface_proc_WriteImage(CDISurface *THIS)
{
    return NULL;
}

DRIVER_PROC_WRITEIMAGELINEVERT CDISurface_proc_WriteImageLineVert( CDISurface *THIS )
{
    switch( THIS->pixelFormat )
    {
    case DAVINCI_PIXEL_FORMAT_CLUT8:
        if ( THIS->mem == NULL )
            return (DRIVER_PROC_WRITEIMAGELINEVERT)clut8_WriteImageLineVertical;
        else
            return (DRIVER_PROC_WRITEIMAGELINEVERT)map_clut8_WriteImageLineVertical;
    case DAVINCI_PIXEL_FORMAT_ARGB32_PACKED:
        if ( THIS->mem == NULL )
            return (DRIVER_PROC_WRITEIMAGELINEVERT)argb32_WriteImageLineVertical;
        else
            return (DRIVER_PROC_WRITEIMAGELINEVERT)map_argb32_WriteImageLineVertical;
    case DAVINCI_PIXEL_FORMAT_ARGB32_PACKED_PREMULT:
        if ( THIS->mem == NULL )
            return (DRIVER_PROC_WRITEIMAGELINEVERT)argb32PremultWriteImageLineVertical;
        else
            return (DRIVER_PROC_WRITEIMAGELINEVERT)mapARGB32PremultWriteImageLineVertical;
    case DAVINCI_PIXEL_FORMAT_YUV:
        if ( THIS->mem == NULL )
            return (DRIVER_PROC_WRITEIMAGELINEVERT)yuv_WriteImageLineVertical;
        else
            return (DRIVER_PROC_WRITEIMAGELINEVERT)map_yuv_WriteImageLineVertical;
    case DAVINCI_PIXEL_FORMAT_ARGB4444_PACKED:
        if ( THIS->mem == NULL )
            return (DRIVER_PROC_WRITEIMAGELINEVERT)argb4444_WriteImageLineVertical;
        else
            return (DRIVER_PROC_WRITEIMAGELINEVERT)map_argb4444_WriteImageLineVertical;
    default:
        DBG((CVR_ERR, MOD_DAL, "ERROR: No suitable WriteImageLineVertical proc for pixel format %d\n",
                    THIS->pixelFormat ));
        return (DRIVER_PROC_WRITEIMAGELINEVERT)stub_WriteImageLineVertical;
    }
}

DRIVER_PROC_WRITEIMAGELINEVERT CDISurface_proc_WriteImageLineReverse( CDISurface *THIS )
{
    switch( THIS->pixelFormat )
    {
    case DAVINCI_PIXEL_FORMAT_CLUT8:
        if ( THIS->mem == NULL )
            return (DRIVER_PROC_WRITEIMAGELINEVERT)clut8_WriteImageLineReverse;
        else
            return (DRIVER_PROC_WRITEIMAGELINEVERT)map_clut8_WriteImageLineReverse;
    case DAVINCI_PIXEL_FORMAT_ARGB32_PACKED:
        if ( THIS->mem == NULL )
            return (DRIVER_PROC_WRITEIMAGELINEVERT)argb32_WriteImageLineReverse;
        else
            return (DRIVER_PROC_WRITEIMAGELINEVERT)map_argb32_WriteImageLineReverse;
    case DAVINCI_PIXEL_FORMAT_ARGB32_PACKED_PREMULT:
        if ( THIS->mem == NULL )
          return (DRIVER_PROC_WRITEIMAGELINEVERT)argb32PremultWriteImageLineReverse;
        else
          return (DRIVER_PROC_WRITEIMAGELINEVERT)mapARGB32PremultWriteImageLineReverse;
    case DAVINCI_PIXEL_FORMAT_YUV:
        if ( THIS->mem == NULL )
            return (DRIVER_PROC_WRITEIMAGELINEVERT)yuv_WriteImageLineReverse;
        else
            return (DRIVER_PROC_WRITEIMAGELINEVERT)map_yuv_WriteImageLineReverse;
    case DAVINCI_PIXEL_FORMAT_ARGB4444_PACKED:
        if ( THIS->mem == NULL )
            return (DRIVER_PROC_WRITEIMAGELINEVERT)argb4444_WriteImageLineReverse;
        else
            return (DRIVER_PROC_WRITEIMAGELINEVERT)map_argb4444_WriteImageLineReverse;
    default:
        DBG((CVR_ERR, MOD_DAL, "ERROR: No suitable WriteImageLineReverse proc for pixel format %d\n",
                    THIS->pixelFormat ));
        return (DRIVER_PROC_WRITEIMAGELINEVERT)stub_WriteImageLineReverse;
    }
}

DRIVER_PROC_WRITEIMAGELINEVERTREVERSE CDISurface_proc_WriteImageLineVertReverse( CDISurface *THIS )
{
    switch( THIS->pixelFormat )
    {
    case DAVINCI_PIXEL_FORMAT_CLUT8:
        if ( THIS->mem == NULL )
            return (DRIVER_PROC_WRITEIMAGELINEVERTREVERSE)clut8_WriteImageLineVerticalReverse;
        else
            return (DRIVER_PROC_WRITEIMAGELINEVERTREVERSE)map_clut8_WriteImageLineVerticalReverse;
    case DAVINCI_PIXEL_FORMAT_ARGB32_PACKED:
        if ( THIS->mem == NULL )
            return (DRIVER_PROC_WRITEIMAGELINEVERTREVERSE)argb32_WriteImageLineVerticalReverse;
        else
            return (DRIVER_PROC_WRITEIMAGELINEVERTREVERSE)map_argb32_WriteImageLineVerticalReverse;
    case DAVINCI_PIXEL_FORMAT_ARGB32_PACKED_PREMULT:
        if ( THIS->mem == NULL )
          return (DRIVER_PROC_WRITEIMAGELINEVERTREVERSE)argb32PremultWriteImageLineVerticalReverse;
        else
          return (DRIVER_PROC_WRITEIMAGELINEVERTREVERSE)mapARGB32PremultWriteImageLineVerticalReverse;

    case DAVINCI_PIXEL_FORMAT_YUV:
        if ( THIS->mem == NULL )
            return (DRIVER_PROC_WRITEIMAGELINEVERTREVERSE)yuv_WriteImageLineVerticalReverse;
        else
            return (DRIVER_PROC_WRITEIMAGELINEVERTREVERSE)map_yuv_WriteImageLineVerticalReverse;
    case DAVINCI_PIXEL_FORMAT_ARGB4444_PACKED:
        if ( THIS->mem == NULL )
            return (DRIVER_PROC_WRITEIMAGELINEVERTREVERSE)argb4444_WriteImageLineVerticalReverse;
        else
            return (DRIVER_PROC_WRITEIMAGELINEVERTREVERSE)map_argb4444_WriteImageLineVerticalReverse;
    default:
        DBG((CVR_ERR, MOD_DAL, "ERROR: No suitable WriteImageLineVerticalReverse proc for pixel format %d\n", THIS->pixelFormat ));
        return (DRIVER_PROC_WRITEIMAGELINEVERTREVERSE)stub_WriteImageLineVerticalReverse;
    }
}

/* *******************************************************************************
 *
 * Routine to get surface dimensions - completely generic.
 *
 ****************************************************************************** */

int32_t CDISurface_generic_getDimensions( CDISurface *THIS, int32_t *pw, int32_t *ph )
{
    pw[0] = THIS->pixWidth;
    ph[0] = THIS->pixHeight;
    return ERR_DAVINCI_OK;
}

/* *******************************************************************************
 *
 * Routine to get output window - generic.
 *
 ****************************************************************************** */

int32_t CDISurface_generic_getOutputWindow( CDISurface *THIS, int32_t *px, int32_t *py, int32_t *pw, int32_t *ph )
{
    int rc = ERR_DAVINCI_OK;
    return rc;
}

/* *******************************************************************************
 *
 * Routine to set output window - generic.
 *
 ****************************************************************************** */

int32_t CDISurface_generic_setOutputWindow( CDISurface *THIS, int32_t x, int32_t y, int32_t w, int32_t h )
{
    int rc=ERR_DAVINCI_OK;
    return rc;
}

/* *******************************************************************************
 *
 * Routine to get input window - generic.
 *
 ****************************************************************************** */

int32_t CDISurface_generic_getInputWindow( CDISurface *THIS, int32_t *px, int32_t *py, int32_t *pw, int32_t *ph )
{
    int rc = ERR_DAVINCI_OK;
    return rc;
}

/* *******************************************************************************
 *
 * Routine to set input window - generic.
 *
 ****************************************************************************** */

int32_t CDISurface_generic_setInputWindow( CDISurface *THIS, int32_t x, int32_t y, int32_t w, int32_t h )
{
    int rc=ERR_DAVINCI_OK;
    return rc;
}

/* *******************************************************************************
 *
 * Routine to get global alpha - generic code.
 *
 ****************************************************************************** */

int32_t CDISurface_generic_getMixWeight( CDISurface *THIS, uint8_t *res )
{
    int rc = ERR_DAVINCI_OK;
    return rc;
}

/* *******************************************************************************
 *
 * Routine to set global alpha - generic code.
 *
 ****************************************************************************** */

int32_t CDISurface_generic_setMixWeight( CDISurface *THIS, uint8_t alpha )
{
    int rc = ERR_DAVINCI_OK;
    return rc;
}

/* *******************************************************************************
 *
 * Routine to get the enabled status ( on blender? ) of a surface - generic.
 *
 ****************************************************************************** */

int32_t CDISurface_generic_getEnableStatus( CDISurface *THIS, BOOLEAN *flag )
{
    int rc = ERR_DAVINCI_OK;

    if(THIS->surfaceIdx == STILL_INDEX)
    {
        *flag = f_StillPlaneEnabled;
        DBG((CVR_MJR, MOD_DAL, "CDISurface_generic_getEnableStatus:: Still Plane: flag - %d\n",f_StillPlaneEnabled));
    }
    return rc;
}

/* *******************************************************************************
 *
 * Routine to enable surface ( place on blender ) - generic code.
 *
 ****************************************************************************** */

int32_t CDISurface_generic_enable( CDISurface *THIS, BOOLEAN flag )
{
    int32_t rc = ERR_DAVINCI_OK;
    DavinciRect rectUpdate_enable = {0,0,0,0};

#ifndef OSD_REFRESH_TIMER_USED
    OS_EVENT *OSDEventQueue = NULL;
    OS_STATUS os_status = 0;
#endif
    if(THIS->surfaceIdx == STILL_INDEX && f_StillPlaneEnabled!= flag)
    {
        cdi_refreshLock(0);
        f_StillPlaneEnabled = flag;
        /*Adding the rectangle to update*/
        rectUpdate_enable.x = 0;
        rectUpdate_enable.y = 0;
        rectUpdate_enable.width = osdresolution_getInputScreenWidth();
        rectUpdate_enable.height = osdresolution_getInputScreenHeight();

        CDI_Update_DirtyRect(rectUpdate_enable);
        f_onscreen.dirty = TRUE;
        cdi_refreshUnLock();
#ifndef OSD_REFRESH_TIMER_USED
        OSDEventQueue = getPointerToOSDEventQueue();
        if((os_status = OSQPostPayload(OSDEventQueue, OSDREFRESH_EV_REFRESH, NULL, 0)) != OS_NO_ERR)
        {
            DBG((CVR_ERR, MOD_DAL, "CDISurface_generic_enable:: OSDREFRESH_EV_REFRESH posting failed OS_Status - %d\n",os_status));
        }
#endif /* !OSD_REFRESH_TIMER_USED */
        DBG((CVR_MJR, MOD_DAL, "CDISurface_generic_enable Still Plane: flag - %d\n",flag));
    }

    return rc;
}

/* *******************************************************************************
 *
 * Generic routine, surface updated
 *
 ****************************************************************************** */

int32_t CDISurface_generic_updated( CDISurface *THIS )
{
    osd_surface *osd = NULL;
#ifndef OSD_REFRESH_TIMER_USED
    OS_EVENT *OSDEventQueue = NULL;
    OS_STATUS os_status = 0;
#endif

#ifdef FEATURE_ANDROID_PROFILE
    if(!APIGetRenderingState())
    {
        /* Android app is active , EPG/EVO is in hidden state */
        return ERR_DAVINCI_OK;
    }
#endif
    if(THIS->surfaceIdx == OSD1_P0_INDEX)
    {
        osd = &f_onscreen;
        osd->dirty = TRUE;

#ifndef OSD_REFRESH_TIMER_USED
         /* Force an OSD refresh */
        OSDEventQueue = getPointerToOSDEventQueue();
        if((os_status = OSQPostPayload(OSDEventQueue, OSDREFRESH_EV_REFRESH, NULL, 0))
                  != OS_NO_ERR)
        {
            DBG((CVR_ERR, MOD_DAL, "CDISurface_generic_updated:: OSDREFRESH_EV_REFRESH posting failed OS_Status - %d\n",os_status));
        }
#else
            /* RefreshTimer, when times out, will take care of refreshing the OSD  */
#endif
    }
    else if(THIS->surfaceIdx == OSD1_P1_INDEX)
    {
        osd = &f_offscreen;
        osd->dirty = TRUE;
    }
     else if(THIS->surfaceIdx == DYNAMIC_PLANE_TYPE_INDEX)
     {
        osd = &f_onscreen;
        osd->dirty = TRUE;
        cdi_triggerRefresh();
     }
    return ERR_DAVINCI_OK;
}


/* *******************************************************************************
 *
 * Routine sync line (copy) from one surface to another, but only when both surfaces
 * are the same pixel encoding please! (Used by "shadow" canvases in daVinci )
 *
 ****************************************************************************** */

int32_t CDISurface_generic_syncLine( CDISurface *source, CDISurface *dest,
                                      uint32_t line, uint32_t x, uint32_t width )
{
    /* Warning - this will break on any planar mode */
    if ( source->mem )
    {
        uint8_t *s = (uint8_t*)source->mem;
        uint8_t *d = (uint8_t*)dest->mem;
        uint32_t bpp = source->bytes_per_pixel;
        s+=(source->pixWidth * source->bytes_per_pixel * line) + ( x * bpp );
        d+=(dest->pixWidth * dest->bytes_per_pixel * line) + ( x * bpp );
        memcpy( d, s, width * bpp );
    }
    else
    {
        lseek( source->fd, (source->pixWidth * source->bytes_per_pixel * line), SEEK_SET );
        read( source->fd, source->readModifyWriteBuffer, (source->pixWidth * source->bytes_per_pixel));
        lseek( dest->fd, (dest->pixWidth * dest->bytes_per_pixel * line), SEEK_SET );
        write( dest->fd, source->readModifyWriteBuffer, (dest->pixWidth * dest->bytes_per_pixel));
    }
    return ERR_DAVINCI_OK;
}

int32_t cdi_triggerRefresh()
{

#ifndef OSD_REFRESH_TIMER_USED
    OS_STATUS osStatus = 0;
#endif

    int32_t rc = ERR_DAVINCI_OK;
    f_onscreen.dirty = TRUE;

#ifndef OSD_REFRESH_TIMER_USED
    osStatus = OSQPostPayload(OSD_EV_QUEUE, OSDREFRESH_EV_REFRESH, NULL, 0);
    if (osStatus != OS_NO_ERR)
    {
        rc = ERR_DAVINCI_FAILED;
        DBG((CVR_ERR, MOD_DAL, "iframedecoder_decodeIFrame:: OSDREFRESH_EV_REFRESH posting failed OS_Status - %d\n",osStatus));
    }
#endif
    return rc;
}

BOOLEAN cdi_isStillPlaneEnabled(void)
{
    return f_StillPlaneEnabled;
}

/*Close all opened cdi surfaces by Graphics. This function called during Graphics shutdown*/
void cdisurface_closeAllGfxSurfaces(void)
{
    int32_t retval = ERR_DAVINCI_OK;

    if(f_OSDSurfaces[OSD_SURFACE_PRIMARY_SD_0].surface_fd != CDI_INVALID_SURFACE )
    {
        retval = close(f_OSDSurfaces[OSD_SURFACE_PRIMARY_SD_0].surface_fd);
        f_OSDSurfaces[OSD_SURFACE_PRIMARY_SD_0].surface_fd = CDI_INVALID_SURFACE;
        if(retval != CDI_OK)
        {
            DBG((CVR_ERR, MOD_DAL, " Failed:: Not able to close SDsurface with  fd - %d rv - %d.  Error Ignored\n",f_OSDSurfaces[OSD_SURFACE_PRIMARY_SD_0].surface_fd,retval));
        }

    }
    else
    {
        DBG((CVR_ERR, MOD_DAL, "cdisurface_closeAllGfxSurfaces() Error Ignored: Already closed. \n"));
    }
    if(f_OSDSurfaces[OSD_SURFACE_PRIMARY_HD_0].surface_fd != CDI_INVALID_SURFACE )
    {
        retval = close(f_OSDSurfaces[OSD_SURFACE_PRIMARY_HD_0].surface_fd);
        f_OSDSurfaces[OSD_SURFACE_PRIMARY_HD_0].surface_fd = CDI_INVALID_SURFACE;
        if(retval != CDI_OK)
        {
            DBG((CVR_ERR, MOD_DAL, " Failed:: Not able to close HDsurface with  fd - %d rv - %d.  Error Ignored\n",f_OSDSurfaces[OSD_SURFACE_PRIMARY_HD_0].surface_fd,retval));
        }

    }
    else
    {
        DBG((CVR_ERR, MOD_DAL, "cdisurface_closeAllGfxSurfaces() Error Ignored: Already closed. \n"));
    }
#ifdef GRAPHICS_SYNC_REFRESH_FLIP_MODEL
    if(f_OSDSurfaces[OSD_SURFACE_PRIMARY_HD_1].surface_fd != CDI_INVALID_SURFACE )
    {
        retval = close(f_OSDSurfaces[OSD_SURFACE_PRIMARY_HD_1].surface_fd);
        f_OSDSurfaces[OSD_SURFACE_PRIMARY_HD_1].surface_fd = CDI_INVALID_SURFACE;
        if(retval != CDI_OK)
        {
            DBG((CVR_ERR, MOD_DAL, " Failed:: Not able to close Second HDsurface with  fd - %d rv - %d.  Error Ignored\n",f_OSDSurfaces[OSD_SURFACE_PRIMARY_HD_1].surface_fd,retval));
        }

    }
    else
    {
        DBG((CVR_ERR, MOD_DAL, "cdisurface_closeAllGfxSurfaces() Error Ignored: Already closed. \n"));
    }
#endif
}

uint32_t surface_GetCDIPixelFormat(BlitterBufferEx * blitterBufferEx)
{
    if(blitterBufferEx == NULL)
    {
        DBG((CVR_ERR, MOD_DAL, "surface_GetCDIPixelFormat(): blitterBufferEx is NULL"));
        return ERR_DAVINCI_BADPARAM;
    }
    else
        return blitterBufferEx->buffer.bitmap.pixelFormat;
}

void surface_EnableStillPlane(void)
{
    f_StillPlaneEnabled = TRUE;
}
#if defined (GRAPHICS_CONFIG_POWER_MANAGEMENT_SUPPORT) || defined (GRAPHICS_OTT_APPS_DEVICE_SHARING_ENABLED)
/****************************************************************
 *                                                                                                        *
 *  Function Name : openGfxAndIFrameSurface                                           *
 *                                                                                                        *
 *  Description   : API to open all GFX (HD and SD) and IFrame Surfaces        *
 *                      in Resume Mode for Power Management                           *
 *                                                                                                        *
 *  Returns       : Does not Return anything                                               *
 *                                                                                                        *
 ****************************************************************/
uint32_t openGfxAndIFrameSurface(void)
{
    char surfaceName[NDS_MAX_DEV_LENGTH] = {0};
    int32_t fd = CDI_INVALID_SURFACE;
    int32_t retval = ERR_DAVINCI_OK;
    int flags = O_RDWR;
#if defined(GRAPHICS_OTT_APPS_DEVICE_SHARING_ENABLED) && defined(O_CLOEXEC)
    flags = flags | O_CLOEXEC;
#endif

    /* Opening IFrame Surface */
    sprintf(surfaceName, "%s%u",
            SURFACE_PATH_X,
            iframesurface_getIFrameSurface());

    fd = open(surfaceName, flags);
    if(fd != CDI_INVALID)
    {
        /* Updating the File Descriptor in the global variable for Iframe Surface */
        iframesurface_setSurfaceFD(fd);
    }
    else
    {
        DBG((CVR_ERR, MOD_DAL, "openGfxAndIFrameSurface() : Failed to open surface %d",
                iframesurface_getIFrameSurface()));
        retval = ERR_DAVINCI_FAILED;
    }

    if(cdiblender_isHDBlenderAvailable() == TRUE)
    {
        /* Opening HD 0 Surface */
        sprintf(surfaceName, "%s%u",
                SURFACE_PATH_X,
                f_OSDSurfaces[OSD_SURFACE_PRIMARY_HD_0].surface_num);

        fd = open(surfaceName, flags);
        if(fd != CDI_INVALID)
        {
            /* Updating the File Descriptor in the global variable for HD 0 Surface */
            f_OSDSurfaces[OSD_SURFACE_PRIMARY_HD_0].surface_fd = fd;
        }
        else
        {
            DBG((CVR_ERR, MOD_DAL, "openGfxAndIFrameSurface() : Failed to open surface %d",
                    f_OSDSurfaces[OSD_SURFACE_PRIMARY_HD_0].surface_num));
            retval = ERR_DAVINCI_FAILED;
        }

#ifdef GRAPHICS_SYNC_REFRESH_FLIP_MODEL
        /* Opening HD 1 Surface */
        sprintf(surfaceName, "%s%u",\
                SURFACE_PATH_X,
                f_OSDSurfaces[OSD_SURFACE_PRIMARY_HD_1].surface_num);

        fd = open(surfaceName, flags);
        if(fd != CDI_INVALID)
        {
            /* Updating the File Descriptor in the global variable for HD 1 Surface */
            f_OSDSurfaces[OSD_SURFACE_PRIMARY_HD_1].surface_fd = fd;
        }
        else
        {
            DBG((CVR_ERR, MOD_DAL, "openGfxAndIFrameSurface() : Failed to open surface %d",
                    f_OSDSurfaces[OSD_SURFACE_PRIMARY_HD_1].surface_num));
            retval = ERR_DAVINCI_FAILED;
        }
#endif  /* GRAPHICS_SYNC_REFRESH_FLIP_MODEL */
    }

    if(cdiblender_isSDBlenderAvailable() == TRUE)
    {
        /* Opening Surface SD */
        sprintf(surfaceName, "%s%u",
                SURFACE_PATH_X,
                f_OSDSurfaces[OSD_SURFACE_PRIMARY_SD_0].surface_num);

        fd = open(surfaceName, flags);
        if(fd != CDI_INVALID)
        {
            /* Updating the File Descriptor in the global variable for SD Surface */
            f_OSDSurfaces[OSD_SURFACE_PRIMARY_SD_0].surface_fd = fd;
        }
        else
        {
            DBG((CVR_ERR, MOD_DAL, "openGfxAndIFrameSurface() : Failed to open surface %d",
                    f_OSDSurfaces[OSD_SURFACE_PRIMARY_SD_0].surface_num));
            retval = ERR_DAVINCI_FAILED;
        }
    }
    return retval;
}
#endif  /* #if defined (GRAPHICS_CONFIG_POWER_MANAGEMENT_SUPPORT) || defined (GRAPHICS_OTT_APPS_DEVICE_SHARING_ENABLED)*/

