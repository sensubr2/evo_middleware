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
*  File Name       : gfx_ipc_client_window.c
*  Description     : Graphics window manager client side implementation. This
*                    module is just to encapsulate GFX plane into a container
*                    called window, so that we can associate event (key,
*                    mouse, etc) to that window.
*  Assumption      :
*  Author          :
*  Module/Component: Graphics
*  Date            : 18-03-2016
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
#include "gfx_ipc_types.h"
#include "gfx_ipc_common_config.h"
#include "gfx_ipc_client_mgmt.h"
#include "gfx_ipc_client_plane_xegl_stream.h"
#include "gfx_ipc_client.h"
#include "gfx_clientapi_window.h"

#ifndef OK
    #define OK     0
#endif  /* OK */

#ifndef NOT_OK
    #define NOT_OK 1
#endif /* NOT_OK */

static GFX_EventCallback f_event_callback = NULL;

void GFX_WindowHandleEvent(GFX_WINDOW_EVENT *event)
{
    if(f_event_callback)
    {
        f_event_callback(event);
    }
}

int32_t GFX_createWindow(int32_t clientID, GFXWindowCreateParam *param)
{
    int32_t status = CLIENT_ERROR_OK;
    SYSTEM_STATUS ipcStatus = IPCUTIL_STATUS_OK;
    GFX_IPC_FN_TYPE_CREATE_WINDOW input = {0};
    GFX_IPC_FN_TYPE_CREATE_WINDOW_RETURN output = {0};
    GFXClient *connection = getGFXClientNode(clientID);
    const uint8_t *out = 0;
    IPCUtil_Message msg = {0};

    if(!connection)
    {
        CLIENT_DBG(("GFX_createWindow: getGFXClientNode Failed for Client = %d\n", clientID));
        status = CLIENT_ERROR_DOES_NOT_EXIST;
        goto exit;
    }
    else if(!param || !param->event_callback )
    {
        CLIENT_DBG(("GFX_createWindow: Invalid create param\n"));
        status = CLIENT_ERROR_BAD_PARAM;
        goto exit;
    }
    else
    {
        f_event_callback = param->event_callback;

        input.clientID = clientID;
        input.planeHandle = param->plane_handle;

        IPCUtil_AllocateMessage(&msg, sizeof(GFX_IPC_FN_TYPE_CREATE_WINDOW), sizeof(GFX_IPC_FN_TYPE_CREATE_WINDOW_RETURN)+ sizeof(uint32_t));

        *(msg.msg_id) = GFX_IPC_MSG_ID_CREATE_WINDOW;
        ipcStatus = IPCUtil_SerializeData(&msg, (uint8_t *)&input, sizeof(GFX_IPC_FN_TYPE_CREATE_WINDOW));

        SERIALIZE_STATUS_CHECK(ipcStatus);

        ipcStatus = IPCClient_SendSyncMsg(connection->connectionHandle, &msg);

        if (ipcStatus != CLIENT_ERROR_OK)
        {
            CLIENT_DBG(("GFX_createWindow::IPC Sync call failed \n"));
            status = CLIENT_ERROR_NOT_CONNECTED;
            goto exit;
        }
        out = IPCUtil_GetOutBuffer(&msg);
        out = IPCUtil_DeSerializeData(out, (uint8_t *)&output, sizeof(GFX_IPC_FN_TYPE_CREATE_WINDOW_RETURN));
        status = output.status;

        if(status != CLIENT_ERROR_OK)
        {
            CLIENT_DBG(("GFX_createWindow Server returned in window creation error. status = %x \n", status));
        }
    }

    exit:
    IPCUtil_FreeMessage(&msg);
    return status;
}

int32_t GFX_destroyWindow(int32_t clientID)
{
    int32_t status = CLIENT_ERROR_OK;
    SYSTEM_STATUS ipcStatus = IPCUTIL_STATUS_OK;
    GFX_IPC_FN_TYPE_DESTROY_WINDOW input = {0};
    GFX_IPC_FN_TYPE_DESTROY_WINDOW_RETURN output = {0};
    GFXClient *connection = getGFXClientNode(clientID);
    const uint8_t *out = 0;
    IPCUtil_Message msg = {0};

    if(!connection)
    {
        CLIENT_DBG(("GFX_destroyWindow: getGFXClientNode Failed for Client = %d\n", clientID));
        status = CLIENT_ERROR_DOES_NOT_EXIST;
        goto exit;
    }
    else
    {

        input.clientID = clientID;

        IPCUtil_AllocateMessage(&msg, sizeof(GFX_IPC_FN_TYPE_DESTROY_WINDOW), sizeof(GFX_IPC_FN_TYPE_DESTROY_WINDOW_RETURN)+ sizeof(uint32_t));

        *(msg.msg_id) = GFX_IPC_MSG_ID_DESTROY_WINDOW;
        ipcStatus = IPCUtil_SerializeData(&msg, (uint8_t *)&input, sizeof(GFX_IPC_FN_TYPE_DESTROY_WINDOW_RETURN));

        SERIALIZE_STATUS_CHECK(ipcStatus);

        ipcStatus = IPCClient_SendSyncMsg(connection->connectionHandle, &msg);

        if (ipcStatus != CLIENT_ERROR_OK)
        {
            CLIENT_DBG(("GFX_destroyWindow::IPC Sync call failed \n"));
            status = CLIENT_ERROR_NOT_CONNECTED;
            goto exit;
        }

        f_event_callback = NULL;
        out = IPCUtil_GetOutBuffer(&msg);
        out = IPCUtil_DeSerializeData(out, (uint8_t *)&output, sizeof(GFX_IPC_FN_TYPE_DESTROY_WINDOW_RETURN));
        status = output.status;

        if(status != CLIENT_ERROR_OK)
        {
            CLIENT_DBG(("GFX_destroyWindow Server returned in window destroy error. status = %x \n", status));
        }
    }

    exit:
    IPCUtil_FreeMessage(&msg);

    return status;
}

int32_t GFX_showWindow(int32_t clientID)
{
    int32_t status = CLIENT_ERROR_OK;
    SYSTEM_STATUS ipcStatus = IPCUTIL_STATUS_OK;
    GFX_IPC_FN_TYPE_SET_WINDOW_VISIBILITY input = {0};
    GFXClient *connection = getGFXClientNode(clientID);
    IPCUtil_Message msg = {0};
    if(!connection)
    {
        CLIENT_DBG(("GFX_showWindow: getGFXClientNode Failed for Client = %d\n", clientID));
        status = CLIENT_ERROR_DOES_NOT_EXIST;
        goto exit;
    }
    else
    {
        input.clientID = clientID;
        input.visibility = WINDOW_VISIBILITY_SHOW;

        IPCUtil_AllocateMessage(&msg, sizeof(GFX_IPC_FN_TYPE_SET_WINDOW_VISIBILITY), 0);

        *(msg.msg_id) = GFX_IPC_MSG_ID_SET_WINDOW_VISIBILITY;
        ipcStatus = IPCUtil_SerializeData(&msg, (uint8_t *)&input, sizeof(GFX_IPC_FN_TYPE_SET_WINDOW_VISIBILITY));

        SERIALIZE_STATUS_CHECK(ipcStatus);

        ipcStatus = IPCClient_SendMsg(connection->connectionHandle, &msg);

        if (ipcStatus != CLIENT_ERROR_OK)
        {
            CLIENT_DBG(("GFX_showWindow::IPC Sync call failed \n"));
            goto exit;
        }
    }

    exit:
    IPCUtil_FreeMessage(&msg);

    return status;
}

int32_t GFX_hideWindow(int32_t clientID)
{
    int32_t status = CLIENT_ERROR_OK;
    SYSTEM_STATUS ipcStatus = IPCUTIL_STATUS_OK;
    GFX_IPC_FN_TYPE_SET_WINDOW_VISIBILITY input = {0};
    GFXClient *connection = getGFXClientNode(clientID);
    IPCUtil_Message msg = {0};

    if(!connection)
    {
        CLIENT_DBG(("GFX_hideWindow: getGFXClientNode Failed for Client = %d\n", clientID));
        status = CLIENT_ERROR_DOES_NOT_EXIST;
        goto exit;
    }
    else
    {

        input.clientID = clientID;
        input.visibility = WINDOW_VISIBILITY_HIDE;

        IPCUtil_AllocateMessage(&msg, sizeof(GFX_IPC_FN_TYPE_SET_WINDOW_VISIBILITY), 0);

        *(msg.msg_id) = GFX_IPC_MSG_ID_SET_WINDOW_VISIBILITY;
        ipcStatus = IPCUtil_SerializeData(&msg, (uint8_t *)&input, sizeof(GFX_IPC_FN_TYPE_SET_WINDOW_VISIBILITY));

        SERIALIZE_STATUS_CHECK(ipcStatus);

        ipcStatus = IPCClient_SendMsg(connection->connectionHandle, &msg);

        if (ipcStatus != CLIENT_ERROR_OK)
        {
            CLIENT_DBG(("GFX_hideWindow::IPC Sync call failed \n"));
            goto exit;
        }
    }

    exit:
    IPCUtil_FreeMessage(&msg);

    return status;
}


