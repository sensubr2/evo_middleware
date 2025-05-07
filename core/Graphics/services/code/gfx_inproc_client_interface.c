/* ******************************************************************************************
*  Copyright (c) 2017  : Cisco Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in CISCO, without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
**********************************************************************************************
*
*  File Name       : gfx_inproc_client_interface.c
*  Description     : Exposes interfaces to middlware components to register and get window events
*  Assumption    :   
*  Author          : Nirmala Palaniswami/Josie Kokkat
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

#include "system_common.h"
#include "type.h"

#include "davinciapi.h"/*int32_t*/
#include "type.h"
#include "apitype.h"
#include "apievent.h"
#include "davinciheap.h"
#include "cdi.h"
#include "davinciapi_type.h"
#include "plane.h"

#include "system_common.h"
#include "ipcutil_msg.h"
#include "ipcutil.h"

#include "hditype.h"
#include "hdievent.h"

#include "gfx_clientapi.h"
#include "gfx_clientapi_plane_xegl_stream.h"
#include "gfx_clientapi_plane.h"
#include "gfx_ipc_msg_id.h"
#include "gfx_ipc_types.h"
#include "gfx_ipc_common_config.h"
#include "gfx_ipc_server_client_manager.h"
#include "gfx_ipc_server_gralloc.h"
#include "davinciapi_type.h"
#include "gfx_ipc_server_xegl_plane.h"
#include "gfx_ipc_server_window.h"
#include "apigfxkeyevent.h"
#include "gfx_inproc_client_interface.h"

#if defined(ENABLE_CMAF_LOGS)
#include <syslog.h>
#endif /* ENABLE_CMAF_LOGS */


/* Two Local Client's,
 * One ACTIVE in-process client which consumes the Keys (use case : When Java App/Legacy-HTML App is in focus)
 * One PASSIVE in-process client which will not consumes Keys (use case : key-pressed notification for Autostandby)
 */
#define DV3_MAX_NO_LOCAL_CLIENT                 (2)

#define LOCAL_CLIENT_ID_INVALD                  ((int32_t)0)
/*
structure for storing the client id and the window callback api pointer
*/
typedef struct {
    int32_t clientID;
    GFX_INPROC_CLIENT_TYPE inproc_client_type;
    KeyEventHandler inprocKeyEventHandler;  
}DV3_INPROC_CLIENT_INFO;

/*STATIC METHODS*/

static DV3_INPROC_CLIENT_INFO* getClientInfo (int32_t client_handle);
static DV3_INPROC_CLIENT_INFO* getFreeClientSlot (void);
static int32_t GFXInprocClientService_CreateClient(KeyEventHandler eventHandler,GFX_INPROC_CLIENT_TYPE inproc_client_type,int32_t * handle);
static int32_t GFXInprocClientService_DestroyClient(int32_t client_handle);

/*STATIC variables */

static DV3_INPROC_CLIENT_INFO f_inproc_clients[DV3_MAX_NO_LOCAL_CLIENT];

/*********************************************************************************************
* GFXInprocClientService_CreateClient
* registration api for window event callbacks
* registration to take care of creating an client with gfx_ipc_server_client_manager
* and also to take care of managing the client withing the File
* window also to be registered with gfx_ipc_server_window
* client ID to be stored at the client side (in core - the caller)

********************************************************************************************** */

static int32_t GFXInprocClientService_CreateClient(KeyEventHandler eventHandler,GFX_INPROC_CLIENT_TYPE inproc_client_type, int32_t *handle)
{
    int32_t status = ERR_DAVINCI_FAILED;
    DV3_INPROC_CLIENT_INFO* client_info = NULL;

    if(NULL == eventHandler) {
        return -1;
    }

    /*find the free slot for the client*/
    client_info = getFreeClientSlot();
    if(NULL != client_info)
    {
        if(inproc_client_type == GFX_INPROC_CLIENT_TYPE_PASSIVE)
        {
            /* Passive client is a dummy client, doesnt need a window/plane */
            createNewPassiveClient(handle);
            client_info->clientID = *handle;
            client_info->inproc_client_type = inproc_client_type;
            client_info->inprocKeyEventHandler = eventHandler;
            status = ERR_DAVINCI_OK;
        }
        else
        {
            /*take care of creating an client with gfx_ipc_server_client_manager*/
            if(ERR_DAVINCI_OK == createNewClient(handle)) {
                /*create window without plane(NULL)*/
                if(ERR_DAVINCI_OK == GFXIPCServer_createWindow(*handle, DV3_WINDOW_CLIENT_TYPE_LOCAL,NULL)) 
                {
                    DBG((CVR_MJR, MOD_SRV,"GFXIPCServer_createWindow success, handle : 0x%08x (%d)", *handle, *handle));
                    client_info->clientID = *handle;
                    client_info->inproc_client_type = inproc_client_type;
                    client_info->inprocKeyEventHandler = eventHandler;
                    status = ERR_DAVINCI_OK;
                }
                else {
                    DBG((CVR_ERR, MOD_SRV,"GFXIPCServer_createWindow failed"));
                }
            }
            else {
                DBG((CVR_ERR, MOD_SRV,"gfx_ipc_server_client_manager CreateClient failed"));
            }
        }
    }
    else{
        DBG((CVR_ERR, MOD_SRV,"Exceeded the max client limit"));
        status = ERR_DAVINCI_FAILED;
    }

    #if defined(ENABLE_CMAF_LOGS)
    syslog(LOG_INFO, "GFX server GFXInprocClientService_CreateClient returns with status 0x:%X", status);
    #endif

    return status;
}

static int32_t GFXInprocClientService_DestroyClient(int32_t client_handle) {
    int32_t status = ERR_DAVINCI_FAILED;
    DV3_INPROC_CLIENT_INFO* client_info = NULL;
    /*find the client*/
    client_info = getClientInfo(client_handle);
    if(NULL != client_info) {
        if(client_info->inproc_client_type == GFX_INPROC_CLIENT_TYPE_ACTIVE)
        {
            DBG((CVR_MJR, MOD_SRV,"called to destroy : 0x%08x (%d)", client_handle, client_handle));
            /*unregister to take care of unregistering with the gfx_ipc_server_client_manager*/
            status = deleteConnection(client_handle);
            /*and also removing the window from gfx_ipc_server_window*/
            GFXIPCServer_DestroyWindow(client_handle);
        }
        client_info->clientID = LOCAL_CLIENT_ID_INVALD;
        client_info->inproc_client_type = GFX_INPROC_CLIENT_TYPE_INVALID;
        client_info->inprocKeyEventHandler = NULL;
    }
    else {
        DBG((CVR_ERR, MOD_SRV,"The client_handle [0x%08x (%d)]does not exist",client_handle, client_handle));
        status = ERR_DAVINCI_FAILED;
    }

    #if defined(ENABLE_CMAF_LOGS)
    syslog(LOG_INFO, "GFX server GFXInprocClientService_DestroyClient returns with status 0x:%X", status);
    #endif

    return status;
}

int32_t GFXInprocClientService_NotifyWindowEvent(int32_t clientId, GfxKeyEventInfo* event_info)
{
    int32_t status = ERR_DAVINCI_FAILED;
    DV3_INPROC_CLIENT_INFO* client_info = NULL;
    /*find the client*/
    client_info = getClientInfo(clientId);
    if(NULL != client_info) {
        DBG((CVR_MJR, MOD_SRV,"Nofiying client_handle [0x%08x (%d)]",clientId, clientId));
        /*callback the window event handler*/
        if(NULL != client_info->inprocKeyEventHandler){
            #if defined(ENABLE_CMAF_LOGS)
            syslog(LOG_INFO, "GFX server GFXInprocClientService_NotifyWindowEvent Notifying client_handle [0x%08x (%d)]",clientId, clientId);
            #endif
            status = client_info->inprocKeyEventHandler(event_info);

        }
    }else {
        DBG((CVR_ERR, MOD_SRV, "The client_handle does not exist"));
        status = ERR_DAVINCI_FAILED;
    }
    return status;
}



ULONG APIGFXKeyEvent_RegisterKeyEvents(KeyEventHandler keyEventHandler, GFX_INPROC_CLIENT_TYPE inproc_client_type)
{
    int32_t handle = 0;
    int32_t status = 0;
    DBG((CVR_API, MOD_SRV, "APIGFXKeyEvent_RegisterKeyEvents called"));
    GFXInprocClientService_CreateClient(keyEventHandler,inproc_client_type, &handle);
    if((GFX_INPROC_CLIENT_TYPE_ACTIVE == inproc_client_type) && (handle != 0)) {
        status = GFXIPCServer_setWindowVisibility(handle, WINDOW_VISIBILITY_SHOW);
        DBG((CVR_MJR, MOD_SRV,"GFXIPCServer_setWindowVisibility true returned %d\n", status));
        #if defined(ENABLE_CMAF_LOGS)
        syslog(LOG_INFO, "GFX server APIGFXKeyEvent_RegisterKeyEvents handle 0x:%X status 0x:%X",handle, status);
        #endif
    }
    else
    {
        #if defined(ENABLE_CMAF_LOGS)
        syslog(LOG_INFO, "GFX server APIGFXKeyEvent_RegisterKeyEvents failed, handle 0x:%X ",handle);
        #endif
    }
    return (ULONG)handle;
}

STATUS APIGFXKeyEvent_UnRegisterKeyEvents(ULONG client_handle)
{
    int32_t status = 0;
    DV3_INPROC_CLIENT_INFO *client_info;

    if(client_handle != 0) {
        client_info = getClientInfo(client_handle);
        if(client_info->inproc_client_type == GFX_INPROC_CLIENT_TYPE_ACTIVE)
        {
            DBG((CVR_MJR, MOD_SRV,"GFXIPCServer_setWindowVisibility to false returned %d\n", status));
            status = GFXIPCServer_setWindowVisibility(client_handle, WINDOW_VISIBILITY_HIDE);
            #if defined(ENABLE_CMAF_LOGS)
            syslog(LOG_INFO, "GFX server APIGFXKeyEvent_UnRegisterKeyEvents GFXIPCServer_setWindowVisibility returns with status 0x:%X ",status);
            #endif
        }
    }
    else
    {
        #if defined(ENABLE_CMAF_LOGS)
        syslog(LOG_INFO, "GFX server APIGFXKeyEvent_UnRegisterKeyEvents failed, client_handle 0x:%X ",client_handle);
        #endif
    }
    return GFXInprocClientService_DestroyClient(client_handle);
}

int32_t GFXInprocClientService_GetPassiveClientID(void)
{
    int32_t index = 0;

    for(index = 0; index < DV3_MAX_NO_LOCAL_CLIENT; index++)
    {
        if(GFX_INPROC_CLIENT_TYPE_PASSIVE == f_inproc_clients[index].inproc_client_type) {
           return f_inproc_clients[index].clientID;
        }
    }
    return 0;
}

/*STATIC METHODS*/

static DV3_INPROC_CLIENT_INFO* getClientInfo(int32_t client_handle)
{
    int32_t index = 0;
    for(index = 0; index < DV3_MAX_NO_LOCAL_CLIENT; index++)
    {
        if(client_handle == f_inproc_clients[index].clientID) {
           return &f_inproc_clients[index];
        }
    }
    return NULL;

}

static DV3_INPROC_CLIENT_INFO* getFreeClientSlot (void)
{
    int32_t index;
    for(index = 0; index < DV3_MAX_NO_LOCAL_CLIENT; index++)
    {
        if(LOCAL_CLIENT_ID_INVALD == f_inproc_clients[index].clientID) {
            return &f_inproc_clients[index];
        }

    }
    return NULL;
}


