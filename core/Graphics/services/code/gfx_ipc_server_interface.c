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
*  File Name       : services.c
*  Description     : Registers the client interfaces with MW process server and implements the server interface listeners
*                        to handle the client requests.
*  Assumption    :
*  Author          : Shailesh Alva
*  Module/Component: Graphics
*  Date            : 22-02-2013
*********************************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:     $$Author:     $$Date:    $
*
********************************************************************************************** */
#include <common.h>
#ifdef ENABLE_DV3_OPENGL_MULTI_PROC_MODE
#include "xegl.h"
#endif /* ENABLE_DV3_OPENGL_MULTI_PROC_MODE */
#include "type.h"
#include "apitype.h"
#include "davinciapi.h"

#include "davinciapi_type.h"

#include "system_common.h"

#include "systemutil_common.h"

#include "ipcutil_msg.h"
#include "ipcutil.h"
#include "apiipc.h"
#include "apirtc.h"

#include "gfx_clientapi.h"
#ifdef ENABLE_DV3_OPENGL_MULTI_PROC_MODE
#include "gfx_clientapi_plane_xegl_stream.h"
#include "gfx_clientapi_plane.h"
#endif /* ENABLE_DV3_OPENGL_MULTI_PROC_MODE */

#include "gfx_ipc_types.h" /* Use this to serialize (interpre the parameters by typecasting the pointer) */
#ifdef ENABLE_DV3_OPENGL_MULTI_PROC_MODE
#include "gfx_ipc_server_xegl_plane.h"
#endif /* ENABLE_DV3_OPENGL_MULTI_PROC_MODE */


#include "gfx_ipc_msg_id.h"
#include "gfx_ipc_server_blitter.h"
#include "davinciheap.h"
#include "gfx_ipc_common_config.h"
#include "gfx_ipc_server_client_manager.h"
#include "gfx_ipc_server_window.h"
#include "dv_multiclient_services.h"
#include "gfx_ipc_server_gralloc.h"
#include "gfx_ipc_server_interface.h"
#include "gfx_ipc_tl_server.h"

#include "cdi.h"
#include "davinciglob.h"
#include "davincidebug.h"
#include "genutil.h"
#include "davinci2d.h"
#include "plane.h"
#include "dal_init.h"

#include <blitter.h>
#include "cdi_surface.h"
#include "memman_api.h"

extern WINDOW_MANAGER_CLIENT_ID LGClientID;

typedef SYSTEM_STATUS (*DV3_IPC_CALLBACK_FUNCTION)(uint8_t *payload, uint32_t payloadSize, IPCUtil_Message *msg);

SYSTEM_STATUS DavinciService_blit(uint8_t *payload, uint32_t payloadSize);
static SYSTEM_STATUS DavinciService_getClientIDFromServer(uint8_t *payload, uint32_t payloadSize, IPCUtil_Message *msg);
static SYSTEM_STATUS DavinciService_createContext(uint8_t *payload, uint32_t payloadSize, IPCUtil_Message *msg);
static SYSTEM_STATUS DavinciService_destroyContext(uint8_t *payload, uint32_t payloadSize, IPCUtil_Message *msg);
static SYSTEM_STATUS DavinciService_freezeOSD(uint8_t *payload, uint32_t payloadSize, IPCUtil_Message *msg);
static SYSTEM_STATUS DavinciService_unfreezeOSD(uint8_t *payload, uint32_t payloadSize, IPCUtil_Message *msg);
static SYSTEM_STATUS DavinciService_TriggerRefresh(uint8_t *payload, uint32_t payloadSize, IPCUtil_Message *msg);
static SYSTEM_STATUS DavinciService_GFXAllocateContiguousMemory(uint8_t *payload, uint32_t payloadSize, IPCUtil_Message *msg);
static SYSTEM_STATUS DavinciService_GFXDellocateContiguousMemory(uint8_t *payload, uint32_t payloadSize, IPCUtil_Message *msg);
static SYSTEM_STATUS DavinciService_invalidate(uint8_t *payload, uint32_t payloadSize, IPCUtil_Message *msg);
static SYSTEM_STATUS DavinciService_RefreshLock(uint8_t *payload, uint32_t payloadSize, IPCUtil_Message *msg);
static SYSTEM_STATUS DavinciService_RefreshUnlock(uint8_t *payload, uint32_t payloadSize, IPCUtil_Message *msg);
static SYSTEM_STATUS DavinciService_updateVideoPlaneEnableStatus(uint8_t *payload, uint32_t payloadSize, IPCUtil_Message *msg);
static SYSTEM_STATUS DavinciService_updateIOVideoWindows(uint8_t *payload, uint32_t payloadSize, IPCUtil_Message *msg);
#ifdef ENABLE_DV3_OPENGL_MULTI_PROC_MODE
static SYSTEM_STATUS DavinciService_sendClientIPCHandle(uint8_t *payload, uint32_t payloadSize, IPCUtil_Message *msg);
static SYSTEM_STATUS DavinciService_CreateWindow(uint8_t *payload, uint32_t payloadSize, IPCUtil_Message *msg);
static SYSTEM_STATUS DavinciService_DestroyWindow(uint8_t *payload, uint32_t payloadSize, IPCUtil_Message *msg);
static SYSTEM_STATUS DavinciService_SetWindowVisibility(uint8_t *payload, uint32_t payloadSize);
#endif /* ENABLE_DV3_OPENGL_MULTI_PROC_MODE */
static SYSTEM_STATUS DavinciService_HDOSDFlip(uint8_t *payload, uint32_t payloadSize, IPCUtil_Message *msg);
static SYSTEM_STATUS DavinciService_GetInputResolution(uint8_t *payload, uint32_t payloadSize, IPCUtil_Message *msg);
static SYSTEM_STATUS DavinciService_SetInputResolution(uint8_t *payload, uint32_t payloadSize, IPCUtil_Message *msg);

#ifdef GRAPHICS_OTT_APPS_DEVICE_SHARING_ENABLED
static SYSTEM_STATUS DavinciService_CloseGFXCDIDevices(uint8_t *payload, uint32_t payloadSize, IPCUtil_Message *msg);
static SYSTEM_STATUS DavinciService_ReopenGFXCDIDevices(uint8_t *payload, uint32_t payloadSize, IPCUtil_Message *msg);
#endif
static SYSTEM_STATUS DavinciService_destroyClientFromServer(uint8_t *payload, uint32_t payloadSize, IPCUtil_Message *msg);

/*Array containing the functions pointers  to be called upon when there is a request from client thru ipc .
  * mapping is done sequentially as per message id in gfx_ipc_msg_id.h */
static DV3_IPC_CALLBACK_FUNCTION f_functionMap[] =
{
    DavinciService_getClientIDFromServer,        /* GFX_IPC_MSG_ID_GET_UNIQUE_CLIENT_ID*/
    DavinciService_destroyClientFromServer,      /* GFX_IPC_MSG_ID_DESTROY_CLIENT */
    DavinciService_createContext,                /* GFX_IPC_MSG_ID_CREATE_CONTEXT   */
    DavinciService_destroyContext,               /* GFX_IPC_MSG_ID_DESTROY_CONTEXT */
    DavinciService_freezeOSD,                    /* GFX_IPC_MSG_ID_FREEZE_OSD */
    DavinciService_unfreezeOSD,                  /* GFX_IPC_MSG_ID_UNFREEZE_OSD */
    DavinciService_GFXAllocateContiguousMemory,  /* GFX_IPC_MSG_ID_ALLOCATE_CONTIGUOUS_MEMORY */
    DavinciService_GFXDellocateContiguousMemory, /* GFX_IPC_MSG_ID_ALLOCATE_CONTIGUOUS_MEMORY */
    DavinciService_invalidate,                   /* GFX_IPC_MSG_ID_INVALIDATE */
    DavinciService_RefreshLock,                  /* GFX_IPC_MSG_ID_REFRESH_LOCK  */
    DavinciService_RefreshUnlock,                 /* GFX_IPC_MSG_ID_REFRESH_UNLOCK  */
    DavinciService_updateVideoPlaneEnableStatus,  /* GFX_IPC_MSG_ID_UPDATE_VIDEO_PLANE_STATUS  */
    DavinciService_updateIOVideoWindows,         /* GFX_IPC_MSG_ID_UPDATE_OUTPUT_VIDEO_WINDOW  */
    DavinciService_TriggerRefresh,     /* GFX_IPC_MSG_ID_TRIGGER_REFRESH */
    DavinciService_HDOSDFlip,           /* GFX_IPC_MSG_ID_HDOSD_FLIP */
    DavinciService_GetInputResolution,  /* GFX_IPC_MSG_ID_GET_INPUT_RESOLUTION */
    DavinciService_SetInputResolution   /* GFX_IPC_MSG_ID_SET_INPUT_RESOLUTION */
#ifdef ENABLE_DV3_OPENGL_MULTI_PROC_MODE
    ,
    DavinciService_createPlane,                  /* GFX_IPC_MSG_ID_CREATE_PLANE */
    DavinciService_destroyPlane,                 /* GFX_IPC_MSG_ID_DESTROY_PLANE */
    DavinciService_setPlaneVisibility,            /*  GFX_IPC_MSG_ID_SET_PLANE_VISIBILITY */
#ifdef GRAPHICS_OTT_APPS_DEVICE_SHARING_ENABLED
    DavinciService_CloseGFXCDIDevices,               /* GFX_IPC_MSG_ID_CLOSE_GFX_CDI_DEVICES */
    DavinciService_ReopenGFXCDIDevices,              /*GFX_IPC_MSG_ID_OPEN_GFX_CDI_DEVICES*/
#endif
    DavinciService_sendClientIPCHandle,          /* GFX_IPC_MSG_ID_SEND_CLIENT_IPC_HANDLE */
    DavinciService_CreateWindow,                 /* GFX_IPC_MSG_ID_CREATE_WINDOW */
    DavinciService_DestroyWindow                 /* GFX_IPC_MSG_ID_DESTROY_WINDOW */
#endif /* ENABLE_DV3_OPENGL_MULTI_PROC_MODE */
};

#define DV3_MAX_IPC_NO_CLIENT                 (20)

typedef struct _IPC_CONNECTED_CLIENT_LIST
{
	IPC_CONNECTED_CLIENT client_handle;
	int32_t is_valid;
}IPC_CONNECTED_CLIENT_LIST;

static IPC_CONNECTED_CLIENT_LIST f_ipc_client_list[DV3_MAX_IPC_NO_CLIENT] = {0};
static int boot_case = TRUE;

/************************************************************************************************/

static int32_t DV3_AddClientHandleToList(IPC_CONNECTED_CLIENT *client)
{
	int i;
	for(i = 0; i < DV3_MAX_IPC_NO_CLIENT; i++)
	{
		if(!f_ipc_client_list[i].is_valid)
		{
			f_ipc_client_list[i].is_valid = TRUE;
			memcpy(&f_ipc_client_list[i].client_handle, client, sizeof(IPC_CONNECTED_CLIENT));
			break;
		}
	}

	if(i >= DV3_MAX_IPC_NO_CLIENT)
	{
	    DBG((CVR_ERR, MOD_SRV, "max num client exceeded"));
	    return -1;
	}

	return i+1;
}

static void DV3_RemoveClientHandleFromList(IPC_CONNECTED_CLIENT *client)
{
	int i;
	for(i = 0; i < DV3_MAX_IPC_NO_CLIENT; i++)
	{
	    if((f_ipc_client_list[i].client_handle.client_handle == client->client_handle) &&
		              (f_ipc_client_list[i].client_handle.version == client->version))
        {
		    f_ipc_client_list[i].is_valid = FALSE;
		    break;
        }
	}

	return;
}

static IPC_CONNECTED_CLIENT * DV3_GetClientHandleFromList(int32_t index)
{
    int32_t index_ = index-1;
    IPC_CONNECTED_CLIENT *ret = NULL;

    if((index_ >=0) && (index_ < DV3_MAX_IPC_NO_CLIENT))
    {
        if(f_ipc_client_list[index_].is_valid)
        {
            ret = &f_ipc_client_list[index_].client_handle;
        }
    }

	return ret;
}

static void DV3_TimerCallback(_in_ ULONG timer_id, _in_ TAG user_data)
{
    IPCUtil_Message msg = {0};
    SYSTEM_STATUS ipcStatus = IPCUTIL_STATUS_OK;
    IPC_CONNECTED_CLIENT *clientInfo = NULL;
    int32_t index = (int32_t)user_data;

    clientInfo = DV3_GetClientHandleFromList((int32_t) user_data);

    if(clientInfo != NULL)
    {

        IPCUtil_AllocateMessage(&msg, sizeof(int32_t), 0);
        *(msg.msg_id) = GFX_IPC_MSG_ID_SEND_CLIENT_IPC_HANDLE;
        ipcStatus = IPCUtil_SerializeData(&msg, (uint8_t *)&index, sizeof(int32_t));

        if (ipcStatus != CLIENT_ERROR_OK)
        {
            DBG((CVR_ERR, MOD_SRV, "IPC SerializeData Failed"));
        }
        ipcStatus = IPCServer_SendMsg(clientInfo, &msg);

        if (ipcStatus != CLIENT_ERROR_OK)
        {
            DBG((CVR_ERR, MOD_SRV, "IPCServer_SendMsg Failed"));
        }

        IPCUtil_FreeMessage(&msg);
    }
    else
    {
        DBG((CVR_ERR, MOD_SRV, "Invalid client info"));
    }
}

/*  Create: add to client list  Destroy: free the resources if any */
static STATUS DV3_InterfaceClientHandler(IPC_CLIENT_STATUS clientStatus, IPC_CONNECTED_CLIENT *clientInfo)
{
    int32_t index = 0;
    ULONG   timer_id_temp   = 0;
    STATUS status = CLIENT_ERROR_OK;
    if (clientInfo == NULL)
    {
        DBG((CVR_ERR, MOD_SRV, "Client info is NULL"));
        return CLIENT_ERROR_BAD_PARAM;
    }

	DBG((CVR_MJR, MOD_SRV, "DV3_InterfaceClientHandler - handle:0x%X, interface name:%s, version:%d\n", clientInfo->client_handle, clientInfo->interface_name, clientInfo->version));
    if (clientStatus == IPC_CLIENT_CREATED)
    {
        index = DV3_AddClientHandleToList(clientInfo);
        /* We have to associate this clientInfo with GFXIPCServerConnectionNode, so that we
         * can use this handle to communicate back to the client.
         * To associate this GFXIPCServerConnectionNode, send this info to that client and receive it back and populate it in the node.
         * But we cannot send any message to client in this InterfaceClientHandler callback. so start a timer
         * and send the message in the timer expired callback
         */
        if(index != -1)
        {
            APISetTimerCallback(1000, (TAG)index, DV3_TimerCallback, &timer_id_temp);
        }

         DBG((CVR_FRQ, MOD_SRV, "DV3_InterfaceClientHandler new connection 0x%X  version = %d  \n",clientInfo->client_handle, clientInfo->version));
    }
    else if (clientStatus == IPC_CLIENT_DESTROYED)
    {
        DV3_RemoveClientHandleFromList(clientInfo);
        DBG((CVR_FRQ, MOD_SRV, "DV3_InterfaceClientHandler deleteConnection 0x%X \n",clientInfo->client_handle));
    }
    else
    {
        DBG((CVR_ERR, MOD_SRV, "Invalid Client Status"));
        status = CLIENT_ERROR_BAD_PARAM;
    }
    return status;
}

static SYSTEM_STATUS DV3_InterfaceRequestHandler(uint32_t msgID, uint8_t *payload, uint32_t payloadSize, IPCUtil_Message *msg)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_FAILED;
    DBG((CVR_FRQ, MOD_SRV, " msgID id = %d ", msgID));

    if (msgID < 0 || msgID >= GFX_IPC_MSG_ID_MAX)
    {
        DBG((CVR_ERR, MOD_SRV, "Wrong message id = %d ", msgID));
        status = SYSTEMUTIL_STATUS_INVALID_PARAMETER;
    }
    else
    {
        status = f_functionMap[msgID](payload, payloadSize, msg);
    }
    return status;
}
static SYSTEM_STATUS DV3_InterfaceEventListener(uint32_t eventID, uint8_t *payload, uint32_t payloadSize)
{
    DBG((CVR_ERR, MOD_SRV, "DV3_InterfaceEventListener: Not Implemented"));
#ifdef ENABLE_DV3_OPENGL_MULTI_PROC_MODE
    if (eventID == GFX_IPC_MSG_ID_SET_WINDOW_VISIBILITY)
    {
        DavinciService_SetWindowVisibility(payload, payloadSize);
    }
    else if(eventID == GFX_IPC_MSG_ID_SEND_CLIENT_IPC_HANDLE)
    {
        DavinciService_sendClientIPCHandle(payload, payloadSize, NULL);
    }
#endif /* ENABLE_DV3_OPENGL_MULTI_PROC_MODE */
    return IPCUTIL_STATUS_OK;
}


static SYSTEM_STATUS serializeOutput(GfxIPCMessageID msgID, IPCUtil_Message *msg, void *outputStructure, int32_t outputSize)
{
    SYSTEM_STATUS status = IPCUTIL_STATUS_OK;
    if (msg == NULL || outputStructure == NULL)
    {
         DBG((CVR_ERR, MOD_SRV, "Invalid Parameters: msg = %p , outputStructure = %p ", msg, outputStructure));
         return SYSTEMUTIL_STATUS_INVALID_PARAMETER;
    }

    status = IPCUtil_AllocateMessage(msg, outputSize + sizeof(uint32_t), 0);
    if (status != MEMMAN_API_STATUS_OK)
    {
        DBG((CVR_ERR, MOD_SRV,"serializeOutput: IPC message allocation failed. size %d status = %d",(outputSize + sizeof(uint32_t)), status));

    }
    *(msg->msg_id) = msgID;

    status = IPCUtil_SerializeUint32(msg, CLIENT_ERROR_OK);
    status = IPCUtil_SerializeData(msg, (uint8_t *)outputStructure, outputSize);



    if (status != SERIALIZE_OK)
    {
        DBG((CVR_ERR, MOD_SRV, "Serialize Failure\n"));
        status = SYSTEMUTIL_STATUS_FAILED;
    }
    else
    {
         status = SYSTEMUTIL_STATUS_OK;
    }
    return status;
}


static SYSTEM_STATUS DavinciService_getClientIDFromServer(uint8_t *payload, uint32_t payloadSize, IPCUtil_Message *msg)
{
    GFX_IPC_FN_TYPE_GET_CLIENTID input = {0};
    GFX_IPC_FN_TYPE_GET_CLIENTID_RETURN output = {0};
    GFXIPCServerConnectionNode *connection = NULL;
    int32_t lockStatus = CLIENT_ERROR_UNKNOWN;
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_FAILED;
    int32_t clientHandle = 0;

    DBG((CVR_API, MOD_SRV, "DavinciService_getClientIDFromServer Entry"));
    lockStatus  = daVinciGLOB_Lock( LGClientID );
    if (lockStatus  != CLIENT_ERROR_OK)
    {
        DBG((CVR_ERR, MOD_SRV, "DavinciService_getClientIDFromServer: daVinciGLOB_Lock failed. status = %d", lockStatus));
        output.status = CLIENT_ERROR_UNKNOWN;
        goto exit;
    }
    if(payload == NULL || payloadSize < sizeof(GFX_IPC_FN_TYPE_GET_CLIENTID))
    {
        DBG((CVR_ERR, MOD_SRV, "Problem with message payload"));
        output.status = CLIENT_ERROR_UNKNOWN;
        goto exit;
    }
    IPCUtil_DeSerializeData(payload, (uint8_t *)&input, sizeof(GFX_IPC_FN_TYPE_GET_CLIENTID));

    clientHandle = input.clientHandle;

    /* If passed client handle is not valid create a new client handle */
    if(clientHandle == -1)
    {
        DavinciService_createClientHandle(&clientHandle);
    }
    connection = GFXIPCServer_getClientNode(clientHandle);  /* Check whether the handle passed by client is valid */
    if (connection == NULL)
    {
        DBG((CVR_ERR, MOD_SRV, "Invalid connection  wrong handle = %d ", input.clientHandle));
        output.status = CLIENT_ERROR_DOES_NOT_EXIST;
        goto exit;
    }
    connection->clientInstance = input.instanceVersion;
    connection->handle = input.IPCClientHandle;

    output.clientID = connection->clientID;
    output.status = CLIENT_ERROR_OK;
    exit:
    status= serializeOutput(GFX_IPC_MSG_ID_GET_UNIQUE_CLIENT_ID, msg, &output, sizeof(GFX_IPC_FN_TYPE_GET_CLIENTID_RETURN));
    if (lockStatus  == CLIENT_ERROR_OK)
    {
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_SRV, "DavinciService_getClientIDFromServer Exit status - %d", output.status));
    return status;
}

static SYSTEM_STATUS DavinciService_GFXAllocateContiguousMemory(uint8_t *payload, uint32_t payloadSize, IPCUtil_Message *msg)
{
    GFX_IPC_FN_TYPE_ALLOCATE input = {0};
    GFX_IPC_FN_TYPE_ALLOCATE_RETURN output = {0};
    int32_t lockStatus = CLIENT_ERROR_UNKNOWN;
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_FAILED;

    DBG((CVR_API, MOD_SRV, "services_AllocateContiguousMemory Entry"));
    lockStatus  = daVinciGLOB_Lock( LGClientID );
    if (lockStatus  != CLIENT_ERROR_OK)
    {
        DBG((CVR_ERR, MOD_SRV, "DavinciService_GFXAllocateContiguousMemory: daVinciGLOB_Lock failed. status = %d", lockStatus));
        output.status = CLIENT_ERROR_UNKNOWN;
        goto exit;
    }
    if(payload == NULL || payloadSize < sizeof(GFX_IPC_FN_TYPE_ALLOCATE))
    {
        DBG((CVR_ERR, MOD_SRV, "Wrong Payload size is %d", payloadSize));
        output.status = CLIENT_ERROR_BAD_PARAM;
        goto exit;
    }
    IPCUtil_DeSerializeData(payload, (uint8_t *)&input, sizeof(GFX_IPC_FN_TYPE_ALLOCATE));
    output.status = GFXIPCServer_allocate(input.clientID, input.size, &output.regionID, &output.cmdDeviceInstance);

    exit:
    status= serializeOutput(GFX_IPC_MSG_ID_ALLOCATE_CONTIGUOUS_MEMORY, msg, &output, sizeof(GFX_IPC_FN_TYPE_ALLOCATE_RETURN));
    if (lockStatus  == CLIENT_ERROR_OK)
    {
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_SRV, "services_AllocateContiguousMemory Exit status - %d", output.status));
    return status;

}

static SYSTEM_STATUS DavinciService_GFXDellocateContiguousMemory(uint8_t *payload, uint32_t payloadSize, IPCUtil_Message *msg)
{
    GFX_IPC_FN_TYPE_FREE_CONTIG_MEM input = {0};
    GFX_IPC_FN_TYPE_FREE_CONTIG_MEM_RETURN output = {0};
    int32_t lockStatus = CLIENT_ERROR_UNKNOWN;
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_FAILED;

    DBG((CVR_API, MOD_SRV, "DavinciService_GFXDellocateContiguousMemory Entry"));

    lockStatus  = daVinciGLOB_Lock( LGClientID );
    if (lockStatus  != CLIENT_ERROR_OK)
    {
        DBG((CVR_ERR, MOD_SRV, "DavinciService_GFXDellocateContiguousMemory: daVinciGLOB_Lock failed. status = %d", lockStatus));
        output.status = CLIENT_ERROR_UNKNOWN;
        goto exit;
    }
    if(payload == NULL || payloadSize < sizeof(GFX_IPC_FN_TYPE_ALLOCATE))
    {
        DBG((CVR_ERR, MOD_SRV, "Wrong Payload size is %d", payloadSize));
        output.status = CLIENT_ERROR_BAD_PARAM;
        goto exit;
    }
    IPCUtil_DeSerializeData(payload, (uint8_t *)&input, sizeof(GFX_IPC_FN_TYPE_FREE_CONTIG_MEM));
    output.status = GFXIPCServer_free(input.clientID, input.regionID);

    exit:
    status = serializeOutput(GFX_IPC_MSG_ID_ALLOCATE_CONTIGUOUS_MEMORY, msg, &output, sizeof(GFX_IPC_FN_TYPE_FREE_CONTIG_MEM_RETURN));
    if (lockStatus  == CLIENT_ERROR_OK)
    {
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_SRV, "DavinciService_GFXDellocateContiguousMemory Exit status - %d", output.status));
    return status;

}

static SYSTEM_STATUS DavinciService_createContext(uint8_t *payload, uint32_t payloadSize, IPCUtil_Message *msg)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_FAILED;
    GFX_IPC_FN_TYPE_CEATE_CONTEXT input = {0};
    GFX_IPC_FN_TYPE_CEATE_CONTEXT_RETURN output = {0};
    ServerGraphicsContextParams params = {{0}};
    int32_t lockStatus = CLIENT_ERROR_UNKNOWN;

    DBG((CVR_API, MOD_SRV, "DavinciService_createContext Entry"));
    lockStatus  = daVinciGLOB_Lock( LGClientID );
    if (lockStatus  != CLIENT_ERROR_OK)
    {
        DBG((CVR_ERR, MOD_SRV, "DavinciService_createContext: daVinciGLOB_Lock failed. status = %d", lockStatus));
        output.status = CLIENT_ERROR_UNKNOWN;
        goto exit;
    }

    if(payload == NULL || payloadSize < sizeof(GFX_IPC_FN_TYPE_CEATE_CONTEXT))
    {
        DBG((CVR_ERR, MOD_SRV, "Problem with message payload - payloadSize:%d, size", payloadSize, sizeof(GFX_IPC_FN_TYPE_CEATE_CONTEXT)));
        output.status = CLIENT_ERROR_UNKNOWN;
        goto exit;
    }
    IPCUtil_DeSerializeData(payload, (uint8_t *)&input, sizeof(GFX_IPC_FN_TYPE_CEATE_CONTEXT));
    params.area = input.area;
    params.pixelFormat = input.preferredPixelFormat;
    params.zOrder = input.zOrder;

    status = GFXIPCServer_createContext(input.clientID,&params, &output);
    output.status = status;
    exit:
    status=  serializeOutput(GFX_IPC_MSG_ID_CREATE_CONTEXT, msg, &output, sizeof(GFX_IPC_FN_TYPE_CEATE_CONTEXT_RETURN));
    if (lockStatus  == CLIENT_ERROR_OK)
    {
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_SRV, "DavinciService_createContext Exit status - %d", output.status));
    return status;
}
#ifdef GRAPHICS_OTT_APPS_DEVICE_SHARING_ENABLED
static SYSTEM_STATUS DavinciService_CloseGFXCDIDevices(uint8_t *payload,
                                                        uint32_t payloadSize,
                                                        IPCUtil_Message *msg)
{
    SYSTEM_STATUS status = OK;
    GFX_IPC_FN_TYPE_GFX_CDI_DEVICE_CLOSE input = {0};
    GFX_IPC_FN_TYPE_GFX_CDI_DEVICE_CLOSE_RETURN output = {0};
    int32_t lockStatus = CLIENT_ERROR_UNKNOWN;

    DBG((CVR_API, MOD_SRV, "DavinciService_CloseGFXCDIDevices Entry"));
    DBG((CVR_MJR, MOD_APPS, "DavinciService_CloseGFXCDIDevices IN"));

    lockStatus  = daVinciGLOB_Lock( LGClientID );
    if (lockStatus  != CLIENT_ERROR_OK)
    {
        DBG((CVR_ERR, MOD_SRV, "DavinciService_CloseGFXCDIDevices: daVinciGLOB_Lock failed. status = %d", lockStatus));
        DBG((CVR_MJR, MOD_APPS, "DavinciService_CloseGFXCDIDevices: daVinciGLOB_Lock failed. status = %d OUT",lockStatus));
        output.status = CLIENT_ERROR_UNKNOWN;
        goto exit;
    }

    if(payload == NULL || payloadSize < sizeof(GFX_IPC_FN_TYPE_GFX_CDI_DEVICE_CLOSE))
    {
        DBG((CVR_ERR, MOD_SRV, "Problem with message payload"));
        DBG((CVR_MJR, MOD_APPS, "Problem with message payload OUT"));
        output.status = CLIENT_ERROR_UNKNOWN;
        goto exit;
    }
    /* Close CDI deivces initiated by application. This should be the app switch
     * from EPGAPP to Thirdparty. On further reopen it should be known that it is
     * EPGAPP relaunch case. So reset the boot_case flag
     */
    boot_case = FALSE;

    IPCUtil_DeSerializeData(payload, (uint8_t *)&input, sizeof(GFX_IPC_FN_TYPE_GFX_CDI_DEVICE_CLOSE));

    CDISetskipxEGLStreamDeviceTerminateStatus(((GFX_CDI_DEVICES_SKIP_CLOSE_EGL & input.skipDeviceCloseType) > 0) ? TRUE : FALSE);

    DBG((CVR_API, MOD_SRV, "Initiating Graphics related CDI device closure.!! skipDeviceCloseType 0X%X\n", input.skipDeviceCloseType));
    CDIGraphicsDevices_DeInit();
    CDISetskipxEGLStreamDeviceTerminateStatus(FALSE);

    /* Check whether blender close is skipped */
    if ((input.skipDeviceCloseType & GFX_CDI_DEVICES_SKIP_CLOSE_BLENDER) == 0U)
    {
        /* This is required to release the blender device */
        DBG((CVR_API, MOD_SRV, "Notifying SHIM to close the Blender ....!! \n"));
        Notify_GFX_Device_Release_ToSHIM();
    }

    /* Check whether Contig memory release is skipped */
    if (((input.skipDeviceCloseType & GFX_CDI_DEVICES_SKIP_CLOSE_CONTIG_MEMORY) == 0U) && (CLIENT_ControlNdsGFXClients() == TRUE))
    {
    /*  This(CLIENT_ControlNdsGFXClients) feature expects contigmemory
        to be relased and reacquired. Currently it is applicable on
        transition to OTT only same can be used in other use cases in future.
    */
        /*Freeze Graphics Refresh*/
        daVinci3_OnscreenLock(LGClientID, 0);
        /*clear Canvas cache Partition*/
        daVinci3_PurgeAllCanvasCache(LGClientID);
        /* CMM Release Dynamic contig Partition*/
        daVinci3_ReleaseDynamicCMMPartition(LGClientID);
#ifdef GRAPHICS_IFRAME_CACHE_USED
        /* CMM Release Iframe cache Partition*/
        daVinci3_ReleaseIframeCachePartition(LGClientID);
#endif
        /* close contig device*/
        CDIGraphicsCloseContigMemoryDevice();
    }
    output.status = status;
    exit:
    status=  serializeOutput(GFX_IPC_MSG_ID_CLOSE_GFX_CDI_DEVICES, msg, &output, sizeof(GFX_IPC_FN_TYPE_GFX_CDI_DEVICE_CLOSE_RETURN));
    if (lockStatus  == CLIENT_ERROR_OK)
    {
        daVinciGLOB_Unlock();
    }

    DBG((CVR_MJR, MOD_APPS, "DavinciService_CloseGFXCDIDevices status - %d OUT",output.status));
    DBG((CVR_API, MOD_SRV, "DavinciService_CloseGFXCDIDevices Exit status - %d", output.status));

    return status;
}

static SYSTEM_STATUS DavinciService_ReopenGFXCDIDevices(uint8_t *payload, uint32_t payloadSize, IPCUtil_Message *msg)
{
    SYSTEM_STATUS status = NOT_OK;
    GFX_IPC_FN_TYPE_GFX_CDI_DEVICE_OPEN input = {0};
    GFX_IPC_FN_TYPE_GFX_CDI_DEVICE_OPEN_RETURN output = {0};
    int32_t lockStatus = CLIENT_ERROR_UNKNOWN;

    DBG((CVR_API, MOD_SRV, "DavinciService_ReopenGFXCDIDevices Entry"));
    DBG((CVR_MJR, MOD_APPS, "DavinciService_ReopenGFXCDIDevices IN"));

    lockStatus  = daVinciGLOB_Lock( LGClientID );
    if (lockStatus  != CLIENT_ERROR_OK)
    {
        DBG((CVR_ERR, MOD_SRV, "DavinciService_ReopenGFXCDIDevices: daVinciGLOB_Lock failed. status = %d", lockStatus));
        output.status = CLIENT_ERROR_UNKNOWN;
        goto exit;
    }

    IPCUtil_DeSerializeData(payload, (uint8_t *)&input, sizeof(GFX_IPC_FN_TYPE_GFX_CDI_DEVICE_OPEN));

    CDISetskipxEGLStreamDeviceTerminateStatus(input.skipxEGLStreamDeviceInit);
    if(boot_case != TRUE)
    {
        if(CLIENT_ControlNdsGFXClients() == TRUE)
        {
        /*  This(CLIENT_ControlNdsGFXClients) feature expects contigmemory
            to be relased and reacquired. Currently it is applicable on
            transition to OTT only same can be used in other use cases in future.
        */
            /*Open contig memory device*/
            status = CDIReopenGraphicsContigMemoryDevice();
            DBG((CVR_MJR, MOD_APPS, "CDIReopenGraphicsContigMemoryDevice = 0x%X\n", status));

            if(status == OK)
            {
                /*init Canvas cache partition + Request CMM
                to manage Graphics contig mem*/
                daVinci3_DynamicMemConfig(FALSE);
                DBG((CVR_WRN, MOD_DAL, "CDIReopenGraphicsContigMemoryDevice = %X\n", status));
                /*Unfreeze Graphics Refresh*/
                daVinci3_OnscreenUnlock(LGClientID);
                DBG((CVR_API, MOD_SRV, "Reopen Graphics devices(contiguous memory)...status %X \n", status));
            }
        }
        DBG((CVR_API, MOD_SRV, "EPGAPP relaunch case ... Notify SHIM to open and configure Blender... \n"));
        Notify_GFX_Device_ReInit_ToSHIM();

        DBG((CVR_API, MOD_SRV, "Reopen Graphics related devices... \n"));
        status = CDIGraphicsInitOnPowerSaveModeOff();
        DBG((CVR_API, MOD_SRV, "Reopen Graphics devices(blitter/viewport/surface)...status %X \n", status));

        DBG((CVR_MJR, MOD_APPS, "Reopen Graphics devices(blitter/viewport/surface)...status %X \n", status));
    }
    else
    {
        DBG((CVR_API, MOD_SRV, "DavinciService_ReopenGFXCDIDevices bootup  case \n"));
        status = OK;
    }
    CDISetskipxEGLStreamDeviceTerminateStatus(FALSE);
    output.status = status;
    exit:
    status=  serializeOutput(GFX_IPC_MSG_ID_OPEN_GFX_CDI_DEVICES, msg, &output, sizeof(GFX_IPC_FN_TYPE_GFX_CDI_DEVICE_OPEN_RETURN));
    if (lockStatus  == CLIENT_ERROR_OK)
    {
        daVinciGLOB_Unlock();
    }

    DBG((CVR_MJR, MOD_APPS, "DavinciService_ReopenGFXCDIDevices status - %d OUT", output.status));
    DBG((CVR_API, MOD_SRV, "DavinciService_ReopenGFXCDIDevices Exit status - %d", output.status));

    return status;
}
#endif //GRAPHICS_OTT_APPS_DEVICE_SHARING_ENABLED
static SYSTEM_STATUS DavinciService_destroyContext(uint8_t *payload, uint32_t payloadSize, IPCUtil_Message *msg)
{
    GFX_IPC_FN_TYPE_FREE_CONTIG_MEM input = {0};
    GFX_IPC_FN_TYPE_FREE_CONTIG_MEM_RETURN output = {0};
    int32_t lockStatus = CLIENT_ERROR_UNKNOWN;
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_FAILED;

    DBG((CVR_API, MOD_SRV, "DavinciService_destroyContext Entry"));
    lockStatus  = daVinciGLOB_Lock( LGClientID );
    if (lockStatus  != CLIENT_ERROR_OK)
    {
        DBG((CVR_ERR, MOD_SRV, "DavinciService_destroyContext: daVinciGLOB_Lock failed. status = %d", lockStatus));
        output.status = CLIENT_ERROR_UNKNOWN;
        goto exit;
    }
    if(payload == NULL || payloadSize < sizeof(GFX_IPC_FN_TYPE_FREE_CONTIG_MEM))
    {
        DBG((CVR_ERR, MOD_SRV, "Problem with message payload"));
        output.status = CLIENT_ERROR_UNKNOWN;
        goto exit;
    }
    IPCUtil_DeSerializeData(payload, (uint8_t *)&input, sizeof(GFX_IPC_FN_TYPE_FREE_CONTIG_MEM));

    output.status = GFXIPCServer_destroyContext(input.clientID, input.regionID);
    exit:
    status= serializeOutput(GFX_IPC_MSG_ID_DESTROY_CONTEXT, msg, &output, sizeof(GFX_IPC_FN_TYPE_DESTROY_CONTEXT_RETURN));
    if (lockStatus  == CLIENT_ERROR_OK)
    {
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_SRV, "DavinciService_destroyContext Exit status - %d", output.status));
    return status;
}

SYSTEM_STATUS DavinciService_blit(uint8_t *payload, uint32_t payloadSize)
{
    GFX_IPC_FN_TYPE_BLIT input = {0};
    int32_t status = CLIENT_ERROR_UNKNOWN;
    BlitterOp *blitoperation = NULL;


    if (payload == NULL)
    {
        DBG((CVR_ERR, MOD_SRV, "Wrong Payload size is %d", payloadSize));
        status = CLIENT_ERROR_BAD_PARAM;
        goto exit;
    }

    payload = (uint8_t *)IPCUtil_DeSerializeData(payload, (uint8_t *)&input, sizeof(GFX_IPC_FN_TYPE_BLIT));



    DBG((CVR_FRQ, MOD_SRV, "Number of ops= %d, client id = %d\n", input.numOps, input.clientID));
	/* Use the payload directly instead of creating one more local copy , this
	avoids copying of 100's of bytes */
    blitoperation = payload;

    DBG((CVR_FRQ, MOD_SRV, "Op type [%d]\n", blitoperation->opType));
    if (blitoperation->opType == BLITTER_OP_TYPE_FILL) {

        DBG((CVR_FRQ, MOD_SRV,"color_argb [0x%x]\n", blitoperation->op.fill.color_argb));
        DBG((CVR_FRQ, MOD_SRV,"dest.x [%d]\n", blitoperation->op.fill.destArea.x));
        DBG((CVR_FRQ, MOD_SRV,"dest.y [%d]\n", blitoperation->op.fill.destArea.y));
        DBG((CVR_FRQ, MOD_SRV,"dest.w [%d]\n", blitoperation->op.fill.destArea.width));
        DBG((CVR_FRQ, MOD_SRV,"dest.h [%d]\n", blitoperation->op.fill.destArea.height));


        DBG((CVR_FRQ, MOD_SRV,"dest.width [%d]\n", blitoperation->op.fill.dest.width));
        DBG((CVR_FRQ, MOD_SRV,"dest.height [%d]\n", blitoperation->op.fill.dest.height));
        DBG((CVR_FRQ, MOD_SRV,"dest.stride [%d]\n", blitoperation->op.fill.dest.stride));
        DBG((CVR_FRQ, MOD_SRV,"dest.pointer [0x%x]\n", blitoperation->op.fill.dest.pointer));
        DBG((CVR_FRQ, MOD_SRV,"dest.pf [%d]\n", blitoperation->op.fill.dest.pixelFormat));
         DBG((CVR_FRQ, MOD_SRV,"dest.offset [%d]\n", blitoperation->op.shade.dest.reserved1));
    } else if (blitoperation->opType == BLITTER_OP_TYPE_SHADE) {
        DBG((CVR_FRQ, MOD_SRV,"color_argb [0x%x]\n", blitoperation->op.shade.color_argb));
        DBG((CVR_FRQ, MOD_SRV,"dest.x [%d]\n", blitoperation->op.shade.destArea.x));
        DBG((CVR_FRQ, MOD_SRV,"dest.y [%d]\n", blitoperation->op.shade.destArea.y));
        DBG((CVR_FRQ, MOD_SRV,"dest.w [%d]\n", blitoperation->op.shade.destArea.width));
        DBG((CVR_FRQ, MOD_SRV,"dest.h [%d]\n", blitoperation->op.shade.destArea.height));


        DBG((CVR_FRQ, MOD_SRV,"dest.width [%d]\n", blitoperation->op.shade.dest.width));
        DBG((CVR_FRQ, MOD_SRV,"dest.height [%d]\n", blitoperation->op.shade.dest.height));
        DBG((CVR_FRQ, MOD_SRV,"dest.stride [%d]\n", blitoperation->op.shade.dest.stride));
        DBG((CVR_FRQ, MOD_SRV,"dest.pointer [0x%x]\n", blitoperation->op.shade.dest.pointer));
        DBG((CVR_FRQ, MOD_SRV,"dest.pf [%d]\n", blitoperation->op.shade.dest.pixelFormat));
        DBG((CVR_FRQ, MOD_SRV,"dest.offset [%d]\n", blitoperation->op.shade.dest.reserved1));
    }
    status = GFXIPCServer_blit(input.clientID, blitoperation, input.numOps);


    exit:
    DBG((CVR_FRQ, MOD_SRV, "DavinciService_blit Exit status - %d", status));
    return status;
}

static SYSTEM_STATUS DavinciService_RefreshLock(uint8_t *payload, uint32_t payloadSize, IPCUtil_Message *msg)
{
    GFX_IPC_FN_TYPE_REFRESH_LOCK input = {0};
    GFX_IPC_FN_TYPE_REFRESH_LOCK_RETURN output = {0};

    if(payload == NULL || payloadSize < sizeof(GFX_IPC_FN_TYPE_REFRESH_LOCK))
    {
        DBG((CVR_ERR, MOD_SRV, "Problem with message payload"));
        output.status = CLIENT_ERROR_UNKNOWN;
        goto exit;
    }
    IPCUtil_DeSerializeData(payload, (uint8_t *)&input, sizeof(GFX_IPC_FN_TYPE_REFRESH_LOCK));
    output.status = cdi_refreshLock(0);
    DBG((CVR_FRQ, MOD_SRV, "## DavinciService_RefreshLock status = %d\n",output.status ));
    exit:
    return serializeOutput(GFX_IPC_MSG_ID_REFRESH_LOCK, msg, &output, sizeof(GFX_IPC_FN_TYPE_REFRESH_LOCK_RETURN));
}

static SYSTEM_STATUS DavinciService_RefreshUnlock(uint8_t *payload, uint32_t payloadSize, IPCUtil_Message *msg)
{
    GFX_IPC_FN_TYPE_REFRESH_UNLOCK input = {0};
    GFX_IPC_FN_TYPE_REFRESH_UNLOCK_RETURN output = {0};
    DavinciRect rect = {0};

    if(payload == NULL || payloadSize < sizeof(GFX_IPC_FN_TYPE_REFRESH_UNLOCK))
    {
        DBG((CVR_ERR, MOD_SRV, "Problem with message payload"));
        output.status = CLIENT_ERROR_UNKNOWN;
        goto exit;
    }
    IPCUtil_DeSerializeData(payload, (uint8_t *)&input, sizeof(GFX_IPC_FN_TYPE_REFRESH_UNLOCK));

    rect.x= input.updatedArea.x;
    rect.y = input.updatedArea.y;
    rect.width = input.updatedArea.width;
    rect.height = input.updatedArea.height;

    CDI_Update_DirtyRect(rect);
    surface_setOnscreenDirtyStatus(TRUE);
    output.status = cdi_refreshUnLock();
    DBG((CVR_FRQ, MOD_SRV, "## DavinciService_RefreshUnlock status = %d\n",output.status ));

    exit:
    return serializeOutput(GFX_IPC_MSG_ID_REFRESH_UNLOCK, msg, &output, sizeof(GFX_IPC_FN_TYPE_REFRESH_UNLOCK_RETURN));
}
static SYSTEM_STATUS DavinciService_updateVideoPlaneEnableStatus(uint8_t *payload, uint32_t payloadSize, IPCUtil_Message *msg)
{
    GFX_IPC_FN_TYPE_UPDATE_VIDEO_PLANE_STATUS input = {0};
    GFX_IPC_FN_TYPE_RETURN output = {0};
    int32_t lockStatus = CLIENT_ERROR_UNKNOWN;
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_FAILED;
    STATUS gfxStatus = ERR_DAVINCI_OK;

    DBG((CVR_API, MOD_SRV, "DavinciService_updateVideoPlaneEnableStatus Entry"));
    lockStatus  = daVinciGLOB_Lock( LGClientID );
    if (lockStatus  != CLIENT_ERROR_OK)
    {
        DBG((CVR_ERR, MOD_SRV, "DavinciService_updateVideoPlaneEnableStatus: daVinciGLOB_Lock failed. status = %d", lockStatus));
        output.status = CLIENT_ERROR_UNKNOWN;
        goto exit;
    }

    if(payload == NULL || payloadSize < sizeof(GFX_IPC_FN_TYPE_UPDATE_VIDEO_PLANE_STATUS))
    {
        DBG((CVR_ERR, MOD_SRV, "Problem with message payload"));
        output.status = CLIENT_ERROR_UNKNOWN;
        goto exit;
    }
    IPCUtil_DeSerializeData(payload, (uint8_t *)&input, sizeof(GFX_IPC_FN_TYPE_UPDATE_VIDEO_PLANE_STATUS));

    gfxStatus = APIDavinci_NotifyVideoPlaneStatus(input.isVideoPlaneEnabled);;
    if(gfxStatus != ERR_DAVINCI_OK)
    {
        status = SYSTEMUTIL_STATUS_FAILED;
        output.status = CLIENT_ERROR_UNKNOWN;
    }
    else
    {
        status = SYSTEMUTIL_STATUS_OK;
        output.status = CLIENT_ERROR_OK;
    }
    DBG((CVR_FRQ, MOD_SRV, "DavinciService_updateVideoPlaneEnableStatus status = %d  isVideoPlaneEnabled %d\n",output.status, input.isVideoPlaneEnabled));

    exit:
    status = serializeOutput(GFX_IPC_MSG_ID_UPDATE_VIDEO_PLANE_STATUS, msg, &output, sizeof(GFX_IPC_FN_TYPE_RETURN));
    if (lockStatus  == CLIENT_ERROR_OK)
    {
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_SRV, "DavinciService_updateVideoPlaneEnableStatus Exit status - %d", output.status));
    return status;
}

static SYSTEM_STATUS DavinciService_updateIOVideoWindows(uint8_t *payload, uint32_t payloadSize, IPCUtil_Message *msg)
{
    GFX_IPC_FN_TYPE_UPDATE_IO_VIDEO_WINDOWS input = {0};
    GFX_IPC_FN_TYPE_RETURN output = {0};
    int32_t lockStatus = CLIENT_ERROR_UNKNOWN;
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_FAILED;
    STATUS gfxStatus = ERR_DAVINCI_OK;

    DBG((CVR_API, MOD_SRV, "DavinciService_updateIOVideoWindows Entry"));
    lockStatus  = daVinciGLOB_Lock( LGClientID );
    if (lockStatus  != CLIENT_ERROR_OK)
    {
        DBG((CVR_ERR, MOD_SRV, "DavinciService_updateIOVideoWindows: daVinciGLOB_Lock failed. status = %d", lockStatus));
        output.status = CLIENT_ERROR_UNKNOWN;
        goto exit;
    }
    if(payload == NULL || payloadSize < sizeof(GFX_IPC_FN_TYPE_UPDATE_IO_VIDEO_WINDOWS))
    {
        DBG((CVR_ERR, MOD_SRV, "Problem with message payload"));
        output.status = CLIENT_ERROR_UNKNOWN;
        goto exit;
    }
    IPCUtil_DeSerializeData(payload, (uint8_t *)&input, sizeof(GFX_IPC_FN_TYPE_UPDATE_IO_VIDEO_WINDOWS));

    gfxStatus = APIDavinci_NotifyOutputVideoWindowParams(input.outputVideoWindowArea.x,
                                                        input.outputVideoWindowArea.y,
                                                        input.outputVideoWindowArea.width,
                                                        input.outputVideoWindowArea.height);
    if(gfxStatus != ERR_DAVINCI_OK)
    {
        status = SYSTEMUTIL_STATUS_FAILED;
        output.status = CLIENT_ERROR_UNKNOWN;
    }
    else
    {
        status = SYSTEMUTIL_STATUS_OK;
        output.status = CLIENT_ERROR_OK;
    }
    DBG((CVR_FRQ, MOD_SRV, "DavinciService_updateIOVideoWindows status = %d outputVideoWindowArea[%d %d %d %d]\n",output.status,
			                                                                                                    input.outputVideoWindowArea.x,
			                                                                                                    input.outputVideoWindowArea.y,
			                                                                                                    input.outputVideoWindowArea.width,
			                                                                                                    input.outputVideoWindowArea.height));

    exit:
    status = serializeOutput(GFX_IPC_MSG_ID_UPDATE_IO_VIDEO_WINDOWS, msg, &output, sizeof(GFX_IPC_FN_TYPE_RETURN));
    if (lockStatus  == CLIENT_ERROR_OK)
    {
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_SRV, "DavinciService_updateIOVideoWindows Exit status - %d", output.status));
    return status;
}

static SYSTEM_STATUS DavinciService_freezeOSD(uint8_t *payload, uint32_t payloadSize, IPCUtil_Message *msg)
{
    GFX_IPC_FN_TYPE_FREEZE_OSD input = {0};
    GFX_IPC_FN_TYPE_FREEZE_OSD_RETURN output = {0};
    int32_t lockStatus = CLIENT_ERROR_UNKNOWN;
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_FAILED;

    DBG((CVR_API, MOD_SRV, "DavinciService_freezeOSD Entry"));
    lockStatus  = daVinciGLOB_Lock( LGClientID );
    if (lockStatus  != CLIENT_ERROR_OK)
    {
        DBG((CVR_ERR, MOD_SRV, "DavinciService_freezeOSD: daVinciGLOB_Lock failed. status = %d", lockStatus));
        output.status = CLIENT_ERROR_UNKNOWN;
        goto exit;
    }

    if(payload == NULL || payloadSize < sizeof(GFX_IPC_FN_TYPE_FREEZE_OSD))
    {
        DBG((CVR_ERR, MOD_SRV, "Problem with message payload"));
        output.status = CLIENT_ERROR_UNKNOWN;
        goto exit;
    }
    IPCUtil_DeSerializeData(payload, (uint8_t *)&input, sizeof(GFX_IPC_FN_TYPE_FREEZE_OSD));
    output.status = GFXIPCServer_freezeOSD(input.clientID);

    exit:
    status = serializeOutput(GFX_IPC_MSG_ID_FREEZE_OSD, msg, &output, sizeof(GFX_IPC_FN_TYPE_FREEZE_OSD_RETURN));
    if (lockStatus  == CLIENT_ERROR_OK)
    {
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_SRV, "## DavinciService_freezeOSD status = %d\n",output.status ));
    return status;

}

static SYSTEM_STATUS DavinciService_unfreezeOSD(uint8_t *payload, uint32_t payloadSize, IPCUtil_Message *msg)
{
    GFX_IPC_FN_TYPE_UNFREEZE_OSD input = {0};
    GFX_IPC_FN_TYPE_UNFREEZE_OSD_RETURN output = {0};
    int32_t lockStatus = CLIENT_ERROR_UNKNOWN;
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_FAILED;

    DBG((CVR_API, MOD_SRV, "DavinciService_unfreezeOSD Entry"));
    lockStatus  = daVinciGLOB_Lock( LGClientID );
    if (lockStatus  != CLIENT_ERROR_OK)
    {
        DBG((CVR_ERR, MOD_SRV, "DavinciService_unfreezeOSD: daVinciGLOB_Lock failed. status = %d", lockStatus));
        output.status = CLIENT_ERROR_UNKNOWN;
        goto exit;
    }
    if(payload == NULL || payloadSize < sizeof(GFX_IPC_FN_TYPE_UNFREEZE_OSD))
    {
        DBG((CVR_ERR, MOD_SRV, "Problem with message payload"));
        output.status = CLIENT_ERROR_UNKNOWN;
        goto exit;
    }
    IPCUtil_DeSerializeData(payload, (uint8_t *)&input, sizeof(GFX_IPC_FN_TYPE_UNFREEZE_OSD));

    output.status = GFXIPCServer_unfreezeOSD(input.clientID, input.updatedArea);

    exit:
    status = serializeOutput(GFX_IPC_MSG_ID_UNFREEZE_OSD, msg, &output, sizeof(GFX_IPC_FN_TYPE_UNFREEZE_OSD_RETURN));
    if (lockStatus  == CLIENT_ERROR_OK)
    {
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_SRV, "## DavinciService_unfreezeOSD status = %d\n",output.status ));
    return status;
}

static SYSTEM_STATUS DavinciService_TriggerRefresh(uint8_t *payload, uint32_t payloadSize, IPCUtil_Message *msg)
{
    GFX_IPC_FN_TYPE_REFRESH_TRIGGER input = {0};
    GFX_IPC_FN_TYPE_REFRESH_TRIGGER_RETURN output = {0};
    int32_t lockStatus = CLIENT_ERROR_UNKNOWN;
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_FAILED;

    DBG((CVR_API, MOD_SRV, "DavinciService_TriggerRefresh Entry"));

    lockStatus  = daVinciGLOB_Lock( LGClientID );
    if (lockStatus  != CLIENT_ERROR_OK)
    {
        DBG((CVR_ERR, MOD_SRV, "DavinciService_TriggerRefresh: daVinciGLOB_Lock failed. status = %d", lockStatus));
        output.status = CLIENT_ERROR_UNKNOWN;
        goto exit;
    }
    if(payload == NULL || payloadSize < sizeof(GFX_IPC_FN_TYPE_REFRESH_TRIGGER))
    {
        DBG((CVR_ERR, MOD_SRV, "Problem with message payload"));
        output.status = CLIENT_ERROR_UNKNOWN;
        goto exit;
    }
    output.status = GFXIPCServer_sendRefreshEvent();
    exit:
    status = serializeOutput(GFX_IPC_MSG_ID_TRIGGER_REFRESH, msg, &output, sizeof(GFX_IPC_FN_TYPE_REFRESH_TRIGGER_RETURN));
    if (lockStatus  == CLIENT_ERROR_OK)
    {
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_SRV, "## DavinciService_TriggerRefresh output.status = %d status = %d\n",output.status , status));

    return status;
}
static SYSTEM_STATUS DavinciService_invalidate(uint8_t *payload, uint32_t payloadSize, IPCUtil_Message *msg)
{
    GFX_IPC_FN_TYPE_INVALIDATE input = {0};
    GFX_IPC_FN_TYPE_INVALIDATE_RETURN output = {0};
    DavinciRect rect = {0};
    int32_t lockStatus = CLIENT_ERROR_UNKNOWN;
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_FAILED;

    DBG((CVR_API, MOD_SRV, "DavinciService_invalidate Entry"));
    lockStatus  = daVinciGLOB_Lock( LGClientID );
    if (lockStatus  != CLIENT_ERROR_OK)
    {
        DBG((CVR_ERR, MOD_SRV, "DavinciService_invalidate: daVinciGLOB_Lock failed. status = %d", lockStatus));
        output.status = CLIENT_ERROR_UNKNOWN;
        goto exit;
    }

    if(payload == NULL || payloadSize < sizeof(GFX_IPC_FN_TYPE_INVALIDATE))
    {
        DBG((CVR_ERR, MOD_SRV, "Problem with message payload"));
        output.status = CLIENT_ERROR_UNKNOWN;
        goto exit;
    }
    IPCUtil_DeSerializeData(payload, (uint8_t *)&input, sizeof(GFX_IPC_FN_TYPE_INVALIDATE));

    rect.x= input.updatedArea.x;
    rect.y = input.updatedArea.y;
    rect.width = input.updatedArea.width;
    rect.height = input.updatedArea.height;

    CDI_Update_DirtyRect(rect);
    output.status = CLIENT_ERROR_OK;

    DBG((CVR_FRQ, MOD_SRV, "DavinciService_invalidate status = %d area [x,y,w,h] = [%d %d %d %d] \n",output.status, rect.x, rect.y, rect.width, rect.height));

    exit:
    status = serializeOutput(GFX_IPC_MSG_ID_INVALIDATE, msg, &output, sizeof(GFX_IPC_FN_TYPE_INVALIDATE_RETURN));
    if (lockStatus  == CLIENT_ERROR_OK)
    {
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_SRV, "DavinciService_invalidate Exit status - %d", output.status));
    return status;
}



/*****************************************************************************************************************/

STATUS APIDavinci_RegisterInterfaceWithMWIPCServer(void)
{
    STATUS status = CLIENT_ERROR_OK;
    MW_INTERFACE_INFO IPCServerInfo = {0};

    memcpy(IPCServerInfo.intf_name, (uint8_t *)GRAPHICS_INTERFACE_NAME, strlen((char *)GRAPHICS_INTERFACE_NAME) + 1);

    IPCServerInfo.client_handler = DV3_InterfaceClientHandler;
    IPCServerInfo.event_listener = DV3_InterfaceEventListener;
    IPCServerInfo.req_handler = DV3_InterfaceRequestHandler;

    status = APIRegisterInterfaceWithIPCServer(&IPCServerInfo);
    if (status != CLIENT_ERROR_OK)
    {
        DBG((CVR_FTL, MOD_SRV, "Registering Davinci interfaces with MW IPC server failed. status = %d  interface name = %s \n",status,IPCServerInfo.intf_name ));
        status = ERR_DAVINCI_FAILED;
    }
    return status;
}

/* API to be used by AppManager */

STATUS DavinciService_createClientHandle(int32_t *key)
{
    STATUS status = ERR_DAVINCI_OK;
    GFXIPCServerConnectionNode *serverConnectionNode = NULL;

    status = createNewClient(key);
    if (status != ERR_DAVINCI_OK)
    {
        return status;
    }

    serverConnectionNode = GFXIPCServer_getClientNode(*key);
    status = createIPCConnectionForThisClient(*key, serverConnectionNode);
    if (status != ERR_DAVINCI_OK)
    {
        DBG((CVR_ERR, MOD_SRV, "DavinciService_createClientHandle: Failed status %d", status));
    }

    return status;
}

static SYSTEM_STATUS DavinciService_destroyClientFromServer(uint8_t *payload, uint32_t payloadSize, IPCUtil_Message *msg)
{
    GFX_IPC_FN_TYPE_DESTROY_CLIENT input = {0};
    GFX_IPC_FN_TYPE_DESTROY_CLIENT_RETURN output = {0};
    DavinciRect rect = {0};
    int32_t lockStatus = CLIENT_ERROR_UNKNOWN;
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_FAILED;

    DBG((CVR_API, MOD_SRV, "DavinciService_destroyClientFromServer Entry"));
    lockStatus  = daVinciGLOB_Lock( LGClientID );
    if (lockStatus  != CLIENT_ERROR_OK)
    {
        DBG((CVR_ERR, MOD_SRV, "DavinciService_destroyClientFromServer: daVinciGLOB_Lock failed. status = %d", lockStatus));
        output.status = CLIENT_ERROR_UNKNOWN;
        goto exit;
    }

    if(payload == NULL || payloadSize < sizeof(GFX_IPC_FN_TYPE_DESTROY_CLIENT))
    {
        DBG((CVR_ERR, MOD_SRV, "Problem with message payload"));
        output.status = CLIENT_ERROR_UNKNOWN;
        goto exit;
    }
    IPCUtil_DeSerializeData(payload, (uint8_t *)&input, sizeof(GFX_IPC_FN_TYPE_DESTROY_CLIENT));

    DavinciService_destroyClient(input.clientID, 0);
    output.status = CLIENT_ERROR_OK;

    DBG((CVR_FRQ, MOD_SRV, "DavinciService_destroyClientFromServer status = %d input.clientID = %d\n",output.status, input.clientID));

    exit:
    status = serializeOutput(GFX_IPC_MSG_ID_INVALIDATE, msg, &output, sizeof(GFX_IPC_FN_TYPE_INVALIDATE_RETURN));
    if (lockStatus  == CLIENT_ERROR_OK)
    {
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_SRV, "DavinciService_destroyClientFromServer  Exit status - %d", output.status));
    return status;
}

STATUS DavinciService_cleanUpOnCrash(int32_t clientHandle, void *planeHandle)
{
    STATUS status = ERR_DAVINCI_OK;
    DBG((CVR_MJR, MOD_SRV, "DavinciService_cleanUpOnCrash:Entry"));

#ifdef ENABLE_DV3_OPENGL_MULTI_PROC_MODE
    status = GFXIPCServer_DestroyWindow(clientHandle);
    if (status != OK)
    {
        DBG((CVR_MJR, MOD_SRV, "GFXIPCServer_DestroyWindow:Failed status[0x%X]", status));
    }

    status = GFXIPCServer_destroyPlane(clientHandle, planeHandle);
    if (status != OK)
    {
        DBG((CVR_MJR, MOD_SRV, "GFXIPCServer_destroyPlane:Failed status[0x%X]", status));
    }
#endif /* ENABLE_DV3_OPENGL_MULTI_PROC_MODE */

    status = DavinciService_destroyClient(clientHandle, TRUE);
    if (status != OK)
    {
        DBG((CVR_MJR, MOD_SRV, "DavinciService_destroyClient:Failed status[0x%X]", status));
    }

    DBG((CVR_MJR, MOD_SRV, "DavinciService_cleanUpOnCrash:Exit status %d",status));
    return status;
}

STATUS DavinciService_destroyClient(int32_t clientHandle, BOOLEAN isAbrupt)
{
    STATUS status = ERR_DAVINCI_OK;
    GFXIPCServerConnectionNode *serverConnectionNode = NULL;
    DBG((CVR_MJR, MOD_SRV, "DavinciService_destroyClient:Entry"));

    serverConnectionNode = GFXIPCServer_getClientNode(clientHandle);
    if (serverConnectionNode == NULL)
    {
        DBG((CVR_FTL, MOD_SRV, "Invalid  client id = %d",clientHandle));
        return ERR_DAVINCI_BADPARAM;
	}
    if (serverConnectionNode->isFreezed == TRUE)
    {
        status = daVinci2D_OnscreenUnLock();
        if ((status != ERR_DAVINCI_OK) && (status != ERR_DAVINCI_NO_ACTION))
        {
            DBG((CVR_ERR, MOD_SRV, "daVinci2D_OnscreenUnLock Failed %d", status));

        }
        serverConnectionNode->isFreezed = FALSE;
    }
    destroyTLServer(serverConnectionNode);
    status = deleteConnection(serverConnectionNode->handle);
    if (isAbrupt == TRUE)
    {
        DBG((CVR_MJR, MOD_SRV, "Abrupt Termination-Calling APIClientSelfDestroy. ClientInfo = %p",serverConnectionNode->connected_client_ipc_handle));

        /* ULive01732111:This is a temporary solution to destroy the ipc connection resources in case of webkit process crash. In proper solution IPC framework itself will destroy all the connection.
            Remove this once IPC team implements the proper solution. If not find alternate solution to get rid of the global variable */
        APIClientSelfDestroy(serverConnectionNode->connected_client_ipc_handle);  // TODO: Get rid of this global variable.
    }
	DBG((CVR_MJR, MOD_SRV, "DavinciService_destroyClient:Exit status %d",status));
    return status;
}


STATUS DavinciService_setClientVisibility(int32_t clientHandle, BOOLEAN visibility)
{
    STATUS status = ERR_DAVINCI_OK;
    ServerCMRegion *region = NULL;

    GFXIPCServerConnectionNode *serverConnectionNode = GFXIPCServer_getClientNode(clientHandle);
    if (serverConnectionNode == NULL)
    {
        DBG((CVR_FTL, MOD_SRV, "Invalid  client id = %d",clientHandle));
        return ERR_DAVINCI_BADPARAM;
    }

    serverConnectionNode->maximized = visibility;    /* Apply this while creating a new context */
    region = serverConnectionNode->regions;

    daVinci2D_OnscreenLock(0);

    while (region != NULL)
    {
        if (region->type == GFX_REGION_TYPE_CONTEXT)
        {
            DavinciPlane_SetVisibility(region->data.gc.planeID, visibility);
        }
        region = region->next;
    }

    daVinci2D_OnscreenUnLock();

    DBG((CVR_MJR, MOD_SRV, "Client = %d, visibility changed to %d",clientHandle, visibility));
    return status;
}

static SYSTEM_STATUS DavinciService_HDOSDFlip(uint8_t *payload, uint32_t payloadSize, IPCUtil_Message *msg)
{
    GFX_IPC_FN_TYPE_HDOSD_FLIP input = {0};
    GFX_IPC_FN_TYPE_HDOSD_FLIP_RETURN output = {0};
    int32_t lockStatus = CLIENT_ERROR_UNKNOWN;
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_FAILED;

    DBG((CVR_API, MOD_SRV, "DavinciService_HDOSDFlip Entry"));

    lockStatus  = daVinciGLOB_Lock( LGClientID );
    if (lockStatus  != CLIENT_ERROR_OK)
    {
        DBG((CVR_ERR, MOD_SRV, "DavinciService_HDOSDFlip: daVinciGLOB_Lock failed. status = %d", lockStatus));
        output.status = CLIENT_ERROR_UNKNOWN;
        goto exit;
    }
    if(payload == NULL || payloadSize < sizeof(GFX_IPC_FN_TYPE_HDOSD_FLIP))
    {
        DBG((CVR_ERR, MOD_SRV, "Problem with message payload"));
        output.status = CLIENT_ERROR_UNKNOWN;
        goto exit;
    }
	IPCUtil_DeSerializeData(payload, (uint8_t *)&input, sizeof(GFX_IPC_FN_TYPE_HDOSD_FLIP));
	DBG((CVR_API, MOD_SRV, "## DavinciService_HDOSDFlip input.enable =%d \n",input.enable));
    output.status = GFXIPCServer_HDOSDFlip(input.enable);
    exit:
    status = serializeOutput(GFX_IPC_MSG_ID_HDOSD_FLIP, msg, &output, sizeof(GFX_IPC_FN_TYPE_HDOSD_FLIP_RETURN));
    if (lockStatus  == CLIENT_ERROR_OK)
    {
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_SRV, "## DavinciService_HDOSDFlip output.status = %d status = %d\n",output.status , status));

    return status;
}

static SYSTEM_STATUS DavinciService_GetInputResolution(uint8_t *payload, uint32_t payloadSize, IPCUtil_Message *msg)
{
    GFX_IPC_FN_TYPE_GET_INPUT_RESOLUTION input = {0};
    GFX_IPC_FN_TYPE_GET_INPUT_RESOLUTION_RETURN output = {0};
    int32_t lockStatus = CLIENT_ERROR_UNKNOWN;
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_FAILED;

    DBG((CVR_API, MOD_SRV, "DavinciService_GetInputResolution Entry"));

    lockStatus  = daVinciGLOB_Lock( LGClientID );
    if (lockStatus  != CLIENT_ERROR_OK)
    {
        DBG((CVR_ERR, MOD_SRV, "DavinciService_GetInputResolution: daVinciGLOB_Lock failed. status = %d", lockStatus));
        goto exit;
    }
    if(payload == NULL || payloadSize < sizeof(GFX_IPC_FN_TYPE_GET_INPUT_RESOLUTION))
    {
        DBG((CVR_ERR, MOD_SRV, "Problem with message payload"));
        goto exit;
    }
    IPCUtil_DeSerializeData(payload, (uint8_t *)&input, sizeof(GFX_IPC_FN_TYPE_GET_INPUT_RESOLUTION));
    DBG((CVR_API, MOD_SRV, "## DavinciService_GetInputResolution input.enable =%d \n",input.clientID));

    output.resolution = getInputResolution();
    exit:
    status = serializeOutput(GFX_IPC_MSG_ID_GET_INPUT_RESOLUTION, msg, &output, sizeof(GFX_IPC_FN_TYPE_GET_INPUT_RESOLUTION_RETURN));
    if (lockStatus  == CLIENT_ERROR_OK)
    {
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_SRV, "## DavinciService_GetInputResolution output.resolution = %d status = %d\n",output.resolution , status));

    return status;
}

static SYSTEM_STATUS DavinciService_SetInputResolution(uint8_t *payload, uint32_t payloadSize, IPCUtil_Message *msg)
{
    GFX_IPC_FN_TYPE_SET_INPUT_RESOLUTION input = {0};
    GFX_IPC_FN_TYPE_SET_INPUT_RESOLUTION_RETURN output = {0};
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_FAILED;

    DBG((CVR_API, MOD_SRV, "DavinciService_SetInputResolution Entry"));

    if(payload == NULL || payloadSize < sizeof(GFX_IPC_FN_TYPE_SET_INPUT_RESOLUTION))
    {
        DBG((CVR_ERR, MOD_SRV, "Problem with message payload"));
        output.status = CLIENT_ERROR_BAD_PARAM;
        goto exit;
    }
    IPCUtil_DeSerializeData(payload, (uint8_t *)&input, sizeof(GFX_IPC_FN_TYPE_SET_INPUT_RESOLUTION));
    DBG((CVR_API, MOD_SRV, "## DavinciService_SetInputResolution input.resolution =%d \n",input.resolution));

    output.status = daVinci3_SetInputResolution(input.clientID, input.resolution);

    exit:
    status = serializeOutput(GFX_IPC_MSG_ID_SET_INPUT_RESOLUTION, msg, &output, sizeof(GFX_IPC_FN_TYPE_SET_INPUT_RESOLUTION_RETURN));
    DBG((CVR_API, MOD_SRV, "## DavinciService_SetInputResolution input.resolution = %d status = %d\n",input.resolution , status));

    return status;
}

#ifdef ENABLE_DV3_OPENGL_MULTI_PROC_MODE

SYSTEM_STATUS DavinciService_createPlane(uint8_t *payload, uint32_t payloadSize, IPCUtil_Message *msg)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_FAILED;
    GFX_IPC_FN_TYPE_CREATE_PLANE input = {0};
    GFX_IPC_FN_TYPE_CREATE_PLANE_RETURN output = {0};
    int32_t lockStatus = CLIENT_ERROR_UNKNOWN;

    DBG((CVR_API, MOD_SRV, "DavinciService_createPlane Entry"));
    lockStatus  = daVinciGLOB_Lock( LGClientID );
    if (lockStatus  != CLIENT_ERROR_OK)
    {
        DBG((CVR_ERR, MOD_SRV, "DavinciService_createPlane: daVinciGLOB_Lock failed. status = %d", lockStatus));
        output.status = CLIENT_ERROR_UNKNOWN;
        goto exit;
    }

    if(payload == NULL || payloadSize < sizeof(GFX_IPC_FN_TYPE_CREATE_PLANE))
    {
        DBG((CVR_ERR, MOD_SRV, "Problem with message payload - payloadSize:%d, size", payloadSize, sizeof(GFX_IPC_FN_TYPE_CREATE_PLANE)));
        output.status = CLIENT_ERROR_UNKNOWN;
        goto exit;
    }

    IPCUtil_DeSerializeData(payload, (uint8_t *)&input, sizeof(GFX_IPC_FN_TYPE_CREATE_PLANE));

    status = GFXIPCServer_createPlane(input,&output);
    output.status = status;

    exit:
    status = serializeOutput(GFX_IPC_MSG_ID_CREATE_PLANE, msg, &output, sizeof(GFX_IPC_FN_TYPE_CREATE_PLANE_RETURN));
    if (lockStatus  == CLIENT_ERROR_OK)
    {
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_SRV, "DavinciService_createPlane Exit status - %d", output.status));
    return status;
}


SYSTEM_STATUS DavinciService_destroyPlane(uint8_t *payload, uint32_t payloadSize, IPCUtil_Message *msg)
{
    GFX_IPC_FN_TYPE_DESTROY_PLANE input = {0};
    GFX_IPC_FN_TYPE_DESTROY_PLANE_RETURN output = {0};
    int32_t lockStatus = CLIENT_ERROR_UNKNOWN;
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_FAILED;

    DBG((CVR_API, MOD_SRV, "DavinciService_destroyPlane Entry"));
    lockStatus  = daVinciGLOB_Lock( LGClientID );
    if (lockStatus  != CLIENT_ERROR_OK)
    {
        DBG((CVR_ERR, MOD_SRV, "DavinciService_destroyPlane: daVinciGLOB_Lock failed. status = %d", lockStatus));
        output.status = CLIENT_ERROR_UNKNOWN;
        goto exit;
    }

    if(payload == NULL || payloadSize < sizeof(GFX_IPC_FN_TYPE_DESTROY_PLANE))
    {
        DBG((CVR_ERR, MOD_SRV, "Problem with message payload"));
        output.status = CLIENT_ERROR_UNKNOWN;
        goto exit;
    }

    IPCUtil_DeSerializeData(payload, (uint8_t *)&input, sizeof(GFX_IPC_FN_TYPE_DESTROY_PLANE));

    output.status = GFXIPCServer_destroyPlane(input.clientID, input.planeHandle);

    exit:
    status =  serializeOutput(GFX_IPC_MSG_ID_DESTROY_PLANE, msg, &output, sizeof(GFX_IPC_FN_TYPE_DESTROY_PLANE_RETURN));
    if (lockStatus  == CLIENT_ERROR_OK)
    {
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_SRV, "DavinciService_destroyPlane Exit status - %d", output.status));
    return status;
}


SYSTEM_STATUS DavinciService_setPlaneVisibility(uint8_t *payload, uint32_t payloadSize, IPCUtil_Message *msg)
{
    GFX_IPC_FN_TYPE_SET_PLANE_VISIBILITY input = {0};
    GFX_IPC_FN_TYPE_SET_PLANE_VISIBILITY_RETURN output = {0};
    int32_t lockStatus = CLIENT_ERROR_UNKNOWN;
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_FAILED;

    DBG((CVR_API, MOD_SRV, "DavinciService_setPlaneVisibility Entry"));
    lockStatus  = daVinciGLOB_Lock( LGClientID );
    if (lockStatus  != CLIENT_ERROR_OK)
    {
        DBG((CVR_ERR, MOD_SRV, "DavinciService_setPlaneVisibility: daVinciGLOB_Lock failed. status = %d", lockStatus));
        output.status = CLIENT_ERROR_UNKNOWN;
        goto exit;
    }

    if(payload == NULL || payloadSize < sizeof(GFX_IPC_FN_TYPE_SET_PLANE_VISIBILITY))
    {
        DBG((CVR_ERR, MOD_SRV, "Problem with message payload"));
        output.status = CLIENT_ERROR_UNKNOWN;
        goto exit;
    }

    IPCUtil_DeSerializeData(payload, (uint8_t *)&input, sizeof(GFX_IPC_FN_TYPE_SET_PLANE_VISIBILITY));

    output.status = GFXIPCServer_setPlaneVisibility(input);

    exit:
    status = serializeOutput(GFX_IPC_MSG_ID_SET_PLANE_VISIBILITY, msg, &output, sizeof(GFX_IPC_FN_TYPE_SET_PLANE_VISIBILITY_RETURN));
    if (lockStatus  == CLIENT_ERROR_OK)
    {
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_SRV, "DavinciService_setPlaneVisibility Exit status - %d", output.status));
    return status;
}


/* Associate the IPC_CONNECTED_CLIENT with its connection node, so that server can communicate back with its client */
static SYSTEM_STATUS DavinciService_sendClientIPCHandle(uint8_t *payload, uint32_t payloadSize, IPCUtil_Message *msg)
{
    GFXIPCServerConnectionNode *connection = NULL;
    GFX_IPC_FN_TYPE_SEND_CLIENT_IPC_HANDLE input = {0};

    if(payload == NULL || payloadSize < sizeof(GFX_IPC_FN_TYPE_SEND_CLIENT_IPC_HANDLE))
    {
        DBG((CVR_ERR, MOD_SRV, "Problem with message payload"));
    }
    else
    {
        IPCUtil_DeSerializeData(payload, (uint8_t *)&input, sizeof(GFX_IPC_FN_TYPE_SEND_CLIENT_IPC_HANDLE));
        connection = GFXIPCServer_getClientNode(input.clientID);
        connection->connected_client_ipc_handle = DV3_GetClientHandleFromList(input.ipc_handle);
    }

    return IPCUTIL_STATUS_OK;
}

static SYSTEM_STATUS DavinciService_CreateWindow(uint8_t *payload, uint32_t payloadSize, IPCUtil_Message *msg)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_FAILED;
    GFX_IPC_FN_TYPE_CREATE_WINDOW input = {0};
    GFX_IPC_FN_TYPE_CREATE_WINDOW_RETURN output = {0};

    if(payload == NULL || payloadSize < sizeof(GFX_IPC_FN_TYPE_CREATE_WINDOW))
    {
        DBG((CVR_ERR, MOD_SRV, "Problem with message payload"));
        output.status = CLIENT_ERROR_UNKNOWN;
        goto exit;
    }

    IPCUtil_DeSerializeData(payload, (uint8_t *)&input, sizeof(GFX_IPC_FN_TYPE_CREATE_WINDOW));
    output.status = GFXIPCServer_createWindow(input.clientID,DV3_WINDOW_CLIENT_TYPE_IPC, input.planeHandle);

    exit:
    status = serializeOutput(GFX_IPC_MSG_ID_CREATE_WINDOW, msg, &output, sizeof(GFX_IPC_FN_TYPE_CREATE_WINDOW_RETURN));
    return status;
}

static SYSTEM_STATUS DavinciService_DestroyWindow(uint8_t *payload, uint32_t payloadSize, IPCUtil_Message *msg)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_FAILED;
    GFX_IPC_FN_TYPE_DESTROY_WINDOW input = {0};
    GFX_IPC_FN_TYPE_DESTROY_WINDOW_RETURN output = {0};

    if(payload == NULL || payloadSize < sizeof(GFX_IPC_FN_TYPE_DESTROY_WINDOW))
    {
        DBG((CVR_ERR, MOD_SRV, "Problem with message payload"));
        output.status = CLIENT_ERROR_UNKNOWN;
        goto exit;
    }

    IPCUtil_DeSerializeData(payload, (uint8_t *)&input, sizeof(GFX_IPC_FN_TYPE_DESTROY_WINDOW));
    output.status =  GFXIPCServer_DestroyWindow(input.clientID);

    exit:
    status = serializeOutput(GFX_IPC_MSG_ID_DESTROY_WINDOW, msg, &output, sizeof(GFX_IPC_FN_TYPE_DESTROY_WINDOW_RETURN));
    return status;
}

static SYSTEM_STATUS DavinciService_SetWindowVisibility(uint8_t *payload, uint32_t payloadSize)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_FAILED;
    GFX_IPC_FN_TYPE_SET_WINDOW_VISIBILITY input = {0};

    if(payload == NULL || payloadSize < sizeof(GFX_IPC_FN_TYPE_SET_WINDOW_VISIBILITY))
    {
        DBG((CVR_ERR, MOD_SRV, "Problem with message payload"));
        goto exit;
    }

    IPCUtil_DeSerializeData(payload, (uint8_t *)&input, sizeof(GFX_IPC_FN_TYPE_SET_WINDOW_VISIBILITY));
    GFXIPCServer_setWindowVisibility(input.clientID, input.visibility);

    exit:
    return IPCUTIL_STATUS_OK;
}

#endif /* ENABLE_DV3_OPENGL_MULTI_PROC_MODE */

