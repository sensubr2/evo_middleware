/* ******************************************************************************************
*  Copyright (c) 2012  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
**********************************************************************************************
*
*  File Name       : surfaceplane.c
*  Description     :Surface plane specific functions.       
*  Author          : Shailesh Alva
*  Module/Component: Graphics
*  Date            : 15-10-2012
*********************************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:     $$Author:     $$Date:    $
*
********************************************************************************************** */
#include <stdio.h>
#include <string.h>
#include "davinci2d.h"
#include "davincidebug.h"
#include "cdi.h"
#include "dal_init.h"
#include "davinciapi_type.h"
#include "osd.h"
#include "davinciheap.h"
#include "plane.h"
#include "dal_plane.h"
#include "davinciplane.h"
#include "surfaceplane.h"

static void changeVisibilityDriverFunctions(DavinciDynamicPlaneNode *plane, BOOLEAN visibility);
static void planeDriverDeinit(DavinciDriver *driver);


/* Critical section */
int32_t makeSurfacePlaneFreezable(DavinciDynamicPlaneNode *plane, BOOLEAN enable)
{
     int32_t rc = ERR_DAVINCI_OK;
     
    if (plane == NULL || plane->type != PLANE_TYPE_SURFACE)
    {
        DBG((CVR_ERR, MOD_PLN, " Invalid arguments plane = %p type = %d", plane, plane->type));
        return ERR_DAVINCI_BADPARAM;
    }
    if (plane->data.surfacePlane.backupData == NULL && enable == TRUE)  /* Create the backbuffer */
    {
        plane->data.surfacePlane.backupData = daVinciHEAP_allocate(sizeof(DavinciSurfacePlaneBackupData), DAVINCI_HEAP_USER_PLANE);
        if (plane->data.surfacePlane.backupData != NULL)
        {
            rc = DAL_CreateSurface(&plane->data.surfacePlane.backupData->surface, plane->data.surfacePlane.surface.output.w, plane->data.surfacePlane.surface.output.h, (uint8_t *)"");
            if (rc != ERR_DAVINCI_OK)
            {
                DBG((CVR_FTL, MOD_PLN, "Surface plane backbuffer Allocation failed."));
                daVinciHEAP_free(plane->data.surfacePlane.backupData);
                plane->data.surfacePlane.backupData = NULL;
            }
        }
        else 
        {
             DBG((CVR_FTL, MOD_PLN, "backupData Allocation failed [size = %d]", sizeof(DavinciSurfacePlaneBackupData)));
             rc = ERR_DAVINCI_NOMEM_CMM;
        }
    }
    else if (plane->data.surfacePlane.backupData != NULL && enable == FALSE)
    {
        DAL_DestroySurface(&plane->data.surfacePlane.backupData->surface);
        daVinciHEAP_free(plane->data.surfacePlane.backupData);
        plane->data.surfacePlane.backupData = NULL;
        plane->isFrozen = FALSE;
    }
    else
    {
        DBG((CVR_FRQ, MOD_PLN, "Nothing to do: plane already in the requested state"));
    }
    return rc;
}

int32_t freezeSurfacePlane(DavinciDynamicPlaneNode *plane)
{
    int32_t rc = ERR_DAVINCI_OK;

    if (plane == NULL || plane->type != PLANE_TYPE_SURFACE)
    {
        DBG((CVR_ERR, MOD_PLN, " Invalid arguments plane = %p type = %d", plane, plane->type));
        rc = ERR_DAVINCI_BADPARAM;
    }
    else if (plane->isFrozen == FALSE && plane->data.surfacePlane.backupData != NULL)
    {
        rc =  DAL_MirrorPrimaryToBackupSurface(&plane->data.surfacePlane.surface, &plane->data.surfacePlane.backupData->surface);
        if (rc == ERR_DAVINCI_OK)
        {
            plane->data.surfacePlane.backupData->surface.output = plane->data.surfacePlane.surface.output;
            plane->data.surfacePlane.backupData->surface.input = plane->data.surfacePlane.surface.input;
           
            plane->data.surfacePlane.backupData->surface.visible = plane->data.surfacePlane.surface.visible;
            if (plane->data.surfacePlane.surface.visible == TRUE)
            {
                changeVisibilityDriverFunctions(plane, FALSE); /* No need of refresh lock for draw operations */
            }
        }
    }
    return rc;
}
int32_t unFreezeSurfacePlane(DavinciDynamicPlaneNode *plane)
{
    int32_t rc = ERR_DAVINCI_OK;
    DavinciRect dirtyRect = {0};

    if (plane == NULL || plane->type != PLANE_TYPE_SURFACE)
    {
        DBG((CVR_ERR, MOD_PLN, " Invalid arguments plane = %p type = %d", plane, plane->type));
        rc = ERR_DAVINCI_BADPARAM;
    }
    else if (plane->isFrozen == TRUE)
    {     
        if (plane->data.surfacePlane.backupData->surface.output.x != plane->data.surfacePlane.surface.output.x ||
            plane->data.surfacePlane.backupData->surface.output.y != plane->data.surfacePlane.surface.output.y)
        {        
            dirtyRect.width = (SHORT)plane->data.surfacePlane.backupData->surface.input.w; 
            dirtyRect.height = (SHORT)plane->data.surfacePlane.backupData->surface.input.h;
            DAL_UpdatePlaneDirtyRect(dirtyRect, &plane->data.surfacePlane.backupData->surface); /* Update dirty rect with old position */
            plane->data.surfacePlane.backupData->surface.dirty = TRUE;
            SetOsdDirtyBit();
        }
        if (plane->data.surfacePlane.surface.visible == TRUE)
        {
            changeVisibilityDriverFunctions(plane, TRUE);    
        }
        /* Update the dirty rect  unconditionally so that any property change is reflected immediately */
        dirtyRect.width = (SHORT)plane->data.surfacePlane.surface.input.w; 
        dirtyRect.height = (SHORT)plane->data.surfacePlane.surface.input.h;
        DAL_UpdatePlaneDirtyRect(dirtyRect, &plane->data.surfacePlane.surface); 
        plane->data.surfacePlane.surface.dirty = TRUE;
        SetOsdDirtyBit(); 
    }
    else
    {
        DBG((CVR_FRQ, MOD_PLN, "Nothing to do: plane already in the requested state"));
    }
    return rc;
}


/* Caller should take lock */
CDISurface *DavinciPlane_getRenderSurfaceFromPlane(DavinciDynamicPlaneNode *plane)
{
    CDISurface *surface = NULL;

    if (plane != NULL && plane->type == PLANE_TYPE_SURFACE)
    {
        surface = plane->isFrozen ? &(plane->data.surfacePlane.backupData->surface) : &(plane->data.surfacePlane.surface);
    }
    return surface;
}

/* Considers freeze functionality */
BOOLEAN canRenderSurfacePlane(DavinciDynamicPlaneNode *plane)
{
    BOOLEAN retValue = FALSE;
    if (plane != NULL)
    {
        if ( plane->isFrozen == FALSE && plane->data.surfacePlane.surface.visible == TRUE)
        {
            retValue = TRUE;
        }
        else if (plane->isFrozen == TRUE && plane->data.surfacePlane.backupData->surface.visible == TRUE)
        {
            retValue = TRUE;
        }
    }
    return retValue;
}

int32_t destroySurfacePlane(DavinciDynamicPlaneNode *plane)
{
    int32_t rc = ERR_DAVINCI_OK;
    if (plane->type == PLANE_TYPE_SURFACE && plane != NULL)
    {
        DBG((CVR_FRQ, MOD_PLN, "destroySurfacePlane: Surface: Id = %d ",plane->data.surfacePlane.surface.surfaceId));

        rc = DAL_DestroySurface(&plane->data.surfacePlane.surface);        /* free surface (or buffer in CDI) */
        planeDriverDeinit(&plane->data.surfacePlane.driver);
        if (plane->data.surfacePlane.backupData != NULL)    
        {
            rc = DAL_DestroySurface(&plane->data.surfacePlane.backupData->surface);   
            daVinciHEAP_free(plane->data.surfacePlane.backupData);
        }
    }
    else
    {
        DBG((CVR_ERR, MOD_PLN," destroySurfacePlane Invalid parameters type = %d plane = %p", plane->type, plane));
        rc = ERR_DAVINCI_BADPARAM;
    }
    return rc;
}

int32_t setSurfacePlaneVisibility(DavinciDynamicPlaneNode *plane, BOOLEAN visibility)
{
    int32_t rc = ERR_DAVINCI_OK;
    DavinciRect dirtyRect = {0};
    
    if (visibility == plane->data.surfacePlane.surface.visible)
    {
        DBG((CVR_FRQ, MOD_PLN, "setSurfacePlaneVisibility(%d) -  visibility status of surface plane not changed\n",plane->planeID));
        return rc;  /* visibility status not changed */
    }
    if ((int)plane->appID == DAVINCI_APP_ID_UNFREEZABLE && visibility == TRUE)
    {
        backupBackbufferToLoadingPlane(plane);
    }
    changeVisibilityDriverFunctions(plane, visibility);
    plane->data.surfacePlane.surface.visible = visibility;
    if (plane->isFrozen == FALSE)
    {
    dirtyRect.width = (SHORT)plane->data.surfacePlane.surface.input.w;
    dirtyRect.height = (SHORT)plane->data.surfacePlane.surface.input.h;
    DAL_UpdatePlaneDirtyRect(dirtyRect, &(plane->data.surfacePlane.surface));
    plane->data.surfacePlane.surface.dirty = TRUE;
    SetOsdDirtyBit();
    }
    return rc; 
}

static void planeDriverDeinit(DavinciDriver *driver)
{
    if(driver != NULL && driver->ansiName != NULL)
    {
        daVinciHEAP_free((uint8_t*)driver->ansiName);
    }
}

static void changeVisibilityDriverFunctions(DavinciDynamicPlaneNode *plane, BOOLEAN visibility)
{
    if (visibility == TRUE)
    {
        plane->data.surfacePlane.driver.pfLock = planeVisibleSurfaceLock;
        plane->data.surfacePlane.driver.pfUnLock = planeVisibleSurfaceUnLock;
    }
    else
    {
        plane->data.surfacePlane.driver.pfLock = planeHiddenSurfaceLock;
        plane->data.surfacePlane.driver.pfUnLock = planeHiddenSurfaceUnLock;
    }
}
DavinciRect getSurfacePlaneOutputWindow(DavinciDynamicPlaneNode *plane)
{
    DavinciRect window = {0};
    window.x = plane->data.surfacePlane.surface.output.x;
    window.y = plane->data.surfacePlane.surface.output.y;
    window.width = plane->data.surfacePlane.surface.output.w;
    window.height = plane->data.surfacePlane.surface.output.h;
    return window;
}

int32_t setSurfacePlaneParams(DavinciPlaneParams *planeParams, DavinciDynamicPlaneNode *plane , DAVINCI_PLANEPARAMS_PROP_ID *planeParamId)
{
    int32_t rc = ERR_DAVINCI_OK;
    DavinciRect dirtyRect = {0};    
     
    switch (*planeParamId) 
    {
        case DAVINCI_PLANE_OUTPUT_WINDOW:
        {
            if(plane->data.surfacePlane.surface.visible == TRUE)
            {
                DBG((CVR_FRQ, MOD_PLN, "DAVINCI_PLANE_OUTPUT_WINDOW update for visible plane"));
                dirtyRect.width = (SHORT)plane->data.surfacePlane.surface.input.w;
                dirtyRect.height = (SHORT)plane->data.surfacePlane.surface.input.h;
                /* Update dirty rect to clear old output-window rect */
                DAL_UpdatePlaneDirtyRect(dirtyRect, &(plane->data.surfacePlane.surface));
                /* set the new output window */
                plane->data.surfacePlane.surface.output.x = planeParams->outputWindow.x;
                plane->data.surfacePlane.surface.output.y = planeParams->outputWindow.y;
                plane->data.surfacePlane.surface.output.w = planeParams->outputWindow.width;
                plane->data.surfacePlane.surface.output.h = planeParams->outputWindow.height;
                /* Update dirty rect as per new output-window rect */
                DAL_UpdatePlaneDirtyRect(dirtyRect, &(plane->data.surfacePlane.surface));
                plane->data.surfacePlane.surface.dirty = TRUE;
                SetOsdDirtyBit();
            }
            else
            {
                DBG((CVR_FRQ, MOD_PLN, "DAVINCI_PLANE_OUTPUT_WINDOW update for hidden plane"));
                /* Plane is not visible, dirty rect update not required */
                plane->data.surfacePlane.surface.output.x = planeParams->outputWindow.x;
                plane->data.surfacePlane.surface.output.y = planeParams->outputWindow.y;
                plane->data.surfacePlane.surface.output.w = planeParams->outputWindow.width;
                plane->data.surfacePlane.surface.output.h = planeParams->outputWindow.height;
            }
            break;
        }
        default:
        {
            DBG((CVR_FRQ, MOD_PLN,"setSurfacePlaneParams bad planeParamId"));
            rc = ERR_DAVINCI_BADPARAM;
            break;
        }
    }
    return rc;    
}
