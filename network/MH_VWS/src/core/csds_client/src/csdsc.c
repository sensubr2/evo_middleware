/*
Copyright (c) Cisco Systems, Inc. 2017

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
Cisco and may not be used except in accordance with the terms
of the licence that you have entered into with Cisco.
Use of this material without an express licence from Cisco
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
******************************************************************************
*
*  Project Name         : CSDS
*  Task/Module Name     : CSDS client
*  File Name            : csdsc.c
*  Author               : Sunil Sasanapuri/ Sudhir Sriram
*  Originated           : 01/06/17
*  Description          :
*
******************************************************************************/

/* ANSI C  Includes */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdbool.h>
#include <nds/xstd.h>
#include <sys/types.h>

/* System includes */
#include "systemstring.h"
#include "systemtime.h"
#include "systemitc_api.h"
#include "systemlocator.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "system_common.h"
#include "systemutil_dlist.h"
#include "systemutil_ctx.h"
#include "systemutil_json.h"

/* Intramodule includes */
#include "type.h"
#include "apitype.h"
#include "apirtc.h"
#include "netutils.h"
#include "nwtype.h"
#include "nwapi.h"
#include <http_libcurl.h>
#include <http_api_async.h>

/* Intermodule includes */
#include "vws_common.h"
#include "vwsc_common.h"
#include "vws_context.h"
#include "vws_mem.h"
#include "vwsc_connection.h"
#include "vwsc_sessionguard.h"
#include "csdsc.h"
#include "csds_internal.h"

/* SafeC includes */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"

/******************************************************************************/
/**************************** Global Defines  *********************************/
/******************************************************************************/
/* Maximum HTTP response chunk nodes */
#define CSDS_HTTP_RESPONSE_CHUNK_MAX_NODES              (10)
/* Maximum Token size expected */
#define CSDS_MAX_TOKEN_LENGTH                           (100)
/* default minimum retry timeout */
#define CSDS_DEFAULT_MIN_RETRY_TIME               (1000)
/* Default max random retry timeout */
#define CSDS_DEFAULT_MAX_RANDOM_RETRY_TIME (5000)
/* Default number of retries */
#define CSDS_DEFAULT_NUMBER_OF_RETRIES                  (10)
/*Max number of entries for registering callback */
#define CSDS_SERVER_MAX_NO_ENTRIES                      (10)
/* check for a valid service type from CSDSC_SERVICE_TYPE  */
#define CSDS_SERVICE_TYPE_VALID(x)                      ((x >= CSDSC_SERVICE_TYPE_SESSION_GUARD) && (x < CSDSC_SERVICE_TYPE_MAX))

/******************************************************************************/
/*********************** Global Variable Defines  ****************************/
/******************************************************************************/
extern SYSTEMITC_API_QUEUE      g_vwsc_sg_queue_handle;     /* To get the SG queue handle */
HTTP_API_ASYNC_Handle_t         *http_queue_handle;         /** @brief Handle of HTTP asynchronous request queue */

/******************************************************************************/
/*********************** Static Variable Defines  ****************************/
/******************************************************************************/
CSDS_STATIC SYSTEMUTIL_DLIST_List_t      f_response_body_chunkList = NULL;              /* memory to be freed in destroy request handling */
CSDS_STATIC uint32_t                     f_response_body_total_size = 0U;               /* Size of the response body */
CSDS_STATIC SYSTEMUTIL_CTX_Context       f_csds_sysutil_ctx = NULL;                     /* To hold the VWS context */
CSDS_STATIC CSDS_RESPONSE                f_csds_response;                               /* CSDS response */
CSDS_STATIC bool                         f_request_pending = TRUE;                      /* To store the status of HTTP request */
CSDS_STATIC CSDS_IP_CONNECTION_STATUS    f_ip_connection_status = CSDS_IP_NOT_CONNECTED;/* To store the IP connection */
CSDS_STATIC ULONG                        f_cb_handle = 0;                               /* To cache the CB handle for IP status */
CSDS_STATIC ULONG                        f_csds_timer_id = API_TIMER_ID_INVALID;        /* To hold the timer id */
CSDS_STATIC SERVICE_CALLBACK_LIST        *f_link_start = (SERVICE_CALLBACK_LIST * )NULL;
CSDS_STATIC SERVICE_CALLBACK_LIST        f_service_callback_list[CSDS_SERVER_MAX_NO_ENTRIES] = {{0}};
CSDS_STATIC uint32_t                     f_csds_cb_handle = 0U;

/******************************************************************************/
/*********************** Static Functions Defines  ****************************/
/******************************************************************************/
CSDS_STATIC SYSTEM_STATUS CSDS_HTTP_Init(void);
CSDS_STATIC SYSTEM_STATUS CSDS_HTTP_Term(void);
CSDS_STATIC STATUS CSDS_IP_Status_Callback(NU_INTERFACE_TYPE interface_type,
                                            NU_IP_STATUS new_status);
CSDS_STATIC size_t CSDS_HTTP_API_WriteCallback(char *buffer, size_t size,
                                                    size_t nitems,
                                                    void *outstream);
CSDS_STATIC void CSDS_HTTP_API_ASYNC_Callback(HTTP_API_Handle_t *session_handle,
                                                    HTTP_API_ASYNC_Event_t event,
                                                    SYSTEM_STATUS status,
                                                    void *user_data);
CSDS_STATIC SYSTEM_STATUS PerformHttpRequest(void);
CSDS_STATIC SYSTEM_STATUS SendHttpRequest(void);
CSDS_STATIC SYSTEM_STATUS AggregateResponseBuffer(SYSTEMUTIL_DLIST_List_t http_resp_list,
                                                    uint32_t total_resp_size,
                                                    char **response_buffer);
CSDS_STATIC SYSTEM_STATUS CreateHttpHeaderAndDataChunkList(void);
CSDS_STATIC SYSTEM_STATUS ResetHttpResponseList(SYSTEMUTIL_DLIST_List_t http_resp_list);
CSDS_STATIC SYSTEM_STATUS FreeHttpResponseBuffer(CSDS_HTTP_RESPONSE_PAYLOAD *http_resp_payload);
CSDS_STATIC void SetRefreshInterval(CSDS_RESPONSE *csds_response, uint32_t refresh_interval);
/* CSDS_STATIC void GetRefreshInterval(CSDS_RESPONSE *csds_response, uint32_t *refresh_interval);*/
CSDS_STATIC SYSTEM_STATUS SetToken(CSDS_RESPONSE *csds_response, const char *token);
CSDS_STATIC SYSTEM_STATUS InitCsdsService(CSDS_SERVICE *csds_service,
                                    uint32_t offline_max_backoff_time,
                                    uint32_t holddown_time,
                                    uint32_t request_timeout,
                                    uint32_t max_wrm_retry_count);
CSDS_STATIC SYSTEM_STATUS ResetEndPoint(CSDS_ENDPOINT *head_endpoint);
CSDS_STATIC SYSTEM_STATUS ResetEndPointUrls(CSDS_ENDPOINT *endpoint);
CSDS_STATIC SYSTEM_STATUS AddEndPoint(CSDS_ENDPOINT **head_endpoint, uint32_t dc_value);
CSDS_STATIC SYSTEM_STATUS AddEndPointUrl(CSDS_ENDPOINT_URL **head_url, char *url);
CSDS_STATIC SYSTEM_STATUS ResetResponse(CSDS_RESPONSE *csds_response);
CSDS_STATIC SYSTEM_STATUS DecodeCsdsJsonResponse(char *body_buffer, uint32_t http_code);
CSDS_STATIC SYSTEM_STATUS SetCsdsProperties(CSDS_JSON_REQ_RESP_PARAM_TYPE property_type, SYSTEMUTIL_JSON_Item json_object);
CSDS_STATIC SYSTEM_STATUS SetCsdsServices(CSDSC_SERVICE_TYPE property_type, SYSTEMUTIL_JSON_Item json_object);
CSDS_STATIC SYSTEM_STATUS SetCsdsServiceData(CSDSC_SERVICE_TYPE property_type, SYSTEMUTIL_JSON_Item json_object);
CSDS_STATIC SYSTEM_STATUS UpdateCurrentEndPoint(CSDS_SERVICE *csds_services);
CSDS_STATIC SYSTEM_STATUS UpdateCurrentEndPointUrl(CSDS_ENDPOINT *current_endpoint);
CSDS_STATIC SYSTEM_STATUS StartCSDSRetryTimer(uint32_t delay);
CSDS_STATIC SYSTEM_STATUS StopCSDSRetryTimer(void);
CSDS_STATIC void TimerExpiryCallback(ULONG timer_id, TAG param);
CSDS_STATIC uint32_t GetHandle(void);
CSDS_STATIC SERVICE_CALLBACK_LIST* ServiceGetFreeList(void);
CSDS_STATIC void NotifyServiceUrlCbImpl(void);
CSDS_STATIC void RegisterUrlCallback(CSDSC_SERVICE_TYPE service_type,
                              SERVICE_URL_CB server_url_cb_func, SERVICE_JSON_CB_EX service_json_cb_ex_func, uint32_t cb_handle,SERVICE_CALLBACK_LIST * server_list);
CSDS_STATIC SYSTEM_STATUS FillServiceDetails(CSDS_SERVICE_DETAILS *service_details,CSDSC_SERVICE_TYPE service_type);
CSDS_STATIC SYSTEM_STATUS FillServiceDetailsEx(CSDS_SERVICE_JSON_DATA *service_json_data, CSDSC_SERVICE_TYPE service_type);
CSDS_STATIC uint32_t GetRandomRetryDelay(void);

/******************************************************************************/
/**************************Public Functions ***********************************/
/******************************************************************************/
/*
    1. Initialize static variables (if applicable).
    2. Register IP status callback with MW.
*/
SYSTEM_STATUS CSDSC_Init(void)
{
    SYSTEM_STATUS   csds_status = CSDSC_STATUS_ERROR;

    VWSC_DIAG_LOG_FN_ENTRY(__FUNCTION__);

    VWSC_DIAG_LOG_INFO(("CSDSC_Init"));

    if (CSDSC_STATUS_OK != (csds_status = CSDS_HTTP_Init()))
    {
        VWSC_DIAG_LOG_ERROR(("CSDS_HTTP_Init status=%u", csds_status));
    }
    else if (CSDSC_STATUS_OK != (csds_status = VWS_ctxGet(&f_csds_sysutil_ctx)))
    {
        VWSC_DIAG_LOG_ERROR(("VWS_ctxGet status=%u", csds_status));
    }
    else if (FALSE == CLIENT_GetGreenFactoryConfig())
    {
        if (OK != NUGetIPInterfaceStatus(NU_IF_TYPE_ETHERNET_0, CSDS_IP_Status_Callback, &f_cb_handle))
        {
            VWSC_DIAG_LOG_ERROR(("APIOfsConfigReturnPathEx returned error !!!"));
        }
        else
        {
            csds_status = CSDSC_STATUS_OK;
        }
    }
    else
    {
        csds_status = CSDSC_STATUS_OK;
    }

    VWSC_DIAG_LOG_FN_EXIT(csds_status);
    return csds_status;
}
/*
    1. Terminate all the services registered
    2. De initialise all static variables and assign to NULL (if applicable).
*/
SYSTEM_STATUS CSDSC_Term(void)
{
    SYSTEM_STATUS   csds_status = CSDSC_STATUS_OK;

    VWSC_DIAG_LOG_FN_ENTRY(__FUNCTION__);
    VWSC_DIAG_LOG_INFO(("CSDS_Client_Term"));

    /* Free the HTTP response body chunk list */
    csds_status = ResetHttpResponseList(f_response_body_chunkList);
    f_response_body_chunkList = NULL;
    f_response_body_total_size = 0U;
    VWSC_DIAG_LOG_INFO(("ResetHttpResponseList status=%u", csds_status));

    /* Terminate the HTTP communications */
    csds_status = CSDS_HTTP_Term();
    f_csds_sysutil_ctx = NULL;
    VWSC_DIAG_LOG_INFO(("CSDS_CommunicationTerm status=%u", csds_status));

    /* Unregister the IP notification handles */
    csds_status = NUUnregisterIPStatusNotification(f_cb_handle);
    f_ip_connection_status = CSDS_IP_NOT_CONNECTED;
    VWSC_DIAG_LOG_INFO(("NUUnregisterIPStatusNotification status=%u", csds_status));

    /* Clear the timer, if any */
    csds_status = (SYSTEM_STATUS)StopCSDSRetryTimer();
    VWSC_DIAG_LOG_INFO(("StopCSDSRetryTimer status=%u", csds_status));

    VWSC_DIAG_LOG_FN_EXIT(csds_status);
    return csds_status;
}

/*
    1. If Return Path is established, send HTTP query to fetch the JSON object for SGW and SG URLs
    2. If not, retry again after some configured time
*/
SYSTEM_STATUS CSDSC_HandleReturnPathStatus(void * payload, uint8_t payload_size)
{
    SYSTEM_STATUS               status = CSDSC_STATUS_OK;
    CSDS_IP_STATUS_PAYLOAD     *ip_payload = (CSDS_IP_STATUS_PAYLOAD*)payload;
    NW_IFACE_INFO               iface_info = {0};
    UBYTE                       curr_iface_name[MAX_IFACE_NAME_LENGTH] = {0};
    STATUS                      ret_stat = NOT_OK;

    VWSC_DIAG_LOG_FN_ENTRY(__FUNCTION__);
    VWSC_DIAG_LOG_INFO(("ip_payload: %p payload_size: %d", ip_payload, payload_size));

    if ((NULL == ip_payload) || (0 == payload_size))
    {
        VWSC_DIAG_LOG_FN_EXIT(CSDSC_STATUS_INVALID_PARAMETER);
        return CSDSC_STATUS_INVALID_PARAMETER;
    }

    VWSC_DIAG_LOG_INFO(("ip_status : %d", ip_payload->new_status));

    switch (ip_payload->new_status)
    {
        case NU_IP_EV_IPADDR_OK:
            {
                /* Need to check the availability of IP, if IP available proceed to fetch the CSDS response */
                ret_stat = GetDefaultIfaceName(curr_iface_name);
                VWSC_DIAG_LOG_INFO(("CurrentIfaceName = %s ", curr_iface_name));

                if ((OK == ret_stat) && (NWS_OK == NWGetInterfaceInfo(curr_iface_name, &iface_info)))
                {
                    /* Fall through as expected, since we have IP */
                    VWSC_DIAG_LOG_INFO(("IP with Address [%ld] is available, call PerformHttpRequest()", iface_info.ip_addr));
                }
                else
                {
                    VWSC_DIAG_LOG_INFO(("ret_stat= %d or NWGetInterfaceInfo() failed to return NWS_OK, meaning no IP assigned to client",
                                                            ret_stat));
                    f_ip_connection_status = CSDS_IP_NOT_CONNECTED;
                    status = CSDSC_STATUS_ERROR;
                    break;
                }
            }

        case NU_IP_EV_IPADDR_RENEWED:
        case NU_IP_EV_IPADDR_ACQUIRED:
        case NU_IP_EV_IPADDR_NEW_IP:
        case NU_IP_EV_IPADDR_NEW_STATIC_IP:
            f_ip_connection_status = CSDS_IP_CONNECTED;
            status = PerformHttpRequest();
            break;

        default:
            f_ip_connection_status = CSDS_IP_NOT_CONNECTED;
            status = CSDSC_STATUS_ERROR;
            VWSC_DIAG_LOG_INFO((" This event %ld is not handled \n", ip_payload->new_status));
            break;
    }

    VWSC_DIAG_LOG_FN_EXIT(status);
    return status;
}

/*
    1. HTTP Response chunk write handling
*/
SYSTEM_STATUS CSDSC_HandleHttpResponse(void * payload, uint8_t payload_size)
{
    CSDS_HTTP_RESPONSE_PAYLOAD  *http_resp_payload = (CSDS_HTTP_RESPONSE_PAYLOAD *)payload;
    CSDS_HTTP_RESPONSE_PAYLOAD  *http_node_payload = NULL;
    SYSTEMUTIL_DLIST_ListNode_t http_resp_node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    SYSTEM_STATUS               system_status = CSDSC_STATUS_ERROR;

    VWSC_DIAG_LOG_FN_ENTRY(__FUNCTION__);
    VWSC_DIAG_LOG_INFO(("http_resp_payload [%p] payload_size: %d", http_resp_payload, payload_size));

    if ((NULL == http_resp_payload) || (0 == payload_size))
    {
        VWSC_DIAG_LOG_FN_EXIT(CSDSC_STATUS_INVALID_PARAMETER);
        return CSDSC_STATUS_INVALID_PARAMETER;
    }

    VWSC_DIAG_LOG_INFO(("http_session_handle [0x%X] response_data_type [%d]", http_resp_payload->http_session_handle,
                    http_resp_payload->response_data_type));


    do
    {
        http_node_payload = (CSDS_HTTP_RESPONSE_PAYLOAD *)CSDSC_alloc(payload_size);

        if (NULL == http_node_payload)
        {
            VWSC_DIAG_LOG_ERROR(("Memory allocation failed !!!"));
            CSDSC_free(http_resp_payload->response_chunk.response_buffer);  /* Free the response buffer */
            break;
        }

        /* Copy the input node payload to local, then add it to list */
        memcpy_s(http_node_payload, sizeof(CSDS_HTTP_RESPONSE_PAYLOAD), http_resp_payload, payload_size);

        if ((NULL == http_node_payload->http_session_handle) || (NULL == f_response_body_chunkList))
        {
            VWSC_DIAG_LOG_ERROR(("http_session_handle or f_response_body_chunkList is NULL"));
            break;
        }

        system_status = SYSTEMUTIL_DLIST_NodeCreate(&http_resp_node, f_csds_sysutil_ctx, http_node_payload);

        VWSC_DIAG_LOG_INFO(("http_resp_node = [0x%x] node_data[0x%x]", http_resp_node, http_node_payload));

        if (!SYSTEM_STATUS_IS_OK(system_status))
        {
            VWSC_DIAG_LOG_ERROR(("SYSTEMUTIL_DLIST_NodeCreate Failed !!! "));
            break;
        }

        system_status = SYSTEMUTIL_DLIST_Append(f_response_body_chunkList, http_resp_node);
        if (!SYSTEM_STATUS_IS_OK(system_status))
        {
            VWSC_DIAG_LOG_ERROR(("SYSTEMUTIL_DLIST_Append Failed !!! "));
            break;
        }

        f_response_body_total_size += http_node_payload->response_chunk.buffer_size;
        VWSC_DIAG_LOG_INFO(("total_size = [0x%x] buffer_size[0x%x]", f_response_body_total_size, http_node_payload->response_chunk.buffer_size));
        system_status  = CSDSC_STATUS_OK;
    } while (FALSE);

    /* Reset all the memories allocated */
    if (!SYSTEM_STATUS_IS_OK(system_status))
    {
        VWSC_DIAG_LOG_ERROR(("Failure in System Utils !!! system_status : 0x%x", system_status));

        if (SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE != http_resp_node)
        {
            SYSTEMUTIL_DLIST_NodeDestroy(http_resp_node);
        }

        if(NULL != http_node_payload)
        {
            FreeHttpResponseBuffer(http_node_payload);
        }
        system_status = CSDSC_STATUS_ERROR;
    }

    VWSC_DIAG_LOG_FN_EXIT(system_status);
    return system_status;
}

/*
    1. HTTP Response Download complete handling
*/
SYSTEM_STATUS CSDSC_HandleDownloadComplete(void *payload_buffer, uint8_t payload_size)
{
    SYSTEM_STATUS                       system_status = CSDSC_STATUS_ERROR;
    HTTP_API_Handle_t                   *http_session_handle = NULL;
#ifdef SESSION_GUARD_ENABLED
    HTTP_API_Slist_t                    *http_header_handle = NULL;
#endif
    CSDS_HTTP_DOWNLOAD_NOTIFY_PAYLOAD   *http_notify_payload = (CSDS_HTTP_DOWNLOAD_NOTIFY_PAYLOAD *)payload_buffer;
    char                                *response_body_buffer = NULL;
    ULONG                               http_code = 0;
    CSDSC_Userdata_t                    *user_data = NULL;

    VWSC_DIAG_LOG_FN_ENTRY(__FUNCTION__);
    VWSC_DIAG_LOG_INFO(("http_notify_payload [%p] payload_size: %d", http_notify_payload, payload_size));

    if ((NULL == http_notify_payload) || (0 == payload_size))
    {
        VWSC_DIAG_LOG_FN_EXIT(CSDSC_STATUS_INVALID_PARAMETER);
        return CSDSC_STATUS_INVALID_PARAMETER;
    }

    user_data = (CSDSC_Userdata_t *)http_notify_payload->user_data;
    http_session_handle = (HTTP_API_Handle_t *)user_data->http_session_hdl;
#ifdef SESSION_GUARD_ENABLED
    http_header_handle = (HTTP_API_Slist_t *)user_data->http_header_handle;
    if(http_header_handle != NULL)
    {
        HTTP_API_SlistFreeAll(http_header_handle);
        http_header_handle = NULL;
    }
#endif

    CSDSC_free(http_notify_payload->user_data);
    http_notify_payload->user_data = NULL;
    user_data = NULL;
    VWSC_DIAG_LOG_INFO(("http_session_handle=[0x%x] download_status = %d", http_session_handle,
                    http_notify_payload->download_status));

    if (NULL != http_session_handle)
    {
        HTTP_API_GetInfo(http_session_handle, HTTP_API_INFO_RESPONSE_CODE, &http_code);
        VWSC_DIAG_LOG_INFO(("http_code[%d]", http_code));

        switch (http_notify_payload->download_status)
        {
            case HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED:
            {
                    /* SunilS: Handle the Download Success */
                    VWSC_DIAG_LOG_INFO(("Download_succeeded"));
                    system_status  = AggregateResponseBuffer( f_response_body_chunkList,
                                            f_response_body_total_size, &response_body_buffer);

                    if (SYSTEM_STATUS_IS_OK(system_status))
                    {
                        /* Decode the response */
                        system_status = DecodeCsdsJsonResponse(response_body_buffer,http_code);
                        if (!SYSTEM_STATUS_IS_OK(system_status))
                        {
                            /* Free the memory allocated to store the content */
                            ResetResponse(&f_csds_response);
                            VWSC_DIAG_LOG_ERROR(("DecodeCsdsJsonResponse Failed with status: 0x%x", system_status));
                        }
                        else
                        {
                            NotifyServiceUrlCbImpl();
                            /* Restarting the timer to refresh CSDS cached data based on the
                               refresh interval recieved from CSDS server. */
                            if (f_csds_response.refresh_interval > 0)
                            {
                                /* Converting refresh interval from seconds to milliseconds and
                                   passing into the Retry Timer. */
                                system_status = StartCSDSRetryTimer(1000 * f_csds_response.refresh_interval);
                            }
                            /* Yet to implement We need to use Token
                            which we got as part of current CSDS response. */
                        }
                    }

                    /* Free the aggregate response body chunk */
                    if (NULL != response_body_buffer)
                    {
                       CSDSC_free(response_body_buffer);
                       response_body_buffer = NULL;
                    }
            }
            break;

            case HTTP_API_ASYNC_EVENT_ERROR:
            case HTTP_API_ASYNC_EVENT_DOWNLOAD_CANCELED:
            case HTTP_API_ASYNC_EVENT_RESET_BY_CLIENT:
            default:
            {
                    /* SunilS: Handle the Download failure */
                    VWSC_DIAG_LOG_ERROR(("Fail to connect to CSDS, event=%u, status=0x%08x",
                                            http_notify_payload->download_status, http_code));
            }
            break;
        }
        /* Destory http session */
        HTTP_API_SessionDestroy(http_session_handle);
    }

     if (!SYSTEM_STATUS_IS_OK(system_status))
     {
         /* Start a default timer and on the timer expiry set the f_request_pending to TRUE */
         system_status = StartCSDSRetryTimer(GetRandomRetryDelay());
     }

    /* Free the HTTP response body chunk list */
    if (NULL != f_response_body_chunkList)
    {
        system_status = ResetHttpResponseList(f_response_body_chunkList);
        f_response_body_chunkList = NULL;
        f_response_body_total_size = 0U;
    }

    VWSC_DIAG_LOG_FN_EXIT(system_status);
    return system_status;
}

/*
    1. Need to process the timer expiry
*/
SYSTEM_STATUS CSDSC_HandleRetryTimerExpiry()
{
    SYSTEM_STATUS system_status = CSDSC_STATUS_ERROR;

    VWSC_DIAG_LOG_FN_ENTRY(__FUNCTION__);
    VWSC_DIAG_LOG_INFO(("timer_id: %d", f_csds_timer_id));

    /* Clear the timer, if exists */
    (void)StopCSDSRetryTimer();
    f_request_pending = TRUE;

    /* Issue new Query if IP is connected, else request will happen on IP acquistion */
    if (CSDS_IP_CONNECTED == f_ip_connection_status)
    {
        system_status = PerformHttpRequest();
        if (!SYSTEM_STATUS_IS_OK(system_status))
        {
            VWSC_DIAG_LOG_ERROR(("PerformHttpRequest: Failed with status: %x ", system_status));
        }
    }

    VWSC_DIAG_LOG_FN_EXIT(system_status);
    return system_status;

}
/*
    Handles registration of callback functions for csds clients.
*/
SYSTEM_STATUS CSDSC_HandleRegister_Callback(void *payload_buffer, uint32_t payload_size)
{
    SYSTEM_STATUS                       system_status = CSDSC_STATUS_ERROR;
    CSDS_REGISTER_CALLBACK_PAYLOAD      *register_cb = (CSDS_REGISTER_CALLBACK_PAYLOAD *)payload_buffer;
    SERVICE_CALLBACK_LIST               *temp_list = NULL;
    SERVICE_CALLBACK_LIST               *p_list = NULL;
    CSDS_SERVICE_DETAILS                *service_details = NULL;
    CSDS_SERVICE_JSON_DATA               service_json_data = {NULL, 0};

    VWSC_DIAG_LOG_FN_ENTRY(__FUNCTION__);

    if ((NULL == register_cb) || (0 == payload_size))
    {
        VWSC_DIAG_LOG_FN_EXIT(CSDSC_STATUS_INVALID_PARAMETER);
        return CSDSC_STATUS_INVALID_PARAMETER;
    }

    VWSC_DIAG_LOG_INFO(("register_cb [%p] payload_size: %d", register_cb, payload_size));

    temp_list = ServiceGetFreeList();
    if (NULL != temp_list)
    {
        RegisterUrlCallback(register_cb->service_type, register_cb->cb_func, register_cb->cb_func_ex, register_cb->cb_handle, temp_list);
        if (!f_link_start)
        {
            f_link_start = temp_list;
        }
        else
        {
            p_list = f_link_start;
            while (p_list->next)
            {
                p_list = p_list->next;
            }
            p_list->next = temp_list;
        }

        if (register_cb->cb_func != NULL)
        {
            service_details = CSDSC_alloc(sizeof(CSDS_SERVICE_DETAILS));

            if (NULL != service_details)
            {
                system_status = FillServiceDetails(service_details, register_cb->service_type);
                if (SYSTEM_STATUS_IS_OK(system_status))
                {
                    /* Invoke the Callback immediately if response exists */
                    register_cb->cb_func(register_cb->service_type,service_details);
                }
                else
                {
                    VWSC_DIAG_LOG_ERROR(("FillServiceDetails failed with status:: 0x%x", system_status));
                }
                CSDSC_free(service_details);
                service_details = NULL;
            }
        }

        if (register_cb->cb_func_ex != NULL)
        {
            system_status = FillServiceDetailsEx(&service_json_data, register_cb->service_type);
            if (SYSTEM_STATUS_IS_OK(system_status))
            {
                register_cb->cb_func_ex(register_cb->service_type, &service_json_data);
            }
            else
            {
                VWSC_DIAG_LOG_ERROR(("FillServiceDetailsEx failed with status:: 0x%x", system_status));
            }

            if (service_json_data.service_json_data != NULL)
            {
                VWSC_DIAG_LOG_INFO(("FillServiceDetailsEx free json_data[%p]",service_json_data.service_json_data));
                CSDSC_free(service_json_data.service_json_data);
                service_json_data.service_json_data = NULL;
            }
        }
        /* Update the status to OK as registering is successful */
        system_status = CSDSC_STATUS_OK;
    }
    else
    {
        VWSC_DIAG_LOG_ERROR(("ServiceGetFreeList Not able to find free solt for registeration"));
    }

    VWSC_DIAG_LOG_FN_EXIT(system_status);
    return system_status;
}

/*
    1. Application to call this API to fetch the service URL
*/
SYSTEM_STATUS CSDSC_Get_Url(CSDSC_SERVICE_TYPE service_type,CSDS_SERVICE_DETAILS *server_details)
{
    CSDS_ENDPOINT       *current_endpoint = NULL;
    SYSTEM_STATUS       system_status = CSDSC_STATUS_ERROR;
    uint16_t            temp_url_size = 0U;

    VWSC_DIAG_LOG_FN_ENTRY(__FUNCTION__);
    VWSC_DIAG_LOG_INFO(("service_type=[%d] service_url = [%p] url_size[%ld]", service_type, server_details->service_url, server_details->url_size));

    if (!CSDS_SERVICE_TYPE_VALID(service_type) || (NULL == server_details->service_url) || (0 == server_details->url_size))
    {
        VWSC_DIAG_LOG_FN_EXIT(CSDSC_STATUS_INVALID_PARAMETER);
        return CSDSC_STATUS_INVALID_PARAMETER;
    }

    current_endpoint = f_csds_response.services[service_type].current_endpoint;

    if ((NULL != current_endpoint) && (NULL != current_endpoint->current_url) && (NULL != current_endpoint->current_url->url))
    {
        temp_url_size = server_details->url_size;
        server_details->url_size = strnlen_s(current_endpoint->current_url->url, CSDS_MAX_URL_LENGTH) + 1;
        memcpy_s(server_details->service_url, temp_url_size, current_endpoint->current_url->url, server_details->url_size);
        server_details->request_timeout = f_csds_response.services[service_type].request_timeout;
        server_details->holddown_time = f_csds_response.services[service_type].holddown_time;
        server_details->offline_max_backoff_time = f_csds_response.services[service_type].offline_max_backoff_time;
        server_details->max_wrm_retry_count = f_csds_response.services[service_type].max_wrm_retry_count;
        VWSC_DIAG_LOG_INFO(("URL: [%s] url_size:: %ld request_timeout:: %ld ", server_details->service_url, server_details->url_size,server_details->request_timeout));
        system_status = CSDSC_STATUS_OK;
    }
    else
    {
        VWSC_DIAG_LOG_ERROR(("There is no URL exists !!!"));
    }

    VWSC_DIAG_LOG_FN_EXIT(system_status);
    return system_status;
}

/*******************************************************************************
 *  Function Name : CSDSC_RegisterUrl_Callback
 *  Description   :
 *  Parameters    : Param 1 : CSDSC_SERVICE_TYPE interface_type
 *                            interface for which CSDSC SERVICE type has to
 *                            be retrived
 *                  Param 2 : SERVICE_URL_CB service urlcallback func
 *                            Callback function to give the url to registered functions
 *  Changes       :
 *  Returns       : OK - success
 *                : NOT_OK - NULL pointer passed or IFtype not supported
 *
 ******************************************************************************/
SYSTEM_STATUS CSDSC_RegisterUrl_Callback(CSDSC_SERVICE_TYPE service_type,
                              SERVICE_URL_CB service_url_cb_func, uint32_t *cb_handle)
{
    SYSTEM_STATUS                       system_status = CSDSC_STATUS_ERROR;
    CSDS_REGISTER_CALLBACK_PAYLOAD      csds_register_cb = {0};

    VWSC_DIAG_LOG_FN_ENTRY(__FUNCTION__);
    VWSC_DIAG_LOG_INFO(("CSDSC_RegisterUrl_Callback function start"));

    if (!CSDS_SERVICE_TYPE_VALID(service_type) || !service_url_cb_func || !cb_handle)
    {
        VWSC_DIAG_LOG_ERROR(("Invalid parameters service type : %d or service_url_cb_func is NULL or cb_handle is NULL",service_type));
        VWSC_DIAG_LOG_FN_EXIT(CSDSC_STATUS_INVALID_PARAMETER);
        return CSDSC_STATUS_INVALID_PARAMETER;
    }
    csds_register_cb.cb_handle = GetHandle();
    csds_register_cb.service_type = service_type;
    csds_register_cb.cb_func = service_url_cb_func;
    csds_register_cb.cb_func_ex = NULL;
    *cb_handle = csds_register_cb.cb_handle;

    /* Need to post to VWS_SG thread for callback registration */
    VWSC_DIAG_LOG_INFO(("Posting to VWS_SG queue VWSG_SG_EVENT_CSDS_REGISTER_CB"));
    system_status = SYSTEMITC_API_PostEvent(
            &g_vwsc_sg_queue_handle,(uintptr_t)VWSG_SG_EVENT_CSDS_REGISTER_CB,(void *)&csds_register_cb,sizeof(CSDS_REGISTER_CALLBACK_PAYLOAD));

    if (!SYSTEM_STATUS_IS_OK(system_status))
    {
        VWSC_DIAG_LOG_ERROR(("VWSD post to VWS Session Gaurd failed return status %d", system_status));
    }

     VWSC_DIAG_LOG_FN_EXIT(system_status);
    return system_status;
}

/*******************************************************************************
 *  Function Name : CSDSC_RegisterUrl_Callback_Ex
 *  Description   :
 *  Parameters    : Param 1 : CSDSC_SERVICE_TYPE interface_type
 *                            interface for which CSDSC SERVICE type has to
 *                            be retrived
 *                  Param 2 : SERVICE_JSON_CB_EX service callback func
 *                            Callback function to get complete service json data to
 *                            registered functions.
 *  Changes       :
 *  Returns       : OK - success
 *                : NOT_OK - NULL pointer passed or IFtype not supported
 *
 ******************************************************************************/
SYSTEM_STATUS CSDSC_RegisterUrl_Callback_Ex(CSDSC_SERVICE_TYPE service_type, SERVICE_JSON_CB_EX service_json_cb_ex_func, uint32_t *cb_handle)
{
    SYSTEM_STATUS                       system_status = CSDSC_STATUS_ERROR;
    CSDS_REGISTER_CALLBACK_PAYLOAD  csds_register_cb = {0};

    VWSC_DIAG_LOG_FN_ENTRY(__FUNCTION__);
    VWSC_DIAG_LOG_INFO(("CSDSC_RegisterUrl_Callback function start"));

    if (!CSDS_SERVICE_TYPE_VALID(service_type) || !service_json_cb_ex_func || !cb_handle)
    {
        VWSC_DIAG_LOG_ERROR(("Invalid parameters service type : %d service_url_cb_func is NULL or cb_handle is NULL",service_type));
        VWSC_DIAG_LOG_FN_EXIT(CSDSC_STATUS_INVALID_PARAMETER);
        return CSDSC_STATUS_INVALID_PARAMETER;
    }

    csds_register_cb.cb_handle = GetHandle();
    csds_register_cb.service_type = service_type;
    csds_register_cb.cb_func = NULL;
    csds_register_cb.cb_func_ex = service_json_cb_ex_func;
    *cb_handle = csds_register_cb.cb_handle;

    /* Need to post to VWS_SG thread for callback registration */
    VWSC_DIAG_LOG_INFO(("Posting to VWS_SG queue VWSG_SG_EVENT_CSDS_REGISTER_CB"));
    system_status = SYSTEMITC_API_PostEvent(
            &g_vwsc_sg_queue_handle,(uintptr_t)VWSG_SG_EVENT_CSDS_REGISTER_CB,(void *)&csds_register_cb,sizeof(CSDS_REGISTER_CALLBACK_PAYLOAD));

    if (!SYSTEM_STATUS_IS_OK(system_status))
    {
        VWSC_DIAG_LOG_ERROR(("VWSD post to VWS Session Gaurd failed return status %d", system_status));
    }

    VWSC_DIAG_LOG_FN_EXIT(system_status);
    return system_status;
}

/*
    1. has to navigate to next url if the response is failure/timeout etc.
    2. Has clear the context if the response is success.
*/
SYSTEM_STATUS CSDSC_Set_Response(uint32_t context, uint32_t response)
{
    return CSDSC_STATUS_OK;
}

/******************************************************************************/
/***************************** Static Functions *******************************/
/******************************************************************************/

/* Init the HTTP communication */
CSDS_STATIC SYSTEM_STATUS CSDS_HTTP_Init()
{
    SYSTEM_STATUS   system_status = CSDSC_STATUS_ERROR;

    VWSC_DIAG_LOG_FN_ENTRY(__FUNCTION__);
    VWSC_DIAG_LOG_INFO(("CSDS_HTTP_Init"));

    /* Initialize the library */
    if (!SYSTEM_STATUS_IS_OK(HTTP_API_Init()))
    {
        VWSC_DIAG_LOG_ERROR(("VWSC_HTTP_Init error"));
        return CSDSC_STATUS_ERROR;
    }

    //Init the asynchrounous API.
    if (!SYSTEM_STATUS_IS_OK(system_status = HTTP_API_ASYNC_Init()))
    {
        VWSC_DIAG_LOG_ERROR(("HTTP_API_ASYNC_Init error 0x%08x", system_status));
        HTTP_API_Term();
        return CSDSC_STATUS_ERROR;
    }

    // Create the queue hdl that will be used for download.
    http_queue_handle = HTTP_API_ASYNC_CreateQueue(HTTP_API_ASYNC_THR_PRIORITY_DEFAULT, NULL);
    if (NULL == http_queue_handle)
    {
        VWSC_DIAG_LOG_ERROR(("Fail to create HTTP ASYNC Queue"));
        HTTP_API_ASYNC_Term();
        HTTP_API_Term();
        return CSDSC_STATUS_ERROR;
    }

    VWSC_DIAG_LOG_INFO(("Done"));
    return CSDSC_STATUS_OK;
}

/* Term the HTTP communication */
CSDS_STATIC SYSTEM_STATUS CSDS_HTTP_Term()
{
    VWSC_DIAG_LOG_FN_ENTRY(__FUNCTION__);
    VWSC_DIAG_LOG_INFO(("CSDS_HTTP_Term"));

    HTTP_API_ASYNC_DestroyQueue(http_queue_handle);
    HTTP_API_ASYNC_Term();
    HTTP_API_Term();

    return CSDSC_STATUS_OK;
}

/*
    --> This should be handled in VWSC_SG thread
    If IP acquired (MODEM_IS_CONNECTED)
        1. make CSDS query
            If service url list not available, make CSDS query immediately
            If service url list available, make CSDS query based on refresh interval time

            option 1:
                post VWSC_HTTPSERVER_REQUEST_RECEIVED_EVENT
            option 2:
                Call HTTP_API_ASYNC_Perform with CSDS_Client_HTTP_API_ASYNC_Callback as callback

    If IP lost (MODEM_NOT_CONNECTED)
        1. TBD
 */
CSDS_STATIC STATUS CSDS_IP_Status_Callback(NU_INTERFACE_TYPE interface_type, NU_IP_STATUS new_status)
{
    SYSTEM_STATUS   system_status = CSDSC_STATUS_ERROR;
    CSDS_IP_STATUS_PAYLOAD csds_ip_status_payload = {0};

    VWSC_DIAG_LOG_FN_ENTRY(__FUNCTION__);
    VWSC_DIAG_LOG_INFO(("CSDS_IP_Status_Callback"));

     /* Need to post to VWS_SG thread for authentication */
     VWSC_DIAG_LOG_INFO(("CSDS_IP_Status_Callback  Posting to VWS_SG queue VWSG_SG_EVENT_RETURN_PATH"));

    csds_ip_status_payload.interface_type = interface_type;
    csds_ip_status_payload.new_status = new_status;

    system_status = SYSTEMITC_API_PostEvent(
             &g_vwsc_sg_queue_handle,VWSG_SG_EVENT_RETURN_PATH,(void *)&csds_ip_status_payload,sizeof(CSDS_IP_STATUS_PAYLOAD));

     if (!SYSTEM_STATUS_IS_OK(system_status))
     {
         VWSC_DIAG_LOG_ERROR(("VWSD post to VWS Session Gaurd failed return status %d", system_status));
     }

     VWSC_DIAG_LOG_FN_EXIT(system_status);
     return system_status;
}

/* Write data callback */
CSDS_STATIC size_t CSDS_HTTP_API_WriteCallback(char *buffer, size_t size, size_t nitems, void *outstream)
{
    SYSTEM_STATUS               system_status = CSDSC_STATUS_ERROR;
    size_t                      number_of_bytes = 0;
    CSDS_HTTP_RESPONSE_PAYLOAD  http_resp_payload = {0};

    VWSC_DIAG_LOG_FN_ENTRY(__FUNCTION__);

    number_of_bytes = size * nitems;

    VWSC_DIAG_LOG_INFO((" http_session_hdl=%p, number_of_bytes=%u, buffer = %p",
                       (HTTP_API_Handle_t*)outstream, number_of_bytes, buffer));

    if ((NULL != buffer) && (number_of_bytes > 0))
    {
        VWSC_DIAG_LOG_INFO(("http_session_handle=[0x%x] response_body = %s", (HTTP_API_Handle_t*)outstream, buffer));

        http_resp_payload.response_chunk.response_buffer = CSDSC_alloc(number_of_bytes);

        if (NULL != http_resp_payload.response_chunk.response_buffer)
        {
            http_resp_payload.response_data_type         = CSDS_HTTP_RESPONSE_DATA_TYPE_BODY;
            http_resp_payload.http_session_handle        = (HTTP_API_Handle_t*)outstream;
            http_resp_payload.response_chunk.buffer_size = number_of_bytes;
            memcpy_s(http_resp_payload.response_chunk.response_buffer, number_of_bytes, buffer, number_of_bytes);

            /* post an event */
            system_status = SYSTEMITC_API_PostEvent(&g_vwsc_sg_queue_handle,
                    VWSG_SG_EVENT_HTTP_RESPONSE_WRITE_CB,(void*)(&http_resp_payload),sizeof(CSDS_HTTP_RESPONSE_PAYLOAD));

            if (!SYSTEM_STATUS_IS_OK(system_status))
            {
                CSDSC_free(http_resp_payload.response_chunk.response_buffer);
                VWSC_DIAG_LOG_ERROR(("VWSG_SG_EVENT_HTTP_RESPONSE_WRITE_CB Post failed"));
            }
        }
    }

    VWSC_DIAG_LOG_FN_EXIT(number_of_bytes);
    return(number_of_bytes);
}

/* Async status callback */
/*
    if(event == HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED)
        - parse the response (handle only SG & SGW urls as of now)
        - store it in static variable
    else
        - start retry timer to try later. TBD retry timer value? how to get (from config file or hardcoded)?
 */
CSDS_STATIC void CSDS_HTTP_API_ASYNC_Callback(HTTP_API_Handle_t *session_handle,
                                              HTTP_API_ASYNC_Event_t event,
                                              SYSTEM_STATUS status,
                                              void *user_data)
{
    SYSTEM_STATUS                       system_status = CSDSC_STATUS_ERROR;
    CSDS_HTTP_DOWNLOAD_NOTIFY_PAYLOAD   http_notify_payload = {0};

    VWSC_DIAG_LOG_FN_ENTRY(__FUNCTION__);
    VWSC_DIAG_LOG_INFO(("http_session_handle=[0x%x] event = %d", user_data, event));

    http_notify_payload.user_data = user_data;
    http_notify_payload.download_status = event;
    http_notify_payload.status = status;

    /* post an event */
    system_status = SYSTEMITC_API_PostEvent(&g_vwsc_sg_queue_handle,
            VWSG_SG_EVENT_HTTP_NOTIFY_CB,(void *)(&http_notify_payload),sizeof(CSDS_HTTP_DOWNLOAD_NOTIFY_PAYLOAD));

    if (!SYSTEM_STATUS_IS_OK(system_status))
    {
        VWSC_DIAG_LOG_ERROR(("VWSG_SG_EVENT_HTTP_NOTIFY_CB :: Failed "));
    }

    VWSC_DIAG_LOG_FN_EXIT(system_status);
}

CSDS_STATIC void RegisterUrlCallback(CSDSC_SERVICE_TYPE service_type,
    SERVICE_URL_CB service_url_cb_func, SERVICE_JSON_CB_EX service_json_cb_ex_func, uint32_t cb_handle, SERVICE_CALLBACK_LIST * server_list)
{
    server_list->cb_func = service_url_cb_func;
    server_list->cb_func_ex = service_json_cb_ex_func;
    server_list->cb_handle = cb_handle;
    server_list->service_type = service_type;
    server_list->next = (SERVICE_CALLBACK_LIST *)0;
    server_list->in_use = TRUE;
}

CSDS_STATIC SYSTEM_STATUS FillServiceDetails(CSDS_SERVICE_DETAILS *service_details,CSDSC_SERVICE_TYPE service_type)
{
    SYSTEM_STATUS return_status = CSDSC_STATUS_ERROR;

    VWSC_DIAG_LOG_FN_ENTRY(__FUNCTION__);
    VWSC_DIAG_LOG_INFO(("FillServiceDetails function start"));

    memset_s(service_details->service_url, CSDS_MAX_URL_LENGTH, 0, CSDS_MAX_URL_LENGTH);
    service_details->url_size= CSDS_MAX_URL_LENGTH;
    return_status = CSDSC_Get_Url(service_type,service_details);
    if (SYSTEM_STATUS_IS_OK(return_status))
    {
        VWSC_DIAG_LOG_INFO(("service_type :::%d .csds_service_url ::%s",service_type,service_details->service_url));
    }

    VWSC_DIAG_LOG_FN_EXIT(return_status);
    return  return_status;
}

CSDS_STATIC SYSTEM_STATUS FillServiceDetailsEx(CSDS_SERVICE_JSON_DATA *service_json_data, CSDSC_SERVICE_TYPE service_type)
{
    SYSTEM_STATUS return_status = CSDSC_STATUS_ERROR;
    char *json_data = NULL;
    size_t buffer_size = 0;

    VWSC_DIAG_LOG_FN_ENTRY(__FUNCTION__);

    json_data = f_csds_response.services[service_type].service_json_data;
    buffer_size = f_csds_response.services[service_type].service_json_data_size;

    VWSC_DIAG_LOG_INFO(("FillServiceDetailsEx with service_type[%d] buffer_size[%d] json_data[%p]",service_type, buffer_size, json_data));

    if ( json_data != NULL && buffer_size != 0 )
    {
        service_json_data->service_json_data = CSDSC_alloc(buffer_size+1);

        if (service_json_data->service_json_data != NULL)
        {
            memset_s(service_json_data->service_json_data, (buffer_size+1), '\0', (buffer_size+1));

            service_json_data->service_json_data_size = buffer_size;
            memcpy_s(service_json_data->service_json_data, buffer_size, json_data, buffer_size);
            return_status = CSDSC_STATUS_OK;
        }
        else
        {
            VWSC_DIAG_LOG_ERROR(("FillServiceDetailsEx memory allocation failed"));
        }
    }
    else
    {
        VWSC_DIAG_LOG_ERROR(("csds response data does not exist for service_type :: %d with return_status: %x", service_type, return_status));
    }

    VWSC_DIAG_LOG_FN_EXIT(return_status);
    return  return_status;

}

/* Check the status and send the Http request */
CSDS_STATIC SYSTEM_STATUS PerformHttpRequest()
{
    SYSTEM_STATUS status = CSDSC_STATUS_OK;

    VWSC_DIAG_LOG_FN_ENTRY(__FUNCTION__);
    VWSC_DIAG_LOG_INFO(("f_request_pending = %d", f_request_pending));

    /* Architect to clarify below: AI-Architect */
    /* No need to send http query, if we have valid response ??? */
    /* When to clear the valid response, i.e., after refresh interval ??? */
    if (TRUE == f_request_pending)
    {
        /* Resetting the response before sending the query */
        ResetResponse(&f_csds_response);
        status = SendHttpRequest();
        VWSC_DIAG_LOG_INFO(("SendHttpRequest :: status: 0x%x", status));

        /* Reset the request pending to False, incase of success only */
        if (SYSTEM_STATUS_IS_OK(status))
        {
            f_request_pending = FALSE;
        }
    }

    VWSC_DIAG_LOG_FN_EXIT(status);
    return status;
}

/* Prepare HTTP query and send it */
CSDS_STATIC SYSTEM_STATUS SendHttpRequest()
{
    char                http_error[HTTP_API_ERROR_SIZE] = "*no error*";
    char                url[CSDS_MAX_URL_LENGTH] = {0};
    HTTP_API_Handle_t   *http_session_hdl = NULL;         /*!< @brief - HTTP session handle associated to the request - for sending the request and receiving the response */
    VWSC_SERVER_t       *server = NULL;
    SYSTEM_STATUS       system_status = CSDSC_STATUS_ERROR;
    uint32_t            offset = 0;
    CSDSC_Userdata_t    *user_data = NULL;
#ifdef SESSION_GUARD_ENABLED
    HTTP_API_Slist_t    *http_header_handle = NULL;
    char                cmty_cookie[VWSC_MAX_CH_COOKIE_SIZE] = {0};
#endif

    VWSC_DIAG_LOG_FN_ENTRY(__FUNCTION__);
    VWSC_DIAG_LOG_INFO(("SendHttpRequest"));

    server = VWSC_GET_UHE_SERVER(VWSC_SERVER_CSDS);

    /* Validating the URL */
    if (!server->scheme[0] || !server->name[0])
    {
        VWSC_DIAG_LOG_ERROR(("URL/Scheme is not set properly in configuration"));
        return CSDSC_STATUS_ERROR;
    }

    /* Creating the HTTP header and data chunk list */
    system_status = CreateHttpHeaderAndDataChunkList();
    if (!SYSTEM_STATUS_IS_OK(system_status))
    {
        VWSC_DIAG_LOG_ERROR(("CreateHttpHeaderAndDataChunkList error  0x%x", system_status));
        return CSDSC_STATUS_ERROR;
    }

    /* Create HTTP session */
    http_session_hdl = HTTP_API_SessionCreate();
    if (NULL == http_session_hdl)
    {
        VWSC_DIAG_LOG_ERROR(("HTTP_API_SessionCreate error"));
        return CSDSC_STATUS_ERROR;
    }

    user_data = (struct CSDSC_Userdata_t *)CSDSC_alloc(sizeof(CSDSC_Userdata_t));
    if (NULL == user_data)
    {
        VWSC_DIAG_LOG_ERROR(("CSDSC_alloc error"));
        return CSDSC_STATUS_ERROR;
    }
    user_data->http_session_hdl = http_session_hdl;

    system_status = HTTP_API_Setopt(http_session_hdl, HTTP_API_OPT_HTTP_VERSION, HTTP_API_VERSION_1_1);
    if (!SYSTEM_STATUS_IS_OK(system_status))
    {
        VWSC_DIAG_LOG_WARN(("- Set option HTTP_API_OPT_HTTP_VERSION FAILURE: error  0x%x", system_status));
    }

    /* URL formation and setting to CURL */
    offset += snprintf(url+offset, sizeof(url)-offset, "%s://%s", server->scheme, server->name);
    if (server->portnum)
    {
       offset += snprintf(url+offset, sizeof(url)-offset, ":%u", server->portnum);
    }
    VWSC_DIAG_LOG_INFO(("url=%s", url));

    system_status = HTTP_API_Setopt(http_session_hdl, HTTP_API_OPT_URL, url);
    if (!SYSTEM_STATUS_IS_OK(system_status)) // Check that status is ok
    {
        VWSC_DIAG_LOG_WARN(("HTTP_API_Setopt-URL %s error 0x%08x", url, system_status));
    }

    system_status = HTTP_API_Setopt(http_session_hdl, HTTP_API_OPT_WRITEDATA, http_session_hdl);
    if (!SYSTEM_STATUS_IS_OK(system_status))
    {
        VWSC_DIAG_LOG_WARN(("HTTP_API_Setopt: HTTP_API_OPT_WRITEDATA failed error 0x%08x", system_status));
    }

    //Set the write callback that will be called each time a buffer of the wanted data has been retrieved.
    //The data in the buffer provided by this callback are valid till the callback returns.
    system_status = HTTP_API_Setopt(http_session_hdl, HTTP_API_OPT_WRITEFUNCTION, CSDS_HTTP_API_WriteCallback);
    if (!SYSTEM_STATUS_IS_OK(system_status)) // Check that status is ok
    {
        VWSC_DIAG_LOG_WARN(("HTTP_API_Setopt-WriteCallback error 0x%08x", system_status));
    }

    system_status = HTTP_API_Setopt(http_session_hdl, HTTP_API_OPT_CONNECTTIMEOUT, server->connect_timeout);
    if (!SYSTEM_STATUS_IS_OK(system_status)) // Check that status is ok
    {
        VWSC_DIAG_LOG_WARN(("HTTP_API_Setopt-ConnectTimeout %u error 0x%08x", server->connect_timeout, system_status));
    }

    system_status = HTTP_API_Setopt(http_session_hdl, HTTP_API_OPT_TIMEOUT, server->transfer_timeout);
    if (!SYSTEM_STATUS_IS_OK(system_status)) // Check that status is ok
    {
        VWSC_DIAG_LOG_WARN(("HTTP_API_Setopt-Timeout %u error 0x%08x", server->transfer_timeout, system_status));
    }

    if (server->userinfo[0])
    {
        system_status = HTTP_API_Setopt(http_session_hdl, HTTP_API_OPT_USERPWD, server->userinfo);
        if (!SYSTEM_STATUS_IS_OK(system_status)) // Check that status is ok
        {
            VWSC_DIAG_LOG_WARN(("HTTP_API_Setopt-HTTP_API_OPT_USERPWD to %s error 0x%08x", server->userinfo, system_status));
        }
    }

    if (!strcmp(server->scheme, "https"))
    {
        VWSC_DIAG_LOG_INFO(("It's https Scheme \n"));
        system_status = HTTP_API_Setopt(http_session_hdl, HTTP_API_OPT_SSLVERSION, server->min_tls_version);
        if (!SYSTEM_STATUS_IS_OK(system_status)) // Check that status is ok
        {
            VWSC_DIAG_LOG_WARN(("HTTP_API_Setopt-HTTP_API_OPT_SSLVERSION error 0x%08x", system_status));
        }

       system_status = HTTP_API_Setopt(http_session_hdl, HTTP_API_OPT_CAINFO, "/NDS/config/CSDS_Cert.pem");
        if (!SYSTEM_STATUS_IS_OK(system_status)) // Check that status is ok
        {
            VWSC_DIAG_LOG_WARN(("HTTP_API_Setopt-HTTP_API_OPT_CAINFO error 0x%08x", system_status));
        }

        /* To verify the server name against certificate */
        system_status = HTTP_API_Setopt(http_session_hdl, HTTP_API_OPT_SSL_VERIFYHOST, server->verify_host);
        if (!SYSTEM_STATUS_IS_OK(system_status))// Check that status is ok
        {
            VWSC_DIAG_LOG_WARN(("HTTP_API_Setopt-HTTP_API_OPT_SSL_VERIFYHOST error 0x%08x", system_status));
        }

        /* To verify the peer identity */
        system_status = HTTP_API_Setopt(http_session_hdl, HTTP_API_OPT_SSL_VERIFYPEER, server->verify_peer);
        // Check that status is ok
        if (!SYSTEM_STATUS_IS_OK(system_status)) // Check that status is ok
        {
            VWSC_DIAG_LOG_WARN(("HTTP_API_Setopt-HTTP_API_OPT_SSL_VERIFYPEER error 0x%08x", system_status));
        }
    }

    /* Set the method type */
    system_status = HTTP_API_Setopt(http_session_hdl, HTTP_API_OPT_HTTPGET, 1);
    if (!SYSTEM_STATUS_IS_OK(system_status)) // Check that status is ok
    {
        VWSC_DIAG_LOG_WARN(("HTTP_API_Setopt-Get error 0x%08x", system_status));
    }

    system_status = HTTP_API_Setopt(http_session_hdl, HTTP_API_OPT_ERRORBUFFER, user_data->http_error);
    if (!SYSTEM_STATUS_IS_OK(system_status)) // Check that status is ok
    {
        VWSC_DIAG_LOG_WARN(("HTTP_API_Setopt-HTTP_API_OPT_ERRORBUFFER error 0x%08x", system_status));
    }

#ifdef SESSION_GUARD_ENABLED
    /* Sending community cookie with CSDS  request, so that CSDS server
     * can use this cookie and pick appropriate SG. */
    if (FALSE == VWSC_SG_IsCmtyCookieExpired())
    {
        system_status = VWSC_SG_GetCmtyCookie(cmty_cookie);
        if (!SYSTEM_STATUS_IS_OK(system_status))
        {
            VWSC_DIAG_LOG_WARN(("VWSC_SG_GetCmtyCookie: failed error 0x%08x", system_status));
        }
        else
        {
            VWSC_DIAG_LOG_INFO(("Setting Cookie [%s]",cmty_cookie));
            http_header_handle = HTTP_API_SlistAppend(http_header_handle,cmty_cookie);
        }
    }
    user_data->http_header_handle = http_header_handle;

    system_status = HTTP_API_Setopt(http_session_hdl, HTTP_API_OPT_HTTPHEADER, http_header_handle);
    if (!SYSTEM_STATUS_IS_OK(system_status))
    {
        VWSC_DIAG_LOG_WARN(("HTTP_API_Setopt: HTTP_API_OPT_HTTPHEADER failed error 0x%08x", system_status));
    }
#endif

    /* Check if we need handle header part - AI: Architect */

    // Perform transfer.
    VWSC_DIAG_LOG_INFO(("Calling async perform"));

    system_status = HTTP_API_ASYNC_Perform(http_queue_handle,
                                    http_session_hdl,
                                    CSDS_HTTP_API_ASYNC_Callback,
                                    (void *)user_data);

    VWSC_DIAG_LOG_INFO(("async perform done, status = 0x%08x", system_status));

    if (!SYSTEM_STATUS_IS_OK(system_status))
    {
#ifdef SESSION_GUARD_ENABLED
        if(NULL != http_header_handle)
        {
            HTTP_API_SlistFreeAll(http_header_handle);
            http_header_handle = NULL;
        }
#endif
        if(NULL != user_data)
        {
            CSDSC_free(user_data);
            user_data = NULL;
        }
        /* Reset http response header chunk list */
        (void)ResetHttpResponseList(f_response_body_chunkList);
        f_response_body_chunkList = NULL;
        f_response_body_total_size = 0U;

        /* Destory Http session, If valid */
        if (NULL != http_session_hdl)
        {
            HTTP_API_SessionDestroy(http_session_hdl);
            http_session_hdl = NULL;
        }

        // internal server error
        /* Need to handle the failure case. So starting the retry timer. AI on Architect to
           decide number of retries and retry time */
       system_status = StartCSDSRetryTimer(GetRandomRetryDelay());
   }

    VWSC_DIAG_LOG_FN_EXIT(system_status);
    return system_status;
}

/* Aggreate all the response chunks into single buffer for response parsing  */
CSDS_STATIC SYSTEM_STATUS AggregateResponseBuffer(SYSTEMUTIL_DLIST_List_t http_resp_list, uint32_t total_resp_size, char **response_buffer)
{
    SYSTEM_STATUS                   system_status = CSDSC_STATUS_ERROR;
    SYSTEMUTIL_DLIST_Count_t        num_of_nodes = 0;
    SYSTEMUTIL_DLIST_ListNode_t     current_node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    CSDS_HTTP_RESPONSE_PAYLOAD      *node_data    = NULL;
    uint32_t                        node_idx = 0;
    uint32_t                        offset = 0;

    VWSC_DIAG_LOG_FN_ENTRY(__FUNCTION__);
    VWSC_DIAG_LOG_INFO(("http_resp_list=[0x%x] total_resp_size = %d", http_resp_list, total_resp_size));
    do
    {
        if (0 == total_resp_size)
        {
            VWSC_DIAG_LOG_ERROR(("total_resp_size: %d", total_resp_size));
            break;
        }

        system_status = SYSTEMUTIL_DLIST_Count(http_resp_list, &num_of_nodes);
        if (!SYSTEM_STATUS_IS_OK(system_status) && (0 == num_of_nodes))
        {
            VWSC_DIAG_LOG_ERROR(("SYSTEMUTIL_DLIST_Count: Failed"));
            break;
        }
        VWSC_DIAG_LOG_INFO(("num_of_nodes: %d", num_of_nodes));

       *response_buffer = (char *)CSDSC_alloc(total_resp_size + 1);
        if (NULL == *response_buffer)
        {
            VWSC_DIAG_LOG_ERROR(("Aggregate response buffer allocation failed"));
            break;
        }
        VWSC_DIAG_LOG_INFO(("Aggregate response buffer allocated, Pointer: 0x%x",*response_buffer));

        current_node = SYSTEMUTIL_DLIST_First(http_resp_list);
        for(; (node_idx < num_of_nodes) && (SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE != current_node); node_idx++)
        {
            node_data = (CSDS_HTTP_RESPONSE_PAYLOAD *)SYSTEMUTIL_DLIST_NodeGet(current_node);
            VWSC_DIAG_LOG_INFO(("current_node 0x%x: node_data 0x%x:",current_node, node_data));
            if (NULL != node_data)
            {
                VWSC_DIAG_LOG_INFO(("Copied chunk %d to buffer. Write offset: %u",node_idx, offset));

                memcpy_s(&((*response_buffer)[offset]), total_resp_size + 1 - offset,
                                                node_data->response_chunk.response_buffer,
                                                node_data->response_chunk.buffer_size);
                offset += node_data->response_chunk.buffer_size;
                node_data = NULL;
            }
            current_node = SYSTEMUTIL_DLIST_Next(http_resp_list, current_node);
        }

        if (offset != total_resp_size)
        {
            VWSC_DIAG_LOG_ERROR(("Entire response is not copied to response buffer"));
            CSDSC_free(*response_buffer);
            *response_buffer = NULL;
        }
        else
        {
            system_status = CSDSC_STATUS_OK;
            (*response_buffer)[offset] = 0;
            VWSC_DIAG_LOG_INFO(("Entire response is copied to response buffer"));
            VWSC_DIAG_LOG_INFO(("[%s]", *response_buffer));
        }
    }while (FALSE);

    VWSC_DIAG_LOG_FN_EXIT(system_status);
    return (system_status);
}


/*Create http header and http response body dlist */
CSDS_STATIC SYSTEM_STATUS CreateHttpHeaderAndDataChunkList()
{
    SYSTEM_STATUS sys_status = CSDSC_STATUS_OK;

    VWSC_DIAG_LOG_FN_ENTRY(__FUNCTION__);
    VWSC_DIAG_LOG_INFO(("Create response_header_chunkList"));

    sys_status  = SYSTEMUTIL_DLIST_Create(&f_response_body_chunkList,
                                           f_csds_sysutil_ctx, CSDS_HTTP_RESPONSE_CHUNK_MAX_NODES);

    if (!SYSTEM_STATUS_IS_OK(sys_status))
    {
        VWSC_DIAG_LOG_INFO(("f_response_body_chunkList creation failed error: 0x%x", sys_status));
        sys_status = CSDSC_STATUS_ERROR;
    }

    VWSC_DIAG_LOG_FN_EXIT(sys_status);
    return(sys_status);
}

/* Reset http response header and body list  */
CSDS_STATIC SYSTEM_STATUS ResetHttpResponseList(SYSTEMUTIL_DLIST_List_t http_resp_list)
{
    SYSTEM_STATUS               system_status = CSDSC_STATUS_OK;
    SYSTEMUTIL_DLIST_ListNode_t current_node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    CSDS_HTTP_RESPONSE_PAYLOAD *node_data    = NULL;
    uint32_t                    num_of_nodes = 0;
    uint32_t                    node_idx = 0;

    VWSC_DIAG_LOG_FN_ENTRY(__FUNCTION__);
    if (NULL != http_resp_list)
    {
        system_status = SYSTEMUTIL_DLIST_Count(http_resp_list, &num_of_nodes);
        if (!SYSTEM_STATUS_IS_OK(system_status) && (0 == num_of_nodes))
        {
            system_status  = CSDSC_STATUS_ERROR;
            VWSC_DIAG_LOG_INFO(("SYSTEMUTIL_DLIST_Count: Failed"));
        }
        else if (num_of_nodes > 0)
        {
            VWSC_DIAG_LOG_INFO(("num_of_nodes: [%d]", num_of_nodes));
            for (;((node_idx < num_of_nodes) &&
                  (SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_DLIST_RemoveFirst(http_resp_list, &current_node))); node_idx++)
            {
                if (SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE == current_node)
                {
                    continue;
                }
                node_data = (CSDS_HTTP_RESPONSE_PAYLOAD *)SYSTEMUTIL_DLIST_NodeGet(current_node);
                VWSC_DIAG_LOG_INFO(("current_node 0x%x: node_data 0x%x:", current_node, node_data));
                if (node_data != NULL)
                {
                    FreeHttpResponseBuffer(node_data);
                    node_data = NULL;
                }
                /* destroy the node */
                (void)SYSTEMUTIL_DLIST_NodeDestroy(current_node);
                current_node  = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
            }
        }
        /* Destroy the list */
        SYSTEMUTIL_DLIST_Destroy(http_resp_list);
    }
    VWSC_DIAG_LOG_FN_EXIT(system_status);
    return(system_status);
}

/* Free the memory allocated to store http response header and body */
CSDS_STATIC SYSTEM_STATUS FreeHttpResponseBuffer(CSDS_HTTP_RESPONSE_PAYLOAD *http_resp_payload)
{
    SYSTEM_STATUS status = CSDSC_STATUS_OK;

    VWSC_DIAG_LOG_FN_ENTRY(__FUNCTION__);

    if (NULL != http_resp_payload)
    {
        if (NULL != http_resp_payload->response_chunk.response_buffer)
        {
            CSDSC_free(http_resp_payload->response_chunk.response_buffer);
            http_resp_payload->response_chunk.response_buffer = NULL;
        }
        CSDSC_free(http_resp_payload);
        http_resp_payload = NULL;
    }
    else
    {
        VWSC_DIAG_LOG_INFO(("http_resp_payload IS NULL "));
        status = CSDSC_STATUS_ERROR;
    }
    VWSC_DIAG_LOG_FN_EXIT(status);
    return(status);
}
CSDS_STATIC void SetRefreshInterval(CSDS_RESPONSE *csds_response, uint32_t refresh_interval)
{
    VWSC_DIAG_LOG_FN_ENTRY(__FUNCTION__);
    VWSC_DIAG_LOG_INFO(("refresh_interval [%d] ", refresh_interval));

    csds_response->refresh_interval = refresh_interval;
}

/*CSDS_STATIC void GetRefreshInterval(CSDS_RESPONSE *csds_response, uint32_t *refresh_interval)
{
    VWSC_DIAG_LOG_FN_ENTRY(__FUNCTION__);
    *refresh_interval = csds_response->refresh_interval;
    VWSC_DIAG_LOG_INFO(("refresh_interval [%d] ", *refresh_interval ));
}*/

CSDS_STATIC SYSTEM_STATUS SetToken(CSDS_RESPONSE *csds_response, const char *token)
{
    SYSTEM_STATUS   system_status = CSDSC_STATUS_OK;
    ULONG           token_length = strnlen_s(token, CSDS_MAX_TOKEN_LENGTH);

    VWSC_DIAG_LOG_FN_ENTRY(__FUNCTION__);

    if (0 == token_length)
    {
        VWSC_DIAG_LOG_ERROR(("Token is NULL or Length is 0"));
        return CSDSC_STATUS_ERROR;
    }

    VWSC_DIAG_LOG_INFO(("SetToken [%s] ", token));

    csds_response->token = CSDSC_alloc(token_length);
    if (NULL != csds_response->token)
    {
        memcpy_s(csds_response->token, token_length, token, token_length);
    }
    else
    {
        VWSC_DIAG_LOG_ERROR(("Memory Allocation Failed !!!"));
        system_status = CSDSC_STATUS_ERROR;
    }

    VWSC_DIAG_LOG_FN_EXIT(system_status);
    return system_status;
}

CSDS_STATIC SYSTEM_STATUS InitCsdsService(CSDS_SERVICE *csds_service,
                                    uint32_t offline_max_backoff_time,
                                    uint32_t holddown_time,
                                    uint32_t request_timeout,
                                    uint32_t max_wrm_retry_count)
{
    SYSTEM_STATUS ret_val = CSDSC_STATUS_OK;

    VWSC_DIAG_LOG_FN_ENTRY(__FUNCTION__);

    do
    {
        if (NULL == csds_service)
        {
            ret_val = CSDSC_STATUS_INVALID_PARAMETER;
            break;
        }

        csds_service->offline_max_backoff_time = offline_max_backoff_time;
        csds_service->holddown_time = holddown_time;
        csds_service->request_timeout = request_timeout;
        csds_service->max_wrm_retry_count = max_wrm_retry_count;
        csds_service->head_endpoint = NULL;
        csds_service->current_endpoint = NULL;
    }while (FALSE);

    VWSC_DIAG_LOG_INFO(("Return status: %d", ret_val));
    VWSC_DIAG_LOG_FN_EXIT(ret_val);

    return ret_val;
}

CSDS_STATIC SYSTEM_STATUS ResetCsdsService(CSDS_SERVICE *csds_service)
{
    SYSTEM_STATUS ret_val = CSDSC_STATUS_OK;

    VWSC_DIAG_LOG_FN_ENTRY(__FUNCTION__);

    do
    {
        if (NULL == csds_service)
        {
            ret_val = CSDSC_STATUS_INVALID_PARAMETER;
            break;
        }
        csds_service->offline_max_backoff_time = 0x0;
        csds_service->holddown_time = 0x0;
        csds_service->request_timeout = 0x0;
        ResetEndPoint(csds_service->head_endpoint);
        csds_service->head_endpoint = NULL;
        if (NULL != csds_service->current_endpoint)
        {
            csds_service->current_endpoint->head_url = NULL;
            csds_service->current_endpoint->current_url = NULL;
            csds_service->current_endpoint = NULL;
        }
    }while (FALSE);

    VWSC_DIAG_LOG_FN_EXIT(ret_val);
    return ret_val;
}

CSDS_STATIC SYSTEM_STATUS ResetEndPoint(CSDS_ENDPOINT *head_endpoint)
{
    SYSTEM_STATUS ret_val = CSDSC_STATUS_OK;
    CSDS_ENDPOINT *temp_endpoint = head_endpoint;
    CSDS_ENDPOINT *next_endpoint = NULL;

    VWSC_DIAG_LOG_FN_ENTRY(__FUNCTION__);

    do
    {
        while (NULL != temp_endpoint)
        {
            next_endpoint = temp_endpoint->next;
            ResetEndPointUrls(temp_endpoint);
            CSDSC_free(temp_endpoint);
            temp_endpoint = next_endpoint;
        }
    }while (FALSE);

    VWSC_DIAG_LOG_FN_EXIT(ret_val);
    return ret_val;
}

CSDS_STATIC SYSTEM_STATUS ResetEndPointUrls(CSDS_ENDPOINT *endpoint)
{
    SYSTEM_STATUS ret_val = CSDSC_STATUS_ERROR;
    CSDS_ENDPOINT_URL *endpoint_url = NULL;

    VWSC_DIAG_LOG_FN_ENTRY(__FUNCTION__);

    do
    {
        if (NULL == endpoint)
        {
            ret_val = CSDSC_STATUS_INVALID_PARAMETER;
            break;
        }

        endpoint->dc_value = CSDSC_SERVICE_TYPE_INVALID;
        /* head_endpoint->number_of_url = 0; */
        endpoint->current_url = NULL;
        while (NULL != endpoint->head_url)
        {
            endpoint_url = endpoint->head_url;
            endpoint->head_url = endpoint->head_url->next;
            if (NULL != endpoint_url->url)
            {
                CSDSC_free(endpoint_url->url);
                endpoint_url->url = NULL;
            }
            CSDSC_free(endpoint_url);
            endpoint_url = NULL;
        }
        ret_val = CSDSC_STATUS_OK;
    }while (FALSE);

    VWSC_DIAG_LOG_FN_EXIT(ret_val);
    return ret_val;
}

CSDS_STATIC SYSTEM_STATUS AddEndPoint(CSDS_ENDPOINT **head_endpoint, uint32_t dc_value)
{
    SYSTEM_STATUS ret_val = CSDSC_STATUS_ERROR;
    CSDS_ENDPOINT *endpoint_node = NULL;
    CSDS_ENDPOINT *temp_endpoint_node = *head_endpoint;

    VWSC_DIAG_LOG_FN_ENTRY(__FUNCTION__);

    do
    {
        if (NULL == head_endpoint) /* CHECK FOR DC INVALID */
        {
            ret_val = CSDSC_STATUS_INVALID_PARAMETER;
            break;
        }

        endpoint_node = CSDSC_alloc(sizeof(CSDS_ENDPOINT));
        if (NULL == endpoint_node)
        {
            ret_val = CSDSC_STATUS_ERROR;
            break;
        }

        VWSC_DIAG_LOG_INFO(("Address of DC : [%p] ", endpoint_node));

        endpoint_node->dc_value = dc_value;
        endpoint_node->head_url = NULL;
        endpoint_node->current_url = NULL;
        endpoint_node->next = NULL;

        if (temp_endpoint_node == NULL) /* (*head_endpoint) can be null while adding first entry */
        {
            *head_endpoint = endpoint_node;
            ret_val = CSDSC_STATUS_OK;
            break;
        }

        while (NULL != temp_endpoint_node->next)
        {
            temp_endpoint_node = temp_endpoint_node->next;
        }

        temp_endpoint_node->next = endpoint_node;
        ret_val = CSDSC_STATUS_OK;
    }while (FALSE);

    VWSC_DIAG_LOG_FN_EXIT(ret_val);
    return ret_val;
}

CSDS_STATIC SYSTEM_STATUS AddEndPointUrl(CSDS_ENDPOINT_URL **head_url, char *url)
{
    SYSTEM_STATUS       ret_val = CSDSC_STATUS_ERROR;
    CSDS_ENDPOINT_URL   *url_node = NULL;
    CSDS_ENDPOINT_URL   *temp_url_node = *head_url;
    ULONG               url_length = 0U;

    VWSC_DIAG_LOG_FN_ENTRY(__FUNCTION__);

    do
    {
        if ((NULL == head_url) || (NULL == url))
        {
            ret_val = CSDSC_STATUS_INVALID_PARAMETER;
            break;
        }

        url_node = CSDSC_alloc(sizeof(CSDS_ENDPOINT_URL));
        if (NULL == url_node)
        {
            ret_val = CSDSC_STATUS_ERROR;
            break;
        }

        url_length = strnlen_s(url, CSDS_MAX_URL_LENGTH);
        url_node->url = CSDSC_alloc(url_length + 1);  /* +1 for Null Terminator */
        if (NULL == url_node->url)
        {
            ret_val = CSDSC_STATUS_ERROR;
            break;
        }

        memcpy_s(url_node->url, url_length, url, url_length);
        url_node->url[url_length] = 0; /* NULL terminator */
        url_node->next = NULL;

        if (temp_url_node == NULL) /* (*head_url) can be null while adding first entry */
        {
            *head_url = url_node;
            ret_val = CSDSC_STATUS_OK;
            break;
        }

        while (NULL != temp_url_node->next)
        {
            temp_url_node = temp_url_node->next;
        }

        temp_url_node->next = url_node;
        ret_val = CSDSC_STATUS_OK;
    }while (FALSE);

    VWSC_DIAG_LOG_FN_EXIT(ret_val);
    return ret_val;
}

CSDS_STATIC SYSTEM_STATUS ResetResponse(CSDS_RESPONSE *csds_response)
{
    SYSTEM_STATUS           ret_val = CSDSC_STATUS_ERROR;
    CSDSC_SERVICE_TYPE      valid_csds_services_list[]=
                                    {
                                   CSDSC_SERVICE_TYPE_SESSION_GUARD,
                                   CSDSC_SERVICE_TYPE_SECURE_GATEWAY,
                                   CSDSC_SERVICE_TYPE_WAITING_ROOM
                                   /*,
                                   CSDSC_SERVICE_TYPE_LB_SECURE_GATEWAY,
                                   CSDSC_SERVICE_TYPE_XMPP
                                   */
                                    };
    uint32_t                number_of_csds_services = 0U;
    uint32_t                count = 0U;

    VWSC_DIAG_LOG_FN_ENTRY(__FUNCTION__);

    do
    {
        if (NULL == csds_response)
        {
            ret_val = CSDSC_STATUS_INVALID_PARAMETER;
            break;
        }

        csds_response->refresh_interval = 0x00;
        CSDSC_free(csds_response->token);
        csds_response->token = NULL;

        number_of_csds_services = sizeof(valid_csds_services_list)/sizeof(CSDSC_SERVICE_TYPE);
        VWSC_DIAG_LOG_INFO(("Number_of_csds_services : %d ", number_of_csds_services));

        for (count = 0;(count < number_of_csds_services); count++)
        {
            ResetCsdsService(&csds_response->services[valid_csds_services_list[count]]);
        }
        ret_val = CSDSC_STATUS_OK;
    }while (FALSE);

    VWSC_DIAG_LOG_FN_EXIT(ret_val);
    return ret_val;
}

CSDS_STATIC SYSTEM_STATUS DecodeCsdsJsonResponse(char *body_buffer, uint32_t http_code)
{
    SYSTEM_STATUS                   csds_status = CSDSC_STATUS_ERROR;
    SYSTEMUTIL_JSON_Item            json_object = NULL;
    uint32_t                        number_of_csds_properties = 0;
    uint32_t                        count = 0;
    CSDS_JSON_REQ_RESP_PARAM_TYPE   valid_csds_param_list[] =
                                                {
                                                    CSDS_JSON_PARAM_TYPE_I_REFRESH_INTERVAL,
                                                    CSDS_JSON_PARAM_TYPE_S_TOKEN,
                                                    CSDS_JSON_PARAM_TYPE_O_SERVICES
                                                };

    VWSC_DIAG_LOG_FN_ENTRY(__FUNCTION__);
    VWSC_DIAG_LOG_INFO(("body_buffer: [%p] http_code: %d ", body_buffer, http_code));

    if ((NULL != body_buffer) && (200U == http_code))
    {
        number_of_csds_properties = sizeof(valid_csds_param_list)/sizeof(CSDS_JSON_REQ_RESP_PARAM_TYPE);

        /* Get JSON object from response buffer */
        json_object = SYSTEMUTIL_JSON_Parse((const char*)body_buffer,f_csds_sysutil_ctx);

        VWSC_DIAG_LOG_INFO(("json value: [%s]", SYSTEMUTIL_JSON_Print(json_object,f_csds_sysutil_ctx)));
        VWSC_DIAG_LOG_INFO(("json_object[0x%x] number_of_properties[%d]", json_object, number_of_csds_properties));
        if (NULL != json_object)
        {
            for (;(count < number_of_csds_properties); count++)
            {
                csds_status = SetCsdsProperties(valid_csds_param_list[count], json_object);
                if (!SYSTEM_STATUS_IS_OK(csds_status))
                {
                    VWSC_DIAG_LOG_ERROR(("Failed to set the CSDS property [%d]", count));
                    break;
                }
            }
            SYSTEMUTIL_JSON_Item_Delete(json_object);
            json_object = NULL;
        }
    }
    else
    {
        VWSC_DIAG_LOG_ERROR(("Input Buffer is NULL or Http status error %d", http_code));
    }

    VWSC_DIAG_LOG_FN_EXIT(csds_status);
    return csds_status;
}

CSDS_STATIC SYSTEM_STATUS SetCsdsProperties(CSDS_JSON_REQ_RESP_PARAM_TYPE property_type, SYSTEMUTIL_JSON_Item json_object)
{
    SYSTEM_STATUS           csds_status = CSDSC_STATUS_ERROR;
    SYSTEMUTIL_JSON_Item    json_object_item = NULL;
    uint32_t                number_of_csds_services = 0;
    uint32_t                count = 0;
    CSDSC_SERVICE_TYPE      valid_csds_services_list[]=
                                        {
                                       CSDSC_SERVICE_TYPE_SESSION_GUARD,
                                       CSDSC_SERVICE_TYPE_LB_SECURE_GATEWAY,
                                       CSDSC_SERVICE_TYPE_WAITING_ROOM,
                                       CSDSC_SERVICE_TYPE_CLOUD_LOGGING
                                       /*,
                                       CSDSC_SERVICE_TYPE_SECURE_GATEWAY,
                                       CSDSC_SERVICE_TYPE_XMPP
                                       */
                                        };

    VWSC_DIAG_LOG_FN_ENTRY(__FUNCTION__);
    VWSC_DIAG_LOG_INFO(("property_type: [%d]", property_type));

    switch(property_type)
    {
        case CSDS_JSON_PARAM_TYPE_I_REFRESH_INTERVAL:
            VWSC_DIAG_LOG_INFO(("CSDS_JSON_PARAM_TYPE_I_REFRESH_INTERVAL"));
            json_object_item = SYSTEMUTIL_JSON_Object_GetItem(json_object, "refreshInterval");
            if (NULL != json_object_item)
            {
                SetRefreshInterval(&f_csds_response, SYSTEMUTIL_JSON_Item_GetUInt32(json_object_item));
                csds_status = CSDSC_STATUS_OK;
            }
            break;

        case CSDS_JSON_PARAM_TYPE_S_TOKEN:
            VWSC_DIAG_LOG_INFO(("CSDS_JSON_PARAM_TYPE_S_TOKEN"));
            json_object_item = SYSTEMUTIL_JSON_Object_GetItem(json_object, "token");
            if (NULL != json_object_item)
            {
                csds_status = SetToken(&f_csds_response,SYSTEMUTIL_JSON_Item_GetString(json_object_item));
            }
            break;

        case CSDS_JSON_PARAM_TYPE_O_SERVICES:
            {
                number_of_csds_services = sizeof(valid_csds_services_list)/sizeof(CSDSC_SERVICE_TYPE);

                VWSC_DIAG_LOG_INFO(("CSDS_JSON_PARAM_TYPE_O_SERVICES :: number_of_csds_services : %d ", number_of_csds_services));

                json_object_item = SYSTEMUTIL_JSON_Object_GetItem(json_object, "services");
                if (NULL != json_object_item)
                {
                    for (;(count < number_of_csds_services); count++)
                    {
                        VWSC_DIAG_LOG_INFO(("SetCsdsServices for service ::%d ", valid_csds_services_list[count]));
                        csds_status=SetCsdsServices(valid_csds_services_list[count],json_object_item);
                        if (!SYSTEM_STATUS_IS_OK(csds_status))
                        {
                            /* Since Waiting Room, CloudLogging CSDS endpoint is not available in all tenants, it's considered as optional response.*/
                            if ((valid_csds_services_list[count] == CSDSC_SERVICE_TYPE_WAITING_ROOM) ||
                                (valid_csds_services_list[count] == CSDSC_SERVICE_TYPE_CLOUD_LOGGING))
                            {
                                VWSC_DIAG_LOG_ERROR(("Failed to set the CSDS Services [%d], ignore the error and continue ",
                                    valid_csds_services_list[count]));
                                /* Update it as success, to avoid continious retry of CSDS requests,
                                   which affects box going to connected mode.

                                   when waiting room URL is not found, NWM will fallback to
                                   normal disconnect processing without server load check
                                 */
                                csds_status = CSDSC_STATUS_OK;
                            }
                            else
                            {
                                VWSC_DIAG_LOG_ERROR(("Failed to set the CSDS Services [%d]", valid_csds_services_list[count]));
                                break;
                            }
                        }
                    }
                }
            }
            break;

        default:
            csds_status=CSDSC_STATUS_INVALID_PARAMETER;
            break;
    }

    VWSC_DIAG_LOG_FN_EXIT(csds_status);
    return csds_status;
}

CSDS_STATIC SYSTEM_STATUS SetCsdsServices(CSDSC_SERVICE_TYPE property_type, SYSTEMUTIL_JSON_Item json_object)
{
    SYSTEM_STATUS           csds_status = CSDSC_STATUS_ERROR;
    SYSTEMUTIL_JSON_Item    json_object_item = NULL;

    VWSC_DIAG_LOG_FN_ENTRY(__FUNCTION__);
    VWSC_DIAG_LOG_INFO(("property_type: [%d]", property_type));

    switch(property_type)
    {
        case CSDSC_SERVICE_TYPE_XMPP:
            json_object_item = SYSTEMUTIL_JSON_Object_GetItem(json_object, "XMPP");
            break;

        case CSDSC_SERVICE_TYPE_SESSION_GUARD:
            json_object_item = SYSTEMUTIL_JSON_Object_GetItem(json_object, "SessionGuard");
            break;

        case CSDSC_SERVICE_TYPE_SECURE_GATEWAY:
            json_object_item = SYSTEMUTIL_JSON_Object_GetItem(json_object, "SecureGW");
            break;

        case CSDSC_SERVICE_TYPE_LB_SECURE_GATEWAY:
            json_object_item = SYSTEMUTIL_JSON_Object_GetItem(json_object, "LBSecureGW");
            break;

        case CSDSC_SERVICE_TYPE_WAITING_ROOM:
            json_object_item = SYSTEMUTIL_JSON_Object_GetItem(json_object, "WaitingRoom");
            break;

        case CSDSC_SERVICE_TYPE_CLOUD_LOGGING:
            json_object_item = SYSTEMUTIL_JSON_Object_GetItem(json_object, "CloudLogging");
            break;

        default:
            csds_status = CSDSC_STATUS_INVALID_PARAMETER;
            break;
    }

    if (NULL != json_object_item)
    {
        csds_status = SetCsdsServiceData(property_type, json_object_item);
    }

    VWSC_DIAG_LOG_FN_EXIT(csds_status);
    return csds_status;
}


CSDS_STATIC SYSTEM_STATUS SetCsdsServiceData(CSDSC_SERVICE_TYPE property_type, SYSTEMUTIL_JSON_Item json_object)
{
    SYSTEM_STATUS           csds_status = CSDSC_STATUS_ERROR;
    SYSTEMUTIL_JSON_Item    json_object_item = NULL;
    SYSTEMUTIL_JSON_Item    json_object_endpoints = NULL;
    SYSTEMUTIL_JSON_Item    json_object_endpoints_IP = NULL;
    uint32_t                offline_max_backoff_time = 0U;
    uint32_t                holddown_time =0U;
    uint32_t                request_timeout =0U;
    uint32_t                endpoint_size=0U;
    uint32_t                number_of_endpoint_IPs=0U;
    uint32_t                idx_count = 0U;
    uint32_t                idx1_count = 0U;
    uint32_t                max_wrm_retry_count = 0U;
    char                    *ipstring = NULL;
    char                    *data_center = NULL;
    char                    *service_json_data = NULL;
    size_t                  service_json_data_size = 0;

    VWSC_DIAG_LOG_FN_ENTRY(__FUNCTION__);
    VWSC_DIAG_LOG_INFO(("property_type: [%d]", property_type));

    service_json_data = SYSTEMUTIL_JSON_PrintUnformatted(json_object, f_csds_sysutil_ctx);
    if (service_json_data != NULL)
    {
        service_json_data_size = strnlen_s(service_json_data, (size_t)CSDS_SERVICE_JSON_DATA_MAX);

        VWSC_DIAG_LOG_INFO(("property_type: [%d] service_json_data_size:[%d] service_json_data:%p ",property_type, service_json_data_size, service_json_data));

        f_csds_response.services[property_type].service_json_data = CSDSC_alloc(service_json_data_size+1);
        f_csds_response.services[property_type].service_json_data_size = service_json_data_size;

        if (NULL != f_csds_response.services[property_type].service_json_data)
        {
            memset_s(f_csds_response.services[property_type].service_json_data, (service_json_data_size+1), '\0', (service_json_data_size+1));
            memcpy_s(f_csds_response.services[property_type].service_json_data, service_json_data_size, service_json_data, service_json_data_size);
            VWSC_DIAG_LOG_INFO(("service_json_data: [%p] service_json_data_size:[%d] ",f_csds_response.services[property_type].service_json_data, service_json_data_size));
            csds_status = CSDSC_STATUS_OK;
        }
        else
        {
            VWSC_DIAG_LOG_ERROR(("Memory Allocation Failed !!!"));
        }
        (void)f_csds_sysutil_ctx->freeFn(service_json_data);
        service_json_data = NULL;
    }
    else
    {
        VWSC_DIAG_LOG_ERROR(("service_json_data null Failed !!!"));
    }


    json_object_item = SYSTEMUTIL_JSON_Object_GetItem(json_object, "offlineMaxBackoffTime");
    if (NULL != json_object_item)
    {
        offline_max_backoff_time =SYSTEMUTIL_JSON_Item_GetUInt32(json_object_item);
    }

    json_object_item = SYSTEMUTIL_JSON_Object_GetItem(json_object, "holddownTime");
    if (NULL != json_object_item)
    {
        holddown_time =SYSTEMUTIL_JSON_Item_GetUInt32(json_object_item);
    }

    json_object_item = SYSTEMUTIL_JSON_Object_GetItem(json_object, "requestTimeout");
    if (NULL != json_object_item)
    {
        request_timeout =SYSTEMUTIL_JSON_Item_GetUInt32(json_object_item);
    }

    json_object_item = SYSTEMUTIL_JSON_Object_GetItem(json_object, "maxAttemptsToCheckExitWR");
    if (NULL != json_object_item)
    {
        max_wrm_retry_count = SYSTEMUTIL_JSON_Item_GetUInt32(json_object_item);
    }

    VWSC_DIAG_LOG_INFO(("offline_max_backoff_time [%d] holddown_time [%d] request_timeout[%d] max_wrm_retry_count[%d]",
                            offline_max_backoff_time, holddown_time, request_timeout, max_wrm_retry_count));

    csds_status = InitCsdsService(&(f_csds_response.services[property_type]),
                                    offline_max_backoff_time, holddown_time, request_timeout, max_wrm_retry_count);

    json_object_item = SYSTEMUTIL_JSON_Object_GetItem(json_object, "endpoints");

    if ((NULL != json_object_item) && (SYSTEM_STATUS_IS_OK(csds_status)))
    {
        endpoint_size= SYSTEMUTIL_JSON_Array_GetSize(json_object_item);

        VWSC_DIAG_LOG_INFO(("endpoints size :: [%d]", endpoint_size));

        // Getting Data Center
        for (;idx_count < endpoint_size; idx_count++)
        {
            json_object_endpoints = SYSTEMUTIL_JSON_Array_GetItem(json_object_item, idx_count);

            data_center = SYSTEMUTIL_JSON_Item_GetKey(json_object_endpoints);

            if (NULL != data_center)
            {
                VWSC_DIAG_LOG_INFO(("data_center value: [%s] ", data_center));
                csds_status =  AddEndPoint(&(f_csds_response.services[property_type].head_endpoint),
                                (uint32_t)strtoul((const char*)data_center,NULL,10));

                if (SYSTEM_STATUS_IS_OK(csds_status))
                {
                    number_of_endpoint_IPs= SYSTEMUTIL_JSON_Array_GetSize(json_object_endpoints);
                    VWSC_DIAG_LOG_INFO((" endpointIP's size  :: [%d ] csds_status:%x Address of DC: %p", number_of_endpoint_IPs, csds_status, (f_csds_response.services[property_type].head_endpoint)));

                    // Getting ip addresses from array
                    for (idx1_count = 0;idx1_count < number_of_endpoint_IPs; idx1_count++)
                    {
                        json_object_endpoints_IP =SYSTEMUTIL_JSON_Array_GetItem(json_object_endpoints,idx1_count);

                        ipstring =SYSTEMUTIL_JSON_Item_GetString(json_object_endpoints_IP);

                        /* Fill the IP values and return the valid status */
                        if (NULL != ipstring)
                        {
                            VWSC_DIAG_LOG_INFO(("endpoint IP  count [%d] ipstring :: [%s]", idx1_count, ipstring));

                            csds_status = AddEndPointUrl(&(f_csds_response.services[property_type].head_endpoint->head_url),
                                                                        ipstring);
                            if (!SYSTEM_STATUS_IS_OK(csds_status))
                            {
                                VWSC_DIAG_LOG_ERROR(("Failed to Add the Endpoint URL"));
                                break;
                            }

                        }
                        else
                        {
                            VWSC_DIAG_LOG_ERROR(("Failed to get the URL"));
                            csds_status = CSDSC_STATUS_ERROR;
                            break;
                        }
                    }

                    if (!SYSTEM_STATUS_IS_OK(csds_status))
                    {
                        /* As status is failure, we need to break through traversing the remaining Endpoints */
                        break;
                    }
                }
                else
                {
                    VWSC_DIAG_LOG_ERROR(("Failed to Add the End Point"));
                    csds_status = CSDSC_STATUS_ERROR;
                    break;
                }
            }
            else
            {
                VWSC_DIAG_LOG_ERROR(("Failed to get the Data center"));
                csds_status = CSDSC_STATUS_ERROR;
                break;
            }
        }

        /* Update the current end points only if there is no failure in adding the endpoint */
        if (SYSTEM_STATUS_IS_OK(csds_status))
        {
            VWSC_DIAG_LOG_INFO(("Update the Current End Point for service type %d", property_type));
            csds_status =  UpdateCurrentEndPoint(&(f_csds_response.services[property_type]));
            if (!SYSTEM_STATUS_IS_OK(csds_status))
            {
                VWSC_DIAG_LOG_ERROR(("Failed to Update the Current End Point"));
            }
        }
    }
    else
    {
        csds_status = CSDSC_STATUS_ERROR;
        VWSC_DIAG_LOG_ERROR(("Init services failed or endpoints doesnt exists !!!"));
    }

    VWSC_DIAG_LOG_FN_EXIT(csds_status);
    return csds_status;
}

CSDS_STATIC SYSTEM_STATUS UpdateCurrentEndPoint(CSDS_SERVICE *csds_services)
{
    SYSTEM_STATUS       system_status = CSDSC_STATUS_ERROR;
    CSDS_ENDPOINT       *temp_head_endpoint = NULL;
    uint32_t            current_dc_value = 0U;
    uint32_t            next_dc_min_value = 0U;

    VWSC_DIAG_LOG_FN_ENTRY(__FUNCTION__);

    if (NULL == csds_services)
    {
        VWSC_DIAG_LOG_FN_EXIT(system_status);
        return system_status;
    }

    /* Caching the endpoints */
    temp_head_endpoint = csds_services->head_endpoint;

    if (NULL == temp_head_endpoint)
    {
        VWSC_DIAG_LOG_FN_EXIT(system_status);
        return system_status;
    }

    VWSC_DIAG_LOG_INFO(("csds_services->current_endpoint :: %p ", csds_services->current_endpoint));

    /*
        Update the DC properly
        1. If current DC is 0, choose the lowest of the existing
        2. If current DC is non-zero, choose the next highest value
    */
    if (NULL != csds_services->current_endpoint)
    {
        current_dc_value = csds_services->current_endpoint->dc_value;
        next_dc_min_value = 0;

        for (; (NULL != temp_head_endpoint); temp_head_endpoint = temp_head_endpoint->next)
        {
            if ((temp_head_endpoint->dc_value > current_dc_value) &&
                ((0 == next_dc_min_value) || (temp_head_endpoint->dc_value < next_dc_min_value)))
            {
                next_dc_min_value = temp_head_endpoint->dc_value;
                csds_services->current_endpoint = temp_head_endpoint;
                system_status = CSDSC_STATUS_OK;
            }
        }
        current_dc_value = next_dc_min_value;
    }
    else
    {
        current_dc_value = temp_head_endpoint->dc_value;
        for (; (NULL != temp_head_endpoint); temp_head_endpoint = temp_head_endpoint->next)
        {
            if (current_dc_value >= temp_head_endpoint->dc_value)
            {
                current_dc_value = temp_head_endpoint->dc_value;
                csds_services->current_endpoint = temp_head_endpoint;
                system_status = CSDSC_STATUS_OK;
            }
        }
    }

    if (SYSTEM_STATUS_IS_OK(system_status))
    {
        VWSC_DIAG_LOG_INFO(("Entry choosen for DC current_dc_value: %d ", current_dc_value));

        /* Need to update the Current Endpoint URL */
        system_status = UpdateCurrentEndPointUrl(csds_services->current_endpoint);
        if (!SYSTEM_STATUS_IS_OK(system_status))
        {
            VWSC_DIAG_LOG_ERROR(("Updating the Current Endpoint for this service Failed with %d", system_status));
        }
    }
    else
    {
        VWSC_DIAG_LOG_ERROR(("Not able to update the current Endpoint %d", system_status));
    }

    VWSC_DIAG_LOG_FN_EXIT(system_status);
    return system_status;
}

CSDS_STATIC SYSTEM_STATUS UpdateCurrentEndPointUrl(CSDS_ENDPOINT *current_endpoint)
{
    SYSTEM_STATUS       system_status = CSDSC_STATUS_OK;
    CSDS_ENDPOINT_URL   *temp_current_url = NULL;

    VWSC_DIAG_LOG_FN_ENTRY(__FUNCTION__);

    if (NULL == current_endpoint)
    {
        VWSC_DIAG_LOG_FN_EXIT(CSDSC_STATUS_ERROR);
        return CSDSC_STATUS_ERROR;
    }

    /* Caching the Current endpoints URL */
    temp_current_url = current_endpoint->current_url;

    if ((NULL != temp_current_url) && (NULL != temp_current_url->next))
    {
        current_endpoint->current_url = temp_current_url->next;
        VWSC_DIAG_LOG_INFO(("URL choosen %s ", current_endpoint->current_url->url));
    }
    else if (NULL != current_endpoint->head_url)
    {
        current_endpoint->current_url = current_endpoint->head_url;
        VWSC_DIAG_LOG_INFO(("URL choosen %s ", current_endpoint->current_url->url));
    }
    else
    {
        system_status = CSDSC_STATUS_ERROR;
    }

    VWSC_DIAG_LOG_FN_EXIT(system_status);
    return system_status;
}

/* Retry mechanism to fetch the failure cases */
CSDS_STATIC SYSTEM_STATUS StartCSDSRetryTimer(uint32_t delay)
{
    SYSTEM_STATUS status = CSDSC_STATUS_ERROR;

    VWSC_DIAG_LOG_FN_ENTRY(__FUNCTION__);
    VWSC_DIAG_LOG_INFO(("StartCSDSRetryTimer"));

    if (delay)
    {
        status = (SYSTEM_STATUS)APISetTimerCallback((ULONG)delay, NULL, TimerExpiryCallback, &f_csds_timer_id);
        if (OK == status)
        {
            VWSC_DIAG_LOG_INFO(("f_csdsTimerId [%u] wait_time = %d", f_csds_timer_id, delay));
        }
        else
        {
            VWSC_DIAG_LOG_ERROR(("APISetTimerCallback failed with status: %d ", f_csds_timer_id, delay));
        }
    }

    VWSC_DIAG_LOG_FN_EXIT(status);
    return status;
}

/* RTC timer callback */
CSDS_STATIC void TimerExpiryCallback(ULONG timer_id, TAG param)
{
    SYSTEM_STATUS system_status = CSDSC_STATUS_ERROR;

    VWSC_DIAG_LOG_FN_ENTRY(__FUNCTION__);
    VWSC_DIAG_LOG_INFO(("timer_id = %d", timer_id));

    /* post an event */
    system_status = SYSTEMITC_API_PostEvent(&g_vwsc_sg_queue_handle, VWSG_SG_EVENT_CSDS_RETRY_EVENT, NULL, 0);
    if (!SYSTEM_STATUS_IS_OK(system_status))
    {
        VWSC_DIAG_LOG_ERROR(("Posting VWSG_SG_EVENT_CSDS_RETRY_EVENT event to SG Queue failed with status: %x ", system_status));
    }
}

/* Clearing the timer, if exists */
CSDS_STATIC SYSTEM_STATUS StopCSDSRetryTimer(void)
{
    SYSTEM_STATUS system_status = NOT_OK;

    VWSC_DIAG_LOG_FN_ENTRY(__FUNCTION__);
    VWSC_DIAG_LOG_INFO(("timer_id = %d", f_csds_timer_id));

    if (API_TIMER_ID_INVALID != f_csds_timer_id)
    {
        system_status = (SYSTEM_STATUS)APIClearTimerCallback((ULONG)f_csds_timer_id);
        f_csds_timer_id = API_TIMER_ID_INVALID;
    }

    VWSC_DIAG_LOG_FN_EXIT(system_status);
    return system_status;
}

/* GetHandle : This fucntion generates a unique cb handle */
CSDS_STATIC uint32_t GetHandle(void)
{
    return f_csds_cb_handle++;
}

/* This fucntion gets a free entry from the global list */
CSDS_STATIC SERVICE_CALLBACK_LIST* ServiceGetFreeList(void)
{
    UBYTE                   indx = 0;
    SERVICE_CALLBACK_LIST   *free_list = NULL;

    for (indx=0; indx<CSDS_SERVER_MAX_NO_ENTRIES; indx++)
    {
        if (f_service_callback_list[indx].in_use == FALSE)
        {
            free_list = &(f_service_callback_list[indx]);
            break;
        }
    }
    return free_list;
}

/* Notifies the service url to the registered callback methods */
CSDS_STATIC void NotifyServiceUrlCbImpl(void)
{
    SYSTEM_STATUS               csds_status = CSDSC_STATUS_ERROR;
    SERVICE_CALLBACK_LIST       *p_notify = f_link_start;
    CSDS_SERVICE_DETAILS        *service_details = NULL;
    CSDS_SERVICE_JSON_DATA      service_json_data = {NULL, 0};

    VWSC_DIAG_LOG_FN_ENTRY(__FUNCTION__);
    VWSC_DIAG_LOG_INFO(("NotifyServiceUrlCbImpl function start"));

    while (p_notify)
    {
        if(p_notify->cb_func)
        {
                service_details = CSDSC_alloc(sizeof(CSDS_SERVICE_DETAILS));
                if (NULL != service_details)
                {
                    csds_status=FillServiceDetails(service_details,p_notify->service_type);
                    if (SYSTEM_STATUS_IS_OK(csds_status))
                    {
                        VWSC_DIAG_LOG_INFO(("service_type :: %d .csds_service_url ::%s ",p_notify->service_type,service_details->service_url));
                        (*p_notify->cb_func)(p_notify->service_type,service_details);
                    }
                    else
                    {
                        VWSC_DIAG_LOG_ERROR(("FillServiceDetails csds_status: %x , service_type :: %d", csds_status,p_notify->service_type));
                    }
                    CSDSC_free(service_details);
                    service_details = NULL;
                }
                else
                {
                    VWSC_DIAG_LOG_ERROR(("memory allocation failed for service_type :: %d with csds_status: %x", p_notify->service_type, csds_status));
                }
        }

        if(p_notify->cb_func_ex)
        {
            csds_status = FillServiceDetailsEx(&service_json_data, p_notify->service_type);
            if (SYSTEM_STATUS_IS_OK(csds_status))
            {
                (*p_notify->cb_func_ex)(p_notify->service_type, &service_json_data);
            }
            else
            {
                VWSC_DIAG_LOG_ERROR(("FillServiceDetailsEx failed with status:: 0x%x", csds_status));
            }

            if (service_json_data.service_json_data != NULL)
            {
                VWSC_DIAG_LOG_INFO(("FillServiceDetailsEx free json_data[%p]",service_json_data.service_json_data));
                CSDSC_free(service_json_data.service_json_data);
                service_json_data.service_json_data = NULL;
            }

        }
        p_notify = p_notify->next;
    }
}

CSDS_STATIC uint32_t GetRandomRetryDelay(void)
{
    uint32_t delay = 0;

    VWSC_DIAG_LOG_FN_ENTRY(__FUNCTION__);

    /* Random delay between (1 to 6 seconds) */
    delay = (CSDS_DEFAULT_MIN_RETRY_TIME + (((uint32_t)rand()) % ( CSDS_DEFAULT_MAX_RANDOM_RETRY_TIME)));

    VWSC_DIAG_LOG_INFO(("GetRandomTimerDelay in msec ::delay[%d]", delay));

    return (delay);
}

