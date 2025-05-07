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
*  File Name       : gfx_ipc_server_client_manager.h
*  Description     : Graphics management for clients in multi-process environment. 
*  Assumption    :   
*  Author           : Toshiba R
*  Module/Component: Graphics
*  Date            : 27-02-2013
*********************************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:     $$Author:     $$Date:    $
*
********************************************************************************************** */

#ifndef GFX_IPC_SERVER_CLIENT_MANAGER_H
#define GFX_IPC_SERVER_CLIENT_MANAGER_H

#include <ucos.h>
#include "ipc_tl_common.h"
#define SERVER_THREAD_STACK_ARRAY_SIZE 2048*2

typedef enum 

{
    GFX_REGION_TYPE_CONTIG_MEMOYRY = 1,
    GFX_REGION_TYPE_CONTEXT = 2
}GFX_REGION_TYPE;


typedef struct 
{
    GFXArea area;
    int32_t stride; 
    CLIENT_PIXEL_FORMAT pixelFormat; 
    int32_t bytesPerPixel; /* redundant */
    void *planeID;  /* Points to Plane */
}ServerGraphicsContext;

typedef struct 
{
    GFXArea area;
    CLIENT_PIXEL_FORMAT pixelFormat;
    int32_t zOrder;
}ServerGraphicsContextParams;


typedef struct CMRegion_
{
    int32_t type; /* Can be TYPE_GC or TYPE_MEMORY */
    uint32_t regionID;
    DeviceInstance cmdDeviceInstance; 
    uint8_t *pointerStart;
    int32_t length; /* in bytes */
    void *pointerEnd; /* to quickly identify the region */
    union
    {
        DAVINCI_MEM_HANDLE memoryHandle;
        ServerGraphicsContext gc; 
    }data;
    struct CMRegion_ *next;
}ServerCMRegion;

typedef struct ThreadParameters__
{
    IPC_TL_Handle ipcTlHandle;
    pthread_t threadID;
    UBYTE priority;
    ULONG serverthreadStack[SERVER_THREAD_STACK_ARRAY_SIZE / 4];
}ThreadParameters;

typedef struct GFXIPCServerConnectionNode__
{
    
    IPCUTIL_CLIENT_HANDLE handle;
    IPC_ComponentVersion clientInstance;
    int32_t clientID; /* owner of this region */
    BOOLEAN maximized; 
    ServerCMRegion *regions; /* List of regions owned by this client */    
    uint8_t name[GFX_IPC_CONNECTION_NAME_SIZE]; 
    ThreadParameters threadParam;
    BOOLEAN isFreezed;
    struct GFXIPCServerConnectionNode__ *next;
    IPC_CONNECTED_CLIENT *connected_client_ipc_handle;
}GFXIPCServerConnectionNode;

int32_t createNewClient(int32_t *handle);

int32_t createNewPassiveClient(int32_t * handle);

int32_t deleteConnection(IPCUTIL_CLIENT_HANDLE clientHandle);
int32_t getClientID(IPCUTIL_CLIENT_HANDLE handle);

GFXIPCServerConnectionNode *GFXIPCServer_getClientNode(int32_t clientID);
int32_t server_authorizeClient(int32_t clientID);
int32_t server_detachCMRegion(int32_t clientID, int32_t regionID, GFX_REGION_TYPE type, ServerCMRegion *region); /* validate, detach and "free" */
int32_t server_attachCMRegion(int32_t clientID, ServerCMRegion *region); /* validate , "allocate" and attach */
int32_t GFXIPCServer_freezeOSD(int32_t clientID);
int32_t GFXIPCServer_unfreezeOSD(int32_t clientID, GFXArea updatedArea);
int32_t GFXIPCServer_HDOSDFlip(uint8_t enable);
int32_t GFXIPCServer_sendRefreshEvent(void);

#endif

