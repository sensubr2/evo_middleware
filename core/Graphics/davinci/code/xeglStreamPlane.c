/* *****************************************************************************
*  Copyright (c) 2012  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
********************************************************************************
*
*  File Name       : xeglStreamPlane.c
*  Description     : xegl stream plane specific functions.
*  Author          : Ruchi Gupta
*  Module/Component: Graphics
*  Date            : 15-10-2012
********************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:     $$Author:     $$Date:    $
*
*******************************************************************************/
#include "davinci2d.h"
#include "davincidebug.h"
#include "cdi.h"
#include "davinciapi_type.h"
#include "plane.h"
#include "xeglplane.h"
#include "egladapter.h"


int32_t createXEGLStreamPlane(DavinciPlaneParams *planeParams, DavinciDynamicPlaneNode *plane)
{
    int32_t rc = ERR_DAVINCI_OK;
    EGLAD_STATUS status = EGLAD_STATUS_OK;
    XEGLFromCrossProcess request;

    if ((plane != NULL) && (planeParams != NULL))
    {
        plane->data.xeglStreamPlane.visible = FALSE; /* Plane is hidden until it is initialized */
        plane->type = PLANE_TYPE_XEGL_STREAM;

        request.id = planeParams->u.xeglStream.streamCrossProcessID;
        request.requestType = XEGL_CROSS_PROCESS_STREAM;

        /* Get the stream handle from the cross process identifier*/
        status = EGLAdapter_GetStreamHandleFromCrossProcessIdentifier(&request);
        if(EGLAD_STATUS_OK != status )
        {
            DBG((CVR_ERR, MOD_DAL,"EGLAdapter_GetStreamHandleFromCrossProcessIdentifier failed \n"));
            rc = ERR_DAVINCI_FAILED;
        }
        else
        {
            DBG((CVR_FRQ, MOD_PLN,"From cross process Id[%d] stream is [0x%p] ", planeParams->u.xeglStream.streamCrossProcessID,request.u.stream));
            plane->data.xeglStreamPlane.xeglStream = request.u.stream;

            plane->planeWindow.input.x = planeParams->inputWindow.x;
            plane->planeWindow.input.y = planeParams->inputWindow.y;
            plane->planeWindow.input.width = planeParams->inputWindow.width;
            plane->planeWindow.input.height = planeParams->inputWindow.height;

            plane->planeWindow.output.x = planeParams->outputWindow.x;
            plane->planeWindow.output.y = planeParams->outputWindow.y;
            plane->planeWindow.output.width = planeParams->outputWindow.width;
            plane->planeWindow.output.height = planeParams->outputWindow.height;

            plane->zOrder = planeParams->zOrder ;
            plane->globalAlpha = ALPHA_MAX;

            plane->blitOperation = BLITTER_OPERATION_RESIZE_AND_BLEND_AREA;

            /* Connect/Configure a bitmap as the consumer of an EGL stream */
            status = EGLAdapter_ConnectConsumerToStream(plane->data.xeglStreamPlane.xeglStream);
            if(EGLAD_STATUS_OK != status )
            {
                DBG((CVR_ERR, MOD_DAL,"EGLAdapter_ConnectConsumerToStream failed \n"));
                rc = ERR_DAVINCI_FAILED;
            }
        }
    }
    else
    {
        DBG((CVR_ERR, MOD_PLN," createXEGLStreamPlane Invalid parameters plane = %p", plane));
        rc = ERR_DAVINCI_BADPARAM;
    }

    return rc;
}

int32_t destroyXEGLStreamPlane(DavinciDynamicPlaneNode *plane)
{
    int32_t rc = ERR_DAVINCI_OK;

    if (plane != NULL)
    {
        if(plane->type == PLANE_TYPE_XEGL_STREAM)
        {
            plane->data.xeglStreamPlane.xeglStream = NULL;
        }
        else
        {
            DBG((CVR_ERR, MOD_PLN," destroyXEGLStreamPlane Invalid parameters type = %d plane = %p", plane->type, plane));
            rc = ERR_DAVINCI_BADPARAM;
        }
    }
    else
    {
        DBG((CVR_ERR, MOD_PLN," destroyXEGLStreamPlane Invalid parameters plane = %p", plane));
        rc = ERR_DAVINCI_BADPARAM;
    }

    return rc;
}

int32_t setXEGLStreamPlaneVisibility(DavinciDynamicPlaneNode *plane, BOOLEAN visibility)
{
    int32_t rc = ERR_DAVINCI_OK;

    if (plane != NULL)
    {
        if(plane->type == PLANE_TYPE_XEGL_STREAM)
        {
            if (visibility == plane->data.xeglStreamPlane.visible)
            {
                DBG((CVR_FRQ, MOD_PLN, "setXEGLStreamPlaneVisibility(%d) -  visibility status of %x XEGL Plane not changed",
                                                    visibility,plane->planeID));
                return rc;
            }
            plane->data.xeglStreamPlane.visible = visibility;
            /* Lock the refresh */
            cdi_refreshLock(0);
            /* Update the direct rect - the area which needs to be refreshed */
            CDI_Update_DirtyRect(plane->planeWindow.output);
            /* Set the dirty bit which will actually trigger the refresh */
            SetOsdDirtyBit();
            /* Unlock refresh */
            cdi_refreshUnLock();

        }
        else
        {
            DBG((CVR_ERR, MOD_PLN," setXEGLStreamPlaneVisibility Invalid parameters type = %d plane = %p", plane->type, plane));
            rc = ERR_DAVINCI_BADPARAM;
        }
    }
    else
    {
        DBG((CVR_ERR, MOD_PLN," setXEGLStreamPlaneVisibility Invalid parameters plane = %p", plane));
        rc = ERR_DAVINCI_BADPARAM;
    }

    return rc;
}

BOOLEAN isXEGLStreamPlaneVisible(DavinciDynamicPlaneNode *plane)
{
    BOOLEAN retValue = FALSE;

    if (plane != NULL)
    {
        if ( plane->data.xeglStreamPlane.visible == TRUE)
        {
            retValue = TRUE;
        }
    }

    return retValue;
}

BOOLEAN canRenderXEGLPlane(DavinciDynamicPlaneNode *plane)
{
    BOOLEAN retValue = FALSE;
    if (plane != NULL)
    {
        if (plane->data.xeglStreamPlane.visible == TRUE)
        {
            retValue = TRUE;
        }
    }
    return retValue;
}

int32_t releaseBitmapBufferToStream(DavinciDynamicPlaneNode *plane)
{
    int32_t status = ERR_DAVINCI_OK;

    if(NULL == plane)
    {
        DBG((CVR_ERR, MOD_PLN, "releaseBitmapBufferToStream: Invlid params"));
        return ERR_DAVINCI_BADPARAM;
    }

    /* Release the image frame latched into a bitmap back to the stream */
    status =  EGLAdapter_ReleaseBitmapToStream( plane->data.xeglStreamPlane.xeglStream);
    if(EGLAD_STATUS_OK != status)
    {
        DBG((CVR_ERR, MOD_PLN, "releaseBitmapBufferToStream: EGLAdapter_ReleaseBitmapToStream failed for XEGL Stream plane[%p]",plane));
        status = ERR_DAVINCI_FAILED;
    }

    DBG((CVR_FRQ, MOD_PLN, "<<releaseBitmapBufferToStream: status:%d ",status));
    return status;
}

int32_t setXEGLPlaneParams(DavinciPlaneParams *planeParams, DavinciDynamicPlaneNode *plane , DAVINCI_PLANEPARAMS_PROP_ID *planeParamId)
{
    DBG((CVR_ERR, MOD_PLN," setXEGLPlaneParams not supported\n"));
    return ERR_DAVINCI_NOT_SUPPORTED;
}
