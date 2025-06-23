/*****************************************************************************
*  Copyright (c) 2000  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Application manager public interface
*  Task/Module Name    :  Application manager
*  File Name           :  appmgr_rpc.h
*  Author              :  Mazahir Andaleeb
*
*  Description         :  Interface for application manager. Used by both the
*                         IPG and iTV Engines
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.40  $$Author:     $$Date:   Jun 12 2007 19:23:42  $
*
******************************************************************************/

#ifndef _APPMGR_RPC_H_
#define _APPMGR_RPC_H_

#include "type.h"

#define APPMGR_MAX_IPC_CLIENTS_SUPPORTED 5   /* Currently supporting for Netflix and Webkit */

#define APPMGR_MAX_FONT_FACE_NAME_BUFFER_SIZE 256

#define APPMGR_SHM_APPLICATION_SEND_MESSAGE_KEY                 "AppMgr_Message_SharedMemory"

typedef struct _APPMGR_RPC_HANDLE_DVB_URL_
{
    USHORT url_len;
    UBYTE *dvb_url;
}APPMGR_RPC_HANDLE_DVB_URL;


typedef struct _APPMGR_RPC_EVENT_PAYLOAD_
{
	ULONG event;
	USHORT payload_len;
	void *payload;
}APPMGR_RPC_EVENT_PAYLOAD;

#define MAX_URL_LEN 256

typedef struct _IPC_START_ENGINE_PAYLOAD_
{
	USHORT url_len;
	UBYTE *url;
	USHORT appType;
	USHORT enginetype;
}IPC_START_ENGINE_PAYLOAD;

typedef struct _IPC_START_APP_PAYLOAD_
{
	USHORT url_len;
	UBYTE *url;
	USHORT appType;
	USHORT enginetype;
	TAG area_tag;
	TAG offscreen_area_tag;
	BOOLEAN protect_still_plane;
	BOOLEAN video_shown;
	BOOLEAN is_overlay_app;
	void* onscreen_plane_id;
	void* offscreen_plane_id;
}IPC_START_APP_PAYLOAD;

#ifdef FEATURE_MULTIPLE_APP_CLIENTS_SUPPORT
typedef struct _IPC_APPMGR_CLIENT_LIST
{
	uint32_t ipc_client_version;
    APPTAG ipc_client_handle;
    uint32_t in_use;/* 0 - currently in use; 1 - slot is free */
}IPC_APPMGR_CLIENT_LIST;
#endif

STATUS AppMgr_RPC_Server_ClientHandler(IPC_CLIENT_STATUS msg, IPC_CONNECTED_CLIENT *client_info);
SYSTEM_STATUS AppMgr_RPC_Server_RequestHandler(uint32_t req_id, uint8_t *pl, uint32_t pl_sz, IPCUtil_Message *msg);
SYSTEM_STATUS AppMgr_RPC_Server_EventListener(uint32_t event_id, uint8_t *pl, uint32_t pl_sz);

SYSTEM_STATUS AppMgr_RPC_Server_StartUpRequestHandler(uint32_t req_id, uint8_t *pl, uint32_t pl_sz, IPCUtil_Message *msg);
SYSTEM_STATUS AppMgr_RPC_Server_StartUpEventListener(uint32_t event_id, uint8_t *pl, uint32_t pl_sz);

void* APPMGRRPC_AllocSharedMemory(_in_ const uint8_t* key, _in_ uint32_t size);
void* APPMGRRPC_MapSharedMemory(_in_ const uint8_t* key, _in_ uint32_t size);
void APPMGRRPC_FreeSharedMemory(_in_ const uint8_t* key);
void APPMGRRPC_UnmapSharedMemory(_in_ const uint8_t* key);
void APPMGRRPC_FlushSharedMemory(_in_ void* addr, _in_ uint32_t size);
STATUS APPMGRRPC_GetSharedMemoryInfo(_in_ const uint8_t* key, _out_ void** addr, _out_ uint32_t* size);
void APPMGRRPC_GetUniqueSharedMemoryKey(uint32_t* unique_key);

#ifdef FEATURE_MULTIPLE_APP_CLIENTS_SUPPORT
APPTAG APPMGRRPC_GetConnectedClientTag(uint32_t engineType);
#endif

#ifdef ENABLE_LP64_SUPPORT
SYSTEM_STATUS AppMgr_RPC_Client_RequestHandler(uint32_t req_id, uint8_t *pl, uint32_t pl_sz, IPCUtil_Message *msg);
SYSTEM_STATUS APPMGR_RPC_Client_EventListener (uint32_t event_id, uint8_t *pl, uint32_t pl_sz);
STATUS AppMgr_RPC_Client_Init(UBYTE *proc_name);
STATUS APPMGRPushRunHandlerList(const EVENTHDL* list);
STATUS APPMGRPopRunHandlerList(void);
STATUS APPAMS_SignalPrivateData(UBYTE *data, USHORT dataLen);
#endif /* ENABLE_LP64_SUPPORT */

#endif /* _APPMGR_RPC_H_ */


