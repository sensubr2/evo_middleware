/*****************************************************************************
*  Copyright (c) 2001  : NDS Ltd
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  NDS Application Manager
*  Task/Module Name    :
*  File Name           :  appmgr_rpc_server_storage.c
*  Author              :  Anil Chatty
*  Originated          :
*
*  Description         :  Implementation for following TN functionality:  
* 					1. application create.(install)
* 					2. get applications. (list of installed applications)
* 					3. application remove. (un-install)
*
******************************************************************************/

#include <stdio.h>
#include <string.h>
#include <fcntl.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/mman.h>
#include <stdint.h>

#include "type.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "hditype.h"
#include "apitype.h"
#include "apigui.h"
#include "api_cmm.h"
#include "device.h"
#include "apisvm.h"
#include "apisienq.h"
#include "appmgr.h"
#include "appmgrevent.h"
#include "system_common.h"
#include "ipcutil_msg.h"
#include "ipcutil.h"
#include "apiipc.h"
#include "appmgr_rpc.h"
#include "api_ieng.h"
#include "systemutil_common.h"
#include "systemstring.h"
#include "api_ieng.h"
#include "apiofs.h"
#include "appinfo.h"
#include "applist.h"
#include "datasource.h"
#include "appcatalog.h"
#include "downloadmanager.h"
#include "applog.h"

#include "appmgr_client_internal.h"
#include "applifecycle_rpc_client.h"


#ifdef DEBUG
#define APPMGR_ENTRY_DBG(x)	printf("\n APPMGR RPC-Server (storage) Entry :: "); printf x; printf("\n")
#define APPMGR_EXIT_DBG(x)	printf("\n APPMGR RPC-Server Exit (storage) :: "); printf x; printf("\n")
#define APPMGR_ERROR_DBG(x)	printf("\n APPMGR RPC-Server (storage) Error :: "); printf x; printf("\n")
#define APPMGR_DBG(x)	printf("\n APPMGR RPC-Server (storage) :: "); printf x; printf("\n")
#else
#define APPMGR_ENTRY_DBG(x)
#define APPMGR_EXIT_DBG(x)
#define APPMGR_ERROR_DBG(x)
#define APPMGR_DBG(x)
#endif

/*static void serializeStringValue(IPCUtil_Message *msg, uint8_t *value);*/



void  APPMGR_Server_AppInstall(uint8_t *pl)
{
	uint32_t urlLength = 0U;
	UBYTE* url = NULL;
	uint32_t requestId= 0U;

	APPMGR_ENTRY_DBG((" APPMGR_Server_AppInstall"));

	pl = (uint8_t *)IPCUtil_DeserializeUint32(pl,&requestId);
	pl = (uint8_t *)IPCUtil_DeserializeUint32(pl,&urlLength);
	if(urlLength == 0)
	{
		APPMGR_ERROR_DBG(("url length zero"));
		APPMGR_Internal_notifyClient(ERROR, NULL, requestId, 0U);
	}
	else
	{
		if(NULL == (url = APIMalloc(urlLength)))
		{
			APPMGR_ERROR_DBG(("memory allocation failed for url."));
			APPMGR_Internal_notifyClient(ERROR, NULL, requestId, 0U);/*it is possible that the ipc may fail due to malloc failure, in which case
											the notification will not reach client.*/
		}
		else
		{
			memset(url,0,urlLength);
            		pl = (uint8_t *)IPCUtil_DeSerializeString(pl, url);	
            (void)APPMGR_Internal_AppInstall( url, requestId);
			APIFree(url);
		}
	}

	APPMGR_EXIT_DBG((" APPMGR_Server_AppInstall"));
}

void APPMGR_Server_AppUninstall(uint8_t *pl)
{
	STATUS status = ERROR;
	uint32_t msg_in_len = 0U;
	uint32_t appHandle = 0U, requestId = 0U;
	IPCUtil_Message msg = {0};
	
	APPMGR_ENTRY_DBG(("APPMGR_Server_AppUninstall"));
	
	pl = (uint8_t *)IPCUtil_DeserializeUint32(pl,&requestId);
	pl = (uint8_t *)IPCUtil_DeserializeUint32(pl,&appHandle);
	if(0U == appHandle || APPMGR_OBJECT_ILLEGAL_HANDLE == appHandle)
	{
		APPMGR_ERROR_DBG(("invalid appHandle = %u", appHandle));
	}
	else
	{
		status = APPMGR_Internal_AppUninstall(appHandle, requestId);
		APPMGR_DBG(("uninstall status [%d]", status));
	}

	msg_in_len = 3*sizeof(ULONG);
	IPCUtil_AllocateMessage(&msg, msg_in_len, 0);
	*(msg.msg_id) = APPMGR_RPC_MSG_ID_APPLICATION_UNINSTALL_RESPONSE;
	IPCUtil_SerializeUint32(&msg, requestId);
	IPCUtil_SerializeUint32(&msg, appHandle);
	IPCUtil_SerializeUint32(&msg, status);

	APISendMsgToClient(AppMgrGetExternalEngineTAG(), &msg, IPC_MSG_TYPE_SYNC);
	IPCUtil_FreeMessage(&msg);
	APPMGR_EXIT_DBG(("APPMGR_Server_AppUninstall"));
}


void APPMGR_Server_AppGetRuntimeInfo(uint8_t *pl, IPCUtil_Message *msg)
{
	STATUS status = ERROR;
	uint32_t msg_in_len = 0;
	ULONG appHandle = 0;
	ApplicationInfo *appInfo = NULL;
	APPMGR_ApplicationRuntimeInfo clientInfo;
	APPMGR_ENTRY_DBG(("APPMGR_Server_AppGetRuntimeInfo"));

	memset(&clientInfo,0,sizeof(APPMGR_ApplicationRuntimeInfo));

	pl = (uint8_t *)IPCUtil_DeserializeUint32(pl,(uint32_t *)&appHandle);
	status = APPMGR_Internal_AppGetRuntimeInfo(appHandle, &clientInfo);
	APPMGR_DBG(("status [%d]",status));

	msg_in_len = sizeof(ULONG) + sizeof(APPMGR_ApplicationRuntimeInfo);
	IPCUtil_AllocateMessage(msg, msg_in_len, 0);
	*(msg->msg_id) = APPMGR_RPC_MSG_ID_GET_APPLICATION_RUNTIME_INFO;
	IPCUtil_SerializeUint32(msg, status);
	if(status == OK)
	{
		IPCUtil_SerializeUint32(msg, clientInfo.state);
		IPCUtil_SerializeUint32(msg, clientInfo.visibility);
		IPCUtil_SerializeUint32(msg, clientInfo.has_focus);
	}

	APPMGR_EXIT_DBG(("APPMGR_Server_AppGetRuntimeInfo (status %d)",status));
}

/*static void serializeStringValue(IPCUtil_Message *msg, uint8_t *value)
{
	uint32_t length = 0U;

	APPMGR_DBG(("serializeStringValue: [%s]", value));
	if(value == NULL)
	{
		APPMGR_DBG(("serializeStringValue: NULL"));
		IPCUtil_SerializeUint32(msg, length);
	}
	else 
	{
		length = strlen((char *)value) + 1;
		APPMGR_DBG(("serializeStringValue: length [%d]",length));
		IPCUtil_SerializeUint32(msg, length);
		IPCUtil_SerializeString(msg, value);	
	}
}*/

void APPMGR_Internal_notifyClient(STATUS status, ApplicationInfo* installedApp, ULONG requestId, ULONG appHandle)
{
	IPCUtil_Message msg = {0};
	USHORT msg_len = 0;
	APPTAG client_tag = 0;
	ULONG length = 0;
	UBYTE * appInfoBuffer = NULL;

	client_tag = AppMgrGetExternalEngineTAG();


	if(OK == status &&
		OK == AppInfo_Serialize(installedApp, &appInfoBuffer, &length))
	{
		msg_len = 2*sizeof(uint32_t) + 2*sizeof(uint16_t) + (uint16_t)length;
		
		IPCUtil_AllocateMessage(&msg, msg_len, sizeof(USHORT));
		*(msg.msg_id) = APPMGR_RPC_MSG_ID_APPLICATION_INSTALL_RESPONSE;
		
		IPCUtil_SerializeUint16(&msg, (uint16_t)status);
		IPCUtil_SerializeUint32(&msg, requestId);
		IPCUtil_SerializeUint32(&msg, appHandle);
		IPCUtil_SerializeUint16(&msg, (uint16_t)length);
		IPCUtil_SerializeData(&msg, (uint8_t *)appInfoBuffer, (uint16_t) length);
		APIFree(appInfoBuffer);
	}
	else
	{
		msg_len = sizeof(uint32_t) * 2 + sizeof(uint16_t);
		IPCUtil_AllocateMessage(&msg, msg_len, sizeof(USHORT));
		*(msg.msg_id) = APPMGR_RPC_MSG_ID_APPLICATION_INSTALL_RESPONSE;
		IPCUtil_SerializeUint16(&msg, (uint16_t)status);
		IPCUtil_SerializeUint32(&msg, requestId);
		IPCUtil_SerializeUint32(&msg, 0);
	}

	APISendMsgToClient(client_tag, &msg, IPC_MSG_TYPE_SYNC);
	IPCUtil_FreeMessage(&msg);
#ifdef FEATURE_VWS_SUPPORT
{
	APPMGR_Request_Reply_Data            replyData = {0};

	replyData.appHandle = appHandle;
	replyData.status = status;
	replyData.requestId = requestId;
       APPMGR_DBG(("APPMGR_Internal_notifyClient calling APPMGR_Internal_SendCMAFRequestStatus for install response \n"));
	(void) APPMGR_Internal_SendCMAFRequestStatus(NULL,APPMGR_CMAF_Install_Request,&replyData);
}
#endif /*FEATURE_VWS_SUPPORT*/	
}

