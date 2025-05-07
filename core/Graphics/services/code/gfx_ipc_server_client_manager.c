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
*  File Name       : gfx_ipc_server_client_manager.c
*  Description     : Registers the client interfaces with MW process server and implements the server interface listeners
*                        to handle the client requests.
*  Assumption    :
*  Author          :
*  Module/Component: Graphics
*  Date            :
*********************************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:     $$Author:     $$Date:    $
*
********************************************************************************************** */
#include <common.h>
#include <blitter.h>
#ifdef ENABLE_DV3_OPENGL_MULTI_PROC_MODE
#include "xegl.h"
#endif /* ENABLE_DV3_OPENGL_MULTI_PROC_MODE */

#include <ucos.h>
#include "type.h"
#include "apitype.h"
#include "davinciapi.h"
#include "davinciapi_type.h"
#include "davincidebug.h"
#include "davinciheap.h"
#include "davinci2d.h"
#include "genutil.h"
#include "cdi.h"
#include "cdi_surface.h"
#include "davinciintraheader.h"
#include "system_common.h"
#include "ipcutil_msg.h"
#include "ipcutil.h"

#include "apiipc.h"
#include "gfx_clientapi.h"
#ifdef ENABLE_DV3_OPENGL_MULTI_PROC_MODE
#include "gfx_clientapi_plane_xegl_stream.h"
#include "gfx_clientapi_plane.h"
#endif /* ENABLE_DV3_OPENGL_MULTI_PROC_MODE */

#include "gfx_ipc_types.h"
#include "gfx_ipc_common_config.h"
#include "gfx_ipc_server_client_manager.h"
#include "gfx_ipc_server_gralloc.h"

static GFXIPCServerConnectionNode *f_connectionList = NULL;
static void freeResources(GFXIPCServerConnectionNode *serverConnectionNode);



static int32_t getUniqueID(void)
{
    static int32_t id = 0;
    id ++;
    return id;
}


int32_t getClientID(IPCUTIL_CLIENT_HANDLE clientInstance)
{
    GFXIPCServerConnectionNode *connectionList = NULL;
	int32_t clientID = 0;
    connectionList = f_connectionList;
	DBG((CVR_API, MOD_SRV, "getClientID:clientHandle: %x (TRYING TO RETRIEVE FROM LIST\n", clientInstance));

    while (connectionList != NULL)
    {
       if (connectionList->clientInstance == clientInstance)
        {
            clientID = connectionList->clientID;
			DBG((CVR_FRQ, MOD_SRV, "############### getClientID GOT IT ##"));
			break;
        }
		else
		{
			DBG((CVR_ERR, MOD_SRV, "getClientID: FAILED Requested: clientHandle: %x -  Compared with:%x", clientInstance, connectionList->clientInstance));
		}

        connectionList = connectionList->next;
    }

	DBG((CVR_FRQ, MOD_SRV, "getClientID:clientID:%d\n", clientID));
    return clientID;

}

GFXIPCServerConnectionNode *GFXIPCServer_getClientNode(int32_t clientID)
{
    GFXIPCServerConnectionNode *connectionList = NULL;
    connectionList = f_connectionList;

    while (connectionList != NULL)
    {
        if (connectionList->clientID == clientID)
        {
            DBG((CVR_FRQ, MOD_SRV, "GFXIPCServer_getClientNode:connectionList:%d\n", connectionList));
            return connectionList;
        }

        connectionList = connectionList->next;

    }
    DBG((CVR_FRQ, MOD_SRV, "GFXIPCServer_getClientNode:connectionList:%d\n", connectionList));
    return NULL;
}


int32_t createNewClient(int32_t *handle)
{
    int32_t status = ERR_DAVINCI_OK;
    GFXIPCServerConnectionNode *connection = NULL;

    if (handle == NULL)
    {
        DBG((CVR_ERR, MOD_SRV, "createNewClient: invalid parameter handle = %p \n", handle));
        status = ERR_DAVINCI_BADPARAM;
        goto exit;
    }

    connection = daVinciHEAP_allocate(sizeof(*connection), DAVINCI_HEAP_USER_IPC);

    if (connection == NULL)
    {
       DBG((CVR_ERR, MOD_SRV, "newConnection: Out of daVinciHEAP memory"));
       status = ERR_DAVINCI_NOMEM;
       goto exit;
    }

    memset(connection, 0, sizeof(*connection));
    connection->clientID = getUniqueID();
    connection->next = f_connectionList;
    connection->isFreezed = FALSE;
    f_connectionList = connection;
    connection->handle = connection->clientID;
    DBG((CVR_MJR, MOD_SRV, "createNewClient: new graphics client created in server side with client id = %d \n", connection->clientID));
    *handle = connection->clientID;

    exit:
    return status;

}

int32_t createNewPassiveClient(int32_t *handle)
{
    int32_t status = ERR_DAVINCI_OK;

    *handle = getUniqueID();

    DBG((CVR_MJR, MOD_SRV, "createNewPassiveClient: new graphics passive client created in server side with client id = %d \n", *handle));

    return status;
}

int32_t deleteConnection(IPCUTIL_CLIENT_HANDLE clientHandle) // TODO: To be revisited - destroy any regions associated with the clientHandle
{
    int32_t status = ERR_DAVINCI_OK;
    GFXIPCServerConnectionNode *prevClient = NULL, *curClient = NULL;
    DBG((CVR_API, MOD_SRV, "deleteConnection:clientHandle:%x\n", clientHandle));

    curClient = f_connectionList;

    while(curClient != NULL)
    {
        if (curClient->handle == clientHandle)
        {
            freeResources(curClient);
            break;
        }
        prevClient = curClient;
        curClient = curClient->next;
    }
    if(curClient)
    {
        if (prevClient == NULL) /* First Node */
        {
            f_connectionList = curClient->next;
        }
        else
        {
            prevClient->next = curClient->next;
        }
        daVinciHEAP_free(curClient);
    }
    else
    {
        DBG((CVR_ERR, MOD_SRV, "deleteConnection: Connection not found. ClientHandle = %p", clientHandle));
        status = ERR_DAVINCI_BADPARAM;
    }
    return status;
}

/* Check whether clientID exists. Throw one of the errors CLIENT_ERROR_XXX based on the availablity */
int32_t server_authorizeClient(int32_t clientID)
{
    // TODO: Check whether client exists
    return CLIENT_ERROR_OK;
}
/* validate, detach, assign to *region and "free" */

int32_t server_detachCMRegion(int32_t clientID, int32_t regionID, GFX_REGION_TYPE type, ServerCMRegion *region)
{
    int32_t status = CLIENT_ERROR_OK;
    ServerCMRegion *curRegion = NULL;
    ServerCMRegion *prevRegion = NULL;
    GFXIPCServerConnectionNode *IPCConnect = GFXIPCServer_getClientNode(clientID);
    DBG((CVR_FRQ, MOD_SRV, "server_detachCMRegion Entry   clientid =%d regionID = %d \n", clientID, regionID));
    if (IPCConnect != NULL)
    {
        curRegion = IPCConnect->regions;
    }
    else
    {
        DBG((CVR_ERR, MOD_SRV,"server_detachCMRegion IPCConnect is NULL \n"));
        goto exit_return;
    }

    while(curRegion != NULL)
    {   DBG((CVR_FRQ, MOD_SRV, "server_detachCMRegionregionId %d\n",curRegion->regionID));
        DBG((CVR_FRQ, MOD_SRV, "server_detachCMRegion type %d current region type is %d\n",type,curRegion->type));
        if ((curRegion->regionID == regionID) && (type == curRegion->type))
        {
            if (prevRegion == NULL)
            {
                IPCConnect->regions = curRegion->next;
                goto exit_assign_and_free;
            }
            prevRegion->next = curRegion->next;
            goto exit_assign_and_free;
        }
        prevRegion = curRegion;
        curRegion = curRegion->next;

    }
    if (curRegion == NULL)
    {
        DBG((CVR_FTL, MOD_SRV, "Could not find the region with regionid %d", regionID));
        status = CLIENT_ERROR_UNKNOWN;
        goto exit_return;
    }

    exit_assign_and_free:
    region->data = curRegion->data;
    daVinciHEAP_free(curRegion);
    curRegion = NULL;

    exit_return:
    DBG((CVR_FRQ, MOD_SRV, "server_detachCMRegion Exit status is %d\n", status));
    return status;

}

int32_t server_attachCMRegion(int32_t clientID, ServerCMRegion *region)
{
     int32_t status = CLIENT_ERROR_OK;
     ServerCMRegion *serverRegion = NULL;
     GFXIPCServerConnectionNode *IPCConnect = NULL;

     DBG((CVR_FRQ, MOD_SRV, "server_attachCMRegion Entry\n"));
     if (region == NULL)
     {
         return CLIENT_ERROR_BAD_PARAM;
     }
     serverRegion = daVinciHEAP_allocate(sizeof(*region), DAVINCI_HEAP_USER_IPC);
     serverRegion->length = region->length;
     serverRegion->next = NULL;
     serverRegion->data = region->data;
     serverRegion->pointerStart = region->pointerStart;
     serverRegion->pointerEnd = region->pointerEnd;
     serverRegion->regionID = region->regionID;
     serverRegion->type = region->type;

     IPCConnect = GFXIPCServer_getClientNode(clientID);
     if (IPCConnect == NULL)
     {
         DBG((CVR_FRQ, MOD_SRV, "server_attachCMRegion:Failed"));
         return CLIENT_ERROR_DOES_NOT_EXIST;
     }
     serverRegion->next = IPCConnect->regions;
     IPCConnect->regions = serverRegion;
     DBG((CVR_FRQ, MOD_SRV, "server_attachCMRegion current region type is %d\n",IPCConnect->regions->type));
     DBG((CVR_FRQ, MOD_SRV, "server_attachCMRegion:regionId is %d\n",IPCConnect->regions->regionID));
     DBG((CVR_FRQ, MOD_SRV, "server_attachCMRegion Exit status %d\n", status));
     return status;
}

void freeResources(GFXIPCServerConnectionNode *serverConnectionNode)
{
    ServerCMRegion *region = NULL;
    if (serverConnectionNode != NULL && serverConnectionNode->regions != NULL)
    {
        region = serverConnectionNode->regions;
        while (region != NULL)
        {
            if (region->type == GFX_REGION_TYPE_CONTIG_MEMOYRY)
            {
                DBG((CVR_MJR, MOD_SRV, "freeResources:: GFX_REGION_TYPE_CONTIG_MEMOYRY client id = %d \n", serverConnectionNode->clientID));
                GFXIPCServer_free(serverConnectionNode->clientID, region->regionID);
            }
            else if (region->type == GFX_REGION_TYPE_CONTEXT)
            {
                DBG((CVR_MJR, MOD_SRV, "freeResources:: GFX_REGION_TYPE_CONTEXT client id = %d \n", serverConnectionNode->clientID));
                GFXIPCServer_destroyContext(serverConnectionNode->clientID, region->regionID);
            }
            region = region->next;
        }
    }
}

int32_t GFXIPCServer_freezeOSD(int32_t clientID)
{
    int32_t status = CLIENT_ERROR_OK;
    GFXIPCServerConnectionNode *connection = NULL;
    connection = GFXIPCServer_getClientNode(clientID);
    if (connection == NULL)
    {
        status = CLIENT_ERROR_DOES_NOT_EXIST;
        DBG((CVR_ERR, MOD_SRV, "GFXIPCServer_freeze: Client does not exist"));
        goto exit;
    }
    if (connection->isFreezed == FALSE)
    {
            status = daVinci2D_OnscreenLock(0);
            if (status == CLIENT_ERROR_OK)
            {
             connection->isFreezed = TRUE;
             goto exit;
            }
            status = CLIENT_ERROR_UNKNOWN;
    }
    else
    {
        DBG((CVR_FRQ, MOD_SRV, "## GFXIPCServer_freezeOSD : Already Freezed\n"));
    }

    exit:
    DBG((CVR_FRQ, MOD_SRV, "## GFXIPCServer_freezeOSD : status %d", status));
    return status;
}
int32_t GFXIPCServer_unfreezeOSD(int32_t clientID, GFXArea updatedArea)
{
    int32_t status = CLIENT_ERROR_OK;
    GFXIPCServerConnectionNode *connection = NULL;
    DavinciRect rect = {0};
    connection = GFXIPCServer_getClientNode(clientID);
    if (connection == NULL)
    {
        status = CLIENT_ERROR_DOES_NOT_EXIST;
        DBG((CVR_ERR, MOD_SRV, "GFXIPCServer_unfreezeOSD: Client does not exist"));
        goto exit;
    }
    rect.x= updatedArea.x;
    rect.y = updatedArea.y;
    rect.width = updatedArea.width;
    rect.height = updatedArea.height;
    CDI_Update_DirtyRect(rect);
    if (connection->isFreezed == TRUE)
    {
        status = daVinci2D_OnscreenUnLock();
        if ((status == ERR_DAVINCI_OK) || (status == ERR_DAVINCI_NO_ACTION))
        {
            status = CLIENT_ERROR_OK;
            connection->isFreezed = FALSE;
            goto exit;
        }
        status = CLIENT_ERROR_UNKNOWN;
    }
    else
    {
        surface_setOnscreenDirtyStatus(TRUE);
        DBG((CVR_FRQ, MOD_SRV, "## GFXIPCServer_unfreezeOSD already unfreezed"));
    }
    exit:
    DBG((CVR_FRQ, MOD_SRV, "## GFXIPCServer_unfreezeOSD : status %d", status));
    return status;
}

int32_t GFXIPCServer_sendRefreshEvent(void)
{
    OS_STATUS osstatus = OS_NO_ERR;
    OS_EVENT *OSDEventQueue = NULL;
    int32_t status = CLIENT_ERROR_OK;

    DBG((CVR_MJR, MOD_DAL, "GFXIPCServer_sendRefreshEvent Entry \n"));

    OSDEventQueue = getPointerToOSDEventQueue();
    osstatus = OSQPostPayload(OSDEventQueue, GRAPHICS_REFRESH_EVENT, NULL, 0);
    if (osstatus != OS_NO_ERR)
    {
        DBG((CVR_ERR, MOD_DAL, "GFXIPCServer_sendRefreshEvent:OSQPostPayload Failed osstatus is %d\n", osstatus));
        status = CLIENT_ERROR_UNKNOWN;
    }
    DBG((CVR_MJR, MOD_DAL, "GFXIPCServer_sendRefreshEvent status is %d osstatus = %d \n", status,osstatus));
    return status;
}

int32_t GFXIPCServer_HDOSDFlip(uint8_t enable)
{
    int32_t status = ERR_DAVINCI_OK;
    DBG((CVR_MJR, MOD_DAL, "GFXIPCServer_HDOSDFlip Entry enable = %d\n",enable));
    status = daVinci2D_HDOSDFlip(enable);
    if (status != ERR_DAVINCI_OK)
    {
        DBG((CVR_ERR, MOD_DAL, "GFXIPCServer_HDOSDFlip:OSQPostPayload Failed Gfx    status is %d\n", status));
        status = CLIENT_ERROR_UNKNOWN;
    }
    else
    {
        status = CLIENT_ERROR_OK;
    }
    DBG((CVR_MJR, MOD_DAL, "GFXIPCServer_HDOSDFlip status is %d osstatus = %d \n", status));
    return status;
}
