/* *****************************************************************************
*  Copyright (c) 2013  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd (Now part of CISCO), without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
********************************************************************************
*
*  File Name       : gfx_ipc_client_plane.c
*  Description     : Feature specific funtion prototypes.
*  Assumption     :
*  Author           :
*  Module/Component: Graphics
*  Date            : 25-09-2013
*
*******************************************************************************/

#include <inttypes.h>
#include <stddef.h>
#include <fcntl.h>
#include <xegl.h>
#include "cmmapper.h"
#include "system_common.h"
#include "ipcutil_msg.h"
#include "ipcutil.h"
#include "gfx_ipc_msg_id.h"

#include "gfx_ipc_client_config.h"
#include "gfx_ipc_client_debug.h"
#include "gfx_clientapi.h"
#include "gfx_clientapi_plane_xegl_stream.h"
#include "gfx_clientapi_plane.h"
#include "gfx_ipc_types.h" /* to pack the parameters to the message */
#include "gfx_ipc_common_config.h"
#include "gfx_ipc_client_mgmt.h"
#include "gfx_ipc_client_plane_xegl_stream.h" /* for function pointers */
#include "gfx_ipc_client.h"


static int32_t gfxSetPlaneVisibility(int32_t clientID, void *planeHandle, VISIBILITY visibility);


/**
 * A plane of type specified in inputPlaneParams is created.
 *
 * @param   clientID               - Client ID
 * @param   inputPlaneParams        - Structure is populated by application to specify the properties of the surface and
 *                                   also the display properties
 * @param   planeHandle            - Handle to the plane which is created
 * @param   outputPlaneDescription - Structure containing the info about the producer surface.
 *
 * @return  status      - CLIENT_ERROR_OK(in case of success)
 *
*/
int32_t GFX_createPlane(int32_t clientID, GFXPlaneParams *inputPlaneParams, void **planeHandle, GFXPlaneDescription *outputPlaneDescription)
{
    int32_t status = CLIENT_ERROR_OK;
    GFX_IPC_FN_TYPE_CREATE_PLANE input = {0};
    GFX_IPC_FN_TYPE_CREATE_PLANE_RETURN output = {0};
    ClientPlane *plane = NULL;
    GFXClient *pClientNode = NULL;
    GFX_IPC_FN_TYPE_DESTROY_PLANE input_destroy = {0};
    GFX_IPC_FN_TYPE_DESTROY_PLANE_RETURN output_destroy = {0};

    CLIENT_DBG((">>GFX_createPlane"));

    if (inputPlaneParams == NULL ||
        outputPlaneDescription == NULL ||
        inputPlaneParams->type < 0 ||
        inputPlaneParams->type >= GFX_PLANE_TYPE_CLIENT_MAX ||
        planeHandle == NULL)
    {
        status = CLIENT_ERROR_BAD_PARAM;
        goto exit;
    }

    CLIENT_DBG((">>GFX_createPlane::Client ID[%d] Type[%d] AREA[%d %d %d %d] ZORDER[%d] EGLDisplay[%p] EGLConfig[%p]",
              clientID, inputPlaneParams->type, inputPlaneParams->u.xeglStreamParams.area.x, inputPlaneParams->u.xeglStreamParams.area.y,
              inputPlaneParams->u.xeglStreamParams.area.width, inputPlaneParams->u.xeglStreamParams.area.height,
              inputPlaneParams->u.xeglStreamParams.zOrder, inputPlaneParams->u.xeglStreamParams.eglDisplay,
              inputPlaneParams->u.xeglStreamParams.eglConfig));

    status = GFXClient_authenticateClient(clientID);
    if (status != CLIENT_ERROR_OK)
        goto exit;

    pClientNode = getGFXClientNode(clientID);
    if (pClientNode == NULL)
    {
        CLIENT_DBG(("GFX_createPlane::Graphics Client does not exist\n"));
        goto exit;
    }

    plane = pClientNode->pf_allocate(sizeof(*plane));
    if (plane == NULL)
    {
        CLIENT_DBG(("GFX_createPlane::Memory allocation failed for size[%d] \n",sizeof(*plane)));
        status = CLIENT_ERROR_OUT_OF_MEMORY;
        goto exit;
    }

    memset(plane, 0, sizeof(*plane));

    input.clientID  = clientID;
    input.planeType = inputPlaneParams->type;

    CLIENT_DBG(( "GFXIPCServer_createPlane type[%d]",input.planeType));

    switch (input.planeType)
    {
        case GFX_IPC_PLANE_TYPE_XEGL_STREAM_SURFACE:
        {
            status = planeCreate_XEGLStream(inputPlaneParams, outputPlaneDescription, &input, plane);
            if (status != CLIENT_ERROR_OK)
                goto exit;

            status = sendSyncMsgToServer(clientID, GFX_IPC_MSG_ID_CREATE_PLANE, (uint8_t *)&input, sizeof(GFX_IPC_FN_TYPE_CREATE_PLANE), (uint8_t *)&output, sizeof(GFX_IPC_FN_TYPE_CREATE_PLANE_RETURN));
            if (status == CLIENT_ERROR_OK)
            {
                status = output.status;
                if (status == CLIENT_ERROR_OK)
                {
                    CLIENT_DBG((">>GFX_createPlane:: Got the plane handle %p ", output.planeHandle));
                    /* First the stream has to be connected to the consumer and then to  producer
                     */
                    status =  plane_createStreamProducerSurface(&inputPlaneParams->u.xeglStreamParams, &plane->u.stream);
                    if (status != CLIENT_ERROR_OK)
                        goto exit;

                    CLIENT_DBG((">>GFX_createPlane:: createStreamProducerSurface %p ", plane->u.stream.eglSurface));

                    outputPlaneDescription->u.eglSurfaceInfo.eglSurface = plane->u.stream.eglSurface;
                    outputPlaneDescription->u.eglSurfaceInfo.actualWidth = plane->u.stream.width_created;
                    outputPlaneDescription->u.eglSurfaceInfo.actualHeight = plane->u.stream.height_created;
                    plane->handle = *planeHandle = output.planeHandle;
                    plane->type = inputPlaneParams->type;
                    plane->u.stream.eglSurface = outputPlaneDescription->u.eglSurfaceInfo.eglSurface;

                    /*  Plane is created, attach it to the plane list */
                    status = GFXClient_AddToPlaneList(clientID, plane);
                    if (status != CLIENT_ERROR_OK)
                    {
                        /*
                         * Add to plane list may not fail because clientID and plane are already validated
                         * In future if fails we need to destroy the server plane and stream
                         */
                        CLIENT_DBG(("GFX_destroyPlane:: GFXClient_AddToPlaneList planeDestroy_XEGLStream status = %d", status));
                        goto exit;
                    }
                }
                else
                {
                    CLIENT_DBG(("GFX_createPlane: Something went wrong in server side. status = %d \n", status));
                    status = planeDestroy_XEGLStream(plane);
                    CLIENT_DBG(("GFX_destroyPlane:: server side error planeDestroy_XEGLStream status = %d", status));
                    break;
                }
           }
           else
           {
               status = planeDestroy_XEGLStream(plane);
               CLIENT_DBG(("GFX_destroyPlane:: sendSyncMsgToServer planeDestroy_XEGLStream status = %d", status));
               goto exit;
           }
        }
        break;

        case GFX_IPC_PLANE_TYPE_2D_BUFFER:
        {
           status =  CLIENT_ERROR_UNIMPLEMENTED;
           CLIENT_DBG(("GFX_createPlane (GFX_IPC_PLANE_TYPE_2D_BUFFER) not implemented"));
        }
        break;

        default:
        {
            status =  CLIENT_ERROR_BAD_PARAM;
            CLIENT_DBG(("GFX_createPlane unknown plane type "));
            goto exit;
        }
    }

    exit:
    if (status != CLIENT_ERROR_OK)
    {
         CLIENT_DBG(("<<GFX_createPlane failed"));
        if (plane!= NULL)
        {
            pClientNode->pf_free(plane);
            CLIENT_DBG(("GFX_createPlane:: clientID = %d  inputPlaneParams = %p, outputPlaneDescription = %p, planeHandle: %p\n", clientID, inputPlaneParams, outputPlaneDescription, planeHandle));
        }
    }
    else
    {
        CLIENT_DBG(("<<GFX_createPlane: SUCCESS *planeHandle:%p", *planeHandle));
    }

    CLIENT_DBG(("<<GFX_createPlane: status:%d", status));
    return status;
}


/**
 * Destroy the plane and release the resources, such as EGLSurface, associated with the Plane
 *
 * @param   clientID    - Client ID
 * @param   planeHandle - Handle to the plane, returned by the function GFX_createPlane()
 * @return  status      - CLIENT_ERROR_OK(in case of sucsess)
 *
*/
int32_t GFX_destroyPlane(int32_t clientID, void *planeHandle)
{
    int32_t status = CLIENT_ERROR_OK;
    GFX_IPC_FN_TYPE_DESTROY_PLANE input = {0};
    GFX_IPC_FN_TYPE_DESTROY_PLANE_RETURN output = {0};
    ClientPlane *plane = NULL;
    GFXClient *pClientNode = NULL;

    CLIENT_DBG((">>GFX_destroyPlane"));

    if (planeHandle == NULL)
    {
        CLIENT_DBG(("GFX_destroyPlane::Invalid input parameters clientID[%d]  planeHandle[%p]\n", clientID, planeHandle));
        return CLIENT_ERROR_BAD_PARAM;
    }

    status = GFXClient_authenticateClient(clientID);
    if (status != CLIENT_ERROR_OK)
    {
        CLIENT_DBG(("GFX_destroyPlane::GFXClient_authenticateClient() failed \n"));
        goto exit;
    }

    pClientNode = getGFXClientNode(clientID);
    if (pClientNode == NULL)
    {
        CLIENT_DBG(("GFX_destroyPlane::Graphics Client does not exist\n"));
        goto exit;
    }

    plane = GFXClient_detachFromPlaneList(clientID, planeHandle);
    if(NULL == plane)
    {
        CLIENT_DBG(("GFX_destroyPlane:: GFXClient_detachFromPlaneList() failed"));
        goto exit;
    }

    input.clientID    = clientID;
    input.planeHandle = planeHandle;

    status = sendSyncMsgToServer(clientID, GFX_IPC_MSG_ID_DESTROY_PLANE, (uint8_t *)&input, sizeof(GFX_IPC_FN_TYPE_DESTROY_PLANE), (uint8_t *)&output, sizeof(GFX_IPC_FN_TYPE_DESTROY_PLANE_RETURN));
    if (status != CLIENT_ERROR_OK)
    {
        CLIENT_DBG(("GFX_destroyPlane:: sendSyncMsgToServer - FATAL ERROR"));
        goto exit;
    }

    status = output.status;

    if(plane->type == GFX_IPC_PLANE_TYPE_XEGL_STREAM_SURFACE)
    {
        status = planeDestroy_XEGLStream(plane);
        if (status != CLIENT_ERROR_OK)
        {
            CLIENT_DBG(("GFX_destroyPlane:: planeDestroy_XEGLStream failed"));
            goto exit;
        }

    }
    pClientNode->pf_free(plane);

    exit:
    CLIENT_DBG(("<<GFX_destroyPlane: status:%d", status));
    return status;
}


/**
 * Make the contents of the plane visible.
 *
 * @param   clientID    - Client ID
 * @param   planeHandle - Handle to the plane, returned by the function GFX_createPlane()
 *
 * @return  status      - CLIENT_ERROR_OK(in case of sucsess)
 *
*/
int32_t GFX_showPlane(int32_t clientID, void *planeHandle)
{
    CLIENT_DBG((">>GFX_showPlane"));
    return gfxSetPlaneVisibility(clientID, planeHandle, VISIBILITY_SHOW);
}



/**
 * Hides the content of the plane.
 *
 * @param   clientID    - Client ID
 * @param   planeHandle - Handle to the plane, returned by the function GFX_createPlane()
 *
 * @return  status      - CLIENT_ERROR_OK(in case of sucsess)
 *
*/

int32_t GFX_hidePlane(int32_t clientID, void *planeHandle)
{
    CLIENT_DBG((">>GFX_hidePlane"));
    return gfxSetPlaneVisibility(clientID, planeHandle, VISIBILITY_HIDE);
}


static int32_t gfxSetPlaneVisibility(int32_t clientID, void *planeHandle, VISIBILITY visibility)
{
    int32_t status = CLIENT_ERROR_OK;
    int32_t msgStatus = CLIENT_ERROR_OK;
    GFX_IPC_FN_TYPE_SET_PLANE_VISIBILITY input = {0};
    GFX_IPC_FN_TYPE_SET_PLANE_VISIBILITY_RETURN output = {0};

    if (planeHandle == NULL)
    {
        CLIENT_DBG(("gfxSetPlaneVisibility::Invalid input parameters clientID = %d   planeHandle: %p", clientID, planeHandle));
        status = CLIENT_ERROR_BAD_PARAM;
        goto exit;
    }

    status = GFXClient_authenticateClient(clientID);
    if (status != CLIENT_ERROR_OK)
    {
        goto exit;
    }

    input.clientID    = clientID;
    input.planeHandle = planeHandle;
    input.visibility  = visibility;

    CLIENT_DBG(("gfxSetPlaneVisibility:: Change Visibility[%d] for clientID = %d Plane: %p", visibility, clientID, planeHandle));
    msgStatus = sendSyncMsgToServer(clientID, GFX_IPC_MSG_ID_SET_PLANE_VISIBILITY, (uint8_t *)&input, sizeof(GFX_IPC_FN_TYPE_SET_PLANE_VISIBILITY), (uint8_t *)&output, sizeof(GFX_IPC_FN_TYPE_SET_PLANE_VISIBILITY_RETURN));
    if (msgStatus == CLIENT_ERROR_OK)
    {
        status = output.status;
    }
    else
    {
        status = CLIENT_ERROR_NOT_CONNECTED;
    }

    exit:
    CLIENT_DBG(("GFX_showPlane(%d) Server response: %d", visibility, status));
    return status;
}


