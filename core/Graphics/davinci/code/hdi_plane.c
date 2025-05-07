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
*  File Name       : hdi_plane.c
*  Description     : It contains the entire functions specific to HDI platform.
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
#include "type.h"
#include "ucos.h"
#include "apitype.h"
#include "hditype.h"
#include "hdiosd.h"
#include "davinci2d.h"
#include "davincidebug.h"
#include "cdi.h"
#include "plane.h"
#include "dal_plane.h"
#include "hdi.h"
#include "hdi_plane.h"

static AvailableSurfaceID availableSurfaceIDList[NO_OF_PLANES_SUPPORTED] = {{0}};

static uint8_t getSurfaceID(void)  
{  
    int32_t loopCount = 0;  
    for (loopCount = 0;loopCount < NO_OF_PLANES_SUPPORTED;loopCount++)  
    {  
        if (availableSurfaceIDList[loopCount].isAvailable == FALSE)  
        {  
            availableSurfaceIDList[loopCount].isAvailable = TRUE;
            DBG((CVR_FRQ, MOD_DV3,"getSurfaceID Free Surface ID[%d]\n",(loopCount + SURFACE_ID_START_INDEX)));  
            return (loopCount + SURFACE_ID_START_INDEX);  
        }  
    }  
    DBG((CVR_ERR, MOD_DAL, "getSurfaceID no free surface\n"));
    return INVALID_SURFACE_ID;  
}  

static void releaseSurfaceID(uint8_t surfaceID)  
{  
    if (surfaceID >= SURFACE_ID_START_INDEX && (surfaceID < (SURFACE_ID_START_INDEX + NO_OF_PLANES_SUPPORTED)))
    {
        surfaceID -= SURFACE_ID_START_INDEX;
        DBG((CVR_FRQ, MOD_DV3, "releaseSurfaceID ID[%d]\n", (surfaceID + SURFACE_ID_START_INDEX)));  
        availableSurfaceIDList[surfaceID].isAvailable = FALSE;  
    }
    else  
    {  
        DBG((CVR_ERR, MOD_DAL, "releaseSurfaceID Invalid Surface ID\n"));
    }     
} 
 
int32_t DAL_CreateSurface(CDISurface *surface, uint32_t surfaceWidth, uint32_t surfaceHeight, uint8_t *name)
{
    HDI_STATUS status = NOT_OK;
    uint32_t black = 0x0000;
    OSD_FORMATS osdformat = 0;
    uint32_t davinciPixelFormat = 0;
    uint8_t hdiSurfaceID = INVALID_SURFACE_ID;
    HDI_SURFACE_FLAGS surfaceType = (HDI_SURFACE_FLAGS)0;
    HDI_RECT rect = {0, 0, 0, 0, 0};
    
    DBG((CVR_FRQ, MOD_DAL, __FUNCTION__));
    
    hdiSurfaceID = getSurfaceID();
    if (hdiSurfaceID != INVALID_SURFACE_ID)
    {
        surfaceType = HDI_SECONDARY;
        status = cdi_getosdformat(&davinciPixelFormat);
        osdformat = (OSD_FORMATS)getDALPixelFormat(davinciPixelFormat);
        status |= HDIOSDGetVRAM(hdiSurfaceID, osdformat, surfaceWidth, surfaceHeight, surfaceType);
        if (status != OK)
        {
            releaseSurfaceID(hdiSurfaceID);
            DBG((CVR_ERR, MOD_DAL, "DAL_CreateSurface - Surface creation FAILED status =%d\n", status));
            return HDI_getHdi2Dv(status);
        }
        surface->pixWidth = surfaceWidth;
        surface->pixHeight = surfaceHeight;
        surface->surfaceId = hdiSurfaceID;
        rect.width = surfaceWidth;
        rect.height = surfaceHeight;
        rect.surface_no = hdiSurfaceID;
        status = HDIOSDBlt(&rect, NULL, &black); /* Present application a clean onscreen */
    }

    DBG((CVR_API, MOD_DV3, "DAL_CreateSurface status %d\n", status));
    return HDI_getHdi2Dv(status);
}

int32_t DAL_DestroySurface(CDISurface *surface)
{
    HDI_STATUS status = NOT_OK;
    DBG((CVR_FRQ, MOD_DAL, __FUNCTION__));
    if (surface != NULL)
    {
        status = HDIOSDFreeVRAM(surface->surfaceId);
        releaseSurfaceID(surface->surfaceId);
        DBG((CVR_ERR, MOD_DAL, "DAL_DestroySurface staus = %d surface->surfaceId = %d \n", status, surface->surfaceId));	
    }
    DBG((CVR_FRQ, MOD_DAL, __FUNCTION__));
    return status;
}

void DAL_UpdatePlaneDirtyRect(DavinciRect dirtyRect, CDISurface *surface)
{
    DavinciRect currentResolutionRect ={0};
    getCurrentResolutionRect(dirtyRect, surface, &currentResolutionRect);
    CDI_Update_DirtyRect(currentResolutionRect);
}

int32_t planeVisibleSurfaceLock(DavinciCanvas *canvas)
{
    return cdi_refreshLock(0);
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
    return cdi_refreshUnLock();
}

int32_t planeHiddenSurfaceLock(DavinciCanvas *canvas)
{
    return ERR_DAVINCI_OK;
}

int32_t planeHiddenSurfaceUnLock(DavinciCanvas *canvas)
{
    return ERR_DAVINCI_OK;
}

int32_t DAL_MirrorPrimaryToBackupSurface(CDISurface *primarySurface, CDISurface *backupSurface)
{
    return ERR_DAVINCI_NOT_SUPPORTED;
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
