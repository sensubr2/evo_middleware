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

#include "cmdc_api_pb.h"
#include "cmdc_internal.h"
#include "cmdc_communication.h"
#include "cmdc_clientRegistration.h"
#include "cmdc_parambag.h"
#include "cmdc_rcm.h"
#include "cmdc_statemachine.h"
#include "parser_api.h"
#include "cmdc_request.h"
#include "cmdc_response_pb_buffer.h"
#include "cmdc_response.h"
#include "cmdc_response_pb.h"
#include "cmdc_struct_pb_common_response.h"
#include "cmdc_cache.h"

/*Include this for test purpose only*/
/*#include "../test/test_cmdc_v2/test_cmdc_stateMachine.h"*/


#define CMDC_CONFIG_FILENAME                    "cmdc.cfg"
#define CMDC_HTTP_RESPONSE_THREAD_NAME          "CMDC_HTTP_RESPONSE_THREAD"
#define CMDC_DELAYED_REQUEST_THREAD_NAME        "CMDC_DELAYED_REQUEST_THREAD"
#define CMDC_SERVER_SECTION_NAME                "CMDC_SERVER"
#define CMDC_SERVER_NAME_LEN                    100U
#define CMDC_MAX_HTTP_RESPONSES                 10U
#define CMDC_MAX_HTTP_RESPONSE_TIMEOUT          90U
#define CMDC_MAX_HTTP_REQUEST_CONNECT_TIMEOUT   10U
#define CMDC_OFFER_COOKIE_HEADER                      "Set-Cookie:"
#define CMDC_COOKIE_HEADER_LEN                  11U
extern uint32_t g_cmdcInternalServerTimeout;
extern uint32_t g_cmdcInternalRetries;
extern SYSTEMUTIL_THR_Mutex_t   cmdcRequestConfgMutex;
/* SKIT PDL Authentication */

static struct HTTP_API_Slist *     g_HttpHeader      = NULL;
/* Maximum chunks supported in a chunked encoded message */
#define CMDC_MAX_HTTP_RESPONSE_CHUNKS       (SYSTEMUTIL_DLIST_COUNT_T_MAX)


#define CMDC_HTTP_ASYNC_GET_CLIENT_HDL(X)     (CMDC_ClientRegister_Handle)((((Cmdc_Http_UserData_t *)((X)->pUserData))->tUserData).tClientHdl)

#define CMDC_HTTP_ASYNC_GET_REQUEST_HDL(X)     (CMDC_API_Request_Handle)((((Cmdc_Http_UserData_t *)((X)->pUserData))->tUserData).tRequestHdl)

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
}Cmdc_HttpResponseChunk_t;


typedef struct
{
    SYSTEMUTIL_DLIST_List_t chunkList;  /* List to hold Cmdc_HttoResponseChunk_t nodes */
    uint32_t totalResponseSize;         /* Total size of the response (sum of all chunks)   */
    HTTP_API_Handle_t *httpSessionHdl;  /* Used to identify the request */
}Cmdc_HttpResponseNode_t;


void* Cmdc_HttpResponseThread(void* args);
void  Cmdc_HttpAsyncNotificationCB(HTTP_API_Handle_t *sessionHandle,
                                   HTTP_API_ASYNC_Event_t event,
                                   SYSTEM_STATUS status,
                                   void *userData);


size_t Cmdc_HttpWriteCB(const char *buffer,
                        size_t size,
                        size_t nitems,
                        void *outstream);
size_t Cmdc_CookieHeadersCB(const char *buffer,
                        size_t size,
                        size_t nitems,
                        void *outstream);
static SYSTEM_STATUS Cmdc_HttpResponseThreadInit(void);
static SYSTEM_STATUS Cmdc_HttpResponseThreadTerm(void);

static SYSTEM_STATUS Cmdc_HttpResponseListCreate(SYSTEMUTIL_DLIST_List_t *httpResponseList);
static SYSTEM_STATUS Cmdc_HttpResponseListDestroy(SYSTEMUTIL_DLIST_List_t httpResponseList);
static SYSTEM_STATUS Cmdc_AddHttpResponse(const Cmdc_HttpResponse_t *httpResponse);
static SYSTEM_STATUS Cmdc_HandleHttpResponse(const Cmdc_HttpResponse_t *httpResponse);
static SYSTEM_STATUS Cmdc_GetHttpResponseBuffer(const HTTP_API_Handle_t *httpSessionHdl,
                                                uint8_t **responseBuffer);
static SYSTEM_STATUS Cmdc_HandleHttpAsync(const Cmdc_HttpAsync_t *httpAsync);
static SYSTEM_STATUS Cmdc_HandleHttpAsyncV2(const Cmdc_HttpAsync_t *httpAsync);
static int32_t Cmdc_ResponseListCompareHttpSessionHdl(const void *node,
                                                      const void *value);
static SYSTEM_STATUS Cmdc_DeleteHttpResponse(const HTTP_API_Handle_t *httpSessionHdl);
static SYSTEM_STATUS Cmdc_GetHttpTimeoutValue(void);
static SYSTEM_STATUS Cmdc_GetHttpConnectTimeoutValue(void);

static SYSTEM_STATUS Cmdc_AggregateResponseBuffer(const Cmdc_HttpResponseNode_t *httpResponseNode,
                                                  uint8_t **responseBuffer);

/*These two below function are the helper function for the addresponse function errorhandling*/
static void Cmdc_ErrorStatusCheck_AddFirstResponseChunk(SYSTEMUTIL_DLIST_ListNode_t lRespNode,
                                              SYSTEMUTIL_DLIST_ListNode_t lChunkNode,
                                              Cmdc_HttpResponseNode_t *lHttpResponseNode,
                                              Cmdc_HttpResponseChunk_t *lHttpResponseChunk,
                                              chunkError errorStatus);
static void Cmdc_ErrorStatusCheck_AddResponseChunk(SYSTEMUTIL_DLIST_ListNode_t lChunkNode,
                                              Cmdc_HttpResponseChunk_t *lHttpResponseChunk,
                                              chunkError errorStatus);

SYSTEMITC_API_QUEUE                 g_Cmdc_HttpResponseQueue    = {0};
SYSTEMITC_API_QUEUE                 g_Cmdc_DelayedRequestQueue    = {0};
SYSTEMUTIL_THR_Thread_t             cmdcItcDelayedRequestThreadId = SYSTEMUTIL_THR_INITIALIZER;
SYSTEMUTIL_THR_Cond_t               cmdcConditionDelayedRequest   = SYSTEMUTIL_THR_COND_INITIALIZER;
bool                                thread_delayed_request_shutdown = false;
static SYSTEM_STATUS Cmdc_DelayedRequestThreadTerm(void);
static SYSTEMUTIL_THR_Cond_t        cmdcCondition               = SYSTEMUTIL_THR_COND_INITIALIZER;
static SYSTEMUTIL_THR_Thread_t      cmdcItcThreadId             = SYSTEMUTIL_THR_INITIALIZER;
HTTP_API_Handle_t                   *cmdcHttpSessionHdl         = NULL;
HTTP_API_ASYNC_Handle_t             *cmdcHttpQueueHdl           = NULL;
uint32_t                            cmdcMaxHttpParallelRequest  = 0U;
bool                                thread_shutdown             = false;
SYSTEMUTIL_DLIST_List_t             g_httpResponseList          = NULL;
static uint32_t                     g_Cmdc_HttpResponseTimeout  = CMDC_MAX_HTTP_RESPONSE_TIMEOUT;
static uint32_t                     g_Cmdc_HttpRequestConnectTimeout  = CMDC_MAX_HTTP_REQUEST_CONNECT_TIMEOUT;
extern SYSTEMUTIL_CTX_Context       cmdcSysUtilCtx;
extern DIAG_LOG_uiSegmentId_t       cmdcDiagSegId;
extern MEMMAN_API_MemoryPoolHandle  *cmdcMemPoolHandle;
extern CMDC_API_MonitorErrorCallback g_monitorErrCallback;
extern SYSTEMUTIL_THR_Mutex_t        cmdcMonitorErrMutex;
extern CMDC_API_OfferCookieListener g_offerCookieListener ;
extern uint32_t 					g_DrmSchemeType;

SYSTEM_STATUS Cmdc_CommunicationInit(void)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;

    CMDC_FN_ENTRY("Cmdc_CommunicationInit");

    /* Initialize HTTP */
    if (HTTP_API_Init() != HTTP_API_E_OK)
    {
        CMDC_LOG_ERROR(("HTTP_API_Init() failed"));
    }
    else if (HTTP_API_ASYNC_Init() != HTTP_API_E_OK)
    {
        CMDC_LOG_ERROR(("HTTP_API_ASYNC_Init() failed"));
    }
    else if ((cmdcHttpQueueHdl = HTTP_API_ASYNC_CreateQueue(HTTP_API_ASYNC_THR_PRIORITY_DEFAULT, &cmdcMaxHttpParallelRequest)) == NULL)
    {
        CMDC_LOG_ERROR(("HTTP_API_ASYNC_CreateQueue() failed"));
    }
    else if (Cmdc_HttpResponseListCreate(&g_httpResponseList) != CMDC_API_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Cmdc_HttpResponseListCreate() failed"));
    }
    /* Initialize HTTP response thread */
    else if (Cmdc_HttpResponseThreadInit() != CMDC_API_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Cmdc_HttpResponseThreadInit() failed"));
    }
    else
    {
        (void)Cmdc_GetHttpTimeoutValue();
        (void)Cmdc_GetHttpConnectTimeoutValue();
        (void)InitParser();
        CMDC_LOG_INFO(("CMDC Max http parallel download per queue supported %x", cmdcMaxHttpParallelRequest));
        CMDC_LOG_INFO(("Successfully initialized communication"));
        status = CMDC_API_STATUS_OK;
    }

    CMDC_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS Cmdc_CommunicationTerm(void)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;

    CMDC_FN_ENTRY("Cmdc_CommunicationTerm");

    /* SKIT PDL Authentication */
    /* If HTTP_API_SlistAppend is called then the HTTP_API_SlistFreeAll has to be called */
    /* to free the memory */

    if(NULL != g_HttpHeader)
    {
        HTTP_API_SlistFreeAll(g_HttpHeader);
        g_HttpHeader = NULL;
    }

    /* Terminate HTTP */
    if (HTTP_API_ASYNC_DestroyQueue(cmdcHttpQueueHdl) != HTTP_API_E_OK)
    {
        CMDC_LOG_ERROR(("HTTP_API_ASYNC_DestroyQueue() failed"));
    }
    else if (HTTP_API_ASYNC_Term() != HTTP_API_E_OK)
    {
        CMDC_LOG_ERROR(("HTTP_API_ASYNC_Term() failed"));
    }
    else if (HTTP_API_Term() != HTTP_API_E_OK)
    {
        CMDC_LOG_ERROR(("HTTP_API_Term() failed"));
    }
    else if (Cmdc_HttpResponseListDestroy(g_httpResponseList) != CMDC_API_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Cmdc_HttpResponseListDestroy() failed"));
    }
    /* Terminate HTTP response thread */
    else if (Cmdc_HttpResponseThreadTerm() != CMDC_API_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Cmdc_HttpResponseThreadTerm() failed"));
    }
    else if (Cmdc_DelayedRequestThreadTerm() != CMDC_API_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Cmdc_DelayedRequestThreadTerm() failed"));
    }
    else
    {
        FreeParser();
        CMDC_LOG_INFO(("Successfully terminated communication"));
        status = CMDC_API_STATUS_OK;
    }

    CMDC_FN_EXIT(status);
    return status;
}

void Cmdc_UpdateSecurityHeader(void)
{
    uint8_t *l_cmdc_host_server = NULL;

    CMDC_FN_ENTRY("Cmdc_UpdateSecurityHeader");

    if(CMDC_API_STATUS_OK == CMDC_GetHostServer(&l_cmdc_host_server))
    {
        g_HttpHeader = HTTP_API_SlistAppend(g_HttpHeader, (char *)l_cmdc_host_server);

        if(NULL == g_HttpHeader)
        {
            CMDC_LOG_ERROR(("HTTP_API_SlistAppend : Append Host to header failed"));
        }

        CMDC_FREE(l_cmdc_host_server);
    }
    else
    {
        CMDC_LOG_ERROR(("CMDC_GetHostServer : Failed"));
    }


    CMDC_FN_EXIT(0);
}

static SYSTEM_STATUS Cmdc_HttpResponseThreadInit(void)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;

    CMDC_FN_ENTRY("Cmdc_InitHttpResponseThread");

    /* Create a queue to hold HTTP responses */
    if (SYSTEMITC_API_Init() != SYSTEMITC_OK)
    {
        CMDC_LOG_ERROR(("SYSTEMITC_Init() failed"));
    }
    else if (SYSTEMITC_API_CreateEventQueue(&g_Cmdc_HttpResponseQueue) != SYSTEMITC_OK)
    {
        CMDC_LOG_ERROR(("Failed to create ITC queue"));
    }
    else if (SYSTEMUTIL_THR_Init() != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Failed to initialise SYSTEMUTIL_THR"));
    }
    else if (SYSTEMUTIL_THR_CondInit(&cmdcCondition, NULL) != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Failed to initialise Condition Variable"));
    }
    else if (SYSTEMUTIL_THR_InitThreadParamFromConfigFile(&cmdcItcThreadId,
                                        CMDC_CONFIG_FILENAME,
                                        CMDC_HTTP_RESPONSE_THREAD_NAME) != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Failed to initialise thread"));
    }
    else if (SYSTEMUTIL_THR_SetDetachState(&cmdcItcThreadId,
                                        SYSTEMUTIL_THR_STATE_DETACHED) != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Failed to initialise thread to detatched/joinable state"));
    }
    else if (SYSTEMUTIL_THR_Create(&cmdcItcThreadId, CMDC_HTTP_RESPONSE_THREAD_NAME,
                                    Cmdc_HttpResponseThread, (void*)NULL,
                                    cmdcSysUtilCtx) != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Failed to create thread"));
    }
    else if (SYSTEMITC_API_CreateEventQueue(&g_Cmdc_DelayedRequestQueue) != SYSTEMITC_OK)
    {
        CMDC_LOG_ERROR(("Failed to create ITC queue"));
    }
    else if (SYSTEMUTIL_THR_CondInit(&cmdcConditionDelayedRequest, NULL) != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Failed to initialise Condition Variable"));
    }
    else if (SYSTEMUTIL_THR_InitThreadParamFromConfigFile(&cmdcItcDelayedRequestThreadId,
                                        CMDC_CONFIG_FILENAME,
                                        CMDC_DELAYED_REQUEST_THREAD_NAME) != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Failed to initialise thread"));
    }
    else if (SYSTEMUTIL_THR_SetDetachState(&cmdcItcDelayedRequestThreadId,
                                        SYSTEMUTIL_THR_STATE_DETACHED) != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Failed to initialise thread to detatched/joinable state"));
    }
#ifdef HEADEND_METADATA_CMDC_LEGACY
    else if (SYSTEMUTIL_THR_Create(&cmdcItcDelayedRequestThreadId, CMDC_DELAYED_REQUEST_THREAD_NAME,
                                    Cmdc_DelayedRequestThreadLegacy, (void*)NULL,
                                    cmdcSysUtilCtx) != SYSTEMUTIL_STATUS_OK)
#else
    else if (SYSTEMUTIL_THR_Create(&cmdcItcDelayedRequestThreadId, CMDC_DELAYED_REQUEST_THREAD_NAME,
                                    Cmdc_DelayedRequestThread, (void*)NULL,
                                    cmdcSysUtilCtx) != SYSTEMUTIL_STATUS_OK)
#endif

    {
        CMDC_LOG_ERROR(("Failed to create thread"));
    }
    else
    {
        CMDC_LOG_INFO(("Successfully created HTTP response thread"));
        status = CMDC_API_STATUS_OK;
    }

    CMDC_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS Cmdc_HttpResponseThreadTerm(void)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;

    CMDC_FN_ENTRY("Cmdc_TermHttpResponseThread");

    thread_shutdown = true;

    (void)SYSTEMUTIL_THR_CondWait(&cmdcCondition, NULL);

    if (SYSTEMUTIL_THR_Term() != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Failed to terminate SYSTEMUTIL_THR "));
    }
    else if (SYSTEMITC_API_DeleteEventQueue(&g_Cmdc_HttpResponseQueue) != SYSTEMITC_OK)
    {
        CMDC_LOG_ERROR(("Failed to delete Event Queue"));
    }
    else if (SYSTEMITC_API_Term() != SYSTEMITC_OK)
    {
        CMDC_LOG_ERROR(("SYSTEMITC_API_Term() failed"));
    }
    else
    {
        CMDC_LOG_INFO(("Successfully destroyed HTTP response thread"));
        status = CMDC_API_STATUS_OK;
    }

    CMDC_FN_EXIT(status);
    return status;
}

void* Cmdc_HttpResponseThread(void* args)
{
    uint8_t                         buf[SYSTEMITC_API_MAX_PAYLOAD_SIZE] = "";
#ifdef ENABLE_LP64_SUPPORT
    uintptr_t                        event                               = 0U;
    size_t                            buf_size                            = 0U;
#else
    uint32_t                        event                               = 0U;
    uint32_t                        buf_size                            = 0U;
#endif	
    Cmdc_HttpResponse_t             lHttpResponse                       = {0};
    Cmdc_HttpAsync_t                lHttpAsyncNotification;
    SYSTEM_STATUS                   status                              = SYSTEMITC_OK;
    CMDC_API_AvailabilityStatus_t   lAvailableStatus                    = CMDC_API_UNDEF;
    Cmdc_CacheResponse_t            lCacheResponse;
    uint32_t                        cookie_len                          = 0U;

    CMDC_FN_ENTRY("Cmdc_HttpResponseThread");

    args = args; /* To keep Misra happy */
    thread_shutdown = false;
    while (true != thread_shutdown)
    {
        /* wait for event */
        status = SYSTEMITC_API_PendEvent(&g_Cmdc_HttpResponseQueue, SYSTEMITC_API_PEND_FOREVER);

        if (SYSTEMITC_OK == status)
        {
            /* read event */
            buf_size = SYSTEMITC_API_MAX_PAYLOAD_SIZE;
            status = SYSTEMITC_API_ReadEvent(&g_Cmdc_HttpResponseQueue, &event, buf, &buf_size);

            if (SYSTEMITC_OK == status)
            {
                switch(event)
                {
                    case CMDC_ITC_HTTP_WRITE_CB:
                    {
                        (void)memcpy(&lHttpResponse, buf, sizeof(Cmdc_HttpResponse_t));
                        if (Cmdc_HandleHttpResponse(&lHttpResponse) != CMDC_API_STATUS_OK)
                        {
                            CMDC_LOG_ERROR(("Cmdc_HandleHttpResponse failed"));
                        }
                        break;
                    }
                    case CMDC_ITC_HTTP_ASYNC_NOTIFICATION_CB:
                    {
                        (void)memcpy(&lHttpAsyncNotification, buf, sizeof(Cmdc_HttpAsync_t));
                        if( lHttpAsyncNotification.pUserData != NULL )
                        {
                            if( CMDC_HTTP_USERDATA_V1 == ((Cmdc_Http_UserData_t *)(lHttpAsyncNotification.pUserData))->uiUserDataType )
                            {
                                if(Cmdc_HandleHttpAsync(&lHttpAsyncNotification) != CMDC_API_STATUS_OK)
                                {
                                    CMDC_LOG_ERROR(("Cmdc_HandleHttpAsync failed"));
                                }
                            }
                            else if( CMDC_HTTP_USERDATA_V2 == ((Cmdc_Http_UserData_t *)(lHttpAsyncNotification.pUserData))->uiUserDataType )
                            {
    /*Newly added, for a scinaio of setting up filter and performing the request
      after CANCEL has been given to the request
      We will lock here till parsing is completed for the request, so that client
      not try to reset filters and perform request on same session handle.
      */
                                if(SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_THR_MutexLock(&cmdcRequestConfgMutex))
                                {
                                    if (Cmdc_HandleHttpAsyncV2(&lHttpAsyncNotification) != CMDC_API_STATUS_OK)
                                    {
                                        CMDC_LOG_ERROR(("Cmdc_HandleHttpAsyncV2 failed"));
                                    }

                                    if (SYSTEMUTIL_THR_MutexUnlock(&cmdcRequestConfgMutex) != SYSTEMUTIL_STATUS_OK)
                                    {
                                        CMDC_LOG_ERROR(("Failed to unlock mutex"));
                                        status = CMDC_API_STATUS_FAILED;
                                    }
                                }
                                else
                                {
                                    CMDC_LOG_ERROR(("Failed to lock mutex"));
                                    status = CMDC_API_STATUS_FAILED;
                                }
                            }
                            else
                            {
                                /* MISRA */
                                CMDC_LOG_INFO(("user data type undefined"));
                            }
                        }
                        break;
                    }
                    case CMDC_ITC_CACHE_SEND_RESPONSE:
                    {
                        (void)memcpy(&lCacheResponse, buf, sizeof(Cmdc_CacheResponse_t));
                        lCacheResponse.callback(lCacheResponse.requestHandle, lCacheResponse.user_tag, CMDC_API_STATUS_OK, lCacheResponse.response);
                        break;
                    }
                    case CMDC_ITC_CACHE_SEND_AND_DELETE_RESPONSE:
                    {
                        (void)memcpy(&lCacheResponse, buf, sizeof(Cmdc_CacheResponse_t));
                        lCacheResponse.callback(lCacheResponse.requestHandle, lCacheResponse.user_tag, CMDC_API_STATUS_OK, lCacheResponse.response);
                        if (lCacheResponse.response->total != 0U)
                        {
                            CMDC_FREE (lCacheResponse.response->response_tag.classification_hierarchy_response.hierarchy_classification);
                        }
                        CMDC_FREE(lCacheResponse.response);
                        break;
                    }
                    case CMDC_ITC_AVAILABILITY_STATUS_NOTIFICATION:
                    {
                        (void)memcpy(&lAvailableStatus, buf, sizeof(CMDC_API_AvailabilityStatus_t));
                        if( CMDC_API_UNDEF != lAvailableStatus )
                        {
                            if(CMDC_API_STATUS_OK != CMDC_Notify_Clients(lAvailableStatus))
                            {
                                CMDC_LOG_ERROR(("CMDC_Notify_Clients failed"));
                            }
                        }
                        break;
                    }
                    case CMDC_ITC_HTTP_COOKIE_NOTIFICATION:
                    {
                        uint8_t* value = NULL;
                        if(NULL != g_offerCookieListener)
                        {
                            if(CMDC_API_STATUS_OK == CMDC_GetCookie(CMDC_COOKIE_TYPE_OFFER, &value))
                            {
                                cookie_len = strlen((char*)value);
                                g_offerCookieListener(value,cookie_len);
                                CMDC_FREE(value);
                            }
                            else
                            {
                                CMDC_LOG_ERROR(("Failed to get cookie"));
                                status = CMDC_API_STATUS_FAILED;
                            }
                        }
                        else
                        {
                            CMDC_LOG_ERROR(("callback not set"));
                            status = CMDC_API_STATUS_FAILED;
                        }
                        break;
                    }
                    default:
                    {
                        CMDC_LOG_ERROR(("ITC_ReadEvent() ERROR 0x%x", status));
                        status = CMDC_API_STATUS_FAILED;
                        break;
                    }
                }

              }

            }
            else
            {
                CMDC_LOG_ERROR(("ITC_ReadEvent() ERROR 0x%x", status));
            }
        }

    (void)SYSTEMUTIL_THR_CondSignal(&cmdcCondition);
    SYSTEMUTIL_THR_Exit(0);

    CMDC_FN_EXIT(status);
    return NULL;
}



void Cmdc_HttpAsyncNotificationCB(HTTP_API_Handle_t *sessionHandle,
                                  HTTP_API_ASYNC_Event_t event,
                                  SYSTEM_STATUS status,
                                  void *userData)
{
    Cmdc_HttpAsync_t lHttpAsync = {HTTP_API_ASYNC_EVENT_UNDEF};

    CMDC_FN_ENTRY("Cmdc_HttpAsyncNotificationCB");

    CMDC_LOG_INFO(("event = %d", event));

    lHttpAsync.httpSessionHdl   = sessionHandle;
    lHttpAsync.event            = event;
    lHttpAsync.status           = status;
    lHttpAsync.pUserData        = (Cmdc_Http_UserData_t *) userData;

    if (SYSTEMITC_API_PostEvent(&g_Cmdc_HttpResponseQueue,
                                CMDC_ITC_HTTP_ASYNC_NOTIFICATION_CB,
                                (void *)&lHttpAsync,
                                sizeof(Cmdc_HttpAsync_t)) != SYSTEMITC_OK)
    {
        CMDC_LOG_ERROR(("Failed to post HTTP_ASYNC_NOTIFICATION_CB event"));
    }

    CMDC_FN_EXIT(0);
}



size_t Cmdc_CookieHeadersCB(const char *buffer, size_t size, size_t nitems, void *outstream)
{

    size_t lBytes = 0U;
    Cmdc_HttpCookieHeader_t lHttpAsyncCookieHeader;

    CMDC_FN_ENTRY("Cmdc_CookieHeadersCB");

    lBytes = size * nitems;
    if((lBytes == 0) || (buffer == NULL ))
    {
        CMDC_LOG_INFO(("zero buffer size"));
    }
    else
    {
        if(0 == strncmp(CMDC_OFFER_COOKIE_HEADER, buffer, CMDC_COOKIE_HEADER_LEN))
        {
            /*Presently CMDC-C is maintaining only offer Cookie to itself.*/
            if(CMDC_API_STATUS_OK != CMDC_SetCookie(CMDC_COOKIE_TYPE_OFFER ,(uint8_t*)buffer))
            {
                CMDC_LOG_ERROR(("Failed to Set Cookie in CMDC-Client"));
            }
            else /*Post an event*/
            {
                lHttpAsyncCookieHeader.httpSessionHdl = (HTTP_API_Handle_t *)outstream;
                if (SYSTEMITC_API_PostEvent(&g_Cmdc_HttpResponseQueue,
                                            CMDC_ITC_HTTP_COOKIE_NOTIFICATION,
                                            (void *)&lHttpAsyncCookieHeader,
                                            sizeof(Cmdc_HttpCookieHeader_t)) != SYSTEMITC_OK)
                {
                    CMDC_LOG_ERROR(("Failed to post CMDC_ITC_HTTP_COOKIE_NOTIFICATION event"));
                }
            }
        }
    }
    CMDC_FN_EXIT(0);
    return lBytes;
}


size_t Cmdc_HttpWriteCB(const char *buffer, size_t size, size_t nitems, void *outstream)
{
    size_t                  lBytes                  = 0U;
    uint8_t                 *lHttpResponseBuffer    = NULL;
    Cmdc_HttpResponse_t     lHttpResponse           = {0U};

    CMDC_FN_ENTRY("Cmdc_HttpWriteCB");

    lBytes = size * nitems;
    CMDC_LOG_INFO(("size= %d, nitems = %d, bytes = %d, httpSessionHdl = 0x%x", size, nitems, lBytes, outstream));

    if(lBytes == 0)
    {
        CMDC_LOG_INFO(("zero buffer size"));
    }
    else if((lHttpResponseBuffer = (uint8_t *)CMDC_MALLOC((uint32_t)lBytes)) == NULL)
    {
        CMDC_LOG_ERROR(("CMDC_MALLOC failed; size = %d", lBytes));
        /*
        Setting lBytes to 0, makes HTTP to abort this session and Send an HTTP_API_ASYNC_EVENT_ERROR.
        Any chunks allocated for this session before this, will be deleted in the HTTP_API_ASYNC_EVENT_ERROR handling
        */
        lBytes = 0U;
    }
    else
    {
        (void)memcpy(lHttpResponseBuffer, buffer, lBytes);
        lHttpResponse.httpSessionHdl    = (HTTP_API_Handle_t *)outstream;
        lHttpResponse.responseBuffer    = lHttpResponseBuffer;
        lHttpResponse.bufferSize        = (uint32_t)lBytes;

        if (SYSTEMITC_API_PostEvent(&g_Cmdc_HttpResponseQueue,
                                    CMDC_ITC_HTTP_WRITE_CB,
                                    (void *)&lHttpResponse,
                                    sizeof(Cmdc_HttpResponse_t)) != SYSTEMITC_OK)
        {
            CMDC_LOG_ERROR(("Failed to post HTTP_WRITE_CB event"));

            /* Free the allocated memory incase of error */
            if(NULL != lHttpResponseBuffer)
            {
                CMDC_FREE(lHttpResponseBuffer);
                lHttpResponseBuffer = NULL;
            }
            lBytes = 0U;
        }
    }

    CMDC_FN_EXIT(0);
    return lBytes;
}

static SYSTEM_STATUS Cmdc_HttpResponseListCreate(SYSTEMUTIL_DLIST_List_t *httpResponseList)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;

    CMDC_FN_ENTRY("Cmdc_HttpResponseListCreate");

    if (Cmdc_ListCreate(httpResponseList, CMDC_MAX_HTTP_RESPONSES) != CMDC_API_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Cmdc_ListCreate failed"));
    }
    else
    {
        CMDC_LOG_INFO(("Http response successfully created"));
        status = CMDC_API_STATUS_OK;
    }

    CMDC_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS Cmdc_HttpResponseListDestroy(SYSTEMUTIL_DLIST_List_t httpResponseList)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;

    CMDC_FN_ENTRY("Cmdc_HttpResponseListDestroy");

    if (Cmdc_ListDestroy(httpResponseList) != CMDC_API_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Cmdc_ListCreate failed"));
    }
    else
    {
        CMDC_LOG_INFO(("Http response list successfully destroyed"));
        status = CMDC_API_STATUS_OK;
    }

    CMDC_FN_EXIT(status);
    return status;
}

static void Cmdc_Cleanup(const Cmdc_HttpAsync_t *httpAsync)
{
    Cmdc_Post_Payload_t *postBodyData = NULL;

    if(httpAsync->pUserData != NULL)
    {
        postBodyData = httpAsync->pUserData->postBodyData;
        if(postBodyData != NULL)
        {
            releaseRenderedText(postBodyData->payload);
            CMDC_FREE(postBodyData);
        }

        CMDC_FREE(httpAsync->pUserData);
    }
}


static SYSTEM_STATUS Cmdc_HTTPAsyncDownloadSucceeded(const Cmdc_HttpAsync_t *httpAsync, CMDC_Request_Data_Instance *pReqDataInfo, uint32_t http_code )
{
    SYSTEM_STATUS               status              = CMDC_API_STATUS_FAILED;
    SYSTEM_STATUS               cbStatus            = CMDC_API_STATUS_FAILED;
    uint8_t                     *buffer             = NULL;
    CMDC_API_Notify_Response_t  tNotifyResponse     = {0U};
    CMDC_STATE                  previous_state      = CMDC_STATE_INVALID;

    CMDC_FN_ENTRY("Cmdc_HTTPAsyncDownloadSucceeded");

    /* Ideally State change should happen to PROCESS_DATA
       Once we are in PARSE_DATA, CANCEL/DESTROY will not be calling HTTP Session Destroy */
    if(CMDC_API_STATUS_OK == attempt_to_state_Change(CMDC_HTTP_ASYNC_GET_REQUEST_HDL(httpAsync),
                                                      httpAsync->httpSessionHdl,
                                                      CMDC_EVENT_PARSE_DATA,
                                                      &previous_state) )
    {
        if(Cmdc_GetHttpResponseBuffer(httpAsync->httpSessionHdl, &buffer) != CMDC_API_STATUS_OK)
        {
            CMDC_LOG_WARN(("Cmdc_GetHttpResponseBuffer failed"));
        }

        if(Cmdc_DeleteHttpResponse(httpAsync->httpSessionHdl) != CMDC_API_STATUS_OK)
        {
            CMDC_LOG_WARN(("Cmdc_DeleteHttpResponse failed"));
        }

        if(NULL != buffer) /*check if buffer has been successfull filled*/
        {
#if PRINT_FULL_BUFFER
            CMDC_LOG_MIL(("Request handle = %0x", CMDC_HTTP_ASYNC_GET_REQUEST_HDL(httpAsync)));
            CMDC_PRINT_FULL_BUFFER("Response", buffer);
#else
            CMDC_LOG_MIL(("Request handle = %0x, %u, Response: %s", CMDC_HTTP_ASYNC_GET_REQUEST_HDL(httpAsync), http_code, buffer));
#endif
            cbStatus = Cmdc_HandleResponseV2(pReqDataInfo,
                                             buffer,
                                             &tNotifyResponse,
                                             http_code);

            CMDC_FREE(buffer);
            buffer = NULL;
        }
#ifdef TEST_STATE_MACHINE_SCINARIO_3
        CMDC_LOG_ERROR(("TEST_STATE_MACHINE_SCINARIO_3 : Before lock testSMMutex\n"));
        lockTestSMMutex();
        CMDC_LOG_ERROR(("TEST_STATE_MACHINE_SCINARIO_3: After lock testSMMutex\n"));
        unlockTestSMMutex();
#endif
/* State change to Notify Client */
        if(CMDC_API_STATUS_OK == attempt_to_state_Change(CMDC_HTTP_ASYNC_GET_REQUEST_HDL(httpAsync),
                                                         httpAsync->httpSessionHdl,
                                                         CMDC_EVENT_NOTIFY_RESPONSE,
                                                         &previous_state) )
        {
            tNotifyResponse.user_tag        = pReqDataInfo->req_config_params.user_tag;
            tNotifyResponse.request_handle  = CMDC_HTTP_ASYNC_GET_REQUEST_HDL(httpAsync);
            tNotifyResponse.status          = cbStatus;
            tNotifyResponse.responseType    = pReqDataInfo->req_config_params.reqId;


            /* Call back to the client */
            pReqDataInfo->req_config_params.callback(&tNotifyResponse);
            CMDC_LOG_INFO(("client successfully notified"));
#if CMDC_REQ_RESP_DBG
            if((tNotifyResponse.response_handle != 0U) && (pReqDataInfo->clientHdl != 0U))
            {
                CMDC_LOG_MIL(("MEMDBG:CRTRSP: %0x Reqhdl = %0x %s", tNotifyResponse.response_handle, CMDC_HTTP_ASYNC_GET_REQUEST_HDL(httpAsync), Cmdc_GetClientName(pReqDataInfo->clientHdl)));
            }
#endif

            /* ULive01287729: [VIASAT-OTT] [MAIN] Box crashes on boot-up with OTT CI build */
            if(tNotifyResponse.error_response != NULL)
            {
                Free_Error_Response(tNotifyResponse.error_response);

                CMDC_FREE(tNotifyResponse.error_response);
                tNotifyResponse.error_response = NULL;
            }
            status = CMDC_API_STATUS_OK;

            /* Panorma notification */
            if((cbStatus != CMDC_API_STATUS_OK) && (pReqDataInfo->clientHdl != 0U)/*CMDC self request failure needn't be notified*/)
            {
                CMDC_RegisteredClient_t  registeredClient = {0};

                if(Cmdc_GetClient(pReqDataInfo->clientHdl, &registeredClient) != CMDC_API_STATUS_OK )
                {
                    CMDC_LOG_ERROR(("Failed to CMDC_GetClient"));
                }
                else if (SYSTEMUTIL_THR_MutexLock(&cmdcMonitorErrMutex) != SYSTEMUTIL_STATUS_OK)
                {
                    CMDC_LOG_ERROR(("Failed to lock mutex"));
                }
                else
                {
                    if (g_monitorErrCallback != NULL)
                    {
                        /* notify the error to the user */
                         (g_monitorErrCallback)(tNotifyResponse.error_response,
                                                http_code,
                                                registeredClient.componentName);
                    }

                    if (SYSTEMUTIL_THR_MutexUnlock(&cmdcMonitorErrMutex) != SYSTEMUTIL_STATUS_OK)
                    {
                        CMDC_LOG_ERROR(("Failed to Unlock mutex"));
                    }
                }
            }

#ifdef TEST_STATE_MACHINE_SCINARIO_1
            CMDC_LOG_ERROR(("TEST_STATE_MACHINE_SCINARIO_1 : Before lock testSMMutex\n"));
            lockTestSMMutex();
            CMDC_LOG_ERROR(("TEST_STATE_MACHINE_SCINARIO_1: After lock testSMMutex\n"));
            unlockTestSMMutex();
#endif

            /* If everything went well, lets move the request to READY state for re-use
            We will need to reset a couple of things like the httpSessionHandle and such */
            if(pReqDataInfo->httpSessionHdl)
            {
                HTTP_API_SessionDestroy(pReqDataInfo->httpSessionHdl);
                pReqDataInfo->httpSessionHdl = NULL;
            }

            if(CMDC_API_STATUS_OK != attempt_to_state_Change(CMDC_HTTP_ASYNC_GET_REQUEST_HDL(httpAsync),
                                                             NULL,
                                                             CMDC_EVENT_RESPONSE_NOTIFIED,
                                                             &previous_state))
            {
                /*If the request has been destroyed before/during notifying the client
                request need to get destroyed.*/
                if(CMDC_STATE_PENDING_DESTROY == previous_state)
                {
                    if(CMDC_API_STATUS_OK != (status = CMDC_RCM_Request_Destroy(CMDC_HTTP_ASYNC_GET_REQUEST_HDL(httpAsync))))
                    {
                        CMDC_LOG_ERROR(("Request Destroy FAILED!"));
                    }
                    else
                    {
                        CMDC_LOG_INFO(("Request is destroyed succesfully"));
                    }
                }
                else
                {
                    CMDC_LOG_WARN(("Request is not in PENDING_DESTROY State."));
                }
            }

            Cmdc_Cleanup(httpAsync);
        }
        else
        {
             /* Couldnt go to NOTIFY CLIENT : CANCEL/DESTROY Could have been called when we
                were parsing. In this case HTTP_CANCEL_Download() would not have been called,
                so we need to explicitly Destroy the HTTP Session(no Call back form HTTP will
                be given when destroying, only when cancelling). No Need to remove the chunk
                buffers as they would have been removed before parsing */
             if(CMDC_API_STATUS_OK == Cmdc_Rcm_ResetRequestHttpHandle(CMDC_HTTP_ASYNC_GET_REQUEST_HDL(httpAsync), httpAsync->httpSessionHdl))
             {
                 CMDC_LOG_INFO(("Cmdc_Rcm_ResetRequestHttpHandle succesfull"));
             }

             HTTP_API_SessionDestroy(httpAsync->httpSessionHdl);

             Cmdc_Cleanup(httpAsync);

             if(tNotifyResponse.error_response != NULL)
             {
                 Free_Error_Response(tNotifyResponse.error_response);

                 CMDC_FREE(tNotifyResponse.error_response);
                 tNotifyResponse.error_response = NULL;
             }

             CMDC_ResponseMgr_Response_Destroy(tNotifyResponse.response_handle);

            /*If the request has been destroyed befor notifying the client
               Request need to get destroyed.*/
             if(CMDC_STATE_PENDING_DESTROY == previous_state)
             {
                 if(CMDC_API_STATUS_OK != (status = CMDC_RCM_Request_Destroy(CMDC_HTTP_ASYNC_GET_REQUEST_HDL(httpAsync))))
                 {
                    CMDC_LOG_ERROR(("Request Destroy FAILED!"));
                 }
             }
             else
             {
                CMDC_LOG_WARN(("Response removed succesfully, Request is not in PENDING_DESTROY State."));
             }
        }
    }
    else
    {
        /* Couldnt go to PARSE_DATA : CANCEL/DESTROY Could have been called.
        Or this must be the response for some other HTTP Session which was
        previously associated with this request
        HTTP_API_SessionCancelDownload() would have been called in both CANCEL and DESTROY
        This will produce the CANCEL_DOWNLOAD event, where cleanup will be done.*/
        CMDC_LOG_ERROR(("Cancel/Destroy has been given could not parse."));
        if(Cmdc_DeleteHttpResponse(httpAsync->httpSessionHdl) != CMDC_API_STATUS_OK)
        {
            CMDC_LOG_ERROR(("Cmdc_DeleteHttpResponse failed"));
        }

        if(CMDC_API_STATUS_OK == Cmdc_Rcm_ResetRequestHttpHandle(CMDC_HTTP_ASYNC_GET_REQUEST_HDL(httpAsync), httpAsync->httpSessionHdl))
        {
            CMDC_LOG_INFO(("Cmdc_Rcm_ResetRequestHttpHandle succesfull"));
        }

        HTTP_API_SessionDestroy(httpAsync->httpSessionHdl);

        Cmdc_Cleanup(httpAsync);
    }

    CMDC_FN_EXIT(status);
    return status;
}


static SYSTEM_STATUS Cmdc_HTTPAsyncDownloadError(const Cmdc_HttpAsync_t *httpAsync, CMDC_Request_Data_Instance *pReqDataInfo,uint32_t http_code )
{
    SYSTEM_STATUS                   status              = CMDC_API_STATUS_FAILED;
    CMDC_API_Notify_Response_t      tNotifyResponse     = {0U};
    CMDC_STATE previous_state = CMDC_STATE_INVALID;

    CMDC_FN_ENTRY("Cmdc_HTTPAsyncDownloadError");

    if(Cmdc_DeleteHttpResponse(httpAsync->httpSessionHdl) != CMDC_API_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Cmdc_DeleteHttpResponse failed"));
    }

    if(CMDC_API_STATUS_OK == attempt_to_state_Change(CMDC_HTTP_ASYNC_GET_REQUEST_HDL(httpAsync),
                                                      httpAsync->httpSessionHdl,
                                                      CMDC_EVENT_PARSE_DATA,
                                                      &previous_state))
    {
        if(CMDC_API_STATUS_OK == attempt_to_state_Change(CMDC_HTTP_ASYNC_GET_REQUEST_HDL(httpAsync),
                                                          httpAsync->httpSessionHdl,
                                                          CMDC_EVENT_NOTIFY_RESPONSE,
                                                          &previous_state))
        {
            tNotifyResponse.responseType    = pReqDataInfo->req_config_params.reqId;
            tNotifyResponse.user_tag        = pReqDataInfo->req_config_params.user_tag;
            tNotifyResponse.request_handle  = CMDC_HTTP_ASYNC_GET_REQUEST_HDL(httpAsync);

            if(httpAsync->status == HTTP_API_E_OPERATION_TIMEOUTED)
            {
                tNotifyResponse.status = CMDC_API_STATUS_TIMEOUT;
                CMDC_LOG_ERROR(("HTTP timeout occurred"));
            }
            else
            {
                CMDC_API_Error_Response_t error_response;
                CMDC_RegisteredClient_t  registeredClient = {0};

                CMDC_LOG_ERROR(("HTTP Failed"));

                /*For selfinitiatedCatlogueid request the client id is set to zero
                  we needn't to notify this failure to the panorama */
                if(pReqDataInfo->clientHdl != 0U)
                {
                    tNotifyResponse.status = CMDC_API_STATUS_FAILED;
                    initErrorResponse(&error_response);

                    if(Cmdc_GetClient(pReqDataInfo ->clientHdl, &registeredClient) != CMDC_API_STATUS_OK )
                    {
                        CMDC_LOG_ERROR(("CMDC_GetClient Failed"));
                    }
                    else if (SYSTEMUTIL_THR_MutexLock(&cmdcMonitorErrMutex) != SYSTEMUTIL_STATUS_OK)
                    {
                        CMDC_LOG_ERROR(("Failed to lock mutex"));
                    }
                    else
                    {
                        if (g_monitorErrCallback != NULL)
                        {
                            /* notify the error to the user */
                             (g_monitorErrCallback) ( &error_response,
                                                        http_code,
                                                        registeredClient.componentName);
                        }

                        if (SYSTEMUTIL_THR_MutexUnlock(&cmdcMonitorErrMutex) != SYSTEMUTIL_STATUS_OK)
                        {
                            CMDC_LOG_ERROR(("Failed to Unlock mutex"));
                        }
                    }
                }
            }

            /* Call back to the client */
            pReqDataInfo->req_config_params.callback(&tNotifyResponse);

            if(pReqDataInfo->httpSessionHdl)
            {
                HTTP_API_SessionDestroy(pReqDataInfo->httpSessionHdl);
                pReqDataInfo->httpSessionHdl = NULL;
            }

            if(CMDC_API_STATUS_OK != attempt_to_state_Change( CMDC_HTTP_ASYNC_GET_REQUEST_HDL(httpAsync),
                                                              NULL,
                                                              CMDC_EVENT_RESPONSE_NOTIFIED,
                                                              &previous_state) )
            {

/*If the request has been destroyed before/during notifying the client
Request need to get destroyed.*/
                if(CMDC_STATE_PENDING_DESTROY == previous_state)
                {
                    if(CMDC_API_STATUS_OK != (status = CMDC_RCM_Request_Destroy(CMDC_HTTP_ASYNC_GET_REQUEST_HDL(httpAsync))))
                    {
                        CMDC_LOG_ERROR(("Request Destroy FAILED!"));
                    }
                }
                else
                {
                    CMDC_LOG_WARN(("Response removed succesfully, Request is not in PENDING_DESTROY State."));
                }
            }

            Cmdc_Cleanup(httpAsync);
        }
        else
        {

            /* Couldnt go to NOTIFY CLIENT : CANCEL/DESTROY Could have been called when we were parsing.*/
            /* In this case HTTP_CANCEL_Download() would not have been called,
            so we need to explicitly Destroy the HTTP Session(no Call back form HTTP will be given
            when destroying, only when cancelling). No Need to remove the chunk buffers as they would
            have been removed before parsing */
            if(CMDC_API_STATUS_OK == Cmdc_Rcm_ResetRequestHttpHandle(CMDC_HTTP_ASYNC_GET_REQUEST_HDL(httpAsync), httpAsync->httpSessionHdl))
            {
                CMDC_LOG_INFO(("Cmdc_Rcm_ResetRequestHttpHandle succesfull"));
            }

            HTTP_API_SessionDestroy(httpAsync->httpSessionHdl);

            Cmdc_Cleanup(httpAsync);
        }
    }
    else
    {
        /* Couldnt go to PARSE_DATA : CANCEL/DESTROY Could have been called.
        Or this must be the response for some other HTTP Session which was
        previously associated with this request */
        /* HTTP_API_SessionCancelDownload() would have been called in both CANCEL and DESTROY
        This will produce the CANCEL_DOWNLOAD event, where cleanup will be done.*/
        if(CMDC_API_STATUS_OK == Cmdc_Rcm_ResetRequestHttpHandle(CMDC_HTTP_ASYNC_GET_REQUEST_HDL(httpAsync), httpAsync->httpSessionHdl))
        {
            CMDC_LOG_INFO(("Cmdc_Rcm_ResetRequestHttpHandle succesfull"));
        }
        HTTP_API_SessionDestroy(httpAsync->httpSessionHdl);

        Cmdc_Cleanup(httpAsync);

        CMDC_LOG_ERROR(("Cancel/Destroy has been given could not parse."));
    }


    status = CMDC_API_STATUS_OK;

    CMDC_FN_EXIT(status);
    return status;
}


static SYSTEM_STATUS Cmdc_HTTPAsyncDownloadCancelled(const Cmdc_HttpAsync_t *httpAsync, CMDC_Request_Data_Instance *pReqDataInfo,uint32_t http_code )
{
    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;

    CMDC_FN_ENTRY("Cmdc_HTTPAsyncDownloadCancelled");

    CMDC_LOG_INFO(("Http session succesfully cancelled"));

    /* If any data was received before the request was cancelled, remove the response buffer */
    if (Cmdc_DeleteHttpResponse(httpAsync->httpSessionHdl) != CMDC_API_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Cmdc_DeleteHttpResponse failed"));
    }

    if(CMDC_API_STATUS_OK == Cmdc_Rcm_ResetRequestHttpHandle(CMDC_HTTP_ASYNC_GET_REQUEST_HDL(httpAsync), httpAsync->httpSessionHdl))
    {
        CMDC_LOG_INFO(("Cmdc_Rcm_ResetRequestHttpHandle succesfull"));
    }

    HTTP_API_SessionDestroy(httpAsync->httpSessionHdl);
    Cmdc_Cleanup(httpAsync);

    status = CMDC_API_STATUS_OK;

    CMDC_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS Cmdc_HandleHttpAsyncV2(const Cmdc_HttpAsync_t *httpAsync)
{
    SYSTEM_STATUS              status        = CMDC_API_STATUS_FAILED;
    CMDC_Request_Data_Instance *pReqDataInfo = NULL;
    uint32_t                   http_code     = 0U;

    CMDC_FN_ENTRY("Cmdc_HandleHttpAsyncV2");

    CMDC_LOG_MIL(("event = %d, requesthandle = 0x%0x, clientHdl = 0x%x httpSessionHdl = %p", httpAsync->event, CMDC_HTTP_ASYNC_GET_REQUEST_HDL(httpAsync), CMDC_HTTP_ASYNC_GET_CLIENT_HDL(httpAsync), httpAsync->httpSessionHdl));

#ifdef TEST_STATE_MACHINE_SCINARIO_5
        CMDC_LOG_ERROR(("TEST_STATE_MACHINE_SCINARIO_5 : Before lock testSMMutex\n"));
        lockTestSMMutex();
        CMDC_LOG_ERROR(("TEST_STATE_MACHINE_SCINARIO_5: After lock testSMMutex\n"));
        unlockTestSMMutex();
#endif

    /* Common in all cases */
    if(HTTP_API_GetInfo(httpAsync->httpSessionHdl, HTTP_API_INFO_RESPONSE_CODE, &http_code) != HTTP_API_E_OK)
    {
        CMDC_LOG_INFO(("HTTP_API_GetInfo failed"));
    }

    if(CMDC_RCM_GetRequestInfo(CMDC_HTTP_ASYNC_GET_REQUEST_HDL(httpAsync), &pReqDataInfo) != CMDC_API_STATUS_OK)
    {
        CMDC_LOG_ERROR(("CMDC_RCM_GetRequestInfo failed"));
        if(Cmdc_DeleteHttpResponse(httpAsync->httpSessionHdl) != CMDC_API_STATUS_OK)
        {
            CMDC_LOG_ERROR(("Cmdc_DeleteHttpResponse failed"));
        }

        HTTP_API_SessionDestroy(httpAsync->httpSessionHdl);

        Cmdc_Cleanup(httpAsync);
    }
    else
    {
        CMDC_LOG_INFO(("http_code = %d", http_code));

        switch(httpAsync->event)
        {
            case HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED:
            {
                if(CMDC_API_STATUS_OK == Cmdc_HTTPAsyncDownloadSucceeded(httpAsync,
                                                                         pReqDataInfo,
                                                                         http_code))
                {
                    status = CMDC_API_STATUS_OK;
                }
                else
                {
                    status = CMDC_API_STATUS_FAILED;
                }
                break;
            }
            case HTTP_API_ASYNC_EVENT_ERROR:
            {
                if(CMDC_API_STATUS_OK == Cmdc_HTTPAsyncDownloadError(httpAsync,
                                                                     pReqDataInfo,
                                                                     http_code))
                {
                    status = CMDC_API_STATUS_OK;
                }
                else
                {
                    status = CMDC_API_STATUS_FAILED;
                }
                break;
            }
            case HTTP_API_ASYNC_EVENT_DOWNLOAD_CANCELED:
            {
                if(CMDC_API_STATUS_OK == Cmdc_HTTPAsyncDownloadCancelled(httpAsync,
                                                                         pReqDataInfo,
                                                                         http_code))
                {
                    status = CMDC_API_STATUS_OK;
                }
                else
                {
                    status = CMDC_API_STATUS_FAILED;
                }
                break;
            }
            default:
            {
                CMDC_LOG_ERROR(("Http async event no special action sending error to client  -> %d http_code -> %d",httpAsync->event,http_code));
                if(CMDC_API_STATUS_OK == Cmdc_HTTPAsyncDownloadError(httpAsync,
                                                                     pReqDataInfo,
                                                                     http_code))
                {
                    status = CMDC_API_STATUS_OK;
                }
                else
                {
                    status = CMDC_API_STATUS_FAILED;
                }
                             
                
                break;
            }
        }
    }


    CMDC_FN_EXIT(status);
    return status;
}




static SYSTEM_STATUS Cmdc_DelayedRequestThreadTerm(void)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;

    CMDC_FN_ENTRY("Cmdc_DelayedRequestThreadTerm");

    thread_delayed_request_shutdown = true;
    if (SYSTEMITC_API_PostEvent(&g_Cmdc_DelayedRequestQueue,
                                CMDC_ITC_EVENT_CLOSE,
                                "dead",
                                sizeof("dead")) != SYSTEMITC_OK)
    {
        CMDC_LOG_ERROR(("Failed to post HTTP_ASYNC_NOTIFICATION_CB event"));
    }
    (void)SYSTEMUTIL_THR_CondWait(&cmdcConditionDelayedRequest, NULL);

    if (SYSTEMITC_API_DeleteEventQueue(&g_Cmdc_DelayedRequestQueue) != SYSTEMITC_OK)
    {
        CMDC_LOG_ERROR(("Failed to delete Event Queue"));
    }
    else
    {
        CMDC_LOG_INFO(("Successfully destroyed Delayed request thread"));
        status = CMDC_API_STATUS_OK;
    }

    CMDC_FN_EXIT(status);
    return status;
}
#ifdef HEADEND_METADATA_CMDC_LEGACY
static bool Cmdc_NeedRetry(Cmdc_Http_Request_Method_t httpRequestMethod,SYSTEM_STATUS httpStatus,uint32_t http_code,uint8_t remainingAttempts)
{
    bool needRetry = false;
    CMDC_FN_ENTRY("Cmdc_NeedRetry");

    if (httpRequestMethod != CMDC_HTTP_REQUEST_METHOD_GET)
    {
        CMDC_LOG_INFO(("retry mechanism is applicable only for HTTP GET method"));
    }
    else if (remainingAttempts == 0)
    {
        CMDC_LOG_INFO(("No more remaining attempts"));
    }
    else if (httpStatus != HTTP_API_E_OK)
    {
        CMDC_LOG_WARN(("HTTP status=0x%x. ",httpStatus));
        needRetry = true;
    }
    else
    {
        switch (http_code)
        {
        case 500:
        case 503: /* TODO. add a retry interval for this code. */
        case 504:
            needRetry = true;
            break;
        default:
            break;
        }
    }

    CMDC_FN_EXIT(needRetry);
    return needRetry;
}

static SYSTEM_STATUS Cmdc_HandleHttpAsync(const Cmdc_HttpAsync_t *httpAsync)
{
    SYSTEM_STATUS                   status              = CMDC_API_STATUS_FAILED;
    SYSTEM_STATUS                   cbStatus            = CMDC_API_STATUS_OK;
    uint8_t                         *buffer             = NULL;
    CMDC_API_Response_t             lResponse           = {0U};
    CMDC_RegisteredClient_t         lRegisteredClient   = {0};
    Cmdc_ClientRequest_t            *lClientRequest     = NULL;
    SYSTEMUTIL_DLIST_ListNode_t     node                = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    CMDC_API_UserTag                userTag             = 0U;
    uint32_t                        http_code           = 0U;
    Cmdc_Http_UserData_t            userData;
    SYSTEM_STATUS                   httpStatus;
    bool                            needRetry = false;

    CMDC_FN_ENTRY("Cmdc_HandleHttpAsync");

    CMDC_LOG_INFO(("event = %d, status = %d, clientHdl = 0x%x", httpAsync->event, httpAsync->status, CMDC_HTTP_ASYNC_GET_CLIENT_HDL(httpAsync)));

    if(HTTP_API_GetInfo(httpAsync->httpSessionHdl, HTTP_API_INFO_RESPONSE_CODE, &http_code) != HTTP_API_E_OK)
    {
        CMDC_LOG_INFO(("HTTP_API_GetInfo failed"));
    }
    CMDC_LOG_INFO(("http_code = %d", http_code));

    switch(httpAsync->event)
    {
        case HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED:
            if(Cmdc_GetClient(CMDC_HTTP_ASYNC_GET_CLIENT_HDL(httpAsync), &lRegisteredClient) != CMDC_API_STATUS_OK)
            {
                CMDC_LOG_ERROR(("Cmdc_GetClient failed"));
            }
            else if((node = SYSTEMUTIL_DLIST_Find(lRegisteredClient.requestList, httpAsync->httpSessionHdl, Cmdc_RequestListCompareHttpSessionHdl))
                                                  == SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
            {
                CMDC_LOG_ERROR(("SYSTEMUTIL_DLIST_Find failed"));
            }
            else if ((lClientRequest = (Cmdc_ClientRequest_t *)SYSTEMUTIL_DLIST_NodeGet(node)) == NULL)
            {
                CMDC_LOG_ERROR(("SYSTEMUTIL_DLIST_NodeGet failed"));
            }
            else if (Cmdc_NeedRetry(lClientRequest->httpRequestMethod,httpAsync->status,http_code,httpAsync->pUserData->remainingAttempts))
            {
                CMDC_LOG_WARN(("Need a retry. http code = %d. %d remaining",http_code,httpAsync->pUserData->remainingAttempts));
                httpAsync->pUserData->remainingAttempts--;
                needRetry = true;

                if (Cmdc_DeleteHttpResponse(httpAsync->httpSessionHdl) != CMDC_API_STATUS_OK)
                {
                    CMDC_LOG_ERROR(("Cmdc_DeleteHttpResponse failed"));
                }

                /* re-send the request */
                userData.uiUserDataType = CMDC_HTTP_USERDATA_V1;
                userData.tUserData.tClientHdl = httpAsync->pUserData->tUserData.tClientHdl;
                userData.lRequestURL = httpAsync->pUserData->lRequestURL;
                userData.remainingAttempts = httpAsync->pUserData->remainingAttempts;
                userData.httpRequestMethod = httpAsync->pUserData->httpRequestMethod;
                userData.postBodyData = NULL;

                (void)Cmdc_SendRequestToHttp(userData,
                                         httpAsync->httpSessionHdl,
                                         userData.httpRequestMethod,
                                         userData.lRequestURL,
                                         &httpStatus,
                                         NULL,
                                         CMDC_CLIENT_VERSION_v1);
            }
            else
            {
                /* Commented as a part of fix for MSCQ 1205724 , code is already extracted before entering the case

                    if(HTTP_API_GetInfo(httpAsync->httpSessionHdl, HTTP_API_INFO_RESPONSE_CODE, &http_code) != HTTP_API_E_OK)
                    {
                         CMDC_LOG_INFO(("HTTP_API_GetInfo failed"));
                    }
                    CMDC_LOG_INFO(("http_code = %d", http_code));
                */

                /* MSCQ 1205724 Condition modified , added handling for HTTP ERROR Code greater than or equal to 400 */
                if((lClientRequest->httpRequestMethod == CMDC_HTTP_REQUEST_METHOD_GET)
                    || ((lClientRequest->requestType == CMDC_API_RETRIEVAL_TYPE_RESERVE_PRODUCT)&&(http_code != 204U))
                    ||((http_code >= 400U)))
                {
                    if (Cmdc_GetHttpResponseBuffer(httpAsync->httpSessionHdl, &buffer) != CMDC_API_STATUS_OK)
                    {
                        CMDC_LOG_ERROR(("Cmdc_GetHttpResponseBuffer failed"));
                    }
                }

                CMDC_LOG_INFO(("requestType = %d, sessionHdl = 0x%x buffer =%s size = %d", lClientRequest->requestType, lClientRequest->sessionHandle, buffer));


                (void)memset(&lResponse, 0, sizeof(CMDC_API_Response_t));

                lResponse.responseType = lClientRequest->requestType;

                /* MSCQ 1205724 Condition modified , added handling for HTTP ERROR Code greater than or equal to 400 */
                if(((lClientRequest->httpRequestMethod == CMDC_HTTP_REQUEST_METHOD_GET)
                    ||((lClientRequest->requestType == CMDC_API_RETRIEVAL_TYPE_RESERVE_PRODUCT)&& (http_code != 204U))
                    ||(http_code >= 400U)) && (NULL != buffer))
                {
                    cbStatus = Cmdc_HandleResponse(lClientRequest->requestType,
                                                   &lClientRequest->requestParams,
                                                   buffer,
                                                   &lResponse,
                                                   http_code);

                    /* Store the response in cache */
                    if (Cmdc_CacheAdd(&lResponse,lClientRequest,httpAsync->pUserData->lRequestURL) != CMDC_API_STATUS_OK)
                    {
                        CMDC_LOG_ERROR(("Cmdc_CacheAdd failed"));
                    }

                    CMDC_FREE(buffer);
                    buffer = NULL;
                }
                else
                {
                    initErrorResponse(&(lResponse.error_response));
                    if(http_code != 204U)
                    {
                        cbStatus = CMDC_API_STATUS_FAILED;
                    }
                }

                CMDC_FREE(httpAsync->pUserData->lRequestURL);

                if(cbStatus != CMDC_API_STATUS_OK)
                {
                    if (SYSTEMUTIL_THR_MutexLock(&cmdcMonitorErrMutex) != SYSTEMUTIL_STATUS_OK)
                    {
                        CMDC_LOG_ERROR(("Failed to lock mutex"));
                    }
                    else
                    {
                        if (g_monitorErrCallback != NULL)
                        {
                            /* notify the error to the user */
                             (g_monitorErrCallback) (  &lResponse.error_response,
                                                        http_code,
                                                        lRegisteredClient.componentName);
                        }

                        if (SYSTEMUTIL_THR_MutexUnlock(&cmdcMonitorErrMutex) != SYSTEMUTIL_STATUS_OK)
                        {
                            CMDC_LOG_ERROR(("Failed to Unlock mutex"));
                        }
                    }
                }

                if (Cmdc_DeleteHttpResponse(httpAsync->httpSessionHdl) != CMDC_API_STATUS_OK)
                {
                    CMDC_LOG_ERROR(("Cmdc_DeleteHttpResponse failed"));
                }

                userTag = lClientRequest->userTag;
                lClientRequest->clientCB(lClientRequest->requestHandle, userTag, cbStatus, &lResponse);


                /* MSCQ 1205724 Condition modified , added handling for HTTP ERROR Code greater than or equal to 400 */
                if((lClientRequest->httpRequestMethod == CMDC_HTTP_REQUEST_METHOD_GET)
                    || ((lClientRequest->requestType == CMDC_API_RETRIEVAL_TYPE_RESERVE_PRODUCT)&&(http_code != 204U))
                    ||((http_code >= 400U)))
                {
                    /* MSCQ 01075302 Removed the condition to release the memory even if it's
                     * failed somewhere in the middle of decoding process.
                     */
                    CMDC_FreeResponse(&lResponse);
                }

                if (SYSTEMUTIL_DLIST_Remove(lRegisteredClient.requestList, node) != SYSTEMUTIL_STATUS_OK)
                {
                    CMDC_LOG_ERROR(("SYSTEMUTIL_DLIST_Remove failed"));
                }
                else if (SYSTEMUTIL_DLIST_NodeDestroy(node) != SYSTEMUTIL_STATUS_OK)
                {
                    CMDC_LOG_ERROR(("SYSTEMUTIL_DLIST_NodeDestroy failed"));
                }
                else if (Cmdc_ClientRequestHandleDestroy(lClientRequest->requestHandle) != CMDC_API_STATUS_OK)
                {
                    CMDC_LOG_ERROR(("Cmdc_ClientRequestHandleDestroy failed"));
                }
                else
                {
                    CMDC_FREE(lClientRequest);
                    lClientRequest = NULL;
                    CMDC_LOG_INFO(("Response successfully retrieved; client notified"));
                    status = CMDC_API_STATUS_OK;
                }
            }
            break;

        case HTTP_API_ASYNC_EVENT_ERROR:
            CMDC_LOG_ERROR(("HTTP error: %s", HTTP_API_Strerror(httpAsync->status)));

            if (Cmdc_GetClient((CMDC_ClientRegister_Handle)CMDC_HTTP_ASYNC_GET_CLIENT_HDL(httpAsync), &lRegisteredClient) != CMDC_API_STATUS_OK)
            {
                CMDC_LOG_ERROR(("Cmdc_GetClient failed"));
            }
            else if ((node = SYSTEMUTIL_DLIST_Find(lRegisteredClient.requestList, httpAsync->httpSessionHdl, Cmdc_RequestListCompareHttpSessionHdl))
                    != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
            {
                if ((lClientRequest = (Cmdc_ClientRequest_t *)SYSTEMUTIL_DLIST_NodeGet(node)) == NULL)
                {
                    CMDC_LOG_ERROR(("SYSTEMUTIL_DLIST_NodeGet failed"));
                }
                else if (httpAsync->pUserData->remainingAttempts != 0)
                {
                    CMDC_LOG_WARN(("Need retry. Nb remaining attempts=%d",httpAsync->pUserData->remainingAttempts));

                    httpAsync->pUserData->remainingAttempts--;
                    needRetry = true;

                    /* re-send the request */
                    userData.uiUserDataType = CMDC_HTTP_USERDATA_V1;
                    userData.tUserData.tClientHdl = httpAsync->pUserData->tUserData.tClientHdl;
                    userData.lRequestURL = httpAsync->pUserData->lRequestURL;
                    userData.remainingAttempts = httpAsync->pUserData->remainingAttempts;
                    userData.httpRequestMethod = httpAsync->pUserData->httpRequestMethod;
                    userData.postBodyData = NULL;

                    (void)Cmdc_SendRequestToHttp(userData,
                                             httpAsync->httpSessionHdl,
                                             userData.httpRequestMethod,
                                             userData.lRequestURL,
                                             &httpStatus,
                                             NULL,
                                             CMDC_CLIENT_VERSION_v1);
                }
                else
                {
                    CMDC_FREE(httpAsync->pUserData->lRequestURL);

                    CMDC_LOG_INFO(("requestType = %d, sessionHdl = 0x%x", lClientRequest->requestType, lClientRequest->sessionHandle));

                    if(Cmdc_DeleteHttpResponse(httpAsync->httpSessionHdl) != CMDC_API_STATUS_OK)
                    {
                        CMDC_LOG_ERROR(("Cmdc_DeleteHttpResponse failed"));
                    }

                    userTag = lClientRequest->userTag;

                    /*CQ1551316*/
                    (void)memset(&lResponse, 0, sizeof(CMDC_API_Response_t));
                    lResponse.responseType = lClientRequest->requestType;
                    initErrorResponse(&(lResponse.error_response));

                    if(httpAsync->status == HTTP_API_E_OPERATION_TIMEOUTED)
                    {
                        CMDC_LOG_ERROR(("HTTP timeout occurred"));
                        lClientRequest->clientCB(lClientRequest->requestHandle, userTag, CMDC_API_STATUS_TIMEOUT, NULL);
                    }
                    else
                    {
                        lClientRequest->clientCB(lClientRequest->requestHandle, userTag, CMDC_API_STATUS_FAILED, &lResponse);
                    }

                    if(SYSTEMUTIL_THR_MutexLock(&cmdcMonitorErrMutex) != SYSTEMUTIL_STATUS_OK)
                    {
                        CMDC_LOG_ERROR(("Failed to lock mutex"));
                    }
                    else
                    {
                        if(g_monitorErrCallback != NULL)
                        {
                            /* notify the error to the user */
                            (g_monitorErrCallback)(&lResponse.error_response,
                                                   http_code,
                                                   lRegisteredClient.componentName);
                        }

                        if(SYSTEMUTIL_THR_MutexUnlock(&cmdcMonitorErrMutex) != SYSTEMUTIL_STATUS_OK)
                        {
                            CMDC_LOG_ERROR(("Failed to Unlock mutex"));
                        }
                    }

                    if (SYSTEMUTIL_DLIST_Remove(lRegisteredClient.requestList, node) != SYSTEMUTIL_STATUS_OK)
                    {
                        CMDC_LOG_ERROR(("SYSTEMUTIL_DLIST_Remove failed"));
                    }
                    else if (SYSTEMUTIL_DLIST_NodeDestroy(node) != SYSTEMUTIL_STATUS_OK)
                    {
                        CMDC_LOG_ERROR(("SYSTEMUTIL_DLIST_NodeDestroy failed"));
                    }
                    else if (Cmdc_ClientRequestHandleDestroy(lClientRequest->requestHandle) != CMDC_API_STATUS_OK)
                    {
                        CMDC_LOG_ERROR(("Cmdc_ClientRequestHandleDestroy failed"));
                    }
                    else
                    {
                        CMDC_FREE(lClientRequest);
                        lClientRequest = NULL;
                        CMDC_LOG_INFO(("Error in retrieving the response; client notified"));
                        status = CMDC_API_STATUS_OK;
                    }
                }
            }
            else
            {
                /* Misra is happy */
            }
            break;

        case HTTP_API_ASYNC_EVENT_DOWNLOAD_CANCELED:
            CMDC_LOG_INFO(("Request successfully cancelled"));
            if (Cmdc_GetClient((CMDC_ClientRegister_Handle)CMDC_HTTP_ASYNC_GET_CLIENT_HDL(httpAsync), &lRegisteredClient) != CMDC_API_STATUS_OK)
            {
                CMDC_LOG_ERROR(("Cmdc_GetClient failed"));
            }
            else if ((node = SYSTEMUTIL_DLIST_Find(lRegisteredClient.requestList, httpAsync->httpSessionHdl, Cmdc_RequestListCompareHttpSessionHdl))
                    != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
            {
                if(httpAsync->pUserData != NULL)
                {
                    CMDC_FREE(httpAsync->pUserData->lRequestURL);
                }

                CMDC_LOG_INFO(("Node of httpSessionHdl 0x%x exists", httpAsync->httpSessionHdl));
                if ((lClientRequest = (Cmdc_ClientRequest_t *)SYSTEMUTIL_DLIST_NodeGet(node)) == NULL)
                {
                    CMDC_LOG_ERROR(("SYSTEMUTIL_DLIST_NodeGet failed"));
                }
                else
                {
                    /* If any data was received before the request was cancelled, remove the response buffer */
                    if (Cmdc_DeleteHttpResponse(httpAsync->httpSessionHdl) != CMDC_API_STATUS_OK)
                    {
                        CMDC_LOG_ERROR(("Cmdc_DeleteHttpResponse failed"));
                    }

                    /* Remove the request */
                    if (SYSTEMUTIL_DLIST_Remove(lRegisteredClient.requestList, node) != SYSTEMUTIL_STATUS_OK)
                    {
                        CMDC_LOG_ERROR(("SYSTEMUTIL_DLIST_Remove failed"));
                    }
                    else if (SYSTEMUTIL_DLIST_NodeDestroy(node) != SYSTEMUTIL_STATUS_OK)
                    {
                        CMDC_LOG_ERROR(("SYSTEMUTIL_DLIST_NodeDestroy failed"));
                    }
                    else if (Cmdc_ClientRequestHandleDestroy(lClientRequest->requestHandle) != CMDC_API_STATUS_OK)
                    {
                        CMDC_LOG_ERROR(("Cmdc_ClientRequestHandleDestroy failed"));
                    }
                    else
                    {
                        CMDC_FREE(lClientRequest);
                        lClientRequest = NULL;
                        status = CMDC_API_STATUS_OK;
                    }
                }
            }
            else
            {
                CMDC_LOG_INFO(("SYSTEMUTIL_DLIST_Find failed to find Node of httpSessionHdl 0x%x  ", httpAsync->httpSessionHdl));
            }
            break;

        default:
            CMDC_LOG_ERROR(("Invalid Http async event"));
            break;
    }

    if (needRetry == false)
    {
        /* Destroy the HTTP session */
        HTTP_API_SessionDestroy(httpAsync->httpSessionHdl);
    }

    /* This would have been allocated during sending the HTTP request */
    if(httpAsync->pUserData != NULL)
    {
        CMDC_FREE(httpAsync->pUserData);
    }

    CMDC_FN_EXIT(status);
    return status;
}
static SYSTEM_STATUS Cmdc_HandleHttpResponse(const Cmdc_HttpResponse_t *httpResponse)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;

    CMDC_FN_ENTRY("Cmdc_HandleHttpResponse");

    do
    {
        if(Cmdc_AddHttpResponse(httpResponse) != CMDC_API_STATUS_OK)
        {
            CMDC_LOG_ERROR(("Cmdc_AddHttpResponse failed"));
        }
        else
        {
            status = CMDC_API_STATUS_OK;
        }

    }while(0);

    CMDC_FN_EXIT(status);
    return status;
}
#else
static SYSTEM_STATUS Cmdc_HandleHttpAsync(const Cmdc_HttpAsync_t *httpAsync)
{
    httpAsync = httpAsync; /* MISRA */
    return CMDC_API_STATUS_NOT_SUPPORTED;
}
static SYSTEM_STATUS Cmdc_HandleHttpResponse(const Cmdc_HttpResponse_t *httpResponse)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;
    CMDC_STATE previous_state = CMDC_STATE_INVALID;
    CMDC_API_Request_Handle lReqHdl;

    CMDC_FN_ENTRY("Cmdc_HandleHttpResponse");


    do
    {
        /* Ideally, because of having this SM(stateMachine), this should never fail */
        if(CMDC_API_STATUS_OK == Cmdc_Rcm_GetRequestHandleByHttpHandle(httpResponse->httpSessionHdl, &lReqHdl))
        {

#ifdef TEST_STATE_MACHINE_SCINARIO_2

                    CMDC_LOG_ERROR(("TEST_STATE_MACHINE_SCINARIO_2 : Before lock testSMMutex\n"));
                    lockTestSMMutex();
                    CMDC_LOG_ERROR(("TEST_STATE_MACHINE_SCINARIO_2 : After lock testSMMutex\n"));
                    unlockTestSMMutex();
#endif


            /* CAUTION : After we have changed the state to CD(CAPTURE_DATA), if CANCEL or DESTROY is called, they will change
            the state and call HTTP Session Cancel Download. DESTROY will remove the request data instance from the
            RCM queue and hence no reference to it must be made in the below Add HTTP Resp calls */
            if(CMDC_API_STATUS_OK == attempt_to_state_Change(lReqHdl,
                                                             httpResponse->httpSessionHdl,
                                                             CMDC_EVENT_RECV_DATA,
                                                             &previous_state))
            {
                if(Cmdc_AddHttpResponse(httpResponse) != CMDC_API_STATUS_OK)
                {
                    /* TO DO : If this fails, we need to
                    1. Clean up
                    2. Notify Client of Failure
                    3. Put the request back in Ready State */
                    CMDC_LOG_ERROR(("Cmdc_AddHttpResponse failed"));
                }
                else
                {
                    status = CMDC_API_STATUS_OK;
                }
            }
            else
            {
                /*
                1. If this has happened, then either Cancel or Destroy request must have been called.
                2. In either of the above, HTTP_API_CancelDownload would have been called.
                3. This would produce ASYNC_V2 Cancel where we would be removing the buffers.
                4. If however, after changing the state to CAPTURE DATA above and while adding the resp Chunk,
                5. if either CANCEL or DESTROY was done, it would again be handled the same as above
                6. The current chunk however will not have been added to the chunk list and must be let go at this point
                */
                CMDC_LOG_INFO(("Not processing this Chunk"));
                if(httpResponse->responseBuffer != NULL)
                {
                    CMDC_FREE(httpResponse->responseBuffer);
                }
            }
        }
        else
        {
            CMDC_LOG_ERROR(("Couldnt find the reuqest for this HTTP Session"));
            if(httpResponse->responseBuffer != NULL)
            {
                CMDC_FREE(httpResponse->responseBuffer);
            }
        }

    }while(0);


    CMDC_FN_EXIT(status);
    return status;
}
#endif


static SYSTEM_STATUS Cmdc_AggregateResponseBuffer(const Cmdc_HttpResponseNode_t *httpResponseNode, uint8_t **responseBuffer)
{
    SYSTEM_STATUS               lStatus = CMDC_API_STATUS_FAILED;
    SYSTEMUTIL_DLIST_Count_t    lNumNodes = 0U;
    SYSTEMUTIL_DLIST_ListNode_t lRespChunkNodeCurrent = NULL;
    SYSTEMUTIL_DLIST_ListNode_t lRespChunkNodeTemp = NULL;
    Cmdc_HttpResponseChunk_t    *lResponseChunk = NULL;
    uint32_t                    lOffset = 0U;

    CMDC_FN_ENTRY("Cmdc_AggregateResponseBuffer");

    if(NULL == httpResponseNode)
    {
        CMDC_LOG_ERROR(("httpResponseNode = NULL"));
    }
    else if(0U == httpResponseNode->totalResponseSize)
    {
        CMDC_LOG_ERROR(("httpResponseNode->totalResponseSize = 0"));
    }
    else if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_DLIST_Count(httpResponseNode->chunkList, &lNumNodes))
    {
        CMDC_LOG_ERROR(("SYSTEMUTIL_DLIST_Count failed"));
    }
    else
    {
        /* If its not chunk encoding, it will always have a single node. */
        if(lNumNodes == 1U)
        {
            /* Get the Only Node */
            if(NULL == (lRespChunkNodeCurrent = SYSTEMUTIL_DLIST_First(httpResponseNode->chunkList)))
            {
                CMDC_LOG_ERROR(("SYSTEMUTIL_DLIST_First failed"));
            }
            /* Get the node that has the entire response */
            else if(NULL == (lResponseChunk = (Cmdc_HttpResponseChunk_t *)SYSTEMUTIL_DLIST_NodeGet(lRespChunkNodeCurrent)))
            {
                CMDC_LOG_ERROR(("SYSTEMUTIL_DLIST_NodeGet failed"));
            }
            /* Extra byte for the NULL character to be instered at the end */
            else if(NULL == (*responseBuffer = CMDC_MALLOC(lResponseChunk->bufferSize + 1U)))
            {
                CMDC_LOG_ERROR(("CMDC_MALLOC failed"));
            }
            else
            {
                memcpy((void *)*responseBuffer, lResponseChunk->responseBuffer, (size_t)lResponseChunk->bufferSize);
                (*responseBuffer)[lResponseChunk->bufferSize] = (uint8_t)'\0';
                CMDC_LOG_MIL(("Total Response Size = %u",httpResponseNode->totalResponseSize));

                lStatus = CMDC_API_STATUS_OK;
            }
        }
        else    /* more than one node => Chunk Encoding */
        {
            /* First Get a big enough buffer to hold all the chunks and the extra NULL at the end */
            if((*responseBuffer = (uint8_t *)CMDC_MALLOC(httpResponseNode->totalResponseSize + 1U)) == NULL)
            {
                CMDC_LOG_ERROR(("CMDC_MALLOC failed; size = %d", httpResponseNode->totalResponseSize));
            }
            else
            {
                lStatus = CMDC_API_STATUS_OK;

                /* Get the first Node */
                lRespChunkNodeCurrent = SYSTEMUTIL_DLIST_First(httpResponseNode->chunkList);

                /* If the first node is not NULL */
                if(lRespChunkNodeCurrent != NULL)
                {
                    do
                    {
                        lResponseChunk = NULL;

                        /* Get the pointer to the first chunk */
                        if( NULL == (lResponseChunk=(Cmdc_HttpResponseChunk_t *)SYSTEMUTIL_DLIST_NodeGet(lRespChunkNodeCurrent)))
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

                    }while(NULL != lRespChunkNodeCurrent);  /* we've reached the last node */

                    /* If there is a mismatch between the offset and the totalResponse Size, it
                        means there was an error */
                    if(lOffset != httpResponseNode->totalResponseSize)
                    {
                        lStatus = CMDC_API_STATUS_FAILED;
                        CMDC_FREE(*responseBuffer);
                        *responseBuffer = NULL;
                        CMDC_LOG_ERROR(("ERROR  : mismatch between the offset and the totalResponse Size"));
                    }
                    else    /* Weve copied the exact number of bytes, add a null at the end */
                    {
                        (*responseBuffer)[lOffset] = (uint8_t)'\0';
                        lStatus = CMDC_API_STATUS_OK;
                    }
                    CMDC_LOG_MIL(("Total Response Size = %u",httpResponseNode->totalResponseSize));
                }
                else
                {
                    CMDC_LOG_ERROR(("SYSTEMUTIL_DLIST_NodeGet : unable to get the first node"));
                }
            }
        }
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

static SYSTEM_STATUS Cmdc_HttpResponseChunkListCreate(SYSTEMUTIL_DLIST_List_t *httpResponseChunkList)
{
    SYSTEM_STATUS                   status          = CMDC_API_STATUS_FAILED;

    CMDC_FN_ENTRY("Cmdc_HttpResponseChunkListCreate");

    if(Cmdc_ListCreate(httpResponseChunkList, CMDC_MAX_HTTP_RESPONSE_CHUNKS) != CMDC_API_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Cmdc_ListCreate failed"));
    }
    else
    {
        status = CMDC_API_STATUS_OK;
    }

    CMDC_FN_EXIT(status);
    return status;
}


static SYSTEM_STATUS Cmdc_HttpResponseChunkListDestroy(SYSTEMUTIL_DLIST_List_t httpResponseChunkList)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;

    CMDC_FN_ENTRY("Cmdc_HttpResponseChunkListDestroy");

    if (Cmdc_ListDestroy(httpResponseChunkList) != CMDC_API_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Cmdc_ListCreate failed"));
    }
    else
    {
        CMDC_LOG_INFO(("Http response list successfully destroyed"));
        status = CMDC_API_STATUS_OK;
    }

    CMDC_FN_EXIT(status);
    return status;
}

/*Helper Function AddHttpResponse() for error handling*/
static void Cmdc_ErrorStatusCheck_AddResponseChunk(SYSTEMUTIL_DLIST_ListNode_t lChunkNode,
                                                   Cmdc_HttpResponseChunk_t *lHttpResponseChunk,
                                                   chunkError errorStatus)
{
    CMDC_FN_ENTRY("Cmdc_ErrorStatusCheck_AddResponseChunk");

    switch(errorStatus)
    {
        case ERR_RESPONSE_CHUNK_NODE_APPEND_FAILED:
            (void)SYSTEMUTIL_DLIST_NodeDestroy(lChunkNode);

            /*lint -fallthrough */
        case ERR_RESPONSE_CHUNK_NODE_CREATE_FAILED:
            if (lHttpResponseChunk != NULL)
            {
                CMDC_FREE(lHttpResponseChunk);
                lHttpResponseChunk = NULL;
            }
            break;

        default:
            break;
    }

    CMDC_FN_EXIT(0);
}
/*Helper Function AddHttpResponse() for error handling*/
static void Cmdc_ErrorStatusCheck_AddFirstResponseChunk(SYSTEMUTIL_DLIST_ListNode_t lRespNode,
                                                        SYSTEMUTIL_DLIST_ListNode_t lChunkNode,
                                                        Cmdc_HttpResponseNode_t *lHttpResponseNode,
                                                        Cmdc_HttpResponseChunk_t *lHttpResponseChunk,
                                                        chunkError errorStatus)
{
    CMDC_FN_ENTRY("Cmdc_ErrorHandle_AddFirstRespomseChunk");
    switch(errorStatus)
    {
        /*lint -fallthrough */
        case ERR_FIRST_CHUNK_RESPONSE_NODE_APPEND_FAILED:
            (void)SYSTEMUTIL_DLIST_NodeDestroy(lRespNode);

            /*lint -fallthrough */
        case ERR_FIRST_CHUNK_RESPONSE_NODE_CREATE_FAILED:

            /*lint -fallthrough */
        case ERR_FIRST_CHUNK_CHUNK_NODE_APPEND_FAILED:
            (void)SYSTEMUTIL_DLIST_NodeDestroy(lChunkNode);

            /*lint -fallthrough */
        case ERR_FIRST_CHUNK_CHUNK_NODE_CREATE_FAILED:
                if (lHttpResponseChunk != NULL)
                {
                    CMDC_FREE(lHttpResponseChunk);
                    lHttpResponseChunk = NULL;
                }

            /*lint -fallthrough */
        case ERR_FIRST_CHUNK_CHUNK_NODE_MALLOC_FAILED:
            (void)Cmdc_HttpResponseChunkListDestroy(lHttpResponseNode->chunkList);

            /*lint -fallthrough */
        case ERR_FIRST_CHUNK_CHUNK_LIST_CREATE_FAILED:
            if(NULL != lHttpResponseNode)
            {
                CMDC_FREE(lHttpResponseNode);
                lHttpResponseNode = NULL;
            }
            /*lint -fallthrough */
        default:
            break;
    }

    CMDC_FN_EXIT(0);
}

static SYSTEM_STATUS Cmdc_AddHttpResponse(const Cmdc_HttpResponse_t *httpResponse)
{
    SYSTEM_STATUS               lStatus = CMDC_API_STATUS_FAILED;
    SYSTEMUTIL_DLIST_ListNode_t lRespNode = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    SYSTEMUTIL_DLIST_ListNode_t lChunkNode = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    bool                        listFull = false;
    Cmdc_HttpResponseNode_t     *lHttpResponseNode = NULL;
    Cmdc_HttpResponseChunk_t    *lHttpResponseChunk = NULL;
    chunkError                  errorStatus = ERR_UNUSED;

    CMDC_FN_ENTRY("Cmdc_AddHttpResponse");

    /* If the node with "httpResponse->httpSessionHdl" already exists, append the response buffer */
    if ((lRespNode = SYSTEMUTIL_DLIST_Find(g_httpResponseList, httpResponse->httpSessionHdl, Cmdc_ResponseListCompareHttpSessionHdl))
            != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
    {
        /* first get the response node */
        if((lHttpResponseNode = (Cmdc_HttpResponseNode_t *)SYSTEMUTIL_DLIST_NodeGet(lRespNode)) == NULL)
        {
            CMDC_LOG_ERROR(("Not able to get the response node"));
            errorStatus = ERR_RESPONSE_CHUNK_NODE_NOTHING;
        }
        /* check if the chunked link list is full */
        else if (SYSTEMUTIL_DLIST_IsFull(lHttpResponseNode->chunkList, &listFull) != SYSTEMUTIL_STATUS_OK)
        {
            CMDC_LOG_ERROR(("SYSTEMUTIL_DLIST_IsFull returns NOT_OK status"));
            errorStatus = ERR_RESPONSE_CHUNK_NODE_NOTHING;
        }
        else if(listFull == true)
        {
            CMDC_LOG_ERROR(("response list is full"));
            errorStatus = ERR_RESPONSE_CHUNK_NODE_NOTHING;
        }
        /* allocate memory for the chunk node */
        else if((lHttpResponseChunk = (Cmdc_HttpResponseChunk_t *)CMDC_MALLOC(sizeof(Cmdc_HttpResponseChunk_t))) == NULL)
        {
            CMDC_LOG_ERROR(("CMDC_MALLOC failed while allocate memory for response chunk"));
        }
        else
        {
            lHttpResponseChunk->bufferSize      = httpResponse->bufferSize;
            lHttpResponseChunk->responseBuffer  = httpResponse->responseBuffer;

            if(SYSTEMUTIL_DLIST_NodeCreate(&lChunkNode, cmdcSysUtilCtx, lHttpResponseChunk) != SYSTEMUTIL_STATUS_OK)
            {
                CMDC_LOG_ERROR(("Unable to create the chunk node"));
                errorStatus = ERR_RESPONSE_CHUNK_NODE_CREATE_FAILED;
            }
            else if(SYSTEMUTIL_DLIST_Append(lHttpResponseNode->chunkList, lChunkNode) != SYSTEMUTIL_STATUS_OK)
            {
                CMDC_LOG_ERROR(("Unable to append the chunk node"));
                errorStatus = ERR_RESPONSE_CHUNK_NODE_APPEND_FAILED;
            }
            else
            {
                /* Now we increment the total response size */
                lHttpResponseNode->totalResponseSize += lHttpResponseChunk->bufferSize;
                CMDC_LOG_INFO(("chunknode appended succesfully, response size = %u", lHttpResponseNode->totalResponseSize));
                lStatus = CMDC_API_STATUS_OK;
            }
        }
        Cmdc_ErrorStatusCheck_AddResponseChunk(lChunkNode,lHttpResponseChunk, errorStatus);
    }

     /* Node does not exist. */
     /* Create the node, initialize the chunk linked list and add the first chunk to it */
    else
    {
        if (SYSTEMUTIL_DLIST_IsFull(g_httpResponseList, &listFull) != SYSTEMUTIL_STATUS_OK)
        {
            CMDC_LOG_ERROR(("SYSTEMUTIL_DLIST_IsFull failed"));
            errorStatus = ERR_FIRST_CHUNK_NOTHING;
        }
        else if(listFull == true)
        {
            CMDC_LOG_ERROR(("response list is full"));
            errorStatus = ERR_FIRST_CHUNK_NOTHING;
        }
        else if(NULL == (lHttpResponseNode = (Cmdc_HttpResponseNode_t *)CMDC_MALLOC(sizeof(Cmdc_HttpResponseNode_t))) )
        {
            CMDC_LOG_ERROR(("CMDC_MALLOC failed while allocating memory for http response node"));
            errorStatus = ERR_FIRST_CHUNK_RESPONSE_NODE_MALLOC_FAILED;
        }
        else if(CMDC_API_STATUS_OK != Cmdc_HttpResponseChunkListCreate(&(lHttpResponseNode->chunkList)))
        {
            CMDC_LOG_ERROR(("Unable to create http response chunk list"));
            errorStatus = ERR_FIRST_CHUNK_CHUNK_LIST_CREATE_FAILED;
        }
        else
        {
            lHttpResponseNode->httpSessionHdl = httpResponse->httpSessionHdl;
            lHttpResponseNode->totalResponseSize = 0U;

            /* allocate memory for the chunk node */
            if((lHttpResponseChunk = (Cmdc_HttpResponseChunk_t *)CMDC_MALLOC(sizeof(Cmdc_HttpResponseChunk_t))) == NULL)
            {
                CMDC_LOG_ERROR(("CMDC_MALLOC failed while allocate memory for response chunk"));
                errorStatus = ERR_FIRST_CHUNK_CHUNK_NODE_MALLOC_FAILED;
            }
            else
            {
                lHttpResponseChunk->bufferSize      = httpResponse->bufferSize;
                lHttpResponseChunk->responseBuffer  = httpResponse->responseBuffer;
                if(SYSTEMUTIL_DLIST_NodeCreate(&lChunkNode, cmdcSysUtilCtx, lHttpResponseChunk) != SYSTEMUTIL_STATUS_OK)
                {
                    errorStatus = ERR_FIRST_CHUNK_CHUNK_NODE_CREATE_FAILED;
                }
                else if(SYSTEMUTIL_DLIST_Append(lHttpResponseNode->chunkList, lChunkNode) != SYSTEMUTIL_STATUS_OK)
                {
                    CMDC_LOG_ERROR(("Unable to append chunk node"));
                    errorStatus = ERR_FIRST_CHUNK_CHUNK_NODE_APPEND_FAILED;
                }
                else
                {
                    /* Now we increment the total response size */
                    /* This will come in handy when aggregating the chunks at the last */
                    lHttpResponseNode->totalResponseSize += lHttpResponseChunk->bufferSize;
                    if(SYSTEMUTIL_DLIST_NodeCreate(&lRespNode, cmdcSysUtilCtx, lHttpResponseNode) != SYSTEMUTIL_STATUS_OK)
                    {
                        CMDC_LOG_ERROR(("Unable to create response node"));
                        errorStatus = ERR_FIRST_CHUNK_RESPONSE_NODE_CREATE_FAILED;
                    }
                    else if(SYSTEMUTIL_DLIST_Append(g_httpResponseList, lRespNode) != SYSTEMUTIL_STATUS_OK)
                    {
                        CMDC_LOG_ERROR(("Unable to append response node"));
                        errorStatus = ERR_FIRST_CHUNK_RESPONSE_NODE_APPEND_FAILED;
                    }
                    else
                    {
                        lStatus = CMDC_API_STATUS_OK;
                    }
                }
            }
        }
        Cmdc_ErrorStatusCheck_AddFirstResponseChunk(lRespNode, lChunkNode,
                                                    lHttpResponseNode, lHttpResponseChunk,
                                                    errorStatus);
    }
    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

static SYSTEM_STATUS Cmdc_GetHttpResponseBuffer(const HTTP_API_Handle_t *httpSessionHdl, uint8_t **responseBuffer)
{
    SYSTEM_STATUS                   status          = CMDC_API_STATUS_FAILED;
    SYSTEMUTIL_DLIST_ListNode_t     node            = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    Cmdc_HttpResponseNode_t         *lHttpResponseNode  = NULL;

    CMDC_FN_ENTRY("Cmdc_GetHttpResponseBuffer");

    if ((node = SYSTEMUTIL_DLIST_Find(g_httpResponseList, httpSessionHdl, Cmdc_ResponseListCompareHttpSessionHdl))
            == SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
    {
        CMDC_LOG_ERROR(("SYSTEMUTIL_DLIST_Find failed"));
    }
    else
    {
        if((lHttpResponseNode = (Cmdc_HttpResponseNode_t *)SYSTEMUTIL_DLIST_NodeGet(node)) == NULL)
        {
            CMDC_LOG_ERROR(("SYSTEMUTIL_DLIST_NodeGet failed"));
        }
        else
        {
            status = Cmdc_AggregateResponseBuffer(lHttpResponseNode,responseBuffer);
        }
    }

    CMDC_FN_EXIT(status);
    return status;
}

/* Find all chunk nodes, free their buffers and remove the nodes. Destroy the chunk data Link List */
static SYSTEM_STATUS Cmdc_ResetHttpResponseNode(const Cmdc_HttpResponseNode_t *lResponseNode)
{
    SYSTEM_STATUS lStatus = CMDC_API_STATUS_FAILED;
    SYSTEMUTIL_DLIST_ListNode_t lRespChunkNodeCurrent = NULL;
    Cmdc_HttpResponseChunk_t *lResponseChunk = NULL;
    uint32_t lnodeCount = 0U;

    CMDC_FN_ENTRY("Cmdc_ResetHttpResponseNode");

    lStatus = SYSTEMUTIL_DLIST_Count(lResponseNode->chunkList, &lnodeCount);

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
            lResponseChunk = (Cmdc_HttpResponseChunk_t *)SYSTEMUTIL_DLIST_NodeGet(lRespChunkNodeCurrent);
            /* Get the chunk node pointer from the removed node */
            if((NULL == lRespChunkNodeCurrent) || (NULL == lResponseChunk))
            {
                lStatus = CMDC_API_STATUS_OK;
                /*need to exit out of the loop so setting lnodeCount to zero*/
                lnodeCount = 0U;
            }
            else
            {
                /* If this chunk node has a valid responseBuffer, free it */
                if(NULL != lResponseChunk->responseBuffer)
                {
                    CMDC_FREE(lResponseChunk->responseBuffer);
                    lResponseChunk->responseBuffer = NULL;
                    CMDC_LOG_INFO(("the size being freed -> %d", lResponseChunk->bufferSize));
                }

                CMDC_FREE(lResponseChunk);
                lResponseChunk = NULL;

                (void)SYSTEMUTIL_DLIST_NodeDestroy(lRespChunkNodeCurrent);
                lRespChunkNodeCurrent = NULL;
                lnodeCount--;
            }
        }
    }

    /* All Nodes have been removed and their response buffers freed, now destroy the linked list */
    (void)SYSTEMUTIL_DLIST_Destroy(lResponseNode->chunkList);
    CMDC_FN_EXIT(lStatus);

    return lStatus;
}


static SYSTEM_STATUS Cmdc_DeleteHttpResponse(const HTTP_API_Handle_t *httpSessionHdl)
{
    SYSTEM_STATUS                   lStatus         = CMDC_API_STATUS_FAILED;
    SYSTEMUTIL_DLIST_ListNode_t     lNode           = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    Cmdc_HttpResponseNode_t         *lHttpResponseNode  = NULL;
    bool                            lListEmpty      = false;

    CMDC_FN_ENTRY("Cmdc_DeleteHttpResponse");

    if (SYSTEMUTIL_DLIST_IsEmpty(g_httpResponseList, &lListEmpty) != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_LOG_ERROR(("SYSTEMUTIL_DLIST_IsEmpty failed"));
    }
    else
    {
        if (lListEmpty == true)
        {
            CMDC_LOG_INFO(("List is empty. Nothing to delete"));
            lStatus = CMDC_API_STATUS_OK;
        }
        else
        {
            if ((lNode = SYSTEMUTIL_DLIST_Find(g_httpResponseList, httpSessionHdl, Cmdc_ResponseListCompareHttpSessionHdl))
                    == SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
            {
                CMDC_LOG_ERROR(("SYSTEMUTIL_DLIST_Find failed"));
            }
            else if ((lHttpResponseNode = (Cmdc_HttpResponseNode_t *)SYSTEMUTIL_DLIST_NodeGet(lNode)) == NULL)
            {
                CMDC_LOG_ERROR(("SYSTEMUTIL_DLIST_NodeGet failed"));
            }
            else
            {
                (void)Cmdc_ResetHttpResponseNode(lHttpResponseNode);

                CMDC_FREE(lHttpResponseNode);
                lHttpResponseNode = NULL;

                if (SYSTEMUTIL_DLIST_Remove(g_httpResponseList, lNode) != SYSTEMUTIL_STATUS_OK)
                {
                    CMDC_LOG_ERROR(("SYSTEMUTIL_DLIST_Remove failed"));
                }
                else if (SYSTEMUTIL_DLIST_NodeDestroy(lNode) != SYSTEMUTIL_STATUS_OK)
                {
                    CMDC_LOG_ERROR(("SYSTEMUTIL_DLIST_NodeDestroy failed"));
                }
                else
                {
                    CMDC_LOG_INFO(("HTTP response removed"));
                    lStatus = CMDC_API_STATUS_OK;
                }
            }
        }
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

static int32_t Cmdc_ResponseListCompareHttpSessionHdl(const void *node, const void * value)
{
    int32_t                 returnVal           = 1;
    Cmdc_HttpResponse_t     *lHttpResponse      = NULL;
    HTTP_API_Handle_t       *lHttpSessionHdl    = NULL;

    CMDC_FN_ENTRY("Cmdc_ResponseListCompareHttpSessionHdl");

    lHttpResponse   = (Cmdc_HttpResponse_t *)   node;
    lHttpSessionHdl = (HTTP_API_Handle_t *)     value;
    if (lHttpResponse->httpSessionHdl == lHttpSessionHdl)
    {
        returnVal = 0;
    }

    CMDC_FN_EXIT(returnVal);
    return returnVal;
}

SYSTEM_STATUS Cmdc_CancelDownload(HTTP_API_Handle_t *sessionHandle)
{

    SYSTEM_STATUS lStatus = CMDC_API_STATUS_FAILED;

    CMDC_FN_ENTRY("Cmdc_CancelDownload");

    if (HTTP_API_ASYNC_CancelDownload(cmdcHttpQueueHdl, sessionHandle) == HTTP_API_E_OK)
    {
        lStatus = CMDC_API_STATUS_OK;
    }
    else
    {
        CMDC_LOG_ERROR(("HTTP_API_ASYNC_CancelDownload failed"));
    }

    CMDC_FN_EXIT(lStatus);

    return lStatus;
}


SYSTEM_STATUS Cmdc_SendRequestToHttp(Cmdc_Http_UserData_t           tUserData,
                                     HTTP_API_Handle_t              *httpSessionHdl,
                                     Cmdc_Http_Request_Method_t     requestMethod,
                                     uint8_t                        *url,
                                     SYSTEM_STATUS                  *httpOutStatus,
                                     HTTP_API_Slist_t               *httpPrivHeaderList,
                                     cmdc_Client_Version            version )
{
    SYSTEM_STATUS          lStatus             = CMDC_API_STATUS_FAILED;
    Cmdc_Http_UserData_t   *pUserData          = NULL;
    cmdc_security_scheme_t l_securityScheme    = CMDC_SECURITY_SCHEME_UNDEF;
    uint32_t               chosen_timeout = 0U;
    uint8_t                *payload = NULL;
    uint32_t               payloadSize = 0U;

    CMDC_FN_ENTRY("Cmdc_SendRequestToHttp");

    tUserData = tUserData;
    httpOutStatus = httpOutStatus; /* no functionality in Fusion */
    httpPrivHeaderList = httpPrivHeaderList;
    version = version;

    if(tUserData.postBodyData != NULL)
    {
        payload = tUserData.postBodyData->payload;
        payloadSize = tUserData.postBodyData->payloadSize;
    }

    if(requestMethod == CMDC_HTTP_REQUEST_METHOD_POST)
    {
        if(HTTP_API_Setopt(httpSessionHdl, HTTP_API_OPT_POST, 1) != HTTP_API_E_OK)
        {
            CMDC_LOG_ERROR(("HTTP_API_Setopt:HTTP_API_OPT_POST failed"));
        }
        else if (HTTP_API_Setopt(httpSessionHdl, HTTP_API_OPT_POSTFIELDS, payload) != HTTP_API_E_OK)
        {
            CMDC_LOG_ERROR(("HTTP_API_Setopt: HTTP_API_OPT_POSTFIELDS failed"));
        }
        else if(HTTP_API_Setopt(httpSessionHdl, HTTP_API_OPT_POSTFIELDSIZE, payloadSize) != HTTP_API_E_OK)
        {
            CMDC_LOG_ERROR(("HTTP_API_Setopt: HTTP_API_OPT_POSTFIELDSIZE failed"));
        }
        else
        {
            CMDC_LOG_ERROR(("HTTP_API_Setopt: CMDC_HTTP_REQUEST_METHOD_POST failed"));
        }
    }

    /*WP1968 SKIT PDL Authentication*/

    do
    {
        CMDC_Acquire_Security_Scheme( &l_securityScheme );

        if(CMDC_SECURITY_SCHEME_DRM == l_securityScheme)
        {
        	if(g_DrmSchemeType ==  CMDC_SECURITY_MODE_TYPE_URI_DRIVEN)
			{
				

				if (HTTP_API_Setopt(httpSessionHdl, HTTP_API_OPT_SECURITY_MODE,  HTTP_API_SECURITY_MODE_URI_DRIVEN_SCHEME) != HTTP_API_E_OK)
				{
					CMDC_LOG_ERROR(("HTTP_API_Setopt: HTTP_API_OPT_SECURITY_MODE : CMDC_SECURITY_SCHEME_DRM failed"));
					break;
				}
				else
				{
					 CMDC_LOG_INFO(("Security scheme DRM succesfully set"));
				}
			}
			else 
			{
				if (HTTP_API_Setopt(httpSessionHdl, HTTP_API_OPT_SECURITY_MODE, HTTP_API_SECURITY_MODE_DRM_SCHEME) != HTTP_API_E_OK)
				{
					CMDC_LOG_ERROR(("HTTP_API_Setopt: HTTP_API_OPT_SECURITY_MODE : CMDC_SECURITY_SCHEME_DRM failed"));
					break;
				}
				else
				{
					 CMDC_LOG_INFO(("Security scheme DRM succesfully set"));
				}
			}
			
        }

        if(CMDC_SECURITY_SCHEME_SRP == l_securityScheme)
        {
            if (HTTP_API_Setopt(httpSessionHdl, HTTP_API_OPT_SECURITY_MODE, HTTP_API_SECURITY_MODE_DIGEST_SRP_SCHEME ) != HTTP_API_E_OK)
            {
                CMDC_LOG_ERROR(("HTTP_API_Setopt: HTTP_API_OPT_SECURITY_MODE failed"));
                break;
            }
            else
            {
                CMDC_LOG_INFO(("Security schem SRP succesfully set"));
            }

            if(g_HttpHeader != NULL)
            {
                if (HTTP_API_Setopt(httpSessionHdl, HTTP_API_OPT_HTTPHEADER, g_HttpHeader) != HTTP_API_E_OK)
                {
                    CMDC_LOG_ERROR(("HTTP_API_Setopt: HTTP_API_OPT_HTTPHEADER failed"));
                    break;
                }
                else
                {
                    CMDC_LOG_INFO(("Host:<cmdc alias name> succesfully set"));
                }
            }
        }

        if(g_cmdcInternalServerTimeout > 0U)
        {
            chosen_timeout = g_cmdcInternalServerTimeout;
        }
        else
        {
            chosen_timeout = g_Cmdc_HttpResponseTimeout;
        }

        if (HTTP_API_Setopt(httpSessionHdl, HTTP_API_OPT_URL, url) != HTTP_API_E_OK)
        {
            CMDC_LOG_ERROR(("HTTP_API_Setopt: HTTP_API_OPT_URL failed"));
        }
        else if (HTTP_API_Setopt(httpSessionHdl,HTTP_API_OPT_USERAGENT, "NDS_MHF")  != HTTP_API_E_OK)
        {
            CMDC_LOG_ERROR(("HTTP_API_Setopt: HTTP_API_OPT_USERAGENT failed"));
        }
        else if (HTTP_API_Setopt(httpSessionHdl, HTTP_API_OPT_HTTP_VERSION, HTTP_API_VERSION_1_1) != HTTP_API_E_OK)
        {
            CMDC_LOG_ERROR(("HTTP_API_Setopt: HTTP_API_OPT_HTTP_VERSION failed"));
        }
        else if (HTTP_API_Setopt(httpSessionHdl, HTTP_API_OPT_TIMEOUT, chosen_timeout) != HTTP_API_E_OK)
        {
            CMDC_LOG_ERROR(("HTTP_API_Setopt: HTTP_API_OPT_TIMEOUT failed"));
        }
        else if (HTTP_API_Setopt(httpSessionHdl,  HTTP_API_OPT_CONNECTTIMEOUT, g_Cmdc_HttpRequestConnectTimeout) != HTTP_API_E_OK)
        {
            CMDC_LOG_ERROR(("HTTP_API_Setopt: HTTP_API_OPT_CONNECTTIMEOUT failed"));
        }
        else if (HTTP_API_Setopt(httpSessionHdl, HTTP_API_OPT_WRITEFUNCTION, Cmdc_HttpWriteCB) != HTTP_API_E_OK)
        {
            CMDC_LOG_ERROR(("HTTP_API_Setopt: HTTP_API_OPT_WRITEFUNCTION failed"));
        }
        else if (HTTP_API_Setopt(httpSessionHdl, HTTP_API_OPT_WRITEDATA, httpSessionHdl) != HTTP_API_E_OK)
        {
            CMDC_LOG_ERROR(("HTTP_API_Setopt: HTTP_API_OPT_WRITEDATA failed"));
        }
        else if((pUserData = CMDC_MALLOC(sizeof(Cmdc_Http_UserData_t))) == NULL )
        {
            CMDC_LOG_ERROR(("pUserData = CMDC_MALLOC() failed"));
        }
        else
        {

            memcpy(pUserData, &tUserData, sizeof(Cmdc_Http_UserData_t));

            /* TODO :
                1. pUserData needs to be updated in pReqDataInfo using the getter setter methods that are to be implemented now
                2. pReqDataInfo/reqHdl may not be availbale here. Use userData.tUserData.tRequestHdl
                CMDC_Rcm_SetUserData(userData.tUserData.tRequestHdl, pUserData); */
            if (HTTP_API_ASYNC_Perform(cmdcHttpQueueHdl, httpSessionHdl, Cmdc_HttpAsyncNotificationCB, (void *)pUserData) != HTTP_API_E_OK)
            {
                CMDC_LOG_ERROR(("HTTP_API_ASYNC_Perform failed"));
            }
            else
            {
                lStatus = CMDC_API_STATUS_OK;
            }
        }
    } while(0);

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

static SYSTEM_STATUS Cmdc_GetHttpTimeoutValue(void)
{
    SYSTEM_STATUS           lStatus         = CMDC_API_STATUS_FAILED;
    SYSTEMCONFIG_HANDLE     lConfigHandle   = SYSTEMCONFIG_HANDLE_INVALID;

    CMDC_FN_ENTRY("Cmdc_GetHttpTimeoutValue");

    if (SYSTEMCONFIG_OpenFile(CMDC_CONFIG_FILENAME, &lConfigHandle) != SYSTEMCONFIG_STATUS_OK)
    {
        CMDC_LOG_ERROR(("SYSTEMCONFIG_OpenFile failed"));
    }
    else if (SYSTEMCONFIG_GetIntegerValue(lConfigHandle, "CMDC_RESPONSE", "CMDC_HTTP_RESPONSE_TIMEOUT", &g_Cmdc_HttpResponseTimeout) != SYSTEMCONFIG_STATUS_OK)
    {
        CMDC_LOG_ERROR(("SYSTEMCONFIG_GetIntegerValue failed"));
    }
    else if (SYSTEMCONFIG_CloseFile(lConfigHandle) != SYSTEMCONFIG_STATUS_OK)
    {
        CMDC_LOG_ERROR(("SYSTEMCONFIG_CloseFile failed"));
    }
    else
    {
        if (g_Cmdc_HttpResponseTimeout <= 0U)
        {
            CMDC_LOG_ERROR(("HTTP timeout set to %d; setting to default", g_Cmdc_HttpResponseTimeout));
            g_Cmdc_HttpResponseTimeout = CMDC_MAX_HTTP_RESPONSE_TIMEOUT;
        }
        CMDC_LOG_INFO(("HTTP response timeout = %d", g_Cmdc_HttpResponseTimeout));
        lStatus = CMDC_API_STATUS_OK;
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

static SYSTEM_STATUS Cmdc_GetHttpConnectTimeoutValue(void)
{
    SYSTEM_STATUS           lStatus         = CMDC_API_STATUS_FAILED;
    SYSTEMCONFIG_HANDLE     lConfigHandle   = SYSTEMCONFIG_HANDLE_INVALID;

    CMDC_FN_ENTRY("Cmdc_GetHttpConnectTimeoutValue");

    if (SYSTEMCONFIG_OpenFile(CMDC_CONFIG_FILENAME, &lConfigHandle) != SYSTEMCONFIG_STATUS_OK)
    {
        CMDC_LOG_ERROR(("SYSTEMCONFIG_OpenFile failed"));
    }
    else if (SYSTEMCONFIG_GetIntegerValue(lConfigHandle, "CMDC_REQUEST", "CMDC_HTTP_REQUEST_CONNECT_TIMEOUT", &g_Cmdc_HttpRequestConnectTimeout) != SYSTEMCONFIG_STATUS_OK)
    {
        CMDC_LOG_ERROR(("SYSTEMCONFIG_GetIntegerValue failed"));
    }
    else if (SYSTEMCONFIG_CloseFile(lConfigHandle) != SYSTEMCONFIG_STATUS_OK)
    {
        CMDC_LOG_ERROR(("SYSTEMCONFIG_CloseFile failed"));
    }
    else
    {
        if (g_Cmdc_HttpRequestConnectTimeout == 0U)
        {
            CMDC_LOG_ERROR(("HTTP timeout set to %d; setting to default", g_Cmdc_HttpRequestConnectTimeout));
            g_Cmdc_HttpRequestConnectTimeout = CMDC_MAX_HTTP_REQUEST_CONNECT_TIMEOUT;
        }
        CMDC_LOG_INFO(("HTTP response timeout = %d", g_Cmdc_HttpRequestConnectTimeout));
        lStatus = CMDC_API_STATUS_OK;
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

void Cmdc_CacheSendResponse(CMDC_API_Request_Handle         *requestHandle,
                            CMDC_API_Response_t             *response,
                            CMDC_API_RetrievalListenerCb    callback,
                            CMDC_API_UserTag                user_tag)
{
    Cmdc_CacheResponse_t lCacheResponse;

    CMDC_FN_ENTRY("Cmdc_CacheSendResponse");

    if (Cmdc_HandleCreate(&response->responseType, requestHandle) != CMDC_API_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Cmdc_HandleCreate failed"));
    }
    else
    {
        lCacheResponse.requestHandle = *requestHandle;
        lCacheResponse.response = response;
        lCacheResponse.callback = callback;
        lCacheResponse.user_tag = user_tag;

        if (SYSTEMITC_API_PostEvent(&g_Cmdc_HttpResponseQueue,
                                    CMDC_ITC_CACHE_SEND_RESPONSE,
                                    (void *)&lCacheResponse,
                                    sizeof(Cmdc_CacheResponse_t)) != SYSTEMITC_OK)
        {
            CMDC_LOG_ERROR(("Failed to post CMDC_ITC_CACHE_SEND_RESPONSE event"));
        }
        else
        {
            CMDC_LOG_INFO(("CMDC_ITC_CACHE_SEND_RESPONSE event posted"));
        }
    }
    CMDC_FN_EXIT(0);
}

/*SetCookieOption will be setting up HTTP Cookie
 *this cookie will be maintain localy by CMDC in a set of cookie list.
 *with passing type of cookie, cookie_value will be retreived.
 *Cookie type is nothing but differentiating n number of cookie within CMDC
 */
SYSTEM_STATUS Cmdc_SetCookieHeaderToHTTPRequest(HTTP_API_Handle_t *httpSessionHandle,
                                                             CMDC_CookieType_t cookieType)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;
    uint8_t *cookie_value = NULL;

    CMDC_FN_ENTRY("Cmdc_SetCookieHeaderToHTTPRequest");

    if(CMDC_API_STATUS_OK != CMDC_GetCookie(cookieType,&cookie_value))
    {
        /*If GetCookie Fails, it signify the cookie value has not already been set
          to CMDC g_cookie array. and allows us to set a callback to retrieve one when
          the response for this session handle will be retrieved. */

        if (HTTP_API_E_OK != HTTP_API_Setopt(httpSessionHandle, HTTP_API_OPT_HEADERFUNCTION, Cmdc_CookieHeadersCB)  )
        {
            CMDC_LOG_ERROR(("HTTP_API_Setopt: HTTP_API_OPT_HEADERFUNCTION failed"));
        }
        else if (HTTP_API_E_OK != HTTP_API_Setopt(httpSessionHandle, HTTP_API_OPT_WRITEHEADER, httpSessionHandle))
        {
            CMDC_LOG_ERROR(("HTTP_API_Setopt: HTTP_API_OPT_WRITEHEADER failed"));
        }
        else
        {
            status = CMDC_API_STATUS_OK;
        }
    }
    else
    {
        if(HTTP_API_E_OK  != HTTP_API_Setopt(httpSessionHandle,
                                         HTTP_API_OPT_COOKIELIST,
                                        (char*)cookie_value))
        {
            CMDC_LOG_WARN(("Set Header Option Offer Cookie failed"));
        }
        else
        {
          status = CMDC_API_STATUS_OK;
        }
        CMDC_FREE(cookie_value);
    }
    CMDC_FN_EXIT(status);
    return status;
}

void Cmdc_CacheSendAndDeleteResponse(CMDC_API_Request_Handle         *requestHandle,
                                                            CMDC_API_Response_t             *response,
                                                            CMDC_API_RetrievalListenerCb    callback,
                                                            CMDC_API_UserTag                user_tag)
{
    Cmdc_CacheResponse_t lCacheResponse;

    CMDC_FN_ENTRY("Cmdc_CacheSendAndDeleteResponse");

    if (Cmdc_HandleCreate(&response->responseType, requestHandle) != CMDC_API_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Cmdc_HandleCreate failed"));
    }
    else
    {
        lCacheResponse.requestHandle = *requestHandle;
        lCacheResponse.response = response;
        lCacheResponse.callback = callback;
        lCacheResponse.user_tag = user_tag;

        if (SYSTEMITC_API_PostEvent(&g_Cmdc_HttpResponseQueue,
                                    CMDC_ITC_CACHE_SEND_AND_DELETE_RESPONSE,
                                    (void *)&lCacheResponse,
                                    sizeof(Cmdc_CacheResponse_t)) != SYSTEMITC_OK)
        {
            CMDC_LOG_ERROR(("Failed to post CMDC_ITC_CACHE_SEND_AND_DELETE_RESPONSE event"));
        }
        else
        {
            CMDC_LOG_INFO(("CMDC_ITC_CACHE_SEND_AND_DELETE_RESPONSE event posted"));
        }
    }
    CMDC_FN_EXIT(0);
}

SYSTEM_STATUS Cmdc_SetHttpHostEntityHeader(const uint8_t *hostHdrStr)
{
    SYSTEM_STATUS retStatus = CMDC_API_STATUS_NOT_SUPPORTED;

    CMDC_FN_ENTRY("Cmdc_SetHttpHostEntityHeader");

    CMDC_FN_EXIT(retStatus);
    return retStatus;
}

