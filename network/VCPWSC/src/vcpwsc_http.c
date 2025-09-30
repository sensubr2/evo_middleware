/*****************************************************************************
*  Copyright (c) 2013  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name      :
*  Task/Module Name  : VCPWSC(voice command parsing web server client)
*  File Name         : vcpwsc_http.c
*  Author            : Vasundhara kamat
*  Originated        :
*
*  Description       : Defines VCPWSC HTTP related interfaces
*
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -----------------------  --------------------------------
*
******************************************************************************/
/*Includes*/

/* General includes */
#include "type.h"

/* CiscoSafeC includes */
#ifdef ENABLE_SAFEC_LIB_SUPPORT
#include <safe_lib.h>
#endif /* ENABLE_SAFEC_LIB_SUPPORT */

/* Intermodule includes */
#include "memman.h"
#include "system_common.h"
#include "systemconfig_common.h"
#include "systemutil_ctx.h"
#include "systemutil_dlist.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "http_api_async.h"

/* Intramodule includes */
#include "vcpwsc_api.h"
#include "vcpwsc_task.h"
#include "vcpwsc_mgr.h"
#include "vcpwsc_http.h"
#include "vcpwsc_mem.h"
#include "vcpwsc_cfg.h"

/*Defines*/
#define VCPWSC_DBG(params) //printf("vcpwsc_http.c %d> ", __LINE__); printf params; printf("\n");

#define VCPWSC_DESIRED_RESPONSE_FORMAT "application/JSON"
#define VCPWSC_USER_AGENT "NDS VCPWSC"
#define VCPWSC_HOST_SERVER_START_STRING "Host: "
#define VCPWSC_HOST_SERVER_START_STRING_LENGTH 6

/* VCPWSC URL*/
#define VCPWSC_CREATE_REQUEST_URL(request_buffer, url_data) \
                                 snprintf((char *)request_buffer, VCPWSC_HTTP_REQUEST_URL_MAX_LEN,\
                                 "%s/%s/vcp/action?command=%s&stbid=%lu&catalogid=%lu&regionid=%lu&lang=%c%c%c",\
                                 url_data->vcpws_server_address,\
                                 url_data->api_version_id,\
                                 url_data->voice_command_text,\
                                 url_data->stb_id,\
                                 url_data->stb_catalog_id,\
                                 url_data->stb_region_id,\
                                 url_data->language[0], \
                                 url_data->language[1], \
                                 url_data->language[2])

#define IS_HTTP_CODE_SUCCESS(http_code) (http_code == 200)
#define IS_HTTP_CODE_CLIENT_ERROR(http_code) ((http_code >= 400) && (http_code <= 499))
#define IS_HTTP_CODE_SERVER_ERROR(http_code) ((http_code >= 500) && (http_code <= 599))

typedef struct _vcpwsc_url_data_
{
    ULONG stb_catalog_id;
    ULONG stb_region_id;
    ULONG stb_id;
    UBYTE *voice_command_text;
    UBYTE language[VCPWSC_LANGUAGE_CODE_LEN];
    UBYTE *vcpws_server_address;
    UBYTE *api_version_id;
}VCPWSC_URL_DATA;

typedef struct _http_option_values_
{
    HTTP_API_Option_t http_option;
    void *option_value;
}HTTP_OPTION_VALUES;

/* Global declarations */
extern VCPWSC_SERVER_INFO g_vcpwsc_server_address_info;
static SYSTEMUTIL_DLIST_List_t f_vcpwsc_http_response_list;

/* Static declarations */
static HTTP_API_ASYNC_Handle_t *f_http_async_queue_hdl;


static int32_t ResponseListCompareHttpSessionHdl(const void *node, const void * value);
static VCPWSC_API_STATUS ResetHttpResponseNode(VCPWSC_HTTP_RESPONSE_NODE *response_node);
static void DestroyAndRemoveResponseNode(SYSTEMUTIL_DLIST_ListNode_t response_node);
static void CreateHeaderList(HTTP_API_Slist_t **header_list);
static void AppendHostNameHeader(HTTP_API_Slist_t **header_list);
static size_t VCPWSC_HttpWriteCB(const char *buffer, size_t size, size_t nitems, void *outstream);
static void VCPWSC_HttpAsyncNotificationCB(HTTP_API_Handle_t *session_handle,
                                           HTTP_API_ASYNC_Event_t event,
                                           SYSTEM_STATUS status,
                                           void *user_data);
static VCPWSC_API_STATUS AggregateResponseBuffer(VCPWSC_HTTP_RESPONSE_NODE *response_node_data,
                                                 UBYTE **response_buffer);
static VCPWSC_API_STATUS VCPWSC_SendRequestToHttp(HTTP_API_Handle_t *http_session_hdl,
                                                  HTTP_API_Slist_t *header_list,
                                                  VCPWSC_API_HANDLE request_handle,
                                                  UBYTE *request_url);
static SYSTEMUTIL_DLIST_ListNode_t PrepareResponseNode(HTTP_API_Handle_t *session_handle);

static void FreeVcpwscHttpResources(VCPWSC_SESSION *vcpwsc_session);

static void MapHttpStatusToVCPWSCResponseStatus(
                                SYSTEM_STATUS               http_status,
                                VCPWSC_API_RESPONSE_CB_INFO *response_info);
static void ConvertHttpErrCodeToVCPWSCStatus(
                                ULONG                       http_code,
                                VCPWSC_API_RESPONSE_CB_INFO *response_info);

SYSTEM_STATUS VCPWSC_InitialiseHTTP(void)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;
    SYSTEM_STATUS http_status = HTTP_API_E_OK;
    uint32_t http_max_parralel_requests = 0;
    VCPWSC_HTTP_INIT_LEVEL vcpwsc_http_init_level = VCPWSC_HTTP_INIT_LEVEL_NONE;

    /*Initialize HTTP for sync transfers*/
    http_status = HTTP_API_Init();
    if (http_status == HTTP_API_E_OK)
    {
        vcpwsc_http_init_level = VCPWSC_HTTP_INIT_LEVEL_API;
        /*Initialize HTTP for async transfer*/
        http_status = HTTP_API_ASYNC_Init();
        if (http_status == HTTP_API_E_OK)
        {
            vcpwsc_http_init_level = VCPWSC_HTTP_INIT_LEVEL_ASYNC_API;
            f_http_async_queue_hdl = HTTP_API_ASYNC_CreateQueue(HTTP_API_ASYNC_THR_PRIORITY_DEFAULT,
                                                              &http_max_parralel_requests);
            status = (f_http_async_queue_hdl != NULL)?SYSTEM_STATUS_OK:SYSTEM_STATUS_NOT_OK;

            if (g_vcpwsc_configurations.inactivity_timeout != 0 &&
                HTTP_API_ASYNC_Set_Inactivity_Timeout(f_http_async_queue_hdl,
                (uint32_t)g_vcpwsc_configurations.inactivity_timeout) != HTTP_API_E_OK)
            {
                status = SYSTEM_STATUS_NOT_OK;
                VCPWSC_DBG(("VCPWSC_InitialiseHTTP : Applying inactive timeout failed"));
            }
            else
            {
                status = SYSTEM_STATUS_OK;
                VCPWSC_DBG(("VCPWSC_InitialiseHTTP : Applied inactive timeout: %u",g_vcpwsc_configurations.inactivity_timeout));
            }
        }
    }

    if (status == SYSTEM_STATUS_NOT_OK)
    {
       VPWSC_TermHTTP(vcpwsc_http_init_level);
    }

    VCPWSC_DBG(("VCPWSC_InitialiseHTTP : Init status: %X, init level: %d",status,vcpwsc_http_init_level));
    return status;
}


SYSTEM_STATUS VPWSC_TermHTTP(VCPWSC_HTTP_INIT_LEVEL vcpwsc_http_init_level)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;

    switch (vcpwsc_http_init_level)
    {
        case VCPWSC_HTTP_INIT_LEVEL_ASYNC_API:
            status = HTTP_API_ASYNC_Term();
            /*lint -fallthrough */
        case VCPWSC_HTTP_INIT_LEVEL_API:
            status |= HTTP_API_Term();
            /*lint -fallthrough */
        default:
            break;
    }
    VCPWSC_DBG(("VCPWSC_TermHTTP: Term status: %X", status));

    return status;
}

SYSTEM_STATUS VCPWSC_ResponseDListInit(void)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;

    status = SYSTEMUTIL_DLIST_Create(&f_vcpwsc_http_response_list,VCPWSC_GetSysUtilContext(),VCPWSC_HTTP_RESPONSE_MAX_NODES);

    return status;
}

SYSTEM_STATUS VCPWSC_ResponseDListTerm(void)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;

    status = SYSTEMUTIL_DLIST_Destroy(f_vcpwsc_http_response_list);
    return status;
}

static int32_t ResponseListCompareHttpSessionHdl(const void *node, const void * value)
{
    UBYTE match_response = 1; /* match NOT found */

    if (((VCPWSC_HTTP_RESPONSE_NODE *)node)->http_session_hdl == ((HTTP_API_Handle_t *)value))
    {
        match_response = 0; /* match found */
    }
    else
    {
        VCPWSC_DBG(("ResponseListCompareHttpSessionHdl: http session handle not matching: nodeHttpHdl = 0x%x, http_session_handle = 0x%x",
                  ((VCPWSC_HTTP_RESPONSE_NODE *)node)->http_session_hdl, ((HTTP_API_Handle_t *)value)));
    }
    return match_response;
}

/* Find all chunk nodes, free their buffers and remove the nodes. Destroy the chunk data Link List */
static VCPWSC_API_STATUS ResetHttpResponseNode(VCPWSC_HTTP_RESPONSE_NODE *response_node)
{
    VCPWSC_API_STATUS status = VCPWSC_API_STATUS_OK;
    SYSTEMUTIL_DLIST_ListNode_t resp_chunk_node_current = NULL;
    VCPWSC_HTTP_RESPONSE_CHUNK *response_chunk = NULL;
    SYSTEMUTIL_DLIST_Count_t node_count = 0U;

    SYSTEMUTIL_DLIST_Count(response_node->chunk_list, &node_count);
    VCPWSC_DBG(("ResetHttpResponseNode: node count %d",node_count ));
    /* Start removing the nodes from the first */
    while ((node_count > 0U) && (SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_DLIST_RemoveFirst(response_node->chunk_list, &resp_chunk_node_current)))
    {
        /* Get the chunk node pointer from the removed node */
        if ((NULL == resp_chunk_node_current)
           ||(NULL == (response_chunk=(VCPWSC_HTTP_RESPONSE_CHUNK *)SYSTEMUTIL_DLIST_NodeGet(resp_chunk_node_current))))
        {
            VCPWSC_DBG(("ResetHttpResponseNode:Response chunk NULL"));
            status = VCPWSC_API_STATUS_NOT_OK;
            break;
        }

        /** We would have already freed this buffer in AggregateResponseBuffer().
         * But as safe check, if not freed earlier trying to free the buffer here.
         */
        if (NULL != response_chunk->response_buffer)
        {
            VCPWSC_FREE(response_chunk->response_buffer);
        }

        VCPWSC_FREE(response_chunk);

        (void)SYSTEMUTIL_DLIST_NodeDestroy(resp_chunk_node_current);
        resp_chunk_node_current = NULL;
        node_count--;
    }
    VCPWSC_DBG(("ResetHttpResponseNode:  status: %X", status));
    return status;
}

static void DestroyAndRemoveResponseNode(SYSTEMUTIL_DLIST_ListNode_t response_node)
{
    VCPWSC_HTTP_RESPONSE_NODE *http_response_node = NULL;

    http_response_node = SYSTEMUTIL_DLIST_NodeGet(response_node);
    if (http_response_node != NULL)
    {
        /*Destroy the chunk list*/
        SYSTEMUTIL_DLIST_Destroy(http_response_node->chunk_list);

        /*Destroy the request node*/
        VCPWSC_FREE(http_response_node);
    }

    SYSTEMUTIL_DLIST_Remove(f_vcpwsc_http_response_list,response_node);
    /*Destroy the created request node*/
    SYSTEMUTIL_DLIST_NodeDestroy(response_node);
}

VCPWSC_API_STATUS VCPWSC_HTTPDataReceived(PL_VCPWSC_TASK_MSG *msg)
{
    VCPWSC_API_STATUS status = VCPWSC_API_STATUS_NOT_OK;
    SYSTEM_STATUS sys_status = SYSTEM_STATUS_NOT_OK;
    SYSTEMUTIL_DLIST_ListNode_t resp_node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    SYSTEMUTIL_DLIST_ListNode_t chunk_node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    bool list_full = TRUE;
    VCPWSC_HTTP_RESPONSE_NODE *http_response_node = NULL;
    VCPWSC_HTTP_RESPONSE_CHUNK *http_response_chunk = NULL;
    VCPWSC_SESSION *vcpwsc_session = NULL;
    VCPWSC_HTTP_RESPONSE *http_response = NULL;

    if((NULL == msg) || (NULL == msg->payload))
    {
        VCPWSC_DBG(("VCPWSC_HTTPDataReceived: invalid msg"));
        return VCPWSC_API_STATUS_INVALID_PARAMETER;
    }

    http_response = (VCPWSC_HTTP_RESPONSE *)msg->payload;

    status = VCPWSC_SessionGetObjByHttpHandle(http_response->http_session_hdl, &vcpwsc_session);
    if ((status != VCPWSC_API_STATUS_OK) || (TRUE == vcpwsc_session->cancel_requested))
    {
        /*Aborting response as session not found */
        VCPWSC_FREE(http_response->response_buffer);
        /*Free the payload memory*/
        VCPWSC_FREE(msg->payload);
        status = VCPWSC_API_STATUS_OK;
        VCPWSC_DBG(("VCPWSC_HTTPDataReceived: Invalid session / cancel requested. status: %d for http_session_hdl[%x] ",    \
                     status, http_response->http_session_hdl));
        return status;
    }

    /* If the node with "httpResponse->http_session_hdl" already exists, append the response buffer */
    resp_node = SYSTEMUTIL_DLIST_Find(f_vcpwsc_http_response_list, http_response->http_session_hdl, ResponseListCompareHttpSessionHdl);
    if (resp_node != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
    {
        VCPWSC_DBG(("VCPWSC_HTTPDataReceived: HTTP Response node matched. Session Handle: 0x%x",
                                                                            http_response->http_session_hdl));
        /* first get the response node */
        http_response_node = (VCPWSC_HTTP_RESPONSE_NODE *)SYSTEMUTIL_DLIST_NodeGet(resp_node);
        if (http_response_node != NULL)
        {
            /* check if the chunked link list is full */
            sys_status = SYSTEMUTIL_DLIST_IsFull(http_response_node->chunk_list, &list_full);
            if (SYSTEM_STATUS_IS_OK(sys_status)&&(list_full == false))
            {
                VCPWSC_DBG(("VCPWSC_HTTPDataReceived: HTTP Response node chunk list is not full"));
                http_response_chunk = (VCPWSC_HTTP_RESPONSE_CHUNK *)VCPWSC_MALLOC(sizeof(VCPWSC_HTTP_RESPONSE_CHUNK));
                if (http_response_chunk == NULL)
                {
                    ResetHttpResponseNode(http_response_node);
                }
            }
        }

        if ((http_response_chunk != NULL) && (http_response_node != NULL))
        {
            VCPWSC_DBG(("VCPWSC_HTTPDataReceived: HTTP Response buffer size:%u, pointer: 0x%x",
                                                                                http_response->buffer_size,http_response->response_buffer));
            http_response_chunk->buffer_size = http_response->buffer_size;
            http_response_chunk->response_buffer = http_response->response_buffer;

            sys_status = SYSTEMUTIL_DLIST_NodeCreate(&chunk_node, VCPWSC_GetSysUtilContext(), http_response_chunk);
            if (SYSTEM_STATUS_IS_OK(sys_status))
            {
                sys_status = SYSTEMUTIL_DLIST_Append(http_response_node->chunk_list, chunk_node);
                if (!SYSTEM_STATUS_IS_OK(sys_status))
                {
                    SYSTEMUTIL_DLIST_NodeDestroy(chunk_node);
                }
                else
                {
                    status = VCPWSC_API_STATUS_OK;
                    http_response_node->total_response_size += http_response_chunk->buffer_size;
                    VCPWSC_DBG(("VCPWSC_HTTPDataReceived: HTTP Response added to chunk list. Total Response size %u",
                                                                                        http_response_node->total_response_size));
                }
            }

            if (!SYSTEM_STATUS_IS_OK(sys_status))
            {
                VCPWSC_FREE(http_response_chunk);
            }
        }
        else
        {
            VCPWSC_FREE(http_response->response_buffer);
            DestroyAndRemoveResponseNode(resp_node);
        }
    }
    else
    {
        /*Response node not found in the response list, so delete the message payload buffer*/
        VCPWSC_FREE(http_response->response_buffer);
    }

    /*Free the payload memory*/
    VCPWSC_FREE(msg->payload);
    return status;
}


VCPWSC_API_STATUS VCPWSC_CreateRequestURL(VCPWSC_API_HANDLE request_handle, UBYTE *request_url)
{
    VCPWSC_URL_DATA url_data = {0};
    VCPWSC_SESSION *vcpwsc_session = NULL;
    VCPWSC_API_STATUS status = VCPWSC_API_STATUS_NOT_OK;

    url_data.vcpws_server_address = VCPWSC_GetServerUrl();

    status = VCPWSC_SessionGetObjByReqHandle(request_handle, &vcpwsc_session);
    if (status == VCPWSC_API_STATUS_OK)
    {
        url_data.stb_catalog_id = vcpwsc_session->request_info.stb_catalog_id;
        url_data.stb_region_id = vcpwsc_session->request_info.stb_region_id;
        url_data.stb_id = vcpwsc_session->request_info.stb_id;
        if(EOK != memcpy_s((void*)&url_data.language[0],
                           (rsize_t)VCPWSC_LANGUAGE_CODE_LEN,
                           (const void*)&vcpwsc_session->request_info.language[0],
                           (rsize_t)VCPWSC_LANGUAGE_CODE_LEN))
        {
            VCPWSC_DBG(("VCPWSC_CreateRequestURL: memcpy_s() failed"));
            return VCPWSC_API_STATUS_NOT_OK;
        }
        url_data.voice_command_text = (UBYTE *)HTTP_API_Escape((const char*)vcpwsc_session->request_info.voice_command_text,
                                                                strnlen_s((const char*)vcpwsc_session->request_info.voice_command_text, VOICE_COMMAND_TEXT_MAX_LEN));
        url_data.api_version_id = VCPWSC_GetApiVersionString(vcpwsc_session->request_info.api_version_id);

        VCPWSC_CREATE_REQUEST_URL(request_url, (&url_data));
        HTTP_API_Free((char*)url_data.voice_command_text);
    }
    return status;
}


static void CreateHeaderList(HTTP_API_Slist_t **header_list)
{
    UBYTE header_idx = 0;
    char *http_headers[] = {"Accept:"VCPWSC_DESIRED_RESPONSE_FORMAT,
                            "FlowCtxt:<STBID>-<YYYYMMDDHHMMSS>",/* TBD */
                            "User-Agent:"VCPWSC_USER_AGENT};

    UBYTE num_headers = sizeof(http_headers)/sizeof(http_headers[0]);

    VCPWSC_DBG(("CreateHeaderList: num_headers: %d ",num_headers));

    while (header_idx < num_headers)
    {
        *header_list = HTTP_API_SlistAppend(*header_list,http_headers[header_idx]);
        header_idx++;
    }
}

static void AppendHostNameHeader(HTTP_API_Slist_t **header_list)
{
    UBYTE *host_name_string = NULL;

    if(g_vcpwsc_configurations.host_name[0] != '\0')
    {
        host_name_string = VCPWSC_MALLOC(VCPWSC_HOST_SERVER_START_STRING_LENGTH+VCPWSC_MAX_CONFIG_HOSTNAME_LENGTH+1);
        if (host_name_string != NULL)
        {
            snprintf(host_name_string,VCPWSC_HOST_SERVER_START_STRING_LENGTH+VCPWSC_MAX_CONFIG_HOSTNAME_LENGTH+1,
                     "%s%s",VCPWSC_HOST_SERVER_START_STRING,g_vcpwsc_configurations.host_name);
            VCPWSC_DBG(("AppendHostNameHeader: Host Name: \"%s\" ",host_name_string));
            *header_list = HTTP_API_SlistAppend(*header_list,(const char*)host_name_string);
            VCPWSC_FREE(host_name_string);
        }
    }
}

static size_t VCPWSC_HttpWriteCB(const char *buffer, size_t size, size_t nitems, void *outstream)
{
    SYSTEM_STATUS sys_status = SYSTEM_STATUS_NOT_OK;
    size_t bytes  = 0U;
    VCPWSC_HTTP_RESPONSE *http_response = NULL;
    UBYTE *http_response_buffer = NULL;
    VCPWSC_API_STATUS status = VCPWSC_API_STATUS_NOT_OK;
    PL_VCPWSC_TASK_MSG msg;

    bytes = size * nitems;
    if ((bytes > 0) && (buffer != NULL))
    {
        http_response_buffer = VCPWSC_MALLOC(bytes);
        http_response = VCPWSC_MALLOC(sizeof(VCPWSC_HTTP_RESPONSE));
        if ((http_response_buffer != NULL) && (http_response != NULL))
        {
            /*Copy the data received from the passed buffer*/
            if(EOK != memcpy_s((void*)http_response_buffer,(rsize_t)bytes,(const void*)buffer,(rsize_t)bytes))
            {
                VCPWSC_DBG(("VCPWSC_HttpWriteCB: memcpy_s() failed"));
            }
            http_response->http_session_hdl = (HTTP_API_Handle_t *)outstream;
            http_response->response_buffer = http_response_buffer;
            http_response->buffer_size = (uint32_t)bytes;

            VCPWSC_DBG(("VCPWSC_HttpWriteCB: HTTP Response buffer size:%u, pointer: 0x%x",
                                               http_response->buffer_size, http_response_buffer));
            status = VCPWSC_API_STATUS_OK;
        }
        else
        {
            if (http_response_buffer != NULL)
            {
                VCPWSC_FREE(http_response_buffer);
            }
            if (http_response != NULL)
            {
                VCPWSC_FREE(http_response);
            }   bytes = 0;
        }
    }

    if (status == VCPWSC_API_STATUS_OK)
    {
        msg.event = VCPWSC_EV_HTTP_WRITE_CB;
        msg.payload = http_response;
        sys_status = VCPWSC_PostEvent(&msg);
        if(!SYSTEM_STATUS_IS_OK(sys_status))
        {
            VCPWSC_DBG(("VCPWSC_HttpWriteCB: VCPWSC_PostEvent() failed, sys_status: %d", sys_status));
            VCPWSC_FREE(http_response);
        }
    }
    return bytes;
}


static void VCPWSC_HttpAsyncNotificationCB(HTTP_API_Handle_t *session_handle,
                                           HTTP_API_ASYNC_Event_t event,
                                           SYSTEM_STATUS status,
                                           void *user_data)
{
    SYSTEM_STATUS sys_status = SYSTEM_STATUS_NOT_OK;
    PL_VCPWSC_TASK_MSG msg;
    VCPWSC_HTTP_ASYNC_RESPONSE *async_response = NULL;

    msg.payload = VCPWSC_MALLOC(sizeof(VCPWSC_HTTP_ASYNC_RESPONSE));

    if (msg.payload != NULL)
    {
        memset_s(msg.payload,(rsize_t)sizeof(VCPWSC_HTTP_ASYNC_RESPONSE),0,(rsize_t)sizeof(VCPWSC_HTTP_ASYNC_RESPONSE));

        async_response = (VCPWSC_HTTP_ASYNC_RESPONSE *)msg.payload;

        async_response->http_session_hdl = session_handle;
        async_response->http_event = event;
        async_response->http_status = status;
        async_response->request_handle = (VCPWSC_API_HANDLE)user_data;
        msg.event = VCPWSC_EV_HTTP_ASYNC_RESP_CB;
        sys_status = VCPWSC_PostEvent(&msg);
        if(!SYSTEM_STATUS_IS_OK(sys_status))
        {
            VCPWSC_DBG(("VCPWSC_HttpAsyncNotificationCB: VCPWSC_PostEvent() failed, sys_status: %d", sys_status));
            VCPWSC_FREE(msg.payload);
        }
    }
}

static VCPWSC_API_STATUS AggregateResponseBuffer(VCPWSC_HTTP_RESPONSE_NODE *response_node_data, UBYTE **response_buffer)
{
    VCPWSC_API_STATUS status = VCPWSC_API_STATUS_NOT_OK;
    SYSTEM_STATUS sys_status = SYSTEM_STATUS_NOT_OK;
    SYSTEMUTIL_DLIST_Count_t node_idx = 0U;
    SYSTEMUTIL_DLIST_Count_t num_nodes = 0U;
    SYSTEMUTIL_DLIST_ListNode_t resp_chunk_node_current = NULL;
    VCPWSC_HTTP_RESPONSE_CHUNK *response_chunk = NULL;
    ULONG offset = 0U;

    sys_status = SYSTEMUTIL_DLIST_Count(response_node_data->chunk_list, &num_nodes);
    if (!SYSTEM_STATUS_IS_OK(sys_status) || (num_nodes == 0))
    {
        /*No data in response nodes*/
        VCPWSC_DBG(("AggregateResponseBuffer: No data in response nodes"));
        return status;
    }

    VCPWSC_DBG(("AggregateResponseBuffer: Total chunk count: %d", num_nodes));

    /*Allocate memory for response buffer*/
    *response_buffer = (UBYTE *)VCPWSC_MALLOC(response_node_data->total_response_size + 1U);
    if (*response_buffer == NULL)
    {
        VCPWSC_DBG(("AggregateResponseBuffer: Response buffer memory allocation failed"));
        return status;
    }

    VCPWSC_DBG(("AggregateResponseBuffer: Response buffer allocated, Pointer: 0x%x",*response_buffer));

    resp_chunk_node_current = SYSTEMUTIL_DLIST_First(response_node_data->chunk_list);

    for (node_idx = 0; (node_idx < num_nodes) && (resp_chunk_node_current != NULL); node_idx++)
    {
        response_chunk = (VCPWSC_HTTP_RESPONSE_CHUNK *)SYSTEMUTIL_DLIST_NodeGet(resp_chunk_node_current);
        if (response_chunk != NULL)
        {
            if(EOK != memcpy_s((void*)&((*response_buffer)[offset]),         \
                               (rsize_t)response_chunk->buffer_size,         \
                               (const void*)response_chunk->response_buffer, \
                               (rsize_t)response_chunk->buffer_size))
            {
                VCPWSC_DBG(("AggregateResponseBuffer: memcpy_s() failed"));
            }
            VCPWSC_FREE(response_chunk->response_buffer);
            response_chunk->response_buffer = NULL;
            offset += response_chunk->buffer_size;
            VCPWSC_DBG(("AggregateResponseBuffer: Copied chunk %d to buffer. Write offset: %u", node_idx, offset));
        }
        resp_chunk_node_current = SYSTEMUTIL_DLIST_Next(response_node_data->chunk_list, resp_chunk_node_current);
    }

    if (offset != response_node_data->total_response_size)
    {
        VCPWSC_DBG(( "AggregateResponseBuffer: Entire response is not copied to response buffer"));
        VCPWSC_FREE(*response_buffer);
        *response_buffer = NULL;
    }
    else
    {
        VCPWSC_DBG(( "AggregateResponseBuffer: Entire response is copied to response buffer"));
        /* We've copied the exact number of bytes, add a null at the end */
        (*response_buffer)[offset] = 0;
        status = VCPWSC_API_STATUS_OK;
    }
    return status;
}

VCPWSC_API_STATUS VCPWSC_HTTPAsyncCallback(PL_VCPWSC_TASK_MSG *msg)
{
    VCPWSC_API_STATUS status = VCPWSC_API_STATUS_NOT_OK;
    VCPWSC_HTTP_ASYNC_RESPONSE  *http_async_response = NULL;
    VCPWSC_HTTP_RESPONSE_NODE   *response_node_data = NULL;
    UBYTE                       *resp_buffer = NULL;
    VCPWSC_SESSION              *vcpwsc_session = NULL;
    SYSTEMUTIL_DLIST_ListNode_t node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    VCPWSC_API_RESPONSE_CB_INFO response_info = {0};
    ULONG                       http_code = 0U;
    BOOLEAN                     notify_client = FALSE;

    if((NULL == msg) || (NULL == msg->payload))
    {
        VCPWSC_DBG(("VCPWSC_HTTPAsyncCallback: invalid msg"));
        return VCPWSC_API_STATUS_INVALID_PARAMETER;
    }

    http_async_response = (VCPWSC_HTTP_ASYNC_RESPONSE *)msg->payload;

    status = VCPWSC_SessionGetObjByHttpHandle(http_async_response->http_session_hdl, &vcpwsc_session);
    if((status != VCPWSC_API_STATUS_OK) || (TRUE == vcpwsc_session->cancel_requested))
    {
        VCPWSC_DBG(("VCPWSC_HTTPDataReceived: Invalid session / cancel requested. status: %d for http_session_hdl[%x] ",    \
                     status, http_async_response->http_session_hdl));
        FreeVcpwscHttpResources(vcpwsc_session);
        /*Free the payload memory*/
        VCPWSC_FREE(msg->payload);
        return status;
    }

    node = SYSTEMUTIL_DLIST_Find(f_vcpwsc_http_response_list, http_async_response->http_session_hdl, ResponseListCompareHttpSessionHdl);
    if (node != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
    {
        VCPWSC_DBG(("VCPWSC_HTTPAsyncCallback: Found the response node in the response list. Session handle: 0x%x",
                                                                             http_async_response->http_session_hdl));
        response_node_data = (VCPWSC_HTTP_RESPONSE_NODE *)SYSTEMUTIL_DLIST_NodeGet(node);
        if (response_node_data != NULL)
        {
            VCPWSC_DBG(("VCPWSC_HTTPAsyncCallback: Async Response event: %d", http_async_response->http_event));

            switch (http_async_response->http_event)
            {
                case HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED:
                {
                    HTTP_API_GetInfo(response_node_data->http_session_hdl,
                                     HTTP_API_INFO_RESPONSE_CODE,
                                     &http_code);
                    VCPWSC_DBG(("VCPWSC_HTTPAsyncCallback: HTTP Response Code: %d "
                            "Total Response Size: %d", http_code,
                            response_node_data->total_response_size));

                    status = AggregateResponseBuffer(response_node_data, &resp_buffer);
                    if (status == VCPWSC_API_STATUS_OK)
                    {
                        response_info.request_handle = vcpwsc_session->request_handle;
                        response_info.response = resp_buffer;
                        response_info.response_len = response_node_data->total_response_size;

                        if(EOK != memcpy_s((void*)response_info.response_language,
                                           (rsize_t)VCPWSC_LANGUAGE_CODE_LEN,
                                           (const void*)vcpwsc_session->request_info.language,
                                           (rsize_t)VCPWSC_LANGUAGE_CODE_LEN))
                        {
                            VCPWSC_DBG(("VCPWSC_HTTPAsyncCallback: memcpy_s() failed"));
                            status = VCPWSC_API_STATUS_NOT_OK;
                        }
                        ConvertHttpErrCodeToVCPWSCStatus(http_code, &response_info);
                        notify_client = TRUE;
                    }
                }
                    break;
                case HTTP_API_ASYNC_EVENT_ERROR:
                {
                    response_info.request_handle = vcpwsc_session->request_handle;
                    response_info.response = NULL;
                    response_info.response_len = 0U;

                    if(EOK != memcpy_s((void*)response_info.response_language,
                                       (rsize_t)VCPWSC_LANGUAGE_CODE_LEN,
                                       (const void*)vcpwsc_session->request_info.language,
                                       (rsize_t)VCPWSC_LANGUAGE_CODE_LEN))
                    {
                        VCPWSC_DBG(("VCPWSC_HTTPAsyncCallback: memcpy_s() failed"));
                        status = VCPWSC_API_STATUS_NOT_OK;
                    }
                    MapHttpStatusToVCPWSCResponseStatus(
                                            http_async_response->http_status,
                                            &response_info);
                    notify_client = TRUE;
                }
                    break;
                default:
                    break;
            }

            if(TRUE == notify_client)
            {
                vcpwsc_session->response_cb(&response_info);
            }

            /* Free vcpwsc http resource */
            FreeVcpwscHttpResources(vcpwsc_session);

            /* Free the response buffer */
            VCPWSC_FREE(resp_buffer);
        }
    }
    VCPWSC_FREE(msg->payload);
    return status;
}

static VCPWSC_API_STATUS VCPWSC_SendRequestToHttp(HTTP_API_Handle_t *http_session_hdl,
                                                  HTTP_API_Slist_t *header_list,
                                                  VCPWSC_API_HANDLE request_handle,
                                                  UBYTE *request_url)
{
    VCPWSC_API_STATUS status = VCPWSC_API_STATUS_NOT_OK;
    UBYTE option_idx = 0;
    UBYTE number_of_options = 0;
    SYSTEM_STATUS sys_status = HTTP_API_E_OK;
    HTTP_OPTION_VALUES get_options [] = {{HTTP_API_OPT_HTTPGET,(void *)1}};
    HTTP_OPTION_VALUES generic_options [] = {   {HTTP_API_OPT_URL,request_url},
                                                {HTTP_API_OPT_HTTP_VERSION,(void *)HTTP_API_VERSION_1_1},
                                                {HTTP_API_OPT_TIMEOUT,(void *)(ULONG)g_vcpwsc_server_address_info.timeout},
                                                {HTTP_API_OPT_WRITEFUNCTION,VCPWSC_HttpWriteCB},
                                                {HTTP_API_OPT_WRITEDATA,http_session_hdl},
                                                {HTTP_API_OPT_SECURITY_MODE, (void *)(HTTP_API_SECURITY_MODE_CLEAR_SCHEME)}
                                            };

    number_of_options = sizeof(get_options)/sizeof(HTTP_OPTION_VALUES);
    for (option_idx = 0 ;option_idx < number_of_options;option_idx++)
    {
        sys_status |= HTTP_API_Setopt(http_session_hdl,
                                      get_options[option_idx].http_option,
                                      get_options[option_idx].option_value);
    }

    if ((header_list != NULL) && (sys_status == HTTP_API_E_OK))
    {
        sys_status |= HTTP_API_Setopt(http_session_hdl,HTTP_API_OPT_HTTPHEADER,header_list);
    }

    if (sys_status == HTTP_API_E_OK)
    {
        VCPWSC_DBG(("VCPWSC_SendRequestToHttp: GET headers set"));
        number_of_options = sizeof(generic_options)/sizeof(HTTP_OPTION_VALUES);
        for(option_idx = 0;option_idx < number_of_options;option_idx++)
        {
            sys_status |= HTTP_API_Setopt(http_session_hdl,
                                          generic_options[option_idx].http_option,
                                          generic_options[option_idx].option_value);
        }
    }

    if (sys_status == HTTP_API_E_OK)
    {
        VCPWSC_DBG(("VCPWSC_SendRequestToHttp","Generic headers set"));
        sys_status = HTTP_API_ASYNC_Perform(f_http_async_queue_hdl,http_session_hdl,VCPWSC_HttpAsyncNotificationCB,(void *)request_handle);
    }
    if (sys_status == HTTP_API_E_OK)
    {
         VCPWSC_DBG(("VCPWSC_SendRequestToHttp: Request sent successfully"));
         status = VCPWSC_API_STATUS_OK;
    }

    VCPWSC_DBG(("VCPWSC_SendRequestToHttp: sys_status: %d status: %d", sys_status, status));

    return status;
}

static SYSTEMUTIL_DLIST_ListNode_t PrepareResponseNode(HTTP_API_Handle_t *session_handle)
{
    VCPWSC_HTTP_RESPONSE_NODE *http_response_node = NULL;
    SYSTEMUTIL_DLIST_ListNode_t node = NULL;
    bool list_full = FALSE;
    SYSTEM_STATUS sys_status = SYSTEM_STATUS_NOT_OK;

    sys_status = SYSTEMUTIL_DLIST_IsFull(f_vcpwsc_http_response_list, &list_full);
    if ((SYSTEM_STATUS_IS_OK(sys_status)) && (list_full == false))
    {
        http_response_node = (VCPWSC_HTTP_RESPONSE_NODE *)VCPWSC_MALLOC(sizeof(VCPWSC_HTTP_RESPONSE_NODE));
    }
    else
    {
        VCPWSC_DBG(("PrepareResponseNode: HTTP response list is full"));
    }

    if (http_response_node != NULL)
    {
        sys_status = SYSTEMUTIL_DLIST_Create(&(http_response_node->chunk_list),VCPWSC_GetSysUtilContext(),SYSTEMUTIL_DLIST_COUNT_T_MAX);
        if (SYSTEM_STATUS_IS_OK(sys_status))
        {
            VCPWSC_DBG(("PrepareResponseNode: Creating HTTP response node"));
            http_response_node->http_session_hdl = session_handle;
            http_response_node->total_response_size = 0U;

            sys_status = SYSTEMUTIL_DLIST_NodeCreate(&node,VCPWSC_GetSysUtilContext(),http_response_node);
            if (SYSTEM_STATUS_IS_OK(sys_status))
            {
                sys_status = SYSTEMUTIL_DLIST_Append(f_vcpwsc_http_response_list,node);
                if (!SYSTEM_STATUS_IS_OK(sys_status))
                {
                    SYSTEMUTIL_DLIST_NodeDestroy(node);
                    SYSTEMUTIL_DLIST_Destroy(http_response_node->chunk_list);
                }
            }
            else
            {
                SYSTEMUTIL_DLIST_Destroy(http_response_node->chunk_list);
            }
        }

        if (!SYSTEM_STATUS_IS_OK(sys_status))
        {
            VCPWSC_FREE(http_response_node);
        }
    }

    if (!SYSTEM_STATUS_IS_OK(sys_status))
    {
        node = NULL;
    }

    return node;
}


VCPWSC_API_STATUS VCPWSC_SendHTTPRequest(VCPWSC_API_HANDLE request_handle)
{
    VCPWSC_API_STATUS status = VCPWSC_API_STATUS_NOT_OK;
    VCPWSC_SESSION *vcpwsc_session = NULL;
    BOOLEAN is_server_addr_available = FALSE;
    HTTP_API_Slist_t *header_list = NULL;
    HTTP_API_Handle_t *session_handle = NULL;
    SYSTEMUTIL_DLIST_ListNode_t response_node = NULL;
    UBYTE request_url[VCPWSC_HTTP_REQUEST_URL_MAX_LEN] = {0};

    /*Check if the VCPWS server address is set*/
    is_server_addr_available = VCPWSC_IsVcpwsServerAddressSet();
    if (is_server_addr_available == FALSE)
    {
        VCPWSC_DBG(("VCPWSC_SendHTTPRequest: VCPWS server address is not set"));
        return status;
    }

    VCPWSC_DBG(("VCPWSC_SendHTTPRequest: VCPWS server address is set"));

    /*Create a session handle for making this request. If this is not assigned then no request can
      be made break from making further requests*/
    session_handle = HTTP_API_SessionCreate();
    if (session_handle == NULL)
    {
        VCPWSC_DBG(("VCPWSC_SendHTTPRequest: HTTP_API_SessionCreate() failed. status: %d", status));
        /*This request cannot be processed. We have to remove the request from the request node as well*/
        return status;
    }

    VCPWSC_DBG(("VCPWSC_SendHTTPRequest: HTTP session created, session handle: 0x%x",session_handle));

    status = VCPWSC_SessionGetObjByReqHandle(request_handle,&vcpwsc_session);
    if (status == VCPWSC_API_STATUS_OK)
    {
        vcpwsc_session->http_handle = session_handle;
    }
    else
    {
        VCPWSC_DBG(("VCPWSC_SendHTTPRequest: Getting requested handle vcpwsc session failed"));
        HTTP_API_SessionDestroy(session_handle);
        return status;
    }

    status = VCPWSC_CreateRequestURL(request_handle, request_url);
    if (status == VCPWSC_API_STATUS_OK)
    {
        response_node = PrepareResponseNode(session_handle);
    }
    if ((status != OK)||(response_node == NULL))
    {
        VCPWSC_DBG(("VCPWSC_SendHTTPRequest: VCPWSC_CreateRequestURL() / PrepareResponseNode() failed. status: %d response_node: 0x%x", status, response_node));
        FreeVcpwscHttpResources(vcpwsc_session);
        return VCPWSC_API_STATUS_NOT_OK;
    }

    VCPWSC_DBG(("VCPWSC_SendHTTPRequest: Sending request to VCPWS, URL: %s",request_url));

    /*Add any header required for requesting this property info*/
    CreateHeaderList(&header_list);
    AppendHostNameHeader(&header_list);
    if (NULL == header_list)
    {
        VCPWSC_DBG(("VCPWSC_SendHTTPRequest: CreateHeaderList() failed"));
        FreeVcpwscHttpResources(vcpwsc_session);
        return VCPWSC_API_STATUS_NOT_OK;
    }

    /* copy the http headerlist to respective vcpwsc session */
    vcpwsc_session->http_header_list = header_list;

    /*Send the HTTP request*/
    status = VCPWSC_SendRequestToHttp(session_handle, header_list, request_handle, request_url);
    if (status != VCPWSC_API_STATUS_OK)
    {
        FreeVcpwscHttpResources(vcpwsc_session);
        VCPWSC_DBG(("VCPWSC_SendHTTPRequest:Send request failed. Remove the HTTP response node from list"));
        DestroyAndRemoveResponseNode(response_node);
    }
    return status;
}

VCPWSC_API_STATUS VCPWSC_CancelHTTPRequest(HTTP_API_Handle_t *http_session_handle)
{
    VCPWSC_API_STATUS status = VCPWSC_API_STATUS_NOT_OK;
    SYSTEM_STATUS sys_status = HTTP_API_E_INTERNAL_ERROR;

    sys_status = HTTP_API_ASYNC_CancelDownload(f_http_async_queue_hdl, http_session_handle);
    VCPWSC_DBG(("VCPWSC_CancelHTTPRequest: HTTP_API_ASYNC_CancelDownload: "
                "sys_status[%x]", sys_status));

    if (SYSTEM_STATUS_IS_OK(sys_status))
    {
        status = VCPWSC_API_STATUS_OK;
    }
    return status;
}


VCPWSC_API_STATUS VCPWSC_DestroyHTTPRequest(HTTP_API_Handle_t *http_session_handle)
{
    VCPWSC_API_STATUS status = VCPWSC_API_STATUS_NOT_OK;
    SYSTEMUTIL_DLIST_ListNode_t node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    VCPWSC_HTTP_RESPONSE_NODE *response_node_data = NULL;
    VCPWSC_SESSION *vcpwsc_session = NULL;

    node = SYSTEMUTIL_DLIST_Find(f_vcpwsc_http_response_list, http_session_handle, ResponseListCompareHttpSessionHdl);
    if (node != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
    {
        response_node_data = (VCPWSC_HTTP_RESPONSE_NODE *)SYSTEMUTIL_DLIST_NodeGet(node);
        if (response_node_data != NULL)
        {
            status = ResetHttpResponseNode(response_node_data);
        }
        DestroyAndRemoveResponseNode(node);
    }

    status |= VCPWSC_SessionGetObjByHttpHandle(http_session_handle,&vcpwsc_session);
    if(VCPWSC_API_STATUS_OK == status)
    {
        vcpwsc_session->http_handle = VCPWSC_SESSION_INVALID_HANDLE;
    }

    return status;
}


static void FreeVcpwscHttpResources(VCPWSC_SESSION *vcpwsc_session)
{
    if(NULL != vcpwsc_session)
    {
        if(NULL != vcpwsc_session->http_header_list)
        {
            HTTP_API_SlistFreeAll(vcpwsc_session->http_header_list);
            vcpwsc_session->http_header_list = NULL;
        }

        if(VCPWSC_SESSION_INVALID_HANDLE != vcpwsc_session->http_handle)
        {
            HTTP_API_SessionDestroy(vcpwsc_session->http_handle);
        }
    }
}

static void MapHttpStatusToVCPWSCResponseStatus(
                                SYSTEM_STATUS               http_status,
                                VCPWSC_API_RESPONSE_CB_INFO *response_info)
{
    switch (http_status)
    {
        case HTTP_API_E_OPERATION_TIMEOUTED:
        {
            response_info->response_status = VCPWSC_API_STATUS_TIMED_OUT;
            response_info->error_id = VCPWSC_API_ERROR_ID_UNDEF;
        }
        break;

        case HTTP_API_E_LOGIN_DENIED:
        case HTTP_API_E_HTTP_RETURNED_ERROR:
        case HTTP_API_E_TOO_MANY_REDIRECTS:
        {
            response_info->response_status = VCPWSC_API_STATUS_SERVER_ERROR;
            response_info->error_id = VCPWSC_API_ERROR_ID_UNDEF;
        }
        break;

        case HTTP_API_E_COULDNT_CONNECT:
        {
            response_info->response_status = VCPWSC_API_STATUS_HTTP_COMM_ERROR;
            response_info->error_id = VCPWSC_API_ERROR_ID_HTTP_COULDNT_CONNECT;
        }
            break;

        case HTTP_API_E_COULDNT_RESOLVE_HOST:
        {
            response_info->response_status = VCPWSC_API_STATUS_HTTP_COMM_ERROR;
            response_info->error_id = VCPWSC_API_ERROR_ID_HTTP_COULDNT_RESOLVE_HOST;
        }
            break;

        case HTTP_API_E_SSL_CONNECT_ERROR:
        case HTTP_API_E_SSL_ENGINE_NOTFOUND:
        case HTTP_API_E_SSL_ENGINE_SETFAILED:
        case HTTP_API_E_SSL_ENGINE_INITFAILED:
        case HTTP_API_E_SSL_SHUTDOWN_FAILED:
        case HTTP_API_E_USE_SSL_FAILED:
        {
            response_info->response_status = VCPWSC_API_STATUS_HTTP_COMM_ERROR;
            response_info->error_id = VCPWSC_API_ERROR_ID_HTTP_SSL_COULDNT_CONNECT;
        }
            break;

        case HTTP_API_E_SSL_CIPHER:
        case HTTP_API_E_SSL_CACERT:
        case HTTP_API_E_SSL_CERTPROBLEM:
        case HTTP_API_E_SSL_CACERT_BADFILE:
        case HTTP_API_E_SSL_ISSUER_ERROR:
        case HTTP_API_E_SSL_CRL_BADFILE:
        {
            response_info->response_status = VCPWSC_API_STATUS_HTTP_COMM_ERROR;
            response_info->error_id = VCPWSC_API_ERROR_ID_HTTP_SSL_CERTIFICATE_ISSUE;
        }
            break;

        case HTTP_API_E_HTTP_POST_ERROR:
        case HTTP_API_E_UNSUPPORTED_PROTOCOL:
        default:
        {
            response_info->response_status = VCPWSC_API_STATUS_HTTP_COMM_ERROR;
            response_info->error_id = VCPWSC_API_ERROR_ID_UNDEF;
        }
            break;
    }
    VCPWSC_DBG(("MapHttpStatusToVCPWSCResponseStatus: http_status[0x%X] "
            "response_status[%d] error_id[%d]", http_status,
            response_info->response_status, response_info->error_id));
}

static void ConvertHttpErrCodeToVCPWSCStatus(
                                ULONG                       http_code,
                                VCPWSC_API_RESPONSE_CB_INFO *response_info)
{
    if (IS_HTTP_CODE_SUCCESS(http_code))
    {
        response_info->response_status = VCPWSC_API_STATUS_OK;
        response_info->error_id = VCPWSC_API_ERROR_ID_UNDEF;
    }
    else if (IS_HTTP_CODE_CLIENT_ERROR(http_code)
                || IS_HTTP_CODE_SERVER_ERROR(http_code))
    {
        response_info->response_status = VCPWSC_API_STATUS_SERVER_ERROR;
        response_info->error_id = VCPWSC_API_ERROR_ID_GENERAL;
    }
    else
    {
        VCPWSC_DBG(("ConvertHttpErrCodeToVCPWSCStatus: Unrecognized http_code[%d]", http_code));
    }
    VCPWSC_DBG(("ConvertHttpErrCodeToVCPWSCStatus: http_code[%d] "
            "response_status[%d] error_id[%d]", http_code,
            response_info->response_status, response_info->error_id));
}

