/*
   Copyright (c) NDS Limited 2011

   P R O P R I E T A R Y & C O N F I D E N T I A L

   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with NDS Limited.
   Use of this material without an express licence from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
*/

#include <system_common.h>
#include <http_api.h>
#include <http_api_async.h>
#include <memman_api.h>
#include <systemutil_ctx.h>
#include <systemutil_thread.h>
#include <systemitc_api.h>
#include <systemconfig.h>
#include <systemconfig_common.h>
#include <systemlang.h>
#include <string.h>

#include "cmdc_hep_api.h"
#include "cmdc_hep_internal.h"
#include "cmdc_hep_communication.h"
#include "cmdc_hep_client_registration.h"
#include "cmdc_hep_internal.h"
#include "parser_api.h"
#include "cmdc_hep_filter_sort.h"
#include "cmdc_hep_parambag.h"
#include "cmdc_hep_rcm.h"
#include "cmdc_hep_response.h"
#include "cmdc_hep_api_common.h"
#include "cmdc_hep_req_perf.h"


#define CMDC_HEP_CONFIG_FILENAME                    "cmdc_hep.cfg"
#define CMDC_HEP_HTTP_RESPONSE_THREAD_NAME          "CMDC_HEP_HTTP_RESPONSE_THREAD"
#define CMDC_HEP_SERVER_SECTION_NAME                "CMDC_HEP_SERVER"
#define CMDC_HEP_SERVER_NAME_LEN                    100U
#define CMDC_HEP_MAX_HTTP_RESPONSES                 10U
#define CMDC_HEP_MAX_HTTP_RESPONSE_TIMEOUT          90U
#define CMDC_HEP_MAX_HTTP_REQUEST_CONNECT_TIMEOUT   10
#define CMDC_HEP_MAX_HTTP_HOST_HEADER_VALUE_LEN     32U /* including NULL byte */


/* Maximum chunks supported in a chunked encoded message */
#define CMDC_HEP_MAX_HTTP_RESPONSE_CHUNKS       (SYSTEMUTIL_DLIST_COUNT_T_MAX)
#if 0
size_t CMDC_HEP_ReadCB(char *buffer, size_t size, size_t nitems, void *instream);
#endif
/*Error handling:*/
typedef enum
{
        ERR_RESPONSE_CHUNK_NODE_APPEND_FAILED        = 1, /*Append failed,chunk is not able to be appended*/
        ERR_RESPONSE_CHUNK_NODE_CREATE_FAILED        = 2,
        ERR_RESPONSE_CHUNK_NODE_MALLOC_FAILED        = 3,
        ERR_RESPONSE_CHUNK_NODE_NOTHING              = 4,
        ERR_FIRST_CHUNK_RESPONSE_NODE_APPEND_FAILED  = 11,/**/
        ERR_FIRST_CHUNK_RESPONSE_NODE_CREATE_FAILD   = 12,
        ERR_FIRST_CHUNK_CHUNK_NODE_APPEND_FAILED     = 13,
        ERR_FIRST_CHUNK_CHUNK_NODE_CREATE_FAILED     = 14,
        ERR_FIRST_CHUNK_CHUNK_NODE_MALLOC_FAILED     = 15,
        ERR_FIRST_CHUNK_CHUNK_LIST_CREATE_FAILED     = 16,
        ERR_FIRST_CHUNK_RESPONSE_NODE_MALLOC_FAILED  = 17,
        ERR_FIRST_CHUNK_RESPONSE_NODE_CREATE_FAILED  = 18,
        ERR_FIRST_CHUNK_NOTHING                      = 19,
        ERR_UNUSED                                   = -1
}chunkError;

typedef struct
{
    uint8_t             *responseBuffer;
    uint32_t             bufferSize;
}Cmdc_hep_HttpResponseChunk_t;


typedef struct
{
    uint8_t *responseBuffer;
    uint32_t bufferSize;
    HTTP_API_Handle_t *httpSessionHdl;
    CMDC_HEP_API_RequestHandle_t requestHandle;
}CMDC_HEP_HttpResponse_t;

typedef struct
{
    SYSTEMUTIL_DLIST_List_t chunkList;  /* List to hold Cmdc_hep_HttpResponseChunk_t nodes */
    uint32_t totalResponseSize;         /* Total size of the response (sum of all chunks)   */
    HTTP_API_Handle_t   *httpSessionHdl;
}CMDC_HEP_HttpResponseChunkList_t;

void* CMDC_HEP_HttpResponseThread(void* args);
void  CMDC_HEP_HttpAsyncNotificationCB(HTTP_API_Handle_t *sessionHandle,
                                   HTTP_API_ASYNC_Event_t event,
                                   SYSTEM_STATUS status,
                                   void *userData);


size_t CMDC_HEP_HttpWriteCB(const char *buffer, size_t size, size_t nitems, void *outstream);
static SYSTEM_STATUS CMDC_HEP_HttpResponseThreadInit(void);
static SYSTEM_STATUS CMDC_HEP_HttpResponseThreadTerm(void);
SYSTEM_STATUS CMDC_HEP_HttpResponseListCreate(SYSTEMUTIL_DLIST_List_t *httpResponseList);
SYSTEM_STATUS CMDC_HEP_HttpResponseListDestroy(SYSTEMUTIL_DLIST_List_t httpResponseList);
static SYSTEM_STATUS CMDC_HEP_AddHttpResponse(const CMDC_HEP_HttpResponse_t *httpResponse);
static SYSTEM_STATUS CMDC_HEP_HandleHttpResponse(const CMDC_HEP_HttpResponse_t *httpResponse);
static SYSTEM_STATUS CMDC_HEP_GetHttpResponseBuffer(const HTTP_API_Handle_t *httpSessionHdl,
                                                    uint8_t **responseBuffer);

static SYSTEM_STATUS CMDC_HEP_HandleHttpAsync(const CMDC_HEP_HttpAsync_t *httpAsync);
static int32_t CMDC_HEP_ResponseListCompareHttpSessionHdl(const void *node, const void * value);
static SYSTEM_STATUS CMDC_HEP_DeleteHttpResponse(const HTTP_API_Handle_t *httpSessionHdl);
static SYSTEM_STATUS CMDC_HEP_GetHttpTimeoutValue(void);
static SYSTEM_STATUS CMDC_HEP_GetHttpConnectTimeoutValue(void);
static SYSTEM_STATUS CMDC_HEP_GetDefaultHttpHostEntityHeader(void);

static void CMDC_HEP_UpdateHeader(void);
static void CMDC_HEP_ErrorStatusCheck_AddResponseChunk(SYSTEMUTIL_DLIST_ListNode_t lChunkNode,
                                                       Cmdc_hep_HttpResponseChunk_t *lHttpResponseChunk,
                                                       chunkError errorStatus);
static SYSTEM_STATUS CMDC_HEP_HttpResponseChunkListCreate(SYSTEMUTIL_DLIST_List_t *httpResponseChunkList);
static SYSTEM_STATUS CMDC_HEP_AggregateResponseBuffer(const CMDC_HEP_HttpResponseChunkList_t *httpResponseNode, uint8_t **responseBuffer);
static SYSTEM_STATUS CMDC_HEP_ResetHttpResponseNode(const CMDC_HEP_HttpResponseChunkList_t *lResponseNode);

static SYSTEM_STATUS CMDC_HEP_HandleHTTPBufferCleanUp(HTTP_API_Handle_t *httpSessionHdl,
                                                      SYSTEM_STATUS statusToClient);


SYSTEMITC_API_QUEUE                 g_Cmdc_Hep_HttpResponseQueue    = {0};
static SYSTEMUTIL_THR_Thread_t      cmdc_hepItcThreadId             = SYSTEMUTIL_THR_INITIALIZER;
HTTP_API_Handle_t                   *cmdc_hepHttpSessionHdl         = NULL;
HTTP_API_ASYNC_Handle_t             *cmdc_hepHttpQueueHdl           = NULL;
uint32_t                            cmdc_hepMaxHttpParallelRequest  = 0U;
static bool                         g_cmdc_hep_thread_shutdown      = false;
static SYSTEMUTIL_DLIST_List_t      g_httpResponseList         = NULL;
static uint32_t                     g_Cmdc_Hep_HttpResponseTimeout  = CMDC_HEP_MAX_HTTP_RESPONSE_TIMEOUT;
static int32_t                      g_Cmdc_HttpRequestConnectTimeout  = CMDC_HEP_MAX_HTTP_REQUEST_CONNECT_TIMEOUT;
static HTTP_API_Slist_t             *g_cmdc_hepHttpHeader = NULL;
static uint8_t		            g_cmdc_hepHttpHostHeader[CMDC_HEP_MAX_HTTP_HOST_HEADER_VALUE_LEN] = {"Host: "};
SYSTEM_STATUS CMDC_HEP_CommunicationInit(void)
{
    SYSTEM_STATUS status = CMDC_HEP_API_STATUS_FAILED;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_CommunicationInit");

    /* Initialize HTTP */
    if (HTTP_API_Init() != HTTP_API_E_OK)
    {
        CMDC_HEP_LOG_ERROR(("HTTP_API_Init() failed"));
    }
    else if (HTTP_API_ASYNC_Init() != HTTP_API_E_OK)
    {
        CMDC_HEP_LOG_ERROR(("HTTP_API_ASYNC_Init() failed"));
    }
    else if ((cmdc_hepHttpQueueHdl = HTTP_API_ASYNC_CreateQueue(HTTP_API_ASYNC_THR_PRIORITY_DEFAULT, &cmdc_hepMaxHttpParallelRequest)) == NULL)
    {
        CMDC_HEP_LOG_ERROR(("HTTP_API_ASYNC_CreateQueue() failed"));
    }
    else if (CMDC_HEP_HttpResponseListCreate(&g_httpResponseList) != CMDC_HEP_API_STATUS_OK)
    {
        CMDC_HEP_LOG_ERROR(("CMDC_HEP_HttpResponseListCreate() failed"));
    }
    /* Initialize HTTP response thread */
    else if (CMDC_HEP_HttpResponseThreadInit() != CMDC_HEP_API_STATUS_OK)
    {
        CMDC_HEP_LOG_ERROR(("CMDC_HEP_HttpResponseThreadInit() failed"));
    }
    else
    {
        (void)CMDC_HEP_GetHttpTimeoutValue();
        (void)CMDC_HEP_GetHttpConnectTimeoutValue();
        (void)InitParser();
        CMDC_HEP_UpdateHeader();
        CMDC_HEP_LOG_INFO(("Successfully initialized communication: max parallel hhtp download supported %x",cmdc_hepMaxHttpParallelRequest));
        status = CMDC_HEP_API_STATUS_OK;
    }

    CMDC_HEP_FN_EXIT(status);
    return status;
}

static void CMDC_HEP_UpdateHeader(void)
{
    CMDC_HEP_FN_ENTRY("CMDC_HEP_UpdateHeader");

    /* Setting the content type and accept header feilds */
    if(CMDC_HEP_API_STATUS_OK == CMDC_HEP_GetDefaultHttpHostEntityHeader())
    {
        if((g_cmdc_hepHttpHeader = HTTP_API_SlistAppend(g_cmdc_hepHttpHeader,g_cmdc_hepHttpHostHeader)) == NULL)
        {
            CMDC_HEP_LOG_ERROR(("HTTP_API_SlistAppend : Host to header failed"));

        }
    }

    if((g_cmdc_hepHttpHeader = HTTP_API_SlistAppend(g_cmdc_hepHttpHeader,"Content-Type: application/json; charset=UTF-8")) == NULL)
    {
        CMDC_HEP_LOG_ERROR(("HTTP_API_SlistAppend : Content-Type to header failed"));
    }
    else if((g_cmdc_hepHttpHeader = HTTP_API_SlistAppend(g_cmdc_hepHttpHeader,"Accept: application/json")) == NULL)
    {
        CMDC_HEP_LOG_ERROR(("HTTP_API_SlistAppend : Accept: application/json to header failed"));
    }
    else if((g_cmdc_hepHttpHeader = HTTP_API_SlistAppend(g_cmdc_hepHttpHeader,"Accept-Charset: UTF-8")) == NULL)
    {
        CMDC_HEP_LOG_ERROR(("HTTP_API_SlistAppend : Accept-Charset to header failed"));
    }
    else
    {
        CMDC_HEP_LOG_INFO(("HTTP_API_SlistAppend success"));
    }

    CMDC_HEP_FN_EXIT(0);
}

SYSTEM_STATUS CMDC_HEP_CommunicationTerm(void)
{
    SYSTEM_STATUS status = CMDC_HEP_API_STATUS_FAILED;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_CommunicationTerm");


    if(NULL != g_cmdc_hepHttpHeader)
    {
        HTTP_API_SlistFreeAll(g_cmdc_hepHttpHeader);
        g_cmdc_hepHttpHeader = NULL;
    }

    if (CMDC_HEP_HttpResponseListDestroy(g_httpResponseList) != CMDC_HEP_API_STATUS_OK)
    {
        CMDC_HEP_LOG_ERROR(("CMDC_HEP_HttpResponseListDestroy() failed"));
    }
    /* Terminate HTTP response thread */
    else if (CMDC_HEP_HttpResponseThreadTerm() != CMDC_HEP_API_STATUS_OK)
    {
        CMDC_HEP_LOG_ERROR(("CMDC_HEP_HttpResponseThreadTerm() failed"));
    }
    /* Terminate HTTP */
    else if (HTTP_API_ASYNC_DestroyQueue(cmdc_hepHttpQueueHdl) != HTTP_API_E_OK)
    {
        CMDC_HEP_LOG_ERROR(("HTTP_API_ASYNC_DestroyQueue() failed"));
    }
    else if (HTTP_API_ASYNC_Term() != HTTP_API_E_OK)
    {
        CMDC_HEP_LOG_ERROR(("HTTP_API_ASYNC_Term() failed"));
    }
    else if (HTTP_API_Term() != HTTP_API_E_OK)
    {
        CMDC_HEP_LOG_ERROR(("HTTP_API_Term() failed"));
    }
    else
    {
        FreeParser();
        CMDC_HEP_LOG_INFO(("Successfully terminated communication"));
        g_httpResponseList = NULL;
        status = CMDC_HEP_API_STATUS_OK;
    }

    CMDC_HEP_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS CMDC_HEP_HttpResponseThreadInit(void)
{
    SYSTEM_STATUS status = CMDC_HEP_API_STATUS_FAILED;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_HttpResponseThreadInit");
    g_cmdc_hep_thread_shutdown = false;
    /* Create a queue to hold HTTP responses */
    if (SYSTEMITC_API_Init() != SYSTEMITC_OK)
    {
        CMDC_HEP_LOG_ERROR(("SYSTEMITC_Init() failed"));
    }
    else if (SYSTEMITC_API_CreateEventQueue(&g_Cmdc_Hep_HttpResponseQueue) != SYSTEMITC_OK)
    {
        CMDC_HEP_LOG_ERROR(("Failed to create ITC queue"));
    }
    else if (SYSTEMUTIL_THR_Init() != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_HEP_LOG_ERROR(("Failed to initialise SYSTEMUTIL_THR"));
    }
    else if (SYSTEMUTIL_THR_InitThreadParamFromConfigFile(&cmdc_hepItcThreadId,
                                        CMDC_HEP_CONFIG_FILENAME,
                                        CMDC_HEP_HTTP_RESPONSE_THREAD_NAME) != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_HEP_LOG_ERROR(("Failed to initialise thread"));
    }
    else if (SYSTEMUTIL_THR_SetDetachState(&cmdc_hepItcThreadId,
                                           SYSTEMUTIL_THR_STATE_JOINABLE) != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_HEP_LOG_ERROR(("Failed to initialise thread to detatched/joinable state"));
    }
    else if (SYSTEMUTIL_THR_Create(&cmdc_hepItcThreadId, CMDC_HEP_HTTP_RESPONSE_THREAD_NAME,
                                    CMDC_HEP_HttpResponseThread, (void*)NULL,
                                    CMDC_HEP_API_GET_SYS_UTIL_CNTX()) != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_HEP_LOG_ERROR(("Failed to create thread"));
    }
    else
    {
        CMDC_HEP_LOG_INFO(("Successfully created HTTP response thread"));
        status = CMDC_HEP_API_STATUS_OK;
    }

    CMDC_HEP_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS CMDC_HEP_HttpResponseThreadTerm(void)
{
    SYSTEM_STATUS status = CMDC_HEP_API_STATUS_FAILED;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_HttpResponseThreadTerm");

    g_cmdc_hep_thread_shutdown = true;

    /* Post a message in order to terminate the thread */
    (void) SYSTEMITC_API_PostEvent( &g_Cmdc_Hep_HttpResponseQueue,
                                    0U,
                                    NULL,
                                    0U);

    CMDC_HEP_LOG_INFO(("Waiting for thread termination"));

    (void) SYSTEMUTIL_THR_Join(&cmdc_hepItcThreadId, NULL);
    CMDC_HEP_LOG_INFO(("Joined Thread exited successfully"));

    if (SYSTEMUTIL_THR_Term() != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_HEP_LOG_ERROR(("Failed to terminate SYSTEMUTIL_THR "));
    }
    else if (SYSTEMITC_API_DeleteEventQueue(&g_Cmdc_Hep_HttpResponseQueue) != SYSTEMITC_OK)
    {
        CMDC_HEP_LOG_ERROR(("Failed to delete Event Queue"));
    }
    else if (SYSTEMITC_API_Term() != SYSTEMITC_OK)
    {
        CMDC_HEP_LOG_ERROR(("SYSTEMITC_API_Term() failed"));
    }
    else
    {
        CMDC_HEP_LOG_INFO(("Successfully destroyed HTTP response thread"));
        status = CMDC_HEP_API_STATUS_OK;
    }

    CMDC_HEP_FN_EXIT(status);
    return status;
}

void* CMDC_HEP_HttpResponseThread(void* args)
{
    uint8_t                 buf[SYSTEMITC_API_MAX_PAYLOAD_SIZE] = "";
#ifdef ENABLE_LP64_SUPPORT	
    uintptr_t                event                               = 0U;
    size_t                buf_size                            = 0U;
#else
    uint32_t                event                               = 0U;
    uint32_t                buf_size                            = 0U;
#endif
    CMDC_HEP_HttpResponse_t lHttpResponse                       = {0};
    CMDC_HEP_HttpAsync_t    lHttpAsyncNotification;
    CMDC_HEP_API_RequestHandle_t request_handle                 = (CMDC_HEP_API_RequestHandle_t)CMDC_HEP_API_INVALID_HANDLE;
    SYSTEM_STATUS           status                              = SYSTEMITC_OK;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_HttpResponseThread");

    args = args; /* To keep Misra happy */

    while (true != g_cmdc_hep_thread_shutdown)
    {
        /* wait for event */
        status = SYSTEMITC_API_PendEvent(&g_Cmdc_Hep_HttpResponseQueue, SYSTEMITC_API_PEND_FOREVER);

        if (SYSTEMITC_OK == status)
        {
            /* read event */
            buf_size = SYSTEMITC_API_MAX_PAYLOAD_SIZE;

            status = SYSTEMITC_API_ReadEvent(&g_Cmdc_Hep_HttpResponseQueue, &event, buf, &buf_size);

            if (SYSTEMITC_OK == status)
            {
                switch(event)
                {
                    case CMDC_HEP_ITC_HTTP_WRITE_CB:
                    {
                        (void)memcpy(&lHttpResponse, buf, sizeof(CMDC_HEP_HttpResponse_t));
                        if (CMDC_HEP_HandleHttpResponse(&lHttpResponse) != CMDC_HEP_API_STATUS_OK)
                        {
                            CMDC_HEP_LOG_ERROR(("CMDC_HEP_HandleHttpResponse failed"));
                        }
                    }
                    break;
                    
                    case CMDC_HEP_ITC_HTTP_ASYNC_NOTIFICATION_CB:
                    {
                        CMDC_HEP_LOG_INFO(("CMDC_HEP_ITC_HTTP_ASYNC_NOTIFICATION_CB event"));
                        (void)memcpy(&lHttpAsyncNotification, buf, sizeof(CMDC_HEP_HttpAsync_t));
                        if (CMDC_HEP_HandleHttpAsync(&lHttpAsyncNotification) != CMDC_HEP_API_STATUS_OK)
                        {
                            CMDC_HEP_LOG_ERROR(("CMDC_HEP_HandleHttpAsyncV2 failed"));
                        }
                    }
                    break;
                    
                    case CMDC_HEP_ITC_DESTROY_REQUEST_EVENT:
                    {
                        CMDC_HEP_LOG_INFO(("CMDC_HEP_ITC_DESTROY_REQUEST_EVENT event"));
                        (void)memcpy(&request_handle, buf, sizeof(CMDC_HEP_API_RequestHandle_t));
                        CMDC_HEP_RCM_Handle_Request_Destroy(request_handle);
                    }
                    break;
                    
                    default:
                    {
                        CMDC_HEP_LOG_ERROR(("Unkonown event 0x%x", event));
                    }
                    break;
                }
            }
            else
            {
                CMDC_HEP_LOG_ERROR(("ITC_ReadEvent() ERROR 0x%x", status));
            }
        }
    }

    CMDC_HEP_FN_EXIT(status);
    return NULL;
}



void CMDC_HEP_HttpAsyncNotificationCB(HTTP_API_Handle_t *sessionHandle,
                                  HTTP_API_ASYNC_Event_t event,
                                  SYSTEM_STATUS status,
                                  void *userData)
{
    CMDC_HEP_HttpAsync_t lHttpAsync = {HTTP_API_ASYNC_EVENT_UNDEF};

    CMDC_HEP_FN_ENTRY("CMDC_HEP_HttpAsyncNotificationCB");

    CMDC_HEP_LOG_INFO(("HTTP event = %d, status = 0x%x, userData = 0x%x", event, status,userData));

    lHttpAsync.httpSessionHdl   = sessionHandle;
    lHttpAsync.event            = event;
    lHttpAsync.status           = status;
    lHttpAsync.pUserData        = userData;

    if (SYSTEMITC_API_PostEvent(&g_Cmdc_Hep_HttpResponseQueue,
                                CMDC_HEP_ITC_HTTP_ASYNC_NOTIFICATION_CB,
                                (void *)&lHttpAsync,
                                sizeof(CMDC_HEP_HttpAsync_t)) != SYSTEMITC_OK)
    {
        CMDC_HEP_LOG_ERROR(("Failed to post HTTP_ASYNC_NOTIFICATION_CB event"));
    }
    else
    {
        CMDC_HEP_LOG_INFO(("HTTP_ASYNC_NOTIFICATION_CB event posted"));
    }

    CMDC_HEP_FN_EXIT(0);
}

size_t CMDC_HEP_HttpWriteCB(const char *buffer, size_t size, size_t nitems, void *outstream)
{
    size_t                  lBytes                  = 0U;
    uint8_t                 *lHttpResponseBuffer    = NULL;
    CMDC_HEP_HttpResponse_t     lHttpResponse           = {0U};

    CMDC_HEP_FN_ENTRY("CMDC_HEP_HttpWriteCB");

    /*Misra*/
    outstream = outstream;

    lBytes = size * nitems;
    CMDC_HEP_LOG_INFO(("size= %d, nitems = %d, bytes = %d, httpSessionHdl = 0x%x", size, nitems, lBytes, outstream));

    if ((lHttpResponseBuffer = (uint8_t *)CMDC_HEP_MALLOC((uint32_t)lBytes)) == NULL)
    {
        CMDC_HEP_LOG_ERROR(("CMDC_HEP_MALLOC failed; size = %d", lBytes));
    }
    else
    {
        (void)memcpy(lHttpResponseBuffer, buffer, lBytes);

        lHttpResponse.httpSessionHdl    = ((CMDC_HEP_UserData *)outstream)->httpSessionHdl;
        lHttpResponse.requestHandle     = ((CMDC_HEP_UserData *)outstream)->requestHandle;
        lHttpResponse.responseBuffer    = lHttpResponseBuffer;
        lHttpResponse.bufferSize        = (uint32_t)lBytes;

        if (SYSTEMITC_API_PostEvent(&g_Cmdc_Hep_HttpResponseQueue,
                                    CMDC_HEP_ITC_HTTP_WRITE_CB,
                                    (void *)&lHttpResponse,
                                    sizeof(CMDC_HEP_HttpResponse_t)) != SYSTEMITC_OK)
        {
            CMDC_HEP_LOG_ERROR(("Failed to post HTTP_WRITE_CB event"));
        }
        else
        {
            CMDC_HEP_LOG_INFO(("HTTP_WRITE_CB event posted"));
        }
    }

    CMDC_HEP_FN_EXIT(0);
    return lBytes;
}

SYSTEM_STATUS CMDC_HEP_HttpResponseListCreate(SYSTEMUTIL_DLIST_List_t *httpResponseList)
{
    SYSTEM_STATUS status = CMDC_HEP_API_STATUS_FAILED;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_HttpResponseListCreate");

    if (CMDC_HEP_ListCreate(httpResponseList, CMDC_HEP_MAX_HTTP_RESPONSES) != CMDC_HEP_API_STATUS_OK)
    {
        CMDC_HEP_LOG_ERROR(("CMDC_HEP_ListCreate failed"));
    }
    else
    {
        CMDC_HEP_LOG_INFO(("Http response successfully created"));
        status = CMDC_HEP_API_STATUS_OK;
    }

    CMDC_HEP_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS CMDC_HEP_HttpResponseListDestroy(SYSTEMUTIL_DLIST_List_t httpResponseList)
{
    SYSTEM_STATUS status = CMDC_HEP_API_STATUS_FAILED;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_HttpResponseListDestroy");

    if (CMDC_HEP_ListDestroy(httpResponseList) != CMDC_HEP_API_STATUS_OK)
    {
        CMDC_HEP_LOG_ERROR(("CMDC_HEP_ListCreate failed"));
    }
    else
    {
        CMDC_HEP_LOG_INFO(("Http response list successfully destroyed"));
        status = CMDC_HEP_API_STATUS_OK;
    }

    CMDC_HEP_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS CMDC_HEP_HandleHttpResponse(const CMDC_HEP_HttpResponse_t *httpResponse)
{
    SYSTEM_STATUS status = CMDC_HEP_API_STATUS_FAILED;
    CMDC_HEP_Request_Data_Instance *lReqDataInstance = NULL;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_HandleHttpResponse");

    if(CMDC_HEP_API_STATUS_OK == CMDC_HEP_Rcm_GetRequestDataInstanceByHttpHandle(httpResponse->httpSessionHdl,
                                                                                 &lReqDataInstance))
    {
        if(lReqDataInstance->request_handle == httpResponse->requestHandle)
        {
            if(CMDC_HEP_AddHttpResponse(httpResponse) != CMDC_HEP_API_STATUS_OK)
            {
                CMDC_HEP_LOG_ERROR(("CMDC_HEP_AddHttpResponse failed"));
                CMDC_HEP_HandleHTTPBufferCleanUp(httpResponse->httpSessionHdl,
                                                 CMDC_HEP_API_STATUS_FAILED);
            }
            else
            {
                CMDC_HEP_LOG_INFO(("Http response successfully added"));
                status = CMDC_HEP_API_STATUS_OK;
            }
        }
        else
        {
            CMDC_HEP_FREE(httpResponse->responseBuffer);
        }
    }
    else
    {
        CMDC_HEP_FREE(httpResponse->responseBuffer);
    }

    CMDC_HEP_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS CMDC_HEP_HandleHTTPBufferCleanUp(HTTP_API_Handle_t *httpSessionHdl,
                                                      SYSTEM_STATUS statusToClient)
{
    SYSTEM_STATUS retStatus = CMDC_HEP_API_STATUS_FAILED;
    CMDC_HEP_API_RequestHandle_t lReqHdl;
    CMDC_HEP_API_NotifyResponse_t tNotifyResponse = {0};
    CMDC_HEP_Request_Data_Instance *pReqDataInfo = NULL;

    CMDC_HEP_FN_ENTRY("Cmdc_HandleHTTPBufferCleanUp");

    if(CMDC_HEP_API_STATUS_OK == CMDC_HEP_Rcm_GetRequestDataInstanceByHttpHandle(httpSessionHdl,
                                                                                 &pReqDataInfo))
        {
            lReqHdl = pReqDataInfo->request_handle;
            /** Notify client that some error occured while adding HTTP response chunks.
            * Destroy the on-going HTTP-Session, and delete the http response chunks.
            */
            (void)CMDC_HEP_DeleteHttpResponse(httpSessionHdl);

            if(CMDC_HEP_Request_Perfomer_Request_Cancel(lReqHdl) != CMDC_HEP_API_STATUS_OK)
            {
                CMDC_HEP_LOG_WARN(("CMDC_HEP_Request_Perfomer_Request_Cancel failed"));
            }
            pReqDataInfo->httpSessionHdl = NULL;

            tNotifyResponse.user_tag        = pReqDataInfo->req_config_params.user_tag;
            tNotifyResponse.request_handle  = pReqDataInfo->request_handle;
            tNotifyResponse.status          = statusToClient;
            tNotifyResponse.response_type    = pReqDataInfo->req_config_params.req_id;

            pReqDataInfo->req_config_params.callback(&tNotifyResponse);
            CMDC_HEP_LOG_INFO(("Error occured while adding HTTP Responses. Notifying the client"));
        }
    CMDC_HEP_FN_EXIT(retStatus);
    return retStatus;
}

static SYSTEM_STATUS CMDC_HEP_AddHttpResponse(const CMDC_HEP_HttpResponse_t *httpResponse)
{
    SYSTEM_STATUS                            status          = CMDC_HEP_API_STATUS_FAILED;
    SYSTEMUTIL_DLIST_ListNode_t              node            = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    bool                                     listFull        = false;
    CMDC_HEP_HttpResponseChunkList_t         *lHttpResponseNode  = NULL;
    SYSTEMUTIL_DLIST_ListNode_t              lChunkNode = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    Cmdc_hep_HttpResponseChunk_t             *lHttpResponseChunk = NULL;
    chunkError                               errorStatus = ERR_UNUSED;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_AddHttpResponse");

    /* If the node with "httpResponse->httpSessionHdl" already exists, append the response buffer */
    if ((node = SYSTEMUTIL_DLIST_Find(g_httpResponseList, httpResponse->httpSessionHdl, CMDC_HEP_ResponseListCompareHttpSessionHdl))
            != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
    {
        CMDC_HEP_LOG_INFO(("Node of httpSessionHdl 0x%x exists", httpResponse->httpSessionHdl));

        if ((lHttpResponseNode = (CMDC_HEP_HttpResponseChunkList_t *)SYSTEMUTIL_DLIST_NodeGet(node)) == NULL)
        {
            CMDC_HEP_LOG_ERROR(("SYSTEMUTIL_DLIST_NodeGet failed"));
        }
        else if (SYSTEMUTIL_DLIST_IsFull(lHttpResponseNode->chunkList, &listFull) != SYSTEMUTIL_STATUS_OK)
        {
            CMDC_HEP_LOG_ERROR(("SYSTEMUTIL_DLIST_IsFull returns NOT_OK status"));
        }
        else if(listFull == true)
        {
            CMDC_HEP_LOG_ERROR(("response list is full"));
        }
        /* allocate memory for the chunk node */
        else if((lHttpResponseChunk = (Cmdc_hep_HttpResponseChunk_t *)CMDC_HEP_MALLOC(sizeof(Cmdc_hep_HttpResponseChunk_t))) == NULL)
        {
            CMDC_HEP_LOG_ERROR(("CMDC_HEP_MALLOC failed while allocate memory for response chunk"));
        }
        else
        {
            lHttpResponseChunk->bufferSize      = httpResponse->bufferSize;
            lHttpResponseChunk->responseBuffer  = httpResponse->responseBuffer;

            if(SYSTEMUTIL_DLIST_NodeCreate(&lChunkNode, CMDC_HEP_API_GET_SYS_UTIL_CNTX(), lHttpResponseChunk) != SYSTEMUTIL_STATUS_OK)
            {
                CMDC_HEP_LOG_ERROR(("Unable to create the chunk node"));
                errorStatus = ERR_RESPONSE_CHUNK_NODE_CREATE_FAILED;
            }
            else if(SYSTEMUTIL_DLIST_Append(lHttpResponseNode->chunkList, lChunkNode) != SYSTEMUTIL_STATUS_OK)
            {
                CMDC_HEP_LOG_ERROR(("Unable to append the chunk node"));
                errorStatus = ERR_RESPONSE_CHUNK_NODE_APPEND_FAILED;
            }
            else
            {
                /* Now we increment the total response size */
                lHttpResponseNode->totalResponseSize += lHttpResponseChunk->bufferSize;
                CMDC_HEP_LOG_INFO(("chunknode appended succesfully, response size = %u", lHttpResponseNode->totalResponseSize));
                status = CMDC_HEP_API_STATUS_OK;
            }
        }
        CMDC_HEP_ErrorStatusCheck_AddResponseChunk(lChunkNode,lHttpResponseChunk, errorStatus);
    }

     /* Node does not exist. */
     /* Create the node, initialize the chunk linked list and add the first chunk to it */
    else
    {
        if (SYSTEMUTIL_DLIST_IsFull(g_httpResponseList, &listFull) != SYSTEMUTIL_STATUS_OK)
        {
            CMDC_HEP_LOG_ERROR(("SYSTEMUTIL_DLIST_IsFull failed"));
        }
        else if(listFull == true)
        {
            CMDC_HEP_LOG_ERROR(("response list is full"));
        }
        else if(NULL == (lHttpResponseNode = (CMDC_HEP_HttpResponseChunkList_t *)CMDC_HEP_MALLOC(sizeof(CMDC_HEP_HttpResponseChunkList_t))) )
        {
            CMDC_HEP_LOG_ERROR(("CMDC_MALLOC failed while allocating memory for http response node"));
        }
        else if(CMDC_HEP_API_STATUS_OK != CMDC_HEP_HttpResponseChunkListCreate(&(lHttpResponseNode->chunkList)))
        {
            CMDC_HEP_LOG_ERROR(("Unable to create http response chunk list"));
        }
        else
        {
            lHttpResponseNode->httpSessionHdl = httpResponse->httpSessionHdl;
            lHttpResponseNode->totalResponseSize = 0U;

            /* allocate memory for the chunk node */
            if((lHttpResponseChunk = (Cmdc_hep_HttpResponseChunk_t *)CMDC_HEP_MALLOC(sizeof(Cmdc_hep_HttpResponseChunk_t))) == NULL)
            {
                CMDC_HEP_LOG_ERROR(("CMDC_HEP_MALLOC failed while allocate memory for response chunk"));
            }
            else
            {
                lHttpResponseChunk->bufferSize      = httpResponse->bufferSize;
                lHttpResponseChunk->responseBuffer  = httpResponse->responseBuffer;
                if(SYSTEMUTIL_DLIST_NodeCreate(&lChunkNode, CMDC_HEP_API_GET_SYS_UTIL_CNTX(), lHttpResponseChunk) != SYSTEMUTIL_STATUS_OK)
                {
                }
                else if(SYSTEMUTIL_DLIST_Append(lHttpResponseNode->chunkList, lChunkNode) != SYSTEMUTIL_STATUS_OK)
                {
                    CMDC_HEP_LOG_ERROR(("Unable to append chunk node"));
                }
                else
                {
                    /* Now we increment the total response size */
                    /* This will come in handy when aggregating the chunks at the last */
                    lHttpResponseNode->totalResponseSize += lHttpResponseChunk->bufferSize;
                    if(SYSTEMUTIL_DLIST_NodeCreate(&node, CMDC_HEP_API_GET_SYS_UTIL_CNTX(), lHttpResponseNode) != SYSTEMUTIL_STATUS_OK)
                    {
                        CMDC_HEP_LOG_ERROR(("Unable to create response node"));
                    }
                    else if(SYSTEMUTIL_DLIST_Append(g_httpResponseList, node) != SYSTEMUTIL_STATUS_OK)
                    {
                        CMDC_HEP_LOG_ERROR(("Unable to append response node"));
                    }
                    else
                    {
                        status = CMDC_HEP_API_STATUS_OK;
                    }
                }
            }
        }
        CMDC_HEP_ErrorStatusCheck_AddResponseChunk(lChunkNode,
                                                   lHttpResponseChunk,
                                                   errorStatus);
    }
    CMDC_HEP_FN_EXIT(status);
    return status;
}

/*Helper Function AddHttpResponse() for error handling*/
static void CMDC_HEP_ErrorStatusCheck_AddResponseChunk(SYSTEMUTIL_DLIST_ListNode_t lChunkNode,
                                                       Cmdc_hep_HttpResponseChunk_t *lHttpResponseChunk,
                                                       chunkError errorStatus)
{
    switch(errorStatus)
    {
        case ERR_RESPONSE_CHUNK_NODE_APPEND_FAILED:
            (void)SYSTEMUTIL_DLIST_NodeDestroy(lChunkNode);

        /*lint --e{825}*/ /*lint --e{616}*/
        case ERR_RESPONSE_CHUNK_NODE_CREATE_FAILED:
            if (lHttpResponseChunk != NULL)
            {
                CMDC_HEP_FREE(lHttpResponseChunk->responseBuffer);
                CMDC_HEP_FREE(lHttpResponseChunk);
            }
            break;

        default:
            break;
    }
}


static SYSTEM_STATUS CMDC_HEP_HttpResponseChunkListCreate(SYSTEMUTIL_DLIST_List_t *httpResponseChunkList)
{
    SYSTEM_STATUS                   status          = CMDC_HEP_API_STATUS_FAILED;

    CMDC_HEP_FN_ENTRY("Cmdc_HEP_HttpResponseChunkListCreate");

    if(CMDC_HEP_ListCreate(httpResponseChunkList, CMDC_HEP_MAX_HTTP_RESPONSE_CHUNKS) != CMDC_HEP_API_STATUS_OK)
    {
        CMDC_HEP_LOG_ERROR(("CMDC_HEP_ListCreate failed"));
    }
    else
    {
        CMDC_HEP_LOG_INFO(("Http response successfully created"));
        status = CMDC_HEP_API_STATUS_OK;
    }

    CMDC_HEP_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS CMDC_HEP_GetHttpResponseBuffer(const HTTP_API_Handle_t *httpSessionHdl, uint8_t **responseBuffer)
{
    SYSTEM_STATUS                            status          = CMDC_HEP_API_STATUS_FAILED;
    SYSTEMUTIL_DLIST_ListNode_t              node            = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    CMDC_HEP_HttpResponseChunkList_t         *lHttpResponseNode  = NULL;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_GetHttpResponseBuffer");

    if ((node = SYSTEMUTIL_DLIST_Find(g_httpResponseList, httpSessionHdl, CMDC_HEP_ResponseListCompareHttpSessionHdl))
            == SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
    {
        CMDC_HEP_LOG_ERROR(("SYSTEMUTIL_DLIST_Find failed"));
    }
    else
    {
        if((lHttpResponseNode = (CMDC_HEP_HttpResponseChunkList_t *)SYSTEMUTIL_DLIST_NodeGet(node)) == NULL)
        {
            CMDC_HEP_LOG_ERROR(("SYSTEMUTIL_DLIST_NodeGet failed"));
        }
        else
        {
            status = CMDC_HEP_AggregateResponseBuffer(lHttpResponseNode,responseBuffer);
        }
    }

    CMDC_HEP_FN_EXIT(status);
    return status;
}


static SYSTEM_STATUS CMDC_HEP_AggregateResponseBuffer(const CMDC_HEP_HttpResponseChunkList_t *httpResponseNode, uint8_t **responseBuffer)
{
    SYSTEM_STATUS               lStatus = CMDC_HEP_API_STATUS_FAILED;
    SYSTEMUTIL_DLIST_Count_t    lNumNodes = 0U;
    SYSTEMUTIL_DLIST_ListNode_t lRespChunkNodeCurrent = NULL;
    SYSTEMUTIL_DLIST_ListNode_t lRespChunkNodeTemp = NULL;
    Cmdc_hep_HttpResponseChunk_t    *lResponseChunk = NULL;
    uint32_t                    lOffset = 0U;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_AggregateResponseBuffer");

    if(NULL == httpResponseNode)
    {
        CMDC_HEP_LOG_ERROR(("httpResponseNode = NULL"));
    }
    else if(0U == httpResponseNode->totalResponseSize)
    {
        CMDC_HEP_LOG_ERROR(("httpResponseNode->totalResponseSize = 0"));
    }
    else if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_DLIST_Count(httpResponseNode->chunkList, &lNumNodes))
    {
        CMDC_HEP_LOG_ERROR(("SYSTEMUTIL_DLIST_Count failed"));
    }
    else
    {
        /* If its not chunk encoding, it will always have a single node. */
        if(lNumNodes == 1U)
        {
            CMDC_HEP_LOG_INFO(("Case Single Chunk Node"));

            /* Get the Only Node */
            if(NULL == (lRespChunkNodeCurrent = SYSTEMUTIL_DLIST_First(httpResponseNode->chunkList)))
            {
                CMDC_HEP_LOG_ERROR(("SYSTEMUTIL_DLIST_First failed"));
            }
            /* Get the node that has the entire response */
            else if(NULL == (lResponseChunk = (Cmdc_hep_HttpResponseChunk_t *)SYSTEMUTIL_DLIST_NodeGet(lRespChunkNodeCurrent)))
            {
                CMDC_HEP_LOG_ERROR(("SYSTEMUTIL_DLIST_NodeGet failed"));
            }
            /* Extra byte for the NULL character to be instered at the end */
            else if(NULL == (*responseBuffer = CMDC_HEP_MALLOC(lResponseChunk->bufferSize + 1U)))
            {
                CMDC_HEP_LOG_ERROR(("CMDC_MALLOC failed"));
            }
            else
            {
                memcpy((void *)*responseBuffer, lResponseChunk->responseBuffer, (size_t)lResponseChunk->bufferSize);
                (*responseBuffer)[lResponseChunk->bufferSize] = (uint8_t)'\0';

                CMDC_HEP_FREE(lResponseChunk->responseBuffer);
                lResponseChunk->responseBuffer = NULL;

                lStatus = CMDC_HEP_API_STATUS_OK;
            }
        }
        else    /* more than one node => Chunk Encoding */
        {
            CMDC_HEP_LOG_INFO(("Case Multiple Chunk Node, httpResponseNode->totalResponseSize = %d", httpResponseNode->totalResponseSize));
            /* First Get a big enough buffer to hold all the chunks and the extra NULL at the end */
            if((*responseBuffer = (uint8_t *)CMDC_HEP_MALLOC(httpResponseNode->totalResponseSize + 1U)) == NULL)
            {
                CMDC_HEP_LOG_ERROR(("CMDC_MALLOC failed; size = %d", httpResponseNode->totalResponseSize));
            }
            else
            {
                lStatus = CMDC_HEP_API_STATUS_OK;

                /* Get the first Node */
                lRespChunkNodeCurrent = SYSTEMUTIL_DLIST_First(httpResponseNode->chunkList);

                /* If the first node is not NULL */
                if(lRespChunkNodeCurrent != NULL)
                {
                    do
                    {
                        lResponseChunk = NULL;

                        /* Get the pointer to the first chunk */
                        if( NULL == (lResponseChunk=(Cmdc_hep_HttpResponseChunk_t *)SYSTEMUTIL_DLIST_NodeGet(lRespChunkNodeCurrent)))
                        {
                            break;
                        }

                        /* Copy the chunk data into the response buffer */
                        memcpy( &(*responseBuffer)[lOffset],
                                lResponseChunk->responseBuffer,
                                (size_t)(lResponseChunk->bufferSize));

                        /* Increment the offset */
                        lOffset += (lResponseChunk->bufferSize);

                        /* Get the next node */
                        lRespChunkNodeTemp = SYSTEMUTIL_DLIST_Next(httpResponseNode->chunkList, lRespChunkNodeCurrent);

                        /* Assign the node to the current node */
                        lRespChunkNodeCurrent = lRespChunkNodeTemp;

                        CMDC_HEP_FREE(lResponseChunk->responseBuffer);
                        lResponseChunk->responseBuffer = NULL;

                    }while(NULL != lRespChunkNodeCurrent);  /* we've reached the last node */

                    /* If there is a mismatch between the offset and the totalResponse Size, it
                        means there was an error */
                    if(lOffset != httpResponseNode->totalResponseSize)
                    {
                        lStatus = CMDC_HEP_API_STATUS_FAILED;
                        CMDC_HEP_FREE(*responseBuffer);
                        *responseBuffer = NULL;
                        CMDC_HEP_LOG_ERROR(("ERROR  : mismatch between the offset and the totalResponse Size"));
                    }
                    else    /* Weve copied the exact number of bytes, add a null at the end */
                    {
                        (*responseBuffer)[lOffset] = (uint8_t)'\0';
                        lStatus = CMDC_HEP_API_STATUS_OK;
                    }
                    CMDC_HEP_LOG_INFO(("Total Response Size = %d",httpResponseNode->totalResponseSize));
                }
                else
                {
                    CMDC_HEP_LOG_ERROR(("SYSTEMUTIL_DLIST_NodeGet : unable to get the first node"));
                }
            }
        }
    }

    CMDC_HEP_FN_EXIT(lStatus);
    return lStatus;
}


static SYSTEM_STATUS CMDC_HEP_DeleteHttpResponse(const HTTP_API_Handle_t *httpSessionHdl)
{
    SYSTEM_STATUS                   lStatus         = CMDC_HEP_API_STATUS_FAILED;
    SYSTEMUTIL_DLIST_ListNode_t     lNode           = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    CMDC_HEP_HttpResponseChunkList_t             *lHttpResponse  = NULL;
    bool                            lListEmpty      = false;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_DeleteHttpResponse");

    if (SYSTEMUTIL_DLIST_IsEmpty(g_httpResponseList, &lListEmpty) != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_HEP_LOG_ERROR(("SYSTEMUTIL_DLIST_IsEmpty failed"));
    }
    else
    {
        if (lListEmpty == true)
        {
            CMDC_HEP_LOG_INFO(("List is empty. Nothing to delete"));
            lStatus = CMDC_HEP_API_STATUS_OK;
        }
        else
        {
            if ((lNode = SYSTEMUTIL_DLIST_Find(g_httpResponseList, httpSessionHdl, CMDC_HEP_ResponseListCompareHttpSessionHdl))
                    == SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
            {
                CMDC_HEP_LOG_ERROR(("SYSTEMUTIL_DLIST_Find failed"));
            }
            else if ((lHttpResponse = (CMDC_HEP_HttpResponseChunkList_t *)SYSTEMUTIL_DLIST_NodeGet(lNode)) == NULL)
            {
                CMDC_HEP_LOG_ERROR(("SYSTEMUTIL_DLIST_NodeGet failed"));
            }
            else
            {
                (void)CMDC_HEP_ResetHttpResponseNode(lHttpResponse);
                CMDC_HEP_FREE(lHttpResponse);
                if (SYSTEMUTIL_DLIST_Remove(g_httpResponseList, lNode) != SYSTEMUTIL_STATUS_OK)
                {
                    CMDC_HEP_LOG_ERROR(("SYSTEMUTIL_DLIST_Remove failed"));
                }
                else if (SYSTEMUTIL_DLIST_NodeDestroy(lNode) != SYSTEMUTIL_STATUS_OK)
                {
                    CMDC_HEP_LOG_ERROR(("SYSTEMUTIL_DLIST_NodeDestroy failed"));
                }
                else
                {
                    CMDC_HEP_LOG_INFO(("HTTP response removed"));
                    lStatus = CMDC_HEP_API_STATUS_OK;
                }
            }
        }
    }

    CMDC_HEP_FN_EXIT(lStatus);
    return lStatus;
}

/* Find all chunk nodes, free their buffers and remove the nodes. Destroy the chunk data Link List */
static SYSTEM_STATUS CMDC_HEP_ResetHttpResponseNode(const CMDC_HEP_HttpResponseChunkList_t *lResponseNode)
{
    SYSTEM_STATUS lStatus = CMDC_HEP_API_STATUS_FAILED;
    SYSTEMUTIL_DLIST_ListNode_t lRespChunkNodeCurrent = NULL;
    Cmdc_hep_HttpResponseChunk_t *lResponseChunk = NULL;
    uint32_t lnodeCount = 0U;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_ResetHttpResponseNode");

    lStatus = SYSTEMUTIL_DLIST_Count(lResponseNode->chunkList, &lnodeCount);

    CMDC_HEP_LOG_INFO(("CMDC_HEP_ResetHttpResponseNode: the lnodeCount -> %d", lnodeCount));


    /* Start removing the nodes from the first */
    while(lnodeCount > 0U)
    {
        if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_DLIST_RemoveFirst(lResponseNode->chunkList, &lRespChunkNodeCurrent))
        {
            /*there no first node, need to exit out of the loop so setting lnodeCount to zero*/
            lnodeCount = 0U;
        }
        else
        {
            lResponseChunk = (Cmdc_hep_HttpResponseChunk_t *)SYSTEMUTIL_DLIST_NodeGet(lRespChunkNodeCurrent);
            /* Get the chunk node pointer from the removed node */
            if((NULL == lRespChunkNodeCurrent) || (NULL == lResponseChunk))
            {
                lStatus = CMDC_HEP_API_STATUS_OK;
                /*need to exit out of the loop so setting lnodeCount to zero*/
                lnodeCount = 0U;
            }
            else
            {
                /* If this chunk node has a valid responseBuffer, free it */
                if(NULL != lResponseChunk->responseBuffer)
                {
                    CMDC_HEP_FREE(lResponseChunk->responseBuffer);
                    lResponseChunk->responseBuffer = NULL;
                    CMDC_HEP_LOG_INFO(("the size being freed -> %d", lResponseChunk->bufferSize));
                }

                CMDC_HEP_FREE(lResponseChunk);
                lResponseChunk = NULL;

                (void)SYSTEMUTIL_DLIST_NodeDestroy(lRespChunkNodeCurrent);
                lRespChunkNodeCurrent = NULL;
                lnodeCount--;
            }
        }
    }

    /* All Nodes have been removed and their response buffers freed, now destroy the linked list */
    (void)SYSTEMUTIL_DLIST_Destroy(lResponseNode->chunkList);
    CMDC_HEP_FN_EXIT(lStatus);

    return lStatus;
}


static int32_t CMDC_HEP_ResponseListCompareHttpSessionHdl(const void *node, const void * value)
{
    int32_t                 returnVal           = 1;
    CMDC_HEP_HttpResponse_t     *lHttpResponse      = NULL;
    HTTP_API_Handle_t       *lHttpSessionHdl    = NULL;

    lHttpResponse   = (CMDC_HEP_HttpResponse_t *)   node;
    lHttpSessionHdl = (HTTP_API_Handle_t *)     value;
    if (lHttpResponse->httpSessionHdl == lHttpSessionHdl)
    {
        returnVal = 0;
    }

    return returnVal;
}

SYSTEM_STATUS CMDC_HEP_CancelDownload(HTTP_API_Handle_t *sessionHandle)
{

    SYSTEM_STATUS lStatus = CMDC_HEP_API_STATUS_OK;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_CancelDownload");

    if (HTTP_API_ASYNC_CancelDownload(cmdc_hepHttpQueueHdl, sessionHandle) != HTTP_API_E_OK)
    {
        CMDC_HEP_LOG_ERROR(("HTTP_API_ASYNC_CancelDownload failed"));
        lStatus = CMDC_HEP_API_STATUS_FAILED;
    }

    CMDC_HEP_FN_EXIT(lStatus);

    return lStatus;
}


SYSTEM_STATUS CMDC_HEP_SendRequestToHttp(const void                     *userData,
                                         HTTP_API_Handle_t         *httpSessionHdl,
                                         CMDC_HEP_Http_Request_Method_t requestMethod,
                                         uint8_t                   *url,
                                         CMDC_HEP_UserData               *httpUserData)
{
    SYSTEM_STATUS               lStatus             = CMDC_HEP_API_STATUS_FAILED;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_SendRequestToHttp");
    
    CMDC_HEP_LOG_INFO(("Method %d Url %s",requestMethod,url));
    userData = userData;

    if(requestMethod == CMDC_HEP_HTTP_REQUEST_METHOD_POST)
    {
        if(HTTP_API_Setopt(httpSessionHdl, HTTP_API_OPT_POST, 1L) != HTTP_API_E_OK)
        {
            CMDC_HEP_LOG_ERROR(("HTTP_API_Setopt:HTTP_API_OPT_POST failed"));
        }
        else if(HTTP_API_Setopt(httpSessionHdl, HTTP_API_OPT_POSTFIELDSIZE, httpUserData->postBodyData->bufferSize) != HTTP_API_E_OK)
        {
            CMDC_HEP_LOG_ERROR(("HTTP_API_Setopt: HTTP_API_OPT_POSTFIELDSIZE failed"));
        }
        else if(HTTP_API_Setopt(httpSessionHdl, HTTP_API_OPT_POSTFIELDS, httpUserData->postBodyData->readData) != HTTP_API_E_OK)
        {
            CMDC_HEP_LOG_ERROR(("HTTP_API_Setopt: HTTP_API_OPT_POSTFIELDS failed"));
        }
        else
        {
            CMDC_HEP_LOG_INFO(("Setopt successfully set for CMDC_HEP_HTTP_REQUEST_METHOD_POST"));
        }
    }

    if(g_cmdc_hepHttpHeader != NULL)
    {
        if (HTTP_API_Setopt(httpSessionHdl, HTTP_API_OPT_HTTPHEADER, g_cmdc_hepHttpHeader) != HTTP_API_E_OK)
        {
            CMDC_HEP_LOG_ERROR(("HTTP_API_Setopt: HTTP_API_OPT_HTTPHEADER failed"));
        }
    }

    if(CMDC_HEP_SECURITY_SCHEME_DRM == CMDC_HEP_API_GET_SECURITY_SCHEME())
    {
        if (HTTP_API_Setopt(httpSessionHdl, HTTP_API_OPT_SECURITY_MODE, HTTP_API_SECURITY_MODE_DRM_SCHEME) != HTTP_API_E_OK)
        {
            CMDC_HEP_LOG_ERROR(("HTTP_API_Setopt: HTTP_API_OPT_SECURITY_MODE : HTTP_API_SECURITY_MODE_DRM_SCHEME failed"));
        }
        else
        {
             CMDC_HEP_LOG_INFO(("Security scheme DRM succesfully set"));
        }
    }

    if (HTTP_API_Setopt(httpSessionHdl, HTTP_API_OPT_URL, url) != HTTP_API_E_OK)
    {
        CMDC_HEP_LOG_ERROR(("HTTP_API_Setopt: HTTP_API_OPT_URL failed"));
    }
    else if (HTTP_API_Setopt(httpSessionHdl, HTTP_API_OPT_HTTP_VERSION, HTTP_API_VERSION_1_1) != HTTP_API_E_OK)
    {
        CMDC_HEP_LOG_ERROR(("HTTP_API_Setopt: HTTP_API_OPT_HTTP_VERSION failed"));
    }
    else if (HTTP_API_Setopt(httpSessionHdl, HTTP_API_OPT_TIMEOUT, g_Cmdc_Hep_HttpResponseTimeout) != HTTP_API_E_OK)
    {
        CMDC_HEP_LOG_ERROR(("HTTP_API_Setopt: HTTP_API_OPT_TIMEOUT failed"));
    }
    else if (HTTP_API_Setopt(httpSessionHdl, HTTP_API_OPT_WRITEFUNCTION, CMDC_HEP_HttpWriteCB) != HTTP_API_E_OK)
    {
        CMDC_HEP_LOG_ERROR(("HTTP_API_Setopt: HTTP_API_OPT_WRITEFUNCTION failed"));
    }
    else if (HTTP_API_Setopt(httpSessionHdl, HTTP_API_OPT_WRITEDATA, httpUserData) != HTTP_API_E_OK)
    {
        CMDC_HEP_LOG_ERROR(("HTTP_API_Setopt: HTTP_API_OPT_WRITEDATA failed"));
    }
    else
    {
        if (HTTP_API_ASYNC_Perform(cmdc_hepHttpQueueHdl, httpSessionHdl, CMDC_HEP_HttpAsyncNotificationCB, (void *)httpUserData) != HTTP_API_E_OK)
        {
            CMDC_HEP_LOG_ERROR(("HTTP_API_ASYNC_Perform failed"));
        }
        else
        {
            CMDC_HEP_LOG_INFO(("Request successfully sent"));
            lStatus = CMDC_HEP_API_STATUS_OK;
        }
    }

    CMDC_HEP_FN_EXIT(lStatus);
    return lStatus;
}

static SYSTEM_STATUS CMDC_HEP_GetHttpTimeoutValue(void)
{
    SYSTEM_STATUS           lStatus         = CMDC_HEP_API_STATUS_FAILED;
    SYSTEMCONFIG_HANDLE     lConfigHandle   = SYSTEMCONFIG_HANDLE_INVALID;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_GetHttpTimeoutValue");

    if (SYSTEMCONFIG_OpenFile(CMDC_HEP_CONFIG_FILENAME, &lConfigHandle) != SYSTEMCONFIG_STATUS_OK)
    {
        CMDC_HEP_LOG_ERROR(("SYSTEMCONFIG_OpenFile failed"));
    }
    else if (SYSTEMCONFIG_GetIntegerValue(lConfigHandle, "CMDC_HEP_RESPONSE", "CMDC_HEP_HTTP_RESPONSE_TIMEOUT", &g_Cmdc_Hep_HttpResponseTimeout) != SYSTEMCONFIG_STATUS_OK)
    {
        CMDC_HEP_LOG_ERROR(("SYSTEMCONFIG_GetIntegerValue failed"));
    }
    else if (SYSTEMCONFIG_CloseFile(lConfigHandle) != SYSTEMCONFIG_STATUS_OK)
    {
        CMDC_HEP_LOG_ERROR(("SYSTEMCONFIG_CloseFile failed"));
    }
    else
    {
        if (g_Cmdc_Hep_HttpResponseTimeout <= 0U)
        {
            CMDC_HEP_LOG_ERROR(("HTTP timeout set to %d; setting to default", g_Cmdc_Hep_HttpResponseTimeout));
            g_Cmdc_Hep_HttpResponseTimeout = CMDC_HEP_MAX_HTTP_RESPONSE_TIMEOUT;
        }
        else
        {
            CMDC_HEP_LOG_INFO(("HTTP response timeout = %d", g_Cmdc_Hep_HttpResponseTimeout));
        }
        lStatus = CMDC_HEP_API_STATUS_OK;
    }

    CMDC_HEP_FN_EXIT(lStatus);
    return lStatus;
}
#if 0
size_t CMDC_HEP_ReadCB(char *buffer, size_t size, size_t nitems, void *instream)
{
    int32_t             sizetocopy = 0;
    int32_t             remainingBytes;

    int32_t             availableSize = ((int32_t)size * (int32_t)nitems);
    CMDC_HEP_ReadData_t    *readData = (CMDC_HEP_ReadData_t *)instream;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_ReadCB");

    if (instream != NULL)
    {
        remainingBytes= ((int32_t)readData->bufferSize - (int32_t)readData->offset);
        if (remainingBytes > 0)
        {
            sizetocopy = (availableSize >= remainingBytes) ? remainingBytes : availableSize;
            memcpy(buffer,(readData->readData + readData->offset),(size_t)sizetocopy);
            readData->offset += (uint32_t)sizetocopy;

            CMDC_HEP_LOG_INFO(("Data Value Data[%s] BufferSize[%d] Offset[%d] AvailSize[%d]",readData->readData,readData->bufferSize,readData->offset,availableSize));
        }
        else
        {
            /* Release the memory */
            /* Note: We are internally calling free() function in the wrapper. if we are setting different function using cjson hook then
             * we need to handle it in the below wrapper function
             */
            releaseRenderedText(readData->readData);
            readData->readData = NULL;
            CMDC_HEP_FREE(readData);
            CMDC_HEP_LOG_INFO(("Freed the memory Read Data Memory %x",instream));
        }
    }

    CMDC_HEP_FN_EXIT(0);
    return ((size_t)sizetocopy);
}
#endif


static SYSTEM_STATUS CMDC_HEP_HandleHttpAsync(const CMDC_HEP_HttpAsync_t *httpAsync)
{
    CMDC_HEP_Request_Data_Instance *reqData          = NULL;
    uint32_t                  http_code         = 0U;
    SYSTEM_STATUS             cbStatus          = CMDC_HEP_API_STATUS_FAILED;
    uint8_t                   *buffer           = NULL;
    CMDC_HEP_API_NotifyResponse_t tNotifyResponse   = {0U};
    SYSTEM_STATUS             status            = CMDC_HEP_API_STATUS_FAILED;
    CMDC_HEP_API_RequestHandle_t reqHdl = 0U;
    CMDC_HEP_UserData            *httpUserData = (CMDC_HEP_UserData *)(httpAsync->pUserData);

    CMDC_HEP_FN_ENTRY("CMDC_HEP_HandleHttpAsync");

    reqHdl = (CMDC_HEP_API_RequestHandle_t)httpUserData->requestHandle;

    CMDC_HEP_LOG_INFO(("Event = %d, http status = 0x%x", httpAsync->event, httpAsync->status));

    if(CMDC_HEP_API_STATUS_OK != CMDC_HEP_Rcm_GetRequestDataInstanceByHttpHandle(httpAsync->httpSessionHdl,
                                                                                 &reqData))
    {
        HTTP_API_SessionDestroy(httpAsync->httpSessionHdl);
        (void)CMDC_HEP_DeleteHttpResponse(httpAsync->httpSessionHdl);
        if(NULL != httpUserData->postBodyData)
        {
            releaseRenderedText(((CMDC_HEP_ReadData_t *)(httpUserData->postBodyData))->readData);
            CMDC_HEP_FREE(httpUserData->postBodyData);
        }
        CMDC_HEP_FREE(httpUserData);
        return CMDC_HEP_API_STATUS_FAILED;
    }

    if(reqData->request_handle != reqHdl)
    {
        HTTP_API_SessionDestroy(httpAsync->httpSessionHdl);
        reqData->httpSessionHdl = NULL;
        (void)CMDC_HEP_DeleteHttpResponse(httpAsync->httpSessionHdl);
        if(NULL != httpUserData->postBodyData)
        {
            releaseRenderedText(((CMDC_HEP_ReadData_t *)(httpUserData->postBodyData))->readData);
            CMDC_HEP_FREE(httpUserData->postBodyData);
        }
        CMDC_HEP_FREE(httpUserData);
        return CMDC_HEP_API_STATUS_FAILED;
    }

    switch(httpAsync->event)
    {
        case HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED:
            if(HTTP_API_GetInfo(httpAsync->httpSessionHdl, HTTP_API_INFO_RESPONSE_CODE, &http_code) != HTTP_API_E_OK)
            {
                CMDC_HEP_LOG_INFO(("HTTP_API_GetInfo failed"));
            }
            CMDC_HEP_LOG_INFO(("http_code = %d", http_code));

            if (CMDC_HEP_GetHttpResponseBuffer(httpAsync->httpSessionHdl, &buffer) != CMDC_HEP_API_STATUS_OK)
            {
                /* Added the below handling for backward compatability:
                 * Viewed report response with empty payload case
                 */
                if(CMDC_HEP_API_RETRIEVAL_TYPE_VIEWED_EVENT==reqData->req_config_params.req_id)
                {
                    /* Response handle should be filled in the response api */
                    cbStatus = CMDC_HEP_HandleResponse(reqData,
                                                       NULL,
                                                       &tNotifyResponse,
                                                       http_code);
                }
                else
                {
                    CMDC_HEP_LOG_ERROR(("CMDC_HEP_GetHttpResponseBuffer failed req_id=%u", reqData->req_config_params.req_id));
                }
            }
            else
            {
                CMDC_HEP_LOG_INFO(("Buffer is retrived successfully: req_id:%u, buffer %s", reqData->req_config_params.req_id, buffer));

                 /* Response handle should be filled in the response api */
                cbStatus = CMDC_HEP_HandleResponse(reqData,
                                                   buffer,
                                                   &tNotifyResponse,
                                                   http_code);
                CMDC_HEP_FREE(buffer);
            }

            (void)CMDC_HEP_DeleteHttpResponse(httpAsync->httpSessionHdl);
            
            tNotifyResponse.user_tag        = reqData->req_config_params.user_tag;
            tNotifyResponse.request_handle  = reqData->request_handle;
            tNotifyResponse.status          = cbStatus;
            tNotifyResponse.response_type    = reqData->req_config_params.req_id;
            /* Call back to the client */
            reqData->req_config_params.callback(&tNotifyResponse);
            CMDC_HEP_Free_Error_Response(tNotifyResponse.error_response);
            tNotifyResponse.error_response = NULL;
            status = CMDC_HEP_API_STATUS_OK;
            break;

        case HTTP_API_ASYNC_EVENT_ERROR:
            if(CMDC_HEP_DeleteHttpResponse(httpAsync->httpSessionHdl) != CMDC_HEP_API_STATUS_OK)
            {
                CMDC_HEP_LOG_ERROR(("CMDC_HEP_DeleteHttpResponse failed"));
            }
            tNotifyResponse.response_type    = reqData->req_config_params.req_id;
            tNotifyResponse.user_tag        = reqData->req_config_params.user_tag;
            tNotifyResponse.request_handle  = reqData->request_handle;
            tNotifyResponse.response_handle = (CMDC_HEP_API_ObjectHandle_t)CMDC_HEP_API_INVALID_HANDLE;
            tNotifyResponse.status = CMDC_HEP_API_STATUS_FAILED;
            if(httpAsync->status == HTTP_API_E_OPERATION_TIMEOUTED)
            {
                tNotifyResponse.status = CMDC_HEP_API_STATUS_TIMEOUT;
                CMDC_HEP_LOG_ERROR(("HTTP timeout occurred"));
            }
            else if ((httpAsync->status == HTTP_API_E_INTERNAL_ERROR) ||
                     (httpAsync->status == HTTP_API_E_COULDNT_CONNECT) ||
                     (httpAsync->status == HTTP_API_E_COULDNT_RESOLVE_PROXY) ||
                     (httpAsync->status == HTTP_API_E_COULDNT_RESOLVE_HOST))
            {
                tNotifyResponse.error_response = (CMDC_HEP_API_ErrorResponse_t*)CMDC_HEP_MALLOC(sizeof(CMDC_HEP_API_ErrorResponse_t));
                if (tNotifyResponse.error_response != NULL)
                {
                    tNotifyResponse.error_response->error_id = HEPC_ERROR_REASON_COMMUNICATION_ERROR;
                    tNotifyResponse.error_response->error_message = SYSTEMSTRING_NULL_HANDLE;
                    tNotifyResponse.error_response->num_of_error_data = 0;
                }
            }
            /* Call back to the client */
            reqData->req_config_params.callback(&tNotifyResponse);
            if (tNotifyResponse.error_response != NULL)
            {
                CMDC_HEP_Free_Error_Response(tNotifyResponse.error_response);
                tNotifyResponse.error_response = NULL;
            }
            status = CMDC_HEP_API_STATUS_OK;
            break;

        case HTTP_API_ASYNC_EVENT_DOWNLOAD_CANCELED:
        {
            /* delete the data that was received before cancelling the request */
            (void)CMDC_HEP_DeleteHttpResponse(httpAsync->httpSessionHdl);
            status = CMDC_HEP_API_STATUS_OK;
        }
        break;

        default:
        {
            CMDC_HEP_LOG_ERROR(("Invalid HTTP Async event received. Not processing this"));
        }
        break;
    }

    HTTP_API_SessionDestroy(httpAsync->httpSessionHdl);
    /* We have destroyed the session above, so need to reset the HTTP session handle in the request also.   */
    /* The request handle however is still maintained for re-use. The next time the request Handle is used, */
    /* a new http session will be created   */
    if(reqData != NULL)
    {
        reqData->httpSessionHdl = NULL;
    }

    /* Release the memory (no need to release the memory if we set the HTTP_API_OPT_READFUNCTION & HTTP_API_OPT_READDATA)        
     *
     * Note: We are internally calling free() function in the wrapper. if we are setting different function using cjson hook then
     * we need to handle it in the below wrapper function
     */
    if(NULL != httpUserData->postBodyData)
    {
        releaseRenderedText(((CMDC_HEP_ReadData_t *)(httpUserData->postBodyData))->readData);
        CMDC_HEP_FREE(httpUserData->postBodyData);
    }
    CMDC_HEP_FREE(httpUserData);

    CMDC_HEP_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS CMDC_HEP_GetHttpConnectTimeoutValue(void)
{
    SYSTEM_STATUS           lStatus         = CMDC_HEP_API_STATUS_FAILED;
    SYSTEMCONFIG_HANDLE     lConfigHandle   = SYSTEMCONFIG_HANDLE_INVALID;
    uint32_t                httpRequestConnectTimeout = 0U;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_GetHttpConnectTimeoutValue");

    if (SYSTEMCONFIG_OpenFile(CMDC_HEP_CONFIG_FILENAME, &lConfigHandle) != SYSTEMCONFIG_STATUS_OK)
    {
        CMDC_HEP_LOG_ERROR(("SYSTEMCONFIG_OpenFile failed"));
    }
    else if (SYSTEMCONFIG_GetIntegerValue(lConfigHandle, "CMDC_HEP_REQUEST", "CMDC_HEP_HTTP_REQUEST_CONNECT_TIMEOUT", &httpRequestConnectTimeout) != SYSTEMCONFIG_STATUS_OK)
    {
        CMDC_HEP_LOG_ERROR(("SYSTEMCONFIG_GetIntegerValue failed"));
    }
    else if (SYSTEMCONFIG_CloseFile(lConfigHandle) != SYSTEMCONFIG_STATUS_OK)
    {
        CMDC_HEP_LOG_ERROR(("SYSTEMCONFIG_CloseFile failed"));
    }
    else
    {
        g_Cmdc_HttpRequestConnectTimeout = (int32_t)httpRequestConnectTimeout;
        if (g_Cmdc_HttpRequestConnectTimeout < 0)
        {
            CMDC_HEP_LOG_ERROR(("HTTP timeout set to %d; setting to default", g_Cmdc_HttpRequestConnectTimeout));
            g_Cmdc_HttpRequestConnectTimeout = CMDC_HEP_MAX_HTTP_REQUEST_CONNECT_TIMEOUT;
        }
        CMDC_HEP_LOG_INFO(("HTTP response timeout = %d", g_Cmdc_HttpRequestConnectTimeout));
        lStatus = CMDC_HEP_API_STATUS_OK;
    }

    CMDC_HEP_FN_EXIT(lStatus);
    return lStatus;
}

SYSTEM_STATUS CMDC_HEP_PostEventToRespThread(uint32_t event, void* payload, uint16_t payload_size)
{
    SYSTEM_STATUS lStatus = CMDC_HEP_API_STATUS_FAILED;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_PostEventToRespThread");

    /*Misra*/
    payload = payload;

#ifdef ENABLE_LP64_SUPPORT
    if (SYSTEMITC_API_PostEvent(&g_Cmdc_Hep_HttpResponseQueue,
                                (uintptr_t)event,
                                payload,
                                (size_t)payload_size) != SYSTEMITC_OK)
#else
    if (SYSTEMITC_API_PostEvent(&g_Cmdc_Hep_HttpResponseQueue,
                                event,
                                payload,
                                payload_size) != SYSTEMITC_OK)
#endif
    {
        CMDC_HEP_LOG_ERROR(("Failed to post CMDC_HEP_ITC_DESTROY_REQUEST_EVENT event"));
    }
    else
    {
        CMDC_HEP_LOG_INFO(("CMDC_HEP_ITC_DESTROY_REQUEST_EVENT event posted"));
        lStatus =CMDC_HEP_API_STATUS_OK;
    }

    CMDC_HEP_FN_EXIT(lStatus);
    return lStatus;
}


static SYSTEM_STATUS CMDC_HEP_GetDefaultHttpHostEntityHeader(void)
{
    SYSTEM_STATUS           lStatus         = CMDC_HEP_API_STATUS_FAILED;
    SYSTEMCONFIG_HANDLE     lConfigHandle   = SYSTEMCONFIG_HANDLE_INVALID;
    uint8_t                 hostHeader[CMDC_HEP_MAX_HTTP_HOST_HEADER_VALUE_LEN] = {'\0'};
    uint32_t                buffer_len = CMDC_HEP_MAX_HTTP_HOST_HEADER_VALUE_LEN;
    static bool             hostHeader_updated  = false;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_GetDefaultHttpHostEntityHeader");

    if((false == hostHeader_updated) && (SYSTEMCONFIG_STATUS_OK == SYSTEMCONFIG_OpenFile(CMDC_HEP_CONFIG_FILENAME, &lConfigHandle)))
    {
        if(SYSTEMCONFIG_STATUS_OK == SYSTEMCONFIG_GetStringValue(lConfigHandle, "CMDC_HEP_REQUEST", "CMDC_HEP_HTTP_HOST_ENTITY_HEADER_VALUE",&buffer_len,hostHeader))
        {
            if(buffer_len < (CMDC_HEP_MAX_HTTP_HOST_HEADER_VALUE_LEN - strlen(g_cmdc_hepHttpHostHeader)))
            {
                strncat((char*)g_cmdc_hepHttpHostHeader, hostHeader, buffer_len);
                CMDC_HEP_LOG_INFO(("SYSTEMCONFIG_GetStringValue OK"));
                hostHeader_updated = true;
            }
        }
        SYSTEMCONFIG_CloseFile(lConfigHandle);
    }

    if(true == hostHeader_updated)
    {
        lStatus =CMDC_HEP_API_STATUS_OK;
    }

    CMDC_HEP_FN_EXIT(lStatus);
    return lStatus;
}

