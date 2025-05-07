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
*  File Name       : cdi_plane.c
*  Description     : It contains the entire functions specific to CDI platform.
*  Author          : Janakiram
*  Module/Component: Graphics
*  Date             : 28-04-2011
*********************************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:     $$Author:     $$Date:    $
*
********************************************************************************************** */
#include "davinci2d.h"
#include "davincidebug.h"
#include "cdi.h"
#include "davinciapi_type.h"
#include "davinciheap.h"
#include "blitter.h"
#include "cdi_blitter.h"
#include "plane.h"
#include "dal_plane.h"
#include "genutil.h"
#include "egladapter.h"

extern void DAL_GetRectAsPerRenderingResolution(DavinciRect dirtyRect, CDISurface *surface, DavinciRect *renderingResolutionRect);
extern int32_t cdi_refreshUnLock( void);
extern int32_t cdi_refreshLock(uint16_t timeout);

#ifndef DAVINCI_DYNAMIC_OSD_PLANES
 static void *onscreenHandle = NULL, *offscreenHandle = NULL;
#endif 
static void *allocateSurfaceMemory(uint32_t size, uint8_t *name, uint32_t width, uint32_t height);
static int32_t releaseSurfaceMemory(void *bmhandle);


/* ToDo name is misfit parameter to createSurface. Remove when removing staticCreateOSDSurface function */
int32_t DAL_CreateSurface(CDISurface *surface, uint32_t w, uint32_t h, uint8_t *name)
{
    int32_t rc = ERR_DAVINCI_OK;
    BlitterBufferEx plnBuff = {0};
    uint32_t num_of_ops = 0;
    BlitterOperation blitterOp = {0};
    BlitterFillAreaOperation  fillAreaOp = {{0}};

    daVinci2D_GetOSDFormat(&surface->pixelFormat);

    surface->bytes_per_pixel = daVinci2D_GetBytesPerPixel(surface->pixelFormat);
    
    surface->bmhandle = allocateSurfaceMemory((w * h * surface->bytes_per_pixel), name, w, h);
    if(surface->bmhandle == NULL)
    {
        DBG((CVR_ERR, MOD_DAL, "DAL_CreateSurface:FAILED Out of CMM Memory w = %d h = %d bytes_per_pixel =%d", w, h, surface->bytes_per_pixel));
        return ERR_DAVINCI_NOMEM;
    }


    surface->surfaceId = DYNAMIC_PLANE_TYPE_INDEX;

#ifdef ENABLE_DV3_OPENGL_MODE
        //Get the corrected width
        surface->pixWidth = daVinciPixmapMgr_GetWidth(surface->bmhandle); 
        surface->pixHeight = daVinciPixmapMgr_GetHeight(surface->bmhandle);
        surface->mem[0] = daVinciPixmapMgr_Lock(surface->bmhandle);
        surface->stride = daVinciPixmapMgr_GetStride(surface->bmhandle);
        DBG((CVR_FRQ, MOD_DAL, " DAL_CreateSurface Surface[%s] bmHandle[0x%x] w[%u] h[%u] nw[%u] nh[%u] mem[0x%x]", 
                    name,
                    surface->bmhandle, 
                    w,
                    h,
                    surface->pixWidth, 
                    surface->pixHeight, 
                    surface->mem[0]));
#else
        surface->pixWidth = w; 
        surface->pixHeight = h;
        surface->mem[0] = daVinciHEAP_lock(surface->bmhandle);
#endif /* #if 0 */     


    if (surface->mem[0] == NULL)
    {
#ifdef ENABLE_DV3_OPENGL_MODE
        rc = daVinciPixmapMgr_Destroy(surface->bmhandle);
#else
        rc = daVinciHEAP_releaseMoveableBlock(surface->bmhandle);
#endif
        return ERR_DAVINCI_FAILED;
    }
    else
    {
#ifndef ENABLE_DV3_OPENGL_MODE    
        OperationArea temp_opArea = {{{0}}};

        temp_opArea.dstArea.position.x = temp_opArea.dstArea.position.y = 0;
        temp_opArea.dstArea.dimension.width = w;
        temp_opArea.dstArea.dimension.height = h;

        plnBuff.type = BLITTER_BUFFER_TYPE_EX_BITMAP;
        plnBuff.buffer.surface.surfaceId = CDI_INVALID_SURFACE;
        plnBuff.buffer.bitmap.clut = 0;
        plnBuff.buffer.bitmap.clutPixelFormat = 0;
        plnBuff.buffer.bitmap.data = (uint8_t*)surface->mem[0];  /*TODO:check if (uint8_t*) can be removed */
        plnBuff.buffer.bitmap.dimension.width = surface->pixWidth;
        plnBuff.buffer.bitmap.dimension.height = surface->pixHeight;
        plnBuff.buffer.bitmap.numBytesPerLine = surface->stride;
        plnBuff.buffer.bitmap.pixelFormat = davinci2D_GetDALPixelFormat(surface->pixelFormat);

        num_of_ops = 1;
        blitterOp.parameters = &fillAreaOp ;
        rc = blitter_populateOperations(NULL, NULL, &plnBuff, &temp_opArea, 0, ALPHA_MAX, 0, BLITTER_OPERATION_FILL_AREA, &blitterOp);
        if(rc == ERR_DAVINCI_OK)
        {
            rc = blitter_executeOperationList(&blitterOp, num_of_ops);
            if(ERR_DAVINCI_OK != rc)
            {
                DBG((CVR_ERR, MOD_DAL, "DAL_CreateSurface Surface clear FAILED w[%d] h[%d] ", surface->pixWidth, surface->pixHeight));
            }
        }
        else
        {
            DBG((CVR_ERR, MOD_DAL,"DAL_CreateSurface: Clearing FAILED"));
        }
#else
        rc = ERR_DAVINCI_OK;	   
#endif
        
#ifdef ENABLE_DV3_OPENGL_MODE
        daVinciPixmapMgr_Unlock(surface->bmhandle);
#else
        daVinciHEAP_unlock(surface->bmhandle);
#endif /* #if 0 */ 

    }
    return rc;
}

int32_t DAL_DestroySurface(CDISurface *surface)
{
    int32_t rc = ERR_DAVINCI_FAILED;
    if (surface == NULL || surface->bmhandle == NULL)
    {
        DBG((CVR_ERR, MOD_DAL,  "DAL_DestroySurface FAILED: ERR_DAVINCI_BADPARAM"));
        rc = ERR_DAVINCI_BADPARAM;
    }
    else
    {
        rc = releaseSurfaceMemory(surface->bmhandle);
    }
    return rc;
}

void DAL_UpdatePlaneDirtyRect(DavinciRect dirtyRect, CDISurface *surface) 
{
    DavinciRect currentResolutionRect ={0};
    DAL_GetRectAsPerRenderingResolution(dirtyRect, surface, &currentResolutionRect);
    CDI_Update_DirtyRect(currentResolutionRect);
}

#ifndef DAVINCI_DYNAMIC_OSD_PLANES
int32_t DAL_createStaticOSDSurfaces(uint32_t width, uint32_t height)
{
    int32_t rc = ERR_DAVINCI_OK;
    uint32_t  pixelFormat = 0;
    int32_t bytesPerPixel = 0;

    daVinci2D_GetOSDFormat(&pixelFormat);
    bytesPerPixel = daVinci2D_GetBytesPerPixel(pixelFormat);
    
#ifdef ENABLE_DV3_OPENGL_MODE
    onscreenHandle = daVinciPixmapMgr_GetPixmap(PIXMAP_TYPE_ONSCREEN);
    offscreenHandle = daVinciPixmapMgr_GetPixmap(PIXMAP_TYPE_OFFSCREEN);
#else
    onscreenHandle = daVinciHEAP_allocateMoveableBlock(width * height * bytesPerPixel, DAVINCI_HEAP_USER_CANVAS_BITMAP);
    offscreenHandle = daVinciHEAP_allocateMoveableBlock(width * height * bytesPerPixel, DAVINCI_HEAP_USER_CANVAS_BITMAP);
#endif /* ENABLE_DV3_OPENGL_MODE */

    if (onscreenHandle == NULL ||offscreenHandle == NULL)
    {
         DBG((CVR_FTL, MOD_PLN, "DAL_createStaticOSDSurfaces FAILED: ERR_DAVINCI_NOMEM"));
        rc = ERR_DAVINCI_NOMEM;
    }

    return rc;
}
#endif
static void *allocateSurfaceMemory(uint32_t size, uint8_t *name, uint32_t width, uint32_t height)
{
    void *bmhandle = NULL;
#ifndef DAVINCI_DYNAMIC_OSD_PLANES
    if (strcmp(name, "VISIBLE_SCREEN") == 0)
    {
        bmhandle = onscreenHandle;
    }
    else if (strcmp(name, "OFF_SCREEN") == 0)
    {
        bmhandle = offscreenHandle;
    }
    else
 #endif 
    {
#ifdef ENABLE_DV3_OPENGL_MODE
        bmhandle = daVinciPixmapMgr_Allocate(width, height, 0);
#else
        bmhandle = daVinciHEAP_allocateMoveableBlock(size, DAVINCI_HEAP_USER_CANVAS_BITMAP);
#endif        
    }
    return bmhandle;

}

static int32_t releaseSurfaceMemory(void *bmhandle)
{
    int32_t rc = ERR_DAVINCI_FAILED;
#ifndef DAVINCI_DYNAMIC_OSD_PLANES
    if (bmhandle == onscreenHandle || bmhandle == offscreenHandle)
    {
        rc = ERR_DAVINCI_OK;
    }
    else
#endif
    {
#ifdef ENABLE_DV3_OPENGL_MODE
        rc = daVinciPixmapMgr_Destroy(bmhandle);
#else
        rc = daVinciHEAP_releaseMoveableBlock(bmhandle);
#endif
    }
    return rc;
}


int32_t planeVisibleSurfaceLock(DavinciCanvas *canvas)
{
    CDISurface *surface = NULL;
    cdi_refreshLock(0);

        surface = (CDISurface *)canvas->driverData->implementationData;

#ifdef ENABLE_DV3_OPENGL_MODE
        surface->mem[0] = daVinciPixmapMgr_Lock(surface->bmhandle);
#else
        acquireCMMBitmapBuffer(surface->bmhandle, &canvas->driverData->lockCount, (void **)&surface->mem[0]);
#endif /* #if 0 */

        if (surface->mem[0] == NULL)
        {
            cdi_refreshUnLock();
            DBG((CVR_ERR, MOD_PLN, "planeVisibleSurfaceLock FAILED:memory NULL"));
            return ERR_DAVINCI_FAILED;
        }
    return ERR_DAVINCI_OK;  
}
int32_t planeVisibleSurfaceUnLock(DavinciCanvas *canvas)
{
    CDISurface *surface = (CDISurface *)canvas->driverData->implementationData;
    if (canvas->driverData->dirtyRect.width != 0 && canvas->driverData->dirtyRect.height != 0)
    {
        DAL_UpdatePlaneDirtyRect(canvas->driverData->dirtyRect, surface);
        surface->dirty = TRUE;
        SetOsdDirtyBit();
    }
#ifdef ENABLE_DV3_OPENGL_MODE
    daVinciPixmapMgr_Unlock(surface->bmhandle);
#else
    releaseCMMBitmapBuffer(surface->bmhandle, &canvas->driverData->lockCount, (void **)&surface->mem[0]);
#endif /* #if 0 */        

    surface->mem[0] = NULL;

    cdi_refreshUnLock();

    return ERR_DAVINCI_OK;
}   

int32_t planeHiddenSurfaceLock(DavinciCanvas *canvas)
{
    CDISurface *surface = NULL;
    surface = (CDISurface *)canvas->driverData->implementationData;

#ifdef ENABLE_DV3_OPENGL_MODE
    surface->mem[0] = daVinciPixmapMgr_Lock(surface->bmhandle);

#else   
    acquireCMMBitmapBuffer(surface->bmhandle, &canvas->driverData->lockCount, (void **)&surface->mem[0]);
#endif
    return ERR_DAVINCI_OK;  
}

int32_t planeHiddenSurfaceUnLock(DavinciCanvas *canvas)
{
     CDISurface *surface = NULL;
#ifdef ENABLE_DV3_OPENGL_MODE
     surface = (CDISurface *)canvas->driverData->implementationData;

     surface->mem[0] = daVinciPixmapMgr_Unlock(surface->bmhandle);

#else   
    surface = (CDISurface *)canvas->driverData->implementationData;
    releaseCMMBitmapBuffer(surface->bmhandle, &canvas->driverData->lockCount, (void **)&surface->mem[0]);
#endif

    return ERR_DAVINCI_OK;  
}

int32_t initializeLoadingPlane(DavinciDynamicPlaneNode *plane, DavinciPlaneParams *planeParams)
{
    return ERR_DAVINCI_NOT_SUPPORTED;
}
void shutdownLoadingPlane(DavinciDynamicPlaneNode *plane)
{
    return;
}
int32_t backupBackbufferToLoadingPlane(DavinciDynamicPlaneNode *plane)
{
     return ERR_DAVINCI_NOT_SUPPORTED;
}


DavinciDynamicPlaneNode* DavinciPlane_getLoadingPlane()
{
    return ERR_DAVINCI_NOT_SUPPORTED;
}

int32_t DavinciPlane_MakePlaneFreezable(void *planeID, BOOLEAN enable)
{
    return ERR_DAVINCI_NOT_SUPPORTED;
}
int32_t DavinciPlane_UnFreezePlane(void *planeID)
{
    return ERR_DAVINCI_NOT_SUPPORTED;
}
int32_t DavinciPlane_FreezePlane(void *planeID)
{
    return ERR_DAVINCI_NOT_SUPPORTED;
}

void *DavinciPlane_getPlaneIDFromSurfacePlaneName(uint8_t *name)
{
    return ERR_DAVINCI_NOT_SUPPORTED;
}


