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
*  File Name           :  appmgr_rpc_server.c
*  Author              :  Mazahir Andaleeb
*  Originated          :
*
*  Description         :  Generic interface between the NDS iPG/iADK applications
*                         and interactive application engines. Note the terms:
*                         'Application' : Content that is to be executed on the STB (e.g. Java)
*                         'Engine' : The software that executes the application (e.g. JVM)
*
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:     $$Author:     $$Date:   Feb 06 2007 16:26:10  $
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
#include "systemutil_thread.h"
#ifdef FEATURE_MULTIPLE_APP_CLIENTS_SUPPORT
#include "systemconfig_common.h"
#include "process.h"
#endif

#ifdef FEATURE_APPSTORE
#ifdef FEATURE_CMAF
#include "appmgr_mutex.h"
#include "appmgr_client_internal.h"
#include "applifecycle_rpc_client.h"
#endif

#ifdef FEATURE_NGBH_SUPPORT
#include "string.h"
#include "type.h"
#include "apitype.h"
#include "api_ieng.h"
#include "apiofs.h"
#include "appinfo.h"
#include "datasource.h"
#include "appcatalog.h"
#include "applog.h"
#endif
#endif

#ifdef FEATURE_MULTI_PROC_SYSTEM
#include "avcu_api.h"
#endif /* FEATURE_MULTI_PROC_SYSTEM */

#ifdef DEBUG
#define APPMGR_ENTRY_DBG(x)	printf("\n APPMGR RPC-Server Entry :: "); printf x; printf("\n")
#define APPMGR_EXIT_DBG(x)	printf("\n APPMGR RPC-Server Exit :: "); printf x; printf("\n")
#define APPMGR_ERROR_DBG(x)	printf("\n APPMGR RPC-Server Error :: "); printf x; printf("\n")
#define APPMGR_DBG(x)	printf("\n APPMGR RPC-Server :: "); printf x; printf("\n")
#else
#define APPMGR_ENTRY_DBG(x)
#define APPMGR_EXIT_DBG(x)
#define APPMGR_ERROR_DBG(x)
#define APPMGR_DBG(x)
#endif

#ifdef FEATURE_APPSTORE
#ifdef FEATURE_NGBH_SUPPORT
typedef struct __AppStoreContext
{
	AppCatalog *catalogue;
	ApplicationInfo **downloadApps;
}AppStoreContext;
AppStoreContext  appstore_context = {0};
static STATUS APPSTORE_SERVER_AppCatalogPageEventHandler(ULONG event, void* payload);
static STATUS APPSTORE_SERVER_DownloadManagerEventHandler(ULONG event, void* payload);
STATUS updateLocalDownLoadList(ULONG handle, ApplicationInfo **appInfoList);
STATUS getAppInfoFromLocalCatalog(ULONG handle, ULONG appID, ULONG orgID, ApplicationInfo **appInfo);
static STATUS updateLocalCatalogue(ULONG handle, AppCatalog *appcat);
static STATUS updateLocalCatalogue(ULONG handle, AppCatalog *appcat);

//static AppStoreHandle appstoreHndl = NULL;
extern STATUS APPMGR_RegisterHotKeyApplication(ULONG key, ULONG appID, ULONG orgID, UBYTE *extraInfo);
#endif
#endif

#ifdef FEATURE_MULTIPLE_APP_CLIENTS_SUPPORT
static IPC_APPMGR_CLIENT_LIST f_appmgr_ipc_client_list[APPMGR_MAX_IPC_CLIENTS_SUPPORTED] = {{0}};
static STATUS AddIPCClientHandleToList(uint32_t ipc_client_version,APPTAG client_info);
static void RemoveIPCClientHandleFromList(IPC_CONNECTED_CLIENT *client);
#endif

static STATUS APPMGRNotifyApplicationVisibilityChangeToClient(_in_ int visibility); 

SYSTEM_STATUS AppMgr_RPC_Server_StartUpRequestHandler(uint32_t req_id, uint8_t *pl, uint32_t pl_sz, IPCUtil_Message *msg)
{
    return OK;
}

SYSTEM_STATUS AppMgr_RPC_Server_StartUpEventListener(uint32_t event_id, uint8_t *pl, uint32_t pl_sz)
{
	APPMGR_ENTRY_DBG(("AppMgr_RPC_Server_StartUpEventListener"));
    switch(event_id)
    {
        case APPMGR_RPC_MSG_ID_ENGINE_STARTED:
			{
            BOOLEAN startApplication = FALSE;
            ULONG url_len = 0;
            pl = IPCUtil_DeserializeUint32(pl, &url_len);
            if(url_len != 0)
            {
                startApplication = TRUE;
            }
            APPMGR_DBG(("Calling AppMgr_Launch_Application_Externally() startApplication[%d] url_len[%ld]", startApplication, url_len));
            AppMgr_Launch_Application_Externally(startApplication);
			}
			break;
        case APPMGR_RPC_MSG_ID_ENGINE_STOPPED:
            {
			APPMGR_DBG(("Calling AppMgr_EngineStopped_Handler()"));
			AppMgr_EngineStopped_Handler();
			}
            break;
        case APPMGR_RPC_MSG_ID_ENGINE_HANGED:
        {
            APPMGR_DBG(("APPMGR_RPC_MSG_ID_ENGINE_HANGED "));
            AppMgr_EngineDestroyed_Handler(event_id);
        }
        break;

        case APPMGR_RPC_MSG_ID_ENGINE_DESTROYED:
        {
            APPMGR_DBG(("APPMGR_RPC_MSG_ID_ENGINE_DESTROYED "));

            AppMgr_HandleCrashEvent(AVCU_COMP_ID, 0);
            AppMgr_EngineDestroyed_Handler(event_id);
			AppMgr_HandleCrashEvent(WEBKIT_COMP_ID, 0); /* instanceID is currently passed as 0,
											        in future some unique identifier should be
											        passed to identify each process instance */
        	}
            break;
        default:
            break;
    }
	APPMGR_EXIT_DBG(("AppMgr_RPC_Server_StartUpEventListener "));
    return SYSTEMUTIL_STATUS_OK;
}



STATUS AppMgr_RPC_Server_ClientHandler(IPC_CLIENT_STATUS msg, IPC_CONNECTED_CLIENT *client_info)
{
	APPMGR_ENTRY_DBG((" AppMgr_RPC_Server_ClientHandler"));
    switch(msg)
    {
        case IPC_CLIENT_CREATED:
            {
                APPMGR_DBG(("Calling AppMgr_ClientCreated_Handler() "));
#ifdef FEATURE_MULTIPLE_APP_CLIENTS_SUPPORT
                AddIPCClientHandleToList(client_info->version,(APPTAG)client_info);
#endif
                AppMgr_ClientCreated_Handler((APPTAG)client_info);
            }
            break;
        case IPC_CLIENT_DESTROYED:
            {
                APPMGR_DBG(("AppMgr_RPC_Server_ClientHandler :: IPC_CLIENT_DESTROYED"));
#ifdef FEATURE_MULTIPLE_APP_CLIENTS_SUPPORT
				if(client_info != NULL)
				{
                	RemoveIPCClientHandleFromList(client_info);
				}
#endif
            }
            break;
        default:
            break;
    }
	APPMGR_EXIT_DBG((" AppMgr_RPC_Server_ClientHandler"));
    return SYSTEMUTIL_STATUS_OK;
}

static STATUS Timer_Handler(void)
{
    APPTAG tag = NULL;
    IPCUtil_Message msg = {0};
    uint16_t out_len = 0;
    STATUS status = ERROR;

	APPMGR_ENTRY_DBG(("Timer_Handler :ENTRY"));
    tag = AppMgrGetExternalEngineTAG();
    if(tag != NULL)
    {
        IPCUtil_AllocateMessage(&msg, 0, 0);
        *(msg.msg_id) = APPMGR_RPC_MSG_ID_ALARM_RESPONSE;

        status = APISendMsgToClient(tag , &msg, IPC_MSG_TYPE_SYNC);
		APPMGR_DBG(("Timer_Handler APISendMsgToClient status [%d]\n", status));

        IPCUtil_FreeMessage(&msg);
    }
	APPMGR_EXIT_DBG((" AppMgr_RPC_Server_ClientHandler"));
    return status;
}

SYSTEM_STATUS AppMgr_RPC_Server_RequestHandler(uint32_t req_id, uint8_t *pl, uint32_t pl_sz, IPCUtil_Message *msg)
{
		APPMGR_ENTRY_DBG((" AppMgr_RPC_Server_RequestHandler"));

        switch(req_id)
        {

            case APPMGR_RPC_MSG_ID_REGISTER_ALARM:
                {
					APPMGR_DBG(("APPMGR_RPC_MSG_ID_REGISTER_ALARM"));
                    uint8_t client_id;
                    uint32_t client_handle;
                    STATUS status = ERROR;
                    uint16_t msg_len = 0;
                    ULONG c_handle = 0;

                    msg_len += sizeof(uint32_t);
                    msg_len += sizeof(uint32_t);

                    pl = IPCUtil_DeserializeUint8(pl, &client_id);
					APPMGR_DBG(("In APPMGR_RPC_MSG_ID_REGISTER_ALARM calling APPMGRRegisterForAlarmEvent() with client_id[%ld]\n",  client_id));
                    status = APPMGRRegisterForAlarmEvent(client_id, Timer_Handler, &c_handle);
                    client_handle = (uint32_t)c_handle;

                    IPCUtil_AllocateMessage(msg, msg_len, 0);
                    *(msg->msg_id) = APPMGR_RPC_MSG_ID_REGISTER_ALARM;
                    IPCUtil_SerializeUint32(msg, status);
                    IPCUtil_SerializeUint32(msg,client_handle);
					APPMGR_DBG(("AppMgr_RPC_Server_RequestHandler() case:APPMGR_RPC_MSG_ID_REGISTER_ALARM status [%d]\n client_handle[%x]\n", status, client_handle));
                }
                break;
            case APPMGR_RPC_MSG_ID_UNREGISTER_ALARM:
                {
					APPMGR_DBG(("APPMGR_RPC_MSG_ID_UNREGISTER_ALARM"));
                    uint32_t client_handle;
                    STATUS status = ERROR;
                    uint16_t msg_len = 0;

                    msg_len += sizeof(uint32_t);

                    pl = IPCUtil_DeserializeUint32(pl, &client_handle);
					APPMGR_DBG(("In APPMGR_RPC_MSG_ID_UNREGISTER_ALARM calling APPMGRUnRegisterForAlarmEvent() with client_handle[%ld]\n",  client_handle));
                    status = APPMGRUnRegisterForAlarmEvent(client_handle);

                    IPCUtil_AllocateMessage(msg, msg_len, 0);
                    *(msg->msg_id) = APPMGR_RPC_MSG_ID_UNREGISTER_ALARM;
                    IPCUtil_SerializeUint32(msg, status);
					APPMGR_DBG(("AppMgr_RPC_Server_RequestHandler() case:APPMGR_RPC_MSG_ID_UNREGISTER_ALARM status [%d]\n ", status));
                }
                break;
            case APPMGR_RPC_MSG_ID_SET_ALARM:
                {
					APPMGR_DBG(("APPMGR_RPC_MSG_ID_SET_ALARM"));
                    uint32_t client_handle;
                    uint32_t duration;
                    STATUS status = ERROR;
                    uint16_t msg_len = 0;

                    msg_len += sizeof(uint32_t);

                    pl = IPCUtil_DeserializeUint32(pl, &client_handle);
                    pl = IPCUtil_DeserializeUint32(pl, &duration);
					APPMGR_DBG(("In APPMGR_RPC_MSG_ID_SET_ALARM calling APPMGRSetAlarmCall() with client_handle[%ld]\n duration[%d]\n",  client_handle, duration));
                    status = APPMGRSetAlarmCall(client_handle, duration);

                    IPCUtil_AllocateMessage(msg, msg_len, 0);
                    *(msg->msg_id) = APPMGR_RPC_MSG_ID_SET_ALARM;
                    IPCUtil_SerializeUint32(msg, status);
					APPMGR_DBG(("AppMgr_RPC_Server_RequestHandler() case:APPMGR_RPC_MSG_ID_SET_ALARM status [%d]\n ", status));
                }
                break;
            case APPMGR_RPC_MSG_ID_INVOKE_OPERATION:
                {
					APPMGR_DBG(("APPMGR_RPC_MSG_ID_INVOKE_OPERATION"));
                    BOOLEAN is_overlay_app_use_off_screen_canvas;
                    uint32_t opId;
                    STATUS status = ERROR;
                    uint16_t msg_len = 0;

                    msg_len += sizeof(uint32_t);
                    msg_len += sizeof(BOOLEAN);

                    pl = IPCUtil_DeserializeUint32(pl, &opId);
					APPMGR_DBG(("In APPMGR_RPC_MSG_ID_SET_ALARM calling APPMGRInvokeOperation() with opId[%ld]\n ",  opId));
                    status = APPMGRInvokeOperation(opId, &is_overlay_app_use_off_screen_canvas);

                    IPCUtil_AllocateMessage(msg, msg_len, 0);
                    *(msg->msg_id) = APPMGR_RPC_MSG_ID_INVOKE_OPERATION;
                    IPCUtil_SerializeUint32(msg, status);
                    IPCUtil_SerializeUint32(msg, is_overlay_app_use_off_screen_canvas);
					APPMGR_DBG(("AppMgr_RPC_Server_RequestHandler() case:APPMGR_RPC_MSG_ID_INVOKE_OPERATION status [%d]\n is_overlay_app_use_off_screen_canvas[%d]\n", status, is_overlay_app_use_off_screen_canvas));
                }
                break;
            case APPMGR_RPC_MSG_ID_HANDLE_DVB_URL:
                {
					APPMGR_DBG(("APPMGR_RPC_MSG_ID_HANDLE_DVB_URL"));
                    uint16_t url_len = 0;
                    uint8_t *url = NULL;
                    uint32_t status = ERROR;
                    uint32_t msg_in_len = 0;
                    uint32_t msg_out_len = 0;

                    pl = IPCUtil_DeserializeUint8(pl, &url_len);
					APPMGR_DBG(("In APPMGR_RPC_MSG_ID_HANDLE_DVB_URL calling APPMGRHandleDVBURL() with url_len[%ld]\n ",  url_len));
                    url = APIMalloc(url_len + 1);
                    if(url != NULL)
                    {
                        pl = IPCUtil_DeSerializeString(pl, url);
                        status = APPMGRHandleDVBURL(url);

                        msg_in_len += sizeof(uint32_t);
                        IPCUtil_AllocateMessage(msg, msg_in_len, 0);
                        *(msg->msg_id) = APPMGR_RPC_MSG_ID_HANDLE_DVB_URL;
                        IPCUtil_SerializeUint32(msg, status);
						APPMGR_DBG(("AppMgr_RPC_Server_RequestHandler() case:APPMGR_RPC_MSG_ID_HANDLE_DVB_URL status [%d]\n url[%s]\n", status, url));
                        APIFree(url);
                    }

                }
                break;
            case APPMGR_RPC_MSG_ID_GET_ISO_639:
                {
					APPMGR_DBG(("APPMGR_RPC_MSG_ID_GET_ISO_639"));
                    uint32_t status = ERROR;
                    uint32_t msg_in_len = 0;
                    uint32_t msg_out_len = 0;
                    ISO639 iso639_language;
                    uint8_t i=0;

                    status = APPMGRGetISO639Language(&iso639_language);
					APPMGR_DBG(("In APPMGR_RPC_MSG_ID_GET_ISO_639 calling APPMGRGetISO639Language() status[%ld]\n ",  status));
                    msg_in_len += sizeof(uint32_t);/*for status*/
                    msg_in_len += sizeof(ISO639);
                    IPCUtil_AllocateMessage(msg, msg_in_len, 0);
                    *(msg->msg_id) = APPMGR_RPC_MSG_ID_GET_ISO_639;

                    IPCUtil_SerializeUint32(msg, status);
                    for(i = 0; i < 3; i++)
                    {
                        IPCUtil_SerializeUint8(msg, (uint8_t)iso639_language.lang[i]);
						APPMGR_DBG(("In AppMgr_RPC_Server_RequestHandler() case:APPMGR_RPC_MSG_ID_GET_ISO_639 value of iso639_language.lang[i][%c] ",  i, iso639_language.lang[i]));
                    }
                }
                break;

#ifdef FEATURE_OVERLAY_APP
                case APPMGR_RPC_MSG_ID_GET_APPLICATION_LIST:
                {
					APPMGR_DBG(("APPMGR_RPC_MSG_ID_GET_APPLICATION_LIST"));
                    STATUS status = ERROR;
                    uint16_t msg_in_len = 0;
                    uint16_t msg_out_len = 0;
                    uint16_t count = 0;
                    int i = 0;
                    APPMGR_APPLICATION_HANDLE app_handle_list[MAX_ALLOWED_SIMULTANEOUS_APPLICATIONS] = {0};
                    APPMGR_APPLICATION_FILTER app_filter = {{0}};
                    pl = IPCUtil_DeserializeUint32(pl,&(app_filter.filter_mask));
                    pl = IPCUtil_DeserializeUint32(pl,&(app_filter.state_mask));
                    pl = IPCUtil_DeserializeUint32(pl,&(app_filter.type_mask));
                    pl = IPCUtil_DeserializeUint32(pl,&(app_filter.execution_mode_mask));
					APPMGR_DBG(("In APPMGR_RPC_MSG_ID_GET_APPLICATION_LIST calling APPMGRGetApplicationList() with parameters"));
					APPMGR_DBG(("app_filter.filter_mask [%x]\n app_filter.state_mask [%x]\n app_filter.type_mask [%x]\n app_filter.execution_mode_mask [%x]\n",	app_filter.filter_mask, \
																																								app_filter.state_mask, \
																																								app_filter.type_mask, \
																																								app_filter.execution_mode_mask));
                    status = APPMGRGetApplicationList(&app_filter, &count, app_handle_list);
APPMGR_DBG(("AppMgr_RPC_Server_RequestHandler-->  APPMGRGetApplicationList--> status [%d]\n", status));

                    if(status == OK)
                    {
                        SYSTEM_STATUS stat;
                        msg_in_len += sizeof(uint32_t);/*for status*/
                        msg_in_len += sizeof(uint16_t);/*for count*/
                        msg_in_len += ( count * sizeof(APPMGR_APPLICATION_HANDLE));/*for whole array*/
                        IPCUtil_AllocateMessage(msg, msg_in_len, msg_out_len);
                        *(msg->msg_id) = APPMGR_RPC_MSG_ID_GET_APPLICATION_LIST;
                        stat = IPCUtil_SerializeUint32(msg, status);
                        stat = IPCUtil_SerializeUint16(msg, count);
						APPMGR_DBG(("AppMgr_RPC_Server_RequestHandler-->  APPMGRGetApplicationList -- count [%d]\n",count));
                        for(i = 0; i < count; i++)
                        {
                            IPCUtil_SerializeUint32(msg, app_handle_list[i]);
							APPMGR_DBG(("AppMgr_RPC_Server_RequestHandler -->  APPMGR_RPC_MSG_ID_GET_APPLICATION_LIST app_handle_list[%d] = [%d]\n", i,app_handle_list[i]));
                        }
                    }

                }
                break;
                case APPMGR_RPC_MSG_ID_GET_APP_ID:
                {
					APPMGR_DBG(("APPMGR_RPC_MSG_ID_GET_APP_ID"));
                    STATUS status = ERROR;
                    uint16_t msg_in_len = 0;
                    uint16_t msg_out_len = 0;
                    uint16_t count = 0;
                    uint8_t app_id[APP_ID_DESCRIPTOR_LEN];
                    uint8_t *url;
                    uint16_t url_len = 0, i =0;

                    pl = IPCUtil_DeserializeUint16(pl,&url_len);
					APPMGR_DBG((" In AppMgr_RPC_Server_RequestHandler() case:APPMGR_RPC_MSG_ID_GET_APP_ID calling APPMGRGetAppId() with url_len [%d]\n ", url_len));
                    url = APIMalloc(url_len);
                    if(url != NULL)
                    {
                        pl = IPCUtil_DeSerializeString(pl, url);
                        status = APPMGRGetAppId(app_id, url);
						APPMGR_DBG((" In AppMgr_RPC_Server_RequestHandler() case:APPMGR_RPC_MSG_ID_GET_APP_ID "));
						APPMGR_DBG((" url[%s]\n status[%d]\n ", url, status));
                        msg_in_len += sizeof(uint32_t);
                        msg_in_len += (APP_ID_DESCRIPTOR_LEN * sizeof(uint8_t));
                        IPCUtil_AllocateMessage(msg, msg_in_len, msg_out_len);
                        *(msg->msg_id) = APPMGR_RPC_MSG_ID_GET_APP_ID;

                        IPCUtil_SerializeUint32(msg, status);
                        IPCUtil_SerializeData(msg, app_id, APP_ID_DESCRIPTOR_LEN);
						for(i = 0; i < APP_ID_DESCRIPTOR_LEN; i++)
						{
							APPMGR_DBG(("app_id[%d]= [%d]\n ", i, app_id[i]));
						}
                        APIFree(url);
                    }
                }
                break;
#endif
                case APPMGR_RPC_MSG_ID_ClEAR_APPLICATION_STACK:
                {
					APPMGR_DBG(("APPMGR_RPC_MSG_ID_GET_APP_ID"));
                    uint32_t status = ERROR;
                    uint32_t msg_in_len = 0;
                    uint32_t msg_out_len = 0;
					APPMGR_DBG((" In AppMgr_RPC_Server_RequestHandler() case:APPMGR_RPC_MSG_ID_ClEAR_APPLICATION_STACK calling APPMGRClearApplicationStack()"));
                    status = APPMGRClearApplicationStack();
                    msg_in_len += sizeof(uint32_t);
                    IPCUtil_AllocateMessage(msg, msg_in_len, msg_out_len);
                    *(msg->msg_id) = APPMGR_RPC_MSG_ID_ClEAR_APPLICATION_STACK;
					APPMGR_DBG((" In AppMgr_RPC_Server_RequestHandler() case:APPMGR_RPC_MSG_ID_ClEAR_APPLICATION_STACK"));
					APPMGR_DBG(("APPMGRClearApplicationStack return status[%d]\n ", status));
                    IPCUtil_SerializeUint32(msg, status);
                }
                break;

#ifdef FEATURE_OVERLAY_APP
                case APPMGR_RPC_MSG_ID_GET_OVERLAY_APP_STATE:
                {
					APPMGR_DBG(("APPMGR_RPC_MSG_ID_GET_OVERLAY_APP_STATE"));
                    uint32_t status = OK;
                    uint16_t msg_in_len = 0;
                    uint16_t msg_out_len = 0;
                    uint32_t app_state = APPMGR_APP_STATE_LAST;
					APPMGR_DBG((" In AppMgr_RPC_Server_RequestHandler() case:APPMGR_RPC_MSG_ID_GET_OVERLAY_APP_STATE calling APPMGRGetOverlayAppState()"));
                    app_state = APPMGRGetOverlayAppState();
                    msg_in_len += sizeof(uint32_t);
                    msg_in_len += sizeof(uint32_t);
                    IPCUtil_AllocateMessage(msg, msg_in_len, msg_out_len);
                    *(msg->msg_id) = APPMGR_RPC_MSG_ID_GET_OVERLAY_APP_STATE;

                    IPCUtil_SerializeUint32(msg, status);
                    IPCUtil_SerializeUint32(msg, app_state);
					APPMGR_DBG(("APPMGRGetOverlayAppState return status[%d]\n app_state[%d]\n ", status, app_state));
                }
                break;
#endif
                case APPMGR_RPC_MSG_ID_SET_ALARM_CALL:
                {
					APPMGR_DBG(("APPMGR_RPC_MSG_ID_SET_ALARM_CALL"));
                    uint32_t status = ERROR;
                    uint16_t msg_in_len = 0;
                    uint16_t msg_out_len = 0;
                    uint32_t client_handle = 0;
                    uint32_t duration = 0;

                    pl = IPCUtil_DeserializeInt32(pl,&client_handle);
                    pl = IPCUtil_DeserializeInt32(pl,&duration);
					APPMGR_DBG((" In AppMgr_RPC_Server_RequestHandler() case:APPMGR_RPC_MSG_ID_SET_ALARM_CALL calling APPMGRSetAlarmCall()"));
                    status = APPMGRSetAlarmCall(client_handle, duration);
                    msg_in_len += sizeof(uint32_t);
                    IPCUtil_AllocateMessage(msg, msg_in_len, msg_out_len);
                    *(msg->msg_id) = APPMGR_RPC_MSG_ID_SET_ALARM_CALL;

                    IPCUtil_SerializeUint32(msg, status);
					APPMGR_DBG(("APPMGRSetAlarmCall return status[%d]\n ", status));
                }
                break;

#ifdef FEATURE_OVERLAY_APP
                case APPMGR_RPC_MSG_ID_GET_APPLICATION_INFO:
                {
					APPMGR_DBG(("APPMGR_RPC_MSG_ID_GET_APPLICATION_INFO"));
                    STATUS status = ERROR;
                    uint16_t msg_in_len = 0;

                    APPMGR_APPLICATION_HANDLE application_handle;
                    APPMGR_APPLICATION_INFO application_info = {{0}};

                    pl = IPCUtil_DeserializeUint32(pl,&application_handle);
					APPMGR_DBG((" In AppMgr_RPC_Server_RequestHandler() case:APPMGR_RPC_MSG_ID_GET_APPLICATION_INFO calling APPMGRGetApplicationInfo() application_handle[%d]\n", application_handle));

                    status = APPMGRGetApplicationInfo(application_handle,&application_info);
					APPMGR_DBG((" In AppMgr_RPC_Server_RequestHandler() case:APPMGR_RPC_MSG_ID_GET_APPLICATION_INFO APPMGRGetApplicationInfo() return status[%d]\n", status));

                    msg_in_len += sizeof(uint32_t);

                    msg_in_len += sizeof(uint16_t); /* for rectangle.x */
                    msg_in_len += sizeof(uint16_t); /* for rectangle.y */
                    msg_in_len += sizeof(uint16_t); /* for rectangle.height */
                    msg_in_len += sizeof(uint16_t); /* for rectangle.weidth */
                    msg_in_len += sizeof(uint32_t); /* for application_id */
                    msg_in_len += sizeof(uint32_t); /* for provider_id */
                    msg_in_len += sizeof(uint16_t); /*for url length*/
                    if(strlen(application_info.url) < APPMGR_MAX_FONT_FACE_NAME_BUFFER_SIZE)
                    msg_in_len += APPMGR_MAX_FONT_FACE_NAME_BUFFER_SIZE;
                    msg_in_len += sizeof(uint32_t); /* for is_full_screen */
                    msg_in_len += sizeof(uint32_t); /* for default_application */
                    msg_in_len += sizeof(uint32_t); /* for application_handle */
                    msg_in_len += sizeof(uint16_t); /* for appTag */
                    msg_in_len += sizeof(uint32_t); /* for current_state */
                    msg_in_len += sizeof(uint32_t); /* for previous_state */
                    msg_in_len += sizeof(uint32_t); /* for is_service_bound */
                    msg_in_len += sizeof(uint32_t); /* engine_type */
                    msg_in_len += sizeof(uint16_t); /* for overlay_input_rect rectangle.x */
                    msg_in_len += sizeof(uint16_t); /* for overlay_input_rect rectangle.y */
                    msg_in_len += sizeof(uint16_t); /* for overlay_input_rect rectangle.height */
                    msg_in_len += sizeof(uint16_t); /* for overlay_input_rect rectangle.weidth */
                    msg_in_len += sizeof(uint16_t); /* for overlay_output_rect rectangle.x */
                    msg_in_len += sizeof(uint16_t); /* for overlay_output_rect rectangle.y */
                    msg_in_len += sizeof(uint16_t); /* for overlay_output_rect rectangle.height */
                    msg_in_len += sizeof(uint16_t); /* for overlay_output_rect rectangle.weidth */

                    IPCUtil_AllocateMessage(msg, msg_in_len, 0);
                    *(msg->msg_id) = APPMGR_RPC_MSG_ID_GET_APPLICATION_INFO;

                    IPCUtil_SerializeUint32(msg, status);
                    IPCUtil_SerializeUint16(msg,application_info.overlay_rect.x);
                    IPCUtil_SerializeUint16(msg,application_info.overlay_rect.y);
                    IPCUtil_SerializeUint16(msg,application_info.overlay_rect.height);
                    IPCUtil_SerializeUint16(msg,application_info.overlay_rect.width);
                    IPCUtil_SerializeUint32(msg,application_info.application_id);
                    IPCUtil_SerializeUint32(msg,application_info.provider_id);

                    if(strlen(application_info.url) < APPMGR_MAX_FONT_FACE_NAME_BUFFER_SIZE)
                    {
                        IPCUtil_SerializeUint16(msg, (strlen(application_info.url) + 1));
                        IPCUtil_SerializeString(msg, application_info.url);
                    }
                    else
                    {
                        UBYTE tempBuffer[APPMGR_MAX_FONT_FACE_NAME_BUFFER_SIZE] = {0};
                        memcpy(tempBuffer, application_info.url, APPMGR_MAX_FONT_FACE_NAME_BUFFER_SIZE-1);
                        tempBuffer[APPMGR_MAX_FONT_FACE_NAME_BUFFER_SIZE-1] = NULL;
                        IPCUtil_SerializeUint16(msg, (APPMGR_MAX_FONT_FACE_NAME_BUFFER_SIZE-1));
                        IPCUtil_SerializeString(msg, tempBuffer);
                    }

                    IPCUtil_SerializeUint32(msg,application_info.is_full_screen);
                    IPCUtil_SerializeUint32(msg,application_info.default_application);
                    IPCUtil_SerializeUint32(msg,application_info.application_handle);
                    IPCUtil_SerializeUint16(msg,application_info.appTag);
                    IPCUtil_SerializeUint32(msg,application_info.current_state);
                    IPCUtil_SerializeUint32(msg,application_info.previous_state);
                    IPCUtil_SerializeUint32(msg,application_info.is_service_bound);

                    IPCUtil_SerializeUint32(msg,application_info.engine_type);
                    IPCUtil_SerializeUint16(msg,application_info.overlay_input_rect.x);
                    IPCUtil_SerializeUint16(msg,application_info.overlay_input_rect.y);
                    IPCUtil_SerializeUint16(msg,application_info.overlay_input_rect.height);
                    IPCUtil_SerializeUint16(msg,application_info.overlay_input_rect.width);

                    IPCUtil_SerializeUint16(msg,application_info.overlay_output_rect.x);
                    IPCUtil_SerializeUint16(msg,application_info.overlay_output_rect.y);
                    IPCUtil_SerializeUint16(msg,application_info.overlay_output_rect.height);
                    IPCUtil_SerializeUint16(msg,application_info.overlay_output_rect.width);
					APPMGR_DBG(("AppMgr_RPC_Server_RequestHandler() case:APPMGR_RPC_MSG_ID_GET_APPLICATION_INFO serialising application_info.overlay_rect.x [%d]\n application_info.overlay_rect.y [%d]\n application_info.overlay_rect.height [%d]\n application_info.overlay_rect.width [%d]\n",	application_info.overlay_rect.x, \
																																																											application_info.overlay_rect.y, \
																																																											application_info.overlay_rect.height, \
																																																											application_info.overlay_rect.width));
					APPMGR_DBG(("AppMgr_RPC_Server_RequestHandler() case:APPMGR_RPC_MSG_ID_GET_APPLICATION_INFO serialising application_info.application_id [%ld]\n application_info.provider_id [%d]\n application_info.url[%s]\n", application_info.application_id, application_info.provider_id, application_info.url));
					APPMGR_DBG(("AppMgr_RPC_Server_RequestHandler() case:APPMGR_RPC_MSG_ID_GET_APPLICATION_INFO serialising application_info.is_full_screen [%ld]\n application_info.default_application [%ld]\n application_info.application_handle [%ld]\n application_info.appTag [%ld]\n ",	application_info.is_full_screen, \
																																																												application_info.default_application, \
																																																												application_info.application_handle, \
																																																												application_info.appTag ));
   					APPMGR_DBG(("AppMgr_RPC_Server_RequestHandler() case:APPMGR_RPC_MSG_ID_GET_APPLICATION_INFO serialising application_info.current_state [%ld]\n application_info.previous_state [%ld]\n application_info.is_service_bound [%ld]\n application_info.engine_type [%ld]\n ",	application_info.current_state, \
																																																										application_info.previous_state, \
																																																										application_info.is_service_bound, \
																																																										application_info.engine_type ));
					APPMGR_DBG(("AppMgr_RPC_Server_RequestHandler() case:APPMGR_RPC_MSG_ID_GET_APPLICATION_INFO serialising application_info.overlay_input_rect.x [%ld]\n application_info.overlay_input_rect.y [%ld]\n application_info.overlay_input_rect.height [%ld]\n application_info.engine_type [%ld]\n ",	application_info.overlay_input_rect.x, \
																																																																application_info.overlay_input_rect.y, \
																																																																application_info.overlay_input_rect.height, \
																																																																application_info.overlay_input_rect.width ));
					APPMGR_DBG(("AppMgr_RPC_Server_RequestHandler() case:APPMGR_RPC_MSG_ID_GET_APPLICATION_INFO serialising application_info.overlay_output_rect.x [%ld]\n application_info.overlay_output_rect.y [%ld]\n application_info.overlay_output_rect.height [%ld]\n application_info.overlay_output_rect.width [%ld]\n ",	application_info.overlay_output_rect.x, \
																																																																				application_info.overlay_output_rect.y, \
																																																																				application_info.overlay_output_rect.height, \
																																																																				application_info.overlay_output_rect.width ));

                }
                break;
                case APPMGR_RPC_MSG_ID_OVERLAY_APPLICATION_HANDLE:
                {
					APPMGR_DBG(("APPMGR_RPC_MSG_ID_OVERLAY_APPLICATION_HANDLE"));
                    STATUS status = ERROR;
                    uint16_t msg_in_len = 0;
                    APPMGR_APPLICATION_HANDLE application_handle;

					APPMGR_DBG((" In AppMgr_RPC_Server_RequestHandler() case:APPMGR_RPC_MSG_ID_OVERLAY_APPLICATION_HANDLE calling APPMGROverlayApplicationHandle()"));
                    status = APPMGROverlayApplicationHandle(&application_handle);

                    msg_in_len +=sizeof(uint32_t);
                    msg_in_len +=sizeof(APPMGR_APPLICATION_HANDLE);

                    IPCUtil_AllocateMessage(msg, msg_in_len, 0);
                    *(msg->msg_id) = APPMGR_RPC_MSG_ID_OVERLAY_APPLICATION_HANDLE;

                    IPCUtil_SerializeUint32(msg, status);
                    IPCUtil_SerializeUint32(msg,application_handle);
					APPMGR_DBG(("AppMgr_RPC_Server_RequestHandler()APPMGROverlayApplicationHandle return status[%d]\n application_handle[%ld]\n ", status, application_handle));
                }
                break;
                case APPMGR_RPC_MSG_ID_APPLICATION_SEND_MESSAGE:
                {
					APPMGR_DBG(("APPMGR_RPC_MSG_ID_APPLICATION_SEND_MESSAGE"));
                    STATUS status = ERROR;
                    uint16_t msg_in_len = 0;
                    APPMGR_APPLICATION_HANDLE reciever_app_handle;
                    APPMGR_APPLICATION_HANDLE sender_app_handle;
                    uint8_t *messge = NULL;
                    uint32_t message_size = 0;
                    void *addr = NULL;
                    int        fd;

                    pl = IPCUtil_DeserializeUint32(pl,&reciever_app_handle);
                    pl = IPCUtil_DeserializeUint32(pl,&sender_app_handle);
                    pl = IPCUtil_DeserializeUint32(pl,&message_size);
					APPMGR_DBG(("AppMgr_RPC_Server_RequestHandler() case:APPMGR_RPC_MSG_ID_APPLICATION_SEND_MESSAGE reciever_app_handle[%ld]\n sender_app_handle[%ld]\n message_size[%ld]\n", reciever_app_handle, sender_app_handle, message_size));

                    messge = APIMalloc(message_size);

                    if(messge != NULL)
                    {
                        fd = shm_open(APPMGR_SHM_APPLICATION_SEND_MESSAGE_KEY, O_RDONLY, 0777);
                        if (fd == -1)
                        {
                            APPMGR_ERROR_DBG(("shm_open failed\n"));
                        }
                        else
                        {
                            addr = mmap(0, message_size, PROT_READ,
                                       MAP_SHARED, fd, 0);
                            if (addr == (void *) -1)
                            {
                                APPMGR_ERROR_DBG(("mmap failed\n"));
                                addr = NULL;
                            }
                            else
                            {
                                memcpy(messge, addr, message_size);
                                status = APPMGRApplicationSendMessage(reciever_app_handle, sender_app_handle, messge, message_size);
                            }
                        }
                    }

                    APPMGR_DBG(("AppMgr_RPC_Server_RequestHandler() APPMGR_RPC_MSG_ID_APPLICATION_SEND_MESSAGE APPMGRApplicationSendMessage return status[%d]\n", status));
                    msg_in_len += sizeof(uint32_t);
                    IPCUtil_AllocateMessage(msg, msg_in_len, 0);
                    *(msg->msg_id) = APPMGR_RPC_MSG_ID_APPLICATION_SEND_MESSAGE;

                    IPCUtil_SerializeUint32(msg, status);
                    APIFree(messge);
                }
                break;
                case APPMGR_RPC_MSG_ID_APPLICATION_SET_FOCUS:
                {
					APPMGR_DBG(("APPMGR_RPC_MSG_ID_APPLICATION_SET_FOCUS"));
                    STATUS status = ERROR;
                    uint16_t msg_in_len = 0;
                    APPMGR_APPLICATION_HANDLE application_handle;
                    BOOLEAN focus;

                    pl = IPCUtil_DeserializeUint32(pl,&application_handle);
                    pl = IPCUtil_DeserializeUint32(pl,&focus);

                    status = APPMGRApplicationSetFocus(application_handle, focus);
					APPMGR_DBG(("AppMgr_RPC_Server_RequestHandler() APPMGR_RPC_MSG_ID_APPLICATION_SET_FOCUS called APPMGRApplicationSetFocus application_handle [%d]\n focus[%d]\n", application_handle, focus));
                    msg_in_len += sizeof(uint32_t);
                    IPCUtil_AllocateMessage(msg, msg_in_len, 0);
                    *(msg->msg_id) = APPMGR_RPC_MSG_ID_APPLICATION_SET_FOCUS;

                    IPCUtil_SerializeUint32(msg, status);
                }
                break;
                case APPMGR_RPC_MSG_ID_RESTORE_APPLICATION:
                {
                    STATUS status = ERROR;
                    uint16_t msg_in_len = 0;
                    APPMGR_APPLICATION_HANDLE application_handle;
                    BOOLEAN focus;

					APPMGR_DBG(("APPMGR_RPC_MSG_ID_RESTORE_APPLICATION"));
                    pl = IPCUtil_DeserializeUint32(pl,&application_handle);
                    pl = IPCUtil_DeserializeUint32(pl,&focus);

                    status = APPMGRRestoreApplication(application_handle, focus);
					APPMGR_DBG(("AppMgr_RPC_Server_RequestHandler() APPMGR_RPC_MSG_ID_RESTORE_APPLICATION called APPMGRRestoreApplication application_handle [%d]\n focus[%d]\n", application_handle, focus));
                    msg_in_len += sizeof(uint32_t);
                    IPCUtil_AllocateMessage(msg, msg_in_len, 0);
                    *(msg->msg_id) = APPMGR_RPC_MSG_ID_RESTORE_APPLICATION;

                    IPCUtil_SerializeUint32(msg, status);
                }
                break;
                case APPMGR_RPC_MSG_ID_MINIMIZE_APPLICATION:
                {
					APPMGR_DBG(("APPMGR_RPC_MSG_ID_MINIMIZE_APPLICATION"));
                    STATUS status = ERROR;
                    uint16_t msg_in_len = 0;
                    uint16_t msg_out_len = 0;
                    APPMGR_APPLICATION_HANDLE application_handle;

                    pl = IPCUtil_DeserializeUint32(pl,&application_handle);

                    status = APPMGRMinimizeApplication(application_handle);
					APPMGR_DBG(("AppMgr_RPC_Server_RequestHandler() case:APPMGR_RPC_MSG_ID_MINIMIZE_APPLICATION called APPMGRMinimizeApplication() application_handle [%d]\n status [%d]\n ", application_handle, status));
                    msg_in_len += sizeof(uint32_t);
                    IPCUtil_AllocateMessage(msg, msg_in_len, msg_out_len);
                    *(msg->msg_id) = APPMGR_RPC_MSG_ID_MINIMIZE_APPLICATION;

                    IPCUtil_SerializeUint32(msg, status);
                }
                break;
                case APPMGR_RPC_MSG_ID_APPLICATION_DESTROY_MESSAGE:
                {
					APPMGR_DBG(("APPMGR_RPC_MSG_ID_APPLICATION_DESTROY_MESSAGE"));
                    STATUS status = ERROR;
                    uint16_t msg_in_len = 0;
                    uint16_t msg_out_len = 0;
                    APPMGR_APPLICATION_MESSAGE_ID message_id;

                    pl = IPCUtil_DeserializeUint32(pl,&message_id);

                    status = APPMGRApplicationDestroyMessage(message_id);
					APPMGR_DBG(("AppMgr_RPC_Server_RequestHandler() case:APPMGR_RPC_MSG_ID_APPLICATION_DESTROY_MESSAGE called APPMGRApplicationDestroyMessage() message_id [%d]\n status [%d]\n ", message_id, status));

                    msg_in_len += sizeof(uint32_t);
                    IPCUtil_AllocateMessage(msg, msg_in_len, msg_out_len);
                    *(msg->msg_id) = APPMGR_RPC_MSG_ID_APPLICATION_DESTROY_MESSAGE;

                    IPCUtil_SerializeUint32(msg, status);
                }
                break;

#ifdef FEATURE_HID_SUPPORT
                case APPMGR_RPC_MSG_ID_GET_HID_DEVICE_INFO:
                {
                    APPMGR_DBG(("APPMGR_RPC_MSG_ID_GET_HID_DEVICE_INFO"));
                    uint32_t status = ERROR;
                    uint16_t msg_in_len = 0;
                    uint16_t msg_out_len = 0;
                    APPMGR_HID_DEVICE_INFO hid_dev_info[APPMGR_MAX_HID_DEVICE] = {0};
                    USHORT num_of_device = 0;
                    USHORT device_index = 0;

                    pl = IPCUtil_DeserializeUint32(pl,&num_of_device);
                    status = APPMGRGetHIDDeviceInfo(&hid_dev_info,&num_of_device);
                    msg_in_len += sizeof(uint32_t); /* Status */
                    msg_in_len += sizeof(uint32_t); /* num of devices */

                    for(device_index = 0; device_index < num_of_device; device_index++)
                    {
                        msg_in_len += sizeof(uint32_t); /* device class */
                        msg_in_len += sizeof(uint32_t); /* protocol */
                        msg_in_len += APPMGR_MAX_DEVICE_NAME_LEN; /* device name */
                    }

                    IPCUtil_AllocateMessage(msg, msg_in_len, msg_out_len);
                    *(msg->msg_id) = APPMGR_RPC_MSG_ID_GET_HID_DEVICE_INFO;

                    IPCUtil_SerializeUint32(msg, status);
                    IPCUtil_SerializeUint32(msg, num_of_device);
                    for(device_index = 0; device_index < num_of_device; device_index++)
                    {
                        IPCUtil_SerializeUint32(msg, hid_dev_info[device_index].device_class);
                        IPCUtil_SerializeUint32(msg, hid_dev_info[device_index].protocol);
                        IPCUtil_SerializeString(msg, hid_dev_info[device_index].device_name);
                    }
					APPMGR_DBG(("APPMGRGetHIDDeviceInfo return status[%d]\n ", status));
                }
                break;
#endif /* FEATURE_HID_SUPPORT */

#endif
                case APPMGR_RPC_MSG_ID_SHOW_LOADING_ICON:
                {
					APPMGR_DBG(("APPMGR_RPC_MSG_ID_SHOW_LOADING_ICON"));
                    uint32_t status = ERROR;
                    uint16_t msg_in_len = 0;

                    status = APPMGRShowLoadingIcon();
					APPMGR_DBG(("AppMgr_RPC_Server_RequestHandler() case:APPMGR_RPC_MSG_ID_SHOW_LOADING_ICON called APPMGRShowLoadingIcon() status [%d]\n ", status));
                    msg_in_len += sizeof(uint32_t);

                    IPCUtil_AllocateMessage(msg, msg_in_len, 0);
                    *(msg->msg_id) = APPMGR_RPC_MSG_ID_SHOW_LOADING_ICON;

                    IPCUtil_SerializeUint32(msg, status);
                }
                break;
                case APPMGR_RPC_MSG_ID_HIDE_LOADING_ICON:
                {
					APPMGR_DBG(("APPMGR_RPC_MSG_ID_HIDE_LOADING_ICON"));
                    uint32_t status = ERROR;
                    uint16_t msg_in_len = 0;

                    status = APPMGRHideLoadingIcon();
					APPMGR_DBG(("AppMgr_RPC_Server_RequestHandler() case:APPMGR_RPC_MSG_ID_HIDE_LOADING_ICON called APPMGRHideLoadingIcon() status [%d]\n ", status));
                    msg_in_len += sizeof(uint32_t);

                    IPCUtil_AllocateMessage(msg, msg_in_len, 0);
                    *(msg->msg_id) = APPMGR_RPC_MSG_ID_HIDE_LOADING_ICON;

                    IPCUtil_SerializeUint32(msg, status);
                }
                break;
#ifdef FEATURE_OVERLAY_APP
                case APPMGR_RPC_MSG_ID_SET_APPLICATION_BOUNDS:
                {
					APPMGR_DBG(("APPMGR_RPC_MSG_ID_SET_APPLICATION_BOUNDS"));
                    STATUS status = ERROR;
                    uint16_t msg_in_len = 0;
                    APPMGR_APPLICATION_HANDLE application_handle;
                    APPMGR_RECTANGLE rect_bounds;


                    pl = IPCUtil_DeserializeUint32(pl,&application_handle);
                    pl = IPCUtil_DeserializeUint16(pl,&rect_bounds.x);
                    pl = IPCUtil_DeserializeUint16(pl,&rect_bounds.y);
                    pl = IPCUtil_DeserializeUint16(pl,&rect_bounds.height);
                    pl = IPCUtil_DeserializeUint16(pl,&rect_bounds.width);

					APPMGR_DBG(("AppMgr_RPC_Server_RequestHandler() --> case:APPMGR_RPC_MSG_ID_SET_APPLICATION_BOUNDS application_handle[%d]\n rect_bounds.x[%d]\n rect_bounds.y[%d]\n rect_bounds.height[%d]\n rect_bounds.width[%d]\n",	application_handle, \
																																																			rect_bounds.x, \
																																																			rect_bounds.y, \
																																																			rect_bounds.height, \
																																																			rect_bounds.width));

                    status = APPMGRSetApplicationBounds(application_handle, &rect_bounds);
					APPMGR_DBG(("AppMgr_RPC_Server_RequestHandler() --> APPMGRSetApplicationBounds() return status[%d]\n", status));
                    msg_in_len += sizeof(uint32_t);

                    IPCUtil_AllocateMessage(msg, msg_in_len, 0);
                    *(msg->msg_id) = APPMGR_RPC_MSG_ID_SET_APPLICATION_BOUNDS;

                    IPCUtil_SerializeUint32(msg, status);
                }
                break;
#endif
                case APPMGR_RPC_MSG_ID_GET_FONT_DETAILS:
                {
					APPMGR_DBG(("APPMGR_RPC_MSG_ID_GET_FONT_DETAILS"));
                    uint32_t status = ERROR;
                    uint32_t msg_in_len = 0;
                    uint32_t msg_out_len = 0;
                    uint32_t f_index = 0;
                    uint16_t font_index = 0;
                    uint8_t  pointSize = 0;
                    uint8_t charSet = 0;
                    uint8_t  *fontFaceName = NULL;


                    pl = IPCUtil_DeserializeUint32(pl,&f_index);
                    font_index = (uint16_t)f_index;
                    status = APPMGRGetFontDetails(font_index, &pointSize, &charSet, &fontFaceName);
					APPMGR_DBG(("AppMgr_RPC_Server_RequestHandler() --> calling APPMGRGetFontDetails() return status[%d]\n font_index[%d]\n", status, font_index));

                    msg_in_len += sizeof(uint32_t); /* for return status*/
                    msg_in_len += sizeof(uint8_t);
                    msg_in_len += sizeof(uint8_t); /*for size of charset*/
                    msg_in_len += sizeof(uint16_t);
                    msg_in_len += strlen(fontFaceName) + 1;


                    IPCUtil_AllocateMessage(msg, msg_in_len, msg_out_len);
                    *(msg->msg_id) = APPMGR_RPC_MSG_ID_GET_FONT_DETAILS;



                    IPCUtil_SerializeUint32(msg, status);
                    IPCUtil_SerializeUint8(msg, pointSize);
                    IPCUtil_SerializeUint8(msg, charSet);

                    if(strlen(fontFaceName) < APPMGR_MAX_FONT_FACE_NAME_BUFFER_SIZE)
                    {
                        IPCUtil_SerializeUint16(msg, strlen(fontFaceName));
                        IPCUtil_SerializeString(msg, fontFaceName);
                    }
                    else
                    {
                        UBYTE tempBuffer[APPMGR_MAX_FONT_FACE_NAME_BUFFER_SIZE] = {0};
                        memcpy(tempBuffer, fontFaceName, APPMGR_MAX_FONT_FACE_NAME_BUFFER_SIZE-1);
                        tempBuffer[APPMGR_MAX_FONT_FACE_NAME_BUFFER_SIZE-1] = NULL;
                        IPCUtil_SerializeUint16(msg, (APPMGR_MAX_FONT_FACE_NAME_BUFFER_SIZE-1));
                        IPCUtil_SerializeString(msg, tempBuffer);
                    }
					APPMGR_DBG(("APPMGRGetFontDetails pointSize[%ld]\n charSet [%d]\n buffer_len[%d]\n fontFaceName[%d]\n", pointSize, charSet, APPMGR_MAX_FONT_FACE_NAME_BUFFER_SIZE, fontFaceName));
                }
                break;
                case APPMGR_RPC_MSG_ID_GET_CURRENT_XCONNECTION:
                {
					APPMGR_DBG(("APPMGR_RPC_MSG_ID_GET_CURRENT_XCONNECTION"));
                    STATUS status = ERROR;
                    uint16_t msg_in_len = 0;
                    TAG XCONNECTION;

                    msg_in_len += sizeof(uint32_t); /* for return status*/
                    msg_in_len += sizeof(uint32_t);

                    IPCUtil_AllocateMessage(msg, msg_in_len, 0);
                    *(msg->msg_id) = APPMGR_RPC_MSG_ID_GET_CURRENT_XCONNECTION;
                    status = APPMGRGetCurrentXConnection(&XCONNECTION);
					APPMGR_DBG(("AppMgr_RPC_Server_RequestHandler() --> called APPMGRGetCurrentXConnection() pointSize[%ld]\n status[%d]\n XCONNECTION[%d]\n", status, XCONNECTION));
                    IPCUtil_SerializeUint32(msg, status);
                    IPCUtil_SerializeUint32(msg, XCONNECTION);
                }
                break;
                case APPMGR_RPC_MSG_ID_ENQUIRY_GET_SERVICE_TYPE:
                {
					APPMGR_DBG(("APPMGR_RPC_MSG_ID_GET_CURRENT_XCONNECTION"));
                    STATUS status = ERROR;
                    uint16_t msg_in_len = 0;
                    SERVICE_REF service_ref;
                    uint8_t  service_type;

                    pl = IPCUtil_DeserializeUint16(pl,&(service_ref.service_id));
                    pl = IPCUtil_DeserializeUint16(pl,&(service_ref.transport_stream_id));
                    pl = IPCUtil_DeserializeUint16(pl,&(service_ref.original_network_id));
					APPMGR_DBG(("AppMgr_RPC_Server_RequestHandler() --> calling APPMGREnquiryGetServiceType() with service_ref.service_id [%d]\n service_ref.transport_stream_id [%d]\n service_ref.original_network_id [%d]\n", service_ref.service_id, service_ref.transport_stream_id, service_ref.original_network_id));
                    status = APPMGREnquiryGetServiceType(&service_ref,&service_type);

                    msg_in_len += sizeof(uint32_t); /* for return status*/
                    msg_in_len += sizeof(uint8_t);
                    IPCUtil_AllocateMessage(msg, msg_in_len, 0);
                    *(msg->msg_id) = APPMGR_RPC_MSG_ID_ENQUIRY_GET_SERVICE_TYPE;

                    IPCUtil_SerializeUint32(msg, status);
                    IPCUtil_SerializeUint8(msg, service_type);
					APPMGR_DBG(("APPMGREnquiryGetServiceType status[%d]\n service_type [%d]\n", status, service_type));
                }
                break;
                case APPMGR_RPC_MSG_ID_ENQUIRY_GET_SERVICE_PROVIDER:
                {
                    STATUS status = ERROR;
                    uint16_t msg_in_len = 0;
                    SERVICE_REF service_ref;
                    uint8_t  *provider;
                    uint8_t max_size;
                    uint16_t buff_len = 0;
					APPMGR_DBG(("APPMGR_RPC_MSG_ID_ENQUIRY_GET_SERVICE_PROVIDER"));

                    pl = IPCUtil_DeserializeUint16(pl,&(service_ref.service_id));
                    pl = IPCUtil_DeserializeUint16(pl,&(service_ref.transport_stream_id));
                    pl = IPCUtil_DeserializeUint16(pl,&(service_ref.original_network_id));

                    pl = IPCUtil_DeserializeUint8(pl,&max_size);
					APPMGR_DBG(("AppMgr_RPC_Server_RequestHandler() --> calling APPMGREnquiryGetServiceProvider() with service_ref.service_id [%d]\n service_ref.transport_stream_id [%d]\n service_ref.original_network_id [%d]\n max size[%d]\n", service_ref.service_id, service_ref.transport_stream_id, service_ref.original_network_id, max_size));

                    provider = APIMalloc(max_size);

                    status = APPMGREnquiryGetServiceProvider(&service_ref, provider, max_size);

                    msg_in_len += sizeof(uint32_t); /* for return status*/
                    msg_in_len += max_size;

                    IPCUtil_AllocateMessage(msg, msg_in_len, 0);
                    *(msg->msg_id) = APPMGR_RPC_MSG_ID_ENQUIRY_GET_SERVICE_PROVIDER;
                    IPCUtil_SerializeUint32(msg, status);
                    IPCUtil_SerializeString(msg, provider);
					APPMGR_DBG(("APPMGREnquiryGetServiceProvider status[%d]\n provider [%s]\n", status, provider));
                    APIFree(provider);
                }
                break;
                case APPMGR_RPC_MSG_ID_ENQUIRY_GET_SERVICE_INFO:
                {

                    STATUS status = ERROR;
                    uint16_t msg_in_len = 0;
                    SERVICE_REF service_ref;
                    SERV_INFO service_info;
					APPMGR_DBG(("APPMGR_RPC_MSG_ID_ENQUIRY_GET_SERVICE_INFO"));

                    pl = IPCUtil_DeserializeUint16(pl,&service_ref.service_id);
                    pl = IPCUtil_DeserializeUint16(pl,&service_ref.transport_stream_id);
                    pl = IPCUtil_DeserializeUint16(pl,&service_ref.original_network_id);
					APPMGR_DBG(("AppMgr_RPC_Server_RequestHandler() --> calling APPMGREnquiryGetServiceInfo() with service_ref.service_id [%d]\n service_ref.transport_stream_id [%d]\n service_ref.original_network_id [%d]\n", service_ref.service_id, service_ref.transport_stream_id, service_ref.original_network_id));
                    msg_in_len += sizeof(uint32_t); /* for return status*/
                    msg_in_len += sizeof(SERV_INFO);

                    IPCUtil_AllocateMessage(msg, msg_in_len, 0);
                    *(msg->msg_id) = APPMGR_RPC_MSG_ID_ENQUIRY_GET_SERVICE_INFO;

                    status = APPMGREnquiryGetServiceInfo(&service_ref,&service_info);

                    IPCUtil_SerializeUint32(msg, status);
                    IPCUtil_SerializeUint8(msg, service_info.eitsc_flag);
                    IPCUtil_SerializeUint8(msg, service_info.eitpf_flag);
                    IPCUtil_SerializeUint8(msg, service_info.free_ca_mode);
                    IPCUtil_SerializeUint8(msg, service_info.running_status);
					APPMGR_DBG(("APPMGREnquiryGetServiceInfo status[%d]\n service_info.eitsc_flag [%d]\n service_info.eitpf_flag [%d]\n service_info.free_ca_mode [%d]\n service_info.running_status [%d]\n", status, service_info.eitsc_flag, service_info.eitpf_flag, service_info.free_ca_mode, service_info.running_status));

                }
                break;
                case APPMGR_RPC_MSG_ID_ENQUIRY_SERVICE_REF_TO_PSEUDO_CH:
                {
                    STATUS status = ERROR;
                    uint16_t msg_in_len = 0;
                    SERVICE_REF service_ref;
                    uint16_t ch_no;
                    TABLE_TYPE table;
					APPMGR_DBG(("APPMGR_RPC_MSG_ID_ENQUIRY_GET_SERVICE_INFO"));

                    pl = IPCUtil_DeserializeUint16(pl,&service_ref.service_id);
                    pl = IPCUtil_DeserializeUint16(pl,&service_ref.transport_stream_id);
                    pl = IPCUtil_DeserializeUint16(pl,&service_ref.original_network_id);

                    pl = IPCUtil_DeserializeUint32(pl,&table);
					APPMGR_DBG(("AppMgr_RPC_Server_RequestHandler() --> calling APPMGREnquiryServiceRefToPseudoCh() with service_ref.service_id [%d]\n service_ref.transport_stream_id [%d]\n service_ref.original_network_id [%d]\n table[%d]\n",  service_ref.service_id, \
																																																											service_ref.transport_stream_id, \
																																																											service_ref.original_network_id, table));

                    msg_in_len += sizeof(uint32_t); /* for return status*/
                    msg_in_len += sizeof(uint16_t);

                    IPCUtil_AllocateMessage(msg, msg_in_len, 0);
                    *(msg->msg_id) = APPMGR_RPC_MSG_ID_ENQUIRY_SERVICE_REF_TO_PSEUDO_CH;
                    status = APPMGREnquiryServiceRefToPseudoCh(&service_ref, &ch_no, table);

                    IPCUtil_SerializeUint32(msg, status);
                    IPCUtil_SerializeUint16(msg, ch_no);
					APPMGR_DBG(("APPMGREnquiryServiceRefToPseudoCh status[%d]\n ch_no [%d]\n", status, ch_no));

                }
                break;
                case APPMGR_RPC_MSG_ID_GENRE_SCH_EVENT_ENQ:
                {
                    STATUS status = ERROR;
                    uint32_t event_start_day = 0;
                    uint16_t msg_in_len = 0;
                    uint16_t msg_out_len = 0;
                    SERVICE_REF service_ref;
                    uint8_t max_size;
                    uint8_t present_following = 0;
                    GENRE_SCH_GRID_EVENT grid_event;

					APPMGR_DBG(("APPMGR_RPC_MSG_ID_ENQUIRY_GET_SERVICE_INFO"));

                    pl = IPCUtil_DeserializeUint16(pl,&service_ref.service_id);
                    pl = IPCUtil_DeserializeUint16(pl,&service_ref.transport_stream_id);
                    pl = IPCUtil_DeserializeUint16(pl,&service_ref.original_network_id);

                    pl = IPCUtil_DeserializeUint8(pl,&present_following);
                    pl = IPCUtil_DeserializeUint8(pl,&max_size);
                    pl = IPCUtil_DeserializeUint32(pl, &event_start_day);
                    grid_event.event_start_day = (USHORT)event_start_day;
#ifdef ENABLE_LP64_SUPPORT
                    pl = IPCUtil_DeserializeUintptr_t(pl, &(grid_event.event_start_time));
#else
                    pl = IPCUtil_DeserializeUint32(pl, &(grid_event.event_start_time));
#endif /* ENABLE_LP64_SUPPORT */

					APPMGR_DBG(("AppMgr_RPC_Server_RequestHandler() --> calling APPMGRGenreSchEventEnq() with service_ref.service_id [%d]\n service_ref.transport_stream_id [%d]\n service_ref.original_network_id [%d]\n present_following[%d]\n max_size[%d]\n",  service_ref.service_id, \
																																																											service_ref.transport_stream_id, \
																																																											service_ref.original_network_id, present_following, max_size));

                    grid_event.event_name = APIMalloc(max_size);

                    status = APPMGRGenreSchEventEnq(&service_ref, &present_following, &max_size,&grid_event);

                    msg_in_len += sizeof(uint32_t); /* for return status*/
                    msg_in_len += sizeof(GENRE_SCH_GRID_EVENT);
                    msg_in_len += max_size;

                    IPCUtil_AllocateMessage(msg, msg_in_len, msg_out_len);
                    *(msg->msg_id) = APPMGR_RPC_MSG_ID_GENRE_SCH_EVENT_ENQ;

                    IPCUtil_SerializeUint32(msg, status);

                    IPCUtil_SerializeUint16(msg, grid_event.event_start_day);
#ifdef ENABLE_LP64_SUPPORT
                    IPCUtil_SerializeUintptr_t(msg, grid_event.event_start_time);
                    IPCUtil_SerializeUintptr_t(msg, grid_event.event_duration);
#else
                    IPCUtil_SerializeUint32(msg, grid_event.event_start_time);
                    IPCUtil_SerializeUint32(msg, grid_event.event_duration);
#endif /* ENABLE_LP64_SUPPORT */
                    IPCUtil_SerializeUint16(msg, grid_event.event_id);
                    IPCUtil_SerializeUint8(msg, grid_event.event_genre);
                    IPCUtil_SerializeUint8(msg, grid_event.event_content);
                    IPCUtil_SerializeUint8(msg, grid_event.event_rating);

                    IPCUtil_SerializeString(msg, grid_event.event_name);
					APPMGR_DBG(("APPMGRGenreSchEventEnq() grid_event.event_start_day [%d]\n grid_event.event_start_time [%d]\n grid_event.event_duration [%d]\n grid_event.event_id [%d]\n", grid_event.event_start_day, grid_event.event_start_time, grid_event.event_duration, grid_event.event_id));
					APPMGR_DBG(("APPMGRGenreSchEventEnq() grid_event.event_genre [%d]\n grid_event.event_content [%d]\n grid_event.event_rating [%d]\n grid_event.event_name[%s]\n", grid_event.event_genre, grid_event.event_content, grid_event.event_rating, grid_event.event_name));
                    APIFree(grid_event.event_name);
                }
                break;
                case APPMGR_RPC_MSG_ID_ENQUIRY_GET_SERVICE_NAME:
                {
                    uint32_t status = ERROR;
                    uint32_t msg_in_len = 0;
                    SERVICE_REF service_ref;
                    uint8_t max_size = 0;
                    uint8_t *name;
					APPMGR_DBG(("APPMGR_RPC_MSG_ID_ENQUIRY_GET_SERVICE_NAME"));

                    pl = IPCUtil_DeserializeUint16(pl,&service_ref.service_id);
                    pl = IPCUtil_DeserializeUint16(pl,&service_ref.transport_stream_id);
                    pl = IPCUtil_DeserializeUint16(pl,&service_ref.original_network_id);

                    pl = IPCUtil_DeserializeUint8(pl,&max_size);
					APPMGR_DBG(("AppMgr_RPC_Server_RequestHandler() --> calling APPMGREnquiryGetServiceName() with service_ref.service_id [%d]\n service_ref.transport_stream_id [%d]\n service_ref.original_network_id [%d]\n max_size[%d]\n",  service_ref.service_id, \
																																																											service_ref.transport_stream_id, \
																																																											service_ref.original_network_id, max_size));
                    name = APIMalloc(max_size + 1);

                    status = APPMGREnquiryGetServiceName(&service_ref,name,&max_size);

                    msg_in_len += sizeof(uint32_t); /* for return status*/
                    msg_in_len += max_size;

                    IPCUtil_AllocateMessage(msg, msg_in_len, 0);
                    *(msg->msg_id) = APPMGR_RPC_MSG_ID_ENQUIRY_GET_SERVICE_NAME;


                    IPCUtil_SerializeUint32(msg, status);
                    IPCUtil_SerializeString(msg, name);
					APPMGR_DBG(("APPMGRGenreSchEventEnq status[%d]\n name[%s]\n", status, name));
                    APIFree(name);
                }
                break;
                case APPMGR_RPC_MSG_ID_SERVICE_CURRENT_COMPONENT_STATUS:
                {
                    STATUS status = ERROR;
                    uint16_t msg_in_len = 0;
                    SERVICE_REF service_ref;
                    COMPONENT_TYPE component_type;
                    COMPONENT_STATUS component_status;
                    TAG xConnection;
					APPMGR_DBG(("APPMGR_RPC_MSG_ID_SERVICE_CURRENT_COMPONENT_STATUS"));

                    pl = IPCUtil_DeserializeUint16(pl,&service_ref.service_id);
                    pl = IPCUtil_DeserializeUint16(pl,&service_ref.transport_stream_id);
                    pl = IPCUtil_DeserializeUint16(pl,&service_ref.original_network_id);
                    pl = IPCUtil_DeserializeUint32(pl,&component_type);
                    pl = IPCUtil_DeserializeUint32(pl, (uint32_t *)&xConnection);
					APPMGR_DBG(("AppMgr_RPC_Server_RequestHandler() --> calling APPMGRServiceCurrentComponentStatus() with service_ref.service_id [%d]\n service_ref.transport_stream_id [%d]\n service_ref.original_network_id [%d]\n component_type[%d]\n xConnection[%x]\n",  service_ref.service_id, \
																																																																service_ref.transport_stream_id, \
																																																																service_ref.original_network_id, component_type, xConnection));


                    msg_in_len += sizeof(uint32_t); /* for return status*/
                    msg_in_len += sizeof(COMPONENT_STATUS);

                    IPCUtil_AllocateMessage(msg, msg_in_len, 0);
                    *(msg->msg_id) = APPMGR_RPC_MSG_ID_SERVICE_CURRENT_COMPONENT_STATUS;
                    status = APPMGRServiceCurrentComponentStatus(&service_ref, component_type, &component_status, xConnection);

                    IPCUtil_SerializeUint32(msg, status);
                    IPCUtil_SerializeUint32(msg, component_status);
					APPMGR_DBG(("AppMgr_RPC_Server_RequestHandler() APPMGRServiceCurrentComponentStatus status[%d]\n component_status[%d]\n", status,component_status));
                }
                break;
                case APPMGR_RPC_MSG_ID_SERVICE_CURRENT_SERVICE_STATUS:
                {
                    STATUS status = ERROR;
                    uint16_t msg_in_len = 0;
                    SERVICE_REF service_ref;
                    SERVICE_STATUS  service_status;
                    TAG xConnection;
                    APPMGR_DBG(("APPMGR_RPC_MSG_ID_SERVICE_CURRENT_SERVICE_STATUS"));

                    pl = IPCUtil_DeserializeUint32(pl, (uint32_t *)&xConnection);
                    APPMGR_DBG(("AppMgr_RPC_Server_RequestHandler() --> calling APPMGRServiceCurrentServiceStatus() with service_ref.service_id [%d]\n service_ref.transport_stream_id [%d]\n service_ref.original_network_id [%d]\n xConnection[%x]\n",  service_ref.service_id, \
        					service_ref.transport_stream_id, \
        					service_ref.original_network_id, xConnection));


                    msg_in_len += sizeof(uint32_t); /* for return status*/
                    msg_in_len += sizeof(SERVICE_REF);
                    msg_in_len += sizeof(SERVICE_STATUS);

                    IPCUtil_AllocateMessage(msg, msg_in_len, 0);
                    *(msg->msg_id) = APPMGR_RPC_MSG_ID_SERVICE_CURRENT_SERVICE_STATUS;
                    status = APPMGRServiceCurrentServiceStatus(&service_ref,&service_status,xConnection);

                    IPCUtil_SerializeUint32(msg, status);
                    IPCUtil_SerializeData(msg, (uint8_t *)&service_ref, sizeof(SERVICE_REF));
                    IPCUtil_SerializeUint32(msg, service_status);
                    APPMGR_DBG(("AppMgr_RPC_Server_RequestHandler() APPMGRServiceCurrentServiceStatus status[%d]\n service_status[%d]\n", status, service_status));
                }
                break;
                case APPMGR_RPC_MSG_ID_API_READ_OFFLINE_MESSAGE_WITH_NAME:
                {
                    STATUS status = ERROR;
                    uint16_t msg_in_len = 0;
                    OFFLINE_MSG_SEARCH_FILTER search_filter;
                    uint8_t *name, i = 0;
                    uint16_t msg_ids[MAX_NUMBER_OFFLINE_MESSAGES] = {0};
                    uint16_t num_msgs = 0;
                    uint16_t name_len = 0;

					APPMGR_DBG(("APPMGR_RPC_MSG_ID_API_READ_OFFLINE_MESSAGE_WITH_NAME"));

                    pl = IPCUtil_DeserializeUint32(pl, &search_filter);
                    pl = IPCUtil_DeserializeUint16(pl, &name_len);
					APPMGR_DBG(("AppMgr_RPC_Server_RequestHandler() APIReadOfflineMessagesWithNames search_filter[%d]\n name_len[%d]\n", search_filter ,name_len));

                    name = APIMalloc(name_len);

                    if(name != NULL)
                    {
                        pl = IPCUtil_DeSerializeString(pl, name);
                    }

                    msg_in_len += sizeof(uint32_t);   /* for the status */
                    msg_in_len += sizeof(uint16_t);   /* for the num_msgs */
                    msg_in_len += (sizeof(uint16_t) * MAX_NUMBER_OFFLINE_MESSAGES);   /* for msg_ids */

                    IPCUtil_AllocateMessage(msg, msg_in_len, 0);

                    *(msg->msg_id) = APPMGR_RPC_MSG_ID_API_READ_OFFLINE_MESSAGE_WITH_NAME;
                    status = APIReadOfflineMessagesWithNames(search_filter, name, &(msg_ids[0]), &num_msgs);

                    IPCUtil_SerializeUint32(msg, status);
                    IPCUtil_SerializeUint16(msg, num_msgs);
					APPMGR_DBG(("AppMgr_RPC_Server_RequestHandler() APIReadOfflineMessagesWithNames status[%d]\n num_msgs[%d]\n", status, num_msgs));
                    IPCUtil_SerializeData(msg, msg_ids, (sizeof(uint16_t) * MAX_NUMBER_OFFLINE_MESSAGES));
					for(i = 0; i < MAX_NUMBER_OFFLINE_MESSAGES; i++)
					{
						APPMGR_DBG(("AppMgr_RPC_Server_RequestHandler() APIReadOfflineMessagesWithNames  msg_ids[%d]\n[%d]\n", i, msg_ids[i]));
					}
                    APIFree(name);
                }
                break;
                case APPMGR_RPC_MSG_ID_API_GET_GET_CLIENT_ADDITIONAL_HEADER_DATA:
                {
                    STATUS status = ERROR;
                    uint16_t msg_in_len = 0;
                    uint16_t msg_id;
                    uint32_t sender_data_size = 0;
                    ULONG s_data_size = 0;
					APPMGR_DBG(("APPMGR_RPC_MSG_ID_API_GET_GET_CLIENT_ADDITIONAL_HEADER_DATA"));

                    pl = IPCUtil_DeserializeUint16(pl, &msg_id);

                    msg_in_len += sizeof(uint32_t);
                    msg_in_len += sizeof(uint32_t);  /* for sender_data_size */

                    IPCUtil_AllocateMessage(msg, msg_in_len, 0);

                    *(msg->msg_id) = APPMGR_RPC_MSG_ID_API_GET_GET_CLIENT_ADDITIONAL_HEADER_DATA;

                    status = APIGetClientAdditionalHeaderData(msg_id, &s_data_size);
                    sender_data_size = (uint32_t)s_data_size;
                    IPCUtil_SerializeUint32(msg, status);
                    IPCUtil_SerializeUint32(msg, sender_data_size);
					APPMGR_DBG(("AppMgr_RPC_Server_RequestHandler() APIGetClientAdditionalHeaderData status[%d]\n sender_data_size[%d]\n", status ,sender_data_size));
                }
                break;
                case APPMGR_RPC_MSG_ID_API_GET_MSG_PAYLOAD_SIZE:
                {
                    STATUS status = ERROR;
                    uint16_t msg_in_len = 0;
                    uint16_t msg_id;
                    uint32_t msg_size = 0;
                    ULONG m_size = 0;
					APPMGR_DBG(("APPMGR_RPC_MSG_ID_API_GET_MSG_PAYLOAD_SIZE"));

                    pl = IPCUtil_DeserializeUint16(pl, &msg_id);

                    msg_in_len += sizeof(uint32_t); //for return status
                    msg_in_len += sizeof(uint32_t);  /* for msg_size */

                    IPCUtil_AllocateMessage(msg, msg_in_len, 0);

                    *(msg->msg_id) = APPMGR_RPC_MSG_ID_API_GET_MSG_PAYLOAD_SIZE;

                    status = APIGetMsgPayloadSize(msg_id, &m_size);
                    msg_size = (uint32_t)m_size;

                    IPCUtil_SerializeUint32(msg, status);
                    IPCUtil_SerializeUint32(msg, msg_size);
					APPMGR_DBG(("AppMgr_RPC_Server_RequestHandler() APIGetMsgPayloadSize status[%d]\n msg_size[%d]\n", status ,msg_size));
                }
                break;
                case APPMGR_RPC_MSG_ID_API_READ_OFFLINE_MESSAGE:
                {
                    STATUS status = ERROR;
                    uint16_t msg_in_len = 0;
                    uint16_t msg_id;
                    uint32_t payLoadSize = 0, senderdataSize = 0, msg_size = 0;
                    OFFLINE_MSG_HEADER message_header = {0};
                    uint8_t *payLoad = NULL;
                    ULONG p_size = 0;
                    ULONG s_data_size = 0;
					APPMGR_DBG(("APPMGR_RPC_MSG_ID_API_READ_OFFLINE_MESSAGE"));

                    pl = IPCUtil_DeserializeUint16(pl,&msg_id);

                    status= APIGetMsgPayloadSize(msg_id, &p_size);
                    payLoadSize = (uint32_t)p_size;
					APPMGR_DBG(("AppMgr_RPC_Server_RequestHandler() APIGetMsgPayloadSize status[%d]\n",status));
                    if(payLoadSize > 0)
                    {
                        payLoad = APIMalloc(payLoadSize);
                        if(payLoad == NULL)
                        {
                            status = ERROR;
                        }
                    }

                    status = APIGetClientAdditionalHeaderData(msg_id, &s_data_size);
                    senderdataSize = (uint32_t)s_data_size;
                    if(senderdataSize > 0)
                    {
                        message_header.sender_data = APIMalloc(senderdataSize);
                        if(message_header.sender_data == NULL)
                        {
                            status = ERROR;
                        }
                    }
					APPMGR_DBG(("AppMgr_RPC_Server_RequestHandler() APIGetClientAdditionalHeaderData status[%d]\n msg_id[%d]\n payLoadSize[%d]\n senderdataSize[%d]\n", status, msg_id ,payLoadSize, senderdataSize));

                    msg_in_len += sizeof(uint32_t); //for return status
                    msg_in_len += payLoadSize ;   /* for payLoad */
                    msg_in_len += sizeof(uint32_t); /* for msg_priority */
                    msg_in_len += sizeof(uint32_t); /* for sender_id */
                    msg_in_len += sizeof(uint32_t); /* for receiver_id */
#ifdef ENABLE_LP64_SUPPORT
                    msg_in_len += sizeof(uintptr_t); /* for msg_size */
#else
                    msg_in_len += sizeof(uint32_t); /* for msg_size */
#endif /* ENABLE_LP64_SUPPORT
                    msg_in_len += MAX_NAME_STR_LEN; /* for sender_app_name */
                    msg_in_len += MAX_NAME_STR_LEN; /* for receiver_app_name */
                    msg_in_len += MAX_NAME_STR_LEN; /* for msg_name */
                    msg_in_len += sizeof(uint32_t); /* for sender_data_size */
                    msg_in_len += senderdataSize;/*for sender_data*/

                    IPCUtil_AllocateMessage(msg, msg_in_len, 0);

                    *(msg->msg_id) = APPMGR_RPC_MSG_ID_API_READ_OFFLINE_MESSAGE;


                    if(status == OK)
                    {
                        status = APIReadOfflineMessage(msg_id, payLoad, &message_header) ;
                    }

                    IPCUtil_SerializeUint32(msg, status);
                    IPCUtil_SerializeString(msg,payLoad);
                    IPCUtil_SerializeUint32(msg, message_header.msg_priority);
                    IPCUtil_SerializeUint32(msg, message_header.sender_id);
                    IPCUtil_SerializeUint32(msg, message_header.receiver_id);
#ifdef ENABLE_LP64_SUPPORT
                    IPCUtil_SerializeUintptr_t(msg, message_header.msg_size);
#else
                    IPCUtil_SerializeUint32(msg, message_header.msg_size);
#endif /* ENABLE_LP64_SUPPORT */
                    IPCUtil_SerializeData(msg,message_header.sender_app_name,MAX_NAME_STR_LEN);
                    IPCUtil_SerializeData(msg,message_header.receiver_app_name,MAX_NAME_STR_LEN);
                    IPCUtil_SerializeData(msg,message_header.msg_name,MAX_NAME_STR_LEN);
#ifdef ENABLE_LP64_SUPPORT
                    IPCUtil_SerializeUintptr_t(msg, message_header.sender_data_size);
#else
                    IPCUtil_SerializeUint32(msg, message_header.sender_data_size);
#endif /* ENABLE_LP64_SUPPORT */
                    IPCUtil_SerializeString(msg, message_header.sender_data);

					APPMGR_DBG(("AppMgr_RPC_Server_RequestHandler() APIReadOfflineMessage status[%d]\n payLoad [%s]\n message_header.msg_priority[%ld]\n message_header.sender_id[%ld]\n message_header.receiver_id[%ld]\n", status, payLoad, message_header.msg_priority, message_header.sender_id, message_header.receiver_id));
					APPMGR_DBG(("AppMgr_RPC_Server_RequestHandler() APIReadOfflineMessage message_header.msg_size[%ld]\n message_header.sender_app_name[%s]\n message_header.receiver_app_name[%s]\n message_header.msg_name[%s]\n", message_header.msg_size,  message_header.sender_app_name, message_header.receiver_app_name, message_header.msg_name));
					APPMGR_DBG(("AppMgr_RPC_Server_RequestHandler() APIReadOfflineMessage message_header.sender_data_size[%ld]\n message_header.sender_data[%s]\n", message_header.sender_data_size, message_header.sender_data));
                    APIFree(payLoad);
                    APIFree(message_header.sender_data);

                }
                break;
                case APPMGR_RPC_MSG_ID_API_DELETE_OFFLINE_MESSAGE:
                {
                    USHORT msg_id = 0;
                    STATUS status = ERROR;
                    uint16_t msg_in_len = 0;
					APPMGR_DBG(("APPMGR_RPC_MSG_ID_API_DELETE_OFFLINE_MESSAGE"));

                    msg_in_len += sizeof(uint32_t); //for return status

                    pl = IPCUtil_DeserializeUint16(pl,&msg_id);

                    status = APIDeleteOfflineMessage(msg_id);
					APPMGR_DBG(("AppMgr_RPC_Server_RequestHandler() APPMGR_RPC_MSG_ID_API_DELETE_OFFLINE_MESSAGE -->calling APIDeleteOfflineMessage status[%d]\n msg_id[%d]\n",status, msg_id));

                    IPCUtil_AllocateMessage(msg, msg_in_len, 0);

                    *(msg->msg_id) = APPMGR_RPC_MSG_ID_API_DELETE_OFFLINE_MESSAGE;

                    IPCUtil_SerializeUint32(msg, status);
                }
                break;
                case APPMGR_RPC_MSG_ID_APPAMS_SIGNAL_PRIVATE_DATA:
                {
                    STATUS status = ERROR;
                    uint16_t msg_in_len = 0;
                    uint16_t dataLen = 0;
                    uint8_t *data;

					APPMGR_DBG(("APPMGR_RPC_MSG_ID_APPAMS_SIGNAL_PRIVATE_DATA"));

                    pl = IPCUtil_DeserializeUint16(pl,&dataLen);

                    data = APIMalloc(dataLen);

                    if(data != NULL)
                    {
                        pl = IPCUtil_DeSerializeString(pl, data);
                    }

                    msg_in_len += sizeof(uint32_t); //for return status

                    status = APPAMS_SignalPrivateData(data,dataLen);
					APPMGR_DBG(("AppMgr_RPC_Server_RequestHandler() APPMGR_RPC_MSG_ID_APPAMS_SIGNAL_PRIVATE_DATA -->calling APPAMS_SignalPrivateData status[%d]\n dataLen[%d]\n data[%s]\n",status, dataLen, data));

                    IPCUtil_AllocateMessage(msg, msg_in_len, 0);

                    *(msg->msg_id) = APPMGR_RPC_MSG_ID_API_DELETE_OFFLINE_MESSAGE;

                    IPCUtil_SerializeUint32(msg, status);

                    APIFree(data);
                }
                break;
                case APPMGR_RPC_MSG_ID_API_RESET_HEADER:
                {
					APPMGR_DBG(("APPMGR_RPC_MSG_ID_API_RESET_HEADER"));
                    STATUS status = ERROR;
                    OFFLINE_MSG_HEADER msg_header = {0};
                    uint16_t msg_id;
                    uint16_t msg_in_len = 0;

                    pl = IPCUtil_DeserializeUint16(pl, &msg_id);
                    pl = IPCUtil_DeserializeUint32(pl, &msg_header.msg_priority);
                    pl = IPCUtil_DeserializeUint32(pl, &msg_header.sender_id);
                    pl = IPCUtil_DeserializeUint32(pl, &msg_header.receiver_id);
                    pl = IPCUtil_DeserializeUint32(pl, &msg_header.msg_size);
                    pl = IPCUtil_DeSerializeData(pl, msg_header.sender_app_name,MAX_NAME_STR_LEN);
                    pl = IPCUtil_DeSerializeData(pl, msg_header.receiver_app_name,MAX_NAME_STR_LEN);
                    pl = IPCUtil_DeSerializeData(pl, msg_header.msg_name,MAX_NAME_STR_LEN);
                    pl = IPCUtil_DeserializeUint32(pl, &msg_header.sender_data_size);

                    msg_header.sender_data = APIMalloc(msg_header.sender_data_size);

                    if(msg_header.sender_data != NULL)
                    {
                        pl = IPCUtil_DeSerializeString(pl, msg_header.sender_data);
                    }

                    msg_in_len += sizeof(uint32_t); //for return status

                    status = APIResetHeader(msg_id, &msg_header);
					APPMGR_DBG(("AppMgr_RPC_Server_RequestHandler() APPMGR_RPC_MSG_ID_API_RESET_HEADER -->calling APIResetHeader status[%d]\n ",status));
					APPMGR_DBG(("APIResetHeader msg_id [%d]\n msg_header.msg_priority[%ld]\n msg_header.sender_id[%ld]\n msg_header.receiver_id[%ld]\n", msg_id, msg_header.msg_priority, msg_header.sender_id, msg_header.receiver_id));
					APPMGR_DBG(("APIResetHeader msg_header.msg_size[%ld]\n msg_header.sender_app_name[%s]\n msg_header.receiver_app_name[%s]\n msg_header.msg_name[%s]\n", msg_header.msg_size,  msg_header.sender_app_name, msg_header.receiver_app_name, msg_header.msg_name));

                    IPCUtil_AllocateMessage(msg, msg_in_len, 0);

                    *(msg->msg_id) = APPMGR_RPC_MSG_ID_API_RESET_HEADER;

                    IPCUtil_SerializeUint32(msg, status);

                    APIFree(msg_header.sender_data);
                }
                break;
                case APPMGR_RPC_MSG_ID_API_RESET_PAYLOAD:
                {
                    STATUS status = ERROR;
                    uint16_t msg_id;
                    uint8_t* payload;
                    uint32_t payload_size;
                    uint16_t msg_in_len = 0;
					APPMGR_DBG(("APPMGR_RPC_MSG_ID_API_RESET_PAYLOAD"));

                    pl = IPCUtil_DeserializeUint16(pl, &msg_id);
                    pl = IPCUtil_DeserializeUint32(pl, &payload_size);

                    payload = APIMalloc(payload_size);
                    if(payload != NULL)
                    {
                        pl = IPCUtil_DeSerializeString(pl, payload);
                    }

                    msg_in_len += sizeof(uint32_t); //for return status

                    status = APIResetPayload(msg_id, payload, payload_size);
					APPMGR_DBG(("AppMgr_RPC_Server_RequestHandler() APPMGR_RPC_MSG_ID_API_RESET_PAYLOAD -->calling APIResetPayload status[%d]\n msg_id[%d]\n payload_size[%d]\n ",status, msg_id, payload_size));

                    IPCUtil_AllocateMessage(msg, msg_in_len, 0);

                    *(msg->msg_id) = APPMGR_RPC_MSG_ID_API_RESET_HEADER;

                    IPCUtil_SerializeUint32(msg, status);

                    APIFree(payload);
                }
                break;
		        case APPMGR_RPC_MSG_ID_API_SEND_OFFLINE_MESSAGE:
				{
					STATUS status = ERROR;
					OFFLINE_MSG_HEADER msg_header = {0};
					uint8_t *payload = NULL;
					uint32_t payload_size;
					uint16_t msg_in_len = 0;
					APPMGR_DBG(("APPMGR_RPC_MSG_ID_API_SEND_OFFLINE_MESSAGE"));


					pl = IPCUtil_DeserializeUint32(pl, &msg_header.msg_priority);
					pl = IPCUtil_DeserializeUint32(pl, &msg_header.sender_id);
					pl = IPCUtil_DeserializeUint32(pl, &msg_header.receiver_id);
					pl = IPCUtil_DeserializeUint32(pl, &msg_header.msg_size);
					pl = IPCUtil_DeSerializeData(pl, msg_header.sender_app_name,MAX_NAME_STR_LEN);
					pl = IPCUtil_DeSerializeData(pl, msg_header.receiver_app_name,MAX_NAME_STR_LEN);
					pl = IPCUtil_DeSerializeData(pl, msg_header.msg_name,MAX_NAME_STR_LEN);
					pl = IPCUtil_DeserializeUint32(pl, &msg_header.sender_data_size);

					msg_header.sender_data = malloc(msg_header.sender_data_size);

					if(msg_header.sender_data != NULL)
					{
						pl = IPCUtil_DeSerializeString(pl, msg_header.sender_data);
					}

					pl = IPCUtil_DeserializeUint32(pl, &payload_size);

					payload = malloc(payload_size);

					if(payload != NULL)
					{
						pl = IPCUtil_DeSerializeString(pl, payload);
					}
					APPMGR_DBG(("APISendOfflineMessage--> msg_header.msg_priority[%ld]\n msg_header.sender_id[%ld]\n msg_header.receiver_id[%ld]\n", msg_header.msg_priority, msg_header.sender_id, msg_header.receiver_id));
					APPMGR_DBG(("APISendOfflineMessage-.APIResetHeader msg_header.msg_size[%ld]\n msg_header.sender_app_name[%s]\n msg_header.receiver_app_name[%s]\n msg_header.msg_name[%s]\n", msg_header.msg_size,  msg_header.sender_app_name, msg_header.receiver_app_name, msg_header.msg_name));
					APPMGR_DBG(("APIResetPayload--> msg_header.sender_data_size[%ld]\n msg_header.sender_data[%d]\n payload_size[%ld]\n payload[%s]\n ", msg_header.sender_data_size, msg_header.sender_data, payload_size, payload));
					msg_in_len += sizeof(uint32_t); //for return status

					status = APISendOfflineMessage(&msg_header, payload);
					APPMGR_DBG(("AppMgr_RPC_Server_RequestHandler() APPMGR_RPC_MSG_ID_API_SEND_OFFLINE_MESSAGE -.calling APISendOfflineMessage status[%d]\n ",status));

					IPCUtil_AllocateMessage(msg, msg_in_len, 0);

					*(msg->msg_id) = APPMGR_RPC_MSG_ID_API_SEND_OFFLINE_MESSAGE;

					IPCUtil_SerializeUint32(msg, status);

					free(msg_header.sender_data);
					free(payload);
				}
				break;
                case APPMGR_RPC_MSG_ID_API_GET_OSD_HEIGHT:
                {
                    STATUS status = OK;
                    uint16_t msg_in_len = 0;
                    uint16_t height = 0;

                    msg_in_len += sizeof(uint32_t); //for return status
                    msg_in_len += sizeof(uint16_t);  /* for height */

                    IPCUtil_AllocateMessage(msg, msg_in_len, 0);

                    *(msg->msg_id) = APPMGR_RPC_MSG_ID_API_GET_OSD_HEIGHT;

                    APPMGR_GetCurrentOSDHeight(&height);

                    IPCUtil_SerializeUint32(msg, status);
                    IPCUtil_SerializeUint16(msg, height);
                }
                break;
                case APPMGR_RPC_MSG_ID_API_GET_OSD_WIDTH:
                {
                    STATUS status = OK;
                    uint16_t msg_in_len = 0;
                    uint16_t width = 0;

                    msg_in_len += sizeof(uint32_t); //for return status
                    msg_in_len += sizeof(uint16_t);  /* for height */

                    IPCUtil_AllocateMessage(msg, msg_in_len, 0);

                    *(msg->msg_id) = APPMGR_RPC_MSG_ID_API_GET_OSD_WIDTH;

                    APPMGR_GetCurrentOSDWidth(&width);

                    IPCUtil_SerializeUint32(msg, status);
                    IPCUtil_SerializeUint16(msg, width);
                }
                break;

                case APPMGR_RPC_MSG_GET_INPUT_RESOLUTION:
                {
                    STATUS status = OK;
                    uint16_t msg_in_len = 0;
                    uint16_t resolution = 0;

                    msg_in_len += sizeof(uint32_t); //for return status
                    msg_in_len += sizeof(uint16_t);  /* for resolution */

                    IPCUtil_AllocateMessage(msg, msg_in_len, 0);

                    *(msg->msg_id) = APPMGR_RPC_MSG_GET_INPUT_RESOLUTION;

                    status = APPMGR_GetInputResolution(&resolution);

                    IPCUtil_SerializeUint32(msg, status);
                    IPCUtil_SerializeUint16(msg, resolution);
                }
                break;

#ifdef FEATURE_OVERLAY_APP
                case APPMGR_RPC_MSG_GET_OVERLAY_APP_PROPERTIES:
                {
					APPMGR_DBG(("APPMGR_RPC_MSG_ID_GET_OVERLAY_PROPERTIES"));
                    uint32_t status = ERROR;
                    uint32_t msg_in_len = 0;
                    uint32_t msg_out_len = 0;
                    uint8_t  *url = NULL;
                    APPMGR_OVERLAY_PROPERTIES overlay_prop = {0};

                    status = APPMGRGetOverlayApplicationProperties(&url, &overlay_prop);
					APPMGR_DBG(("AppMgr_RPC_Server_RequestHandler() --> calling APPMGRGetOverlayApplicationProperties() return status[%d]\n", status));

                    msg_in_len += sizeof(uint32_t); /* for return status*/

                    msg_in_len +=sizeof(uint16_t);/*for url length*/
                    msg_in_len += APPMGR_MAX_FONT_FACE_NAME_BUFFER_SIZE;
                    msg_in_len +=sizeof(uint32_t);
                    msg_in_len +=sizeof(uint32_t);
                    msg_in_len +=sizeof(uint32_t);
                    msg_in_len +=sizeof(uint32_t);
                    msg_in_len +=sizeof(sizeof(APPMGR_RECTANGLE));
                    msg_in_len +=sizeof(sizeof(APPMGR_RECTANGLE));
                    msg_in_len +=sizeof(sizeof(APPMGR_RECTANGLE));
                    msg_in_len +=sizeof(uint32_t);

                    IPCUtil_AllocateMessage(msg, msg_in_len, msg_out_len);
                    *(msg->msg_id) = APPMGR_RPC_MSG_GET_OVERLAY_APP_PROPERTIES;

                    IPCUtil_SerializeUint32(msg, status);
                    if(strlen(url) < APPMGR_MAX_FONT_FACE_NAME_BUFFER_SIZE)
                    {
                        IPCUtil_SerializeUint16(msg, strlen(url));
                        IPCUtil_SerializeString(msg, url);
                    }
                    else
                    {
                        UBYTE tempBuffer[APPMGR_MAX_FONT_FACE_NAME_BUFFER_SIZE] = {0};
                        memcpy(tempBuffer, url, APPMGR_MAX_FONT_FACE_NAME_BUFFER_SIZE-1);
                        tempBuffer[APPMGR_MAX_FONT_FACE_NAME_BUFFER_SIZE-1] = NULL;
                        IPCUtil_SerializeUint16(msg, (APPMGR_MAX_FONT_FACE_NAME_BUFFER_SIZE-1));
                        IPCUtil_SerializeString(msg, tempBuffer);
                    }
                    IPCUtil_SerializeUint32(msg, overlay_prop.application_id);
                    IPCUtil_SerializeUint32(msg, overlay_prop.provider_id);
                    IPCUtil_SerializeUint32(msg, overlay_prop.is_full_screen);
                    IPCUtil_SerializeUint32(msg, overlay_prop.is_service_bound);

                    IPCUtil_SerializeUint16(msg, overlay_prop.overlay_input_rect.x);
                    IPCUtil_SerializeUint16(msg, overlay_prop.overlay_input_rect.y);
                    IPCUtil_SerializeUint16(msg, overlay_prop.overlay_input_rect.width);
                    IPCUtil_SerializeUint16(msg, overlay_prop.overlay_input_rect.height);
                    IPCUtil_SerializeUint16(msg, overlay_prop.overlay_output_rect.x);
                    IPCUtil_SerializeUint16(msg, overlay_prop.overlay_output_rect.y);
                    IPCUtil_SerializeUint16(msg, overlay_prop.overlay_output_rect.width);
                    IPCUtil_SerializeUint16(msg, overlay_prop.overlay_output_rect.height);

                    IPCUtil_SerializeUint16(msg, overlay_prop.overlay_active_bounds.x);
                    IPCUtil_SerializeUint16(msg, overlay_prop.overlay_active_bounds.y);
                    IPCUtil_SerializeUint16(msg, overlay_prop.overlay_active_bounds.width);
                    IPCUtil_SerializeUint16(msg, overlay_prop.overlay_active_bounds.height);
                    IPCUtil_SerializeUint32(msg, overlay_prop.engine_type);
                }
                break;
#endif
#ifdef FEATURE_APPSTORE
#ifdef FEATURE_NGBH_SUPPORT
			case APPMGR_RPC_MSG_ID_DOWNLOADMGR_DELETE_APP:
			{
				ULONG appID = 0;
				ULONG providerID = 0;
				ApplicationInfo *appInfo = NULL;
				STATUS status = ERROR;
				uint32_t msg_in_len = 0;
                uint32_t msg_out_len = 0;
				pl = IPCUtil_DeserializeInt32(pl, &appID);
				pl = IPCUtil_DeserializeInt32(pl, &providerID);
				APPMGR_DBG(("APPMGR_RPC_MSG_ID_DOWNLOADMGR_DELETE_APP-->Server-->appId = %d providerID = %d", appID, providerID));
				LocalDatasource_GetAppInfo(appID, providerID, &appInfo);
				if(appInfo)
				{
					APPMGR_DBG(("Deleting the application"));
					status = DownloadManager_Delete(appInfo);
					AppInfo_Destroy(appInfo);
				}
				msg_in_len = sizeof(status);
				IPCUtil_AllocateMessage(msg, msg_in_len, msg_out_len);
                *(msg->msg_id) = APPMGR_RPC_MSG_ID_DOWNLOADMGR_DELETE_APP;
                IPCUtil_SerializeUint32(msg, status);
			}
			break;
			case APPMGR_RPC_MSG_ID_DOWNLOADMGR_DELETE_ALL:
			{
				STATUS status = ERROR;
				uint32_t msg_in_len = 0;
                uint32_t msg_out_len = 0;
				APPMGR_DBG(("APPMGR_RPC_MSG_ID_DOWNLOADMGR_DELETE_ALL-->Start"));
				status = DownloadManager_DeleteAll();
				msg_in_len = sizeof(status);
				IPCUtil_AllocateMessage(msg, msg_in_len, msg_out_len);
                *(msg->msg_id) = APPMGR_RPC_MSG_ID_DOWNLOADMGR_DELETE_ALL;
                IPCUtil_SerializeUint32(msg, status);
			}
			break;
			case APPMGR_RPC_MSG_ID_REGISTER_HOT_KEY_APP:
			{
				ULONG key;
				ULONG appID;
				ULONG orgID;
				STATUS status = ERROR;
				uint32_t msg_in_len = 0;
                uint32_t msg_out_len = 0;
				ULONG len = 0;
				UBYTE *extraInfo = NULL;

				APPMGR_DBG(("APPMGR_RPC_MSG_ID_REGISTER_HOT_KEY_APP sending Status back--> Start"));
				pl = IPCUtil_DeserializeUint32(pl,&key);
				pl = IPCUtil_DeserializeUint32(pl,&appID);
				pl = IPCUtil_DeserializeUint32(pl,&orgID);
				pl = IPCUtil_DeserializeUint32(pl,&len);
				APPMGR_DBG(("APPMGR_RPC_MSG_ID_REGISTER_HOT_KEY_APP key = %u appID = %u orgID = %u \n", key, appID, orgID));
				if(len)
				{
					extraInfo = APIMalloc(len);
					if(extraInfo)
					{
		                pl = IPCUtil_DeSerializeString(pl, extraInfo);
						printf("APPMGR_RPC_MSG_ID_REGISTER_HOT_KEY_APP-->Extra Param = %s \n", extraInfo);
					}
				}
				status = APPMGR_RegisterHotKeyApplication(key, appID, orgID, extraInfo);
				msg_in_len = sizeof(status);
				IPCUtil_AllocateMessage(msg, msg_in_len, msg_out_len);
                *(msg->msg_id) = APPMGR_RPC_MSG_ID_REGISTER_HOT_KEY_APP;
                IPCUtil_SerializeUint32(msg, status);
				if(extraInfo)
				{
					APIFree(extraInfo);
				}
			}
			break;
			case APPMGR_RPC_MSG_ID_APPDB_CURRENT_APP:
			{
				STATUS status = ERROR;
				ULONG appID =0;
				ULONG providerID = 0;
				uint32_t msg_in_len = 0;
				uint32_t msg_out_len = 0;
				APPMGR_DBG(("APPMGR_RPC_MSG_ID_APPDB_CURRENT_APP --> Start\n"));
				status = APPMGR_GetCurrentApplication(&appID, &providerID);
				APPMGR_DBG(("APPMGR_RPC_MSG_ID_APPDB_CURRENT_APP appID = %d orgid = %d \n", appID, providerID));
				msg_in_len = sizeof(status) + sizeof(appID) + sizeof(providerID) + sizeof(ULONG);
				IPCUtil_AllocateMessage(msg, msg_in_len, msg_out_len);
				*(msg->msg_id) = APPMGR_RPC_MSG_ID_APPDB_CURRENT_APP;
				IPCUtil_SerializeUint32(msg, status);
				IPCUtil_SerializeUint32(msg, appID);
				IPCUtil_SerializeUint32(msg, providerID);
			}
			break;
#endif
#ifdef FEATURE_CMAF
			case APPMGR_RPC_MSG_ID_GET_APPLICATION_RUNTIME_INFO:
			{
				LOCK_APPMGR_MUTEX;
				APPMGR_Server_AppGetRuntimeInfo(pl, msg);
				UNLOCK_APPMGR_MUTEX;
			}
			break;
#endif
#endif
            default:
                /*Invalid msg ID*/
                break;
        }
    return SYSTEMUTIL_STATUS_OK;
}


SYSTEM_STATUS AppMgr_RPC_Server_EventListener(uint32_t event_id, uint8_t *pl, uint32_t pl_sz)
{
	APPMGR_DBG(("AppMgr_RPC_Server_EventListener"));
    switch(event_id)
    {
#ifdef FEATURE_CMAF
	case APPMGR_RPC_MSG_ID_APPLICATION_INSTALL:
	{
		LOCK_APPMGR_MUTEX;
		 APPMGR_Server_AppInstall(pl);
		UNLOCK_APPMGR_MUTEX;
	}

	break;
	case APPMGR_RPC_MSG_ID_APPLICATION_UNINSTALL:
	{
		LOCK_APPMGR_MUTEX;
		APPMGR_Server_AppUninstall(pl);
		UNLOCK_APPMGR_MUTEX;
	}
	break;
#endif
        case APPMGR_RPC_MSG_ID_APP_FINISHED:
        {
			APPMGR_APP_FINISH_PARAM app_finish_param = {0};
			APPMGR_DBG(("APPMGR_RPC_MSG_ID_APP_FINISHED "));

            pl = IPCUtil_DeserializeUint32(pl, &app_finish_param.exitAllInteractive);
			pl = IPCUtil_DeserializeUint32(pl, &app_finish_param.launchPrevApp);
#ifdef FEATURE_CMAF
			pl = IPCUtil_DeserializeUint32(pl, &app_finish_param.requestId);
			pl = IPCUtil_DeserializeUint32(pl, &app_finish_param.appHandle);
#endif
			APPMGR_DBG(("AppMgr_RPC_Server_EventListener() case:APPMGR_RPC_MSG_ID_APP_FINISHED calling APPMGRApplicationFinished() with exitAllInteractives[%d] launchPrevApp[%d] appHandle[%d] \n ", app_finish_param.exitAllInteractive, app_finish_param.launchPrevApp, app_finish_param.appHandle));

            APPMGRPostSelfEvent(APPMGR_EV_APPLICATION_FINISHED, (void *)&app_finish_param, sizeof(APPMGR_APP_FINISH_PARAM));
        }
        break;

        case APPMGR_RPC_MSG_ID_REGISTER_GRAPHICS_CALLBACK:
        {
            APPMGR_APP_GFX_CALLBACK_PARAM app_gfx_callback_param = { 0 };

            app_gfx_callback_param.visibility_change_callback_fn = APPMGRNotifyApplicationVisibilityChangeToClient;

            APPMGR_DBG(("AppMgr_RPC_Server_EventListener() case:APPMGR_RPC_MSG_ID_REGISTER_GRAPHICS_CALLBACK posting APPMGR_EV_APPLICATION_REGISTER_GRAPHICS_CALLBACK with callback_fn[0x%x] \n ", app_gfx_callback_param.visibility_change_callback_fn));
            APPMGRPostSelfEvent(APPMGR_EV_APPLICATION_REGISTER_GRAPHICS_CALLBACK, (void *)&app_gfx_callback_param, sizeof(APPMGR_APP_GFX_CALLBACK_PARAM));
        }
        break;

        case APPMGR_RPC_MSG_ID_HIDE_COMPLETE:
		{
			APPMGR_APP_DESTROY_PARAMS appDestroyParams={0};
			uint32_t status = ERROR;
			APPMGR_DBG(("APPMGR_RPC_MSG_ID_HIDE_COMPLETE "));
			APPMGR_DBG(("AppMgr_RPC_Server_EventListener APPMGR_RPC_MSG_ID_HIDE_COMPLETE calling AppMgr_Handle_Hide_complete()"));

            pl = IPCUtil_DeserializeUint32(pl, &appDestroyParams.requestId);
			pl = IPCUtil_DeserializeUint32(pl, &appDestroyParams.appHandle);
			pl = IPCUtil_DeserializeUint32(pl, &appDestroyParams.launchPrevApp);
			pl = IPCUtil_DeserializeUint32(pl, &appDestroyParams.isEngineStopNeeded);
			pl = IPCUtil_DeserializeUint32(pl, &appDestroyParams.isForceStopNeeded);
			pl = IPCUtil_DeserializeUint32(pl, &status);
			appDestroyParams.status = (STATUS)status;

			AppMgr_Handle_Hide_complete(&appDestroyParams);
		}
        break;

        case APPMGR_RPC_MSG_ID_SHOW_APPLICATION:
        {

            STATUS status = ERROR;
            APPMGR_SHOW_DATA appmgr_data = {0};
            uint16_t url_len = 0;
			APPMGR_DBG(("APPMGR_RPC_MSG_ID_SHOW_APPLICATION "));
            pl = IPCUtil_DeserializeUint16(pl, &url_len);
            appmgr_data.url = APIMalloc(url_len);
            if(appmgr_data.url != NULL)
            {
                pl = IPCUtil_DeSerializeString(pl, appmgr_data.url);
                pl = IPCUtil_DeserializeUint32(pl,&appmgr_data.engineType);
                pl = IPCUtil_DeserializeUint8(pl,&appmgr_data.appType);
                pl = IPCUtil_DeserializeUint16(pl, &url_len);/*for app name*/
                if(url_len == 0)
                {
                    appmgr_data.appName = NULL;
                }
                else
                {
                    appmgr_data.appName = APIMalloc(url_len);
                    if(appmgr_data.appName != NULL)
                    {
                        pl = IPCUtil_DeSerializeString(pl, appmgr_data.appName);
                    }
                }
				APPMGR_DBG(("AppMgr_RPC_Server_EventListener() APPMGRShowApplication -- string length of appmgr_data.url[%d]\n appmgr_data.url[%s]\n appmgr_data.engineType[%ld]\n appmgr_data.appType[%d]\n ",	strlen(appmgr_data.url),\
																																																				appmgr_data.url, \
																																																				appmgr_data.engineType, \
																																																				appmgr_data.appType));
                status = APPMGRShowApplication(appmgr_data);
				APPMGR_DBG(("AppMgr_RPC_Server_EventListener() APPMGR_RPC_MSG_ID_SHOW_APPLICATION called APPMGRShowApplication with appmgr_data  return status [%d]\n ", status));
            }
            if(appmgr_data.url != NULL)    APIFree(appmgr_data.url);
            if(appmgr_data.appName != NULL)    APIFree(appmgr_data.appName);
        }
        break;


#ifdef FEATURE_CMAF

        case APPMGR_RPC_MSG_ID_APP_HIDE_VIEW:
        {
            STATUS status;

            ULONG appHandle;

            APPMGR_DBG(( " APPMGR_RPC_MSG_ID_APP_HIDE_VIEW " ));

            pl = IPCUtil_DeserializeUint32(pl,&appHandle );
            /* HideView request came from client, so launch previous should be true since it is to hide current application
             * and show previous application
             */
            status =  APPMGR_Server_AppHideView( appHandle, TRUE );
			if( OK != status )
			{
                APPMGR_DBG(("APPMGR_RPC_MSG_ID_APP_HIDE_VIEW -->  APPMGR_Server_AppHideView Failed [%d]\n ", status));
			}

			APPMGR_DBG(("AppMgr_RPC_Server_EventListener() APPMGR_RPC_MSG_ID_APP_HIDE_VIEW called  APPMGR_Server_AppHideView return status [%d]\n ", status));
        }
        break;

#endif

#ifdef FEATURE_OVERLAY_APP

        case APPMGR_RPC_MSG_ID_EXIT_OVERLAY_APPLICATION:
        {
            STATUS status;
			APPMGR_DBG(("APPMGR_RPC_MSG_ID_EXIT_OVERLAY_APPLICATION "));
            status = APPMGRExitOverlayApplication();
			APPMGR_DBG(("AppMgr_RPC_Server_EventListener() APPMGR_RPC_MSG_ID_EXIT_OVERLAY_APPLICATION called APPMGRExitOverlayApplication return status [%d]\n ", status));

        }
        break;

        case APPMGR_RPC_MSG_ID_FORCE_EXIT_OVERLAY_APPLICATION:
        {
            STATUS status;
            APPMGR_DBG(("APPMGR_RPC_MSG_ID_FORCE_EXIT_OVERLAY_APPLICATION "));
            status = APPMGRExitOverlayApplicationEx(TRUE);
            APPMGR_DBG(("AppMgr_RPC_Server_EventListener() APPMGR_RPC_MSG_ID_FORCE_EXIT_OVERLAY_APPLICATION called APPMGRExitOverlayApplicationEx return status [%d]\n ", status));
        }
        break;

        case APPMGR_RPC_MSG_ID_EXIT_SUSPENDED_APPLICATION:
        {
            STATUS status;
            APPMGR_DBG(("APPMGR_RPC_MSG_ID_EXIT_SUSPENDED_APPLICATION "));
            status = APPMGRExitSuspendedApplication();
            APPMGR_DBG(("AppMgr_RPC_Server_EventListener() APPMGR_RPC_MSG_ID_EXIT_SUSPENDED_APPLICATION called APPMGRExitSuspendedApplication return status [%d]\n ", status));
        }
        break;
#endif
#ifdef FEATURE_APPSTORE
#ifdef FEATURE_NGBH_SUPPORT
		case APPMGR_RPC_MSG_ID_APPDB_SHOW_APPICATION:
			{
				ULONG appID = NULL;
				ULONG providerID = NULL;
				ApplicationInfo *appInfo = NULL;
				UBYTE *extraInfo = NULL;
				ULONG len = 0;

				pl = IPCUtil_DeserializeUint32(pl, &appID);
				pl = IPCUtil_DeserializeUint32(pl, &providerID);
				APPMGR_DBG(("APPMGR_RPC_MSG_ID_APPDB_SHOW_APPICATION:Server-->Start \n"));
				LocalDatasource_GetAppInfo(appID, providerID, &appInfo);
				if(appInfo)
				{
					APPMGR_DBG(("APPMGR_RPC_MSG_ID_APPDB_SHOW_APPICATION -->appID = %u orgID =%u \n", appID, providerID));
					pl = IPCUtil_DeserializeUint32(pl, &len);
					if(len)
					{
						extraInfo = APIMalloc(len + 1);
						if(extraInfo)
						{
							pl = IPCUtil_DeSerializeString(pl, extraInfo);
							APPMGR_DBG(("APPMGR_RPC_MSG_ID_APPDB_SHOW_APPICATION-->Extra Info = %s \n", extraInfo));
						}
					}
					APPMGR_APPDB_ShowApplication(appInfo, extraInfo);
					AppInfo_Destroy(appInfo);
					if(extraInfo)
					{
						APIFree(extraInfo);
					}
				}
				else
				{
					APPMGR_DBG(("APPMGR_RPC_MSG_ID_APPDB_SHOW_APPICATION-> Application not found"));
				}
			}
			break;
		case APPMGR_RPC_MSG_ID_BOOTUP_PROCESS:
		{
			if(APPMbootupProcess() == OK)
			{
				printf("boo up process started \n");
				APPMGRApplicationFinished(FALSE);
			}
			else
			{
				APPMGR_DBG(("APPMGR_RPC_MSG_ID_BOOTUP_PROCESS: Server-->boot up process failed.\n"));
			}
		}
		break;
		case APPMGR_RPC_MSG_ID_APPCATALOGUE_OPEN:
		{
			char url[100];
			ULONG urlSize = 0;
			BOOLEAN transactionmode = FALSE;
			ULONG client_hndl = 0;
			AppCatalog *cat = NULL;

			APPMGR_DBG(("APPMGR_RPC_MSG_ID_APPCATALOGUE_OPEN--Server --> Start"));
			pl = IPCUtil_DeserializeInt32(pl, &client_hndl);
			pl = IPCUtil_DeSerializeString(pl, url);
			pl = IPCUtil_DeserializeInt32(pl, &transactionmode);

			APPMGR_DBG(("APPMGR_RPC_MSG_ID_APPCATALOGUE_OPEN --> url = %s client_hndl = %u mode = %d", url, client_hndl, transactionmode));
			AppCatalog_SetEventHandler(APPSTORE_SERVER_AppCatalogPageEventHandler);
			AppCatalog_Download(&cat, url, transactionmode);
			updateLocalCatalogue(client_hndl, cat);
			APPMGR_DBG(("APPMGR_RPC_MSG_ID_APPCATALOGUE_OPEN--Server --> Ends"));
		}
		break;

		case APPMGR_RPC_MSG_ID_DOWNLOADMGR_DOWNLOADAPPS:
			{
				ApplicationInfo **appInfoList = NULL;
				ApplicationInfo *appInfo = NULL;
				ULONG ninfos;
				ULONG i = 0;
				ULONG appID = 0;
				ULONG orgID = 0;
				STATUS ret = ERROR;
				pl = IPCUtil_DeserializeInt32(pl, &ninfos);
				APPMGR_DBG(("APPMGR_RPC_MSG_ID_DOWNLOADMGR_DOWNLOADAPPS->Number fo appinfos = %d", ninfos));
				appInfoList = APIMalloc(sizeof(ApplicationInfo *) * ninfos);
				if(appInfoList)
				{
					ret = OK;
					for(i = 0; i < ninfos; i ++)
					{
						pl = IPCUtil_DeserializeInt32(pl, &appID);
						pl = IPCUtil_DeserializeInt32(pl, &orgID);
						APPMGR_DBG(("getting AppId = %d orgID = %d", appID, orgID));
						getAppInfoFromLocalCatalog(0, appID, orgID, &appInfo);
						if(appInfo)
						{
							printAppInfo(appInfo);
							appInfoList[i] = appInfo;
						}
						else
						{
							APIFree(appInfoList);
							appInfoList = NULL;
							ret = ERROR;
							break;
						}
					}
					if(appInfoList)
					{
						DownloadManager_SetEventHandler(APPSTORE_SERVER_DownloadManagerEventHandler);
		         		DownloadManager_DownloadApps(appInfoList, ninfos, TRUE);
						updateLocalDownLoadList(0, appInfoList);
					}
				}
				APPMGR_DBG(("SERVER: APPMGR_RPC_MSG_ID_DOWNLOADMGR_DOWNLOADAPPS-->Ends\n"));
			}
			break;
		case APPMGR_RPC_MSG_ID_DOWNLOADMGR_CANCEL:
			{
				DownloadManager_SetEventHandler(APPSTORE_SERVER_DownloadManagerEventHandler);
				DownloadManager_CancelAllDownload();
			}
		break;
#endif	/*FEATURE_NGBH_SUPPORT*/
#endif	/*FEATURE_APPSTORE*/

#ifdef FEATURE_CMAF
		case APPMGR_RPC_MSG_ID_APP_LAUNCH:
		{
			uint32_t status = ERROR;
			APPMGR_APP_LAUNCH_PARAM app_launch_param = {0};

			APPMGR_DBG(("APPMGR_RPC_MSG_ID_APP_LAUNCH"));
			pl = IPCUtil_DeserializeUint32(pl, &app_launch_param.requestId);
			pl = IPCUtil_DeserializeUint32(pl, &app_launch_param.appHandle);
			APPMGR_DBG(("APPMGR Server Posting self event APPMGR_EV_APPLICATION_LAUNCH with appHandle[%d] requestId[%d] ",app_launch_param.appHandle, app_launch_param.requestId));
			APPMGRPostSelfEvent(APPMGR_EV_APPLICATION_LAUNCH, (void *)&app_launch_param, sizeof(APPMGR_APP_LAUNCH_PARAM));

		}
		break;

#endif /* FEATURE_CMAF */

        default:
            break;
    }
    return OK;
}

static STATUS APPMGRNotifyApplicationVisibilityChangeToClient(_in_ int visibility)
{
    APPTAG tag = NULL;
    STATUS status = OK;

    APPMGR_ENTRY_DBG(("APPMGRNotifyApplicationVisibilityChangeToClient"));

    tag = AppMgrGetExternalEngineTAG();

    if(tag != NULL)
    {
    	IPCUtil_Message msg = {0};
        USHORT msg_len = 0;

        msg_len += sizeof(int);

        APPMGR_DBG(("APPMGRNotifyApplicationVisibilityChangeToClient -> calling IPCUtil_AllocateMessage..."));
        IPCUtil_AllocateMessage(&msg, msg_len, 0);
        *(msg.msg_id) = APPMGR_RPC_MSG_ID_APP_VISIBILITY_CHANGE;

        IPCUtil_SerializeInt32(&msg, visibility);

        APPMGR_DBG(("APPMGRNotifyApplicationVisibilityChangeToClient -> calling APISendMsgToClient with APPMGR_RPC_MSG_ID_APP_VISIBILITY_CHANGE..."));

        status = APISendMsgToClient(tag, &msg, IPC_MSG_TYPE_ASYNC);
        IPCUtil_FreeMessage(&msg);
    }

    APPMGR_EXIT_DBG(("APPMGRNotifyApplicationVisibilityChangeToClient"));
    return status;
}

#ifdef FEATURE_MULTIPLE_APP_CLIENTS_SUPPORT
static STATUS AddIPCClientHandleToList(uint32_t ipc_client_version,APPTAG client_info)
{
    STATUS status = OK;
    int32_t index = 0;

    for ( index= 0; index < APPMGR_MAX_IPC_CLIENTS_SUPPORTED; index++ )
    {
        if ((f_appmgr_ipc_client_list[index].in_use) && (f_appmgr_ipc_client_list[index].ipc_client_version == ipc_client_version))
        {
            f_appmgr_ipc_client_list[index].ipc_client_handle = client_info;
        }

        if (!f_appmgr_ipc_client_list[index].in_use)
        {
            f_appmgr_ipc_client_list[index].in_use = TRUE;
            f_appmgr_ipc_client_list[index].ipc_client_version = ipc_client_version;
            f_appmgr_ipc_client_list[index].ipc_client_handle = client_info;
            break;
        }
    }

    if ( index >= APPMGR_MAX_IPC_CLIENTS_SUPPORTED )
    {
        status = NOT_OK;
    }

    return status;
}

static void RemoveIPCClientHandleFromList(IPC_CONNECTED_CLIENT *client)
{
    int32_t index = 0;

    for ( index= 0; index < APPMGR_MAX_IPC_CLIENTS_SUPPORTED; index++ )
    {
        if ( (f_appmgr_ipc_client_list[index].in_use) &&
           (f_appmgr_ipc_client_list[index].ipc_client_version == client->version ))
        {
            memset(&f_appmgr_ipc_client_list[index], 0, sizeof(IPC_APPMGR_CLIENT_LIST));
            break;
        }
    }
    return;
}

APPTAG APPMGRRPC_GetConnectedClientTag(uint32_t engine_type)
{
    APPTAG tag = NULL;
    int32_t index = 0;
    SYSTEM_STATUS       sys_status = SYSTEMUTIL_STATUS_FAILED;
    SYSTEMCONFIG_HANDLE cfg_file;
    ULONG        bufferlen;
    ULONG        keyvalue;
    ULONG        version;
    uint32_t     engtype;
    LONG         count;
    UBYTE  section[4*MAX_IPC_NAME_LENGTH] = {0};
    UBYTE  key[4*MAX_IPC_NAME_LENGTH] = {0};
    ULONG        numOfProcess = 0;

    APPMGR_DBG(("APPMGRRPC_GetConnectedClientTag - engineType- %d", engine_type));
    sys_status = SYSTEMCONFIG_OpenFile(PROCESS_CONFIG_FILE_NAME, &cfg_file);
    if( SYSTEMCONFIG_STATUS_OK != sys_status)
    {
        APPMGR_ERROR_DBG(("Can't Open %s process configuration file \n", PROCESS_CONFIG_FILE_NAME));
    }
    else
    {
        /* Read number of process info configured in process.cfg */
        sys_status = SYSTEMCONFIG_GetIntegerValue(cfg_file,
                                                                    PROCESS_INFO_CONFIG_SECTION_ID,
                                                                    "NUMBER_OF_PROCESS",
                                                                    &keyvalue);
        if ((SYSTEMCONFIG_STATUS_OK == sys_status))
        {
            APPMGR_DBG(("No of Processes - %d", keyvalue));
            numOfProcess = keyvalue;
            for( count=0; count < numOfProcess; count++ )
            {
                UBYTE   processName[MAX_IPC_NAME_LENGTH];
                snprintf(key, 4*MAX_IPC_NAME_LENGTH, "PROCESS_%d_NAME", count );
                bufferlen = MAX_IPC_NAME_LENGTH;
                sys_status = SYSTEMCONFIG_GetStringValue( cfg_file,(const char *)PROCESS_INFO_CONFIG_SECTION_ID,
                                                                      (const char *)key, &bufferlen,(char *)processName );
                APPMGR_DBG(("No of Process name - %s", processName));
                if( SYSTEMCONFIG_STATUS_OK == sys_status)
                {
                    snprintf(section, 4*MAX_IPC_NAME_LENGTH, "%s_PROCESS_CONFIG", processName );
                    snprintf(key, 4*MAX_IPC_NAME_LENGTH, "%s_PROCESS_TYPE", processName );
                    sys_status = SYSTEMCONFIG_GetIntegerValue(cfg_file,
                                                         section,
                                                         key,
                                                         &keyvalue);
                    if( SYSTEMCONFIG_STATUS_OK == sys_status)
                    {
                        if(keyvalue == PROCESS_TYPE_APPLICATION)
                        {
                            APPMGR_DBG(("Process Type is PROCESS_TYPE_APPLICATION"));
                            snprintf(key, 4*MAX_IPC_NAME_LENGTH, "%s_CLIENT_VERSION", processName );
                            sys_status = SYSTEMCONFIG_GetIntegerValue(cfg_file,
                                                                 section,
                                                                 key,
                                                                 &version);
                            APPMGR_DBG(("PROCESS__CLIENT_VERSION = %d", version));
                            if( SYSTEMCONFIG_STATUS_OK == sys_status)
                            {
                                snprintf(key, 4*MAX_IPC_NAME_LENGTH, "%s_PROCESS_ENGINE_TYPE", processName );
                                sys_status = SYSTEMCONFIG_GetIntegerValue(cfg_file,
                                                                     section,
                                                                     key,
                                                                     &engtype);
                                APPMGR_DBG(("PROCESS_ENGINE_TYPE = %d", engtype));
                                for ( index= 0; index < APPMGR_MAX_IPC_CLIENTS_SUPPORTED; index++ )
                                {
                                    if ((version == f_appmgr_ipc_client_list[index].ipc_client_version) && (engine_type == engtype))
                                    {
                                        tag = f_appmgr_ipc_client_list[index].ipc_client_handle;
                                        break;
                                    }
                                }
                            }
                        }
                    }
                }
                if(tag != NULL)
                break;
            }
        }
    }
    (void)SYSTEMCONFIG_CloseFile(cfg_file);
    return tag;
}
#endif

#ifdef FEATURE_APPSTORE
#ifdef FEATURE_NGBH_SUPPORT

STATUS updateLocalDownLoadList(ULONG handle, ApplicationInfo **appInfoList)
{
	if(appstore_context.downloadApps)
	{
		APIFree(appstore_context.downloadApps);
	}
	appstore_context.downloadApps = appInfoList;
	return OK;
}
STATUS getAppInfoFromLocalCatalog(ULONG handle, ULONG appID, ULONG orgID, ApplicationInfo **appInfo)
{
	ULONG  i = 0;
	ULONG nelements = 0;
	ApplicationInfo **appInfoList = NULL;
	STATUS ret = ERROR;
	appInfoList = appstore_context.catalogue->currentPageData;
	nelements = appstore_context.catalogue->numPageElements;
	APPMGR_DBG(("getAppInfoFromLocalCatalog->Total records = %d list = %u \n ", nelements, appInfoList));
	if(appInfoList)
	{
		for(i = 0; i <nelements; i ++ )
		{
			printAppInfo(appInfoList[i]);
			if(appInfoList[i]->appID == appID && appInfoList[i]->providerID == orgID)
			{
				APPMGR_DBG(("Application Founnd ....\n"));
				*appInfo = appInfoList[i];
				ret = OK;
				break;
			}
		}
	}
	return ret;
}
static STATUS updateLocalCatalogue(ULONG handle, AppCatalog *appcat)
{
	if(appstore_context.catalogue)
	{
		APPMGR_DBG(("updateLocalCatalogue-->Destroying Catalogue \n"));
		AppCatalog_Destroy(appstore_context.catalogue);
	}
	if(appcat)
	{
		appcat->client_handle = handle;
	}
	appstore_context.catalogue = appcat;
	return OK;
}
static STATUS APPSTORE_SERVER_AppCatalogPageEventHandler(ULONG event, void* payload)
{
	IPCUtil_Message msg = {0};
	USHORT msg_len = 0;
	APPTAG client_tag = 0;
	ULONG client_handle = 0;
	ULONG fileLength = 0;
	ULONG handle = 0;
	CatalogPageData* pageData = (CatalogPageData*)payload;
	client_handle = pageData->reqHandle;
	APPMGR_DBG(("APPSTORE_SERVER_AppCatalogPageEventHandler sync-->Start id = %u n", event, fileLength));
	APPMGR_DBG(("num records = %d \n", pageData->length));
	if(event == EV_APPCATALOG_PAGE_ACQUIRED || event == EV_APPCATALOG_PAGE_NOT_ACQUIRED)/*We are interested only in these events.*/
	{
		if(event == EV_APPCATALOG_PAGE_NOT_ACQUIRED )
		{
			updateLocalCatalogue(client_handle, NULL); /*delete the local catalogue*/
		}
		msg_len = sizeof(event)/*event*/ + sizeof(ULONG)/*handle*/ + sizeof(ULONG)/*filesize*/;
		IPCUtil_AllocateMessage(&msg, msg_len, 0);
		*(msg.msg_id) = APPMGR_RPC_MSG_ID_CATLOGUE_EVENT;
		IPCUtil_SerializeInt32(&msg, event);
		IPCUtil_SerializeUint32(&msg, client_handle);
		client_tag = getClientTag(0); /*get from the  TOS for the time being*/
		APPMGR_DBG(("APPSTORE_SERVER_AppCatalogPageEventHandler --> Sending event %u to Client %u client_handle = %u \n", event, client_tag, client_handle));
		APISendMsgToClient(client_tag, &msg, IPC_MSG_TYPE_SYNC);
		IPCUtil_FreeMessage(&msg);
	}
	APPMGR_DBG(("APPSTORE_SERVER_AppCatalogPageEventHandler-->Ends\n"));
}
static STATUS APPSTORE_SERVER_DownloadManagerEventHandler(ULONG event, void* payload)
{
	IPCUtil_Message msg = {0};
	USHORT msg_len = 0;
	APPTAG client_tag = 0;
	ULONG client_handle = 0;
	msg_len = sizeof(ULONG);
	IPCUtil_AllocateMessage(&msg, msg_len, sizeof(USHORT));
	*(msg.msg_id) = APPMGR_RPC_MSG_ID_APPDOWNLOAD_EVENT;
	IPCUtil_SerializeInt32(&msg, event);
	client_tag = getClientTag(0); /*get from the  TOS for the time being*/
	APPMGR_DBG(("APPSTORE_SERVER_DownloadManagerEventHandler --> Sending event %u to Client %u client_handle = %u \n", event, client_tag, client_handle));
	APISendMsgToClient(client_tag, &msg, IPC_MSG_TYPE_SYNC);
	IPCUtil_FreeMessage(&msg);
	updateLocalDownLoadList(0, NULL);
		}
#endif /*FEATURE_NGBH_SUPPORT*/
#endif /*FEATURE_APPSTORE*/

