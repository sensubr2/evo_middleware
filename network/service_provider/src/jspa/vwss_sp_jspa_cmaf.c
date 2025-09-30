/**********************************************************************
*
* Copyright (c) Cisco Systems Inc. 2014
*
* P R O P R I E T A R Y  &  C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with any other
* associated intellectual property rights are vested in Cisco Systems and may
* not be used except in accordance with the terms of the license that you have
* entered into with Cisco Systems Inc.. Use of this material without an express
* license from Cisco Systems Inc. shall be an infringement of copyright and any
* other intellectual property rights that may be incorporated with this material.
*
***********************************************************************
*
* Project Name     : MH_VWS
* Task/Module Name :
* File Name        : vwss_sp_jspa_cmaf.c
* Author           : Prabahar K
* Description      : Provides CMAF JSPA interfaces for VWS
*
***********************************************************************/
/* General Includes */
#include "type.h"
#include "device.h"
#include "xtv1_037.h"
#include "xtvtypes.h"

/* CMCF Includes */
#include "system_common.h"
#include "diag.h"
#include "diag_log.h"
#include "systemutil_thread.h"
#include "systemutil_dlist.h"
#include "systemitc_api.h"
#include "systemtime.h"
#include "systemlang.h"
#include "dbengine_api.h"
#include "systemconfig_private.h"
#include "systemutil_json.h"

/* API Includes */
#include "apitype.h"
#include "api_ffs.h"
#include "apisvm.h"
#include "apigui.h"
#include "apiofs.h"
#include "apiinit.h"
#include "apiprov.h"
#include "apicagen.h"
#include "apihdtv.h"
#include "apidlddg.h"
#include "locator.h"
#include "memcfg.h"
#include "apicaprv.h"

#include "api_cmm.h"
#include "device.h"
#include "apisvm.h"
#include "apisienq.h"
#include "appmgr.h"


/* VWS includes */
#include "vws_json.h"

/* Inter module includes */
#include "content_util.h"

/* VWSS includes */
#include "vwss_api.h"
#include "vwss_diag.h"
#include "vwss_sp.h"
#include "vws_common.h"
#include "vwss_common.h"
#include "vwss_sp_util.h"
#include "vwss_api_types.h"
#include "vwss_sp_jspa.h"
#include "vwss_sp_jspa_cmaf.h"
#include "vws_context.h"


#define CMAF_QUERY_THREAD_EVENT          (1)
#define CMAF_QUERY_THREAD_PRIORITY       (226)
#define CMAF_QUERY_THREAD_STACK_SIZE     (4096)
#define CMAF_QUERY_THREAD_NAME           ("CMAFQueryThread")

#define CMAF_ASYNC_REQUEST_WAITTIME      (5)
#define CMAF_MAX_CRX_URL_LENGTH          (256)
#define CMAF_APP_INFO_FIELD_BUFFER_SIZE  (40)

typedef SYSTEM_STATUS (*CMAFRequestHandler)(VWSS_SP_REQUEST_PARAMS *request_params);

typedef struct _CMAF_COMMAND
{
    char* path;
    CMAFRequestHandler handler;

} CMAF_COMMAND;


ULONG manifest_trans_protocol_map[]={MANIFEST_TRANSPORT_PROTOCOL_IP, MANIFEST_TRANSPORT_PROTOCOL_CAROUSEL};
ULONG manifest_download_state_map[]={0, MANIFEST_DOWNLOADSTATE_IN_QUEUE, MANIFEST_DOWNLOADSTATE_DOWNLOADED, MANIFEST_DOWNLOADSTATE_DOWNLOADED};


typedef struct _CMAF_THREAD_PAYLOAD
{
    VWSS_SP_REQUEST_PARAMS* params;

} CMAF_THREAD_PAYLOAD;

typedef struct CMAF_ASYNC_RESPONSE_DATA_
{
    APPMGR_CMAF_Request_Type cmaf_req_type;
    APPMGR_Request_Reply_Data reply_data;
}CMAF_ASYNC_RESPONSE_DATA;


static bool f_cmaf_query_initialize = false;

SYSTEMUTIL_THR_Cond_t  f_pcond_cmaf;
SYSTEMUTIL_THR_CondAttr_t f_pcond_cmaf_attr;

SYSTEMUTIL_THR_Mutex_t f_pmutex_cmaf;
SYSTEMUTIL_CTX_Context f_cmaf_context;

static SYSTEMUTIL_THR_Thread_t  f_cmaf_query_task_handle = SYSTEMUTIL_THR_INITIALIZER;
static SYSTEMITC_API_QUEUE f_cmaf_query_event_queue; /* TODO: Check if it is really needed, can we pass null */
static uint32_t f_cmaf_query_stack_array[1];

CMAF_ASYNC_RESPONSE_DATA f_cmaf_async_data;


static SYSTEM_STATUS CreateCMAFQueryThread(void);
static void* CMAFQueryThread(void *arg);
static void AsyncHandleCMAFQuery(VWSS_SP_REQUEST_PARAMS *request_params);
static SYSTEM_STATUS DispatchEventHandler(const CMAF_COMMAND* cmaf_handler_list, uint16_t handler_len,
    VWSS_SP_REQUEST_PARAMS *request_params);
static SYSTEM_STATUS AsyncHandleCMAFInstall(VWSS_SP_REQUEST_PARAMS *request_params);
static SYSTEM_STATUS SyncHandleCMAFList(VWSS_SP_REQUEST_PARAMS *request_params);
static SYSTEM_STATUS AsyncHandleCMAFLaunch(VWSS_SP_REQUEST_PARAMS *request_params);
static SYSTEM_STATUS BlockCmafThread(CMAF_ASYNC_RESPONSE_DATA *cmaf_async_data, uint16_t wait_time_secs );
static void CMAFRequestHandlerCallback(APPMGR_CMAF_Request_Type cmaf_req_type,
                     APPMGR_Request_Reply_Data *reply_data);
static SYSTEM_STATUS InitJson(VWS_JSON_Context_t *json_resp,
                     VWSS_SP_REQUEST_PARAMS *request_params);
static SYSTEM_STATUS TermJson(VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS CMAFGetJSONFromReplyData(VWS_JSON_Context_t *json_resp,
                     CMAF_ASYNC_RESPONSE_DATA *cmaf_async_data );

static SYSTEM_STATUS CMAFGetJSONFromAppList(VWS_JSON_Context_t *json_resp, APPMGR_ApplicationHandle *app_list, ULONG apps_count, ULONG request_id);
static SYSTEM_STATUS CMAFAddAppInfoToJSON(VWS_JSON_Context_t *json_resp, ApplicationInfo *app_info, ULONG apphandle, ULONG adddelimiter);
static SYSTEM_STATUS CMAFAddCustomDataToJSON(VWS_JSON_Context_t *json_resp, ApplicationInfo *app_info);


static const CMAF_COMMAND f_cmaf_query_cmd_list[] = {
            {JSPA_CMAF_QUERY_INSTALL,               AsyncHandleCMAFInstall},
            {JSPA_CMAF_QUERY_LIST,                  SyncHandleCMAFList},
            {JSPA_CMAF_QUERY_LAUNCH,                AsyncHandleCMAFLaunch},
            {JSPA_CMAF_QUERY_START_ACTIVITY,        VWSS_SP_JSPA_HandleCMAFStartActivity},
            {JSPA_CMAF_QUERY_INTENT_RESPONSE,       VWSS_SP_JSPA_HandleCMAFIntentResponse}
        };

SYSTEM_STATUS VWSS_SP_JSPA_CMAF_Init(void)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    APP_TAG app_tag = 0;
    VWSS_DECLARE_FN();
    if(!f_cmaf_query_initialize)
    {
       APPMGR_Client_RegisterCMAFRequestHandler(app_tag, (APPMGR_CMAF_REQUEST_HANDLER)CMAFRequestHandlerCallback);
       if (!SYSTEM_STATUS_IS_OK(status = SYSTEMUTIL_THR_CondInit(&f_pcond_cmaf, &f_pcond_cmaf_attr)))
       {
          VWSS_LOG_ERROR(("VWSS_SP_JSPA_CMAF_Init failed in system cond init !..."));
       }
       else if(!SYSTEM_STATUS_IS_OK( status = VWS_ctxGet(&f_cmaf_context)))
       {
          VWSS_LOG_ERROR(("VWSS_SP_JSPA_CMAF_Init failed in system context create !..."));
       }
       else if (!SYSTEM_STATUS_IS_OK(status = SYSTEMUTIL_THR_MutexInit(&f_pmutex_cmaf, NULL, f_cmaf_context)))
       {
          VWSS_LOG_ERROR(("VWSS_SP_JSPA_CMAF_Init failed in system mutext init !..."));
       }
       else if (!SYSTEM_STATUS_IS_OK(status = CreateCMAFQueryThread()))
       {
          VWSS_LOG_ERROR(("VWSS_SP_JSPA_CMAF_Init failed in thread creation!.."));
       }
       else
       {
            VWSS_LOG_INFO(("VWSS_SP_JSPA_CMAF_Init Success"));
            f_cmaf_query_initialize = true;
       }
    }
    return status;

}

SYSTEM_STATUS VWSS_SP_JSPA_HandleCMAFQuery(VWSS_SP_REQUEST_PARAMS *request_params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    VWSS_SP_REQUEST_PARAMS *params = NULL;
    CMAF_THREAD_PAYLOAD payload = {0};

    VWSS_DECLARE_FN();

    if (request_params != NULL)
    {
        if (!f_cmaf_query_initialize)
        {
            VWSS_LOG_ERROR(("Module Not Initialized!"));
            status = VWSS_API_STATUS_UNKNOWN_ERROR;
        }
        else if (!SYSTEM_STATUS_IS_OK(status =
                VWSS_UTIL_CreateRequestParams(request_params, &params)))
        {
            VWSS_LOG_ERROR(("Create Request Params failed!.."));
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        }
        else
        {
            VWSS_LOG_INFO(("Posting Event[%d] to Query Thread", CMAF_QUERY_THREAD_EVENT));
            payload.params = params;
            status = SYSTEMITC_API_PostEvent(&f_cmaf_query_event_queue,
                CMAF_QUERY_THREAD_EVENT, &payload, sizeof(payload));
        }

        if (!SYSTEM_STATUS_IS_OK(status))
        {
            SP_JSPA_PostInternalServerError(request_params);
            if (params != NULL)
            {
                /* Destroy only if created  */
                VWSS_UTIL_DestroyRequestParams(params);
                params = NULL;
            }

            /* Change the status to OK as already ERROR has been posted to application */
            status = VWSS_API_STATUS_OK;
        }
    }
    else
    {
        VWSS_LOG_ERROR(("Request Params NULL !"));
        status = VWSS_API_STATUS_UNKNOWN_ERROR;
    }
    return status;
}

static SYSTEM_STATUS CreateCMAFQueryThread(void)
{
    SYSTEM_STATUS api_status = VWSS_API_STATUS_ERROR;
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    SYSTEMUTIL_CTX_Context sysutil_ctx;

    VWSS_DECLARE_FN();

    /* Client context will be created only once. */
    if (!SYSTEM_STATUS_IS_OK(status = VWS_ctxGet(&sysutil_ctx)))
    {
        VWSS_LOG_ERROR(("VWS_ctxGet: Failed - status=%u", status));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = SYSTEMITC_API_CreateEventQueue(&f_cmaf_query_event_queue)))
    {
        VWSS_LOG_ERROR(("SYSTEMITC_API_CreateEventQueue: Failed - status=%u", status));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = SYSTEMUTIL_THR_SetPriority(&f_cmaf_query_task_handle,
            CMAF_QUERY_THREAD_PRIORITY)))
    {
        VWSS_LOG_ERROR(("SYSTEMUTIL_THR_SetPriority: Failed - status=%u", status));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = SYSTEMUTIL_THR_SetStack(&f_cmaf_query_task_handle,
            CMAF_QUERY_THREAD_STACK_SIZE, &f_cmaf_query_stack_array)))
    {
        VWSS_LOG_ERROR(("SYSTEMUTIL_THR_SetStack: Failed - status=%u", status));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = SYSTEMUTIL_THR_SetDetachState(&f_cmaf_query_task_handle,
            SYSTEMUTIL_THR_STATE_JOINABLE)))
    {
        VWSS_LOG_ERROR(("SYSTEMUTIL_THR_SetDetachState: Failed - status=%u", status));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = SYSTEMUTIL_THR_Create(&f_cmaf_query_task_handle,
                CMAF_QUERY_THREAD_NAME, CMAFQueryThread, NULL, sysutil_ctx)))
    {
        VWSS_LOG_ERROR(("CreateCMAFQueryThread: SYSTEMUTIL_THR_Create: Failed - status=%u", status));
    }
    else
    {
        api_status = VWSS_API_STATUS_OK;
        VWSS_LOG_INFO(("Task:%s Created", CMAF_QUERY_THREAD_NAME));
    }
    return api_status;
}

static void* CMAFQueryThread(void *arg)
{
    SYSTEM_STATUS status = SYSTEMITC_OK;
    uint8_t pl[SYSTEMITC_API_MAX_PAYLOAD_SIZE] = {0};
    uint32_t event;
    uint32_t pl_sz;
    uint32_t ret_val = 0;
    CMAF_THREAD_PAYLOAD* payload = NULL;

    VWSS_DECLARE_FN();
    VWSS_LOG_INFO(("Inside CMAFQueryThread"));

    while (status == SYSTEMITC_OK)
    {
        /* wait for event */
        VWSS_LOG_INFO(("Pending on ITC Queue"));
        status = SYSTEMITC_API_PendEvent(&f_cmaf_query_event_queue, SYSTEMITC_API_PEND_FOREVER);

        if (status == SYSTEMITC_OK)
        {
            /* Read event*/
            pl_sz = (uint32_t)SYSTEMITC_API_MAX_PAYLOAD_SIZE;
            status = SYSTEMITC_API_ReadEvent(&f_cmaf_query_event_queue, &event, &pl[0], &pl_sz);
            VWSS_LOG_INFO(("CMAFQueryThread Recevied Event[%d]", event));

            if (status == SYSTEMITC_OK)
            {
                payload = (CMAF_THREAD_PAYLOAD*)pl;
                switch (event)
                {
                    case CMAF_QUERY_THREAD_EVENT:
                        AsyncHandleCMAFQuery(payload->params);
                        break;
                    default:
                        VWSS_LOG_ERROR(("Unknown Event[%d]", event));
                        break;
                }
            }
            else
            {
                VWSS_LOG_ERROR(("Failed to read the event queue"));
            }
        }
        else
        {
            VWSS_LOG_ERROR(("Failed to pend on event queue"));
        }
    }

    SYSTEMUTIL_THR_Exit((void *)&ret_val);

    VWSS_LOG_ERROR(("Thread Q Failed, Exiting from Thread"));
    return 0;
}

static void AsyncHandleCMAFQuery(VWSS_SP_REQUEST_PARAMS *request_params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    uint16_t array_len = sizeof(f_cmaf_query_cmd_list)/sizeof(CMAF_COMMAND);

    VWSS_DECLARE_FN();

    VWSS_LOG_INFO(("Handling transferred to CMAF Query Thread"));
    status = DispatchEventHandler(f_cmaf_query_cmd_list, array_len, request_params);

    if (status == VWSS_API_STATUS_INVALID_PARAMETER)
    {
        SP_JSPA_PostNotFoundError(request_params);
    }
    else if (!SYSTEM_STATUS_IS_OK(status))
    {
        SP_JSPA_PostInternalServerError(request_params);
    }

    VWSS_UTIL_DestroyRequestParams(request_params);
}

static SYSTEM_STATUS DispatchEventHandler(const CMAF_COMMAND* cmaf_handler_list, uint16_t handler_len,
    VWSS_SP_REQUEST_PARAMS *request_params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    uint16_t idx = 0;

    VWSS_DECLARE_FN();

    for (idx = 0; idx < handler_len; idx++)
    {
        if (IS_STARTS_WITH((const char*)request_params->path, cmaf_handler_list[idx].path))
        {
            status = cmaf_handler_list[idx].handler(request_params);
            break;
        }
    }

    if (idx >= handler_len)
    {
        VWSS_LOG_ERROR(("Path[%s] not found in the CMAF List !", request_params->path));
        status = VWSS_API_STATUS_INVALID_PARAMETER;
    }

    return status;
}

static SYSTEM_STATUS SyncHandleCMAFList(VWSS_SP_REQUEST_PARAMS *request_params)
{
   VWS_JSON_Context_t json_resp = {0};
   int8_t *request_id_ptr = NULL;
   uint32_t request_id= 0U;
   uint8_t ret = 0;
   SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
   uint16_t http_code = VWSS_SP_HTTP_CODE_400;
   APPMGR_ApplicationHandle application_array[APPMGR_LIST_MAX_APPLICATIONS] = {0};
   ULONG nb_applications = APPMGR_LIST_MAX_APPLICATIONS;

   VWSS_LOG_FN_ENTRY();
   do
   {
      if(!VWS_UTIL_IsValidRequest(request_params))
      {
         VWSS_LOG_ERROR(("Invalid Params !!"));
         break;
      }
      if(VWSS_API_STATUS_OK != (InitJson(&json_resp, request_params)))
      {
         VWSS_LOG_ERROR(("InitJson failed !!"));
         break;
        }
      if(request_params->query == NULL)
      {
         VWSS_LOG_ERROR(("Query string is NULL !!"));
         break;
      }
      request_id_ptr = strtok(request_params->query,"&");
      if(request_id_ptr == NULL)
      {
         VWSS_LOG_ERROR(("Couldnt find any request ID !!"));
         break;
      }
      ret = sscanf(request_id_ptr, "requestId=%d",&request_id);
      if(ret != 1)
      {
         VWSS_LOG_ERROR(("Couldnt find parse request ID !!"));
         break;
      }
      if(APPMGR_Client_AppList(application_array, &nb_applications) != OK)
      {
         VWSS_LOG_ERROR(("Couldnt Load application List"));
         break;
      }
      if(VWSS_API_STATUS_OK != (status = CMAFGetJSONFromAppList(&json_resp, application_array, nb_applications, request_id)))
      {
         VWSS_LOG_ERROR(("Failed to create JSON from applist"));
         break;
      }
      http_code = VWSS_SP_HTTP_CODE_200;
   }while(0);
   if(status != VWSS_API_STATUS_OK)
   {
      VWS_JSON_Clear_Buffer(&json_resp);
      VWS_JSON_StartObject(&json_resp);
      VWS_Format_Uint32_Property_To_JSON(&json_resp,JSON_FIELD_REQUEST_ID,request_id);
      VWS_JSON_EndObject(&json_resp);
   }
   VWSS_LOG_INFO(("AsyncHandleCMAFInstall sending response with json resp[%s] resp_length[%d] buf_length[%d] ",json_resp.buffer,json_resp.size,json_resp.size));
   request_params->response_callback(request_params->user_data, http_code,
   strlen(json_resp.buffer), VWSS_SP_CONTENT_TYPE_TEXT_PLAIN, true, NULL, json_resp.buffer,
   strlen(json_resp.buffer)+1, false);
   TermJson(&json_resp);
    VWSS_LOG_FN_EXIT( status);
   return status;
}
static SYSTEM_STATUS AsyncHandleCMAFInstall(VWSS_SP_REQUEST_PARAMS *request_params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    uint16_t http_code = VWSS_SP_HTTP_CODE_400;
    int8_t *app_bundle_url = NULL;
    uint8_t crx_url[CMAF_MAX_CRX_URL_LENGTH] = {0};
    int8_t *request_id_ptr = NULL;
    uint32_t request_id= 0U;
    VWS_JSON_Context_t json_resp = {0};
    uint8_t ret = 0;
    CMAF_ASYNC_RESPONSE_DATA cmaf_async_data = {0};

    VWSS_DECLARE_FN();


    if(!VWS_UTIL_IsValidRequest(request_params))
    {
        VWSS_LOG_ERROR(("Invalid Params !!"));
        return status;
    }
    if(VWSS_API_STATUS_OK != (InitJson(&json_resp, request_params)))
    {
        VWSS_LOG_ERROR(("InitJson failed !!"));
    }


    if(request_params->query != NULL)
    {
        request_id_ptr = strtok((char*)request_params->query,"&");
    }

    if(request_id_ptr != NULL)
    {
        app_bundle_url = strtok(NULL,"&");
        if(app_bundle_url!= NULL)
        {
            VWSS_LOG_INFO(("Parsed params request_id[%s] app_bundle_url[%s] \n",request_id_ptr,app_bundle_url));

            /*extract the request_id */
            ret = sscanf(request_id_ptr, "requestId=%d",&request_id);
            if(ret == 1)
            {
                VWSS_LOG_INFO(("parsed request_id as int [%d] \n",request_id));
            }
            else
            {
                VWSS_LOG_INFO(("failed in request_id str to int conversion\n"));
                status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
            }
            /*extract the bundle url */
            ret = sscanf(app_bundle_url, "appBundleURL=%s",crx_url);
            if(ret == 1)
            {
                VWSS_LOG_INFO(("parsed appBundleURL as  [%s] \n",crx_url));
            }
            else
            {
                VWSS_LOG_INFO(("failed in extracting appBundleURL \n"));
                status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
            }
        }
    }

    VWSS_LOG_INFO(("Done with query parsing with ret status[%d]\n",ret));


    /* If request params query parsing successfull, process the install request */
    if (ret == 1)
    {
        VWSS_LOG_INFO(("[VWS]Path[%d]:%s, Query[%d]:%s", request_params->path_length, request_params->path,
        request_params->query_length, request_params->query));

        VWSS_LOG_INFO(("\n[VWS]AsyncHandleCMAFInstall received appBundleURL as [%s]  \n",crx_url));

        status = APPMGR_Internal_AppInstall(crx_url,request_id);
        if(status == OK)
        {
            status = BlockCmafThread(&cmaf_async_data, CMAF_ASYNC_REQUEST_WAITTIME);

            if(status == VWSS_API_STATUS_OK)
            {
                VWSS_LOG_INFO(("AsyncHandleCMAFInstall success in async install request "));
                http_code = VWSS_SP_HTTP_CODE_200;
            }
        }
        else
        {
            VWSS_LOG_ERROR(("AsyncHandleCMAFInstall failed in APPMGR_Internal_AppInstall with status %d internal_error[%d]",status, (VWSS_API_STATUS_INTERNAL_SERVER_ERROR)));
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        }
    }

    if(http_code != VWSS_SP_HTTP_CODE_200)
    {
        VWSS_LOG_ERROR(("AsyncHandleCMAFInstall failed in install with request_id[%d] status[%d] ",request_id,status));
        cmaf_async_data.reply_data.requestId = request_id;
        cmaf_async_data.reply_data.status = status;
        cmaf_async_data.reply_data.appHandle = 0;
    }

    /* Convert the appmgr reply to a json string */
    (void)CMAFGetJSONFromReplyData(&json_resp, &cmaf_async_data);
    status = VWSS_API_STATUS_OK;

    VWSS_LOG_INFO(("AsyncHandleCMAFInstall sending response with json resp[%s] resp_length[%d] buf_length[%d] ",json_resp.buffer,json_resp.size,json_resp.size));
    request_params->response_callback(request_params->user_data, http_code,
    strlen(json_resp.buffer), VWSS_SP_CONTENT_TYPE_TEXT_PLAIN, true, NULL, json_resp.buffer,
    strlen(json_resp.buffer)+1, false);

    TermJson(&json_resp);
    return status;
}

static SYSTEM_STATUS AsyncHandleCMAFLaunch(VWSS_SP_REQUEST_PARAMS *request_params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    uint16_t http_code = VWSS_SP_HTTP_CODE_400;
    int8_t *app_handle_ptr = NULL;
    uint32_t app_handle = 0U;
    int8_t *request_id_ptr = NULL;
    uint32_t request_id = 0U;
    VWS_JSON_Context_t json_resp = {0};
    uint8_t ret = 0;
    CMAF_ASYNC_RESPONSE_DATA cmaf_async_data = {0};

    VWSS_DECLARE_FN();
    VWSS_LOG_INFO(("AsyncHandleCMAFLaunch ... "));

    if(!VWS_UTIL_IsValidRequest(request_params))
    {
        VWSS_LOG_ERROR(("Invalid Params !!"));
        return status;
    }

    do
    {
       if(VWSS_API_STATUS_OK != (InitJson(&json_resp, request_params)))
       {
          VWSS_LOG_ERROR(("InitJson failed !!"));
          break;
       }

       if(request_params->query == NULL)
       {
          VWSS_LOG_ERROR(("Query string is NULL !!"));
          break;
       }

       request_id_ptr = strtok((char*)request_params->query,"&");
       if(request_id_ptr == NULL)
       {
          VWSS_LOG_ERROR(("Couldnt find any request ID !!"));
          break;
       }

       app_handle_ptr = strtok(NULL,"&");
       if(app_handle_ptr == NULL)
       {
          VWSS_LOG_ERROR(("Couldnt find any appHandle !!"));
          break;
       }

       VWSS_LOG_INFO(("Parsed params request_id[%s] appId[%s] \n",request_id_ptr,app_handle_ptr));

       /*extract the requestId */
       ret = sscanf(request_id_ptr, "requestId=%d",&request_id);
       if(ret != 1)
       {
          VWSS_LOG_ERROR(("failed in request_id str to int conversion\n"));
          status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
          break;
       }

       /*extract the apphandle */
       ret = sscanf(app_handle_ptr, "appHandle=%d",&app_handle);
       if(ret != 1)
       {
          VWSS_LOG_ERROR(("failed in appHandle str to int conversion\n"));
          status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
          break;
       }

       status = APPMGR_Client_AppLaunch(request_id,app_handle);
       if(status != OK)
       {
          VWSS_LOG_ERROR(("failed in APPMGR_Client_AppLaunch with status [%d] \n",status));
          status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
          break;
       }

       status = BlockCmafThread(&cmaf_async_data, CMAF_ASYNC_REQUEST_WAITTIME);
       if(status != VWSS_API_STATUS_OK)
       {
          VWSS_LOG_ERROR(("failed in BlockCmafThread with status [%d] \n",status));
          status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
          break;
       }

       VWSS_LOG_INFO(("AsyncHandleCMAFLaunch success in launch request "));
       http_code = VWSS_SP_HTTP_CODE_200;
       status = VWSS_API_STATUS_OK;

    }while(0);

    if(http_code != VWSS_SP_HTTP_CODE_200)
    {
       VWSS_LOG_ERROR(("AsyncHandleCMAFLaunch failed in launch with request_id[%d] status[%d] ",request_id,status));
       cmaf_async_data.reply_data.requestId = request_id;
       cmaf_async_data.reply_data.status = status;
       cmaf_async_data.reply_data.appHandle = app_handle;
    }


    /* Convert the appmgr reply to a json string */
    (void)CMAFGetJSONFromReplyData(&json_resp, &cmaf_async_data);
    status = VWSS_API_STATUS_OK;

    VWSS_LOG_INFO(("AsyncHandleCMAFLaunch sending response with json resp[%s] resp_length[%d] buf_length[%d] ",json_resp.buffer,json_resp.size,json_resp.size));
    request_params->response_callback(request_params->user_data, http_code,
    strlen(json_resp.buffer), VWSS_SP_CONTENT_TYPE_TEXT_PLAIN, true, NULL, json_resp.buffer,
    strlen(json_resp.buffer)+1, false);


    TermJson(&json_resp);
    VWSS_LOG_INFO(("AsyncHandleCMAFLaunch exiting with status %d",status));
    return status;
}

static SYSTEM_STATUS BlockCmafThread(CMAF_ASYNC_RESPONSE_DATA *cmaf_async_data, uint16_t wait_time_secs )
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    struct timeval now;
    struct timespec time_out;

    VWSS_DECLARE_FN();
    gettimeofday(&now,NULL);
    /* timed wait for async request to complete*/
    time_out.tv_sec = now.tv_sec + wait_time_secs;
    time_out.tv_nsec = now.tv_usec * 1000;

    (void)SYSTEMUTIL_THR_MutexLock(&f_pmutex_cmaf);
    VWSS_LOG_INFO(("BlockCmafThread getting into cond wait for async request to complete"));

    /* reset the async info */
    memset(&f_cmaf_async_data, 0, sizeof(&f_cmaf_async_data));
    status = SYSTEMUTIL_THR_CondTimedWait(&f_pcond_cmaf,&f_pmutex_cmaf,&time_out);
    if(status == SYSTEMUTIL_STATUS_TIMEDOUT )
    {
        VWSS_LOG_ERROR(("BlockCmafThread failed as TIMED OUT in cond wait with status [%x] ",status));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    }
    else if(status != SYSTEMUTIL_STATUS_OK )
    {
        VWSS_LOG_ERROR(("BlockCmafThread failed in cond wait with status [%x] ",status));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    }
    else
    {

        cmaf_async_data->cmaf_req_type = f_cmaf_async_data.cmaf_req_type;
        cmaf_async_data->reply_data.requestId = f_cmaf_async_data.reply_data.requestId;
        cmaf_async_data->reply_data.appHandle = f_cmaf_async_data.reply_data.appHandle;
        cmaf_async_data->reply_data.status = f_cmaf_async_data.reply_data.status;
        if(f_cmaf_async_data.reply_data.status == OK)
        {
            status = VWSS_API_STATUS_OK;
            cmaf_async_data->reply_data.status = VWSS_API_STATUS_OK;
            VWSS_LOG_INFO(("BlockCmafThread success in cond wait with status [%x] ",status));
        }
        else
        {
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            cmaf_async_data->reply_data.status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            VWSS_LOG_ERROR(("BlockCmafThread success in cond wait but with failed appmgr status [%x] ",status));
        }

    }
    (void)SYSTEMUTIL_THR_MutexUnlock(&f_pmutex_cmaf);
    return status;

}

static void CMAFRequestHandlerCallback(APPMGR_CMAF_Request_Type cmaf_req_type,
                     APPMGR_Request_Reply_Data *reply_data)
{
    VWSS_DECLARE_FN();

    VWSS_LOG_INFO(("CMAFRequestHandlerCallback type [%u], data ptr[0x%x]\n",cmaf_req_type,reply_data));
    switch(cmaf_req_type)
    {
        case APPMGR_CMAF_Install_Request:
        case APPMGR_CMAF_Launch_Request:
        {
            if(reply_data)
            {
                (void)SYSTEMUTIL_THR_MutexLock(&f_pmutex_cmaf);
                VWSS_LOG_INFO(("CMAFRequestHandlerCallback received reply as request_id[%d] apphandle[%d] status[%d] ",reply_data->requestId,reply_data->appHandle,reply_data->status));
                f_cmaf_async_data.cmaf_req_type = cmaf_req_type;
                f_cmaf_async_data.reply_data.appHandle = reply_data->appHandle;
                f_cmaf_async_data.reply_data.requestId= reply_data->requestId;
                f_cmaf_async_data.reply_data.status= reply_data->status;
                if(!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_THR_CondSignal(&f_pcond_cmaf)))
                {
                    VWSS_LOG_ERROR(("CMAFRequestHandlerCallback failed in cond signal "));
                }
                (void)SYSTEMUTIL_THR_MutexUnlock(&f_pmutex_cmaf);
            }
            else
            {
                VWSS_LOG_ERROR(("CMAFRequestHandlerCallback failed as received null param"));
            }
            break;
        }
        default:
        {
            VWSS_LOG_ERROR(("CMAFRequestHandlerCallback received unknown response with requestType[%d] ",cmaf_req_type));
            break;
        }
    }
    VWSS_LOG_INFO(("Exiting CMAFRequestHandlerCallback type [%u], data ptr[0x%x]\n",cmaf_req_type,reply_data));

}

static SYSTEM_STATUS InitJson(VWS_JSON_Context_t *json_resp,
                     VWSS_SP_REQUEST_PARAMS *request_params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;

    VWSS_LOG_FN_ENTRY();

    /* create context for JSON response creation */
    if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_Context_Init(json_resp)))
    {
        VWSS_LOG_ERROR(("InitJson failed"));
    }
    else
    {
        /* Initialise the response */
        json_resp->respCb = request_params->response_callback;
        json_resp->userData = request_params->user_data;

        status = VWSS_API_STATUS_OK;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS TermJson(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;

    VWSS_LOG_FN_ENTRY();

    status = VWS_JSON_Context_Term(json_resp);

    VWSS_LOG_FN_EXIT( status);

    return status;
}

static SYSTEM_STATUS CMAFAddAppInfoToJSON(VWS_JSON_Context_t *json_resp, ApplicationInfo *app_info, ULONG apphandle, ULONG adddelimiter)
{
   SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
   uint8_t buf[CMAF_APP_INFO_FIELD_BUFFER_SIZE] = {0};
   uint8_t *str = NULL;
   ULONG len = 0;
    VWSS_LOG_FN_ENTRY();
   do
   {
      if(!app_info)
      {
         VWSS_LOG_ERROR(("App Info is Null !!"));
         break;
      }
      if(adddelimiter && (VWS_STATUS_OK != (VWS_JSON_AddDelimiter(json_resp))))
      {
         VWSS_LOG_ERROR(("VWS_JSON_AddDelimiter failed !!"));
         break;
      }
       if(VWS_STATUS_OK != (status = VWS_JSON_StartObject(json_resp)))
      {
         VWSS_LOG_ERROR(("VWS_JSON_StartObject failed !!"));
         break;
      }
      sprintf(buf, "%lu", apphandle);
      if(VWS_STATUS_OK != (VWS_Format_String_Property_To_JSON(json_resp, JSON_FIELD_APP_HANDLE, buf)))
      {
         VWSS_LOG_ERROR(("Error while setting JSON_FIELD_APP_HANDLE !!"));
         break;
      }
      sprintf(buf, "%lu", app_info->appID);
      if(VWS_STATUS_OK != (VWS_Format_String_Property_To_JSON(json_resp, JSON_FIELD_APP_ID, buf)))
      {
         VWSS_LOG_ERROR(("Error while setting JSON_FIELD_APP_ID !!"));
         break;
      }

      /* provider id */
      sprintf(buf, "%lu", app_info->providerID);
      if(VWS_STATUS_OK != (VWS_Format_String_Property_To_JSON(json_resp, JSON_FIELD_APP_PROVIDER_ID, buf)))
      {
         VWSS_LOG_ERROR(("Error while setting JSON_FIELD_PROVIDER_ID !!"));
         break;
      }

      /* app version */
      buf[0]='\0';
      str = buf;
      if(app_info->version)
      {
         str = app_info->version;
      }
      if(VWS_STATUS_OK != (VWS_Format_String_Property_To_JSON(json_resp, JSON_FIELD_APP_VERSION, str)))
      {
         VWSS_LOG_ERROR(("Error while setting JSON_FIELD_APP_VERSION !!"));
         break;
      }

      /* appname */
      buf[0]='\0';
      str = buf;
      if(app_info->editorialData.names[0].name)
      {
         str = app_info->editorialData.names[0].name;
      }
      if(VWS_STATUS_OK != (VWS_Format_String_Property_To_JSON(json_resp, JSON_FIELD_APP_NAME, str)))
      {
         VWSS_LOG_ERROR(("Error while setting JSON_FIELD_APP_NAME !!"));
         break;
      }

      /* app description */
      buf[0]='\0';
      str = buf;
      if(app_info->editorialData.descriptions[0].desc)
      {
         str = app_info->editorialData.descriptions[0].desc;
      }
      if(VWS_STATUS_OK != (VWS_Format_String_Property_To_JSON(json_resp, JSON_FIELD_APP_DESCRIPTION, str)))
      {
         VWSS_LOG_ERROR(("Error while setting JSON_FIELD_APP_DESCRIPTION !!"));
         break;
      }

      /* apptype */
      if(VWS_STATUS_OK != (VWS_Format_Uint32_Property_To_JSON(json_resp, JSON_FIELD_APP_TYPE, (ULONG)app_info->type)))
      {
         VWSS_LOG_ERROR(("Error while setting JSON_FIELD_APP_TYPE !!"));
         break;
      }

      /* web_url */

      buf[0]='\0';
      str = buf;
      if(app_info->signallingData.transportData.startObject)
      {
         str = app_info->signallingData.transportData.startObject;
      }
      if(VWS_STATUS_OK != (VWS_Format_String_Property_To_JSON(json_resp, JSON_FIELD_APP_WEB_URL, str)))
      {
         VWSS_LOG_ERROR(("Error while setting JSON_FIELD_APP_WEB_URL !!"));
         break;
      }

      /* baseurl */
      buf[0]='\0';
      str = buf;
      /* app_info fields are updated to Manifest version 2.0
         This will be updated later as per list REST API spec
       */
      if(VWS_STATUS_OK != (VWS_Format_String_Property_To_JSON(json_resp, JSON_FIELD_APP_BASE_URI, str)))
      {
         VWSS_LOG_ERROR(("Error while setting JSON_FIELD_APP_BASE_URI !!"));
         break;
      }
      /* launch url */

      buf[0]='\0';
      str = buf;
      /* app_info fields are updated to Manifest version 2.0
         This will be updated later as per list REST API spec
       */
      if(VWS_STATUS_OK != (VWS_Format_String_Property_To_JSON(json_resp, JSON_FIELD_APP_LAUNCH_URI, str)))
      {
         VWSS_LOG_ERROR(("Error while setting JSON_FIELD_APP_LAUNCH_URI !!"));
         break;
      }

       /* transport protocol */
      if(VWS_STATUS_OK != (VWS_Format_Uint32_Property_To_JSON(json_resp, JSON_FIELD_APP_TRANSPORT_PROTOCOL, manifest_trans_protocol_map[(ULONG)app_info->signallingData.transportData.protocol])))
      {
         VWSS_LOG_ERROR(("Error while setting JSON_FIELD_APP_TRANSPORT_PROTOCOL !!"));
         break;
      }
      /* download state */
      if(VWS_STATUS_OK != (VWS_Format_Uint32_Property_To_JSON(json_resp, JSON_FIELD_APP_DOWNLOAD_STATE, manifest_download_state_map[(ULONG)app_info->downLoadState])))
      {
         VWSS_LOG_ERROR(("Error while setting JSON_FIELD_APP_DOWNLOAD_STATE !!"));
         break;
      }

      sprintf(buf, "%s/%lu.%lu.%s", APPSTORE_APPLICATION_ROOT, app_info->providerID, app_info->appID, app_info->version);
      if(VWS_STATUS_OK != (VWS_Format_String_Property_To_JSON(json_resp, JSON_FIELD_APP_DOWNLOAD_BASE_URI, buf)))
      {
         VWSS_LOG_ERROR(("Error while setting JSON_FIELD_APP_DOWNLOAD_BASE_URI !!"));
         break;
      }

      /* custom Data */
      if(VWS_STATUS_OK != (CMAFAddCustomDataToJSON(json_resp, app_info)))
      {
         VWSS_LOG_ERROR(("Error while setting Custom Data in app_info !!"));
         break;
      }
      if(VWS_STATUS_OK !=(status = VWS_JSON_EndObject(json_resp)))
      {
         VWSS_LOG_ERROR(("VWS_JSON_EndObject failed !!"));
      }
   }while(0);
    VWSS_LOG_FN_EXIT( status);
   return status;
}
static SYSTEM_STATUS CMAFAddCustomDataToJSON(VWS_JSON_Context_t *json_resp, ApplicationInfo *app_info)
{
   SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    VWSS_LOG_FN_ENTRY();
   do
   {
      if(VWS_STATUS_OK != VWS_JSON_AddItem(json_resp, JSON_FIELD_CUSTOMDATA))
      {
         VWSS_LOG_ERROR(("VWS_JSON_AddItem failed !!"));
         break;
      }
      if(VWS_STATUS_OK != VWS_JSON_StartObject(json_resp))
      {
         VWSS_LOG_ERROR(("VWS_JSON_StartObject failed !!"));
         break;
      }
      if(VWS_STATUS_OK!= VWS_JSON_EndObject(json_resp))
      {
         VWSS_LOG_ERROR(("VWS_JSON_EndObject failed !!"));
         break;
      }
      status = VWS_STATUS_OK;
   }while(0);
    VWSS_LOG_FN_EXIT( status);
   return status;
}
static SYSTEM_STATUS CMAFGetJSONFromAppList(VWS_JSON_Context_t *json_resp, APPMGR_ApplicationHandle *app_list, ULONG apps_count, ULONG request_id)
{
   ApplicationInfo *app_info = NULL;
   ULONG i =0;
   ULONG delimiter = 0;
   SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;

    VWSS_LOG_FN_ENTRY();
   do
   {
      if(VWS_STATUS_OK != VWS_JSON_StartObject(json_resp))
      {
         VWSS_LOG_ERROR(("VWS_JSON_StartObject failed !!"));
         break;
      }
      if(VWS_STATUS_OK != VWS_JSON_AddItem(json_resp, JSON_FIELD_APPINFO))
      {
         VWSS_LOG_ERROR(("VWS_JSON_AddItem failed !!"));
         break;
      }
      if( VWS_STATUS_OK != VWS_JSON_StartArray(json_resp))
      {
         VWSS_LOG_ERROR(("VWS_JSON_StartArray failed !!"));
         break;
      }
      if(apps_count > 0 && app_list)
      {
         for(;i < apps_count; i ++)
         {
            APPMGR_ListGetApplication(app_list[i], &app_info);
            if(app_info)
            {
               if(VWS_STATUS_OK != (status = CMAFAddAppInfoToJSON(json_resp, app_info, app_list[i], delimiter)))
               {
                  VWSS_LOG_ERROR(("Adding Application INfo to JSOn failed!!"));
                  break;
               }
               delimiter = 1;
            }
         }
         if(status != VWS_STATUS_OK)
         {
            break;
         }
      }
      if( VWS_STATUS_OK != VWS_JSON_EndArray(json_resp))
      {
         VWSS_LOG_ERROR(("VWS_JSON_EndArray failed !!"));
         break;
      }
      if( VWS_STATUS_OK != VWS_Format_Uint32_Property_To_JSON(json_resp,JSON_FIELD_REQUEST_ID,request_id))
      {
         VWSS_LOG_ERROR(("VWS_JSON_StartArray failed !!"));
         break;
      }
      if(VWS_STATUS_OK!= VWS_JSON_EndObject(json_resp))
      {
         VWSS_LOG_ERROR(("VWS_JSON_EndObject failed !!"));
         break;
      }
      status = VWSS_API_STATUS_OK;
   }while(0);
    VWSS_LOG_INFO(("CMAFGetJSONFromAppList: Exited with status[%u]", status));
    VWSS_LOG_FN_EXIT( status);
   return status;
}
static SYSTEM_STATUS CMAFGetJSONFromReplyData(VWS_JSON_Context_t *json_resp, CMAF_ASYNC_RESPONSE_DATA *cmaf_async_data)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    uint8_t buf[CMAF_APP_INFO_FIELD_BUFFER_SIZE] = {0};

    VWSS_DECLARE_FN();

    VWSS_LOG_INFO(("CMAFGetJSONFromReplyData converting appmgr reply to json string "));

   do
   {
      if(VWS_STATUS_OK != (status = VWS_JSON_StartObject(json_resp)))
      {
         VWSS_LOG_ERROR(("VWS_JSON_StartObject failed !!"));
         break;
      }

      sprintf(buf, "%lu", cmaf_async_data->reply_data.appHandle);
      if (VWS_STATUS_OK != (VWS_Format_String_Property_To_JSON(json_resp,
       JSON_FIELD_APP_HANDLE, buf)))
      {
          VWSS_LOG_ERROR(("Error while setting JSON_FIELD_APP_HANDLE !!"));
          break;
      }

      sprintf(buf, "%lu", cmaf_async_data->reply_data.requestId);
      if (VWS_STATUS_OK != (VWS_Format_String_Property_To_JSON(json_resp,
       JSON_FIELD_REQUEST_ID, buf)))
      {
          VWSS_LOG_ERROR(("Error while setting JSON_FIELD_REQUEST_ID !!"));
          break;
      }

      if (cmaf_async_data->reply_data.status == VWSS_API_STATUS_OK )
      {
         VWSS_LOG_INFO(("Success in converting to JSON format !!"));
         break;
      }

      if(VWS_STATUS_OK != (VWS_Format_Uint32_Property_To_JSON(json_resp,
      JSON_FIELD_API_STATUS, (uint32_t)cmaf_async_data->reply_data.status)))
      {
          VWSS_LOG_ERROR(("Error while setting JSON_FIELD_API_STATUS !!"));
          break;
      }

   }while(0);

    if((status == VWS_STATUS_OK) &&
        (VWS_STATUS_OK != VWS_JSON_EndObject(json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_EndObject failed !!"));
        status = VWSS_API_STATUS_ERROR;
    }
    else if (status == VWS_STATUS_OK)
    {
        VWSS_LOG_INFO(("CMAFGetJSONFromReplyData success  !!"));
        status = VWSS_API_STATUS_OK;
    }
    else
    {
       VWSS_LOG_ERROR(("CMAFGetJSONFromReplyData failed !!"));
       status = VWSS_API_STATUS_ERROR;
    }
    return status;
}


