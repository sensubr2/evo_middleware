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
*  Task/Module Name  : PPSC
*  File Name         : ppsc_http.c
*  Author            : Abhijit Pal
*  Originated        :
*
*  Description       : Contains the implementations for HTTP communication with
*                      PPS server
*
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -----------------------  --------------------------------
*
******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72 -e607*/
/*Includes*/
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#ifdef PPS_PERFORMANCE_DEBUG
#include <sys/time.h>
#endif

#include "memman.h"
#include "diag_log.h"
#include "systemutil_ctx.h"
#include "systemutil_dlist.h"
#include "systemutil_json.h"
#include "systemtime.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "systemtime.h"
#include "http_api.h"
#include "http_api_async.h"
#include "ppsc_api.h"
#include "ppsc_int.h"
#include "ppsc_task.h"
#include "ppsc_http.h"
#include "ppsc_store.h"
#include "ppsc_init.h"

/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72 +e607*/

/*Defines*/
#define BOOKING_RELATIVE_URL_DATA                 "bookings"                  /* Bookings relative string for add recordings request */
#define REMINDER_RELATIVE_URL_DATA                "reminders"                 /* Reminders relative string for add reminders request */
#define DOWNLOAD_RELATIVE_URL_DATA                "pdl"                       /* PDL download relative string for add download request */
#define XML_RESPONSE_FORMAT_STR                   "xml"                       /* response format string for XML */
#define JSON_RESPONSE_FORMAT_STR                  "json"                      /* response format string for JSON */
#define DESIRED_RESPONSE_FORMAT                   JSON_RESPONSE_FORMAT_STR    /* Required response format string */
#define PPSC_INT_KEEP_PROPERTY_STR                "keep"                      /* Keep property string for PPSC */
#define PPSC_INT_LOCK_PROPERTY_STR                "lock"                      /* Lock property string for PPSC */
#define PPSC_UPDATE_PROPERTY_MAX_STR_LEN          (64U)                       /* Maximum string length for PPSC update property. */
#define PPSC_INT_VIEWED_STR                       "viewed"                    /* Viewed property string for PPSC */
#define PPSC_INT_LAST_POSITION_PROPERTY_STR       "lastposition"              /* Last position property string for PPSC */
#define PPSC_INT_RECURENCE_STR                    "recurrence"                     /* Recurrence string for PPSC */
#define PPSC_INT_RECURENCE_SERIES_EPISODES_STR    PPSC_INT_RECURENCE_STR"/episodes"     /* Recurrence series episodes string for PPSC */
#define PPSC_INT_RECURENCE_SERIES_RECORDINGS_STR  PPSC_INT_RECURENCE_STR"/recordings" /* Recurrence series recordings string for PPSC */
#define PPSC_INT_RECURENCE_SERIES_BOOKINGS_STR    PPSC_INT_RECURENCE_STR"/bookings"     /* Recurrence series bookings string for PPSC */

#define PPSC_INT_DEFAULT_HTTP_TIMEOUT             (60U)                       /* Default HTTP Timeout for PPSC Request */
#define PPSC_SOURCE_TYPE_HEADER_NAME              "Source-Type"               /* Name of Source type header */
#define PPSC_SOURCE_TYPE_HEADER_LEN               64                          /* Length of source type header */
#ifdef PPS_PERFORMANCE_DEBUG
#define MICROSECONDS_IN_SECONDS     (1000000)
#define CONVERT_SEC_TO_MICROSEC(X)  (X * MICROSECONDS_IN_SECONDS)
#endif

/* HTTP header types of PPSC. */
typedef enum _ppsc_http_header_type
{
    PPSC_HTTP_HEADER_ACCEPT,            /* PPSC HTTP header type for Accept header */
    PPSC_HTTP_HEADER_CONTENT_TYPE,      /* PPSC HTTP header type for Content types. */
    PPSC_HTTP_HEADER_EXPECT,            /* PPSC HTTP header type for expect header. */
    PPSC_HTTP_HEADER_SOURCE_TYPE,       /* PPSC HTTP header type for Source type. */
    PPSC_HTTP_HEADER_INVALID,           /* Invalid PPSC HTTP header type. */
    PPSC_HTTP_HEADER_MAX = PPSC_HTTP_HEADER_INVALID /* Maximum value of PPSC HTTP header types. */
}PPSC_HTTP_HEADER_TYPE;

/* HTTP header list of PPSC. */
typedef enum _ppsc_http_header_list
{
    PPSC_HTTP_UNDEF_HEADER_LIST,        /* Undefined PPSC HTTP header list */
    PPSC_HTTP_POST_HEADER_LIST,         /* PPSC HTTP header list for Post method */
    PPSC_HTTP_PUT_HEADER_LIST,          /* PPSC HTTP header list for Put method */
    PPSC_HTTP_DELETE_HEADER_LIST,       /* PPSC HTTP header list for Delete method */
    PPSC_HTTP_GET_HEADER_LIST,          /* PPSC HTTP header list for Get method */
    PPSC_HTTP_MAX_HEADER_LIST           /* Maximum value of PPSC HTTP header list. */
}PPSC_HTTP_HEADER_LIST;

/* HTTP init levels of PPSC. */
typedef enum _http_init_level
{
    HTTP_INIT_LEVEL_NONE,            /* Undefined HTTP init level. */
    HTTP_INIT_LEVEL_API,             /* HTTP init level for API initialization. */
    HTTP_INIT_LEVEL_ASYNC_API        /* HTTP init level for Async API initialization. */
}HTTP_INIT_LEVEL;

/* HTTP Request method of PPSC. */
typedef enum _ppsc_http_request_methood
{
    PPSC_HTTP_REQUEST_METHOD_UNDEF,       /* Undefined PPSC HTTP request method. */
    PPSC_HTTP_REQUEST_METHOD_GET,         /* PPSC request method type for HTTP GET method. */
    PPSC_HTTP_REQUEST_METHOD_POST,        /* PPSC request method type for HTTP PSOT method. */
    PPSC_HTTP_REQUEST_METHOD_PUT,         /* PPSC request method type for HTTP PUT method. */
    PPSC_HTTP_REQUEST_METHOD_DELETE,      /* PPSC request method type for HTTP DELETE method. */
    PPSC_HTTP_REQUEST_METHOD_LAST_VALUE   /* Last value of PPSC HTTP request methods. */
}PPSC_HTTP_REQUEST_METHOD;

/* HTTP Response data types. */
typedef enum _response_data_type
{
    RESPONSE_DATA_TYPE_HEADER,            /* HTTP response data type for header */
    RESPONSE_DATA_TYPE_BODY               /* HTTP response data type for body */
}RESPONSE_DATA_TYPE;

/* HTTP option value pair. */
typedef struct _http_option_values
{
    HTTP_API_Option_t http_option;  /* HTTP option. */
    void *option_value;             /* Value for HTTP option. */
}HTTP_OPTION_VALUES;

/* payload of PPSC HTTP response. */
typedef struct _ppsc_http_response
{
    uint8_t                     *response_buffer;       /* Response data buffer */
    uint32_t                    buffer_size;            /* Response buffer size */
    RESPONSE_DATA_TYPE          resp_type;              /* Response data type. */
    PPSC_API_REQUEST_HANDLE     request_handle;         /* Handle of PPSC request */
}PPSC_HTTP_RESPONSE;

/* PPSC structure for HTTP response chunk. */
typedef struct _ppsc_http_response_chunk_t
{
    uint8_t *response_buffer;            /* Response data buffer */
    uint32_t buffer_size;                /* Response buffer size */
}PPSC_HTTP_RESPONSE_CHUNK;

/* PPSC structure for HTTP response chunk. */
typedef struct
{
    SYSTEMUTIL_DLIST_List_t     resp_body_chunklist;    /* List to hold ppsc_HttoResponseChunk_t nodes */
    uint32_t                    total_resp_body_size;   /* Total size of the response body(sum of all chunks)   */
    SYSTEMUTIL_DLIST_List_t     resp_header_chunklist;  /* List to hold ppsc_HttoResponseChunk_t nodes */
    uint32_t                    total_resp_header_size; /* Total size of the header response (sum of all chunks)   */
    HTTP_API_Handle_t           *http_session_hdl;      /* Used to identify the request */
    PPSC_API_REQUEST_HANDLE     request_handle;         /* Handle of PPSC request */
#ifdef PPS_PERFORMANCE_DEBUG
    struct timeval              req_start_time;
    struct timeval              resp_end_time;
#endif
}PPSC_HTTP_RESPONSE_NODE;

static PPSC_INT_STATUS PPSC_FormUpdateReqUrlStr(char *req_url,uint32_t *p_url_len,
                                                PPSC_API_UPDATE_REQUEST *p_update_req);

static PPSC_INT_STATUS PPSC_FormDeleteReqUrlStr(char *req_url,uint32_t *p_url_len,
                                                PPSC_API_DELETE_REQUEST *p_delete_req);

static PPSC_INT_STATUS PPSC_GetPPSItemUrlstr(PPSC_API_REQUEST_PARAM *req_params,
                                             uint8_t *p_obj_url_str);

static PPSC_INT_STATUS PPSC_GetObjectItemUrl(PPSC_API_REQUEST_PARAM *req_params,
                                             uint32_t num_req_params, uint8_t *p_obj_url_str);

static size_t PPSC_HttpReadCB(char *buffer, size_t size, size_t nitems, void *in_stream);

static int32_t ResponseListCompareRequestHdl(const void *node, const void * handle);

static SYSTEMUTIL_DLIST_ListNode_t PrepareResponseNode(HTTP_API_Handle_t *session_handle,
                                                       PPS_CLIENT_REQUEST_NODE *request_node);

static void CreateHeaderList(void);

static PPSC_HTTP_REQUEST_METHOD GetHttpRequestMethodAndHeader(PPSC_API_REQUEST_TYPE req_type, HTTP_API_Slist_t **header_list);

#ifdef PPS_PERFORMANCE_DEBUG
static unsigned long PPS_PerfDbg_UtilDiffTime( struct timeval *p_resp_end_time, struct timeval *p_req_start_time);
static int PPS_PerfDbg_GetTime(struct timeval *tv);
#endif


#ifdef PPSC_ERROR_MOCK_ENABLED
/* Simulate PPSC error codes. Manually tested by booking */
extern SYSTEM_STATUS
MOCK_HTTP_API_ASYNC_Perform( HTTP_API_ASYNC_Handle_t *queueHandle,
                             HTTP_API_Handle_t *sessionHandle,
                             HTTP_API_ASYNC_NotificationCB_t httpAsyncCB,
                             void *userData,
                             void *httpAsyncWriteCB);
#endif

SYSTEMUTIL_DLIST_List_t g_ppsc_http_response_list;
HTTP_API_ASYNC_Handle_t *g_ppsc_http_async_queue_hdl;

/*externs*/
extern SYSTEMUTIL_CTX_Context g_ppsc_sysutil_context;
extern SYSTEMUTIL_DLIST_List_t g_ppsc_request_list;
extern PPSC_CONFIG_FILE_INFO   g_ppsc_cfg_file_info;

/*Static defines*/
static uint32_t ppsc_http_max_parralel_requests;

static HTTP_API_Slist_t *f_ppsc_header_list[PPSC_HTTP_MAX_HEADER_LIST] = {NULL};

/*This array values are defined in order with the enum 'DUPM_HTTP_HEADER_TYPE' for faster access*/
static char *f_ppsc_post_http_headers[PPSC_HTTP_HEADER_MAX] =
{
    "Accept:application/"DESIRED_RESPONSE_FORMAT,
    "Content-Type:application/"DESIRED_RESPONSE_FORMAT,
    NULL
};

/*This array values are defined in order with the enum 'DUPM_HTTP_HEADER_TYPE' for faster access*/
static char *f_ppsc_delete_http_headers[PPSC_HTTP_HEADER_MAX] =
{
    "Accept:application/"DESIRED_RESPONSE_FORMAT,
    NULL,
    NULL
};

/*This array values are defined in order with the enum 'DUPM_HTTP_HEADER_TYPE' for faster access*/
static char *f_ppsc_get_http_headers[PPSC_HTTP_HEADER_MAX] =
{
    "Accept:application/"DESIRED_RESPONSE_FORMAT,
    NULL,
    NULL
};

/* Libcurl sends the PUT request as two requests, one header, second body. To suppress,
     we use ther "Expect:" header, so that PUT is sent as a single request */
static char *f_ppsc_put_http_headers[PPSC_HTTP_HEADER_MAX] =
{
    NULL,
    "Content-Type:text/plain",
    "Expect:"
};

static char request_url[HTTP_REQUEST_URL_MAX_LEN];

/*******************************************************************************
 *  Function Name : PPSC_InitialiseHTTP
 *  Description   : Initilizes the HTTP component for PPSC
 *
 *  Parameters    : None
 *  Changes       :
 *  Returns       : SYSTEM_STATUS_OK => Success
 *                  SYSTEM_STATUS_NOT_OK => Failure
 ******************************************************************************/
SYSTEM_STATUS PPSC_InitialiseHTTP()
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;
    SYSTEM_STATUS http_status;
    HTTP_INIT_LEVEL http_init_level = HTTP_INIT_LEVEL_NONE;

    PPSC_FN_ENTRY("PPSC_InitialiseHTTP");

    /*Initialize HTTP for sync transfers*/
    http_status = HTTP_API_Init();
    if (http_status == HTTP_API_E_OK)
    {
        http_init_level = HTTP_INIT_LEVEL_API;
        /*Initialize HTTP for async transfer*/
        http_status = HTTP_API_ASYNC_Init();
        if (http_status == HTTP_API_E_OK)
        {
            http_init_level = HTTP_INIT_LEVEL_ASYNC_API;
            g_ppsc_http_async_queue_hdl = HTTP_API_ASYNC_CreateQueue(HTTP_API_ASYNC_THR_PRIORITY_DEFAULT,&ppsc_http_max_parralel_requests);
            status = (g_ppsc_http_async_queue_hdl != NULL)?SYSTEM_STATUS_OK:SYSTEM_STATUS_NOT_OK;
            CreateHeaderList();
        }
    }

    if (status == SYSTEM_STATUS_NOT_OK)
    {
        switch (http_init_level)
        {
            case HTTP_INIT_LEVEL_ASYNC_API:
                HTTP_API_ASYNC_Term();
                /*lint -fallthrough */
            case HTTP_INIT_LEVEL_API:
                HTTP_API_Term();
                /*lint -fallthrough */
            default:
                break;
        }
    }

    PPSC_DBG_INFO(("Init status: %d",http_init_level));
    PPSC_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : ResponseListCompareRequestHdl
 *  Description   : Compares the request handle in the nodes of response list to
 *                  match the reponse received. This function is used internally by
 *                  "SYSTEMUTIL_DLIST_Find" to find the matching response node for
 *                  the request received.
 *
 *  Parameters    : [in] node => Response node
 *                  [in] handle => Request handle
 *
 *  Changes       :
 *  Returns       : '0' => Match found else '1'
 ******************************************************************************/
static int32_t ResponseListCompareRequestHdl(const void *node, const void * handle)
{
    int32_t returnVal = 1;
    PPSC_HTTP_RESPONSE_NODE *lHttpResponseNode      = NULL;

    lHttpResponseNode = (PPSC_HTTP_RESPONSE_NODE *)node;

    if (lHttpResponseNode->request_handle == (PPSC_API_REQUEST_HANDLE)handle)
    {
        returnVal = 0;
    }

    return returnVal;
}

/*******************************************************************************
 *  Function Name : ResetHttpResponseNode
 *  Description   : Frees the resources allocated in the reponse node chunk lists.
 *                  Finds all the chunk nodes, free their buffers and remove the
 *                  chunk nodes.
 *
 *  Parameters    : [in] lResponseNode => Response node
 *
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
static void ResetHttpResponseNode(PPSC_HTTP_RESPONSE_NODE *lResponseNode)
{
    SYSTEMUTIL_DLIST_ListNode_t lRespChunkNodeCurrent = NULL;
    PPSC_HTTP_RESPONSE_CHUNK *lResponseChunk = NULL;
    uint32_t lnodeCount = 0U;

    PPSC_FN_ENTRY("ResetHttpResponseNode");

    SYSTEMUTIL_DLIST_Count(lResponseNode->resp_header_chunklist,&lnodeCount);

    /* Start removing the nodes from the first */
    while((lnodeCount > 0U) && (SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_DLIST_RemoveFirst(lResponseNode->resp_header_chunklist,&lRespChunkNodeCurrent)))
    {
        /* Get the chunk node pointer from the removed node */
        if ((NULL == lRespChunkNodeCurrent) ||
            (NULL == (lResponseChunk=(PPSC_HTTP_RESPONSE_CHUNK *)SYSTEMUTIL_DLIST_NodeGet(lRespChunkNodeCurrent))))
        {
            continue;
        }

        /* We would have already freed this buffer in AggregateResponseBuffer().
         * But for other use cases, free the buffer here.*/
        if (NULL != lResponseChunk->response_buffer)
        {
            PPSC_FREE(lResponseChunk->response_buffer);
        }

        PPSC_FREE(lResponseChunk);

        (void)SYSTEMUTIL_DLIST_NodeDestroy(lRespChunkNodeCurrent);
        lRespChunkNodeCurrent = NULL;
        lnodeCount--;
    }

    SYSTEMUTIL_DLIST_Count(lResponseNode->resp_body_chunklist,&lnodeCount);

    /* Start removing the nodes from the first */
    while((lnodeCount > 0U) && (SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_DLIST_RemoveFirst(lResponseNode->resp_body_chunklist,&lRespChunkNodeCurrent)))
    {
        /* Get the chunk node pointer from the removed node */
        if ((NULL == lRespChunkNodeCurrent) ||
            (NULL == (lResponseChunk=(PPSC_HTTP_RESPONSE_CHUNK *)SYSTEMUTIL_DLIST_NodeGet(lRespChunkNodeCurrent))))
        {
            continue;
        }

        /* We would have already freed this buffer in AggregateResponseBuffer().
         * But for other use cases, free the buffer here.*/
        if (NULL != lResponseChunk->response_buffer)
        {
            PPSC_FREE(lResponseChunk->response_buffer);
        }

        PPSC_FREE(lResponseChunk);

        (void)SYSTEMUTIL_DLIST_NodeDestroy(lRespChunkNodeCurrent);
        lRespChunkNodeCurrent = NULL;
        lnodeCount--;
    }
}

/*******************************************************************************
 *  Function Name : DestroyAndRemoveResponseNode
 *  Description   : Destroyes the response node and all it's internal lists and
 *                  removes the node from the reponse list
 *
 *  Parameters    : [in] response_node => Response node
 *
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
static void DestroyAndRemoveResponseNode(SYSTEMUTIL_DLIST_ListNode_t response_node)
{
    PPSC_HTTP_RESPONSE_NODE *lHttpResponseNode = NULL;

    PPSC_FN_ENTRY("DestroyAndRemoveResponseNode");

    lHttpResponseNode = SYSTEMUTIL_DLIST_NodeGet(response_node);
    if (lHttpResponseNode != NULL)
    {
        /*Destroy the Chunklists*/
        SYSTEMUTIL_DLIST_Destroy(lHttpResponseNode->resp_header_chunklist);
        SYSTEMUTIL_DLIST_Destroy(lHttpResponseNode->resp_body_chunklist);

        /*Destroy the request node*/
        PPSC_FREE(lHttpResponseNode);
    }

    SYSTEMUTIL_DLIST_Remove(g_ppsc_http_response_list,response_node);
    /*Destroy the created request node*/
    SYSTEMUTIL_DLIST_NodeDestroy(response_node);
}

/*******************************************************************************
 *  Function Name : FormRequestURL
 *  Description   : Forms the URL required to process the request. This function
 *                  is common for URL creation of all the properties
 *
 *  Parameters    : [in] request_node => Request node. All the values required for
 *                                       creating the URL are taken from this.
 *
 *  Changes       :
 *  Returns       : PPSC_INT_STATUS_OK => URL created successfully
 *                  PPSC_INT_STATUS_NOT_OK => URL not created
 ******************************************************************************/
static PPSC_INT_STATUS FormRequestURL(PPS_CLIENT_REQUEST_NODE *request_node)
{
    PPSC_INT_STATUS status = PPSC_INT_STATUS_NOT_OK;
    uint32_t url_len = HTTP_REQUEST_URL_MAX_LEN;
    char *url = request_url;
    PPSC_CONFIG_STORE_DATA store_data = {0};

    PPSC_FN_ENTRY("FormRequestURL");

    memset(url, 0x0, HTTP_REQUEST_URL_MAX_LEN);

    store_data.config_data_type = PPSC_PPS_SERVER_ROOT_ADDR;
    store_data.config_data.pps_server_root_addr = NULL;

    PPSC_GetPPSStoreData(&store_data);

    if (store_data.config_data.pps_server_root_addr != NULL)
    {
        switch (request_node->req_params.request_type)
        {
            case PPSC_API_REQUEST_TYPE_ADD_BOOKING:
            {
                status = PPSC_INT_STATUS_OK;
                switch (request_node->req_params.request.booking_request->booking_info.booking_type)
                {
                    case PPSC_API_BOOKING_TYPE_RECORDING:
                        url_len = snprintf(url,HTTP_REQUEST_URL_MAX_LEN,"%s%s",
                                   store_data.config_data.pps_server_root_addr,BOOKING_RELATIVE_URL_DATA);
                        break;
                    case PPSC_API_BOOKING_TYPE_REMINDER:
                        url_len = snprintf(url,HTTP_REQUEST_URL_MAX_LEN,"%s%s",
                                   store_data.config_data.pps_server_root_addr,REMINDER_RELATIVE_URL_DATA);
                        break;
                    case PPSC_API_BOOKING_TYPE_DOWNLOAD:
                        url_len = snprintf(url,HTTP_REQUEST_URL_MAX_LEN,"%s%s",
                                   store_data.config_data.pps_server_root_addr,DOWNLOAD_RELATIVE_URL_DATA);
                        break;
                    default:
                        status = PPSC_INT_STATUS_OK;
                        break;
                }
            }
            break;

            case PPSC_API_REQUEST_TYPE_UPDATE_PLANNER_ITEM:
            {
                status = PPSC_FormUpdateReqUrlStr(url, &url_len, request_node->req_params.request.update_request);
            }
            break;

            case PPSC_API_REQUEST_TYPE_DELETE_PLANNER_ITEM:
            {
                status = PPSC_FormDeleteReqUrlStr(url, &url_len, request_node->req_params.request.delete_request);
            }
            break;

            case PPSC_API_REQUEST_TYPE_QUERY_PLANNER_ITEMS:
            case PPSC_API_REQUEST_TYPE_GET_PERSONAL_CATALOG_ITEM:
            case PPSC_API_REQUEST_TYPE_GET_PVRS:
            {
                url_len = 0U;
                status = PPSC_GenerateRequestURL(url,&url_len,request_node->req_params);
            }
            break;

            default:
                break;
        }

        if (PPSC_INT_STATUS_OK == status)
        {
            if (url_len < HTTP_REQUEST_URL_MAX_LEN)
            {
                PPSC_DBG_INFO(("Request URL created"));
            }
            else
            {
                PPSC_DBG_ERROR(("URL length %u exceeds the max allowed length %u",url_len,HTTP_REQUEST_URL_MAX_LEN));
            }
        }
        else
        {
            PPSC_DBG_ERROR(("Failed to frame url - status 0x%x",status));
        }
    }
    else
    {
        PPSC_DBG_INFO(("PPS Server root address is not set. Can't create the request URL"));
    }

    PPSC_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : CreateHeaderList
 *  Description   : Creates a list of HTTP headers based on the http methoods
 *                  to process the request
 *
 *  Parameters    : none
 *
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
static void CreateHeaderList(void)
{
    char                   source_type_hdr[PPSC_SOURCE_TYPE_HEADER_LEN+1] = {0};
    PPSC_HTTP_HEADER_TYPE  header[] = {PPSC_HTTP_HEADER_ACCEPT,
                                       PPSC_HTTP_HEADER_CONTENT_TYPE,
                                       PPSC_HTTP_HEADER_EXPECT,
                                       PPSC_HTTP_HEADER_SOURCE_TYPE,
                                       PPSC_HTTP_HEADER_INVALID};
    PPSC_INT_STATUS        int_status = PPSC_INT_STATUS_OK;
    char                   **http_headers = NULL;
    PPSC_HTTP_HEADER_LIST  header_list_type = PPSC_HTTP_UNDEF_HEADER_LIST+1;
    uint8_t                header_idx = 0;

    PPSC_FN_ENTRY("CreateHeaderList");

    snprintf(source_type_hdr, PPSC_SOURCE_TYPE_HEADER_LEN,
                PPSC_SOURCE_TYPE_HEADER_NAME":%s", (char *)&(g_ppsc_cfg_file_info.source_type[0]));

    for ( ; header_list_type < PPSC_HTTP_MAX_HEADER_LIST; header_list_type++)
    {
        int_status = PPSC_INT_STATUS_OK;

        switch (header_list_type)
        {
            case PPSC_HTTP_POST_HEADER_LIST:
            {
                http_headers = f_ppsc_post_http_headers;
            }
            break;

            case PPSC_HTTP_PUT_HEADER_LIST:
            {
                http_headers = f_ppsc_put_http_headers;
            }
            break;

            case PPSC_HTTP_DELETE_HEADER_LIST:
            {
                http_headers = f_ppsc_delete_http_headers;
            }
            break;

            case PPSC_HTTP_GET_HEADER_LIST:
            {
                http_headers = f_ppsc_get_http_headers;
            }
            break;

            default:
                int_status = PPSC_INT_STATUS_NOT_OK;
            break;
        }

        if (PPSC_INT_STATUS_OK == int_status)
        {
            header_idx = 0;

            while (header[header_idx] != PPSC_HTTP_HEADER_INVALID)
            {
                /* Source type header is used in PPS for identifying request device.
                   Source type for STBs with SI from Broadcast(DVB event reference based) should use 'evo' and 
                   Source type for STBs using SI from CMDC(content id & instance id based) should use 'uhe'. */
                if (header[header_idx] == PPSC_HTTP_HEADER_SOURCE_TYPE)
                {
                    f_ppsc_header_list[header_list_type] = HTTP_API_SlistAppend(f_ppsc_header_list[header_list_type],
                                                                                (char *)&source_type_hdr[0]);
                }
                else if (NULL != http_headers[header[header_idx]])
                {
                    f_ppsc_header_list[header_list_type] = HTTP_API_SlistAppend(f_ppsc_header_list[header_list_type],
                                                                                http_headers[header[header_idx]]);
                }

                header_idx++;
            }
        }
    }

    PPSC_FN_EXIT(0U);
}

/*******************************************************************************
 *  Function Name : FreeHeaderList
 *  Description   : Frees header list created
 *
 *  Parameters    : none
 *
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
void FreeHeaderList(void)
{
    PPSC_HTTP_HEADER_LIST   header_list_type = PPSC_HTTP_UNDEF_HEADER_LIST+1;

    for ( ; header_list_type < PPSC_HTTP_MAX_HEADER_LIST; header_list_type++)
    {
        if (NULL != f_ppsc_header_list[header_list_type])
        {
            HTTP_API_SlistFreeAll(f_ppsc_header_list[header_list_type]);
            f_ppsc_header_list[header_list_type] = NULL;
        }
    }
}

/*******************************************************************************
 *  Function Name : PPSC_HttpReadCB
 *  Description   : Callback called by the HTTP library to store request data
 *                  requested by PPS server
 *
 *  Parameters    : [in] buffer => Buffer requiring the input
 *                  [in] size => Size(in bytes) of each item in buffer
 *                  [in] nitems => Number of items in the buffer.
 *                  [in] in_stream=> User argument passed while making the request
 *
 *  Changes       :
 *  Returns       : The number of bytes filled in the buffer
 ******************************************************************************/
static size_t PPSC_HttpReadCB(char *buffer, size_t size, size_t nitems, void *in_stream)
{
    SYSTEMUTIL_DLIST_ListNode_t node;
    PPS_CLIENT_REQUEST_NODE *request_node = NULL;
    PPSC_API_REQUEST_HANDLE request_handle = (PPSC_API_REQUEST_HANDLE)in_stream;
    size_t bytes = 0U;

    PPSC_FN_ENTRY("PPSC_HttpReadCB");

    PPSC_DBG_INFO(("buffer 0x%x size %lu nitems %lu in_stream 0x%x", buffer, size, nitems, in_stream));

    PPSC_RequestMutexLock();

    if (NULL != (node = IsValidRequestHandle(request_handle)))
    {
        request_node = SYSTEMUTIL_DLIST_NodeGet(node);

        if ((NULL != request_node) && (NULL != request_node->request_body))
        {
            if (!request_node->body_read_complete)
            {
                bytes = strlen((char *)request_node->request_body);
                memcpy((void *)buffer, (void *)request_node->request_body, bytes);
                request_node->body_read_complete = true;
            }
        }
        else
        {
            PPSC_DBG_ERROR(("Failed to get node 0x%x data 0x%x", node, request_node));
        }
    }
    else
    {

        PPSC_DBG_ERROR(("invalid req hdl 0x%x", request_handle));
    }

    PPSC_RequestMutexUnlock();

    PPSC_FN_EXIT(bytes);
    return bytes;
}

/*******************************************************************************
 *  Function Name : PPSC_HttpWriteCB
 *  Description   : Callback called by the HTTP library to store response data
 *                  received from PPS server
 *
 *  Parameters    : [in] buffer => Buffer containing the response
 *                  [in] size => Size(in bytes) of each item in buffer
 *                  [in] nitems => Number of items in the buffer.
 *                  [in] outstream => User argument passed while making the request
 *
 *  Changes       :
 *  Returns       : The number of bytes from the buffer which is processed
 ******************************************************************************/
static size_t PPSC_HttpWriteCB(const char *buffer, size_t size, size_t nitems, void *outstream)
{
    size_t bytes  = 0U;
    PPSC_HTTP_RESPONSE *http_response = NULL;
    uint8_t *http_response_buffer = NULL;
    PPSC_INT_STATUS status = PPSC_INT_STATUS_NOT_OK;
    SYSTEM_STATUS sys_status;
    PL_PPSC_TASK_MSG msg;

    PPSC_FN_ENTRY("PPSC_HttpWriteCB");

    bytes = size * nitems;
    if ((bytes > 0)&&(buffer != NULL))
    {
        http_response_buffer = PPSC_MALLOC(bytes);

        if (http_response_buffer != NULL)
        {
            /*Copy the data received from the passed buffer*/
            memcpy(http_response_buffer,buffer,bytes);

            http_response = (PPSC_HTTP_RESPONSE *)PPSC_MALLOC(sizeof(PPSC_HTTP_RESPONSE));
            if (http_response != NULL)
            {
                http_response->request_handle = (PPSC_API_REQUEST_HANDLE)outstream;
                http_response->response_buffer = http_response_buffer;
                http_response->resp_type = RESPONSE_DATA_TYPE_BODY;
                http_response->buffer_size = (uint32_t)(bytes);

                PPSC_DBG_INFO(("HTTP Response buffer size:%u, pointer: %#X",
                                                            http_response->buffer_size,http_response_buffer));
                status = PPSC_INT_STATUS_OK;
            }
            else
            {
                PPSC_FREE(http_response_buffer);
                http_response_buffer = NULL;
                bytes = 0;
                PPSC_DBG_ERROR(("Memory allocation failed for http_response"));
            }
        }
        else
        {
            bytes = 0;
            PPSC_DBG_ERROR(("HTTP Response buffer memory allocation failed, size:%u",bytes));
        }
    }

    if (status == PPSC_INT_STATUS_OK)
    {
        msg.event = PPSC_EV_HTTP_WRITE_CB;
        msg.payload = &http_response;
        msg.payload_size = sizeof(http_response);

        sys_status = PPSC_PostEvent(&msg);
        if (!SYSTEM_STATUS_IS_OK(sys_status))
        {
            PPSC_FREE(http_response);
            PPSC_FREE(http_response_buffer);
            bytes = 0;
            PPSC_DBG_FATAL(("Posting to PPSC task failed"));
        }
        else
        {
            PPSC_DBG_INFO(("Posting to PPSC task success"));
        }
    }

    PPSC_FN_EXIT(bytes);
    return bytes;
}

/*******************************************************************************
 *  Function Name : PPSC_HttpHeaderCB
 *  Description   : Callback called by the HTTP library to store header data
 *                  received from PPS server
 *
 *  Parameters    : [in] buffer => Buffer containing the response
 *                  [in] size => Size(in bytes) of each item in buffer
 *                  [in] nitems => Number of items in the buffer.
 *                  [in] outstream => User argument passed while making the request
 *
 *  Changes       :
 *  Returns       : The number of bytes from the buffer which is processed
 ******************************************************************************/
static size_t PPSC_HttpHeaderCB(const char *buffer, size_t size, size_t nitems, void *outstream)
{
    size_t bytes  = 0U;
    PPSC_HTTP_RESPONSE *http_response = NULL;
    uint8_t *http_response_buffer = NULL;
    PPSC_INT_STATUS status = PPSC_INT_STATUS_NOT_OK;
    SYSTEM_STATUS sys_status;
    PL_PPSC_TASK_MSG msg;
    uint8_t delimiter_length = 0;

    PPSC_FN_ENTRY("PPSC_HttpHeaderCB");

    bytes = size * nitems;
    if ((bytes > 0)&&(buffer != NULL))
    {
        if (!strncmp(buffer, LOCATION_HEADER_NAME, strlen(LOCATION_HEADER_NAME)))
        {
            delimiter_length = strlen("\n");
            http_response_buffer = PPSC_MALLOC(bytes + delimiter_length);
            if (http_response_buffer != NULL)
            {
                /*Copy the data received from the passed buffer*/
                memcpy(http_response_buffer,buffer,bytes);
                memcpy(&http_response_buffer[bytes],"\n",delimiter_length);

                http_response = (PPSC_HTTP_RESPONSE *)PPSC_MALLOC(sizeof(PPSC_HTTP_RESPONSE));
                if (http_response != NULL)
                {
                    http_response->request_handle = (PPSC_API_REQUEST_HANDLE)outstream;
                    http_response->response_buffer = http_response_buffer;
                    http_response->resp_type = RESPONSE_DATA_TYPE_HEADER;
                    http_response->buffer_size = (uint32_t)(bytes + delimiter_length);

                    PPSC_DBG_INFO(("HTTP Response buffer size:%u, pointer: %#X",
                                                                http_response->buffer_size,http_response_buffer));
                    status = PPSC_INT_STATUS_OK;
                }
                else
                {
                    PPSC_FREE(http_response_buffer);
                    http_response_buffer = NULL;
                    bytes = 0;
                    PPSC_DBG_ERROR(("Memory allocation failed for http_response"));
                }
            }
            else
            {
                bytes = 0;
                PPSC_DBG_ERROR(("HTTP Response buffer memory allocation failed, size:%u",bytes + delimiter_length));
            }
        }
    }

    if (status == PPSC_INT_STATUS_OK)
    {
        msg.event = PPSC_EV_HTTP_WRITE_CB;
        msg.payload = &http_response;
        msg.payload_size = sizeof(http_response);

        sys_status = PPSC_PostEvent(&msg);
        if (!SYSTEM_STATUS_IS_OK(sys_status))
        {
            PPSC_FREE(http_response);
            PPSC_FREE(http_response_buffer);
            bytes = 0;
            PPSC_DBG_FATAL(("Posting to PPSC task failed"));
        }
        else
        {
            PPSC_DBG_INFO(("Posting to PPSC task success"));
        }
    }

    PPSC_FN_EXIT(bytes);
    return bytes;
}

/*******************************************************************************
 *  Function Name : PPSC_HTTPDataReceived
 *  Description   : Called in PPS Task context to store response data in the response
 *                  nodes chunk lists
 *
 *  Parameters    : [in] payload => Payload containing the response data
 *
 *  Changes       :
 *  Returns       : PPSC_INT_STATUS_OK => Success else PPSC_INT_STATUS_NOT_OK
 ******************************************************************************/
PPSC_INT_STATUS PPSC_HTTPDataReceived(void *payload)
{
    PPSC_INT_STATUS status = PPSC_INT_STATUS_NOT_OK;
    SYSTEM_STATUS sys_status = SYSTEM_STATUS_NOT_OK;
    SYSTEMUTIL_DLIST_ListNode_t lRespNode = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    SYSTEMUTIL_DLIST_ListNode_t lChunkNode = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    SYSTEMUTIL_DLIST_List_t response_list = SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;
    uint32_t *response_list_size = NULL;
    bool listFull = true;
    PPSC_HTTP_RESPONSE *httpResponse = (PPSC_HTTP_RESPONSE *)payload;
    PPSC_HTTP_RESPONSE_NODE *lHttpResponseNode = NULL;
    PPSC_HTTP_RESPONSE_CHUNK *lHttpResponseChunk = NULL;
    SYSTEMUTIL_DLIST_ListNode_t node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    PPS_CLIENT_REQUEST_NODE *request_node;
    PPSC_REQUEST_STATE req_state = PPSC_REQUEST_STATE_IDLE;

    PPSC_FN_ENTRY("PPSC_HTTPDataReceived");

    /* If the node with "httpResponse->request_handle" already exists, append the response buffer */
    lRespNode = SYSTEMUTIL_DLIST_Find(g_ppsc_http_response_list,
                                      (const void *)httpResponse->request_handle,
                                      ResponseListCompareRequestHdl);
    if (lRespNode != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
    {
        /* first get the response node */
        lHttpResponseNode = (PPSC_HTTP_RESPONSE_NODE *)SYSTEMUTIL_DLIST_NodeGet(lRespNode);
        if (lHttpResponseNode != NULL)
        {
            node = SYSTEMUTIL_DLIST_Find(g_ppsc_request_list,(const void *)lHttpResponseNode->request_handle,
                                         PPSC_MatchResponseWithRequestNode);
            if (node != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
            {
                request_node = (PPS_CLIENT_REQUEST_NODE *)SYSTEMUTIL_DLIST_NodeGet(node);
                if (request_node != NULL)
                {
                    req_state = PPSC_GetRequestState(request_node);
                    if (req_state == PPSC_REQUEST_STATE_AWAITING_RESP)
                    {
                        if (httpResponse->resp_type == RESPONSE_DATA_TYPE_BODY)
                        {
                            PPSC_DBG_INFO(("HTTP Body Response received"));
                            response_list = lHttpResponseNode->resp_body_chunklist;
                            response_list_size = &(lHttpResponseNode->total_resp_body_size);
                        }
                        else
                        {
                            PPSC_DBG_INFO(("HTTP Header Response received"));
                            response_list = lHttpResponseNode->resp_header_chunklist;
                            response_list_size = &(lHttpResponseNode->total_resp_header_size);
                        }

                        /* check if the chunked link list is full */
                        sys_status = SYSTEMUTIL_DLIST_IsFull(response_list, &listFull);
                        if (SYSTEM_STATUS_IS_OK(sys_status)&&(listFull == false))
                        {
                            PPSC_DBG_INFO(("HTTP Response node chunk list is not full"));
                            lHttpResponseChunk = (PPSC_HTTP_RESPONSE_CHUNK *)PPSC_MALLOC(sizeof(PPSC_HTTP_RESPONSE_CHUNK));
                        }

                        if ((lHttpResponseChunk == NULL)||(listFull == true))
                        {
                            PPSC_DBG_ERROR(("Memory allocation failed for response chunk or list is: %d",listFull));
                            ResetHttpResponseNode(lHttpResponseNode);
                        }
                    }
                    else
                    {
                        PPSC_DBG_ERROR(("Not a valid state to process response"));
                    }
                }
            }
            else
            {
                PPSC_DBG_ERROR(("Request node data not found"));
            }
        }
        else
        {
            PPSC_DBG_ERROR(("Reponse node data not found"));
        }

        if ((lHttpResponseChunk != NULL)&&(response_list != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE)&&(response_list_size))
        {
            PPSC_DBG_INFO(("HTTP Response buffer size:%u, pointer: %#X",httpResponse->buffer_size,
                                                                        httpResponse->response_buffer));
            lHttpResponseChunk->buffer_size = httpResponse->buffer_size;
            lHttpResponseChunk->response_buffer = httpResponse->response_buffer;

            sys_status = SYSTEMUTIL_DLIST_NodeCreate(&lChunkNode,g_ppsc_sysutil_context,lHttpResponseChunk);
            if (SYSTEM_STATUS_IS_OK(sys_status))
            {
                sys_status = SYSTEMUTIL_DLIST_Append(response_list,lChunkNode);
                if (!SYSTEM_STATUS_IS_OK(sys_status))
                {
                    SYSTEMUTIL_DLIST_NodeDestroy(lChunkNode);
                }
                else
                {
                    status = PPSC_INT_STATUS_OK;
                    (*response_list_size) += lHttpResponseChunk->buffer_size;
                    PPSC_DBG_INFO(("HTTP Response added to chunk list. Total Response size %u",*response_list_size));
                }
            }

            if (!SYSTEM_STATUS_IS_OK(sys_status))
            {
                PPSC_DBG_ERROR(("Error in appending the chunk node to the chunk list"));
                PPSC_FREE(lHttpResponseChunk);
                PPSC_FREE(httpResponse->response_buffer);
                DestroyAndRemoveResponseNode(lRespNode);
            }
        }
        else
        {
            PPSC_FREE(httpResponse->response_buffer);
            DestroyAndRemoveResponseNode(lRespNode);
        }
    }
    else
    {
        /*Response node not found in the response list, so delete the message payload buffer*/
        PPSC_FREE(httpResponse->response_buffer);
        PPSC_DBG_ERROR(("HTTP Response node didn't match"));
    }

    PPSC_FREE(httpResponse);

    PPSC_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : PPSC_HttpAsyncNotificationCB
 *  Description   : Called by HTTP library on completion of a request processing.
 *                  Invocation of this callback indicates that the complete response/HTTP error
 *                  for a request is received.
 *
 *  Parameters    : [in] sessionHandle => HTTP Session handle
 *                  [in] event => HTTP status event
 *                  [in] status =>
 *                  [in] userData => user data passed while making the request
 *
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
static void PPSC_HttpAsyncNotificationCB(HTTP_API_Handle_t *sessionHandle,HTTP_API_ASYNC_Event_t event,
                                          SYSTEM_STATUS status,void *userData)
{
    PL_PPSC_TASK_MSG msg;
    PPSC_HTTP_ASYNC_RESPONSE *async_response = NULL;

    PPSC_FN_ENTRY("PPSC_HttpAsyncNotificationCB");

    async_response = (PPSC_HTTP_ASYNC_RESPONSE *)PPSC_MALLOC(sizeof(PPSC_HTTP_ASYNC_RESPONSE));
    if (async_response != NULL)
    {
        async_response->http_session_hdl = sessionHandle;
        async_response->event = event;
        async_response->status = status;
        async_response->request_handle = (PPSC_API_REQUEST_HANDLE)userData;

        msg.payload = &async_response;
        msg.payload_size = sizeof(async_response);
        msg.event = PPSC_EV_HTTP_ASYNC_RESP_CB;

        status = PPSC_PostEvent(&msg);
        if (!SYSTEM_STATUS_IS_OK(status))
        {
            PPSC_DBG_ERROR(("Error in posting event to PPSC task"));
            PPSC_FREE(async_response);
        }
    }

    PPSC_FN_EXIT(0U);
}

/*******************************************************************************
 *  Function Name : AggregateResponseBuffer
 *  Description   : Aggregates the response chunks received into one buffer.
 *
 *  Parameters    : [in] resp_chunkList => List containing the reponse chunks
 *                  [in] totalResponseSize => Total response size of all the chunks
 *                  [out]response_buffer => Buffer containing the entire response
 *
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
static void AggregateResponseBuffer(SYSTEMUTIL_DLIST_List_t resp_chunkList,uint32_t totalResponseSize,uint8_t **response_buffer)
{
    SYSTEM_STATUS sys_status;
    SYSTEMUTIL_DLIST_Count_t node_idx = 0U;
    SYSTEMUTIL_DLIST_Count_t lNumNodes = 0U;
    SYSTEMUTIL_DLIST_ListNode_t lRespChunkNodeCurrent = NULL;
    PPSC_HTTP_RESPONSE_CHUNK *lResponseChunk = NULL;
    uint32_t lOffset = 0U;

    PPSC_FN_ENTRY("AggregateResponseBuffer");

    if (totalResponseSize == 0)
    {
        /*Response may not contain any body, so make the status as OK and return*/
        return;
    }

    sys_status = SYSTEMUTIL_DLIST_Count(resp_chunkList, &lNumNodes);
    if (!SYSTEM_STATUS_IS_OK(sys_status) && (lNumNodes == 0))
    {
        /*No data in response nodes*/
        return;
    }

    PPSC_DBG_INFO(("Total chunk count: %d",lNumNodes));
    PPSC_DBG_INFO(("Total response size = %d", totalResponseSize));

    /*Allocate memory for response buffer*/
    /*+1 for NULL character*/
    *response_buffer = (uint8_t *)PPSC_MALLOC(totalResponseSize + 1);
    if (*response_buffer == NULL)
    {
        return;
    }

    PPSC_DBG_INFO(("Response buffer allocated, Pointer: %#X",*response_buffer));

    lRespChunkNodeCurrent = SYSTEMUTIL_DLIST_First(resp_chunkList);

    for (;(node_idx < lNumNodes)&&(lRespChunkNodeCurrent != NULL); node_idx++)
    {
        lResponseChunk = (PPSC_HTTP_RESPONSE_CHUNK *)SYSTEMUTIL_DLIST_NodeGet(lRespChunkNodeCurrent);
        if (lResponseChunk != NULL)
        {
            memcpy(&((*response_buffer)[lOffset]),lResponseChunk->response_buffer,lResponseChunk->buffer_size);
            PPSC_FREE(lResponseChunk->response_buffer);
            lResponseChunk->response_buffer = NULL;
            lOffset += lResponseChunk->buffer_size;
            PPSC_DBG_INFO(("Copied chunk %d to buffer. Write offset: %u",node_idx,lOffset));
        }
        lRespChunkNodeCurrent = SYSTEMUTIL_DLIST_Next(resp_chunkList,lRespChunkNodeCurrent);
    }

    if (lOffset != totalResponseSize)
    {
        PPSC_DBG_INFO(("Entire response is not copied to response buffer"));
        PPSC_FREE(*response_buffer);
        *response_buffer = NULL;
    }
    else
    {
        /* We've copied the exact number of bytes, add a null at the end */
        (*response_buffer)[lOffset] = 0;
        PPSC_DBG_INFO(("Entire response is copied to response buffer"));
        PPSC_DBG_INFO(("[%s]", *response_buffer));
    }

    PPSC_FN_EXIT(0U);
}

/*******************************************************************************
 *  Function Name : PPSC_HTTPAsyncCallback
 *  Description   : Called in PPS Task context to notify end of HTTP request
 *
 *  Parameters    : [in] payload => Payload containig the response status
 *
 *  Changes       :
 *  Returns       : PPSC_INT_STATUS_OK => Success else PPSC_INT_STATUS_NOT_OK
 ******************************************************************************/
PPSC_INT_STATUS PPSC_HTTPAsyncCallback(void *payload)
{
    PPSC_INT_STATUS status = PPSC_INT_STATUS_NOT_OK;
    SYSTEMUTIL_DLIST_ListNode_t node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    PPSC_HTTP_RESPONSE_NODE *response_node_data = NULL;
    PPS_CLIENT_REQUEST_NODE *request_node;
    uint8_t *body_buffer = NULL;
    uint8_t *header_buffer = NULL;
    PPSC_HTTP_ASYNC_RESPONSE *http_async_response = (PPSC_HTTP_ASYNC_RESPONSE *)payload;
    PPSC_REQUEST_STATE req_state = PPSC_REQUEST_STATE_IDLE;

    PPSC_FN_ENTRY("PPSC_HTTPAsyncCallback");

    node = SYSTEMUTIL_DLIST_Find(g_ppsc_http_response_list,
                                 (const void *)http_async_response->request_handle,
                                 ResponseListCompareRequestHdl);
    if (node != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
    {
        PPSC_DBG_INFO(("Found the response node in the response list. request_handle: %#X",
                                                                             http_async_response->request_handle));
        response_node_data = (PPSC_HTTP_RESPONSE_NODE *)SYSTEMUTIL_DLIST_NodeGet(node);
        if (response_node_data != NULL)
        {
#ifdef PPS_PERFORMANCE_DEBUG
            PPS_PerfDbg_GetTime(&(response_node_data->resp_end_time));
            PPSC_DBG_INFO(("Round trip time in usec for PPS Request = [%ld] request_handle: %#X",
                                                            PPS_PerfDbg_UtilDiffTime(&(response_node_data->resp_end_time), &(response_node_data->req_start_time))
                                                            http_async_response->request_handle));
#endif
            /*Find the request node in the request pool to see if the request is still valid*/
            node = SYSTEMUTIL_DLIST_Find(g_ppsc_request_list,(const void *)response_node_data->request_handle,
                                                                                    PPSC_MatchResponseWithRequestNode);
            if (node != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
            {
                request_node = (PPS_CLIENT_REQUEST_NODE *)SYSTEMUTIL_DLIST_NodeGet(node);
                if (request_node != NULL)
                {
                    PPSC_DBG_INFO(("Async Response event: %d",http_async_response->event));
                    switch (http_async_response->event)
                    {
                        case HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED:
                            PPSC_RequestMutexLock();
                            status = PPSC_SetRequestState(request_node,PPSC_REQUEST_STATE_RESP_RECVD);
                            PPSC_RequestMutexUnlock();
                            PPSC_DBG_INFO(("Total Response Size: %d",response_node_data->total_resp_body_size));
                            if (PPSC_INT_STATUS_OK == status)
                            {
                                AggregateResponseBuffer(response_node_data->resp_body_chunklist,
                                                                 response_node_data->total_resp_body_size,&body_buffer);
                                AggregateResponseBuffer(response_node_data->resp_header_chunklist,
                                                                  response_node_data->total_resp_header_size,&header_buffer);
                                status = PPSC_HandleResponse(http_async_response,request_node,&body_buffer,response_node_data->total_resp_body_size,header_buffer);
                            }
                            break;
                        case HTTP_API_ASYNC_EVENT_ERROR:
                            PPSC_RequestMutexLock();
                            status = PPSC_SetRequestState(request_node,PPSC_REQUEST_STATE_RESP_RECVD);
                            PPSC_RequestMutexUnlock();
                            if (PPSC_INT_STATUS_OK == status)
                            {
                                status = PPSC_HandleResponse(http_async_response,request_node,&body_buffer,response_node_data->total_resp_body_size,header_buffer);
                            }
                            break;
                            /*
                                In case of expected HTTP_API_ASYNC_EVENT_DOWNLOAD_CANCELED event, state of PPSC request will be set to
                                PPSC_REQUEST_STATE_AWAITING_DESTROY or PPSC_REQUEST_STATE_AWAITING_CANCEL.Processing of these state is 
                                done after this switch case is exited.This is done so that if HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED 
                                is in PPSC que and HTTP cancel is called, HTTP cancel will be failed.But the state of PPSC would have been changed 
                                to PPSC_REQUEST_STATE_AWAITING_DESTROY or PPSC_REQUEST_STATE_AWAITING_CANCEL.
                            */
                        case HTTP_API_ASYNC_EVENT_DOWNLOAD_CANCELED:
                        default:
                            break;
                    }

                    if (body_buffer)
                    {
                        PPSC_FREE(body_buffer);
                    }

                    if (header_buffer)
                    {
                        PPSC_FREE(header_buffer);
                    }

                    /*Free the HTTP session handle once the action is processed*/
                    if ((NULL != request_node->http_session_handle) &&
                        (request_node->http_session_handle == http_async_response->http_session_hdl))
                    {
                        HTTP_API_SessionDestroy(request_node->http_session_handle);
                        request_node->http_session_handle = NULL;
                        http_async_response->http_session_hdl = NULL;
                        http_async_response->request_handle = PPSC_API_INVALID_REQUEST_HANDLE;
                    }

                    req_state = PPSC_GetRequestState(request_node);
                    if (req_state == PPSC_REQUEST_STATE_AWAITING_DESTROY)
                    {
                        status = PPSC_RemoveRequestAndFreeRequestNode(request_node);
                    }
                    else if (req_state == PPSC_REQUEST_STATE_AWAITING_CANCEL)
                    {
                        PPSC_RequestMutexLock();
                        status = PPSC_SetRequestState(request_node,PPSC_REQUEST_STATE_CANCELLED);
                        PPSC_RequestMutexUnlock();
                    }
                }
            }
        }
        /*Free the HTTP response*/
        PPSC_FreeHTTPResponse(response_node_data->request_handle);
    }

    PPSC_FREE(payload);

    PPSC_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : PPSC_FreeHTTPResponse
 *  Description   : Frees the response node for the passed request handle
 *
 *  Parameters    : [in] request_handle => Request handle
 *
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
void PPSC_FreeHTTPResponse(PPSC_API_REQUEST_HANDLE request_handle)
{
    SYSTEMUTIL_DLIST_ListNode_t node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    PPSC_HTTP_RESPONSE_NODE *response_node_data = NULL;

    PPSC_FN_ENTRY("PPSC_FreeHTTPResponse");

    node = SYSTEMUTIL_DLIST_Find(g_ppsc_http_response_list,
                                 (const void *)request_handle,
                                 ResponseListCompareRequestHdl);
    if (node != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
    {
        response_node_data = (PPSC_HTTP_RESPONSE_NODE *)SYSTEMUTIL_DLIST_NodeGet(node);
        if (response_node_data != NULL)
        {
            ResetHttpResponseNode(response_node_data);
        }
        DestroyAndRemoveResponseNode(node);
    }

    PPSC_FN_EXIT(0U);
}

/*******************************************************************************
 *  Function Name : SendRequestToHttp
 *  Description   : Sends the HTTP request
 *
 *  Parameters    : [in] http_session_hdl => HTTP session handle
 *                  [in] header_list => Header list for the request
 *                  [in] requestMethod => Request HTTP method(POST or GET)
 *                  [in] request_node => Request node containing the request params
 *
 *  Changes       :
 *  Returns       : PPSC_INT_STATUS_OK => Request sent successfully
 *                  PPSC_INT_STATUS_NOT_OK => Request not sent
 ******************************************************************************/
static PPSC_INT_STATUS SendRequestToHttp(HTTP_API_Handle_t *http_session_hdl,HTTP_API_Slist_t *header_list,
                                PPSC_HTTP_REQUEST_METHOD requestMethod,PPS_CLIENT_REQUEST_NODE *request_node)
{
    PPSC_INT_STATUS status = PPSC_INT_STATUS_NOT_OK;
    uint8_t option_idx = 0;
    uint8_t number_of_options = 0;
    SYSTEM_STATUS sys_status = HTTP_API_E_OK;
    PPSC_CONFIG_STORE_DATA config_data = {PPSC_PPS_SERVER_TIMEOUT,{NULL}};

    HTTP_OPTION_VALUES post_options[] = {{HTTP_API_OPT_POST,(void *)1},
                                         {HTTP_API_OPT_POSTFIELDSIZE,(void *)(-1)},
                                         {HTTP_API_OPT_POSTFIELDS,request_node->request_body}};

    HTTP_OPTION_VALUES put_options[] = {{HTTP_API_OPT_UPLOAD,(void *)1},
                                        {HTTP_API_OPT_INFILESIZE, NULL},
                                        {HTTP_API_OPT_READFUNCTION,PPSC_HttpReadCB},
                                        {HTTP_API_OPT_READDATA,(void *)(request_node->request_handle)}};

    HTTP_OPTION_VALUES delete_options[] = {{HTTP_API_OPT_DELETE,(void *)1}};

    HTTP_OPTION_VALUES get_options[] = {{HTTP_API_OPT_HTTPGET,(void *)1}};

    HTTP_OPTION_VALUES generic_options[] =
                                {
                                            {HTTP_API_OPT_URL,request_url},
                                            {HTTP_API_OPT_HTTP_VERSION,(void *)HTTP_API_VERSION_1_1},
                                            {HTTP_API_OPT_TIMEOUT,(void *)PPSC_INT_DEFAULT_HTTP_TIMEOUT},
                                            {HTTP_API_OPT_WRITEFUNCTION,PPSC_HttpWriteCB},
                                            {HTTP_API_OPT_WRITEDATA,(void *)(request_node->request_handle)},
                                            {HTTP_API_OPT_WRITEHEADER,(void *)(request_node->request_handle)},
                                            {HTTP_API_OPT_HEADERFUNCTION, PPSC_HttpHeaderCB},
                                            {HTTP_API_OPT_SECURITY_MODE, (void *)(g_ppsc_cfg_file_info.security_mode)}
                                };
#ifdef PPS_PERFORMANCE_DEBUG
    SYSTEMUTIL_DLIST_ListNode_t resp_node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    PPSC_HTTP_RESPONSE_NODE     *response_node_data = NULL;
#endif

    PPSC_FN_ENTRY("SendRequestToHttp");

    PPSC_GetPPSStoreData(&config_data);

    if (requestMethod == PPSC_HTTP_REQUEST_METHOD_POST)
    {
        number_of_options = sizeof(post_options)/sizeof(HTTP_OPTION_VALUES);
        for (;option_idx < number_of_options;option_idx++)
        {
            sys_status |= HTTP_API_Setopt(http_session_hdl,post_options[option_idx].http_option,post_options[option_idx].option_value);
        }
    }
    else if (requestMethod == PPSC_HTTP_REQUEST_METHOD_PUT)
    {
        put_options[1].option_value = (void *)strlen((char *)request_node->request_body);

        number_of_options = sizeof(put_options)/sizeof(HTTP_OPTION_VALUES);
        for (;option_idx < number_of_options;option_idx++)
        {
            sys_status |= HTTP_API_Setopt(http_session_hdl,put_options[option_idx].http_option,put_options[option_idx].option_value);
        }
    }
    else if (requestMethod == PPSC_HTTP_REQUEST_METHOD_DELETE)
    {
        number_of_options = sizeof(delete_options)/sizeof(HTTP_OPTION_VALUES);
        for (;option_idx < number_of_options;option_idx++)
        {
            sys_status |= HTTP_API_Setopt(http_session_hdl,delete_options[option_idx].http_option,delete_options[option_idx].option_value);
        }
    }
    else if (requestMethod == PPSC_HTTP_REQUEST_METHOD_GET)
    {
        number_of_options = sizeof(get_options)/sizeof(HTTP_OPTION_VALUES);
        for (;option_idx < number_of_options;option_idx++)
        {
            sys_status |= HTTP_API_Setopt(http_session_hdl,get_options[option_idx].http_option,get_options[option_idx].option_value);
        }
    }

    if (header_list != NULL)
    {
        sys_status |= HTTP_API_Setopt(http_session_hdl,HTTP_API_OPT_HTTPHEADER,header_list);
    }

    if (sys_status == HTTP_API_E_OK)
    {
        PPSC_DBG_INFO(("Requst method %lu headers set", requestMethod));
        number_of_options = sizeof(generic_options)/sizeof(HTTP_OPTION_VALUES);
        for (option_idx = 0;option_idx < number_of_options;option_idx++)
        {
            if ((generic_options[option_idx].http_option == HTTP_API_OPT_TIMEOUT) &&
                (0U != config_data.config_data.time_out))
            {
               generic_options[option_idx].option_value = (void *)(uint32_t)config_data.config_data.time_out;
            }
            sys_status |= HTTP_API_Setopt(http_session_hdl,generic_options[option_idx].http_option,generic_options[option_idx].option_value);
        }
    }

#ifdef PPSC_ERROR_MOCK_ENABLED
    if (sys_status == HTTP_API_E_OK)
    {
        PPSC_DBG_INFO(("Execute Mocked data"));
        sys_status = MOCK_HTTP_API_ASYNC_Perform(g_ppsc_http_async_queue_hdl,http_session_hdl,PPSC_HttpAsyncNotificationCB,
                                                            (void *)(request_node->request_handle),
                                                            PPSC_HttpWriteCB);
    }
#else
    if (sys_status == HTTP_API_E_OK)
    {
        PPSC_DBG_INFO(("Generic headers set"));
#ifdef PPS_PERFORMANCE_DEBUG
        resp_node = SYSTEMUTIL_DLIST_Find(g_ppsc_http_response_list,
                                     (const void *)request_node->request_handle,
                                     ResponseListCompareRequestHdl);
        if (resp_node != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
        {
            response_node_data = (PPSC_HTTP_RESPONSE_NODE *)SYSTEMUTIL_DLIST_NodeGet(resp_node);
            if (response_node_data != NULL)
            {
                PPS_PerfDbg_GetTime(&(response_node_data->req_start_time));
            }
        }
#endif
        sys_status = HTTP_API_ASYNC_Perform(g_ppsc_http_async_queue_hdl,http_session_hdl,PPSC_HttpAsyncNotificationCB,
                                                            (void *)(request_node->request_handle));
    }
#endif /* PPSC_ERROR_MOCK_ENABLED */

    if (sys_status == HTTP_API_E_OK)
    {
         PPSC_DBG_INFO(("Request sent successfully"));
         status = PPSC_INT_STATUS_OK;
    }
    else
    {
         PPSC_DBG_ERROR(("Sending request failed status = 0x%x",sys_status));
    }

    PPSC_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : PrepareResponseNode
 *  Description   : Creates a reponse node in the reponse list. Also creates and
 *                  initialises chunk list for receiving the response
 *
 *  Parameters    : [in] session_handle => HTTP session handle
 *                  [in] request_node => Request node
 *  Changes       :
 *  Returns       : NULL => Request node not created else a valid Request node
 ******************************************************************************/
static SYSTEMUTIL_DLIST_ListNode_t PrepareResponseNode(HTTP_API_Handle_t *session_handle,
                                                       PPS_CLIENT_REQUEST_NODE *request_node)
{
    PPSC_HTTP_RESPONSE_NODE *lHttpResponseNode = NULL;
    SYSTEMUTIL_DLIST_ListNode_t lnode = NULL;
    bool listFull = false;
    SYSTEM_STATUS sys_status = SYSTEM_STATUS_NOT_OK;

    PPSC_FN_ENTRY("PrepareResponseNode");

    sys_status = SYSTEMUTIL_DLIST_IsFull(g_ppsc_http_response_list, &listFull);
    if ((SYSTEM_STATUS_IS_OK(sys_status)) && (listFull == false))
    {
        lHttpResponseNode = (PPSC_HTTP_RESPONSE_NODE *)PPSC_MALLOC(sizeof(PPSC_HTTP_RESPONSE_NODE));
    }
    else
    {
        PPSC_DBG_INFO(("HTTP response list is full"));
    }

    if (lHttpResponseNode != NULL)
    {
        sys_status = SYSTEMUTIL_DLIST_Create(&lHttpResponseNode->resp_body_chunklist,g_ppsc_sysutil_context,SYSTEMUTIL_DLIST_COUNT_T_MAX);
        if (SYSTEM_STATUS_IS_OK(sys_status))
        {
            sys_status = SYSTEMUTIL_DLIST_Create(&lHttpResponseNode->resp_header_chunklist,g_ppsc_sysutil_context,
                                                                        SYSTEMUTIL_DLIST_COUNT_T_MAX);
            if (SYSTEM_STATUS_IS_OK(sys_status))
            {
                PPSC_DBG_INFO(("Creating HTTP response node"));
                lHttpResponseNode->request_handle = request_node->request_handle;
                lHttpResponseNode->http_session_hdl = session_handle;
                lHttpResponseNode->total_resp_body_size = 0u;
                lHttpResponseNode->total_resp_header_size = 0u;

                sys_status = SYSTEMUTIL_DLIST_NodeCreate(&lnode,g_ppsc_sysutil_context,lHttpResponseNode);
                if (SYSTEM_STATUS_IS_OK(sys_status))
                {
                    sys_status = SYSTEMUTIL_DLIST_Append(g_ppsc_http_response_list,lnode);
                    if (!SYSTEM_STATUS_IS_OK(sys_status))
                    {
                        PPSC_DBG_ERROR(("HTTP response node creation failed"));
                        SYSTEMUTIL_DLIST_NodeDestroy(lnode);
                    }
                    else
                    {
                        PPSC_DBG_INFO(("HTTP response node created"));
                    }
                }

                if (!SYSTEM_STATUS_IS_OK(sys_status))
                {
                    SYSTEMUTIL_DLIST_Destroy(lHttpResponseNode->resp_header_chunklist);
                }
            }

            if (!SYSTEM_STATUS_IS_OK(sys_status))
            {
                SYSTEMUTIL_DLIST_Destroy(lHttpResponseNode->resp_body_chunklist);
            }
        }

        if (!SYSTEM_STATUS_IS_OK(sys_status))
        {
            PPSC_FREE(lHttpResponseNode);
        }
    }

    if (!SYSTEM_STATUS_IS_OK(sys_status))
    {
        lnode = NULL;
    }

    PPSC_FN_EXIT(lnode);
    return lnode;
}

/*******************************************************************************
 *  Function Name : GetHttpRequestMethodAndHeader
 *  Description   : Returns the HTTP method to be used for processing a request type
 *                  and also http headers to be used
 *
 *  Parameters    : [in] req_type => Request type
 *                : [out] header_list => header list
 *  Changes       :
 *  Returns       : HTTP method to be used
 ******************************************************************************/
static PPSC_HTTP_REQUEST_METHOD GetHttpRequestMethodAndHeader(PPSC_API_REQUEST_TYPE req_type, HTTP_API_Slist_t **header_list)
{
    PPSC_HTTP_REQUEST_METHOD req_method = PPSC_HTTP_REQUEST_METHOD_UNDEF;

    PPSC_FN_ENTRY("GetHttpRequestMethodAndHeader");

    switch (req_type)
    {
        case PPSC_API_REQUEST_TYPE_ADD_BOOKING:
            req_method = PPSC_HTTP_REQUEST_METHOD_POST;
            *header_list = f_ppsc_header_list[PPSC_HTTP_POST_HEADER_LIST];
            break;

        case PPSC_API_REQUEST_TYPE_UPDATE_PLANNER_ITEM:
            req_method = PPSC_HTTP_REQUEST_METHOD_PUT;
            *header_list = f_ppsc_header_list[PPSC_HTTP_PUT_HEADER_LIST];
        break;

        case PPSC_API_REQUEST_TYPE_DELETE_PLANNER_ITEM:
            req_method = PPSC_HTTP_REQUEST_METHOD_DELETE;
            *header_list = f_ppsc_header_list[PPSC_HTTP_DELETE_HEADER_LIST];
        break;

        case PPSC_API_REQUEST_TYPE_QUERY_PLANNER_ITEMS:
            req_method = PPSC_HTTP_REQUEST_METHOD_GET;
            *header_list = f_ppsc_header_list[PPSC_HTTP_GET_HEADER_LIST];
        break;

        default:
            break;
    }

    PPSC_FN_EXIT(req_method);
    return req_method;
}

/*******************************************************************************
 *  Function Name : PPSC_SendHTTPRequest
 *  Description   : Prepares the required resources for storing the response and
 *                  sends the request.
 *
 *  Parameters    : [in] request_node => Request node
 *
 *  Changes       :
 *  Returns       : PPSC_INT_STATUS_OK => Request sent successfully
 *                  PPSC_INT_STATUS_NOT_OK => Request not sent
 ******************************************************************************/
PPSC_INT_STATUS PPSC_SendHTTPRequest(PPS_CLIENT_REQUEST_NODE *request_node)
{
    PPSC_INT_STATUS              status = PPSC_INT_STATUS_NOT_OK;
    PPSC_API_REQUEST_TYPE        req_type;
    HTTP_API_Handle_t            *session_handle = NULL;
    PPSC_HTTP_REQUEST_METHOD     req_method;
    HTTP_API_Slist_t             *header_list = NULL;
    SYSTEMUTIL_DLIST_ListNode_t  response_node = NULL;
    PPSC_INIT_LEVEL              init_level;

    PPSC_FN_ENTRY("PPSC_SendHTTPRequest");

    init_level = PPSC_GetInitLevel();

    if (PPSC_INIT_LEVEL_DONE == init_level)
    {
        /*Create a session handle for making this request. If this is not assigned then no request can
          be made break from making further requests*/
        session_handle = HTTP_API_SessionCreate();
        if (session_handle == NULL)
        {
            /*This request cannot be processed. We have to remove the request from the request node as well*/
            return status;
        }

        PPSC_DBG_INFO(("HTTP session created, session handle: %#X",session_handle));

        /* Reading Request parameters under mutex protection(sync). */
        PPSC_RequestMutexLock();
        status = FormRequestURL(request_node);
        PPSC_RequestMutexUnlock();

        if (status != PPSC_INT_STATUS_OK)
        {
            HTTP_API_SessionDestroy(session_handle);
            status = PPSC_INT_STATUS_NOT_OK;
            return status;
        }

        PPSC_DBG_INFO(("Preparing response node"));
        response_node = PrepareResponseNode(session_handle, request_node);
        if (response_node == NULL)
        {
            HTTP_API_SessionDestroy(session_handle);
            status = PPSC_INT_STATUS_NOT_OK;
            return status;
        }

        PPSC_DBG_INFO(("Sending request to PPS, URL: %s",request_url));

        req_type = request_node->req_params.request_type;

        /*Get the HTTP method and header list for requesting this property*/
        req_method = GetHttpRequestMethodAndHeader(req_type, &header_list);
        PPSC_DBG_INFO(("req_method: %d",req_method));

        if (header_list != NULL)
        {
            PPSC_DBG_INFO(("Header List for the URL is created"));
        }

        /*Send the HTTP request*/
        status = SendRequestToHttp(session_handle,header_list,req_method,request_node);
        if (status != PPSC_INT_STATUS_OK)
        {
            HTTP_API_SessionDestroy(session_handle);
            PPSC_DBG_INFO(("Send request failed. Remove the HTTP response node from list"));
            DestroyAndRemoveResponseNode(response_node);
        }
        else
        {
            request_node->http_session_handle = session_handle;
        }
    }
    else
    {
        PPSC_DBG_ERROR(("Failed to initialise HTTP init_level is %lu", init_level));
    }

    PPSC_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : PPSC_GetPPSItemUrlstr
 *  Description   : This function will extract PPS item url from the System locator
 *
 *  Parameters    : [in] req_params => Reference to PPSC request params list
 *                  [in] num_req_params => Number of request params
 *                  [in/out] p_obj_url_str => Reference to object url string
 *
 *  Changes       :
 *  Returns       : PPSC_INT_STATUS_OK => Object url extraction is successful
 *                  PPSC_INT_STATUS_NOT_OK => Object url extraction failed
 ******************************************************************************/
static PPSC_INT_STATUS PPSC_GetPPSItemUrlstr(PPSC_API_REQUEST_PARAM *req_params, uint8_t *p_obj_url_str)
{
    PPSC_INT_STATUS status = PPSC_INT_STATUS_NOT_OK;
    uint32_t l_indx = 0U;

    PPSC_FN_ENTRY("PPSC_GetPPSItemUrlstr");

    if (NULL != req_params)
    {
        for (l_indx = 0U; l_indx < req_params->param.content_id_list->num_identifiers; l_indx++)
        {
            PPSC_DBG_INFO(("Identifier[%lu] type 0x%x", l_indx, req_params->param.content_id_list->identifier_list[l_indx].identifier_type));

            if (PPSC_API_CONTENT_IDENTIFIER_TYPE_S_URI == req_params->param.content_id_list->identifier_list[l_indx].identifier_type)
            {
                if (SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_GetStringProperty(req_params->param.content_id_list->identifier_list[l_indx].identifier.locator,
                                                                              SYSTEMLOCATOR_PROPID_S_GENERIC_ID,
                                                                              SYSTEMLOCATOR_MAX_SIZE_GENERIC_ID,
                                                                              p_obj_url_str))
                {
                    PPSC_DBG_ERROR(("Failed to get item URL"));
                }
                else
                {
                    status = PPSC_INT_STATUS_OK;
                }
                break;
            }
        }
    }
    else
    {
        PPSC_DBG_ERROR(("request param is NULL"));
    }

    PPSC_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : PPSC_GetObjectItemUrl
 *  Description   : This function will extract PPS object item url.
 *
 *  Parameters    : [in] req_params => Reference to PPSC request params list
 *                  [in] num_req_params => Number of request params
 *                  [in/out] p_obj_url_str => Reference to object url string
 *
 *  Changes       :
 *  Returns       : PPSC_INT_STATUS_OK => Object url extraction is successful
 *                  PPSC_INT_STATUS_NOT_OK => Object url extraction failed
 ******************************************************************************/
static PPSC_INT_STATUS PPSC_GetObjectItemUrl(PPSC_API_REQUEST_PARAM *req_params, uint32_t num_req_params,
                                             uint8_t  *p_obj_url_str)
{
    PPSC_INT_STATUS status = PPSC_INT_STATUS_NOT_OK;
    uint32_t l_indx = 0U;

    PPSC_FN_ENTRY("PPSC_GetObjectItemUrl");

    if (NULL != req_params)
    {
        for (l_indx = 0U; l_indx < num_req_params; l_indx++)
        {
            if (PPSC_API_REQUEST_PARAM_TYPE_SYSLOC_CONTENT_ID == req_params[l_indx].param_type)
            {
                status = PPSC_GetPPSItemUrlstr(&req_params[l_indx], p_obj_url_str);
                break;
            }
        }
    }
    else
    {
        PPSC_DBG_ERROR(("request param is NULL"));
    }

    PPSC_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : PPSC_FormUpdateReqUrlStr
 *  Description   : This function will frame update request url from provided PPSC
 *                  update request params.
 *
 *  Parameters    : [in/out] req_url => Reference to update request url
 *                  [in] p_url_len => reference to length of url
 *                  [in] p_update_req => Reference to PPSC update request
 *
 *  Changes       :
 *  Returns       : PPSC_INT_STATUS_OK => Url is successfully framed
 *                  PPSC_INT_STATUS_NOT_OK => Url framing failed
 ******************************************************************************/
static PPSC_INT_STATUS PPSC_FormUpdateReqUrlStr(char *req_url,uint32_t *p_url_len,
                                                PPSC_API_UPDATE_REQUEST *p_update_req)
{
    PPSC_INT_STATUS status = PPSC_INT_STATUS_NOT_OK;
    uint8_t obj_url_str[SYSTEMLOCATOR_MAX_SIZE_GENERIC_ID+1] = {0};
    uint8_t *suffix_prop_str = NULL;
    PPSC_CONFIG_STORE_DATA store_data;
    uint32_t l_indx = 0U;

    PPSC_FN_ENTRY("PPSC_FormUpdateReqUrlStr");

    store_data.config_data_type = PPSC_PPS_SERVER_URI;
    store_data.config_data.pps_server_uri = NULL;

    PPSC_GetPPSStoreData(&store_data);

    if ((NULL != p_update_req) &&
        (PPSC_API_UPDATION_TYPE_UPDATE_PROPERTY == p_update_req->update_type) &&
        (NULL != p_update_req->update.update_prop))
    {
        suffix_prop_str = PPSC_MALLOC(PPSC_UPDATE_PROPERTY_MAX_STR_LEN);

        if (NULL != suffix_prop_str)
        {
            memset(suffix_prop_str, 0x0, PPSC_UPDATE_PROPERTY_MAX_STR_LEN);

            for (l_indx = 0U; l_indx < p_update_req->update.update_prop->num_params; l_indx++)
            {
                switch (p_update_req->update.update_prop->update_param[l_indx].param_type)
                {
                    case PPSC_API_REQUEST_PARAM_TYPE_B_KEEP:
                    {
                        memcpy(suffix_prop_str,PPSC_INT_KEEP_PROPERTY_STR, strlen(PPSC_INT_KEEP_PROPERTY_STR));
                    }
                    break;

                    case PPSC_API_REQUEST_PARAM_TYPE_B_LOCK:
                    {
                        memcpy(suffix_prop_str,PPSC_INT_LOCK_PROPERTY_STR, strlen(PPSC_INT_LOCK_PROPERTY_STR));
                    }
                    break;

                    case PPSC_API_REQUEST_PARAM_TYPE_I_LAST_VIEWED_POSITION:
                    {
                        /* TODO: Profile id is required for last play position */
                        (void)snprintf((char *)suffix_prop_str, PPSC_UPDATE_PROPERTY_MAX_STR_LEN, "%s/%s",
                                                    PPSC_INT_VIEWED_STR, PPSC_INT_LAST_POSITION_PROPERTY_STR);
                    }
                    break;

                    case PPSC_API_REQUEST_PARAM_TYPE_SYSLOC_CONTENT_ID:
                    {
                        status = PPSC_GetPPSItemUrlstr(&(p_update_req->update.update_prop->update_param[l_indx]), obj_url_str);
                    }
                    break;

                    default:
                    break;
                }
            }
        }
    }

    if ((PPSC_INT_STATUS_OK == status) && (NULL != suffix_prop_str) &&
        (NULL != store_data.config_data.pps_server_uri))
    {
        *p_url_len = snprintf((char *)req_url, HTTP_REQUEST_URL_MAX_LEN,"%s%s/%s",
                               store_data.config_data.pps_server_uri, obj_url_str, suffix_prop_str);
    }

    if (NULL != suffix_prop_str)
    {
        PPSC_FREE(suffix_prop_str);
    }

    PPSC_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : PPSC_FormDeleteReqUrlStr
 *  Description   : This function will frame Delete request url from provided PPSC
 *                  delete request params.
 *
 *  Parameters    : [in/out] req_url => Reference to update request url
 *                  [in] p_url_len => reference to length of url
 *                  [in] p_delete_req => Reference to PPSC Delete request
 *
 *  Changes       :
 *  Returns       : PPSC_INT_STATUS_OK => Url is successfully framed
 *                  PPSC_INT_STATUS_NOT_OK => Url framing failed
 ******************************************************************************/
static PPSC_INT_STATUS PPSC_FormDeleteReqUrlStr(char *req_url,uint32_t *p_url_len,
                                                PPSC_API_DELETE_REQUEST *p_delete_req)
{
    PPSC_INT_STATUS status = PPSC_INT_STATUS_NOT_OK;
    uint8_t obj_url_str[SYSTEMLOCATOR_MAX_SIZE_GENERIC_ID+1] = {0};
    PPSC_CONFIG_STORE_DATA store_data;
    uint8_t *suffix_prop_str = NULL;
    bool is_suffix_prop_str_set = false;

    PPSC_FN_ENTRY("PPSC_FormDeleteReqUrlStr");

    store_data.config_data_type = PPSC_PPS_SERVER_URI;
    store_data.config_data.pps_server_uri = NULL;

    PPSC_GetPPSStoreData(&store_data);

    if (NULL != p_delete_req)
    {
        status = PPSC_GetObjectItemUrl(p_delete_req->delete_params, p_delete_req->num_params, obj_url_str);

        is_suffix_prop_str_set = true;

        switch (p_delete_req->deletion_type)
        {
            case PPSC_API_DELETION_TYPE_RECURRENCE:
            {
                suffix_prop_str = (uint8_t *)PPSC_INT_RECURENCE_STR;
            }
            break;

            case PPSC_API_DELETION_TYPE_RECURRENCE_SERIES_EPISODES:
            {
                suffix_prop_str = (uint8_t *)PPSC_INT_RECURENCE_SERIES_EPISODES_STR;
            }
            break;

            case PPSC_API_DELETION_TYPE_RECURRENCE_SERIES_RECORDINGS:
            {
                suffix_prop_str = (uint8_t *)PPSC_INT_RECURENCE_SERIES_RECORDINGS_STR;
            }
            break;

            case PPSC_API_DELETION_TYPE_RECURRENCE_SERIES_BOOKINGS:
            {
                suffix_prop_str = (uint8_t *)PPSC_INT_RECURENCE_SERIES_BOOKINGS_STR;
            }
            break;

            case PPSC_API_DELETION_TYPE_ITEM:
            default:
                is_suffix_prop_str_set = false;
            break;
        }
    }

    if ((PPSC_INT_STATUS_OK == status) &&
        (NULL != store_data.config_data.pps_server_uri))
    {
        if (is_suffix_prop_str_set)
        {
            *p_url_len = snprintf(req_url, HTTP_REQUEST_URL_MAX_LEN,"%s%s/%s",
                                   store_data.config_data.pps_server_uri, obj_url_str, suffix_prop_str);
        }
        else
        {
            *p_url_len = snprintf(req_url, HTTP_REQUEST_URL_MAX_LEN,"%s%s",
                                   store_data.config_data.pps_server_uri, obj_url_str);
        }
    }

    PPSC_FN_EXIT(status);
    return status;
}

#ifdef PPS_PERFORMANCE_DEBUG
/******************************************************************************
*  Function Name : PPS_PerfDbg_UtilDiffTime
******************************************************************************/
/*!
*  \brief         This function will Returns difference in microseconds
*
*  \param         [in]p_resp_end_time - End time
*                 [in]p_req_start_time - start time
*
*  \return        Returns difference in microseconds
***************************************************************************/
static unsigned long PPS_PerfDbg_UtilDiffTime( struct timeval *p_resp_end_time, struct timeval *p_req_start_time)
{
    struct timeval tempTimeDiff;

    tempTimeDiff.tv_sec  = p_resp_end_time->tv_sec  - p_req_start_time->tv_sec;
    tempTimeDiff.tv_usec = p_resp_end_time->tv_usec - p_req_start_time->tv_usec;

    while ( tempTimeDiff.tv_usec < 0 )
    {
        tempTimeDiff.tv_usec += MICROSECONDS_IN_SECONDS;
        tempTimeDiff.tv_sec  -= 1;
    }

    return ( CONVERT_SEC_TO_MICROSEC(tempTimeDiff.tv_sec) + tempTimeDiff.tv_usec );
}

/******************************************************************************
*  Function Name : PPS_PerfDbg_GetTime
******************************************************************************/
/*!
*  \brief         This function will gives the number of seconds and microseconds since the Epoch 
*
*  \param         [in]tv - structure timeval to get time
*
*  \return        return 0 for success, or -1 for failure 
***************************************************************************/
static int PPS_PerfDbg_GetTime(struct timeval *tv)
{
    return gettimeofday(tv, NULL);
}
#endif

