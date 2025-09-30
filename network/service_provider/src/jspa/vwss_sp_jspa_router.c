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
* File Name        : vwss_sp_jspa_router.c
* Author           : Maheshwari D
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

/* MW Includes */
#include "appmgrintent.h"

/* Notification Service */
#include "tms_msg_target_ids.h"
#include "ns.h"

/* VWS includes */
#include "vws_json.h"

/* Inter module includes */
#include "content_util.h"

/* VWSS includes */
#include "vws_mem.h"
#include "vwss_api.h"
#include "vwss_diag.h"
#include "vwss_sp.h"
#include "vws_common.h"
#include "vws_context.h"
#include "vwss_common.h"
#include "vwss_sp_util.h"
#include "vwss_api_types.h"
#include "vwss_sp_jspa.h"
#include "vwss_sp_jspa_router.h"


typedef enum _JSPA_NOTIFY
{
    /* MW Notify Events */
    JSPA_NOTIFY_APP_EVENT_NOTIFY,

    /* Application Notify Events */
    JSPA_NOTIFY_APP_REGISTER,
    JSPA_NOTIFY_APP_UNREGISTER,
    JSPA_NOTIFY_APP_CREATE_EVENT_SOURCE,
    JSPA_NOTIFY_APP_DELETE_EVENT_SOURCE,
    JSPA_NOTIFY_MAX
} JSPA_NOTIFY;

/* CAUTION: JSPA_NOTIFICATION_EVENTSOURCE_MAX value cannot be increated until
    destroy event source support from http server, refer AsynDeleteEventSource
    function for more details */
#define JSPA_NOTIFICATION_EVENTSOURCE_MAX           (1)
#define JSPA_NOTIFICATION_EVENT_NAME_BUFFER_SIZE    (NS_MAX_PAYLOAD_SIZE+64)
#define JSPA_NOTIFICATION_THREAD_PRIORITY           (226)
#define JSPA_NOTIFICATION_THREAD_STACK_SIZE         (4096)
#define JSPA_NOTIFICATION_THREAD_NAME               ("JspaNotificationThread")

#define JSPA_DUMMY_RESPONSE_TEXT                    ("Done\n\n")
#define JSPA_DUMMY_RESPONSE_SIZE                    (8)

#ifdef FEATURE_CMAF
#define JSPA_CMAF_WI_REQ_MIME_TYPE_STR     "application/json"
#define JSPA_CMAF_WI_PAYLOAD_FORMAT_STR    "{\"handle\":%u,\"intent\":{\"action\":\"%s\"," \
                                               "\"type\":\"%s\",\"data\":\"%s\"}}"
#define JSPA_CMAF_WI_PAYLOAD_ERR_DOM_STR   "{\\\"message\\\":\\\"Internal server error\\\"," \
                                               "\\\"statusCode\\\":\\\"500\\\"}"
#ifdef ENABLE_IEX_DEBUG
#define IEX_TEST_WI_REQ_NOTIFY_STR         "{\"handle\":1,\"size\":173}"
#define IEX_TEST_WI_REQ_HNDL_NUM           (0)
#define IEX_TEST_WI_REQ_ACTN_STR           "http://webintents.org/playbackstatus"
#define IEX_TEST_WI_REQ_DATA_DOM_STR       "{\\\"playerState\\\":\\\"PLAY\",\\\"message\\\":" \
                                               "\\\"\\\",\\\"statusCode\\\":\\\"200\\\"}"
#endif /* ENABLE_IEX_DEBUG */
#endif /* FEATURE_CMAF */


typedef enum _JSPA_EVENT_TYPE
{
    JSPA_EVENT_TYPE_SIGNAL_LOST = 0,
    JSPA_EVENT_TYPE_SIGNAL_LOCK,
    JSPA_EVENT_TYPE_SERVICE_LIST_UPDATE,
    JSPA_EVENT_TYPE_LTV_PROGRAMS,
    JSPA_EVENT_TYPE_NEW_PROGRAM,
    JSPA_EVENT_TYPE_NETWORK_STATUS,
    JSPA_EVENT_TYPE_REMINDER,
#ifdef FEATURE_CMAF
    JSPA_EVENT_TYPE_CMAF_WEBINTENT,  /* Cisco Internal use  */
#endif /* FEATURE_CMAF */
    JSPA_EVENT_TYPE_MAX
} JSPA_EVENT_TYPE;

typedef uint8_t* JSPA_EVENT_MAP;

typedef struct _JSPA_NOTIFICATION_THREAD_PAYLOAD
{
    VWSS_SP_REQUEST_PARAMS* params;
} JSPA_NOTIFICATION_THREAD_PAYLOAD;

typedef struct _JSPA_NOTIFICATION_EVENT
{
    NS_MSG_EVENT_LISTENER_H handle_list[JSPA_EVENT_TYPE_MAX];
    VWSS_SP_REQUEST_PARAMS* params;
    /* Unique ID which used to identify the EventSource - event JS addlistner call
       should caryy this parameter. This id is current hard-coded , this need to
       be passsed from the JS file. Based on which eventtype will be populated. */
    uint32_t event_source_id;
}JSPA_NOTIFICATION_EVENT;


static JSPA_NOTIFICATION_EVENT f_jspa_reg_evt_list[JSPA_NOTIFICATION_EVENTSOURCE_MAX];

static const JSPA_EVENT_MAP f_jspa_event_map[JSPA_EVENT_TYPE_MAX] = {
    "PRESENTATION_STATUS.SIGNAL_LOST"
    ,"PRESENTATION_STATUS.SIGNAL_LOCK"
    ,"SCHEDULE_UPDATE.SERVICE_LIST"
    ,"SCHEDULE_UPDATE.LTV_PROGRAMS"
    ,"PRESENTATION_STATUS.NEW_PROGRAM"
    ,"NETWORK_STATUS"
    ,"BOOKING_REMINDER"
#ifdef FEATURE_CMAF
    ,"WEBINTENT_SERVICES" /* For internal use, not exposable to HTML application */
#endif /* FEATURE_CMAF */
};

/* Globals */
static bool f_jspa_router_initialize = false;

static SYSTEMUTIL_THR_Thread_t  f_jspa_notification_task_handle = SYSTEMUTIL_THR_INITIALIZER;
static SYSTEMITC_API_QUEUE f_jspa_notification_event_queue; /* TODO: Check if it is really needed, can we pass null */
static uint32_t f_jspa_notification_stack_array[1];


/* Private Prototypes */
static SYSTEM_STATUS CreateJSPANotificationThread(void);
static void* JSPANotificationThread(void *arg);
static void JSPANotificationHttpResponse(VWSS_SP_REQUEST_PARAMS *params,
    uint16_t http_status_code, uint16_t resp_size, bool completed,
    char *respBuffer, const char *contentType, char *additionalHeader);
static SYSTEM_STATUS ParseEventType(char *query_str, JSPA_EVENT_TYPE *event_type);
static SYSTEM_STATUS AsyncCreateEventSource(VWSS_SP_REQUEST_PARAMS *request_params);
static SYSTEM_STATUS AsyncDeleteEventSource(VWSS_SP_REQUEST_PARAMS *request_params);
static void UnregisterAllEventsNSCallbacks(void);
static SYSTEM_STATUS RegisterUnRegisterEventType(VWSS_SP_REQUEST_PARAMS *request_params,
                                    bool for_event_registration);
static SYSTEM_STATUS GetNotificationEventType(VWSS_SP_REQUEST_PARAMS *request_params,
                                    JSPA_EVENT_TYPE *event_type);
static SYSTEM_STATUS PostEventToNotificationThread(VWSS_SP_REQUEST_PARAMS *request_params, JSPA_NOTIFY notify_event_type);
static SYSTEM_STATUS HandleNotificationServiceEvent(NS_EVENT_NOTIFY_PAYLOAD *event_msg );
static void JSPANotificationServiceHandler( void *event_msg, uint32_t  msg_size,
                                                    uint32_t  prv_data );
#ifdef FEATURE_CMAF
static SYSTEM_STATUS GetWebintentRequestData(UBYTE *json_msg, UBYTE **buffer, USHORT *buffer_size);
#endif /* FEATURE_CMAF */

SYSTEM_STATUS SP_JSPA_Router_Init(void)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;

    VWSS_DECLARE_FN();

    /* Create the notification handler thread and message queue for MW to post the notification */
    if (!f_jspa_router_initialize)
    {
        if (!SYSTEM_STATUS_IS_OK(status = CreateJSPANotificationThread()))
        {
            VWSS_LOG_ERROR(("VWSS_SP_JSPA_Router_Init failed!.."));
            status = VWSS_API_STATUS_ERROR;
        }
        else
        {
            f_jspa_router_initialize = true;
        }
    }

    return status;
}

SYSTEM_STATUS SP_JSPA_RegisterEventNotification(VWSS_SP_REQUEST_PARAMS *request_params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;

    VWSS_DECLARE_FN();

    if (request_params != NULL)
    {
        status = PostEventToNotificationThread(request_params, JSPA_NOTIFY_APP_REGISTER);
    }
    else
    {
        VWSS_LOG_ERROR(("Request Params NULL !"));
        status = VWSS_API_STATUS_UNKNOWN_ERROR;
    }

    return status;
}

SYSTEM_STATUS SP_JSPA_UnRegisterEventNotification(VWSS_SP_REQUEST_PARAMS *request_params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    VWSS_DECLARE_FN();

    if (request_params != NULL)
    {
        status = PostEventToNotificationThread(request_params, JSPA_NOTIFY_APP_UNREGISTER);
    }
    else
    {
        VWSS_LOG_ERROR(("Request Params NULL !"));
        status = VWSS_API_STATUS_UNKNOWN_ERROR;
    }

    return status;
}


SYSTEM_STATUS SP_JSPA_CreateEventSource(VWSS_SP_REQUEST_PARAMS *request_params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;

    VWSS_DECLARE_FN();

    if (request_params != NULL)
    {
        status = PostEventToNotificationThread(request_params, JSPA_NOTIFY_APP_CREATE_EVENT_SOURCE);
    }
    else
    {
        VWSS_LOG_ERROR(("Request Params NULL !"));
        status = VWSS_API_STATUS_UNKNOWN_ERROR;
    }

    return status;
}

SYSTEM_STATUS SP_JSPA_DeleteEventSource(VWSS_SP_REQUEST_PARAMS *request_params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;

    VWSS_DECLARE_FN();

    if (request_params != NULL)
    {
        status = PostEventToNotificationThread(request_params, JSPA_NOTIFY_APP_DELETE_EVENT_SOURCE);
    }
    else
    {
        VWSS_LOG_ERROR(("Request Params NULL !"));
        status = VWSS_API_STATUS_UNKNOWN_ERROR;
    }

    return status;
}

#ifdef ENABLE_IEX_DEBUG
SYSTEM_STATUS SP_JSPA_ROUTER_PostUnitTestEvent(VWSS_SP_REQUEST_PARAMS * request_params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;

    JSPA_EVENT_TYPE event_type = JSPA_EVENT_TYPE_MAX;
    NS_EVENT_NOTIFY_PAYLOAD payload = {0};

    VWSS_DECLARE_FN();

    if (request_params != NULL)
    {
        status = GetNotificationEventType(request_params, &event_type);
        if (event_type == JSPA_EVENT_TYPE_SIGNAL_LOCK)
        {
            VWSS_LOG_INFO(("Fired JSPA_EVENT_TYPE_SIGNAL_LOCK"));
            payload.function_id = TMS_MSG_TARGET_ID_PRESENTATION_STATUS_SIGNAL_LOCK;
            memset(payload.buffer,0,sizeof(payload.buffer));
            payload.buffer_size = 0;
            SYSTEMITC_API_PostEvent(&f_jspa_notification_event_queue,
                JSPA_NOTIFY_APP_EVENT_NOTIFY, &payload, sizeof(payload));
            if ( status!= SYSTEM_STATUS_OK )
            {
                VWSS_LOG_ERROR(("SYSTEMITC_API_PostEvent --> Failed!"));
            }
        }
        else if (event_type == JSPA_EVENT_TYPE_SIGNAL_LOST)
        {
            VWSS_LOG_INFO(("Fired JSPA_EVENT_TYPE_SIGNAL_LOST"));
            payload.function_id = TMS_MSG_TARGET_ID_PRESENTATION_STATUS_SIGNAL_LOST;
            memset(payload.buffer,0,sizeof(payload.buffer));
            payload.buffer_size = 0;
            SYSTEMITC_API_PostEvent(&f_jspa_notification_event_queue,
                JSPA_NOTIFY_APP_EVENT_NOTIFY, &payload, sizeof(payload));
            if ( status!= SYSTEM_STATUS_OK )
            {
                VWSS_LOG_ERROR(("SYSTEMITC_API_PostEvent --> Failed!"));
            }
        }
        else if (event_type == JSPA_EVENT_TYPE_SERVICE_LIST_UPDATE)
        {
            VWSS_LOG_INFO(("Fired JSPA_EVENT_TYPE_SERVICE_LIST_UPDATE"));
            payload.function_id = TMS_MSG_TARGET_ID_SCHEDULE_UPDATE_SERVICE_LIST;
            memset(payload.buffer,0,sizeof(payload.buffer));
            payload.buffer_size = 0;
            SYSTEMITC_API_PostEvent(&f_jspa_notification_event_queue,
                JSPA_NOTIFY_APP_EVENT_NOTIFY, &payload, sizeof(payload));
            if ( status!= SYSTEM_STATUS_OK )
            {
                VWSS_LOG_ERROR(("SYSTEMITC_API_PostEvent --> Failed!"));
            }
        }
        else if (event_type == JSPA_EVENT_TYPE_LTV_PROGRAMS)
        {
            VWSS_LOG_INFO(("Fired JSPA_EVENT_TYPE_LTV_PROGRAMS"));
            payload.function_id = TMS_MSG_TARGET_ID_SCHEDULE_UPDATE_LTV_PROGRAMS;
            memset(payload.buffer,0,sizeof(payload.buffer));
            payload.buffer_size = 0;
            SYSTEMITC_API_PostEvent(&f_jspa_notification_event_queue,
                JSPA_NOTIFY_APP_EVENT_NOTIFY, &payload, sizeof(payload));
            if ( status!= SYSTEM_STATUS_OK )
            {
                VWSS_LOG_ERROR(("SYSTEMITC_API_PostEvent --> Failed!"));
            }
        }
        else if (event_type == JSPA_EVENT_TYPE_NEW_PROGRAM)
        {
            VWSS_LOG_INFO(("Fired JSPA_EVENT_TYPE_NEW_PROGRAM"));
            payload.function_id = TMS_MSG_TARGET_ID_PRESENTATION_STATUS_NEW_PROGRAM;
            memset(payload.buffer,0,sizeof(payload.buffer));
            payload.buffer_size = 0;
            SYSTEMITC_API_PostEvent(&f_jspa_notification_event_queue,
                JSPA_NOTIFY_APP_EVENT_NOTIFY, &payload, sizeof(payload));
            if ( status!= SYSTEM_STATUS_OK )
            {
                VWSS_LOG_ERROR(("SYSTEMITC_API_PostEvent --> Failed!"));
            }
        }
        else if (event_type == JSPA_EVENT_TYPE_NETWORK_STATUS)
        {
            VWSS_LOG_INFO(("Fired JSPA_EVENT_TYPE_NETWORK_STATUS"));
            payload.function_id = TMS_MSG_TARGET_ID_NETWORK_STATUS;
            memset(payload.buffer,0,sizeof(payload.buffer));
            payload.buffer_size = 0;
            status = SYSTEMITC_API_PostEvent(&f_jspa_notification_event_queue,
                JSPA_NOTIFY_APP_EVENT_NOTIFY, &payload, sizeof(payload));
            if ( status!= SYSTEM_STATUS_OK )
            {
                VWSS_LOG_ERROR(("SYSTEMITC_API_PostEvent --> Failed!"));
            }
        }
        else if (event_type == JSPA_EVENT_TYPE_REMINDER)
        {
            VWSS_LOG_INFO(("Fired JSPA_EVENT_TYPE_REMINDER"));
            payload.function_id = TMS_MSG_TARGET_ID_REMINDER;
            memset(payload.buffer,0,sizeof(payload.buffer));
            payload.buffer_size = 0;
            status = SYSTEMITC_API_PostEvent(&f_jspa_notification_event_queue,
                JSPA_NOTIFY_APP_EVENT_NOTIFY, &payload, sizeof(payload));
            if ( status!= SYSTEM_STATUS_OK )
            {
                VWSS_LOG_ERROR(("SYSTEMITC_API_PostEvent --> Failed!"));
            }
        }
#ifdef FEATURE_CMAF
        else if (event_type == JSPA_EVENT_TYPE_CMAF_WEBINTENT)
        {
            VWSS_LOG_INFO(("Fired JSPA_EVENT_TYPE_CMAF_WEBINTENT"));
            payload.function_id = TMS_MSG_TARGET_ID_CMAF_ONINTENT;
            memset(payload.buffer,0,sizeof(payload.buffer));
            payload.buffer_size = sprintf(payload.buffer,"%s",IEX_TEST_WI_REQ_NOTIFY_STR);
            status = SYSTEMITC_API_PostEvent(&f_jspa_notification_event_queue,
                JSPA_NOTIFY_APP_EVENT_NOTIFY, &payload, sizeof(payload));
            if ( status!= SYSTEM_STATUS_OK )
            {
                VWSS_LOG_ERROR(("SYSTEMITC_API_PostEvent --> Failed!"));
            }
        }
#endif /* FEATURE_CMAF */
        else
        {
            VWSS_LOG_ERROR(("Notification Not Found in unit test list"));
        }
    }
    return status;
}
#endif

static SYSTEM_STATUS PostEventToNotificationThread(VWSS_SP_REQUEST_PARAMS *request_params, JSPA_NOTIFY notify_event_type)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    JSPA_NOTIFICATION_THREAD_PAYLOAD payload = {0};
    VWSS_SP_REQUEST_PARAMS *params = NULL;

    VWSS_DECLARE_FN();

    if (!f_jspa_router_initialize)
    {
        VWSS_LOG_ERROR(("Module Not initialized"));
        status = VWSS_API_STATUS_UNKNOWN_ERROR;
    }
    else if (!SYSTEM_STATUS_IS_OK( status = VWSS_UTIL_CreateRequestParams(request_params, &params)))
    {
        VWSS_LOG_ERROR(("Create Request Params failed!.."));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    }
    else
    {
        /* Post a msg to Notification Thread to register for a specific event */
        payload.params = params;

        status = SYSTEMITC_API_PostEvent(&f_jspa_notification_event_queue,
            notify_event_type, &payload, sizeof(payload));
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

    return status;
}



static SYSTEM_STATUS GetNotificationEventType(VWSS_SP_REQUEST_PARAMS *request_params, JSPA_EVENT_TYPE *event_type)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    char* query_str = NULL;
    uint16_t query_str_len = 0;

    VWSS_DECLARE_FN();

    /* Not Expecting & in the query parameter */
    if ((request_params->query) && (request_params->query_length))
    {
        query_str_len = request_params->query_length + 1;
        query_str = (char*)VWS_alloc(query_str_len);
    }

    if (query_str != NULL)
    {
        memset(query_str, 0, query_str_len);
        strncpy(query_str,(const char*) request_params->query, request_params->query_length);
        query_str[request_params->query_length] = '\0';

        VWSS_LOG_INFO(("Event Type [%s]", query_str));
        if (strchr(query_str, '&') == NULL)
        {
            status = ParseEventType(query_str, event_type);
        }
        else
        {
            VWSS_LOG_ERROR(("Multiple Query String is not expected [%s]", query_str));
        }

        VWS_free(query_str);
        query_str = NULL;
    }
    else
    {
        VWSS_LOG_ERROR(("Memory Allocation failure - query_length[%d] query[%p]",
            request_params->query_length, request_params->query));
    }

    return status;
}

static SYSTEM_STATUS ParseEventType(char *query_str, JSPA_EVENT_TYPE *event_type)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    char* token = NULL;
    uint16_t event_list_len = sizeof(f_jspa_event_map)/sizeof(JSPA_EVENT_MAP);
    uint16_t event_list_idx = 0;

    VWSS_DECLARE_FN();

    token = strtok(query_str, "=");
    if ((token != NULL) && (strcmp(token, "type") == 0))
    {
        token = strtok(NULL, "=");
        if (token != NULL)
        {
            for (event_list_idx = 0; event_list_idx < event_list_len; event_list_idx++)
            {
                if (strcmp(token,(const char *)f_jspa_event_map[event_list_idx]) == 0)
                {
                    *event_type = event_list_idx;
                    status = VWSS_API_STATUS_OK;
                    break;
                }
            }

            if (event_list_idx >= event_list_len)
            {
                VWSS_LOG_ERROR(("Invalid Event Type in query string[%s]", query_str));
                status = VWSS_API_STATUS_ERROR;
            }
        }
        else
        {
            VWSS_LOG_ERROR(("Token is null"));
        }
    }
    else
    {
        VWSS_LOG_ERROR(("Invalid Token [%p] token string[%s] query_str[%s]",
            token, token?token:"null", query_str));
    }

    return status;
}

static SYSTEM_STATUS CreateJSPANotificationThread(void)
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
    else if (!SYSTEM_STATUS_IS_OK(status = SYSTEMITC_API_CreateEventQueue(&f_jspa_notification_event_queue)))
    {
        VWSS_LOG_ERROR(("SYSTEMITC_API_CreateEventQueue: Failed - status=%u", status));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = SYSTEMUTIL_THR_SetPriority(&f_jspa_notification_task_handle,
            JSPA_NOTIFICATION_THREAD_PRIORITY)))
    {
        VWSS_LOG_ERROR(("SYSTEMUTIL_THR_SetPriority: Failed - status=%u", status));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = SYSTEMUTIL_THR_SetStack(&f_jspa_notification_task_handle,
            JSPA_NOTIFICATION_THREAD_STACK_SIZE, &f_jspa_notification_stack_array)))
    {
        VWSS_LOG_ERROR(("SYSTEMUTIL_THR_SetStack: Failed - status=%u", status));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = SYSTEMUTIL_THR_SetDetachState(&f_jspa_notification_task_handle,
            SYSTEMUTIL_THR_STATE_JOINABLE)))
    {
        VWSS_LOG_ERROR(("SYSTEMUTIL_THR_SetDetachState: Failed - status=%u", status));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = SYSTEMUTIL_THR_Create(&f_jspa_notification_task_handle,
                JSPA_NOTIFICATION_THREAD_NAME, JSPANotificationThread, NULL, sysutil_ctx)))
    {
        VWSS_LOG_ERROR(("SYSTEMUTIL_THR_Create: Failed - status=%u", status));
    }
    else
    {
        api_status = VWSS_API_STATUS_OK;
        VWSS_LOG_INFO(("Task:%s Created", JSPA_NOTIFICATION_THREAD_NAME));
    }

    return api_status;
}

static void* JSPANotificationThread(void *arg)
{
    SYSTEM_STATUS status = SYSTEMITC_OK;
    uint8_t pl[SYSTEMITC_API_MAX_PAYLOAD_SIZE] = {0};
    uint32_t event;
    uint32_t pl_sz;
    uint32_t ret_val = 0;
    JSPA_NOTIFICATION_THREAD_PAYLOAD* payload = NULL;

    VWSS_DECLARE_FN();

    while (status == SYSTEMITC_OK)
    {
        /* wait for event */
        VWSS_LOG_INFO(("Pending on ITC Queue"));
        status = SYSTEMITC_API_PendEvent(&f_jspa_notification_event_queue, SYSTEMITC_API_PEND_FOREVER);

        if (status == SYSTEMITC_OK)
        {
            /* Read event*/
            pl_sz = (uint32_t)SYSTEMITC_API_MAX_PAYLOAD_SIZE;
            status = SYSTEMITC_API_ReadEvent(&f_jspa_notification_event_queue, &event, &pl[0], &pl_sz);

            if (status == SYSTEMITC_OK)
            {
                switch (event)
                {
                    case JSPA_NOTIFY_APP_CREATE_EVENT_SOURCE:
                        VWSS_LOG_INFO(("JSPA_NOTIFY_APP_CREATE_EVENT_SOURCE"));
                        payload = (JSPA_NOTIFICATION_THREAD_PAYLOAD*)pl;
                        AsyncCreateEventSource(payload->params);
                        break;
                    case JSPA_NOTIFY_APP_DELETE_EVENT_SOURCE:
                        VWSS_LOG_INFO(("JSPA_NOTIFY_APP_DELETE_EVENT_SOURCE"));
                        payload = (JSPA_NOTIFICATION_THREAD_PAYLOAD*)pl;
                        AsyncDeleteEventSource(payload->params);
                        break;
                    case JSPA_NOTIFY_APP_REGISTER:
                        VWSS_LOG_INFO(("JSPA_NOTIFY_APP_REGISTER"));
                        payload = (JSPA_NOTIFICATION_THREAD_PAYLOAD*)pl;
                        RegisterUnRegisterEventType(payload->params, true);
                        break;
                    case JSPA_NOTIFY_APP_UNREGISTER:
                        VWSS_LOG_INFO(("JSPA_NOTIFY_APP_UNREGISTER"));
                        payload = (JSPA_NOTIFICATION_THREAD_PAYLOAD*)pl;
                        RegisterUnRegisterEventType(payload->params, false);
                        break;
                    case JSPA_NOTIFY_APP_EVENT_NOTIFY:
                        HandleNotificationServiceEvent((NS_EVENT_NOTIFY_PAYLOAD*)pl);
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


static SYSTEM_STATUS AsyncCreateEventSource(VWSS_SP_REQUEST_PARAMS *request_params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    uint16_t idx = 0;
    uint16_t array_len = sizeof(f_jspa_reg_evt_list) / sizeof(JSPA_NOTIFICATION_EVENT);

    VWSS_DECLARE_FN();

    if (!request_params)
    {
        VWSS_LOG_ERROR(("Request Params NULL !"));
        status = VWSS_API_STATUS_UNKNOWN_ERROR;
    }
    else
    {
        for (idx = 0; idx < array_len; idx++)
        {
            if (f_jspa_reg_evt_list[idx].params == NULL)
            {
                VWSS_LOG_INFO(("Event Source Created and added to registered event list"));
                f_jspa_reg_evt_list[idx].params = request_params;
                /* TODO:  need to be modified , and should come as a parameter from EventSource creation in JS file*/
                f_jspa_reg_evt_list[idx].event_source_id = idx;
                break;
            }
        }

        if (idx < array_len)
        {
            /* Request Params has to be stored in the array till the event source
               object is deleted, when completed is false the params are not deleted */
            JSPANotificationHttpResponse(request_params, VWSS_SP_HTTP_CODE_200,
                0, false, JSPA_DUMMY_RESPONSE_TEXT, VWSS_SP_CONTENT_TYPE_EVENT_STREAM, NULL);
            status = VWSS_API_STATUS_OK;
        }
        else
        {
            /* No slot left. Post error and close the connection */
            JSPANotificationHttpResponse(request_params, VWSS_SP_HTTP_CODE_500,
                0, true, VWSS_SP_HTTP_CODE_500_STRING, VWSS_SP_CONTENT_TYPE_TEXT_PLAIN, NULL);

            status = VWSS_API_STATUS_OK;
            VWSS_LOG_ERROR(("Event Source register array is full!"));
        }
    }

    return status;
}

static SYSTEM_STATUS AsyncDeleteEventSource(VWSS_SP_REQUEST_PARAMS *request_params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;

    VWSS_DECLARE_FN();

    if (!request_params)
    {
        VWSS_LOG_ERROR(("Request Params NULL !"));
        status = VWSS_API_STATUS_UNKNOWN_ERROR;
    }
    else
    {
        /* TODO: This deletion should ideally triggered by the http server, for
           which additional implmentaiton has to be done. As of today, we are
           having only one event source, so deleting it by external API from the
           application. Once http server support is added, this funciton has to
           be removed */

        /* Destroy Event Source objects request params which is cached */
        if (f_jspa_reg_evt_list[0].params != NULL)
        {
            /* This closes the EventSource socket connection with HTTP Server,
               by setting completed as true. And then we free the request_params
               which was cached earlier.
            */
            JSPANotificationHttpResponse(f_jspa_reg_evt_list[0].params, 200, 0,
                true, " ", VWSS_SP_CONTENT_TYPE_EVENT_STREAM , NULL);
            VWSS_UTIL_DestroyRequestParams(f_jspa_reg_evt_list[0].params);
            f_jspa_reg_evt_list[0].params = NULL;
        }
        f_jspa_reg_evt_list[0].event_source_id = 0;

        VWSS_LOG_INFO(("Event Source Deleted and added call callbacks are de-registered"));

        UnregisterAllEventsNSCallbacks();

        JSPANotificationHttpResponse(request_params, VWSS_SP_HTTP_CODE_200, 0, true, JSPA_DUMMY_RESPONSE_TEXT,
            VWSS_SP_CONTENT_TYPE_TEXT_PLAIN, NULL);

        status = VWSS_API_STATUS_OK;
    }

    return status;
}


static void UnregisterAllEventsNSCallbacks(void)
{
    uint16_t event_list_idx = 0;
    uint16_t event_list_len = sizeof(f_jspa_reg_evt_list[0].handle_list)/sizeof(NS_MSG_EVENT_LISTENER_H);
    NS_STATUS       retStatus = NS_STATUS_OK;

    VWSS_DECLARE_FN();

    /* Unregister alll events from notification services */
    for (event_list_idx = 0; event_list_idx < event_list_len; event_list_idx++)
    {
        if(f_jspa_reg_evt_list[0].handle_list[event_list_idx])
        {
            retStatus = APINSUnRegsiterEventListener(f_jspa_reg_evt_list[0].handle_list[event_list_idx]);
            if(retStatus != NS_STATUS_OK)
            {
                VWSS_LOG_ERROR(("APINSUnRegsiterEventListener is failed : status %d", retStatus));
            }

#ifdef FEATURE_CMAF
            /* Cleanup for WebIntent notification */
            if(event_list_idx == JSPA_EVENT_TYPE_CMAF_WEBINTENT)
            {
                if(APPMGR_WI_STATUS_OK != APPMGREnableIntentNotification(FALSE))
                {
                    VWSS_LOG_ERROR(("APPMGREnableIntentNotification is failed"));
                }
            }
#endif /* FEATURE_CMAF */
            /* clear the RNC handle list */
            f_jspa_reg_evt_list[0].handle_list[event_list_idx] = 0;
        }
    }
    return;
}

static SYSTEM_STATUS RegisterUnRegisterEventType(VWSS_SP_REQUEST_PARAMS *request_params, bool for_event_registration)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    JSPA_EVENT_TYPE event_type = JSPA_EVENT_TYPE_MAX;
    TMS_MSG_TARGET_ID function_id = TMS_MSG_TARGET_ID_NULL;
    NS_STATUS    ns_status;
#ifdef FEATURE_CMAF
    APPMGR_WI_STATUS appmgr_status = APPMGR_WI_STATUS_ERROR;
#endif /* FEATURE_CMAF */

    VWSS_DECLARE_FN();

    if(!request_params)
    {
        VWSS_LOG_ERROR(("Request Params NULL !"));
        status = VWSS_API_STATUS_UNKNOWN_ERROR;
    }
    else if (f_jspa_reg_evt_list[0].params == NULL)
    {
        VWSS_LOG_ERROR(("EventSource is not created !"));
        JSPANotificationHttpResponse(request_params, VWSS_SP_HTTP_CODE_500,
            strlen(VWSS_SP_HTTP_CODE_500_STRING), true, VWSS_SP_HTTP_CODE_500_STRING,
            VWSS_SP_CONTENT_TYPE_TEXT_PLAIN, NULL);
        status = VWSS_API_STATUS_OK;
    }
    else
    {
        status = GetNotificationEventType(request_params, &event_type);
        if ((status == VWSS_API_STATUS_OK) && (event_type < JSPA_EVENT_TYPE_MAX))
        {
            /* Map the events to TMS EVENT ID */
            switch (event_type)
            {
                case JSPA_EVENT_TYPE_SIGNAL_LOCK:
                    function_id = TMS_MSG_TARGET_ID_PRESENTATION_STATUS_SIGNAL_LOCK;
                    break;

                case JSPA_EVENT_TYPE_SIGNAL_LOST:
                    function_id = TMS_MSG_TARGET_ID_PRESENTATION_STATUS_SIGNAL_LOST;
                    break;

                case JSPA_EVENT_TYPE_SERVICE_LIST_UPDATE:
                    function_id = TMS_MSG_TARGET_ID_SCHEDULE_UPDATE_SERVICE_LIST;
                    break;

                case JSPA_EVENT_TYPE_LTV_PROGRAMS:
                    function_id = TMS_MSG_TARGET_ID_SCHEDULE_UPDATE_LTV_PROGRAMS;
                    break;

                case JSPA_EVENT_TYPE_NEW_PROGRAM:
                    function_id = TMS_MSG_TARGET_ID_PRESENTATION_STATUS_NEW_PROGRAM;
                    break;

                case JSPA_EVENT_TYPE_NETWORK_STATUS:
                    function_id = TMS_MSG_TARGET_ID_NETWORK_STATUS;
                    break;

                case JSPA_EVENT_TYPE_REMINDER:
                    function_id = TMS_MSG_TARGET_ID_REMINDER;
                    break;
#ifdef FEATURE_CMAF
                case JSPA_EVENT_TYPE_CMAF_WEBINTENT:
                    function_id = TMS_MSG_TARGET_ID_CMAF_ONINTENT;
                    appmgr_status = APPMGREnableIntentNotification(for_event_registration?TRUE:FALSE);
                    if (APPMGR_WI_STATUS_OK != appmgr_status)
                    {
                        VWSS_LOG_ERROR(("APPMGREnableIntentNotification failed, status[%d]",appmgr_status));
                    }
                    break;
#endif /* FEATURE_CMAF */
                default:
                    VWSS_LOG_INFO(("Event Type[%d] Not in list", event_type));
                    break;
            }

            if( function_id != TMS_MSG_TARGET_ID_NULL )
            {
                if(for_event_registration)
                {
                    ns_status = APINSRegsiterEventListener( function_id,
                                            JSPANotificationServiceHandler, 0,
                                            &(f_jspa_reg_evt_list[0].handle_list[event_type]));
                    if(!(SYSTEM_STATUS_IS_OK(ns_status)))
                    {
                        VWSS_LOG_ERROR(("Registration with NS is failed - status[%d]", ns_status));
                        status = VWSS_API_STATUS_UNKNOWN_ERROR;
                    }
                }
                else
                {
                    ns_status = APINSUnRegsiterEventListener(f_jspa_reg_evt_list[0].handle_list[event_type]);
                    if(!(SYSTEM_STATUS_IS_OK(ns_status)))
                    {
                        VWSS_LOG_ERROR(("UnRegistration with NS is failed - status[%d]", ns_status));
                        status = VWSS_API_STATUS_UNKNOWN_ERROR;
                    }
                    else
                    {   /* Clear the RNC handle list */
                        f_jspa_reg_evt_list[0].handle_list[event_type] = 0;
                    }
                }
            }
            else
            {
                VWSS_LOG_ERROR(("EVENT Not supported by TMS id - status[%d]", status));
                status = VWSS_API_STATUS_UNKNOWN_ERROR;
            }
        }
        else
        {
            VWSS_LOG_ERROR(("Invalid Event Type - status[%d]", status));
        }

        if (status == VWSS_API_STATUS_OK)
        {
            JSPANotificationHttpResponse(request_params, VWSS_SP_HTTP_CODE_200,
                strlen(JSPA_DUMMY_RESPONSE_TEXT), true, JSPA_DUMMY_RESPONSE_TEXT,
                VWSS_SP_CONTENT_TYPE_TEXT_PLAIN, NULL);
        }
        else
        {
            JSPANotificationHttpResponse(request_params, VWSS_SP_HTTP_CODE_404,
                strlen(VWSS_SP_HTTP_CODE_404_STRING), true, VWSS_SP_HTTP_CODE_404_STRING,
                VWSS_SP_CONTENT_TYPE_TEXT_PLAIN, NULL);
            status = VWSS_API_STATUS_OK;
        }
    }

    return status;
}

static void JSPANotificationHttpResponse(VWSS_SP_REQUEST_PARAMS *params,
    uint16_t http_status_code, uint16_t resp_size, bool completed,
    char *resp_buffer, const char *contentType, char *additional_header)
{

    uint16_t buffer_len = 0;

    if (resp_buffer != NULL)
    {
        buffer_len = strlen(resp_buffer);
    }

    params->response_callback(params->user_data, http_status_code, resp_size,
                              contentType, completed, additional_header,
                              resp_buffer, buffer_len, false);
    if (completed)
    {
        VWSS_UTIL_DestroyRequestParams(params);
    }
}

static SYSTEM_STATUS HandleNotificationServiceEvent(NS_EVENT_NOTIFY_PAYLOAD *event_msg )
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    JSPA_EVENT_TYPE event_type = JSPA_EVENT_TYPE_MAX;
    char resp_buffer[JSPA_NOTIFICATION_EVENT_NAME_BUFFER_SIZE];
    char* buffer = NULL;
    USHORT buffer_size = 0;
#ifdef FEATURE_CMAF
    USHORT intent_size = 0;
    UBYTE *intent_data = NULL;
#endif /* FEATURE_CMAF */

    VWSS_DECLARE_FN();
    VWSS_LOG_INFO(("RNC NotificationService Event received - [%u]", event_msg->function_id));

    buffer = (char*)event_msg->buffer;
    buffer_size = event_msg->buffer_size;

    switch (event_msg->function_id)
    {
        case TMS_MSG_TARGET_ID_PRESENTATION_STATUS_SIGNAL_LOCK:
            event_type = JSPA_EVENT_TYPE_SIGNAL_LOCK;
            break;

        case TMS_MSG_TARGET_ID_PRESENTATION_STATUS_SIGNAL_LOST:
            event_type = JSPA_EVENT_TYPE_SIGNAL_LOST;
            break;

        case TMS_MSG_TARGET_ID_SCHEDULE_UPDATE_SERVICE_LIST:
            event_type = JSPA_EVENT_TYPE_SERVICE_LIST_UPDATE;
            break;

        case TMS_MSG_TARGET_ID_SCHEDULE_UPDATE_LTV_PROGRAMS:
            event_type = JSPA_EVENT_TYPE_LTV_PROGRAMS;
            break;

        case TMS_MSG_TARGET_ID_PRESENTATION_STATUS_NEW_PROGRAM:
            event_type = JSPA_EVENT_TYPE_NEW_PROGRAM;
            break;

        case TMS_MSG_TARGET_ID_NETWORK_STATUS:
            event_type = JSPA_EVENT_TYPE_NETWORK_STATUS;
            break;

        case TMS_MSG_TARGET_ID_REMINDER:
            event_type = JSPA_EVENT_TYPE_REMINDER;
            break;

#ifdef FEATURE_CMAF
        case TMS_MSG_TARGET_ID_CMAF_ONINTENT:
            event_type = JSPA_EVENT_TYPE_CMAF_WEBINTENT;

            status = GetWebintentRequestData(event_msg->buffer, &intent_data, &intent_size);
            if(status != VWSS_API_STATUS_OK)
            {
                /* send event with error code */
                intent_data = VWS_alloc(JSPA_NOTIFICATION_EVENT_NAME_BUFFER_SIZE);
                if(NULL != intent_data)
                {
                    intent_size = sprintf((char*)intent_data, JSPA_CMAF_WI_PAYLOAD_FORMAT_STR,
                        0, "none", "none", JSPA_CMAF_WI_PAYLOAD_ERR_DOM_STR );
                }
            }

            buffer = (char*)intent_data;
            buffer_size = intent_size;
            break;

#endif /* FEATURE_CMAF */
        default:
             VWSS_LOG_INFO(("Unknown RNC notification received - [0x%x] ",event_msg->function_id));
            break;
    }

    if ((event_type != JSPA_EVENT_TYPE_MAX) &&
        (f_jspa_reg_evt_list[0].params != NULL) &&
        (f_jspa_reg_evt_list[0].handle_list[event_type]))
    {
        memset(resp_buffer, 0x00, JSPA_NOTIFICATION_EVENT_NAME_BUFFER_SIZE );

        if( buffer_size == 0 )
        {
            sprintf(resp_buffer, "event:%s\ndata:none\n\n",
                (char*)f_jspa_event_map[event_type]);
        }
        else
        {
            sprintf(resp_buffer, "event:%s\ndata:%s\n\n",
                 (char*)f_jspa_event_map[event_type], buffer);
        }

        VWSS_LOG_INFO(("Event Fired with response as [%s]", resp_buffer));

        JSPANotificationHttpResponse(f_jspa_reg_evt_list[0].params, 200, 0,
            false, resp_buffer, VWSS_SP_CONTENT_TYPE_EVENT_STREAM , NULL);

        status = VWSS_API_STATUS_OK;
    }
    else
    {
        VWSS_LOG_ERROR(("Event Type[%d] is not registered", event_type));
    }

#ifdef FEATURE_CMAF
    if(event_msg->function_id == TMS_MSG_TARGET_ID_CMAF_ONINTENT)
    {
        if(intent_data)
        {
            /* release the allocated memory by GetWebintentRequestData() */
            VWS_free(intent_data);
            intent_data = NULL;
        }
    }
#endif /* FEATURE_CMAF */

    return status;
}

static void JSPANotificationServiceHandler( void  *event_msg,
                                   uint32_t  msg_size, uint32_t  prv_data )
{
    SYSTEM_STATUS  status;

    VWSS_DECLARE_FN();
    VWSS_LOG_INFO(("Received Notification Service Callback "));

    status = SYSTEMITC_API_PostEvent(&f_jspa_notification_event_queue,
                JSPA_NOTIFY_APP_EVENT_NOTIFY, event_msg, msg_size);

    if(status != SYSTEMITC_OK )
    {
        VWSS_LOG_ERROR(("SYSTEM ITC Message post is failed"));
    }
    return;
}

#ifdef FEATURE_CMAF
static SYSTEM_STATUS GetWebintentRequestData(UBYTE *json_msg, UBYTE **buffer, USHORT *buffer_size)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    APPMGR_WI_STATUS appmgr_status = APPMGR_WI_STATUS_ERROR;
    ULONG intent_handle = 0;
    ULONG intent_size = 0;
    char *intent_data = NULL;

    VWSS_DECLARE_FN();

    if(!json_msg || !buffer || !buffer_size)
    {
        VWSS_LOG_ERROR(("Invalid Params NULL !"));
        status = VWSS_API_STATUS_INVALID_PARAMETER;
    }
    else
    {
        /* Parse the intent event message */
        sscanf((char*)json_msg,"{\"" JSON_FIELD_WEBINTENT_HANDLE "\":%u,"
                        "\"" JSON_FIELD_WEBINTENT_SIZE "\":%u}",
                        (uint32_t*)&intent_handle, (uint32_t*)&intent_size);
        VWSS_LOG_INFO(("GetWebintentRequestData: intent handle[%u] size[%u]",
                       intent_handle,intent_size));
        if( intent_handle > 0  && intent_size > 0 &&
            intent_size < JSPA_NOTIFICATION_EVENT_NAME_BUFFER_SIZE)
        {
            intent_data = VWS_alloc(intent_size +1);
            if(NULL != intent_data)
            {
                memset(intent_data, 0, (intent_size + 1));
                /* Here intent details are retrieved using handle. clean
                   up of intent's internal memory will happen in appmgr after
                   receiving the intent response or on being timed out.
                 */
#ifdef ENABLE_IEX_DEBUG
                intent_size = snprintf(intent_handle, intent_size+1, JSPA_CMAF_WI_PAYLOAD_FORMAT_STR,
                    IEX_TEST_WI_REQ_HNDL_NUM, IEX_TEST_WI_REQ_ACTN_STR,
                    JSPA_CMAF_WI_REQ_MIME_TYPE_STR, IEX_TEST_WI_REQ_DATA_STR);
                appmgr_status = APPMGR_WI_STATUS_OK;
#else
                appmgr_status = APPMGRGetIntentDataUsingHandle(intent_handle,
                                (UBYTE *)intent_data, (intent_size + 1));
#endif /* ENABLE_IEX_DEBUG */
                if(appmgr_status == APPMGR_WI_STATUS_OK)
                {
                    *buffer = (UBYTE *)intent_data;
                    *buffer_size = (USHORT)intent_size;
                    VWSS_LOG_INFO(("APPMGRGetIntentDataUsingHandle - *buffer[%p]", *buffer));
                    status = VWSS_API_STATUS_OK;
                }
                else
                {
                    /* Release the allocated memory */
                    VWS_free(intent_data);
                    intent_data = NULL;
                    VWSS_LOG_ERROR(("APPMGRGetIntentDataUsingHandle - error [0x%x]", appmgr_status));
                    status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
                }
            }
            else
            {
                VWSS_LOG_ERROR(("Memory allocation failed"));
                status = VWSS_API_STATUS_ERROR;
            }
        }
        else
        {
            VWSS_LOG_ERROR(("Invalid data : intent_handle[%u], intent_size[%u], httpbuffer_size[%d] ",
                intent_handle, intent_size, JSPA_NOTIFICATION_EVENT_NAME_BUFFER_SIZE));
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        }
    }
    return status;
}
#endif /* FEATURE_CMAF */

