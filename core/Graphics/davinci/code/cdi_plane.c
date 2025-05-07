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
#include "genutil.h"
#include "plane.h"
#include "dal_plane.h"
extern void DAL_GetRectAsPerRenderingResolution(DavinciRect dirtyRect, CDISurface *surface, DavinciRect *renderingResolutionRect);
extern int32_t cdi_refreshUnLock( void);
extern int32_t cdi_refreshLock(uint16_t timeout);
extern BlitterBufferEx* init_getPointerToBackbuffEx(void);

#ifndef DAVINCI_DYNAMIC_OSD_PLANES
static void *onscreenHandle = NULL, *offscreenHandle = NULL;
#endif
static void *allocateSurfaceMemory(uint32_t size, uint8_t *name);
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
    surface->memsize = w * h * surface->bytes_per_pixel;
    surface->bmhandle = allocateSurfaceMemory(surface->memsize, name);
    if(surface->bmhandle == NULL)
    {
        DBG((CVR_ERR, MOD_PLN, "DAL_CreateSurface:FAILED Out of CMM Memory w = %d h = %d bytes_per_pixel =%d\n", w, h, surface->bytes_per_pixel));
        return ERR_DAVINCI_NOMEM;
    }

    surface->pixWidth = w; 
    surface->pixHeight = h;
    surface->surfaceId = DYNAMIC_PLANE_TYPE_INDEX;

    surface->mem[0] = daVinciHEAP_lock(surface->bmhandle);
    if (surface->mem[0] == NULL)
    {
        daVinciHEAP_releaseMoveableBlock(surface->bmhandle);
        return ERR_DAVINCI_FAILED;
    }
    else
    {
        OperationArea temp_opArea = {{{0}}};

        temp_opArea.dstArea.position.x = temp_opArea.dstArea.position.y = 0;
        temp_opArea.dstArea.dimension.width = w;
        temp_opArea.dstArea.dimension.height = h;

        plnBuff.type = BLITTER_BUFFER_TYPE_EX_BITMAP;
        plnBuff.buffer.surface.surfaceId = CDI_INVALID_SURFACE;
        plnBuff.buffer.bitmap.clut = 0;
        plnBuff.buffer.bitmap.clutPixelFormat = 0;
        plnBuff.buffer.bitmap.data = (uint8_t*)surface->mem[0];  /*TODO:check if (uint8_t*) can be removed */
        plnBuff.buffer.bitmap.dimension.width = w;
        plnBuff.buffer.bitmap.dimension.height = h;
        plnBuff.buffer.bitmap.numBytesPerLine = w * surface->bytes_per_pixel;
        plnBuff.buffer.bitmap.pixelFormat = davinci2D_GetDALPixelFormat(surface->pixelFormat);

        num_of_ops = 1;
        blitterOp.parameters = &fillAreaOp ;
        rc = blitter_populateOperations(NULL, NULL, &plnBuff, &temp_opArea, 0, ALPHA_MAX, 0, BLITTER_OPERATION_FILL_AREA, &blitterOp);
        if(rc == ERR_DAVINCI_OK)
        {
            rc = blitter_executeOperationList(&blitterOp, num_of_ops);
        }
        else
        {
            DBG((CVR_ERR, MOD_PLN, "DAL_CreateSurface: Clearing FAILED\n"));
        }
        daVinciHEAP_unlock(surface->bmhandle);
    }
    return rc;
}

int32_t DAL_DestroySurface(CDISurface *surface)
{
    int32_t rc = ERR_DAVINCI_FAILED;
    if (surface == NULL || surface->bmhandle == NULL)
    {
        DBG((CVR_ERR, MOD_PLN, "DAL_DestroySurface FAILED: ERR_DAVINCI_BADPARAM\n"));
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

int32_t DAL_MirrorPrimaryToBackupSurface(CDISurface *primarySurface, CDISurface *backupSurface)
{
    int32_t rc = ERR_DAVINCI_OK;
    BlitterBufferEx primaryBuff = {0}, backBuffer = {0};
    BlitterCopyAreaOperation copyAreaOperation = {{0}};
    uint32_t numOfOps = 0;
    BlitterOperation blitterOp = {0};
    if (primarySurface == NULL || backupSurface == NULL)
    {
        DBG((CVR_ERR, MOD_PLN, "Invalid Arguments"));
        return ERR_DAVINCI_BADPARAM;
    }
    primaryBuff.type = BLITTER_BUFFER_TYPE_EX_BITMAP;
    primaryBuff.buffer.surface.surfaceId = CDI_INVALID_SURFACE;
    primaryBuff.buffer.bitmap.clut = 0;
    primaryBuff.buffer.bitmap.clutPixelFormat = 0;
    primaryBuff.buffer.bitmap.data = daVinciHEAP_lock(primarySurface->bmhandle);  
    primaryBuff.buffer.bitmap.dimension.width = primarySurface->pixWidth;
    primaryBuff.buffer.bitmap.dimension.height = primarySurface->pixHeight;
    primaryBuff.buffer.bitmap.numBytesPerLine = primarySurface->pixWidth * primarySurface->bytes_per_pixel;
    primaryBuff.buffer.bitmap.pixelFormat = davinci2D_GetDALPixelFormat(primarySurface->pixelFormat);
    backBuffer = primaryBuff;
    backBuffer.buffer.bitmap.data = daVinciHEAP_lock(backupSurface->bmhandle);
    if (backBuffer.buffer.bitmap.data == NULL || primaryBuff.buffer.bitmap.data == NULL)
    {
        DBG((CVR_ERR, MOD_PLN, "CMM lock failed backbuffer data = %p, primaryBuff data =% p",backBuffer.buffer.bitmap.data, primaryBuff.buffer.bitmap.data));
        rc = ERR_DAVINCI_CMM_LOCK_FAILED;
    }
    else
    {
        OperationArea tempOpArea = {{{0}}};
        tempOpArea.src1Area.position.x = tempOpArea.src1Area.position.y = 0;
        tempOpArea.src1Area.dimension.width = primarySurface->pixWidth;
        tempOpArea.src1Area.dimension.height = primarySurface->pixHeight;
        tempOpArea.dstArea.position = tempOpArea.src1Area.position;
        blitterOp.parameters = &copyAreaOperation;
        numOfOps = 1;
        rc = blitter_populateOperations(&primaryBuff, NULL, &backBuffer, &tempOpArea, 0, ALPHA_MAX, 0, BLITTER_OPERATION_COPY_AREA, &blitterOp);
        if (rc == ERR_DAVINCI_OK)
        {
            rc = blitter_executeOperationList(&blitterOp, 1);
        }
        else
        {
            DBG((CVR_ERR, MOD_PLN, "Freeze Primary to backup failed rc =%d \n",rc));
        }
        daVinciHEAP_unlock(backupSurface->bmhandle); 
        daVinciHEAP_unlock(primarySurface->bmhandle);
    }
    return rc;
}
#ifndef DAVINCI_DYNAMIC_OSD_PLANES
int32_t DAL_createStaticOSDSurfaces(uint32_t width, uint32_t height)
{
    int32_t rc = ERR_DAVINCI_OK;
    uint32_t  pixelFormat = 0;
    int32_t bytesPerPixel = 0;

    daVinci2D_GetOSDFormat(&pixelFormat);
    bytesPerPixel = daVinci2D_GetBytesPerPixel(pixelFormat);
    onscreenHandle = daVinciHEAP_allocateMoveableBlock(width * height * bytesPerPixel, DAVINCI_HEAP_USER_CANVAS_BITMAP);
    offscreenHandle = daVinciHEAP_allocateMoveableBlock(width * height * bytesPerPixel, DAVINCI_HEAP_USER_CANVAS_BITMAP);
    if (onscreenHandle == NULL ||offscreenHandle == NULL)
    {
         DBG((CVR_FTL, MOD_PLN, "DAL_createStaticOSDSurfaces FAILED: ERR_DAVINCI_NOMEM\n"));
        rc = ERR_DAVINCI_NOMEM;
    }
    return rc;
}
#endif
static void *allocateSurfaceMemory(uint32_t size, uint8_t *name)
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
        bmhandle = daVinciHEAP_allocateMoveableBlock(size, DAVINCI_HEAP_USER_CANVAS_BITMAP);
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
        rc = daVinciHEAP_releaseMoveableBlock(bmhandle);
    }
    return rc;
}

int32_t planeVisibleSurfaceLock(DavinciCanvas *canvas)
{
    CDISurface *surface = NULL;
    cdi_refreshLock(0);

    surface = (CDISurface *)canvas->driverData->implementationData;

    acquireCMMBitmapBuffer(surface->bmhandle, &canvas->driverData->lockCount, (void **)&surface->mem[0]);
        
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

    releaseCMMBitmapBuffer(surface->bmhandle, &canvas->driverData->lockCount, (void **)&surface->mem[0]);
    return cdi_refreshUnLock();
}   

int32_t planeHiddenSurfaceLock(DavinciCanvas *canvas)
{
    CDISurface *surface = NULL;
	
    surface = (CDISurface *)canvas->driverData->implementationData;
    
    acquireCMMBitmapBuffer(surface->bmhandle, &canvas->driverData->lockCount, (void **)&surface->mem[0]);
    return ERR_DAVINCI_OK;  
}

int32_t planeHiddenSurfaceUnLock(DavinciCanvas *canvas)
{
    CDISurface *surface = NULL;

    surface = (CDISurface *)canvas->driverData->implementationData;
    releaseCMMBitmapBuffer(surface->bmhandle, &canvas->driverData->lockCount, (void **)&surface->mem[0]);
    return ERR_DAVINCI_OK;  
}

static BOOLEAN requiresInputOutputWindowResize(DavinciRect inputWindow, DavinciRect outputWindow)
{
    if (inputWindow.x != 0 || inputWindow.y != 0 ||
        inputWindow.width != outputWindow.width || inputWindow.height != outputWindow.height)
    {
        return TRUE;
    }
    return FALSE;
}
int32_t initializeLoadingPlane(DavinciDynamicPlaneNode *plane, DavinciPlaneParams *planeParams)
{
    int32_t rc = ERR_DAVINCI_OK;
    uint32_t  pixelFormat = 0;
    int32_t bytesPerPixel = 0;
    if ((int)planeParams->appID != DAVINCI_APP_ID_UNFREEZABLE) 
    {
        return rc;
    }
    if (DavinciPlane_getLoadingPlane() != NULL || requiresInputOutputWindowResize(planeParams->inputWindow, planeParams->outputWindow) == TRUE)  /* Limit the loading plane to one */
    {
        DBG((CVR_ERR, MOD_PLN, "Only one Loading Plane is allowed or input output window resize not supported"));
        rc = ERR_DAVINCI_ILLEGAL_STATE;
    }
    else
    {
        daVinci2D_GetOSDFormat(&pixelFormat);
        bytesPerPixel = daVinci2D_GetBytesPerPixel(pixelFormat);
        plane->backgroundData = daVinciHEAP_allocateMoveableBlock(planeParams->inputWindow.width * planeParams->inputWindow.height * bytesPerPixel, DAVINCI_HEAP_USER_CANVAS_BITMAP);
        if (plane->backgroundData == NULL)
        {
            DBG((CVR_ERR, MOD_PLN, "Loading plane: Backup memory allocation failed"));
            rc = ERR_DAVINCI_NOMEM;
        }
    }
    return rc;
}
void shutdownLoadingPlane(DavinciDynamicPlaneNode *plane)
{
    if ((int)plane->appID == DAVINCI_APP_ID_UNFREEZABLE && plane->backgroundData != NULL) 
    {
        daVinciHEAP_releaseMoveableBlock(plane->backgroundData);
        plane->backgroundData = NULL;
    } 
}

int32_t backupBackbufferToLoadingPlane(DavinciDynamicPlaneNode *plane)
{
    BlitterBufferEx *backBuffer = NULL, tempBuffer = {0};
    BlitterCopyAreaOperation copyAreaOperation = {{0}};
    uint32_t numOfOps = 0;
    BlitterOperation blitterOp = {0};
    OperationArea tempOpArea = {{{0}}};
    DavinciRect outputWindow = {0};
    uint32_t OSDFormat = 0;
    int32_t rc = ERR_DAVINCI_OK;
    if (plane == NULL || plane->backgroundData == NULL)
    {
         DBG((CVR_ERR, MOD_DAL, "Illegal Arguments"));
         return ERR_DAVINCI_NULLPTR;
    }
    backBuffer = init_getPointerToBackbuffEx();
    tempBuffer.type = BLITTER_BUFFER_TYPE_EX_BITMAP;
    tempBuffer.buffer.surface.surfaceId = CDI_INVALID_SURFACE;
    tempBuffer.buffer.bitmap.clut = 0;
    tempBuffer.buffer.bitmap.clutPixelFormat = 0;
    tempBuffer.buffer.bitmap.data = daVinciHEAP_lock(plane->backgroundData);  
    if (tempBuffer.buffer.bitmap.data == NULL)
    {
        DBG((CVR_ERR, MOD_DAL, "CMM lock failed Loading plane backup data = %p",tempBuffer.buffer.bitmap.data));
        return ERR_DAVINCI_CMM_LOCK_FAILED;
    }
    outputWindow = plane->driverProc->pfGetOutputWindow(plane);
    tempBuffer.buffer.bitmap.dimension.width = outputWindow.width;
    tempBuffer.buffer.bitmap.dimension.height = outputWindow.height;
    cdi_getosdformat(&OSDFormat);
    tempBuffer.buffer.bitmap.numBytesPerLine = outputWindow.width * daVinci2D_GetBytesPerPixel(OSDFormat);
    tempBuffer.buffer.bitmap.pixelFormat = cdi_getDALOSDPixelFormat();
    tempOpArea.src1Area.position.x = outputWindow.x;
    tempOpArea.src1Area.position.y = outputWindow.y;
    tempOpArea.src1Area.dimension.width = tempOpArea.dstArea.dimension.width = outputWindow.width;
    tempOpArea.src1Area.dimension.height = tempOpArea.dstArea.dimension.height = outputWindow.height;
    tempOpArea.dstArea.position.x = tempOpArea.dstArea.position.y = 0;
    blitterOp.parameters = &copyAreaOperation;
    numOfOps = 1;
    rc = blitter_populateOperations(backBuffer, NULL, &tempBuffer, &tempOpArea, 0, ALPHA_MAX, 0, BLITTER_OPERATION_COPY_AREA, &blitterOp);
    if (rc == ERR_DAVINCI_OK)
    {
        rc = blitter_executeOperationList(&blitterOp, 1);
    }
    else
    {
        DBG((CVR_ERR, MOD_PLN, "Loading Plane: Back buffer backup failed rc =%d",rc));
    }
    daVinciHEAP_unlock(plane->backgroundData); 
    return rc;
}


