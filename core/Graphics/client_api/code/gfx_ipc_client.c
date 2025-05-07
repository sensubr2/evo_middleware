/* ******************************************************************************************
*  Copyright (c) 2013  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd (Now part of CISCO), without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
**********************************************************************************************
*
*  File Name       : gfx_ipc_client.c
*  Description     : Graphics Services interface for clients in multi-process environment.
*  Assumption     :
*  Author           : Shailesh Alva
*  Module/Component: Graphics
*  Date            : 26-02-2013
*********************************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:     $$Author:     $$Date:    $
*
********************************************************************************************** */

#include <inttypes.h>
#include <stddef.h>
#include <fcntl.h>

#ifdef ENABLE_DV3_OPENGL_MULTI_PROC_MODE
#include <xegl.h>
#endif /* ENABLE_DV3_OPENGL_MULTI_PROC_MODE */
#include "cmmapper.h"

#include "system_common.h"
#include "ipcutil_msg.h"

#include "ipcutil.h"
#include "gfx_ipc_client_config.h"
#include "gfx_ipc_client_debug.h"
#include "gfx_clientapi.h"
#ifdef ENABLE_DV3_OPENGL_MULTI_PROC_MODE
#include "gfx_clientapi_plane_xegl_stream.h"
#include "gfx_clientapi_plane.h"
#include "gfx_ipc_client_egladapter.h"
#endif /* ENABLE_DV3_OPENGL_MULTI_PROC_MODE */
#include "gfx_ipc_types.h" /* to pack the parameters to the message */
#include "gfx_ipc_msg_id.h"
#include "gfx_ipc_client.h"
#include "gfx_ipc_common_config.h"
#include "gfx_ipc_client_mgmt.h"
#include "gfx_ipc_client_memory.h"
#include "gfx_ipc_client_blit.h"
#include "gfx_clientapi_window.h"
#include "process.h"
#include "ipc_tl_client.h"
#include "ipc_tl_common.h"
#include "ipc_tl_server.h"
#include "gfx_ipc_tl_client.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "system_common.h"
#include "process.h"

#define GFX_IPC_TL_WAIT_TIMEOUT (5000)

#ifdef ENABLE_DV3_OPENGL_MULTI_PROC_MODE
static int32_t f_isXeglInitialized = 0;
#endif /* ENABLE_DV3_OPENGL_MULTI_PROC_MODE */

static int32_t f_clientID = -1;
/**********************************Static Method ************************************************* */
static SYSTEM_STATUS IPCRequestHandler(uint32_t requestID, uint8_t *payload, uint32_t payloadSize, IPCUtil_Message *msg);
static SYSTEM_STATUS IPCEventListener(uint32_t eventID, uint8_t *payload, uint32_t payloadSize);
static int32_t removeClientIDFromServer(int32_t clientID);
GFXClient *getCurrentGFXClientNode();

typedef enum
{
    GFX_MEMORY_TYPE_RAW,
    GFX_MEMORY_TYPE_CONTEXT
}GFX_MEMORY_TYPE;

#ifdef ENABLE_DV3_OPENGL_MULTI_PROC_MODE
int32_t GFX_initialize(void)
{
    if(f_isXeglInitialized == 0)
    {
        if(EGL_TRUE == xeglInitialise())
        {
            CLIENT_DBG(("GFX_initialize :: xeglInitialise() succeeded \n"));
            if(CLIENT_ERROR_OK == EGLAdapter_CacheXEGLStreamFunctionPointers())
            {
                f_isXeglInitialized = 1;
                return CLIENT_ERROR_OK;
            }
            else
            {
                CLIENT_DBG(("GFX_initialize :: EGLAdapter_CacheXEGLStreamFunctionPointers() failed"));
                return CLIENT_ERROR_UNKNOWN;
            }
        }
        else
        {
           CLIENT_DBG(("GFX_initialize :: xeglInitialise() failed with error[%x] \n",xeglGetError()));
           return CLIENT_ERROR_UNKNOWN;
        }
    }
    else
    {
        CLIENT_DBG(("GFX_initialize :: already initialized \n"));
        return CLIENT_ERROR_OK;
    }
}

static void GFX_deInitialize(GFX_CLOSURE_MODE closureMode)
{
    if(f_isXeglInitialized == 1)
    {
        EGLDisplay	  eglDisplay;
        /* Terminate EGL */
        eglDisplay = eglGetDisplay(EGL_DEFAULT_DISPLAY);
        eglMakeCurrent(eglDisplay, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
        if (GFX_CLOSURE_TYPE_CRASH_MODE != closureMode)
        {
            eglTerminate(eglDisplay);
            /* Terminate xegl*/
            xeglTerminate();
        }
        f_isXeglInitialized = 0;
    }
    else
    {
        CLIENT_DBG(("GFX_deInitialize :: already deinitialized \n"));
    }
}
#endif /* ENABLE_DV3_OPENGL_MULTI_PROC_MODE */


static int32_t GFX_freeMemory(int32_t clientID, void *memoryPointer, GFX_MEMORY_TYPE memType);

static SYSTEM_STATUS IPCRequestHandler(uint32_t requestID, uint8_t *payload, uint32_t payloadSize, IPCUtil_Message *msg)
{
    CLIENT_DBG(("IPCRequestHandler: Not implemented \n"));
    return CLIENT_ERROR_UNKNOWN;
}

static SYSTEM_STATUS IPCEventListener(uint32_t eventID, uint8_t *payload, uint32_t payloadSize)
{
    IPCUtil_Message msg = {0};
    IPCUTIL_CLIENT_HANDLE connectionHandle = 0;
    GFX_IPC_FN_TYPE_SEND_CLIENT_IPC_HANDLE msg_data = {0};
    int32_t ipc_handle;
    GFX_IPC_WINDOW_EVENT window_event;
    SYSTEM_STATUS ipcStatus = IPCUTIL_STATUS_OK;

    switch(eventID)
    {
        case GFX_IPC_MSG_ID_SEND_CLIENT_IPC_HANDLE:
            IPCUtil_DeSerializeData(payload, (uint8_t *)&ipc_handle, sizeof(int32_t));

            msg_data.clientID = f_clientID;
            msg_data.ipc_handle = ipc_handle;

            IPCUtil_AllocateMessage(&msg, sizeof(GFX_IPC_FN_TYPE_SEND_CLIENT_IPC_HANDLE), 0);

            *(msg.msg_id) = GFX_IPC_MSG_ID_SEND_CLIENT_IPC_HANDLE;
            ipcStatus = IPCUtil_SerializeData(&msg, (uint8_t *)&msg_data, sizeof(GFX_IPC_FN_TYPE_SEND_CLIENT_IPC_HANDLE));

            SERIALIZE_STATUS_CHECK(ipcStatus);

            connectionHandle = GFXClient_getClientIPCConnectionHandle(f_clientID);
            ipcStatus = IPCClient_SendMsg(connectionHandle, &msg);

            if (ipcStatus != CLIENT_ERROR_OK)
            {
                CLIENT_DBG(("sendMsgToServer: Connection does not exist clientID = %d\n", f_clientID));
            }
            IPCUtil_FreeMessage(&msg);
            break;

        case GFX_IPC_MSG_ID_SEND_WINDOW_EVENT:
#ifdef ENABLE_DV3_OPENGL_MULTI_PROC_MODE
            IPCUtil_DeSerializeData(payload, (uint8_t *)&window_event, sizeof(GFX_IPC_WINDOW_EVENT));
            GFX_WindowHandleEvent((GFX_WINDOW_EVENT *)&window_event);
#endif
            break;

        default:
            CLIENT_DBG(("Unknown event\n"));
            break;
    }

    exit:
    return CLIENT_ERROR_OK;
}

static int32_t getClientIDFromServer(IPCUTIL_CLIENT_HANDLE ipcClientHandle, IPC_ComponentVersion instanceVersion, int32_t *clientID, int32_t clientHandle)
{
    int32_t status = CLIENT_ERROR_UNKNOWN;
    SYSTEM_STATUS ipcStatus = IPCUTIL_STATUS_OK;
    IPCUtil_Message msg = {0};
    const uint8_t *out = 0;
    GFX_IPC_FN_TYPE_GET_CLIENTID input = {0};
    GFX_IPC_FN_TYPE_GET_CLIENTID_RETURN output = {0};

    input.instanceVersion = instanceVersion;
    input.IPCClientHandle = ipcClientHandle;
    input.clientHandle = clientHandle;
    IPCUtil_AllocateMessage(&msg, sizeof(GFX_IPC_FN_TYPE_GET_CLIENTID), sizeof(GFX_IPC_FN_TYPE_GET_CLIENTID_RETURN)+ sizeof(uint32_t));
    *(msg.msg_id) = GFX_IPC_MSG_ID_GET_UNIQUE_CLIENT_ID;
    ipcStatus = IPCUtil_SerializeData(&msg, (uint8_t *)&input, sizeof(GFX_IPC_FN_TYPE_GET_CLIENTID));
    SERIALIZE_STATUS_CHECK(ipcStatus);
    ipcStatus = IPCClient_SendSyncMsg(ipcClientHandle, &msg);
    if (ipcStatus != CLIENT_ERROR_OK)
    {
        CLIENT_DBG(("getClientIDFromServer::IPC Sync call failed \n"));
        goto exit;
    }
    out = IPCUtil_GetOutBuffer(&msg);
    out = IPCUtil_DeSerializeData(out, (uint8_t *)&output, sizeof(GFX_IPC_FN_TYPE_GET_CLIENTID_RETURN));
    status = output.status;
    if (status == CLIENT_ERROR_OK)
    {
        CLIENT_DBG(("getClientIDFromServer::New Client ID = %d \n", output.clientID));
        *clientID = output.clientID;
    }
    else
    {
        CLIENT_DBG(("Server returned error. status = %d \n", status));
    }

    exit:
    IPCUtil_FreeMessage(&msg);
    return status;
}
static int32_t removeClientIDFromServer(int32_t clientID)
{
    int32_t status = CLIENT_ERROR_OK;
    SYSTEM_STATUS ipcStatus = IPCUTIL_STATUS_OK;
    GFX_IPC_FN_TYPE_DESTROY_CLIENT input = {0};
    GFX_IPC_FN_TYPE_DESTROY_CLIENT_RETURN output = {0};
    GFXClient *connection = getGFXClientNode(clientID);
    const uint8_t *out = 0;
    IPCUtil_Message msg = {0};

    if(!connection)
    {
        CLIENT_DBG(("removeClientIDFromServer Failed for Client = %d\n", clientID));

        status = CLIENT_ERROR_DOES_NOT_EXIST;
        goto exit;
    }
    else
    {
        CLIENT_DBG(("removeClientIDFromServer Client = %d\n", clientID));

        input.clientID = clientID;

        IPCUtil_AllocateMessage(&msg, sizeof(GFX_IPC_FN_TYPE_DESTROY_CLIENT), sizeof(GFX_IPC_FN_TYPE_DESTROY_CLIENT_RETURN)+ sizeof(uint32_t));

        *(msg.msg_id) = GFX_IPC_MSG_ID_DESTROY_CLIENT;
        ipcStatus = IPCUtil_SerializeData(&msg, (uint8_t *)&input, sizeof(GFX_IPC_FN_TYPE_DESTROY_CLIENT_RETURN));

        SERIALIZE_STATUS_CHECK(ipcStatus);

        ipcStatus = IPCClient_SendSyncMsg(connection->connectionHandle, &msg);

        if (ipcStatus != CLIENT_ERROR_OK)
        {
            CLIENT_DBG(("removeClientIDFromServer::IPC Sync call Failed \n"));
            status = CLIENT_ERROR_NOT_CONNECTED;
            goto exit;
        }

        out = IPCUtil_GetOutBuffer(&msg);
        out = IPCUtil_DeSerializeData(out, (uint8_t *)&output, sizeof(GFX_IPC_FN_TYPE_DESTROY_WINDOW_RETURN));
        status = output.status;

        if(status != CLIENT_ERROR_OK)
        {
            CLIENT_DBG(("removeClientIDFromServer Server returned in window destroy error. status = %x \n", status));
        }
    }
    exit:
    IPCUtil_FreeMessage(&msg);
    CLIENT_DBG(("removeClientIDFromServer exit. status = %x \n", status));
    return status;
}


/*************************************************************************************************/
/* Use this function to make sync call to  server*/
int32_t sendSyncMsgToServer(int32_t clientID, GfxIPCMessageID msgID, uint8_t *inputStructure, int32_t inputSize, uint8_t *outputStructure, int32_t outputSize)
{
    int32_t status = CLIENT_ERROR_OK, ipcStatus = IPCUTIL_STATUS_OK;
    IPCUtil_Message msg = {0};
    const uint8_t *out = 0;
    IPCUTIL_CLIENT_HANDLE connectionHandle = 0;

    CLIENT_DBG((">>sendSyncMsgToServer -  msgID %d\n", msgID));
    if (inputStructure == NULL || outputStructure == NULL)
    {
         CLIENT_DBG(("sendSyncMsgToServer::Invalid parameters \n"));
         return CLIENT_ERROR_BAD_PARAM;
    }

    connectionHandle = GFXClient_getClientIPCConnectionHandle(clientID);
    if (status != CLIENT_ERROR_OK)
    {
        CLIENT_DBG(("sendSyncMsgToServer: Connection does not exist clientID = %d\n", clientID));
        return CLIENT_ERROR_DOES_NOT_EXIST;
    }
    IPCUtil_AllocateMessage(&msg, inputSize, outputSize + sizeof(uint32_t));
    ipcStatus = IPCUTIL_STATUS_OK;
    if (ipcStatus != IPCUTIL_STATUS_OK)
    {
        CLIENT_DBG(("sendSyncMsgToServer: IPC message allocation failed. ipcStatus = %d \n",ipcStatus));
        return CLIENT_ERROR_OUT_OF_MEMORY;
    }
    *(msg.msg_id) = msgID;
    ipcStatus = IPCUtil_SerializeData(&msg, inputStructure, inputSize);
    if (ipcStatus != SERIALIZE_OK)
    {
        CLIENT_DBG(("Serialize Failure\n"));
        status = CLIENT_ERROR_UNKNOWN;
        goto exit;
    }
    ipcStatus = IPCClient_SendSyncMsg(connectionHandle, &msg);
    ipcStatus = CLIENT_ERROR_OK; // TODO:  URGENTLY REMOVE THIS
    if (ipcStatus != CLIENT_ERROR_OK)
    {
        CLIENT_DBG(("sendSyncMsgToServer::IPC Sync call failed. ipcStatus = %d \n",ipcStatus));
        status = CLIENT_ERROR_UNKNOWN;
        goto exit;
    }
    out = IPCUtil_GetOutBuffer(&msg);
    out = IPCUtil_DeSerializeData(out, outputStructure, outputSize);
    exit:
    IPCUtil_FreeMessage(&msg);
    CLIENT_DBG(("<<sendSyncMsgToServer -  msgID %d - status:%d\n", msgID, status));
    return status;

}


static int32_t getUniqueVersion(void)
{
    static int32_t id = GRAPHICS_CLIENT_VERSION_RANGE_START;
    id ++;
    return id;
}


int32_t GFX_createClient(GraphicsClientParams *params, int32_t *clientID)
{
    int32_t status = CLIENT_ERROR_OK;
    static IPC_CLIENT_INFO IPCClientInfo = {{0}}; /* IPC is storing this address */
    IPCUTIL_CLIENT_HANDLE clientHandle = 0;
    IPC_TL_Handle bliterClientHandle = 0;
    uint8_t name[GFX_IPC_CONNECTION_NAME_SIZE] = {0};
    SYSTEMCONFIG_HANDLE cfg_file;
    char     proc_name[MAX_IPC_NAME_LENGTH] = {0};
    uint32_t buffer_len = MAX_IPC_NAME_LENGTH;

    if (params == NULL || clientID == NULL)
    {
        CLIENT_DBG(("GFX_createClient::Invalid input parameters:\n"));
        return CLIENT_ERROR_BAD_PARAM;
    }
#ifndef GRAPHICS_OTT_APPS_DEVICE_SHARING_ENABLED
#ifdef ENABLE_DV3_OPENGL_MULTI_PROC_MODE
    if(CLIENT_ERROR_OK != GFX_initialize())
    {
        CLIENT_DBG(("GFX_createClient::GFX_initialize() failed \n"));
        return CLIENT_ERROR_UNKNOWN;
    }
#endif /* ENABLE_DV3_OPENGL_MULTI_PROC_MODE */
#endif /* GRAPHICS_OTT_APPS_DEVICE_SHARING_ENABLED */
/* For fixing Warning Type - [-Wpointer-sign] */
    if (!SYSTEM_STATUS_IS_OK(status = SYSTEMUTIL_THR_GetProcessName(proc_name, &buffer_len))) {
       CLIENT_DBG(("Can't find  %s process \n",proc_name));
       goto exit;
    } else {
        strcpy((char*)IPCClientInfo.process_name, proc_name);
    }
#ifdef ENABLE_LP64_SUPPORT
    strcpy((char*)IPCClientInfo.server_process_name, (const char  *)MW_PROCESS_NAME);
    strcpy((char*)IPCClientInfo.interface_name, (const char  *)GRAPHICS_INTERFACE_NAME);
#else
    strcpy(IPCClientInfo.server_process_name, (uint8_t *)MW_PROCESS_NAME);
    strcpy(IPCClientInfo.interface_name, (uint8_t *)GRAPHICS_INTERFACE_NAME);
#endif
    IPCClientInfo.req_handler = IPCRequestHandler;
    IPCClientInfo.version = getUniqueVersion();
    IPCClientInfo.event_handle = IPCEventListener;

     status = SYSTEMCONFIG_OpenFile(PROCESS_CONFIG_FILE_NAME, &cfg_file);
     if( SYSTEMCONFIG_STATUS_OK != status)
     {
        CLIENT_DBG(("Can't Open %s process configuration file \n", PROCESS_CONFIG_FILE_NAME));
        goto exit;
     }
     /* Read server index configured in process.cfg */
    status = SYSTEMCONFIG_GetIntegerValue(cfg_file,
                                          MW_PROCESS_CONFIG_SECTION_ID,
                                          "MW_SERVER_COMP_NAME_INDEX",
                                          &IPCClientInfo.server_comp_name_index);
    if (SYSTEMCONFIG_STATUS_OK != status)
    {
        CLIENT_DBG(("Can't Read MW_SERVER_COMP_NAME_INDEX configured in process.cfg file \n"));
        goto exit;
    }

    clientHandle = IPCClient_Create(&IPCClientInfo);
    if (clientHandle == IPCUTIL_INVALID_CLIENT_HANDLE)
    {
        CLIENT_DBG(("GFX_createClient::IPC Client creation failed \n"));
        status = CLIENT_ERROR_UNKNOWN;
        goto exit;
    }

    status = getClientIDFromServer(clientHandle, IPCClientInfo.version, clientID, params->handle);
    if (status != CLIENT_ERROR_OK)
    {
        CLIENT_DBG(("GFX_createClient::Failed to get clientID from server \n"));
        goto exit;
    }
#ifdef ENABLE_LP64_SUPPORT
        sprintf((char *)name, "DV3_SERVICE_%d", *clientID);
#else
        sprintf(name, "DV3_SERVICE_%d", *clientID);
#endif

#ifndef GRAPHICS_OTT_APPS_DEVICE_SHARING_ENABLED
    /*** Client for Graphics server ***/
    status = createClientforBlitter(&bliterClientHandle, *clientID, &name[0]);
    if (status != CLIENT_ERROR_OK)
    {
        CLIENT_DBG(("GFX_createClient::createClientforBlitter Failed %d\n", status));
        goto exit;
    }
#endif /* GRAPHICS_OTT_APPS_DEVICE_SHARING_ENABLED */
    status = createGFXClientNode(clientHandle, params, *clientID, bliterClientHandle, name);

    f_clientID = *clientID;

    CLIENT_DBG(("GFX_createClient::handle:%X, status:%d, version:%d bliterClientHandle %d name is %s\n", clientHandle, status, IPCClientInfo.version, bliterClientHandle, name));

    exit:
    return status;
}


int32_t GFX_SetClientBatchBlitLimit(int32_t clientID, int32_t size)
{
    GFXClient *clientConnection = NULL;
    int32_t status = CLIENT_ERROR_OK;
    clientConnection = getGFXClientNode(clientID);
    if (clientConnection == NULL)
    {
        CLIENT_DBG(("GFX_SetClientBatchBlitLimit:getGFXClientNode Failed for Client = %d\n", clientID));
        status = CLIENT_ERROR_DOES_NOT_EXIST;
        return status;
    }

    if( size > MAX_SIZE_CLIENT_BLITTER_OP_LIST)
    {
        CLIENT_DBG(("GFX_SetClientBatchBlitLimit: input size is more than permited size MAX_SIZE_CLIENT_BLITTER_OP_LIST = %d size = %d \n", MAX_SIZE_CLIENT_BLITTER_OP_LIST , size));
        status = CLIENT_ERROR_BAD_PARAM;
    }
    else
    {
        clientConnection->maxBatchBlitSize = size;
    }
    CLIENT_DBG(( " GFX_getMaxBlitterOPList return =%d \n",clientConnection->maxBatchBlitSize));
    return status;
}

/* Tricky logic - do not try to correct the next two functions it unless you find a practical bug */
static void destroyAllRegions(GFXClient *connection)
{
    ClientCMRegion *region = NULL;

    region = connection->region;
    while (region != NULL)
    {
        if (region->type == GFX_REGION_TYPE_CONTEXT)
        {
            GFX_destroyContext(connection->clientID, connection->region->pointerStart);
        }
        else if (region->type == GFX_REGION_TYPE_CONTIG_MEMOYRY)
        {
            GFX_freeContiguousMemory(connection->clientID, connection->region->pointerStart);
        }
        region = region->next;
    }
}

#ifdef GRAPHICS_OTT_APPS_DEVICE_SHARING_ENABLED
/*
* Close devices closes xEGLstreamDevice and MW Graphics CDI devices like Surface
* viewport, blender.
* in some scenarios, when client(IUX EPG) can be either killed or in suspended mode.
* in Suspended mode, it required not to disturb the EGL pipeline, so "skipDeviceCloseType with
* GFX_CDI_DEVICES_SKIP_CLOSE_EGL | GFX_CDI_DEVICES_SKIP_CLOSE_BLENDER" ensures that requirement.
*/
int32_t GFX_CloseGFXCDIDevices(int32_t clientID, GFX_CDI_DEVICES_SKIP_CLOSE_TYPE skipDeviceCloseType)
{
    int32_t status = CLIENT_ERROR_OK;
    GFX_IPC_FN_TYPE_GFX_CDI_DEVICE_CLOSE input = {0};
    GFX_IPC_FN_TYPE_GFX_CDI_DEVICE_CLOSE_RETURN output = {0};

    CLIENT_DBG(("GFX_CloseGFXCDIDevices : Entry: skipDeviceCloseType: %d \n", skipDeviceCloseType));
    input.clientID = clientID;
    input.skipDeviceCloseType = skipDeviceCloseType;
    status = sendSyncMsgToServer(clientID, GFX_IPC_MSG_ID_CLOSE_GFX_CDI_DEVICES,
                                 (uint8_t *)&input, sizeof(GFX_IPC_FN_TYPE_GFX_CDI_DEVICE_CLOSE),
                                 (uint8_t *)&output, sizeof(GFX_IPC_FN_TYPE_GFX_CDI_DEVICE_CLOSE_RETURN));
    if (status == CLIENT_ERROR_OK)
    {
        status = output.status;
        if (status != CLIENT_ERROR_OK)
        {
            CLIENT_DBG(("GFX_CloseGFXCDIDevices: Something went wrong in server side. status = %d \n", status));
        }
    }
    CLIENT_DBG(("GFX_CloseGFXCDIDevices : Exit ..status [%d]\n", status));
    return status;
}

int32_t GFX_OpenGFXCDIDevices(int32_t clientID, int32_t skipxEGLStreamDeviceInit)
{
    int32_t status = CLIENT_ERROR_OK;
    GFX_IPC_FN_TYPE_GFX_CDI_DEVICE_OPEN input = {0};
    GFX_IPC_FN_TYPE_GFX_CDI_DEVICE_OPEN_RETURN output = {0};

    CLIENT_DBG(("GFX_OpenGFXCDIDevices : Entry \n"));
    input.clientID = clientID;
    input.skipxEGLStreamDeviceInit = skipxEGLStreamDeviceInit;
    status = sendSyncMsgToServer(clientID, GFX_IPC_MSG_ID_OPEN_GFX_CDI_DEVICES,
                                  (uint8_t *)&input, sizeof(GFX_IPC_FN_TYPE_GFX_CDI_DEVICE_OPEN),
                                  (uint8_t *)&output, sizeof(GFX_IPC_FN_TYPE_GFX_CDI_DEVICE_OPEN_RETURN));
    if (status == CLIENT_ERROR_OK)
    {
        status = output.status;
        if (status != CLIENT_ERROR_OK)
        {
            CLIENT_DBG(("GFX_OpenGFXCDIDevices: Something went wrong in server side. status = %d \n", status));
        }
    }
    CLIENT_DBG(("GFX_OpenGFXCDIDevices : Exit... status [%d]\n", status));
    return status;
}

int32_t GFX_ResumeClient(int32_t clientID)
{
    GFXClient *pConnection = NULL;
    int32_t status = CLIENT_ERROR_OK;
    pConnection = getGFXClientNode(clientID);
    if (pConnection == NULL)
    {
        CLIENT_DBG(("GFX_ResumeClient::Graphics Client does not exist\n"));
        status = CLIENT_ERROR_DOES_NOT_EXIST;
    }
    else
    {
        status = GFX_OpenGFXCDIDevices(clientID, true);
    }
    return status;
}

int32_t GFX_SuspendClient(int32_t clientID)
{
    GFXClient *pConnection = NULL;
    int32_t status = CLIENT_ERROR_OK;
    pConnection = getGFXClientNode(clientID);
    if (pConnection == NULL)
    {
        CLIENT_DBG(("GFX_SuspendClient::Graphics Client does not exist\n"));
        status = CLIENT_ERROR_DOES_NOT_EXIST;
    }
    else
    {
        status = GFX_CloseGFXCDIDevices(clientID, GFX_CDI_DEVICES_SKIP_CLOSE_EGL);
    }
    return status;
}
#endif
int32_t GFX_destroyClient(int32_t clientID, GFX_CLOSURE_MODE closureMode)
{
    int32_t status = CLIENT_ERROR_OK;
    GFXClient *pConnection = NULL;
    IPCUTIL_CLIENT_HANDLE connectionHandle = 0;
#ifndef GRAPHICS_OTT_APPS_DEVICE_SHARING_ENABLED
    IPC_TL_Handle blitterClientHandle = 0;
#else
    GFX_CDI_DEVICES_SKIP_CLOSE_TYPE skipDeviceCloseType = GFX_CDI_DEVICES_SKIP_CLOSE_NONE;
#endif

    pConnection = getGFXClientNode(clientID);
    if (pConnection == NULL)
    {
        CLIENT_DBG(("GFX_destroyClient::Graphics Client does not exist\n"));
        return CLIENT_ERROR_DOES_NOT_EXIST;
    }

    connectionHandle = pConnection->connectionHandle;

#ifndef GRAPHICS_OTT_APPS_DEVICE_SHARING_ENABLED
    blitterClientHandle = pConnection->IPCTLClientHandle;
#endif /*GRAPHICS_OTT_APPS_DEVICE_SHARING_ENABLED*/
#ifdef ENABLE_DV3_OPENGL_MULTI_PROC_MODE
    GFX_deInitialize(closureMode);
#endif /* ENABLE_DV3_OPENGL_MULTI_PROC_MODE */

    /* Release all resources associated with the connection, including the structure memory itself */
    destroyAllRegions(pConnection);

#ifdef GRAPHICS_OTT_APPS_DEVICE_SHARING_ENABLED
    if (GFX_CLOSURE_TYPE_CRASH_MODE == closureMode)
    {
        skipDeviceCloseType = GFX_CDI_DEVICES_SKIP_CLOSE_EGL | GFX_CDI_DEVICES_SKIP_CLOSE_BLENDER;
    }
    GFX_CloseGFXCDIDevices(clientID, skipDeviceCloseType);
#endif
    removeClientIDFromServer(clientID);
    /* FUTURE: Add here if any other resources needs freeing */
    GFXClient_destroyGFXClientNode(pConnection); /* to detach from list and release top level resources */

#ifndef GRAPHICS_OTT_APPS_DEVICE_SHARING_ENABLED
    status = destroyClientforBlitter(blitterClientHandle);
#endif /*GRAPHICS_OTT_APPS_DEVICE_SHARING_ENABLED*/

    IPCClient_Term(connectionHandle);

    CLIENT_DBG(("GFX_destroyClient::Client with id %d closed\n", clientID));
    return status;
}

int32_t GFX_destroyClientEx(int32_t clientID)
{
    int32_t status = CLIENT_ERROR_OK;
    GFXClient *pConnection = NULL;
    IPCUTIL_CLIENT_HANDLE connectionHandle = 0;

    pConnection = getGFXClientNode(clientID);
    if (pConnection == NULL)
    {
        CLIENT_DBG(("GFX_destroyClientEx::Graphics Client does not exist\n"));
        return CLIENT_ERROR_DOES_NOT_EXIST;
    }

    connectionHandle = pConnection->connectionHandle;
    removeClientIDFromServer(clientID);

    /* FUTURE: Add here if any other resources needs freeing */
    GFXClient_destroyGFXClientNode(pConnection); /* to detach from list and release top level resources */

    IPCClient_Term(connectionHandle);
    CLIENT_DBG(("GFX_destroyClientEx::Client with id %d closed\n", clientID));

    return status;
}

int32_t GFX_CloseClientResourceOnExit(ClientClosureMode mode)
{
    int32_t status = CLIENT_ERROR_OK;
    GFXClient *pConnection = NULL;
#ifdef ENABLE_DV3_OPENGL_MULTI_PROC_MODE
    ClientPlane* plane = NULL;
#endif /* ENABLE_DV3_OPENGL_MULTI_PROC_MODE */

    if ( mode.mode_type == GFX_CLOSURE_TYPE_CRASH_MODE)
    {
        while (true)
        {
            pConnection = getCurrentGFXClientNode();
            if (pConnection == NULL)
            {
                CLIENT_DBG(("GFX_CloseClientResourceOnExit::Graphics Client does not exist\n"));
                break;
            }

#ifdef ENABLE_DV3_OPENGL_MULTI_PROC_MODE
            if (pConnection->plane != NULL)
            {
                plane = GFXClient_detachFromPlaneList(pConnection->clientID, pConnection->plane->handle);
                if(plane && plane->type == GFX_IPC_PLANE_TYPE_XEGL_STREAM_SURFACE)
                {
                    planeDestroy_XEGLStream(plane);
                }
                pConnection->pf_free(plane);
                pConnection->plane = NULL;
            }
#endif /* ENABLE_DV3_OPENGL_MULTI_PROC_MODE */
            CLIENT_DBG(("GFX_CloseClientResourceOnExit:: pConnection[0x%X]\n", pConnection));
            GFXClient_destroyGFXClientNode(pConnection);
        }
    }
    CLIENT_DBG(("GFX_CloseClientResourceOnExit:: closed\n"));

    return status;
}

int32_t GFX_createContext(int32_t clientID, GraphicsContextParams *inputContextParams, GraphicsContext *context)
{
    int32_t status = CLIENT_ERROR_OK;
    GFX_IPC_FN_TYPE_CEATE_CONTEXT input = {0};
    GFX_IPC_FN_TYPE_CEATE_CONTEXT_RETURN output = {0};
    ClientGraphicsContext clientContext = {0};

    if (inputContextParams == NULL || context == NULL)
    {
        CLIENT_DBG(("GFX_createContext::Invalid input parameters clientID = %d  inputContextParams = %p, context = %p \n", clientID, inputContextParams, context));
        return CLIENT_ERROR_BAD_PARAM;
    }

    CLIENT_DBG(("GFX_createContext:: Parameters [x, y, width, height]= [%d, %d, %d, %d] Zorder = %d preferredPixelFormat = %d \n",inputContextParams->area.x,
          inputContextParams->area.y, inputContextParams->area.width, inputContextParams->area.height, inputContextParams->zOrder, inputContextParams->preferredPixelFormat));

    input.clientID = clientID;
    input.area = inputContextParams->area;
    input.preferredPixelFormat = inputContextParams->preferredPixelFormat;
    input.zOrder = inputContextParams->zOrder;

    status = sendSyncMsgToServer(clientID, GFX_IPC_MSG_ID_CREATE_CONTEXT, (uint8_t *)&input, sizeof(GFX_IPC_FN_TYPE_CEATE_CONTEXT), (uint8_t *)&output, sizeof(GFX_IPC_FN_TYPE_CEATE_CONTEXT_RETURN));
    if (status == CLIENT_ERROR_OK)
    {
        status = output.status;
        if (status == CLIENT_ERROR_OK)
        {
            clientContext.bytesPerPixel = context->bytesPerPixel = output.bytesPerPixel;
            context->clientID = clientID;
            clientContext.height = context->height = output.height;
            clientContext.width = context->width = output.width;
            clientContext.pixelFormat = context->pixelFormat = output.pixelFormat;
            clientContext.stride = context->stride = output.stride;

            CLIENT_DBG(("GFX_createContext Server response: size = %d, stride = %d , regionID = %d, width = %d, height = %d\n ",output.size, output.stride, output.regionID, output.width, output.height));
            status = GFXClient_createRegion(clientID, output.size, output.regionID, GFX_REGION_TYPE_CONTEXT, output.deviceInstance, &context->frameBufferPointer, &clientContext);
        }
        else
        {
            CLIENT_DBG(("GFX_createContext: Something went wrong in server side. status = %d \n", status));
        }
    }
    return status;
}

int32_t GFX_destroyContext(int32_t clientID, void *frameBufferPointer)
{
    return GFX_freeMemory(clientID, frameBufferPointer, GFX_MEMORY_TYPE_CONTEXT);
}


int32_t GFX_freeContiguousMemory(int32_t clientID, void *memoryPointer)
{
    return GFX_freeMemory(clientID, memoryPointer, GFX_MEMORY_TYPE_RAW);
}

int32_t GFX_allocateContiguousMemory(int32_t clientID, int32_t size, void **outputPointer)
{
    int32_t status = CLIENT_ERROR_OK;
    GFX_IPC_FN_TYPE_ALLOCATE input = {0};
    GFX_IPC_FN_TYPE_ALLOCATE_RETURN output = {0};
    uint32_t regionID = 0;
    DeviceInstance deviceInstance;

    CLIENT_DBG(("GFX_allocateContiguousMemory ENtry ::Client ID = %d size = %d\n", clientID, size));

    status = GFXClient_authenticateClient(clientID);

    input.clientID = clientID;
    input.size = size;
    status = sendSyncMsgToServer(clientID, GFX_IPC_MSG_ID_ALLOCATE_CONTIGUOUS_MEMORY, (uint8_t *)&input, sizeof(GFX_IPC_FN_TYPE_ALLOCATE), (uint8_t *)&output, sizeof(GFX_IPC_FN_TYPE_ALLOCATE_RETURN));
    if (status != CLIENT_ERROR_OK)
    {
        CLIENT_DBG(("GFX_allocateContiguousMemory: sendSyncMsgToServer Failed status = %d \n", status));
        goto exit;
    }

    status = output.status;

    if (status != CLIENT_ERROR_OK)
    {
        CLIENT_DBG(("FATAL: GFX_IPC_MSG_ID_ALLOCATE_CONTIGUOUS_MEMORY - FAILED\n"));
        goto exit;
    }

    regionID = output.regionID;
    deviceInstance = output.cmdDeviceInstance;
    GFXClient_createRegion(clientID, size, regionID, GFX_REGION_TYPE_CONTIG_MEMOYRY, deviceInstance, outputPointer, NULL);

    CLIENT_DBG(("CLIENT_AllocateContiguousMemory Exit::*memoryPointer is %p status is %d \n", *outputPointer, status));
    exit:
    return status;
}

/*
    This API blocks OSDRefresh.
*/

int32_t GFX_RefreshLock(int32_t clientID)
{
    int32_t status = CLIENT_ERROR_OK;
    GFX_IPC_FN_TYPE_REFRESH_LOCK input = {0};
    GFX_IPC_FN_TYPE_REFRESH_LOCK_RETURN output = {0};

    input.clientID = clientID;
    status = sendSyncMsgToServer(clientID, GFX_IPC_MSG_ID_REFRESH_LOCK, (uint8_t *)&input, sizeof(GFX_IPC_FN_TYPE_REFRESH_LOCK), (uint8_t *)&output, sizeof(GFX_IPC_FN_TYPE_REFRESH_LOCK_RETURN));
    if (status == CLIENT_ERROR_OK)
    {
        status = output.status;
        if (status != CLIENT_ERROR_OK)
        {
            CLIENT_DBG(("GFX_RefreshLock: Something went wrong in server side. status = %d \n", status));
        }
    }
    CLIENT_DBG(( "GFX_RefreshLock status =%d\n",status ));
    return status;
}

/*
    This API updates dirtyrect,Sets dirty bit and unblocks OSDRefresh.
 */

int32_t GFX_RefreshUnlock(int32_t clientID, GFXArea *updatedArea)
{
    int32_t status = CLIENT_ERROR_OK;
    GFX_IPC_FN_TYPE_REFRESH_UNLOCK input = {0};
    GFX_IPC_FN_TYPE_REFRESH_UNLOCK_RETURN output = {0};

    input.clientID = clientID;
    input.updatedArea = *updatedArea;
    status = sendSyncMsgToServer(clientID, GFX_IPC_MSG_ID_REFRESH_UNLOCK, (uint8_t *)&input, sizeof(GFX_IPC_FN_TYPE_REFRESH_UNLOCK), (uint8_t *)&output, sizeof(GFX_IPC_FN_TYPE_REFRESH_UNLOCK_RETURN));
    if (status == CLIENT_ERROR_OK)
    {
        status = output.status;
        if (status != CLIENT_ERROR_OK)
        {
            CLIENT_DBG(("GFX_RefreshUnlock: Something went wrong in server side. status = %d \n", status));
        }
    }
    CLIENT_DBG(( "GFX_RefreshUnlock status =%d\n",status ));
    return status;
}

/*
    This API stops composition of planes (except LoadingPlane) in OSDRefresh.
    If Onsreen dirty bit is set,this API starts composition of loading plane in OSDRefresh.
 */

int32_t GFX_freezeOSD(int32_t clientID)
{
    int32_t status = CLIENT_ERROR_OK;
    GFX_IPC_FN_TYPE_FREEZE_OSD input = {0};
    GFX_IPC_FN_TYPE_FREEZE_OSD_RETURN output = {0};

    input.clientID = clientID;
    status = sendSyncMsgToServer(clientID, GFX_IPC_MSG_ID_FREEZE_OSD, (uint8_t *)&input, sizeof(GFX_IPC_FN_TYPE_FREEZE_OSD), (uint8_t *)&output, sizeof(GFX_IPC_FN_TYPE_FREEZE_OSD_RETURN));
    if (status == CLIENT_ERROR_OK)
    {
        status = output.status;
        if (status != CLIENT_ERROR_OK)
        {
            CLIENT_DBG(("GFX_freezeOSD: Something went wrong in server side. status = %d \n", status));
        }
    }
    CLIENT_DBG(( "GFX_freezeOSD status =%d\n",status ));
    return status;
}

/*
    This API updates dirtyrect,sets dirty bit and starts composition of planes in OSDRefresh.
 */

int32_t GFX_unfreezeOSD(int32_t clientID, GFXArea *updatedArea)
{
    int32_t status = CLIENT_ERROR_OK;
    GFX_IPC_FN_TYPE_UNFREEZE_OSD input = {0};
    GFX_IPC_FN_TYPE_UNFREEZE_OSD_RETURN output = {0};

    input.clientID = clientID;
    input.updatedArea = *updatedArea;
    status = sendSyncMsgToServer(clientID, GFX_IPC_MSG_ID_UNFREEZE_OSD, (uint8_t *)&input, sizeof(GFX_IPC_FN_TYPE_UNFREEZE_OSD), (uint8_t *)&output, sizeof(GFX_IPC_FN_TYPE_UNFREEZE_OSD_RETURN));
    if (status == CLIENT_ERROR_OK)
    {
        status = output.status;
        if (status != CLIENT_ERROR_OK)
        {
            CLIENT_DBG(("GFX_unfreezeOSD: Something went wrong in server side. status = %d \n", status));
        }
    }
    CLIENT_DBG(( "GFX_unfreezeOSD status =%d\n",status ));
    return status;
}

/* Currently there are 2 methods to wake up Referesh task to show Client screen
   Unfreeze: Refresh task on timer expiry , shows the client screen
   Scenario: RefreshTask timer just started , client calls Unfreeze , Refresh has to wait for ~20msec

    RefreshLock: Hold the refresh lock by client , so refresh task is supsended and waits on lock
    once client releases Refresh task immediatly wakes up and show the client scrren
    Scenario: Refresh task started timer , client takes refresh lock and release refresh lock in 10 ms
    Refresh task will look for lock after timer expiry which will be ~10 ms

    Fundamentally in both the sceanrios , if refreshtask is under timer it will wait for timer expiry

    Third approach : Post an event so that Refreshtask can be wokenup immediatly
*/
int32_t GFX_triggerRefresh(int32_t clientID)
{
    int32_t status = CLIENT_ERROR_OK;
    GFX_IPC_FN_TYPE_REFRESH_TRIGGER input = {0};
    GFX_IPC_FN_TYPE_REFRESH_TRIGGER_RETURN output = {0};
    CLIENT_DBG(( "GFX_triggerRefresh Enter\n"));
    status = sendSyncMsgToServer(clientID, GFX_IPC_MSG_ID_TRIGGER_REFRESH, (uint8_t *)&input, sizeof(GFX_IPC_FN_TYPE_REFRESH_TRIGGER), (uint8_t *)&output, sizeof(GFX_IPC_FN_TYPE_REFRESH_TRIGGER_RETURN));
    if (status == CLIENT_ERROR_OK)
    {
        status = output.status;
        if (status != CLIENT_ERROR_OK)
        {
            CLIENT_DBG(("GFX_triggerRefresh: Something went wrong in server side. status = %d \n", status));
        }
    }
    CLIENT_DBG(( "GFX_triggerRefresh status =%d\n",status ));
    return status;
}
int32_t GFX_populateBlitterOp(int32_t clientID, BlitterOp *blitterOp)
{
    int32_t status = CLIENT_ERROR_OK;
    if (blitterOp == NULL)
    {
       status = CLIENT_ERROR_BAD_PARAM;
    }
    else
    {
        status = populateBlitterOp(clientID, blitterOp);
    }
    CLIENT_DBG(("GFX_populateBlitterOp: status = %d \n", status));
    return status;
}

int32_t GFX_blit(int32_t clientID)
{
    int32_t status = CLIENT_ERROR_OK;
    uint8_t *messageSend = NULL;
    uint8_t *messageSendCPy = NULL;

    GFX_IPC_FN_TYPE_BLIT input = {0};

    uint32_t blitListSize = 0;
    BlitterOpList *blitterOpList = NULL;

    SYSTEM_STATUS ipctlStatus = CLIENT_ERROR_UNKNOWN;
    uint8_t *messageRecieive = NULL;
    uint16_t msgRecieve_size = 0;
    uint32_t eventIdRecieve = 0;

    CLIENT_DBG(("GFX_blit: Entry clientID is %d\n", clientID));

    GFXClient *clientConnection = NULL;

    clientConnection = getGFXClientNode(clientID);

    if (clientConnection == NULL)
    {
        CLIENT_DBG(("GFX_blit:getGFXClientNode Failed for Client = %d\n", clientID));
        status = CLIENT_ERROR_DOES_NOT_EXIST;
        goto exit;
    }

    blitterOpList = &clientConnection->clientBlitterOpList;

    if (blitterOpList == NULL)
    {
        CLIENT_DBG(("GFX_blit:blitterOpList is NULL - Not issueing a blit command \n"));
        status = CLIENT_ERROR_UNKNOWN;
        goto exit;
    }

    if (blitterOpList->numberOfOp <= 0)
    {
         CLIENT_DBG(("GFX_blit: Blitter list Empty - Not issueing a blit command \n"));
         status = CLIENT_ERROR_BAD_PARAM;
         goto exit;
    }

    if (blitterOpList->numberOfOp > clientConnection->maxBatchBlitSize)
    {
         CLIENT_DBG(("GFX_blit: Blitter list invalid - numberOfOp>clientConnection->maxBatchBlitSize - Not issueing a blit command \n"));
         status = CLIENT_ERROR_BAD_PARAM;
         goto exit;
    }

    blitListSize = blitterOpList->numberOfOp * sizeof(BlitterOp);

    messageSend = clientConnection->pf_allocate(blitListSize + sizeof(GFX_IPC_FN_TYPE_BLIT));
    if (messageSend == NULL)
    {
        CLIENT_DBG(("GFX_blit:malloc failed\n"));
        status = CLIENT_ERROR_OUT_OF_MEMORY;
        goto exit;
    }
    messageSendCPy = messageSend;
    input.clientID = clientID;
    input.numOps = blitterOpList->numberOfOp;

    memcpy(messageSendCPy, &input, sizeof(GFX_IPC_FN_TYPE_BLIT));

    messageSendCPy = messageSendCPy + sizeof(GFX_IPC_FN_TYPE_BLIT);

    memcpy(messageSendCPy, &blitterOpList->blitterOp[0], blitListSize);

    CLIENT_DBG(("GFX_blit: client id     : %d\n", input.clientID));
    CLIENT_DBG(("GFX_blit: Number of ops : %d\n", input.numOps));

    ipctlStatus = IPC_TL_CLIENT_Send(clientConnection->IPCTLClientHandle, GFX_IPC_TL_EVENT_ID_BLIT, (uint8_t *)messageSend, blitListSize + sizeof(GFX_IPC_FN_TYPE_BLIT));

    if (ipctlStatus != IPC_TL_STATUS_OK)
    {
        CLIENT_DBG(("GFX_blit: IPC_TL_CLIENT_Send Failed = %d\n", ipctlStatus));
        status = CLIENT_ERROR_UNKNOWN;
        goto exit;
    }

    ipctlStatus = IPC_TL_CLIENT_Receive(clientConnection->IPCTLClientHandle, GFX_IPC_TL_WAIT_TIMEOUT, &messageRecieive, &msgRecieve_size, &eventIdRecieve);

    if (ipctlStatus != IPC_TL_STATUS_OK)
    {
        CLIENT_DBG(("GFX_blit:IPC_TL_CLIENT_Receive Failed - ipctlStatus is %d:\n", ipctlStatus));
        status = CLIENT_ERROR_UNKNOWN;
        goto exit;
    }

    switch(eventIdRecieve)
    {
        case GFX_IPC_TL_EVENT_ID_BLIT_DONE:
/* For fixing Warning Type - [-Wpointer-sign] */
#ifdef ENABLE_LP64_SUPPORT
            if (strcmp((const char*)messageRecieive, "SUCCESS") != 0)
#else
            if (strcmp(messageRecieive, "SUCCESS") != 0)
#endif
            {
                CLIENT_DBG(("GFX_blit:messageRecieived is %s:Something went wrong on serverside -blit\n", messageRecieive));
                status = CLIENT_ERROR_UNKNOWN;
            }
        break;
        default:
            CLIENT_DBG(("GFX_blit:Wrong eventIdRecieve %d\n",eventIdRecieve));
            status = CLIENT_ERROR_UNKNOWN;
        break;
    }
    exit:
    if (messageSend != NULL)
    {
        clientConnection->pf_free(messageSend);
    }
    if (messageRecieive != NULL)
    {
        IPC_TL_getContext()->freeFn(messageRecieive);
    }
    if (blitterOpList != NULL)
    {
        blitterOpList->numberOfOp = 0;
    }
    CLIENT_DBG(("GFX_blit: Exit status: %d\n", status));
    return status;
}

static int32_t GFX_freeMemory(int32_t clientID, void *memoryPointer, GFX_MEMORY_TYPE memType)
{
    int32_t status = CLIENT_ERROR_OK;
    GfxIPCMessageID messageID = 0;

    GFX_IPC_FN_TYPE_FREE_CONTIG_MEM input = {0};
    GFX_IPC_FN_TYPE_FREE_CONTIG_MEM_RETURN output = {0};

    /* TODO: WHAT IS THIS */

    if (status != CLIENT_ERROR_OK)
    {
        CLIENT_DBG(("illegal region access through pointer %p", memoryPointer));
        goto exit;
    }

    CLIENT_DBG((">>GFX_freeMemory(clientID:%d ,%p, type:%d)", clientID, memoryPointer, memType));


    input.clientID = clientID;

    if (memType == GFX_MEMORY_TYPE_RAW)
        messageID = GFX_IPC_MSG_ID_FREE_CONTIGUE_MEMORY;
    else if(memType == GFX_MEMORY_TYPE_CONTEXT)
        messageID = GFX_IPC_MSG_ID_DESTROY_CONTEXT;
    else
    {
        CLIENT_DBG(("GFXClient_destroyRegion - invalid memory type -%d\n", memType));
    }

    status = GFXClient_destroyRegion(clientID, memoryPointer, &input.regionID);
    if (status != CLIENT_ERROR_OK)
    {
        CLIENT_DBG(("GFXClient_destroyRegion - status -%d\n", status));
        goto exit;
    }

    status = sendSyncMsgToServer(clientID, messageID, (uint8_t *)&input, sizeof(GFX_IPC_FN_TYPE_FREE_CONTIG_MEM), (uint8_t *)&output, sizeof(GFX_IPC_FN_TYPE_FREE_CONTIG_MEM_RETURN));
    if (status == CLIENT_ERROR_OK)
    {
        status = output.status;
        if (status != CLIENT_ERROR_OK)
        {
            CLIENT_DBG(("GFX_freeContiguousMemory:Something went wrong in server side. status = %d \n", status));
            goto exit;
        }
    }

    exit:
    return status;
}

int32_t GFX_invalidate(int32_t clientID, GFXArea *updatedArea)
{
    int32_t status = CLIENT_ERROR_OK;
    GFX_IPC_FN_TYPE_INVALIDATE input = {0};
    GFX_IPC_FN_TYPE_INVALIDATE_RETURN output = {0};

    input.clientID = clientID;
    input.updatedArea = *updatedArea;
    status = sendSyncMsgToServer(clientID, GFX_IPC_MSG_ID_INVALIDATE, (uint8_t *)&input, sizeof(GFX_IPC_FN_TYPE_INVALIDATE), (uint8_t *)&output, sizeof(GFX_IPC_FN_TYPE_INVALIDATE_RETURN));
    if (status == CLIENT_ERROR_OK)
    {
       status = output.status;
       if (status != CLIENT_ERROR_OK)
       {
           CLIENT_DBG(("GFX_invalidate: Something went wrong in server side. status = %d \n", status));
       }
    }
    CLIENT_DBG(( "GFX_invalidate status =%d\n",status ));
    return status;

}
/*
    This API updates status of the output video as enabled or disabled. please see GFX_updateOutputVideoWindow header  for better understanding
    So that, in refresh task, while plane composition, it decides whether to make  a hole in the planes with output video area or not.
*/
int32_t GFX_updateVideoPlaneEnableStatus(int32_t clientID, uint8_t isVideoPlaneEnabled)
{
    int32_t status = CLIENT_ERROR_OK;
    GFX_IPC_FN_TYPE_UPDATE_VIDEO_PLANE_STATUS input = {0};
    GFX_IPC_FN_TYPE_RETURN output = {0};

    input.clientID = clientID;
    input.isVideoPlaneEnabled = isVideoPlaneEnabled;
    CLIENT_DBG(("GFX_updateVideoPlaneEnableStatus:  clientID %d isVideoPlaneEnabled = %d \n", clientID, isVideoPlaneEnabled));
    status = sendSyncMsgToServer(clientID, GFX_IPC_MSG_ID_UPDATE_VIDEO_PLANE_STATUS,
                                                        (uint8_t *)&input, sizeof(GFX_IPC_FN_TYPE_UPDATE_VIDEO_PLANE_STATUS),
                                                        (uint8_t *)&output, sizeof(GFX_IPC_FN_TYPE_RETURN));
    if (status == CLIENT_ERROR_OK)
    {
       status = output.status;
       if (status != CLIENT_ERROR_OK)
       {
           CLIENT_DBG(("GFX_updateVideoPlaneEnableStatus: Something went wrong in server side. status = %d \n", status));
       }
    }
    CLIENT_DBG(( "GFX_updateVideoPlaneEnableStatus status =%d\n",status ));
    return status;
}
/*
    This API updates the output video area, so that, in refresh task, while plane composition a hole could be made in the planes with output video area.
    This is to make the video to be seen through i-frame and OSD.
*/
int32_t GFX_updateOutputVideoWindow(int32_t clientID, GFXArea *outputVideoWindowArea)
{
    int32_t status = CLIENT_ERROR_BAD_PARAM;

    if(outputVideoWindowArea != NULL)
    {
        GFX_IPC_FN_TYPE_UPDATE_IO_VIDEO_WINDOWS input = {0};
        GFX_IPC_FN_TYPE_RETURN output = {0};

        input.clientID = clientID;
        input.outputVideoWindowArea = *outputVideoWindowArea;
        CLIENT_DBG(("GFX_updateVideoPlaneEnableStatus:  clientID %d outputVideoWindowArea = %d %d %d %d %d\n", clientID,
                                                                                                                                                    outputVideoWindowArea->x,
                                                                                                                                                    outputVideoWindowArea->y,
                                                                                                                                                    outputVideoWindowArea->width,
                                                                                                                                                    outputVideoWindowArea->height));
        status = sendSyncMsgToServer(clientID, GFX_IPC_MSG_ID_UPDATE_IO_VIDEO_WINDOWS,
                                                            (uint8_t *)&input, sizeof(GFX_IPC_FN_TYPE_UPDATE_IO_VIDEO_WINDOWS),
                                                            (uint8_t *)&output, sizeof(GFX_IPC_FN_TYPE_RETURN));
        if (status == CLIENT_ERROR_OK)
        {
           status = output.status;
           if (status != CLIENT_ERROR_OK)
           {
               CLIENT_DBG(("GFX_updateOutputVideoWindow: Something went wrong in server side. status = %d \n", status));
           }
        }
    }
    CLIENT_DBG(( "GFX_updateOutputVideoWindow status =%d\n",status ));
    return status;
}
int32_t GFX_getMaxBlitterOPList(int32_t clientID)
{
    GFXClient *clientConnection = NULL;
    int32_t maxBatchBlitSize = 0;
    clientConnection = getGFXClientNode(clientID);
    if (clientConnection == NULL)
    {
        CLIENT_DBG(("GFX_getMaxBlitterOPList:getGFXClientNode Failed for Client = %d maxBatchBlitSize = %d\n", clientID,maxBatchBlitSize));
        return maxBatchBlitSize;
    }
    CLIENT_DBG(( " GFX_getMaxBlitterOPList return =%d \n",clientConnection->maxBatchBlitSize));
    return clientConnection->maxBatchBlitSize;
}
int32_t GFX_HDOSDFlip(int32_t clientID , uint8_t enable)
{
    int32_t status = CLIENT_ERROR_OK;
    GFX_IPC_FN_TYPE_HDOSD_FLIP input = {0};
    GFX_IPC_FN_TYPE_HDOSD_FLIP_RETURN output = {0};
    CLIENT_DBG(( "GFX_HDOSDFlip Enter enable =%d\n",enable));
    input.clientID = clientID;
    input.enable = enable;
    status = sendSyncMsgToServer(clientID, GFX_IPC_MSG_ID_HDOSD_FLIP, (uint8_t *)&input, sizeof(GFX_IPC_FN_TYPE_HDOSD_FLIP), (uint8_t *)&output, sizeof(GFX_IPC_FN_TYPE_HDOSD_FLIP_RETURN));
    if (status == CLIENT_ERROR_OK)
    {
        status = output.status;
        if (status != CLIENT_ERROR_OK)
        {
            CLIENT_DBG(("GFX_HDOSDFlip: Something went wrong in server side. status = %d \n", status));
        }
    }
    CLIENT_DBG(( "GFX_HDOSDFlip status =%d\n",status ));
    return status;
}

int32_t GFX_GetInputResolution(int32_t clientID, int32_t *resolution)
{
    int32_t status = CLIENT_ERROR_OK;
    SYSTEM_STATUS ipcStatus = IPCUTIL_STATUS_OK;
    GFX_IPC_FN_TYPE_GET_INPUT_RESOLUTION input = {0};
    GFX_IPC_FN_TYPE_GET_INPUT_RESOLUTION_RETURN output = {0};
    GFXClient *connection = NULL;
    const uint8_t *out = 0;
    IPCUtil_Message msg = {0};

    connection = getGFXClientNode(clientID);
    if (connection != NULL && resolution != NULL )
    {
        input.clientID = clientID;

        IPCUtil_AllocateMessage(&msg, sizeof(GFX_IPC_FN_TYPE_GET_INPUT_RESOLUTION), sizeof(GFX_IPC_FN_TYPE_GET_INPUT_RESOLUTION_RETURN)+ sizeof(uint32_t));

        *(msg.msg_id) = GFX_IPC_MSG_ID_GET_INPUT_RESOLUTION;
        ipcStatus = IPCUtil_SerializeData(&msg, (uint8_t *)&input, sizeof(GFX_IPC_FN_TYPE_GET_INPUT_RESOLUTION));

        SERIALIZE_STATUS_CHECK(ipcStatus);

        ipcStatus = IPCClient_SendSyncMsg(connection->connectionHandle, &msg);

        if (ipcStatus == CLIENT_ERROR_OK)
        {
            out = IPCUtil_GetOutBuffer(&msg);
            out = IPCUtil_DeSerializeData(out, (uint8_t *)&output, sizeof(GFX_IPC_FN_TYPE_GET_INPUT_RESOLUTION_RETURN));
            *resolution = output.resolution;
        }
        else
        {
            CLIENT_DBG(("GFX_GetInputResolution::IPC Sync call failed \n"));
            status = CLIENT_ERROR_NOT_CONNECTED;
        }
    }
    else
    {
        CLIENT_DBG(( "GFX_GetInputResolution getGFXClientNode failed \n"));
        status = CLIENT_ERROR_DOES_NOT_EXIST;
    }

    CLIENT_DBG(( "GFX_GetInputResolution status =%d\n",status ));
    exit:
    IPCUtil_FreeMessage(&msg);
    return status;
}

int32_t GFX_SetInputResolution(int32_t clientID, int32_t resolution)
{
    int32_t status = CLIENT_ERROR_OK;
    SYSTEM_STATUS ipcStatus = IPCUTIL_STATUS_OK;
    GFX_IPC_FN_TYPE_SET_INPUT_RESOLUTION input = {0};
    GFX_IPC_FN_TYPE_SET_INPUT_RESOLUTION_RETURN output = {0};
    GFXClient *connection = NULL;
    const uint8_t *out = 0;
    IPCUtil_Message msg = {0};

    connection = getGFXClientNode(clientID);
    if (connection != NULL )
    {
        input.clientID = clientID;
        input.resolution = resolution;

        IPCUtil_AllocateMessage(&msg, sizeof(GFX_IPC_FN_TYPE_SET_INPUT_RESOLUTION), sizeof(GFX_IPC_FN_TYPE_SET_INPUT_RESOLUTION_RETURN)+ sizeof(uint32_t));

        *(msg.msg_id) = GFX_IPC_MSG_ID_SET_INPUT_RESOLUTION;
        ipcStatus = IPCUtil_SerializeData(&msg, (uint8_t *)&input, sizeof(GFX_IPC_FN_TYPE_SET_INPUT_RESOLUTION));

        SERIALIZE_STATUS_CHECK(ipcStatus);

        ipcStatus = IPCClient_SendSyncMsg(connection->connectionHandle, &msg);

        if (ipcStatus == CLIENT_ERROR_OK)
        {
            out = IPCUtil_GetOutBuffer(&msg);
            out = IPCUtil_DeSerializeData(out, (uint8_t *)&output, sizeof(GFX_IPC_FN_TYPE_SET_INPUT_RESOLUTION_RETURN));
            status = output.status;
        }
        else
        {
            CLIENT_DBG(("GFX_SetInputResolution::IPC Sync call failed \n"));
            status = CLIENT_ERROR_NOT_CONNECTED;
        }
    }
    else
    {
        CLIENT_DBG(( "GFX_SetInputResolution getGFXClientNode failed \n"));
        status = CLIENT_ERROR_DOES_NOT_EXIST;
    }

    CLIENT_DBG(( "GFX_SetInputResolution status =%d\n",status ));
    exit:
    IPCUtil_FreeMessage(&msg);

    return status;
}

