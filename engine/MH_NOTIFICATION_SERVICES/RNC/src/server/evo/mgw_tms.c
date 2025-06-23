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
*  Project Name         :  Media Gateway to IP client TMS message
*  Task/Module Name :  Notification services
*  File Name              :  mgw_tms.c
*  Author                  :  Abhay Kant
*  Originated             :
*
*  Description            :  To get/set notificatons from GW to IP client box
*
*                      :
*
******************************************************************************/

/*****************************************************************************
 Includes
 ****************************************************************************/
#include <stdio.h>

#include "type.h"
#include "device.h"
#include "xtv1_037.h"
#include "hditype.h"
#include "apitype.h"
#include "apisvm.h"

/* Core specefic */
#include "hdivideo.h"
#include "include/dldcore.h"

/* SafeC includes */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_mem_lib.h"
#include "safec_str_lib.h"

#if defined(FEATURE_MGW_IPC_DB_DOWNLOAD_SUPPORT) && defined(ENABLE_NOTIFICATION_SERVER_SUPPORT)
#include "system_common.h"
#include "rnc_msg.h"

/* data provider */
#include "db_client_api.h"
#include "dp_api.h"
/* IBSI */
#include "ibsi.h"
#endif

/* For Logging */
#include "applog.h"

#include "tms_msg_target_ids.h"
#include "xcl.h"
#include "ip_xmpp_adpt.h"

#include "systemutil_json.h"

/* VWS includes */
#include "vws_json.h"
#include "vwss_api.h"
#include "vwss_api_types.h"
#include "vwss_common.h"
#include "vwss_sp.h"
#include "vwss_sp_common.h"
#include "vws_platform.h"
#include "vwss_sp_middleware_api.h"

#include "mgw_tms.h"

/*****************************************************************************
 Defines
 ****************************************************************************/
#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params) printf("[MGW TMS] : "); printf params; printf("\n")
#else
    #define EPGE_DBG(params)
#endif

#if defined(ENABLE_NOTIFICATION_SERVER_SUPPORT) && defined(ENABLE_MGW_IPC_SW_DLD_SERVER_SUPPORT)
/* XMPP Notification macros */
#define MGWTMS_XMPP_NODE_NAME                    "download-events"
#define MGWTMS_XMPP_NS_NAME                      "ns:tms"
#define MGWTMS_XMPP_NS_URL                       "http://tms.cisco.com/1.1"
#define MGWTMS_XMPP_ITEM_ID_NAME                 "downloadNotification"
#endif/* defined(ENABLE_NOTIFICATION_SERVER_SUPPORT) && defined(ENABLE_MGW_IPC_SW_DLD_SERVER_SUPPORT) */

#if defined(FEATURE_MGW_IPC_DB_DOWNLOAD_SUPPORT) && defined(ENABLE_NOTIFICATION_SERVER_SUPPORT)
#define MGWTMS_MSG_NS_NAME                         "ns:tms"
#define MGWTMS_MSG_NS_URL                          "http://tms.cisco.com/1.1"
#define MGWTMS_MSG_DB_INFO_NODE_NAME               "dbinfo-events"
#define MGWTMS_MSG_DB_INFO_ITEM_ID_DELETED         "db-deleted"
#define MGWTMS_MSG_DB_INFO_ITEM_ID_ACQUIRED        "db-acquired"

#define MGWTMS_CLIENT_NAME      "MGWTMS_CLIENT"
#define MGWTMS_CLIENT_NAME_SIZE (16)
#endif

/*****************************************************************************
 Global static variable
 ****************************************************************************/
#if defined(FEATURE_MGW_IPC_DB_DOWNLOAD_SUPPORT) && defined(ENABLE_NOTIFICATION_SERVER_SUPPORT)
static DBC_CLIENT_HANDLE f_db_client_handle = DP_API_INVALID_HANDLE;
#endif

/*****************************************************************************
 Function prototype
 ****************************************************************************/
#if defined(FEATURE_MGW_IPC_DB_DOWNLOAD_SUPPORT) && defined(ENABLE_NOTIFICATION_SERVER_SUPPORT)
static void DBCallBack(DBC_CLIENT_HANDLE client_handle,uint32_t event, void * payload);
static SYSTEM_STATUS SendDBInfoEventToServer(DBC_IBSI_INFO *ibsi_info, uint32_t event);
#endif

#if defined(ENABLE_NOTIFICATION_SERVER_SUPPORT) && defined(ENABLE_MGW_IPC_SW_DLD_SERVER_SUPPORT)
static SYSTEM_STATUS MapDownloadModeAndAddJson(VWS_JSON_Context_t *json_resp, UBYTE download_mode);
static SYSTEM_STATUS MapDownloadTypeAndAddJson(VWS_JSON_Context_t *json_resp, UBYTE download_mode);
#endif /* defined(ENABLE_NOTIFICATION_SERVER_SUPPORT) && defined(ENABLE_MGW_IPC_SW_DLD_SERVER_SUPPORT) */

/*****************************************************************************
 Function definction
 ****************************************************************************/
#if defined(FEATURE_MGW_IPC_DB_DOWNLOAD_SUPPORT) && defined(ENABLE_NOTIFICATION_SERVER_SUPPORT)
SYSTEM_STATUS MGW_TMS_Init(void)
{
    DBC_CLIENT_INFO client_info = {{0}};
    SYSTEM_STATUS status = SYSTEM_STATUS_OK;

    EPGE_ENTRY_DBG(("MGW_TMS_Init"));

#ifdef ENABLE_SAFEC_LIB_SUPPORT
    strcpy_s((char*)client_info.name, (rsize_t)DBC_MAX_CLIENT_NAME_LENGTH,
                            (const char*) MGWTMS_CLIENT_NAME);
#else
    strcpy((char*)client_info.name, (const char*) MGWTMS_CLIENT_NAME);
#endif
    client_info.callback = (DBC_CallbackFunction)DBCallBack;
    client_info.db_mask = DBC_DB_IBSI_MASK | DBC_DB_SERVICE_MASK;

    if (!SYSTEM_STATUS_IS_OK(status = DBC_RegisterClient(&client_info, &f_db_client_handle)))
    {
        EPGE_ERROR_DBG(("MGW_TMS_Init", "DBC_Registration failed status=0x%x", status));
    }

     EPGE_EXIT_DBG(("MGW_TMS_Init"));
    return status;
}

SYSTEM_STATUS MGW_TMS_Term(void)
{
    SYSTEM_STATUS   ret_status = SYSTEM_STATUS_OK;

    EPGE_ENTRY_DBG(("MGW_TMS_Term"));

    if (!(OK == (ret_status = DBC_DeRegisterClient(f_db_client_handle))))
    {
        EPGE_ERROR_DBG(("MGW_TMS_Term", "MGW_TMS_Term failed. status = [0x%x]", ret_status));
        ret_status = SYSTEM_STATUS_NOT_OK;
    }

    EPGE_EXIT_DBG(("MGW_TMS_Term"));
    return ret_status;
}

static void DBCallBack(DBC_CLIENT_HANDLE client_handle, uint32_t event, void *payload)
{
#ifdef ENABLE_IBSI_SUPPORT
    DBC_IBSI_INFO *ibsi_info  = {0};
    DBC_NOTIFY_PL *l_payload = NULL;
    DBC_INFO dbc_info = {0};
#endif

    EPGE_ENTRY_DBG(("DBCallBack"));

    switch (event)
    {
#ifdef ENABLE_IBSI_SUPPORT
        case EVENT_IBSI_DB_OPENED:
            l_payload = (DBC_NOTIFY_PL *)payload;
            ibsi_info = (DBC_IBSI_INFO *)l_payload->pl;
/*SendDBInfoEventToServer is notifying DB file name and type to IP client from MGW. With this event
there won't and should not be any DB related action (open/close) performed in IP client. This DB event
info will be used in IP client to know about DB update happened in MGW. On receiveing this event IPC
will request for updated DB list from MGW via REF query to update its own DB list which is happening
in IPC context. Note: Even though this DB is opened/closed/deleted in MGW it will not affect in IP client
since IP client is not performing any DB open or close operations in this context.*/
            if (ibsi_info)
            {
                SendDBInfoEventToServer(ibsi_info, event);
            }
            DBC_IBSI_DB_OpenAcknowledgement(client_handle, ibsi_info);
        break;
        case EVENT_IBSI_DB_CLOSED:
            l_payload = (DBC_NOTIFY_PL *)payload;
            ibsi_info = (DBC_IBSI_INFO *)l_payload->pl;
            dbc_info.source_db = DBC_SOURCE_DB_EVENT;
            if (ibsi_info)
            {
                SendDBInfoEventToServer(ibsi_info, event);
            }
#ifdef ENABLE_SAFEC_LIB_SUPPORT
            memcpy_s(&(dbc_info.data),sizeof(DBC_IBSI_INFO),ibsi_info,sizeof(DBC_IBSI_INFO));
#else
            memcpy(&(dbc_info.data),ibsi_info, sizeof(DBC_IBSI_INFO));
#endif
            DBC_CleanUpDBHandles(client_handle, &dbc_info);
        break;
#endif
        case EVENT_DBS_BAT_UPDATED:
        case EVENT_DBS_SDT_UPDATED:
        case EVENT_DBS_NIT_UPDATED:
            SendDBInfoEventToServer(NULL, event);
        break;

        default:
            EPGE_DBG(("DBCallBack", "Got Notification ID[0x%x]", event));
        break;
    }

    EPGE_EXIT_DBG(("DBCallBack"));
    return;
}

static SYSTEM_STATUS SendDBInfoEventToServer(DBC_IBSI_INFO *ibsi_info, uint32_t event)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    VWS_JSON_Context_t json_resp;
    char db_name[IBSI_MAX_FILE_NAME_LENGTH] = {0};

    EPGE_ENTRY_DBG(("SendDBInfoEventToServer"));

    do
    {
        if (VWS_STATUS_OK != VWS_JSON_Context_Init(&json_resp))
        {
            EPGE_ERROR_DBG(("SendDBInfoEventToServer", "VWS_JSON_Context_Init Failed"));
            break;
        }
        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(&json_resp)))
        {
            EPGE_ERROR_DBG(("SendDBInfoEventToServer", "VWS_JSON_StartObject for DB info Failed"));
            break;
        }
        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(&json_resp,
                                         MW_API_DBINFO_AVAILABLE_DBS)))
        {
            EPGE_ERROR_DBG(("SendDBInfoEventToServer", "VWS_JSON_AddItem for DB Info Failed"));
            break;
        }
        else
        {
            if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartArray(&json_resp)))
            {
                EPGE_ERROR_DBG(("SendDBInfoEventToServer", "VWS_JSON_StartArray failed for DB Info"));
                break;
            }
            else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(&json_resp, NULL)))
            {
                EPGE_ERROR_DBG(("SendDBInfoEventToServer", "VWS_JSON_AddItem failed for DB Info"));
            }
            else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(&json_resp)))
            {
                EPGE_ERROR_DBG(("SendDBInfoEventToServer", "VWS_JSON_StartObject failed for DB Info"));
            }
            else
            {
                if ((event == EVENT_DBS_BAT_UPDATED) || (event ==EVENT_DBS_SDT_UPDATED)
                                ||(event== EVENT_DBS_NIT_UPDATED))
                {
                    VWS_Format_String_Property_To_JSON(&json_resp, MW_API_DBINFO_DB_NAME,
                            DB_IBSI_SERVICE_DB_NAME);
                    VWS_Format_String_Property_To_JSON(&json_resp,
                            MW_API_DBINFO_DB_STATUS,
                            MW_API_DBINFO_DB_STATUS_ACQUIRED);
                    VWS_Format_String_Property_To_JSON(&json_resp, MW_API_DBINFO_DB_TYPE,
                            MW_API_DBINFO_DB_TYPE_SERVICE);
                    /*Notify Client service db update with source (service db update upon NIT/BAT/SDT update)*/
                    switch(event)
                    {
                        case EVENT_DBS_NIT_UPDATED:
                            VWS_Format_String_Property_To_JSON(&json_resp, MW_API_DBINFO_DB_SOURCE_NAME,
                                    MW_API_DBINFO_DB_SOURCE_NIT);
                        break;

                        case EVENT_DBS_BAT_UPDATED:
                            VWS_Format_String_Property_To_JSON(&json_resp, MW_API_DBINFO_DB_SOURCE_NAME,
                                    MW_API_DBINFO_DB_SOURCE_BAT);
                        break;

                        case EVENT_DBS_SDT_UPDATED:
                            VWS_Format_String_Property_To_JSON(&json_resp, MW_API_DBINFO_DB_SOURCE_NAME,
                                    MW_API_DBINFO_DB_SOURCE_SDT);
                        break;

                        default:
                        break;
                    }
                }
                else if ((event == EVENT_IBSI_DB_OPENED) || (event == EVENT_IBSI_DB_CLOSED))
                {
#ifdef ENABLE_SAFEC_LIB_SUPPORT
                    memcpy_s(db_name, IBSI_MAX_FILE_NAME_LENGTH, ibsi_info->file_name,
                                IBSI_MAX_FILE_NAME_LENGTH);
#else
                    memcpy(db_name, ibsi_info->file_name, IBSI_MAX_FILE_NAME_LENGTH);
#endif
                    VWS_Format_String_Property_To_JSON(&json_resp, MW_API_DBINFO_DB_NAME,
                                db_name);
                    VWS_Format_String_Property_To_JSON(&json_resp,
                            MW_API_DBINFO_DB_STATUS,((event == EVENT_IBSI_DB_OPENED) ? \
                            MW_API_DBINFO_DB_STATUS_ACQUIRED : \
                            MW_API_DBINFO_DB_STATUS_DELETED));
                    VWS_Format_String_Property_To_JSON(&json_resp,
                            MW_API_DBINFO_DB_TYPE, ((ibsi_info->dir_db_type == IBSI_DIR_DB_RMD) ? \
                            MW_API_DBINFO_DB_TYPE_RMD : MW_API_DBINFO_DB_TYPE_BASIC));
                }
            }
            if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(&json_resp)))
            {
                EPGE_ERROR_DBG(("SendDBInfoEventToServer", "VWS_JSON_EndObject for DB Info Failed"));
            }
            if (SYSTEM_STATUS_IS_OK(status))
            {
                status = VWS_JSON_EndArray(&json_resp);
            }
            if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(&json_resp)))
            {
                EPGE_ERROR_DBG(("SendDBInfoEventToServer", "VWS_JSON_EndObject for DB Info Failed"));
                break;
            }

            EPGE_DBG(("SendDBInfoEventToServer", "JSON Buffer info :: %s", json_resp.buffer));

            if (RNC_MSG_STATUS_OK != RNC_XMPP_ADPT_PublishnodeWithASNEncoding(
                            MGWTMS_MSG_DB_INFO_NODE_NAME, MGWTMS_MSG_NS_NAME, MGWTMS_MSG_NS_URL,
                            ((event == EVENT_IBSI_DB_CLOSED) ? MGWTMS_MSG_DB_INFO_ITEM_ID_DELETED : \
                            MGWTMS_MSG_DB_INFO_ITEM_ID_ACQUIRED), json_resp.buffer,
                            TMS_MSG_TARGET_ID_DB_INFO))
            {
                EPGE_ERROR_DBG(("SendDBInfoEventToServer", \
                                                "RNC_XMPP_ADPT_PublishnodeWithASNEncoding Failed"));
            }
        }
    }while(0);

    if(VWS_STATUS_OK != VWS_JSON_Context_Term(&json_resp))
    {
        EPGE_ERROR_DBG(("SendDBInfoEventToServer", "VWS_JSON_Context_Term Failed"));
    }

    EPGE_EXIT_DBG(("SendDBInfoEventToServer"));
    return status;
}
#endif

#if defined(ENABLE_NOTIFICATION_SERVER_SUPPORT) && defined(ENABLE_MGW_IPC_SW_DLD_SERVER_SUPPORT)
void MGWTMS_SendXmppNotification(IPC_STB_SW_DOWNLOAD_INFO *sw_download_info)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    VWS_JSON_Context_t json_resp;

    EPGE_ENTRY_DBG(("MGWTMS_SendXmppNotification"));

    do
    {
        if (VWS_STATUS_OK != VWS_JSON_Context_Init(&json_resp))
        {
            EPGE_DBG(("MGWTMSSendXmppNotification", " VWS_JSON_Context_Init Failed"));
            break;
        }
        else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(&json_resp)))
        {
            EPGE_DBG(("MGWTMSSendXmppNotification", " VWS_JSON_StartObject Failed [0x%x]",status));
            break;
        }
        else if(!SYSTEM_STATUS_IS_OK(VWS_Format_Int32_Property_To_JSON(&json_resp, MW_API_BOOTSTRAP_MANUFACTURER_ID, sw_download_info->manufacturer_id)))
        {
            EPGE_DBG(("MGWTMSSendXmppNotification", " Adding Manufacturer ID Failed"));
        }
        else if(!SYSTEM_STATUS_IS_OK(VWS_Format_Int32_Property_To_JSON(&json_resp, MW_API_BOOTSTRAP_MODEL_ID, sw_download_info->model_id)))
        {
            EPGE_DBG(("MGWTMSSendXmppNotification", " Adding Model ID Failed"));
        }
        else if(!SYSTEM_STATUS_IS_OK(VWS_Format_Int32_Property_To_JSON(&json_resp, MW_API_BOOTSTRAP_HARDWARE_ID, sw_download_info->hardware_id)))
        {
            EPGE_DBG(("MGWTMSSendXmppNotification", " Adding Hardware ID Failed"));
        }
        else if(!SYSTEM_STATUS_IS_OK(MapDownloadModeAndAddJson(&json_resp, sw_download_info->download_mode)))
        {
            EPGE_DBG(("MGWTMSSendXmppNotification", " MapDownloadModeAndAddJson Failed"));
        }
        else if(!SYSTEM_STATUS_IS_OK(VWS_Format_Int32_Property_To_JSON(&json_resp, MW_API_BOOTSTRAP_DOWNLOAD_VERSION, sw_download_info->version)))
        {
            EPGE_DBG(("MGWTMSSendXmppNotification", " Adding Version Failed"));
        }
        else if(!SYSTEM_STATUS_IS_OK(MapDownloadTypeAndAddJson(&json_resp, sw_download_info->download_type)))
        {
            EPGE_DBG(("MGWTMSSendXmppNotification", " MapDownloadTypeAndAddJson Failed"));
        }
        else if(!SYSTEM_STATUS_IS_OK(VWS_Format_String_Property_To_JSON(&json_resp,
                                    MW_API_BOOTSTRAP_DOWNLOAD_PROTOCOL, MW_API_BOOTSTRAP_DOWNLOAD_PROTOCOL_TFTP)))
        {
            EPGE_DBG(("MGWTMSSendXmppNotification", " Adding Protocol Failed"));
        }
        else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(&json_resp)))
        {
            EPGE_DBG(("MGWTMSSendXmppNotification", " VWS_JSON_EndObject Failed [0x%x]",status));
            break;
        }
        EPGE_DBG(("MGWTMSSendXmppNotification", " JSON BODY[%s]",json_resp.buffer));
        RNC_XMPP_ADPT_PublishnodeWithASNEncoding(MGWTMS_XMPP_NODE_NAME,
                                                 MGWTMS_XMPP_NS_NAME,
                                                 MGWTMS_XMPP_NS_URL,
                                                 MGWTMS_XMPP_ITEM_ID_NAME,
                                                 json_resp.buffer,
                                                 TMS_MSG_TARGET_ID_SOFTWARE_UPDATE);
    }while(0);

    if(VWS_STATUS_OK != VWS_JSON_Context_Term(&json_resp))
    {
        EPGE_DBG(("MGWTMSSendXmppNotification", " VWS_JSON_Context_Term Failed"));
    }
    EPGE_EXIT_DBG(("MGWTMS_SendXmppNotification"));
}

static SYSTEM_STATUS MapDownloadModeAndAddJson(VWS_JSON_Context_t *json_resp, UBYTE download_mode)
{
    SYSTEM_STATUS   status = VWSS_API_STATUS_ERROR;
    const char      *downloadmode_str = NULL;

    EPGE_ENTRY_DBG(("MapDownloadModeAndAddJson"));

    switch(download_mode)
    {
        case IMMEDIATE_COMMENCEMENT:
            downloadmode_str = MW_API_BOOTSTRAP_DOWNLOAD_MODE_IMMEDIATE;
            break;
        case GET_USER_PERMISSION:
            downloadmode_str = MW_API_BOOTSTRAP_DOWNLOAD_MODE_NORMAL;
            break;
        default:
            EPGE_DBG(("MapDownloadModeAndAddJson", " Invalid download Mode value"));
            break;
    }

    if((downloadmode_str) && (SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
                MW_API_BOOTSTRAP_DOWNLOAD_MODE, downloadmode_str))))
    {
        status = VWSS_API_STATUS_OK;
        EPGE_DBG(("MapDownloadModeAndAddJson", " Filled"));
    }
    else
        EPGE_DBG(("MapDownloadModeAndAddJson", " Failed [0x%x] ", status));

    EPGE_EXIT_DBG(("MapDownloadModeAndAddJson"));
    return status;
}

static SYSTEM_STATUS MapDownloadTypeAndAddJson(VWS_JSON_Context_t *json_resp, UBYTE download_type)
{
    SYSTEM_STATUS   status = VWSS_API_STATUS_ERROR;
    const char      *downloadtype_str = NULL;

    EPGE_ENTRY_DBG(("MapDownloadTypeAndAddJson"));

    switch(download_type)
    {
        case SECOND_LOADER_DOWNLOAD_TYPE:
            downloadtype_str = MW_API_BOOTSTRAP_DOWNLOAD_TYPE_SECOND_LOADER;
            break;
        case DISASTER_MAIN_SOFTWARE_DOWNLOAD_TYPE:
            downloadtype_str = MW_API_BOOTSTRAP_DOWNLOAD_TYPE_MAIN_SOFTWARE;
            break;
        case RESIDENT_APPLICATION_SOFTWARE_DOWNLOAD:
            downloadtype_str = MW_API_BOOTSTRAP_DOWNLOAD_TYPE_RESIDENT_SOFTWARE;
            break;
        case RUN_TIME_DOWNLOAD:
            downloadtype_str = MW_API_BOOTSTRAP_DOWNLOAD_TYPE_RUNTIME;
            break;
        default:
            EPGE_DBG(("MapDownloadTypeAndAddJson", " Invalid download Type value"));
            break;
    }

    if((downloadtype_str) && (SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp,
                                                   MW_API_BOOTSTRAP_DOWNLOAD_TYPE, downloadtype_str))))
    {
        status = VWSS_API_STATUS_OK;
        EPGE_DBG(("MapDownloadTypeAndAddJson", " Filled"));
    }
    else
        EPGE_DBG(("MapDownloadTypeAndAddJson", " Failed [0x%x] ", status));

    EPGE_EXIT_DBG(("MapDownloadTypeAndAddJson"));

    return status;
}

#endif /* defined(ENABLE_NOTIFICATION_SERVER_SUPPORT) && defined(ENABLE_MGW_IPC_SW_DLD_SERVER_SUPPORT) */

