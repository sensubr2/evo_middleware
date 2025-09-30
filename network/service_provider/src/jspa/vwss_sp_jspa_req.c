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
* File Name        : vwss_sp_jspa.c
* Author           : Saravanan KR
* Description      : Provides JSPA interfaces for VWS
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

/*NVRAM Includes*/
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* AppEngine includes */
#include "appbase.h"
#include "transportstream.h"
#include "diagnostics.h"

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
#ifdef ENABLE_NOTIFICATION_SERVICES_SUUPORT
#include "vwss_sp_jspa_router.h"
#endif /* ENABLE_NOTIFICATION_SERVICES_SUUPORT */


typedef SYSTEM_STATUS (*JSPARequestHandler)(VWSS_SP_REQUEST_PARAMS *request_params);
typedef struct _JSPA_COMMAND
{
    char* path;
    JSPARequestHandler handler;

} JSPA_COMMAND;

typedef struct _JSPA_THREAD_PAYLOAD
{
    VWSS_SP_REQUEST_PARAMS* params;

} JSPA_THREAD_PAYLOAD;


#define JSPA_QUERY_THREAD_PRIORITY      (226)
#define JSPA_QUERY_THREAD_STACK_SIZE    (4096)
#define JSPA_QUERY_THREAD_NAME          ("JspaQueryThread")

#define JSPA_QUERY_THREAD_EVENT         (1)


static SYSTEMUTIL_THR_Thread_t  f_jspa_query_task_handle = SYSTEMUTIL_THR_INITIALIZER;
static SYSTEMITC_API_QUEUE f_jspa_query_event_queue; /* TODO: Check if it is really needed, can we pass null */
static uint32_t f_jspa_query_stack_array[1];

static SYSTEM_STATUS InitJson(VWS_JSON_Context_t *json_resp,
                     VWSS_SP_REQUEST_PARAMS *request_params);

static SYSTEM_STATUS TermJson(VWS_JSON_Context_t *json_resp);

static SYSTEM_STATUS ErrorMessage(VWS_JSON_Context_t *json,
                                  JSPA_ERROR_CODES error_code);

static SYSTEM_STATUS HandleJSPAQuery(VWSS_SP_REQUEST_PARAMS *request_params);

static SYSTEM_STATUS CreateJSPAQueryThread(void);
static void* JSPAQueryThread(void *arg);
static SYSTEM_STATUS DispatchEventHandler(const JSPA_COMMAND* jspa_handler_list, uint16_t handler_len,
    VWSS_SP_REQUEST_PARAMS *request_params);

static void AsyncHandleJSPAQuery(VWSS_SP_REQUEST_PARAMS *request_params);
#ifdef ENABLE_IEX_DEBUG
static SYSTEM_STATUS AsyncHandleJSPAUnitTest(VWSS_SP_REQUEST_PARAMS *request_params);
#endif
static SYSTEM_STATUS AsyncHandleJSPADeviceActiveContextInfo(VWSS_SP_REQUEST_PARAMS *request_params);
static SYSTEM_STATUS AsyncHandleJSPADeviceCardinfo(VWSS_SP_REQUEST_PARAMS *request_params);
static SYSTEM_STATUS AsyncHandleJSPADeviceNetworkinfo(VWSS_SP_REQUEST_PARAMS *request_params);
static SYSTEM_STATUS AsyncHandleJSPADeviceStbinfo(VWSS_SP_REQUEST_PARAMS *request_params);
static SYSTEM_STATUS AsyncHandleJSPADeviceVideoControl(VWSS_SP_REQUEST_PARAMS *request_params);
static SYSTEM_STATUS AsyncHandleJSPAVGCVerifyPin(VWSS_SP_REQUEST_PARAMS *request_params);
static SYSTEM_STATUS AsyncHandleJSPAVGCChangePin(VWSS_SP_REQUEST_PARAMS *request_params);
static SYSTEM_STATUS AsyncHandleJSPADeviceHdmiinfo(VWSS_SP_REQUEST_PARAMS *request_params);
static SYSTEM_STATUS AsyncHandleJSPADeviceAudioControl(VWSS_SP_REQUEST_PARAMS *request_params);

static SYSTEM_STATUS AsyncHandleJSPAPowerMananger(VWSS_SP_REQUEST_PARAMS *request_params);


static bool f_jspa_query_initialize = false;
static const JSPA_COMMAND f_jspa_cmd_list[] = {
#ifdef FEATURE_CMAF
            {JSPA_CMAF_QUERY,               VWSS_SP_JSPA_HandleCMAFQuery},
#endif
            {JSPA_QUERY,                    HandleJSPAQuery},

#ifdef ENABLE_NOTIFICATION_SERVICES_SUUPORT
            {JSPA_EVENT_SOURCE_CREATE,      SP_JSPA_CreateEventSource},
            {JSPA_EVENT_REGISTER,           SP_JSPA_RegisterEventNotification},
            {JSPA_EVENT_UNREGISTER,         SP_JSPA_UnRegisterEventNotification},
            {JSPA_EVENT_SOURCE_DELETE,      SP_JSPA_DeleteEventSource}
#endif /* ENABLE_NOTIFICATION_SERVICES_SUUPORT */
        };

static const JSPA_COMMAND f_jspa_query_cmd_list[] = {
#if defined(ENABLE_IEX_DEBUG) && defined (ENABLE_NOTIFICATION_SERVICES_SUUPORT)
            {JSPA_QUERY_UNITTEST_POSTEVENT,         AsyncHandleJSPAUnitTest},
#endif /* ENABLE_IEX_DEBUG && ENABLE_NOTIFICATION_SERVICES_SUUPORT */
            {JSPA_QUERY_DEVICE_STBINFO,             AsyncHandleJSPADeviceStbinfo},
            {JSPA_QUERY_DEVICE_ACTSYSCTXINFO,       AsyncHandleJSPADeviceActiveContextInfo},
            {JSPA_QUERY_DEVICE_CARDINFO,            AsyncHandleJSPADeviceCardinfo},
            {JSPA_QUERY_DEVICE_NETWORKINFO,         AsyncHandleJSPADeviceNetworkinfo},
            {JSPA_QUERY_DEVICE_VIDEOCONTROL,        AsyncHandleJSPADeviceVideoControl},
            {JSPA_QUERY_VGC_VERIFY_PIN,             AsyncHandleJSPAVGCVerifyPin},
            {JSPA_QUERY_VGC_CHANGE_PIN,             AsyncHandleJSPAVGCChangePin},
            {JSPA_QUERY_DEVICE_HDMIINFO,            AsyncHandleJSPADeviceHdmiinfo},
            {JSPA_QUERY_DEVICE_AUDIO_CONTROL,       AsyncHandleJSPADeviceAudioControl},
            {JSPA_QUERY_POWER_MANAGER,              AsyncHandleJSPAPowerMananger}
        };

SYSTEM_STATUS VWSS_SP_JSPA_Init(void)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;

    VWSS_DECLARE_FN();

    /* Create the notification handler thread and message queue for MW to post the notification */
    if (!f_jspa_query_initialize)
    {
#ifdef ENABLE_NOTIFICATION_SERVICES_SUUPORT
        /* Create the Notification Router module which handles all the notifications from the MW (Notification service)*/
        if (!SYSTEM_STATUS_IS_OK(status = SP_JSPA_Router_Init()))
        {
            VWSS_LOG_ERROR(("VWSS_SP_JSPA_Init failed!.."));
        }
        else
#endif /* ENABLE_NOTIFICATION_SERVICES_SUUPORT */
        {
            /* Create a thread for handling all the JSPA requests */
            if (!SYSTEM_STATUS_IS_OK(status = CreateJSPAQueryThread()))
            {
                VWSS_LOG_ERROR(("VWSS_SP_JSPA_Init failed!.."));
            }
            else
            {
#ifdef FEATURE_CMAF
                if (!SYSTEM_STATUS_IS_OK(status = VWSS_SP_JSPA_CMAF_Init()))
                {
                    VWSS_LOG_ERROR(("VWSS_SP_JSPA_Init failed! in cmaf init.."));
                }
                else
#endif
                {
                    VWSS_LOG_INFO(("VWSS_SP_JSPA_Init Success"));
                    f_jspa_query_initialize = true;
                    status = VWSS_API_STATUS_OK;
                }
            }
        }
    }

    return status;
}

SYSTEM_STATUS VWSS_SP_JSPA_ProcessRequest(VWSS_SP_REQUEST_PARAMS *request_params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    uint16_t array_len = sizeof(f_jspa_cmd_list)/sizeof(JSPA_COMMAND);
    VWSS_DECLARE_FN();

    if (!VWS_UTIL_IsValidRequest(request_params)
        || !(request_params->path)
            || !(request_params->method[0]))
    {
        VWSS_LOG_ERROR(("VWSS_SP_JSPA_ProcessRequest Invalid Params !!"));
        return status;
    }
    else
    {
        status = DispatchEventHandler(f_jspa_cmd_list, array_len, request_params);
        if (status == VWSS_API_STATUS_INVALID_PARAMETER)
        {
            VWSS_LOG_ERROR(("Dispatch Failed status[0x%x]", status));
            SP_JSPA_PostNotFoundError(request_params);
            status = VWSS_API_STATUS_OK;
        }
        else if (!SYSTEM_STATUS_IS_OK(status))
        {
            VWSS_LOG_ERROR(("Dispatch Failed status[0x%x]", status));
            SP_JSPA_PostInternalServerError(request_params);
            status = VWSS_API_STATUS_OK;
        }
    }

    return status;
}

void SP_JSPA_PostInternalServerError(VWSS_SP_REQUEST_PARAMS *request_params)
{
    uint8_t* resp_buffer = VWSS_SP_HTTP_CODE_500_STRING;
    uint16_t resp_buffer_len = strlen(VWSS_SP_HTTP_CODE_500_STRING);

    request_params->response_callback(request_params->user_data, VWSS_SP_HTTP_CODE_500,
        resp_buffer_len, VWSS_SP_CONTENT_TYPE_TEXT_PLAIN, true, NULL, resp_buffer,
        resp_buffer_len, false);
}

void SP_JSPA_PostNotFoundError(VWSS_SP_REQUEST_PARAMS *request_params)
{
    uint8_t* resp_buffer = VWSS_SP_HTTP_CODE_404_STRING;
    uint16_t resp_buffer_len = strlen(VWSS_SP_HTTP_CODE_404_STRING);

    request_params->response_callback(request_params->user_data, VWSS_SP_HTTP_CODE_404,
        resp_buffer_len, VWSS_SP_CONTENT_TYPE_TEXT_PLAIN, true, NULL, resp_buffer,
        resp_buffer_len, false);
}



static SYSTEM_STATUS DispatchEventHandler(const JSPA_COMMAND* jspa_handler_list, uint16_t handler_len,
    VWSS_SP_REQUEST_PARAMS *request_params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    uint16_t idx = 0;

    VWSS_DECLARE_FN();

    for (idx = 0; idx < handler_len; idx++)
    {
        if (IS_STARTS_WITH(request_params->path, jspa_handler_list[idx].path))
        {
            status = jspa_handler_list[idx].handler(request_params);
            break;
        }
    }

    if (idx >= handler_len)
    {
        VWSS_LOG_ERROR(("Path[%s] not found in the JSPA List !", request_params->path));
        status = VWSS_API_STATUS_INVALID_PARAMETER;
    }

    return status;
}

static SYSTEM_STATUS HandleJSPAQuery(VWSS_SP_REQUEST_PARAMS *request_params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    VWSS_SP_REQUEST_PARAMS *params = NULL;
    JSPA_THREAD_PAYLOAD payload = {0};
    VWSS_DECLARE_FN();

    if (request_params != NULL)
    {
        if (!f_jspa_query_initialize)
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
            VWSS_LOG_INFO(("Posting Event[%d] to Query Thread", JSPA_QUERY_THREAD_EVENT));
            payload.params = params;
            status = SYSTEMITC_API_PostEvent(&f_jspa_query_event_queue,
                JSPA_QUERY_THREAD_EVENT, &payload, sizeof(payload));
        }

        if (!SYSTEM_STATUS_IS_OK(status))
        {
            SP_JSPA_PostInternalServerError(request_params);
            if (params != NULL)
            {
                /* Destroy only if created */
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

static SYSTEM_STATUS CreateJSPAQueryThread(void)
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
    else if (!SYSTEM_STATUS_IS_OK(status = SYSTEMITC_API_CreateEventQueue(&f_jspa_query_event_queue)))
    {
        VWSS_LOG_ERROR(("SYSTEMITC_API_CreateEventQueue: Failed - status=%u", status));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = SYSTEMUTIL_THR_SetPriority(&f_jspa_query_task_handle,
            JSPA_QUERY_THREAD_PRIORITY)))
    {
        VWSS_LOG_ERROR(("SYSTEMUTIL_THR_SetPriority: Failed - status=%u", status));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = SYSTEMUTIL_THR_SetStack(&f_jspa_query_task_handle,
            JSPA_QUERY_THREAD_STACK_SIZE, &f_jspa_query_stack_array)))
    {
        VWSS_LOG_ERROR(("SYSTEMUTIL_THR_SetStack: Failed - status=%u", status));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = SYSTEMUTIL_THR_SetDetachState(&f_jspa_query_task_handle,
            SYSTEMUTIL_THR_STATE_JOINABLE)))
    {
        VWSS_LOG_ERROR(("SYSTEMUTIL_THR_SetDetachState: Failed - status=%u", status));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = SYSTEMUTIL_THR_Create(&f_jspa_query_task_handle,
                JSPA_QUERY_THREAD_NAME, JSPAQueryThread, NULL, sysutil_ctx)))
    {
        VWSS_LOG_ERROR(("CreateJSPAQueryThread: SYSTEMUTIL_THR_Create: Failed - status=%u", status));
    }
    else
    {
        api_status = VWSS_API_STATUS_OK;
        VWSS_LOG_INFO(("Task:%s Created", JSPA_QUERY_THREAD_NAME));
    }

    return api_status;
}

static void* JSPAQueryThread(void *arg)
{
    SYSTEM_STATUS status = SYSTEMITC_OK;
    uint8_t pl[SYSTEMITC_API_MAX_PAYLOAD_SIZE] = {0};
    uint32_t event;
    uint32_t pl_sz;
    uint32_t ret_val = 0;
    JSPA_THREAD_PAYLOAD* payload = NULL;

    VWSS_DECLARE_FN();

    while (status == SYSTEMITC_OK)
    {
        /* wait for event */
        VWSS_LOG_INFO(("Pending on ITC Queue"));
        status = SYSTEMITC_API_PendEvent(&f_jspa_query_event_queue, SYSTEMITC_API_PEND_FOREVER);

        if (status == SYSTEMITC_OK)
        {
            /* Read event*/
            pl_sz = (uint32_t)SYSTEMITC_API_MAX_PAYLOAD_SIZE;
            status = SYSTEMITC_API_ReadEvent(&f_jspa_query_event_queue, &event, &pl[0], &pl_sz);
            VWSS_LOG_INFO(("Recevied Event[%d]", event));

            if (status == SYSTEMITC_OK)
            {
                payload = (JSPA_THREAD_PAYLOAD*)pl;
                switch (event)
                {
                    case JSPA_QUERY_THREAD_EVENT:
                        AsyncHandleJSPAQuery(payload->params);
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

static void AsyncHandleJSPAQuery(VWSS_SP_REQUEST_PARAMS *request_params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    uint16_t array_len = sizeof(f_jspa_query_cmd_list)/sizeof(JSPA_COMMAND);

    VWSS_DECLARE_FN();

    VWSS_LOG_INFO(("Handling transferred to JSPA Query Thread"));
    status = DispatchEventHandler(f_jspa_query_cmd_list, array_len, request_params);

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

#if defined(ENABLE_IEX_DEBUG) && defined (ENABLE_NOTIFICATION_SERVICES_SUUPORT)
static SYSTEM_STATUS AsyncHandleJSPAUnitTest(VWSS_SP_REQUEST_PARAMS *request_params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    char* msg = "Done";
    uint16_t http_status_code = VWSS_SP_HTTP_CODE_500;
    VWSS_DECLARE_FN();

    /*  Sample Unit Test
        Notification Event - http://localhost:8081/jspa/query/unittest/postevent?type=PRESENTATION_STATUS.SIGNAL_LOST
        Notification Event - http://localhost:8081/jspa/query/unittest/postevent?type=PRESENTATION_STATUS.SIGNAL_LOCK
     */

    status = SP_JSPA_ROUTER_PostUnitTestEvent(request_params);
    if (status == VWSS_API_STATUS_OK)
    {
        http_status_code = VWSS_SP_HTTP_CODE_200;
    }

    /* Post Response to the JS */
    request_params->response_callback(request_params->user_data, http_status_code, strlen(msg),
        VWSS_SP_CONTENT_TYPE_TEXT_PLAIN, true, NULL, msg, strlen(msg)+1, false);

    return status;
}
#endif /* ENABLE_IEX_DEBUG && ENABLE_NOTIFICATION_SERVICES_SUUPORT */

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

static SYSTEM_STATUS ErrorMessage(VWS_JSON_Context_t *json,
    JSPA_ERROR_CODES error_code)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;

    VWSS_LOG_FN_ENTRY();

    if (!json)
    {
        VWSS_LOG_ERROR(("Invalid json context..... !!"));
        return status;
    }

    if (error_code == JSPA_ERROR_UNDEFINED)
    {
        error_code = JSPA_ERROR_INVALID_VALUE;
    }

    if(VWS_STATUS_OK != VWS_JSON_Clear_Buffer(json))
    {
        VWSS_LOG_ERROR(("VWS_JSON_Clear_Buffer failed !!"));
    }
    else if(VWS_STATUS_OK != VWS_JSON_StartObject(json))
    {
        VWSS_LOG_ERROR(("VWS_JSON_StartObject failed !!"));
    }
    else if(VWS_STATUS_OK != VWS_JSON_AddItem(json, "Error"))
    {
        VWSS_LOG_ERROR(("VWS_JSON_AddItem failed !!"));
    }
    else if(VWS_STATUS_OK != VWS_JSON_StartObject(json))
    {
        VWSS_LOG_ERROR(("VWS_JSON_StartObject failed !!"));
    }
    else if(VWS_STATUS_OK !=
        VWS_Format_Uint32_Property_To_JSON
        (json,JSON_ERROR_FIELD_CODE, error_code))
    {
        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON failed !!"));
    }
    else if(VWS_STATUS_OK != VWS_JSON_EndObject(json))
    {
        VWSS_LOG_ERROR(("VWS_JSON_EndObject failed !!"));
    }
    else if(VWS_STATUS_OK != VWS_JSON_EndObject(json))
    {
        VWSS_LOG_ERROR(("VWS_JSON_EndObject failed !!"));
    }
    else
    {
        json->http_status = VWSS_SP_HTTP_CODE_500 ;
        status = VWSS_API_STATUS_OK;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS AsyncHandleJSPADeviceStbinfo(VWSS_SP_REQUEST_PARAMS *request_params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    VWS_JSON_Context_t json_resp = {0};
    JSPA_ERROR_CODES error_code = JSPA_ERROR_UNDEFINED;

    VWSS_LOG_FN_ENTRY();

    if(!VWS_UTIL_IsValidRequest(request_params))
    {
        VWSS_LOG_ERROR(("Invalid Params !!"));
        return status;
    }

    if(VWSS_API_STATUS_OK != (InitJson(&json_resp, request_params)))
    {
        VWSS_LOG_ERROR(("InitJson failed !!"));
    }
    else if (!STRCMP(request_params->method, HTTP_REQ_GET))
    {
        error_code = JSPA_ERROR_READ_ONLY;
    }
    else if(VWSS_API_STATUS_OK != (status  = VWSS_JSPA_GetSTBInfo(request_params,&json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSPA_GetSTBInfo failed !!"));
    }
    else
    {
        status = VWSS_API_STATUS_OK;
    }

    if (VWSS_API_STATUS_OK != status)
    {
        if(VWSS_API_STATUS_OK != ErrorMessage(&json_resp, error_code))
        {
            SP_JSPA_PostInternalServerError(request_params);
            VWSS_LOG_ERROR(("response_callback 500 Internal Server Error !!"));
        }
    }

    TermJson(&json_resp);

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS AsyncHandleJSPADeviceNetworkinfo(VWSS_SP_REQUEST_PARAMS *request_params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    VWS_JSON_Context_t json_resp = {0};
    JSPA_ERROR_CODES error_code = JSPA_ERROR_UNDEFINED;

    VWSS_LOG_FN_ENTRY();

    if(!VWS_UTIL_IsValidRequest(request_params))
    {
        VWSS_LOG_ERROR(("Invalid Params !!"));
        return status;
    }

    if(VWSS_API_STATUS_OK != (InitJson(&json_resp, request_params)))
    {
        VWSS_LOG_ERROR(("InitJson failed !!"));
    }
    else if (!STRCMP(request_params->method, HTTP_REQ_GET))
    {
        error_code = JSPA_ERROR_READ_ONLY;
    }
    else if(VWSS_API_STATUS_OK != (status  = VWSS_JSPA_GetNetworkInfo(request_params,&json_resp)))
    {
        VWSS_LOG_ERROR(("VWSS_JSPA_GetNetworkInfo failed !!"));
    }
    else
    {
        status = VWSS_API_STATUS_OK;
    }

    if (VWSS_API_STATUS_OK != status)
    {
        if(VWSS_API_STATUS_OK != ErrorMessage(&json_resp, error_code))
        {
            SP_JSPA_PostInternalServerError(request_params);
            VWSS_LOG_ERROR(("response_callback 500 Internal Server Error !!"));
        }
    }

    TermJson(&json_resp);

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS AsyncHandleJSPADeviceActiveContextInfo(VWSS_SP_REQUEST_PARAMS *request_params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    VWS_JSON_Context_t json_resp = {0};
    JSPA_ERROR_CODES error_code = JSPA_ERROR_UNDEFINED;

    VWSS_LOG_FN_ENTRY();
    VWSS_LOG_INFO(("Start!!"));

    if(!VWS_UTIL_IsValidRequest(request_params))
    {
        VWSS_LOG_ERROR(("Invalid Params !!"));
        return status;
    }

    if(VWSS_API_STATUS_OK != (InitJson(&json_resp, request_params)))
    {
        VWSS_LOG_ERROR(("InitJson failed !!"));
    }
    else if (!STRCMP(request_params->method, HTTP_REQ_GET))
    {
        error_code = JSPA_ERROR_READ_ONLY;
    }
    else if(VWSS_API_STATUS_OK != (status  = VWSS_JSPA_GetActiveContextInfo(request_params,&json_resp)))
    {
        VWSS_LOG_ERROR(("VWSS_JSPA_GetActiveContextInfo failed !!"));
    }
    else
    {
        status = VWSS_API_STATUS_OK;
    }

    if (VWSS_API_STATUS_OK != status)
    {
        if(VWSS_API_STATUS_OK != ErrorMessage(&json_resp, error_code))
        {
            SP_JSPA_PostInternalServerError(request_params);
            VWSS_LOG_ERROR(("response_callback 500 Internal Server Error !!"));
        }
    }

    TermJson(&json_resp);

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS AsyncHandleJSPADeviceCardinfo(VWSS_SP_REQUEST_PARAMS *request_params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    VWS_JSON_Context_t json_resp = {0};
    JSPA_ERROR_CODES error_code = JSPA_ERROR_UNDEFINED;

    VWSS_LOG_FN_ENTRY();
    VWSS_LOG_INFO(("Start!!"));

    if(!VWS_UTIL_IsValidRequest(request_params))
    {
        VWSS_LOG_ERROR(("Invalid Params !!"));
        return status;
    }

    if(VWSS_API_STATUS_OK != (InitJson(&json_resp, request_params)))
    {
        VWSS_LOG_ERROR(("InitJson failed !!"));
    }
    else if (!STRCMP(request_params->method, HTTP_REQ_GET))
    {
        error_code = JSPA_ERROR_READ_ONLY;
    }
    else if(VWSS_API_STATUS_OK != (status  = VWSS_JSPA_GetCardInfo(request_params,&json_resp)))
    {
        VWSS_LOG_ERROR(("VWSS_JSPA_GetCardInfo failed !!"));
    }
    else
    {
        status = VWSS_API_STATUS_OK;
    }

    if (VWSS_API_STATUS_OK != status)
    {
        if(VWSS_API_STATUS_OK != ErrorMessage(&json_resp, error_code))
        {
            SP_JSPA_PostInternalServerError(request_params);
            VWSS_LOG_ERROR(("response_callback 500 Internal Server Error !!"));
        }
    }

    TermJson(&json_resp);

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS AsyncHandleJSPAVGCVerifyPin(VWSS_SP_REQUEST_PARAMS *request_params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    uint8_t resp_buffer[MAX_RESP_BUFFER_SIZE] = {""};
    uint16_t http_code = VWSS_SP_HTTP_CODE_400;
    char pin[16] = {0};
    uint8_t ret = 0;

    VWSS_DECLARE_FN();
    VWSS_LOG_INFO(("Path[%d]:%s, Query[%d]:%s", request_params->path_length, request_params->path,
        request_params->query_length, request_params->query));

    /*%15s added in sscanf format specifier to solve klockworks error.
    this value is taken from pin array size*/
    ret = sscanf(request_params->query, "pinvalue=%15s", pin);
    /* If sscanf succeds */
    if ((ret == 1) && STRCMP(request_params->method, HTTP_REQ_POST))
    {
        status = ENGAPIVideoguardVerifyPassword(CA_SUPER_USER_ID, pin, strlen(pin));
        VWSS_LOG_INFO((" ENGAPIVideoguardVerifyPassword(%s, %d) returns: status:%d",
            pin, strlen(pin), status));

        switch (status)
        {
            case OK:
                    http_code = VWSS_SP_HTTP_CODE_200;
                break;

            case ILLEGAL_PARAMETER:
            default:
                strcpy(resp_buffer, VWSS_SP_INVALID_PARAM_RESP);
                break;
        }
    }
    else
    {
        VWSS_LOG_ERROR(("Invalid Parameter"));
        strcpy(resp_buffer, VWSS_SP_INVALID_PARAM_RESP);
    }

    request_params->response_callback(request_params->user_data, http_code,
            strlen(resp_buffer), VWSS_SP_CONTENT_TYPE_APPLICATION_JSON, true, NULL, resp_buffer,
            strlen(resp_buffer) + 1, false);

    /* We have already sent success/Error response to client so assigning ok to status */
        status = VWSS_API_STATUS_OK;

    return status;
}

static SYSTEM_STATUS AsyncHandleJSPAVGCChangePin(VWSS_SP_REQUEST_PARAMS *request_params)
{

    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    uint8_t resp_buffer[MAX_RESP_BUFFER_SIZE] = {""};
    uint16_t http_code = VWSS_SP_HTTP_CODE_400;
    char pin[16] = {0};
    uint8_t ret = 0;

    VWSS_DECLARE_FN();
    VWSS_LOG_INFO(("Path[%d]:%s, Query[%d]:%s", request_params->path_length, request_params->path,
        request_params->query_length, request_params->query));

    /*%15s added in sscanf format specifier to solve klockworks error.
    this value is taken from pin array size*/
    ret = sscanf(request_params->query, "pinvalue=%15s", pin);
    /* If sscanf succeds */
    if ((ret == 1) && STRCMP(request_params->method, HTTP_REQ_POST))
    {
        /*Please make sure this function should be called after verifypassword
        (ENGAPIVideoguardVerifyPassword()/APICaUserVerifyPassword)for
        successsful updation otherwise this function will not work*/

        status = ENGAPIStorageSetPassword(CA_SUPER_USER_ID, pin, strlen(pin));
        VWSS_LOG_INFO((" AsyncHandleJSPAVGCChangePin(%s, %d) returns: status:%",
            pin, strlen(pin), status));

        switch (status)
        {
            case OK:
                    http_code = VWSS_SP_HTTP_CODE_200;
                break;

            case ILLEGAL_PARAMETER:
            default:
                strcpy(resp_buffer, VWSS_SP_INVALID_PARAM_RESP);
                break;
        }
    }
    else
    {
        VWSS_LOG_ERROR(("Invalid Parameter"));
        strcpy(resp_buffer, VWSS_SP_INVALID_PARAM_RESP);
    }

    request_params->response_callback(request_params->user_data, http_code,
            strlen(resp_buffer), VWSS_SP_CONTENT_TYPE_APPLICATION_JSON, true, NULL, resp_buffer,
            strlen(resp_buffer) + 1, false);

    /* We have already sent success/Error response to client so assigning ok to status */
    status = VWSS_API_STATUS_OK;

    return status;
}

static SYSTEM_STATUS AsyncHandleJSPADeviceHdmiinfo(VWSS_SP_REQUEST_PARAMS *request_params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    VWS_JSON_Context_t json_resp = {0};
    JSPA_ERROR_CODES error_code = JSPA_ERROR_UNDEFINED;

    VWSS_LOG_FN_ENTRY();

    if(!VWS_UTIL_IsValidRequest(request_params))
    {
        VWSS_LOG_ERROR(("Invalid Params !!"));
        return status;
    }

    if(VWSS_API_STATUS_OK != (InitJson(&json_resp, request_params)))
    {
        VWSS_LOG_ERROR(("InitJson failed !!"));
    }
    else if (!STRCMP(request_params->method, HTTP_REQ_GET))
    {
        error_code = JSPA_ERROR_READ_ONLY;
    }
    else if(VWSS_API_STATUS_OK != (status  = VWSS_JSPA_GetHDMIInfo(request_params,&json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSPA_GetHDMIInfo failed !!"));
    }
    else
    {
        status = VWSS_API_STATUS_OK;
    }

    if (VWSS_API_STATUS_OK != status)
    {
        if(VWSS_API_STATUS_OK != ErrorMessage(&json_resp, error_code))
        {
            SP_JSPA_PostInternalServerError(request_params);
            VWSS_LOG_ERROR(("response_callback 500 Internal Server Error !!"));
        }
    }

    TermJson(&json_resp);

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS AsyncHandleJSPADeviceAudioControl(VWSS_SP_REQUEST_PARAMS *request_params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    VWS_JSON_Context_t json_resp = {0};
    uint8_t resp_buffer[MAX_RESP_BUFFER_SIZE] = {"SUCCESS"};

    VWSS_LOG_FN_ENTRY();

    if(!VWS_UTIL_IsValidRequest(request_params))
    {
        VWSS_LOG_ERROR(("Invalid Params !!"));
        return status;
    }

    if(VWSS_API_STATUS_OK != (InitJson(&json_resp, request_params)))
    {
        VWSS_LOG_ERROR(("InitJson failed !!"));
    }
    else if(STRCMP(request_params->method, HTTP_REQ_GET))
    {
        if(VWSS_API_STATUS_OK != (status  = VWSS_JSPA_GetAudioControl(request_params,&json_resp)))
        {
            VWSS_LOG_ERROR(("VWSS_JSPA_GetAudioControl failed !!"));
        }
    }
    else if(STRCMP(request_params->method, HTTP_REQ_PUT))
    {
        if(VWSS_API_STATUS_OK != (status  = VWSS_JSPA_SetAudioControl(request_params,&json_resp)))
        {
            VWSS_LOG_ERROR(("VWSS_JSPA_GetAudioControl failed !!"));
        }
    }
    else
    {
        VWSS_LOG_ERROR(("VWS_JSPA_Get/Set_AudioControl failed !!"));
        status = VWSS_API_STATUS_ERROR;
    }

    if (VWSS_API_STATUS_OK != status)
    {
        if(VWSS_API_STATUS_OK != ErrorMessage(&json_resp, JSPA_ERROR_UNDEFINED))
        {
            SP_JSPA_PostInternalServerError(request_params);
            VWSS_LOG_ERROR(("response_callback 500 Internal Server Error !!"));
        }
    }
    else
    {
        if(STRCMP(request_params->method, HTTP_REQ_PUT))
        {
            request_params->response_callback(request_params->user_data, VWSS_SP_HTTP_CODE_200,
                    strlen(resp_buffer), VWSS_SP_CONTENT_TYPE_APPLICATION_JSON, true, NULL, resp_buffer,
                    strlen(resp_buffer) + 1, false);
        }
    }
    TermJson(&json_resp);

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS AsyncHandleJSPAPowerMananger(VWSS_SP_REQUEST_PARAMS *request_params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    VWS_JSON_Context_t json_resp = {0};
    JSPA_ERROR_CODES error_code = JSPA_ERROR_UNDEFINED;

    VWSS_LOG_FN_ENTRY();

    if(!VWS_UTIL_IsValidRequest(request_params))
    {
        VWSS_LOG_ERROR(("Invalid Params !!"));
        return status;
    }

    if(VWSS_API_STATUS_OK != (InitJson(&json_resp, request_params)))
    {
        VWSS_LOG_ERROR(("InitJson failed !!"));
    }
    else if(VWSS_API_STATUS_OK != (VWSS_JSPA_ProcessPowerMngrRequest(request_params,&json_resp)))
    {
        VWSS_LOG_ERROR(("VWSS_JSPA_ProcessPowerMngrRequest failed !!"));
    }
    else
    {
        VWSS_LOG_ERROR(("AsyncHandleJSPAPowerMananger Success !!"));
        status = VWSS_API_STATUS_OK;
    }

    if (VWSS_API_STATUS_OK != status)
    {
        if(VWSS_API_STATUS_OK != ErrorMessage(&json_resp, error_code ))
        {
            SP_JSPA_PostInternalServerError(request_params);
            VWSS_LOG_ERROR(("response_callback 500 Internal Server Error !!"));
        }
    }

    TermJson(&json_resp);

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS AsyncHandleJSPADeviceVideoControl(VWSS_SP_REQUEST_PARAMS *request_params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    VWS_JSON_Context_t json_resp = {0};
    uint8_t resp_buffer[MAX_RESP_BUFFER_SIZE] = "SUCCESS";

    VWSS_LOG_FN_ENTRY();

    if(VWSS_API_STATUS_OK != (InitJson(&json_resp, request_params)))
    {
        VWSS_LOG_ERROR(("InitJson failed !!"));
    }
    else if(STRCMP(request_params->method, HTTP_REQ_GET))
    {
        if(VWSS_API_STATUS_OK != (status  = VWSS_JSPA_GetVideoControl(request_params,&json_resp)))
        {
            VWSS_LOG_ERROR(("VWSS_JSPA_GetVideoControl failed !!"));
        }
    }
    else if(STRCMP(request_params->method, HTTP_REQ_PUT))
    {
        if(VWSS_API_STATUS_OK != (status  = VWSS_JSPA_SetVideoControl(request_params,&json_resp)))
        {
            VWSS_LOG_ERROR(("VWSS_JSPA_SetVideoControl failed !!"));
        }
    }
    else
    {
        VWSS_LOG_ERROR(("Given method is not supported !!"));
        status = VWSS_API_STATUS_ERROR;
    }

    if (VWSS_API_STATUS_OK != status)
    {
        if(VWSS_API_STATUS_OK != ErrorMessage(&json_resp, JSPA_ERROR_UNDEFINED))
        {
            SP_JSPA_PostInternalServerError(request_params);
            VWSS_LOG_ERROR(("response_callback 500 Internal Server Error !!"));
        }
    }
    else
    {
        if(STRCMP(request_params->method, HTTP_REQ_PUT))
        {
            request_params->response_callback(request_params->user_data, VWSS_SP_HTTP_CODE_200,
                    strlen(resp_buffer), VWSS_SP_CONTENT_TYPE_APPLICATION_JSON, true, NULL, resp_buffer,
                    strlen(resp_buffer) + 1, false);
        }
    }
    TermJson(&json_resp);

    VWSS_LOG_FN_EXIT(status);
    return status;
}

