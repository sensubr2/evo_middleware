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
*  File Name       : colorplane.c
*  Description     : Colorplane specific functions.
* 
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
#include "colorplane.h"

extern void CDI_Update_DirtyRect(DavinciRect rect);

int32_t makeColorPlaneFreezable(DavinciDynamicPlaneNode *plane, BOOLEAN enable)
{
    int32_t rc = ERR_DAVINCI_OK;
     
    if (plane == NULL || plane->type != PLANE_TYPE_COLOR)
    {
        DBG((CVR_ERR, MOD_PLN, " Invalid arguments plane = %p type = %d", plane, plane->type));
        return ERR_DAVINCI_BADPARAM;
    }
    if (plane->data.colorPlane.backupData == NULL && enable == TRUE)  /* Create the colorplane backup data */
    {
        plane->data.colorPlane.backupData = daVinciHEAP_allocate(sizeof(DavinciColorPlaneBackupData), DAVINCI_HEAP_USER_PLANE);
        if (plane->data.colorPlane.backupData == NULL)
        {
            DBG((CVR_FTL, MOD_PLN, "backupData Allocation failed [size = %d]", sizeof(DavinciColorPlaneBackupData)));
            rc = ERR_DAVINCI_NOMEM;
        }
    }
    else if (plane->data.colorPlane.backupData != NULL && enable == FALSE)
    {
        daVinciHEAP_free(plane->data.colorPlane.backupData);
        plane->data.colorPlane.backupData = NULL;
        plane->isFrozen = FALSE;
    }
    else
    {
        DBG((CVR_FRQ, MOD_PLN, "Nothing to do: plane already in the requested state"));
    }  
    return rc;
}

int32_t freezeColorPlane(DavinciDynamicPlaneNode *plane)
{
    int32_t rc = ERR_DAVINCI_OK;

    if (plane == NULL || plane->type != PLANE_TYPE_COLOR)
    {
        DBG((CVR_ERR, MOD_PLN, " Invalid arguments plane = %p type = %d", plane, plane->type));
        rc = ERR_DAVINCI_BADPARAM;
    }
    if (plane->isFrozen == FALSE && plane->data.colorPlane.backupData != NULL)
    {
        plane->data.colorPlane.backupData->color = plane->data.colorPlane.color;
        plane->data.colorPlane.backupData->outputWindow = plane->data.colorPlane.outputWindow;
        plane->data.colorPlane.backupData->visible = plane->data.colorPlane.visible;
    }
    return rc;
}

int32_t unFreezeColorPlane(DavinciDynamicPlaneNode *plane)
{
   int32_t rc = ERR_DAVINCI_OK;

    if (plane == NULL || plane->type != PLANE_TYPE_COLOR)
    {
        DBG((CVR_ERR, MOD_PLN, " Invalid arguments plane = %p type = %d", plane, plane->type));
        rc = ERR_DAVINCI_BADPARAM;
    }
    if (plane->isFrozen == TRUE)
    { 
        if (plane->data.colorPlane.backupData->outputWindow.x != plane->data.colorPlane.outputWindow.x ||
            plane->data.colorPlane.backupData->outputWindow.y != plane->data.colorPlane.outputWindow.y)
        {
            CDI_Update_DirtyRect(plane->data.colorPlane.backupData->outputWindow); /* Update dirtyrect with old position */
            SetOsdDirtyBit();
        }
        CDI_Update_DirtyRect(plane->data.colorPlane.outputWindow); 
        SetOsdDirtyBit();         
      
    }
    else
    {
        DBG((CVR_FRQ, MOD_PLN, "Nothing to do: plane already in the requested state"));
    }
    return rc;
}

/* Considers freeze functionality */
BOOLEAN canRenderColorPlane(DavinciDynamicPlaneNode *plane)
{
    BOOLEAN retValue = FALSE;
    if (plane != NULL)
    {
        if (plane->isFrozen == FALSE && plane->data.colorPlane.visible == TRUE)
        {
            retValue = TRUE;
        }
        else if (plane->isFrozen == TRUE && plane->data.colorPlane.backupData->visible == TRUE)
        {
            retValue = TRUE;
        }
    }
    return retValue;
}

int32_t setColorPlaneVisibility(DavinciDynamicPlaneNode *plane, BOOLEAN visibility)
{
    int32_t rc = ERR_DAVINCI_OK;
    
    if (visibility == plane->data.colorPlane.visible)
    {
        DBG((CVR_FRQ, MOD_PLN, "setColorPlaneVisibility(%d) -  visibility status of color plane not changed\n",plane->planeID));
        return rc;  /* visibility status not changed */
    }
    if ((int)plane->appID == DAVINCI_APP_ID_UNFREEZABLE && visibility == TRUE)
    {
        backupBackbufferToLoadingPlane(plane);
    }
    plane->data.colorPlane.visible = visibility;
    if (plane->isFrozen == FALSE)
    {
    CDI_Update_DirtyRect(plane->data.colorPlane.outputWindow);
    SetOsdDirtyBit();
    }
    return rc;
}

int32_t destroyColorPlane(DavinciDynamicPlaneNode *plane)
{
    int32_t rc = ERR_DAVINCI_OK;
    if (plane->type == PLANE_TYPE_COLOR && plane != NULL)
    {
       if (plane->data.colorPlane.backupData != NULL)
        {
            daVinciHEAP_free(plane->data.colorPlane.backupData);
        } 
    }
    else
    {
        DBG((CVR_ERR, MOD_PLN," destroyColorPlane Invalid parameters type = %d plane = %p", plane->type, plane));
        rc = ERR_DAVINCI_BADPARAM;
    }
    return rc;
}

DavinciRect getColorPlaneOutputWindow(DavinciDynamicPlaneNode *plane)
{
    return plane->data.colorPlane.outputWindow;
}
int32_t setColorPlaneParams(DavinciPlaneParams *planeParams, DavinciDynamicPlaneNode *plane , DAVINCI_PLANEPARAMS_PROP_ID *planeParamId)
{
    DBG((CVR_ERR, MOD_PLN," setColorPlaneParams not supported\n"));
    return ERR_DAVINCI_NOT_SUPPORTED;
}
