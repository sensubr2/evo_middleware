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
*  File Name       : gfx_ipc_client_plane_xegl_stream.c
*  Description     : Intercomponent header for Plane API under multi-process environment.
*  Assumption    :
*  Author           : Janakiram
*  Module/Component: Graphics
*  Date            : 15-09-2013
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
#include "gfx_clientapi_plane_xegl_stream.h"
#include "gfx_ipc_client.h"
#include "gfx_ipc_client_egladapter.h"


static int32_t createXEGLStream(GFXStreamPlaneParams *params, ClientStreamInfo *streamInfo);
static int32_t destroyXEGLStream(ClientStreamInfo *stream);

int32_t planeCreate_XEGLStream(GFXPlaneParams *inputPlaneParams, GFXPlaneDescription *outputPlaneDescription, GFX_IPC_FN_TYPE_CREATE_PLANE *input, ClientPlane *plane)
{
    int32_t status = CLIENT_ERROR_OK;

    CLIENT_DBG((">>planeCreate_XEGLStream"));

    /* Assign the default value for cleanup purpose */
    outputPlaneDescription->u.eglSurfaceInfo.eglSurface = EGL_NO_SURFACE;
    plane->u.stream.xeglStream = XEGL_NO_STREAM;

    status = createXEGLStream(&inputPlaneParams->u.xeglStreamParams, &plane->u.stream);
    if(CLIENT_ERROR_OK == status)
    {
        input->u.xeglStream.area = inputPlaneParams->u.xeglStreamParams.area;
        input->u.xeglStream.xeglStreamCrossProcessID = plane->u.stream.xeglCrossProcessID;
        input->u.xeglStream.zOrder = inputPlaneParams->u.xeglStreamParams.zOrder;
        outputPlaneDescription->type = GFX_IPC_PLANE_TYPE_XEGL_STREAM_SURFACE;
        outputPlaneDescription->u.eglSurfaceInfo.eglSurface = plane->u.stream.eglSurface;
        // TODO: actual width, actual height might be required too.
    }
    else
    {
        CLIENT_DBG(("<<createXEGLStream failed"));
    }

    CLIENT_DBG(("<<planeCreate_XEGLStream - status:%d", status));
    return status;
}

int32_t planeDestroy_XEGLStream(ClientPlane *plane)
{
    int32_t status = 0;

    CLIENT_DBG((">>planeDestroy_XEGLStream"));

    status = destroyXEGLStream(&plane->u.stream);
    CLIENT_DBG(("<<planeDestroy_XEGLStream - status:%d", status));

    return status;
}

static int32_t createXEGLStream(GFXStreamPlaneParams *params, ClientStreamInfo *streamInfo)
{
    int32_t status = CLIENT_ERROR_UNKNOWN;
    XEGLCrossProcessID xeglCrossProcessID = 0;

    CLIENT_DBG((">>createXEGLStream"));

    if (params == NULL || streamInfo == NULL)
    {
        CLIENT_DBG(("createXEGLStream: INVALID PARAMS "));
        return CLIENT_ERROR_BAD_PARAM;
    }

    /* Create the stream  */
    if(CLIENT_ERROR_OK == EGLAdapter_CreateStream(params->eglDisplay, &streamInfo->xeglStream))
    {
        CLIENT_DBG(("createXEGLStream: Stream[%p] got created ", streamInfo->xeglStream));

        /* Get  cross process id from stream  */
        if(CLIENT_ERROR_OK == EGLAdapter_GetCrossProcessIDFromStream(&xeglCrossProcessID, streamInfo->xeglStream))
        {
            CLIENT_DBG(("createXEGLStream: For eglDisplay[%p] eglStream[%p] eglCrossProcessID[%d] ", streamInfo->eglDisplay,
                                                         streamInfo->xeglStream, streamInfo->xeglCrossProcessID));
            streamInfo->xeglCrossProcessID = xeglCrossProcessID;
            streamInfo->eglDisplay = params->eglDisplay;
            status = CLIENT_ERROR_OK;
        }
        else
        {
            CLIENT_DBG(("createXEGLStream:EGLAdapter_GetCrossProcessIDFromStream:: failed \n"));

            if(CLIENT_ERROR_OK != EGLAdapter_DestroyStream(params->eglDisplay, streamInfo->xeglStream))
            {
                CLIENT_DBG(("createXEGLStream: EGLAdapter_DestroyStream:: failed \n"));
            }
        }
    }
    else
    {
        CLIENT_DBG(("createXEGLStream::  EGLAdapter_CreateStream() failed "));
    }

    CLIENT_DBG(("<<createXEGLStream - status:%d\n", status));
    return status;
}


int32_t plane_createStreamProducerSurface(GFXStreamPlaneParams *params, ClientStreamInfo *streamInfo)
{
    int32_t status = CLIENT_ERROR_UNKNOWN;

    CLIENT_DBG((">>plane_createStreamProducerSurface "));

    if (params == NULL || streamInfo == NULL)
    {
        CLIENT_DBG(("plane_createStreamProducerSurface INVALID PARAMS "));
        return CLIENT_ERROR_BAD_PARAM;
    }

    streamInfo->eglSurface = EGLAdapter_CreateStreamProducerSurface(params->eglDisplay, params->eglConfig, streamInfo->xeglStream,
                                                                    params->area.width, params->area.height);
    if(streamInfo->eglSurface == EGL_NO_SURFACE)
    {
        CLIENT_DBG(("plane_createStreamProducerSurface: EGLAdapter_CreateStreamProducerSurface() failed "));

        if (streamInfo->xeglStream != XEGL_NO_STREAM)
        {
            CLIENT_DBG(("plane_createStreamProducerSurface: Going to destroy the stream "));
            if(CLIENT_ERROR_OK != EGLAdapter_DestroyStream(params->eglDisplay, streamInfo->xeglStream))
            {
                CLIENT_DBG(("EGLAdapter_DestroyStream:: ERROR \n"));
            }
        }
    }
    else
    {
        CLIENT_DBG(("<<plane_createStreamProducerSurface: SUCCESS "));
        status = CLIENT_ERROR_OK;
    }

    return status;
}

static int32_t destroyXEGLStream(ClientStreamInfo *stream)
{
    int32_t status = CLIENT_ERROR_OK;

    CLIENT_DBG((">>destroyXEGLStream"));

    if (stream == NULL)
    {
        CLIENT_DBG(("destroyXEGLStream - CLIENT_ERROR_BAD_PARAM"));
        return CLIENT_ERROR_BAD_PARAM;
    }

    status = EGLAdapter_DestroySurface(stream->eglDisplay, stream->eglSurface);
    if(CLIENT_ERROR_OK != status)
    {
        CLIENT_DBG(("destroyXEGLStream EGLAdapter_DestroySurface - FAILED\n"));
        status = CLIENT_ERROR_UNKNOWN;
        /* In Bharati IVP project we need to destroy the surface before destroying the stream*/
    }

    status = EGLAdapter_DestroyStream(stream->eglDisplay, stream->xeglStream);
    if(CLIENT_ERROR_OK != status)
    {
        CLIENT_DBG(("destroyXEGLStream EGLAdapter_DestroyStream - FAILED\n"));
        status = CLIENT_ERROR_UNKNOWN;
    }

    CLIENT_DBG(("<< destroyXEGLStream - status:%d\n", status));
    return status;
}

