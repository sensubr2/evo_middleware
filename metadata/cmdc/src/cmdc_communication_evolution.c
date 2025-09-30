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
#include "parser_api.h"
#include "cmdc_request.h"
#include "cmdc_response.h"
#include "cmdc_response_pb_buffer.h"
#include "cmdc_response_pb.h"
#include "cmdc_struct_pb_common_response.h"

#include "cmdc_statemachine.h"

#define CMDC_HTTP_RESPONSE_THREAD_NAME      "CMDC_HTTP_RESPONSE_THREAD"
#define CMDC_SERVER_SECTION_NAME            "CMDC_SERVER"
#define CMDC_SERVER_NAME_LEN                100U
#define CMDC_MAX_HTTP_RESPONSES             10U
#define CMDC_MAX_HTTP_RESPONSE_TIMEOUT      90U
#define MAX_HTTP_HOST_HEADER_VALUE_LEN      32U /* including NULL byte */


/* Maximum chunks supported in a chunked encoded message */
#define CMDC_MAX_HTTP_RESPONSE_CHUNKS       (SYSTEMUTIL_DLIST_COUNT_T_MAX)


#define CMDC_HTTP_ASYNC_GET_CLIENT_HDL(X)          ( (CMDC_ClientRegister_Handle)((((Cmdc_Http_UserData_t *)(X->pUserData))->tUserData).tClientHdl))

/**
 * typedefs
 */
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

typedef struct cmdc_resp_thread_event_handler
{
    uint32_t event;
    void (*event_handler_func_ptr)(void *eventPayload);
}Cmdc_RespThreadEventHandler_t;


/**
 * static function prototypes
 */
void* Cmdc_HttpResponseThread(void* args);
void  Cmdc_HttpAsyncNotificationCBv1(HTTP_API_Handle_t *sessionHandle,
                                   HTTP_API_ASYNC_Event_t event,
                                   SYSTEM_STATUS status,
                                   void *userData);

void  Cmdc_HttpAsyncNotificationCBv2(HTTP_API_Handle_t *sessionHandle,
                                     HTTP_API_ASYNC_Event_t event,
                                     SYSTEM_STATUS status,
                                     void *userData);

size_t Cmdc_HttpWriteCB(const char *buffer, size_t size, size_t nitems, void *outstream);
static SYSTEM_STATUS Cmdc_HttpResponseThreadInit(void);
static SYSTEM_STATUS Cmdc_HttpResponseThreadTerm(void);
static SYSTEM_STATUS Cmdc_HttpResponseListCreate(SYSTEMUTIL_DLIST_List_t *httpResponseList);
static SYSTEM_STATUS Cmdc_HttpResponseListDestroy(SYSTEMUTIL_DLIST_List_t httpResponseList);
static SYSTEM_STATUS Cmdc_AddHttpResponse(Cmdc_HttpResponse_t *httpResponse);
static SYSTEM_STATUS Cmdc_HandleHttpResponse(Cmdc_HttpResponse_t *httpResponse);
static SYSTEM_STATUS Cmdc_GetHttpResponseBuffer(const HTTP_API_Handle_t *httpSessionHdl,
                                                uint8_t **responseBuffer);
static SYSTEM_STATUS Cmdc_HandleHttpAsync(const Cmdc_HttpAsync_t *httpAsync);
static SYSTEM_STATUS Cmdc_HandleHttpAsyncV2(const Cmdc_HttpAsync_t *httpAsync);
static int32_t Cmdc_ResponseListCompareHttpSessionHdl(const void *node, const void * value);

static SYSTEM_STATUS Cmdc_DeleteHttpResponse(const HTTP_API_Handle_t *httpSessionHdl);
static SYSTEM_STATUS Cmdc_GetHttpTimeoutValue(void);

static SYSTEM_STATUS Cmdc_ResetHttpResponseNode(Cmdc_HttpResponseNode_t *lResponseNode);

static CMDC_API_Extnd_Error_Group Cmdc_DetermineExtndErrorGroup(SYSTEM_STATUS httpStatus,
                                                                SYSTEM_STATUS cmdcStatus);
static SYSTEM_STATUS Cmdc_GetDefaultHttpHostEntityHeader(void);
void cmdcSetExtendedErrorInfo(const Cmdc_HttpAsync_t *httpAsync,
                             SYSTEM_STATUS cmdcIntStatus,
                             CMDC_Request_Data_Instance *pReqDataInfo,
                             uint32_t httpCode,
                             CMDC_API_Notify_Response_t *tNotifyResponse);

static void Cmdc_WriteCallbackEventHandler(void *eventPayload);
static void Cmdc_AsyncCallbackEventHandler(void *eventPayload);
static SYSTEM_STATUS Cmdc_HandleHTTPBufferCleanUp(HTTP_API_Handle_t *httpSessionHdl,
                                                  SYSTEM_STATUS statusToClient);
static SYSTEM_STATUS Cmdc_AddEvolutionHttpResponse(Cmdc_HttpResponse_t *httpResponse);
static SYSTEM_STATUS Cmdc_AddLibCurlHttpResponse(Cmdc_HttpResponse_t *httpResponse);
static SYSTEM_STATUS Cmdc_GetTagPropertyMaskValue(void);


/**
 * Static variable declarations
 */
static SYSTEMITC_API_QUEUE          g_Cmdc_HttpResponseQueue    = {0};
SYSTEMITC_API_QUEUE                 g_Cmdc_DelayedRequestQueue  = {0};
bool                                thread_delayed_request_shutdown = false;
SYSTEMUTIL_THR_Cond_t               cmdcConditionDelayedRequest   = SYSTEMUTIL_THR_COND_INITIALIZER;
static SYSTEMUTIL_THR_Cond_t        cmdcCondition               = SYSTEMUTIL_THR_COND_INITIALIZER;
static SYSTEMUTIL_THR_Thread_t      cmdcItcThreadId             = SYSTEMUTIL_THR_INITIALIZER;
HTTP_API_Handle_t                   *cmdcHttpSessionHdl         = NULL;
HTTP_API_ASYNC_Handle_t             *cmdcHttpQueueHdl           = NULL;
uint32_t                            cmdcMaxHttpParallelRequest  = 0U;
bool                                thread_shutdown             = false;
SYSTEMUTIL_DLIST_List_t             g_httpResponseList          = NULL;
static uint32_t                     g_Cmdc_HttpResponseTimeout  = CMDC_MAX_HTTP_RESPONSE_TIMEOUT;
static HTTP_API_Slist_t             *g_cmdcHttpHostHeader = NULL;


static Cmdc_RespThreadEventHandler_t cmdc_thread_event_handlers[] =
{
    {CMDC_ITC_HTTP_WRITE_CB, Cmdc_WriteCallbackEventHandler},
    {CMDC_ITC_HTTP_ASYNC_NOTIFICATION_CB, Cmdc_AsyncCallbackEventHandler},
    {CMDC_ITC_INVALID_EVENT, NULL} /* New event handlers shall be added before this */
};

/**
 * extern variables
 */
extern SYSTEMUTIL_CTX_Context       cmdcSysUtilCtx;
extern DIAG_LOG_uiSegmentId_t       cmdcDiagSegId;
extern MEMMAN_API_MemoryPoolHandle  *cmdcMemPoolHandle;
extern CMDC_API_MonitorErrorCallback g_monitorErrCallback;
extern SYSTEMUTIL_THR_Mutex_t        cmdcMonitorErrMutex;
extern SYSTEMUTIL_THR_Mutex_t       cmdcRequestConfgMutex;

uint32_t g_Cmdc_tag_property_mask = 0;

/**
 * Function definitions start from here
 */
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
        (void)Cmdc_GetDefaultHttpHostEntityHeader();
        (void)Cmdc_GetTagPropertyMaskValue();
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
    else
    {
        FreeParser();

        /* destroy HTTP host-header if any */
        if(NULL != g_cmdcHttpHostHeader)
        {
            HTTP_API_SlistFreeAll(g_cmdcHttpHostHeader);
            g_cmdcHttpHostHeader = NULL;
        }

        CMDC_LOG_INFO(("Successfully terminated communication"));
        status = CMDC_API_STATUS_OK;
    }

    CMDC_FN_EXIT(status);
    return status;
}


void Cmdc_UpdateSecurityHeader(void)
{
    return;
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


static void Cmdc_WriteCallbackEventHandler(void *eventPayload)
{
    Cmdc_HttpResponse_t *writeCbPayload = (Cmdc_HttpResponse_t *)eventPayload;
    SYSTEM_STATUS retStatus = CMDC_API_STATUS_FAILED;

    CMDC_FN_ENTRY("Cmdc_WriteCallbackEventHandler");

    if(NULL != writeCbPayload)
    {
        retStatus = Cmdc_HandleHttpResponse(writeCbPayload);
        if(CMDC_API_STATUS_OK != retStatus)
        {
            CMDC_LOG_ERROR(("Cmdc_HandleHttpResponse() failed with status = 0x%X", retStatus));
        }
    }

    CMDC_FN_EXIT(0);
    return;
}


static void Cmdc_AsyncCallbackEventHandler(void *eventPayload)
{
    Cmdc_HttpAsync_t *asyncCbPayload = (Cmdc_HttpAsync_t *)eventPayload;
    SYSTEM_STATUS retStatus = CMDC_API_STATUS_FAILED;

    CMDC_FN_ENTRY("Cmdc_AsyncCallbackEventHandler");

    if(NULL != asyncCbPayload)
    {
        if(CMDC_CLIENT_VERSION_v1 == asyncCbPayload->version)
        {
            retStatus = Cmdc_HandleHttpAsync(asyncCbPayload);
        }
        else if(CMDC_CLIENT_VERSION_v2 == asyncCbPayload->version)
        {
            if(SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_THR_MutexLock(&cmdcRequestConfgMutex))
            {
                retStatus = Cmdc_HandleHttpAsyncV2(asyncCbPayload);

                if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_MutexUnlock(&cmdcRequestConfgMutex))
                {
                    CMDC_LOG_ERROR(("Failed to unlock cmdcRequestConfgMutex mutex"));
                    retStatus = CMDC_API_STATUS_FAILED;
                }
            }
            else
            {
                CMDC_LOG_ERROR(("Failed to lock cmdcRequestConfgMutex mutex"));
                retStatus = CMDC_API_STATUS_FAILED;
            }
        }
    }

    CMDC_FN_EXIT(0);
    return;
}


void* Cmdc_HttpResponseThread(void* args)
{
    uint8_t payloadBuffer[SYSTEMITC_API_MAX_PAYLOAD_SIZE];
#ifdef ENABLE_LP64_SUPPORT	
    size_t payloadBufferSize = SYSTEMITC_API_MAX_PAYLOAD_SIZE;
    uintptr_t event = CMDC_ITC_INVALID_EVENT;
#else
    uint32_t payloadBufferSize = SYSTEMITC_API_MAX_PAYLOAD_SIZE;
    uint32_t event = CMDC_ITC_INVALID_EVENT;
#endif
    Cmdc_RespThreadEventHandler_t *eventHandler = NULL;
    SYSTEM_STATUS status = SYSTEMITC_OK;
    bool eventHandlerFound = false;

    CMDC_FN_ENTRY("Cmdc_HttpResponseThread");
    args = args; /* To keep Misra happy */

    thread_shutdown = false;

    while(true != thread_shutdown)
    {
        /* wait for event */
        status = SYSTEMITC_API_PendEvent(&g_Cmdc_HttpResponseQueue,
                                         SYSTEMITC_API_PEND_FOREVER);
        if(SYSTEMITC_OK == status)
        {
            /* read event */
            payloadBufferSize = SYSTEMITC_API_MAX_PAYLOAD_SIZE;
            status = SYSTEMITC_API_ReadEvent(&g_Cmdc_HttpResponseQueue,
                                             &event,
                                             payloadBuffer,
                                             &payloadBufferSize);

            if(SYSTEMITC_OK == status)
            {
                eventHandler = cmdc_thread_event_handlers;
                eventHandlerFound = false;

                /* loop through registered handlers to invoke event specific handler */
                while(eventHandler->event_handler_func_ptr)
                {
                    if(event == eventHandler->event)
                    {
                        /* call the appropriate handler for matched event */
                        (*eventHandler->event_handler_func_ptr)(payloadBuffer);
                        eventHandlerFound = true;
                        break;
                    }
                    else
                    {
                        eventHandler++;
                    }
                }

                if(false == eventHandlerFound)
                {
                    CMDC_LOG_ERROR(("Unknown event = %u posted to CMDC response queue", event));
                }
            }
            else
            {
                CMDC_LOG_ERROR(("Unable to read event from CMDC response queue, status = 0x%X", status));
            }
        }
    }

    (void)SYSTEMUTIL_THR_CondSignal(&cmdcCondition);

    /** Below function will never be called in evolution and at present this is
     * not implemented in CMCF Evolution framework. So commenting this out.
     */
    //SYSTEMUTIL_THR_Exit(0);

    CMDC_FN_EXIT(0);
    return NULL;
}


void Cmdc_HttpAsyncNotificationCBv1(HTTP_API_Handle_t *sessionHandle,
                                  HTTP_API_ASYNC_Event_t event,
                                  SYSTEM_STATUS status,
                                  void *userData)
{
    Cmdc_HttpAsync_t lHttpAsync = {HTTP_API_ASYNC_EVENT_UNDEF};

    CMDC_FN_ENTRY("Cmdc_HttpAsyncNotificationCBv1");

    CMDC_LOG_INFO(("event = %d, status = 0x%X, userData = 0x%X", event, status, (CMDC_ClientRegister_Handle)userData));

    lHttpAsync.httpSessionHdl = sessionHandle;
    lHttpAsync.event = event;
    lHttpAsync.status = status;
    lHttpAsync.pUserData = (Cmdc_Http_UserData_t *)userData;
    lHttpAsync.version = CMDC_CLIENT_VERSION_v1; 

    if(SYSTEMITC_API_PostEvent(&g_Cmdc_HttpResponseQueue,
                               CMDC_ITC_HTTP_ASYNC_NOTIFICATION_CB,
                               (void *)&lHttpAsync,
                               sizeof(Cmdc_HttpAsync_t)) != SYSTEMITC_OK)
    {
        CMDC_LOG_ERROR(("Failed to post HTTP_ASYNC_NOTIFICATION_CB event"));
    }
    else
    {
        CMDC_LOG_INFO(("HTTP_ASYNC_NOTIFICATION_CB event posted"));
    }

    CMDC_FN_EXIT(0);
    return;
}

void Cmdc_HttpAsyncNotificationCBv2(HTTP_API_Handle_t *sessionHandle,
                                    HTTP_API_ASYNC_Event_t event,
                                    SYSTEM_STATUS status,
                                    void *userData)
{
    Cmdc_HttpAsync_t lHttpAsync = {HTTP_API_ASYNC_EVENT_UNDEF};

    CMDC_FN_ENTRY("Cmdc_HttpAsyncNotificationCBv2");

    CMDC_LOG_INFO(("event = %d, status = 0x%X, userData = 0x%X", event, status, (CMDC_ClientRegister_Handle)userData));

    lHttpAsync.httpSessionHdl = sessionHandle;
    lHttpAsync.event = event;
    lHttpAsync.status = status;
/* userData is request handle, which was passed during Cmdc_SendRequestToHttp */
    lHttpAsync.pUserData = (Cmdc_Http_UserData_t *)userData;
    lHttpAsync.version = CMDC_CLIENT_VERSION_v2;    

    if(SYSTEMITC_API_PostEvent(&g_Cmdc_HttpResponseQueue,
                               CMDC_ITC_HTTP_ASYNC_NOTIFICATION_CB,
                               (void *)&lHttpAsync,
                               sizeof(Cmdc_HttpAsync_t)) != SYSTEMITC_OK)
    {
        CMDC_LOG_ERROR(("Failed to post HTTP_ASYNC_NOTIFICATION_CB event"));
    }
    else
    {
        CMDC_LOG_INFO(("HTTP_ASYNC_NOTIFICATION_CB event posted"));
    }

    CMDC_FN_EXIT(0);
    return;
}


/* This is the call back that we are going to get from the HTTP module  */
/* when there is some data available.                                   */
/* In case of evolution, we are going to get nitems as some Max value   */
/* In fusion it would usually be 1 or a small number. This would help   */
/* in knowing if this callback is from the Evolution HTTP or from the   */
/* Fusion HTTP (libcurl).                                               */
/* In case of Evolution, CMDC has to again query for the size and then  */
/* allocate the memory in its context and give that memory to the       */
/* HTTP client for a direct read. Where as in the Fusion case, we copy  */
/* the data here in the call back itself (Libcurl Context).             */
size_t Cmdc_HttpWriteCB(const char *buffer,
                        size_t size,
                        size_t nitems,
                        void *outstream)
{
    Cmdc_HttpResponse_t lHttpResponse = {0U};
    SYSTEM_STATUS lStatus = CMDC_API_STATUS_FAILED;
    uint8_t *lHttpResponseBuffer = NULL;
    size_t lBytes = 0U;

    CMDC_FN_ENTRY("Cmdc_HttpWriteCB");

    lBytes = size * nitems;

    /* If nitems is less than 0, then size is unknown(Evolution case) */
    if((int32_t)nitems < 0)
    {
        /* as we dont know the size, we pass the buffer as NULL with size as 0 */
        lHttpResponse.httpSessionHdl = (HTTP_API_Handle_t *)outstream;
        lHttpResponse.responseBuffer = NULL;
        lHttpResponse.bufferSize = (uint32_t)lBytes;
        lStatus = CMDC_API_STATUS_OK;
    }
    else    /* this is for fusion case */
    {
        lHttpResponseBuffer = (uint8_t *)CMDC_MALLOC((uint32_t)lBytes);
        if(NULL == lHttpResponseBuffer)
        {
            CMDC_LOG_ERROR(("CMDC_MALLOC failed; size = %u", lBytes));
            lStatus = CMDC_API_STATUS_MEMORY_UNAVAILABLE;
        }
        else
        {
            (void)memcpy(lHttpResponseBuffer, buffer, lBytes);

            lHttpResponse.httpSessionHdl = (HTTP_API_Handle_t *)outstream;
            lHttpResponse.responseBuffer = lHttpResponseBuffer;
            lHttpResponse.bufferSize = (uint32_t)lBytes;
            lStatus = CMDC_API_STATUS_OK;
        }
    }

    if(CMDC_API_STATUS_OK != lStatus)
    {
        CMDC_LOG_ERROR(("Error occured in the Cmdc_HttpWriteCB"));
        lBytes = 0U;
    }
    else if(SYSTEMITC_API_PostEvent(&g_Cmdc_HttpResponseQueue,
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
    else
    {
        CMDC_LOG_INFO(("HTTP_WRITE_CB event posted"));
    }

    CMDC_FN_EXIT(lBytes);
    return lBytes;
}


static SYSTEM_STATUS Cmdc_HttpResponseChunkListCreate(SYSTEMUTIL_DLIST_List_t *httpResponseChunkList)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;

    CMDC_FN_ENTRY("Cmdc_HttpResponseChunkListCreate");

    if(Cmdc_ListCreate(httpResponseChunkList, CMDC_MAX_HTTP_RESPONSE_CHUNKS) != CMDC_API_STATUS_OK)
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


static SYSTEM_STATUS Cmdc_HttpResponseChunkListDestroy(SYSTEMUTIL_DLIST_List_t httpResponseChunkList)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;

    CMDC_FN_ENTRY("Cmdc_HttpResponseChunkListDestroy");

    if (Cmdc_ListDestroy(httpResponseChunkList) != CMDC_API_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Cmdc_ListDestroy failed"));
    }
    else
    {
        CMDC_LOG_INFO(("Http response chunk-list successfully destroyed"));
        status = CMDC_API_STATUS_OK;
    }

    CMDC_FN_EXIT(status);
    return status;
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



static SYSTEM_STATUS Cmdc_HandleHTTPBufferCleanUp(HTTP_API_Handle_t *httpSessionHdl,
                                                  SYSTEM_STATUS statusToClient)
{
    SYSTEM_STATUS retStatus = CMDC_API_STATUS_FAILED;
    CMDC_STATE previous_state = CMDC_STATE_INVALID;
    CMDC_API_Request_Handle lReqHdl;
    CMDC_API_Notify_Response_t tNotifyResponse = {0};
    CMDC_Request_Data_Instance *pReqDataInfo = NULL;

    CMDC_FN_ENTRY("Cmdc_HandleHTTPBufferCleanUp");

    if(CMDC_API_STATUS_OK == Cmdc_Rcm_GetRequestHandleByHttpHandle(httpSessionHdl,
                                                                   &lReqHdl))
    {
        if(SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_THR_MutexLock(&cmdcRequestConfgMutex))
        {

            if(CMDC_API_STATUS_OK == attempt_to_state_Change(lReqHdl,
                                                             httpSessionHdl,
                                                             CMDC_EVENT_PARSE_DATA,
                                                             &previous_state))
            {
            
                if(CMDC_API_STATUS_OK == attempt_to_state_Change(lReqHdl,
                                                                 httpSessionHdl,
                                                                 CMDC_EVENT_NOTIFY_RESPONSE,
                                                                 &previous_state))
                {
                    if(CMDC_API_STATUS_OK == CMDC_RCM_GetRequestInfo(lReqHdl, &pReqDataInfo))
                    {
                        /** Notify client that some error occured while adding HTTP response chunks.
                         * Destroy the on-going HTTP-Session, and delete the http response chunks.
                         */
                        (void)Cmdc_DeleteHttpResponse(httpSessionHdl);

                        HTTP_API_SessionDestroy(httpSessionHdl);
                        pReqDataInfo->httpSessionHdl = NULL;

                        tNotifyResponse.user_tag = pReqDataInfo->req_config_params.user_tag;
                        tNotifyResponse.request_handle = pReqDataInfo->request_handle;
                        tNotifyResponse.responseType = pReqDataInfo->req_config_params.reqId;
                        tNotifyResponse.status = statusToClient;

                        pReqDataInfo->req_config_params.callback(&tNotifyResponse);
                        CMDC_LOG_INFO(("Error occured while adding HTTP Responses. Notifying the client"));

                        if(CMDC_API_STATUS_OK != attempt_to_state_Change(lReqHdl,
                                                                         NULL,
                                                                         CMDC_EVENT_RESPONSE_NOTIFIED,
                                                                         &previous_state))
                        {
                            if(CMDC_STATE_PENDING_DESTROY == previous_state)
                            {
                                CMDC_RCM_Request_Destroy(pReqDataInfo->request_handle);
                            }
                            else
                            {
                                CMDC_LOG_WARN(("Response removed succesfully, Request is not in PENDING_DESTROY State."));
                            }
                        }
                        else
                        {
                            /* With state-machine changes one shouldn't come here */
                        }
                    }
                    else
                    {
                        /* With state-machine changes one shouldn't come here */
                        CMDC_LOG_ERROR(("Unable to find requestDataInstance based on request handle"));
                    }
                }
                else
                {
                    /** We are here because client would have destroyed the request by this time
                     * During destroy HTTP_Async_Cancel_Download() would have been called which
                     * eventually generates cancel event. Cleaning of HTTP buffers and 
                     * HTTP_API_SessionDestroy() is done while processing cancel event.
                     * So not calling HTTP_API_SessionDestroy() here. Calling Cmdc_DeleteHttpResponse()
                     * one-more time is not problem as it is called from CMDC context only(serialized).
                     */
                     //HTTP_API_SessionDestroy(httpSessionHdl);
                     Cmdc_DeleteHttpResponse(httpSessionHdl);
                }

            }
            else
            {
                /** We are here because client would have destroyed the request by this time
                 * During destroy HTTP_Async_Cancel_Download() would have been called which
                 * eventually generates cancel event. Cleaning of HTTP buffers and 
                 * HTTP_API_SessionDestroy() is done while processing cancel event.
                 * So not calling HTTP_API_SessionDestroy() here. Calling Cmdc_DeleteHttpResponse()
                 * one-more time is not problem as it is called from CMDC context only(serialized).
                 */
                 //HTTP_API_SessionDestroy(httpSessionHdl);
                 Cmdc_DeleteHttpResponse(httpSessionHdl);
            }

            SYSTEMUTIL_THR_MutexUnlock(&cmdcRequestConfgMutex);
        }
    }
    else
    {
        /** We are here because client would have destroyed the request by this time
         * During destroy HTTP_Async_Cancel_Download() would have been called which
         * eventually generates cancel event. Cleaning of HTTP buffers and 
         * HTTP_API_SessionDestroy() is done while processing cancel event.
         * So not calling HTTP_API_SessionDestroy() here. Calling Cmdc_DeleteHttpResponse()
         * one-more time is not problem as it is called from CMDC context only(serialized).
         */
         //HTTP_API_SessionDestroy(httpSessionHdl);
         Cmdc_DeleteHttpResponse(httpSessionHdl);
    }

    CMDC_FN_EXIT(retStatus);
    return retStatus;
}


static SYSTEM_STATUS Cmdc_HandleHttpResponse(Cmdc_HttpResponse_t *httpResponse)
{
    SYSTEM_STATUS retStatus = CMDC_API_STATUS_FAILED;
    CMDC_STATE previousState = CMDC_STATE_INVALID;
    CMDC_API_Request_Handle lReqHdl;

    CMDC_FN_ENTRY("Cmdc_HandleHttpResponse");

    if(CMDC_API_STATUS_OK == Cmdc_Rcm_GetRequestHandleByHttpHandle(httpResponse->httpSessionHdl,
                                                                   &lReqHdl))
    {
        /** CAUTION: After we have changed the state to CAPTURE_DATA, if CANCEL
         * or DESTROY is called, HTTP_API_Session_CancelDownload would have called
         * and request state would have been changed in client context.
         * DESTROY will remove the request data instance from RCM list and
         * hence no reference to it must be made in below AddHTTPResponse calls.
         */
        if(CMDC_API_STATUS_OK == attempt_to_state_Change(lReqHdl,
                                                         httpResponse->httpSessionHdl,
                                                         CMDC_EVENT_RECV_DATA,
                                                         &previousState))
        {
            retStatus = Cmdc_AddHttpResponse(httpResponse);

            if(CMDC_API_STATUS_OK != retStatus)
            {
                Cmdc_HandleHTTPBufferCleanUp(httpResponse->httpSessionHdl,
                                             retStatus);
            }
        }
        /*else
        {
            If this has happened, then EITHER Cancel/Destroy request must have
            been called and HTTP_API_ASYNC_CancelDownload() would have been called,
            which would produce ASYNC_DOWNLOAD_CANCELED event. All the clean-up
            will be done while handling cancel event.
        }*/
    }

    /** Incase of libcurl HTTP, in write callback CMDC-C might have copied
     * HTTP response locally. This needs to be freed-up when unable to find
     * any request handle based on http session handle or in error scenarios.
     */
    if(CMDC_API_STATUS_OK != retStatus)
    {
        if(NULL != httpResponse->responseBuffer)
        {
            CMDC_FREE(httpResponse->responseBuffer);
            httpResponse->responseBuffer = NULL;
        }
    }

    CMDC_FN_EXIT(retStatus);
    return retStatus;
}


static CMDC_API_Extnd_Error_Group Cmdc_DetermineExtndErrorGroup(SYSTEM_STATUS httpStatus,
                                                                SYSTEM_STATUS cmdcStatus)
{
    CMDC_API_Extnd_Error_Group extndErrGroup = CMDC_API_EXTND_ERROR_GROUP_UNDEF;

    CMDC_FN_ENTRY("Cmdc_DetermineExtndErrorGroup");

/** If there is memory/parser error in CMDC, we will be giving prority to
 * internal error eventhough there is HTTP error at that time.
 */
    if((CMDC_API_STATUS_PARSER_ERROR == cmdcStatus) ||
       (CMDC_API_STATUS_MEMORY_UNAVAILABLE == cmdcStatus))
    {
        extndErrGroup = CMDC_API_EXTND_ERROR_GROUP_INTERNAL;
    }
    else /* for remaining all other errors, give the priority to HTTP errors */
    {
        switch(httpStatus)
        {
            case HTTP_API_E_OK:
            {
                if(CMDC_API_STATUS_OK != cmdcStatus)
                {
                    extndErrGroup = CMDC_API_EXTND_ERROR_GROUP_INTERNAL;
                }
            }
            break;

            case HTTP_API_E_LOGIN_DENIED:
            case HTTP_API_E_HTTP_RETURNED_ERROR:
            case HTTP_API_E_TOO_MANY_REDIRECTS:
            {
                extndErrGroup = CMDC_API_EXTND_ERROR_GROUP_SERVER;
            }
            break;

            case HTTP_API_E_UNSUPPORTED_PROTOCOL:
            case HTTP_API_E_COULDNT_RESOLVE_HOST:
            case HTTP_API_E_COULDNT_CONNECT:
            default:
            {
                extndErrGroup = CMDC_API_EXTND_ERROR_GROUP_COMMUNICATION;
            }
            break;
        }
    }

    CMDC_FN_EXIT(extndErrGroup);
    return extndErrGroup;
}


static SYSTEM_STATUS Cmdc_HandleHttpAsyncV2(const Cmdc_HttpAsync_t *httpAsync)
{
    SYSTEM_STATUS retStatus = CMDC_API_STATUS_FAILED;
    SYSTEM_STATUS cmdcIntStatus = CMDC_API_STATUS_OK;
    SYSTEM_STATUS HTTPStatus = HTTP_API_E_OK;
    uint8_t *buffer = NULL;
    uint32_t httpCode = 0U;
    CMDC_Request_Data_Instance *pReqDataInfo = NULL;
    CMDC_API_Notify_Response_t tNotifyResponse = {0};
    uint8_t notifyClient = false;   /* notifies the client through callback */
    CMDC_STATE previous_state = CMDC_STATE_INVALID;

    CMDC_FN_ENTRY("Cmdc_HandleHttpAsyncV2");
    CMDC_LOG_INFO(("event = %d, status = %d, httpSessionHdl = %p", httpAsync->event, httpAsync->status, httpAsync->httpSessionHdl));

    do
    {
        if(CMDC_RCM_GetRequestInfo((CMDC_API_Request_Handle)(httpAsync->pUserData), &pReqDataInfo) != CMDC_API_STATUS_OK)
        {
            CMDC_LOG_ERROR(("CMDC_RCM_GetRequestInfo failed"));
            if(Cmdc_DeleteHttpResponse(httpAsync->httpSessionHdl) != CMDC_API_STATUS_OK)
            {
                CMDC_LOG_ERROR(("Cmdc_DeleteHttpResponse failed"));
            }
            HTTP_API_SessionDestroy(httpAsync->httpSessionHdl);
            break;
        }

/* Shall be able to notify client from now on, as we got info about client */
        notifyClient = true;
        HTTPStatus = HTTP_API_GetInfo(httpAsync->httpSessionHdl, HTTP_API_INFO_RESPONSE_CODE, &httpCode);
        if(HTTP_API_E_OK != HTTPStatus)
        {
            CMDC_LOG_INFO(("HTTP_API_GetInfo failed while reading HTTP response code"));
        }

        switch(httpAsync->event)
        {
            case HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED:
            {
                if( CMDC_API_STATUS_OK == attempt_to_state_Change( (CMDC_API_Request_Handle)(httpAsync->pUserData),
                                                                   httpAsync->httpSessionHdl,
                                                                   CMDC_EVENT_PARSE_DATA,
                                                                   &previous_state) )
                {
                    cmdcIntStatus = Cmdc_GetHttpResponseBuffer(httpAsync->httpSessionHdl, &buffer);
                    if(CMDC_API_STATUS_OK != cmdcIntStatus)
                    {
                        CMDC_LOG_ERROR(("Unable to get HTTP response buffer"));
                    }

                    (void)Cmdc_DeleteHttpResponse(httpAsync->httpSessionHdl);

                    if(NULL != buffer)
                    {
                        CMDC_LOG_INFO(("Buffer is retrived successfully"));
                        CMDC_LOG_INFO(("buffer = %s", buffer));
                        cmdcIntStatus  = Cmdc_HandleResponseV2(pReqDataInfo,
                                                               buffer,
                                                               &tNotifyResponse,
                                                               httpCode);
                        CMDC_FREE(buffer);
                        buffer = NULL;
                    }
                }
                else
                {
                    notifyClient = false;

/*  Couldnt go to PARSE_DATA : CANCEL/DESTROY Could have been called.
    Or this must be the response for some other HTTP Session which was
    previously associated with this request
    HTTP_API_SessionCancelDownload() would have been called in both CANCEL and DESTROY
    This will produce the CANCEL_DOWNLOAD event, where cleanup will be done.*/

                    CMDC_LOG_ERROR(("Cancel/Destroy has been given could not parse."));
                    if( CMDC_API_STATUS_OK != Cmdc_DeleteHttpResponse(httpAsync->httpSessionHdl) )
                    {
                        CMDC_LOG_ERROR(("Cmdc_DeleteHttpResponse failed"));
                    }
                }
                retStatus = CMDC_API_STATUS_OK;
            }
            break;

            case HTTP_API_ASYNC_EVENT_ERROR:
            {
                Cmdc_DeleteHttpResponse(httpAsync->httpSessionHdl);
                if(CMDC_API_STATUS_OK == attempt_to_state_Change( (CMDC_API_Request_Handle)(httpAsync->pUserData),
                                                                  httpAsync->httpSessionHdl,
                                                                  CMDC_EVENT_RECV_DATA,
                                                                  &previous_state) )
                {
                    if(CMDC_API_STATUS_OK != attempt_to_state_Change( (CMDC_API_Request_Handle)(httpAsync->pUserData),
                                                                      httpAsync->httpSessionHdl,
                                                                      CMDC_EVENT_PARSE_DATA,
                                                                      &previous_state) )
                    {
                        notifyClient = false;
/* HTTP_API_SessionCancelDownload() would have been called in both CANCEL and DESTROY
   This will produce the CANCEL_DOWNLOAD event, where cleanup will be done.*/
                       CMDC_LOG_ERROR(("Cancel/Destroy has been given could not parse."));
                    }
                }
                else
                {
                    notifyClient = false;

/* HTTP_API_SessionCancelDownload() would have been called in both CANCEL and DESTROY
   This will produce the CANCEL_DOWNLOAD event, where cleanup will be done.*/

                   CMDC_LOG_ERROR(("Cancel/Destroy has been given could not parse."));
                }
                retStatus = CMDC_API_STATUS_OK;
            }
            break;

            case HTTP_API_ASYNC_EVENT_DOWNLOAD_CANCELED:
            {
/* If application cancel the request, don't notify through callback */
                notifyClient = false;

/* delete the data that was received before cancelling the request */
                (void)Cmdc_DeleteHttpResponse(httpAsync->httpSessionHdl);
                retStatus = CMDC_API_STATUS_OK;
            }
            break;

            default:
            {
                CMDC_LOG_ERROR(("Invalid HTTP Async event received. Not processing this"));
            }
            break;
        }



        if(true == notifyClient)
        {
            if(CMDC_API_STATUS_OK == attempt_to_state_Change( (CMDC_API_Request_Handle)(httpAsync->pUserData),
                                                               httpAsync->httpSessionHdl,
                                                               CMDC_EVENT_NOTIFY_RESPONSE,
                                                               &previous_state) )
            {

/** Extended error group basically depends on HTTP status which tells
 * about HTTP communication or server returned errors if any, and
 * cmdcIntStatus tells about error that occured internal to CMDC-C.
 */
                cmdcSetExtendedErrorInfo(httpAsync,
                                         cmdcIntStatus,
                                         pReqDataInfo,
                                         httpCode,
                                         &tNotifyResponse);

                tNotifyResponse.user_tag = pReqDataInfo->req_config_params.user_tag;
                tNotifyResponse.request_handle = (CMDC_API_Request_Handle)(httpAsync->pUserData);
                tNotifyResponse.responseType = pReqDataInfo->req_config_params.reqId;
/* callback to client is provided here */
                pReqDataInfo->req_config_params.callback(&tNotifyResponse);

                CMDC_LOG_INFO(("client successfully notified"));

                if(CMDC_API_STATUS_OK != attempt_to_state_Change( (CMDC_API_Request_Handle)(httpAsync->pUserData),
                                                                                  NULL,
                                                                                  CMDC_EVENT_RESPONSE_NOTIFIED,
                                                                                  &previous_state) )
                {
/* This could happen only if there is some internal ERROR */
                    if(CMDC_STATE_PENDING_DESTROY == previous_state)
                    {
                        if( CMDC_API_STATUS_OK != CMDC_RCM_Request_Destroy((CMDC_API_Request_Handle)(httpAsync->pUserData))  )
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
/* Couldnt go to NOTIFY CLIENT : CANCEL/DESTROY Could have been called when we
were parsing. In this case HTTP_CANCEL_Download() would not have been called,
so we need to explicitly Destroy the HTTP Session(no Call back form HTTP will
be given when destroying, only when cancelling). No Need to remove the chunk
buffers as they would have been removed before parsing */
                CMDC_ResponseMgr_Response_Destroy(tNotifyResponse.response_handle);
                if(CMDC_STATE_PENDING_DESTROY == previous_state)
                {
                    if(CMDC_API_STATUS_OK != (cmdcIntStatus = CMDC_RCM_Request_Destroy((CMDC_API_Request_Handle)(httpAsync->pUserData))))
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

/* ULive01287729 : [VIASAT-OTT] [MAIN] Box crashes on boot-up with OTT CI build */
        if(tNotifyResponse.error_response != NULL)
        {
            Free_Error_Response(tNotifyResponse.error_response);

            CMDC_FREE(tNotifyResponse.error_response);
            tNotifyResponse.error_response = NULL;
        }

        if(CMDC_API_STATUS_OK == Cmdc_Rcm_ResetRequestHttpHandle((CMDC_API_Request_Handle)(httpAsync->pUserData), httpAsync->httpSessionHdl))
        {
            CMDC_LOG_INFO(("Cmdc_Rcm_ResetRequestHttpHandle succesfull"));
        }

        HTTP_API_SessionDestroy(httpAsync->httpSessionHdl);

    }while(0);

    CMDC_FN_EXIT(retStatus);
    return retStatus;
}

void cmdcSetExtendedErrorInfo(const Cmdc_HttpAsync_t *httpAsync,
                             SYSTEM_STATUS cmdcIntStatus,
                             CMDC_Request_Data_Instance *pReqDataInfo,
                             uint32_t httpCode,
                             CMDC_API_Notify_Response_t *tNotifyResponse)
{

    SYSTEM_STATUS HTTPStatus = HTTP_API_E_OK;
    CMDC_API_Extnd_Error_Group errorGroup = CMDC_API_EXTND_ERROR_GROUP_UNDEF;

    CMDC_FN_ENTRY("cmdcSetxtendedErrorInfo");

/** Extended error group basically depends on HTTP status which tells
 * about HTTP communication or server returned errors if any, and
 * cmdcIntStatus tells about error that occured internal to CMDC-C.
 */
    HTTPStatus = httpAsync->status;
    errorGroup = Cmdc_DetermineExtndErrorGroup(HTTPStatus, cmdcIntStatus);
    switch(errorGroup)
    {
        case CMDC_API_EXTND_ERROR_GROUP_INTERNAL:
        {
            (void)CMDC_RCM_Set_ExtndInternalError(pReqDataInfo, cmdcIntStatus);
            tNotifyResponse->status = cmdcIntStatus ;
        }
        break;

        case CMDC_API_EXTND_ERROR_GROUP_COMMUNICATION:
        {
            (void)CMDC_RCM_Set_ExtndComunicationError(pReqDataInfo, HTTPStatus);
            tNotifyResponse->status = CMDC_API_STATUS_HTTP_COMM_ERROR;
        }
        break;

        case CMDC_API_EXTND_ERROR_GROUP_SERVER:
        {
            (void)CMDC_RCM_Set_ExtndServerError(pReqDataInfo, HTTPStatus, httpCode, tNotifyResponse->error_response);
            tNotifyResponse->status = CMDC_API_STATUS_SERVER_ERROR;
        }
        break;

        default:
        {
            tNotifyResponse->status = cmdcIntStatus;
        }
        break;
    }

    CMDC_FN_EXIT(0);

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

    CMDC_FN_ENTRY("Cmdc_HandleHttpAsync");

    CMDC_LOG_INFO(("event = %d, status = %d, clientHdl = 0x%x", httpAsync->event, httpAsync->status, (CMDC_ClientRegister_Handle)CMDC_HTTP_ASYNC_GET_CLIENT_HDL(httpAsync)));

    switch(httpAsync->event)
    {
        case HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED:
            if(Cmdc_GetClient((CMDC_ClientRegister_Handle)CMDC_HTTP_ASYNC_GET_CLIENT_HDL(httpAsync), &lRegisteredClient) != CMDC_API_STATUS_OK)
            {
                CMDC_LOG_ERROR(("Cmdc_GetClient failed"));
            }
            else if((node = SYSTEMUTIL_DLIST_Find(lRegisteredClient.requestList, httpAsync->httpSessionHdl, Cmdc_RequestListCompareHttpSessionHdl))
                                                  == SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
            {
                CMDC_LOG_ERROR(("SYSTEMUTIL_DLIST_Find failed"));
            }
            else if((lClientRequest = (Cmdc_ClientRequest_t *)SYSTEMUTIL_DLIST_NodeGet(node)) == NULL)
            {
                CMDC_LOG_ERROR(("SYSTEMUTIL_DLIST_NodeGet failed"));
            }
            else
            {
                if(HTTP_API_GetInfo(httpAsync->httpSessionHdl, HTTP_API_INFO_RESPONSE_CODE, &http_code) != HTTP_API_E_OK)
                {
                    CMDC_LOG_INFO(("HTTP_API_GetInfo failed"));
                }
                CMDC_LOG_INFO(("http_code = %d", http_code));

                if((lClientRequest->httpRequestMethod == CMDC_HTTP_REQUEST_METHOD_GET)
                    || ((lClientRequest->requestType == CMDC_API_RETRIEVAL_TYPE_RESERVE_PRODUCT) && (http_code != 204U)))
                {
                    if(Cmdc_GetHttpResponseBuffer(httpAsync->httpSessionHdl, &buffer) != CMDC_API_STATUS_OK)
                    {
                        CMDC_LOG_ERROR(("Cmdc_GetHttpResponseBuffer failed"));
                    }
                }

                (void)memset(&lResponse, 0, sizeof(CMDC_API_Response_t));
                lResponse.responseType = lClientRequest->requestType;

                if((lClientRequest->httpRequestMethod == CMDC_HTTP_REQUEST_METHOD_GET)
                    ||((lClientRequest->requestType == CMDC_API_RETRIEVAL_TYPE_RESERVE_PRODUCT)&&(http_code != 204U)))
                {
                    cbStatus = Cmdc_HandleResponse(lClientRequest->requestType,
                                                   &lClientRequest->requestParams,
                                                   buffer,
                                                   &lResponse,
                                                   http_code);

                    if(NULL != buffer)
                    {
                        CMDC_FREE(buffer);
                        buffer = NULL;
                    }
                }
                else
                {
                    initErrorResponse(&(lResponse.error_response));
                    if(http_code != 204U)
                    {
                        cbStatus = CMDC_API_STATUS_FAILED;
                    }
                }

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

                if(Cmdc_DeleteHttpResponse(httpAsync->httpSessionHdl) != CMDC_API_STATUS_OK)
                {
                    CMDC_LOG_ERROR(("Cmdc_DeleteHttpResponse failed"));
                }

                userTag = lClientRequest->userTag;
                lClientRequest->clientCB(lClientRequest->requestHandle, userTag, cbStatus, &lResponse);

                if((lClientRequest->httpRequestMethod == CMDC_HTTP_REQUEST_METHOD_GET)
                    || ((lClientRequest->requestType == CMDC_API_RETRIEVAL_TYPE_RESERVE_PRODUCT)&&(http_code != 204U)))
                {
                    CMDC_FreeResponse(&lResponse);
                }

                if(SYSTEMUTIL_DLIST_Remove(lRegisteredClient.requestList, node) != SYSTEMUTIL_STATUS_OK)
                {
                    CMDC_LOG_ERROR(("SYSTEMUTIL_DLIST_Remove failed"));
                }
                else if(SYSTEMUTIL_DLIST_NodeDestroy(node) != SYSTEMUTIL_STATUS_OK)
                {
                    CMDC_LOG_ERROR(("SYSTEMUTIL_DLIST_NodeDestroy failed"));
                }
                else if(Cmdc_ClientRequestHandleDestroy(lClientRequest->requestHandle) != CMDC_API_STATUS_OK)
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
            if(Cmdc_GetClient((CMDC_ClientRegister_Handle)CMDC_HTTP_ASYNC_GET_CLIENT_HDL(httpAsync), &lRegisteredClient) != CMDC_API_STATUS_OK)
            {
                CMDC_LOG_ERROR(("Cmdc_GetClient failed"));
            }
            else if((node = SYSTEMUTIL_DLIST_Find(lRegisteredClient.requestList, httpAsync->httpSessionHdl, Cmdc_RequestListCompareHttpSessionHdl))
                    != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
            {
                CMDC_LOG_INFO(("Node of httpSessionHdl 0x%x exists", httpAsync->httpSessionHdl));
                if((lClientRequest = (Cmdc_ClientRequest_t *)SYSTEMUTIL_DLIST_NodeGet(node)) == NULL)
                {
                    CMDC_LOG_ERROR(("SYSTEMUTIL_DLIST_NodeGet failed"));
                }
                else
                {
                    CMDC_LOG_INFO(("requestType = %d, sessionHdl = 0x%x", lClientRequest->requestType, lClientRequest->sessionHandle));

                    if(Cmdc_DeleteHttpResponse(httpAsync->httpSessionHdl) != CMDC_API_STATUS_OK)
                    {
                        CMDC_LOG_ERROR(("Cmdc_DeleteHttpResponse failed"));
                    }

                    userTag = lClientRequest->userTag;

                    if(httpAsync->status == HTTP_API_E_OPERATION_TIMEOUTED)
                    {
                        CMDC_LOG_ERROR(("HTTP timeout occurred"));
                        lClientRequest->clientCB(lClientRequest->requestHandle, userTag, CMDC_API_STATUS_TIMEOUT, NULL);
                    }
                    else
                    {
                        initErrorResponse(&(lResponse.error_response));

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

                        lClientRequest->clientCB(lClientRequest->requestHandle, userTag, CMDC_API_STATUS_FAILED, &lResponse);
                    }

                    if(SYSTEMUTIL_DLIST_Remove(lRegisteredClient.requestList, node) != SYSTEMUTIL_STATUS_OK)
                    {
                        CMDC_LOG_ERROR(("SYSTEMUTIL_DLIST_Remove failed"));
                    }
                    else if(SYSTEMUTIL_DLIST_NodeDestroy(node) != SYSTEMUTIL_STATUS_OK)
                    {
                        CMDC_LOG_ERROR(("SYSTEMUTIL_DLIST_NodeDestroy failed"));
                    }
                    else if(Cmdc_ClientRequestHandleDestroy(lClientRequest->requestHandle) != CMDC_API_STATUS_OK)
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
                CMDC_LOG_INFO(("To keep Misra happy"));
            }
            break;

        default:
            CMDC_LOG_ERROR(("Invalid Http async event"));
    }

    /* Destroy the HTTP session */
    HTTP_API_SessionDestroy(httpAsync->httpSessionHdl);

    CMDC_FN_EXIT(status);
    return status;
}


static SYSTEM_STATUS Cmdc_StoreResponse(const Cmdc_HttpResponse_t *httpResponse)
{
    SYSTEMUTIL_DLIST_ListNode_t lRespNode = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    SYSTEMUTIL_DLIST_ListNode_t lChunkNode = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    Cmdc_HttpResponseNode_t *lHttpResponseNode = NULL;
    Cmdc_HttpResponseChunk_t *lHttpResponseChunk = NULL;
    SYSTEM_STATUS retStatus = CMDC_API_STATUS_FAILED;
    bool listFull = false;

    CMDC_FN_ENTRY("Cmdc_StoreResponse");

    /* If the node with "httpResponse->httpSessionHdl" already exists, append the response buffer */
    if ((lRespNode = SYSTEMUTIL_DLIST_Find(g_httpResponseList, httpResponse->httpSessionHdl, Cmdc_ResponseListCompareHttpSessionHdl))
            != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
    {
        do
        {
            /* first get the response node */
            if((lHttpResponseNode = (Cmdc_HttpResponseNode_t *)SYSTEMUTIL_DLIST_NodeGet(lRespNode)) == NULL)
            {
                CMDC_LOG_ERROR(("Unable to get the HTTP response node in DList"));
                goto ERR_RESPONSE_CHUNK_NODE_NOTHING;
            }

            /* check if the chunked link list is full */
            if (SYSTEMUTIL_DLIST_IsFull(lHttpResponseNode->chunkList, &listFull) != SYSTEMUTIL_STATUS_OK)
            {
                CMDC_LOG_ERROR(("SYSTEMUTIL_DLIST_IsFull returns NOT_OK for HTTP response chunk-list"));
                goto ERR_RESPONSE_CHUNK_NODE_NOTHING;
            }

            if(listFull == true)
            {
                CMDC_LOG_ERROR(("HTTP response chunk list is full"));
                goto ERR_RESPONSE_CHUNK_NODE_NOTHING;
            }

            /* allocate memory for the chunk node */
            if((lHttpResponseChunk = (Cmdc_HttpResponseChunk_t *)CMDC_MALLOC(sizeof(Cmdc_HttpResponseChunk_t))) == NULL)
            {
                retStatus = CMDC_API_STATUS_MEMORY_UNAVAILABLE;
                CMDC_LOG_ERROR(("CMDC memory allocation request failed"));
                goto ERR_RESPONSE_CHUNK_NODE_MALLOC_FAILED;
            }

            lHttpResponseChunk->bufferSize = httpResponse->bufferSize;
            lHttpResponseChunk->responseBuffer = httpResponse->responseBuffer;

            if(SYSTEMUTIL_DLIST_NodeCreate(&lChunkNode, cmdcSysUtilCtx, lHttpResponseChunk) != SYSTEMUTIL_STATUS_OK)
            {
                CMDC_LOG_ERROR(("Unable to create the chunk node"));
                goto ERR_RESPONSE_CHUNK_NODE_CREATE_FAILED;
            }

            if(SYSTEMUTIL_DLIST_Append(lHttpResponseNode->chunkList, lChunkNode) != SYSTEMUTIL_STATUS_OK)
            {
                CMDC_LOG_ERROR(("Unable to append the chunk node to HTTP response chunk-list"));
                goto ERR_RESPONSE_CHUNK_NODE_APPEND_FAILED;
            }

            /* Now we increment the total response size */
            lHttpResponseNode->totalResponseSize += lHttpResponseChunk->bufferSize;
            CMDC_LOG_INFO(("Chunk appended succesfully to chunk-list, response size = %u", lHttpResponseNode->totalResponseSize));
            retStatus = CMDC_API_STATUS_OK;

            goto ERR_RESPONSE_CHUNK_NODE_NOTHING;
        }while(0);

        /* ERROR CASE HANDLING, Fall thru deliberate */
        ERR_RESPONSE_CHUNK_NODE_APPEND_FAILED :
        {
            (void)SYSTEMUTIL_DLIST_NodeDestroy(lChunkNode);
        }
        ERR_RESPONSE_CHUNK_NODE_CREATE_FAILED :
        {
            if(NULL != lHttpResponseChunk)
            {
                CMDC_FREE(lHttpResponseChunk);
                lHttpResponseChunk = NULL;
            }
        }
        ERR_RESPONSE_CHUNK_NODE_MALLOC_FAILED :
        {
            ;
        }
        ERR_RESPONSE_CHUNK_NODE_NOTHING:
        {
            ;
        }

    }
    /* Node does not exist. */
    /* Create the node, initialize the chunk linked list and add the first chunk to it */
    else
    {
        do
        {
            if(SYSTEMUTIL_DLIST_IsFull(g_httpResponseList, &listFull) != SYSTEMUTIL_STATUS_OK)
            {
                CMDC_LOG_ERROR(("SYSTEMUTIL_DLIST_IsFull returns NOT_OK for HTTP response list"));
                goto ERR_FIRST_CHUNK_NOTHING;
            }

            if(listFull == true)
            {
                CMDC_LOG_ERROR(("HTTP response DList full, new addition not possible"));
                goto ERR_FIRST_CHUNK_NOTHING;
            }

            if(NULL == (lHttpResponseNode = (Cmdc_HttpResponseNode_t *)CMDC_MALLOC(sizeof(Cmdc_HttpResponseNode_t))) )
            {
                retStatus = CMDC_API_STATUS_MEMORY_UNAVAILABLE;
                CMDC_LOG_ERROR(("CMDC Memory allocation request failed"));
                goto ERR_FIRST_CHUNK_RESPONSE_NODE_MALLOC_FAILED;
            }

            if(CMDC_API_STATUS_OK != Cmdc_HttpResponseChunkListCreate(&(lHttpResponseNode->chunkList)))
            {
                CMDC_LOG_ERROR(("Unable to create HTTP response chunk list"));
                goto ERR_FIRST_CHUNK_CHUNK_LIST_CREATE_FAILED;
            }

            lHttpResponseNode->httpSessionHdl = httpResponse->httpSessionHdl;
            lHttpResponseNode->totalResponseSize = 0U;

            /* allocate memory for the chunk node */
            if((lHttpResponseChunk = (Cmdc_HttpResponseChunk_t *)CMDC_MALLOC(sizeof(Cmdc_HttpResponseChunk_t))) == NULL)
            {
                retStatus = CMDC_API_STATUS_MEMORY_UNAVAILABLE;
                CMDC_LOG_ERROR(("CMDC memory allocation request failed"));
                goto ERR_FIRST_CHUNK_CHUNK_NODE_MALLOC_FAILED;
            }

            lHttpResponseChunk->bufferSize = httpResponse->bufferSize;
            lHttpResponseChunk->responseBuffer = httpResponse->responseBuffer;

            if(SYSTEMUTIL_DLIST_NodeCreate(&lChunkNode, cmdcSysUtilCtx, lHttpResponseChunk) != SYSTEMUTIL_STATUS_OK)
            {
                CMDC_LOG_ERROR(("Unable to create HTTP response chunk node"));
                goto ERR_FIRST_CHUNK_CHUNK_NODE_CREATE_FAILED;
            }

            if(SYSTEMUTIL_DLIST_Append(lHttpResponseNode->chunkList, lChunkNode) != SYSTEMUTIL_STATUS_OK)
            {
                CMDC_LOG_ERROR(("Unable to append HTTP response chunk node"));
                goto ERR_FIRST_CHUNK_CHUNK_NODE_APPEND_FAILED;
            }

            /* Now we increment the total response size */
            /* This will come in handy when aggregating the chunks at the last */
            lHttpResponseNode->totalResponseSize += lHttpResponseChunk->bufferSize;

            if(SYSTEMUTIL_DLIST_NodeCreate(&lRespNode, cmdcSysUtilCtx, lHttpResponseNode) != SYSTEMUTIL_STATUS_OK)
            {
                CMDC_LOG_ERROR(("Unable to create HTTP response node"));
                goto ERR_FIRST_CHUNK_RESPONSE_NODE_CREATE_FAILED;
            }

            if(SYSTEMUTIL_DLIST_Append(g_httpResponseList, lRespNode) != SYSTEMUTIL_STATUS_OK)
            {
                CMDC_LOG_ERROR(("Unable to append HTTP response node to DList"));
                goto ERR_FIRST_CHUNK_RESPONSE_NODE_APPEND_FAILED;
            }

            retStatus = CMDC_API_STATUS_OK;
            goto ERR_FIRST_CHUNK_NOTHING;

        }while(0);

        /* ERROR CASE HANDLING, Fall thru deliberate */
        ERR_FIRST_CHUNK_RESPONSE_NODE_APPEND_FAILED :
        {
            (void)SYSTEMUTIL_DLIST_NodeDestroy(lRespNode);
        }
        ERR_FIRST_CHUNK_RESPONSE_NODE_CREATE_FAILED :
        {
            /* Nagarjuna: doubt-part: should we remove the node from append?? */
            ;
        }
        ERR_FIRST_CHUNK_CHUNK_NODE_APPEND_FAILED :
        {
            (void)SYSTEMUTIL_DLIST_NodeDestroy(lChunkNode);
        }
        ERR_FIRST_CHUNK_CHUNK_NODE_CREATE_FAILED :
        {
            if(NULL != lHttpResponseChunk)
            {
                CMDC_FREE(lHttpResponseChunk);
                lHttpResponseChunk = NULL;
            }
        }
        ERR_FIRST_CHUNK_CHUNK_NODE_MALLOC_FAILED :
        {
            (void)Cmdc_HttpResponseChunkListDestroy(lHttpResponseNode->chunkList);
        }
        ERR_FIRST_CHUNK_CHUNK_LIST_CREATE_FAILED:
        {
            if(NULL != lHttpResponseNode)
            {
                CMDC_FREE(lHttpResponseNode);
                lHttpResponseNode = NULL;
            }
        }
        ERR_FIRST_CHUNK_RESPONSE_NODE_MALLOC_FAILED :
        {
            ;
        }
        ERR_FIRST_CHUNK_NOTHING:
        {
            ;
        }
    }

    CMDC_FN_EXIT(retStatus);
    return retStatus;
}


/** Incase of Evolution HTTP stack, CMDC wouldn't be knowing the size of HTTP
 * response at this stage. CMDC has to query HTTP module for the response size
 * and give the buffer based on size, for filling the response. Filling of buffer
 * happens in HTTP task context and after completion CMDC would be notified through
 * an event. In this function CMDC just stores the buffer pointer in linked-list
 * and contents of the buffer will be accessed only after Async callback notification.
 */
static SYSTEM_STATUS Cmdc_AddEvolutionHttpResponse(Cmdc_HttpResponse_t *httpResponse)
{
    SYSTEM_STATUS retStatus = CMDC_API_STATUS_FAILED;
    SYSTEM_STATUS httpStatus;
    uint32_t bufferSize = 0U;
    uint8_t *buffer = NULL;
    Cmdc_HttpResponse_t newHttpResponse = {0};

    CMDC_FN_ENTRY("Cmdc_AddEvolutionHttpResponse");

    /* Step 1: Query the length of HTTP object/chunk */
    httpStatus = HTTP_API_GetInfo(httpResponse->httpSessionHdl,
                                  HTTP_API_INFO_CONTENT_LENGTH_DOWNLOAD,
                                  &bufferSize);

    if(HTTP_API_E_OK == httpStatus)
    {
        /** Step 2: Allocate memory for the HTTP object/chunk.
         * Incase of HTTP chunk-encoding, object-size = HTTP_DEFAULT_CHUNK_SIZE
         * If it's not, object-size = size of the entire HTTP object
         */
        buffer = (uint8_t *)CMDC_MALLOC(bufferSize);
        if(NULL != buffer)
        {
            newHttpResponse.httpSessionHdl = httpResponse->httpSessionHdl;
            newHttpResponse.bufferSize = bufferSize;
            newHttpResponse.responseBuffer = buffer;

            /* Step 3: Store the link to buffer in HTTP response linked-list */
            retStatus = Cmdc_StoreResponse(&newHttpResponse);
        }
        else
        {
            CMDC_LOG_ERROR(("CMDC_MALLOC failed for response buffer allocation"));
            retStatus = CMDC_API_STATUS_MEMORY_UNAVAILABLE;
        }
    }
    else
    {
        CMDC_LOG_ERROR(("Unable to get content-length of HTTP response"));
    }

    /** Step 4: Tell HTTP, the buffer to use and its size and Ask HTTP to perform
     * the read into this buffer.
     *
     * CAUTION: This should be the last call in add http response. If we perform
     * any other operation that can lead to failure, free-ing up of HTTP buffers
     * becomes problem as HTTP-buffers would have been given to OFS for filling.
     */
     
    if(CMDC_API_STATUS_OK == retStatus)
    {
        httpStatus = HTTP_API_Setopt(httpResponse->httpSessionHdl,
                                     HTTP_API_OPT_BUFFERSIZE,
                                     buffer,
                                     bufferSize);

        if(HTTP_API_E_OK != httpStatus)
        {
            /** At this stage, buffer pointer was stored in http response linked-list
             * When add http response fails, a clean-up self event will be posted
             * to CMDC thread which will do the clean-up. At present we dont have
             * an API to delete the recently added node. So keeping it as it is.
             */
            //CMDC_FREE(lBuffer);
            CMDC_LOG_ERROR(("Error while reading data from HTTP module"));
            retStatus = CMDC_API_STATUS_FAILED;
        }
    }
    else
    {
        /* free-up the allocated buffer if any in error-case */
        if(NULL != buffer)
        {
            CMDC_FREE(buffer);
            buffer = NULL;
        }
    }

    CMDC_FN_EXIT(retStatus);
    return retStatus;
}


static SYSTEM_STATUS Cmdc_AddLibCurlHttpResponse(Cmdc_HttpResponse_t *httpResponse)
{
    SYSTEM_STATUS retStatus = CMDC_API_STATUS_FAILED;

    CMDC_FN_ENTRY("Cmdc_AddEvolutionHttpResponse");

    /** Incase of Libcurl HTTP stack, buffer being passed to this function in
     * 'httpResponse' would already been filled in write callback Cmdc_HttpWriteCB()
     * running under HTTP task context and this data can be directly stored.
     */
    retStatus = Cmdc_StoreResponse(httpResponse);

    CMDC_FN_EXIT(retStatus);
    return retStatus;
}


static SYSTEM_STATUS Cmdc_AddHttpResponse(Cmdc_HttpResponse_t *httpResponse)
{
    SYSTEM_STATUS retStatus = CMDC_API_STATUS_FAILED;

    CMDC_FN_ENTRY("Cmdc_AddHttpResponse");

    if((httpResponse->bufferSize < 0U) ||
       (NULL == httpResponse->responseBuffer))
    {
        retStatus = Cmdc_AddEvolutionHttpResponse(httpResponse);
    }
    else
    {
        retStatus = Cmdc_AddLibCurlHttpResponse(httpResponse);
    }

    CMDC_FN_EXIT(retStatus);
    return retStatus;
}


static SYSTEM_STATUS Cmdc_AggregateResponseBuffer(Cmdc_HttpResponseNode_t *httpResponseNode,
                                                  uint8_t **responseBuffer)
{
    SYSTEM_STATUS retStatus = CMDC_API_STATUS_FAILED;
    SYSTEMUTIL_DLIST_Count_t lNumNodes = 0U;
    SYSTEMUTIL_DLIST_ListNode_t lRespChunkNodeCurrent = NULL;
    SYSTEMUTIL_DLIST_ListNode_t lRespChunkNodeTemp = NULL;
    Cmdc_HttpResponseChunk_t *lResponseChunk = NULL;
    uint32_t lOffset = 0U;

    CMDC_FN_ENTRY("Cmdc_AggregateResponseBuffer");

    do
    {
        if(NULL == httpResponseNode)
        {
            retStatus = CMDC_API_STATUS_INVALID_PARAMETER;
            CMDC_LOG_ERROR(("Invalid parameter passed"));
            break;
        }

        CMDC_LOG_INFO(("total HTTP response size = %u bytes", httpResponseNode->totalResponseSize));
        if(0U == httpResponseNode->totalResponseSize)
        {
            retStatus = CMDC_API_STATUS_INVALID_PARAMETER;
            CMDC_LOG_ERROR(("Invalid HTTP response size"));
            break;
        }

        if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_DLIST_Count(httpResponseNode->chunkList, &lNumNodes))
        {
            CMDC_LOG_ERROR(("Unable to get number of chunks present in HTTP response node"));
            break;
        }

        /* If its not chunk encoding, it will always have a single node. */
        if(lNumNodes == 1U)
        {
            CMDC_LOG_INFO(("Single chunk node - no chunked-encoding"));

            /* Get the Only Node */
            if(NULL == (lRespChunkNodeCurrent=SYSTEMUTIL_DLIST_First(httpResponseNode->chunkList)) )
            {
                CMDC_LOG_ERROR(("Unable to get chunk-node from HTTP response node"));
                break;
            }

            /* Get the node that has the entire response */
            if(NULL == (lResponseChunk=(Cmdc_HttpResponseChunk_t *)SYSTEMUTIL_DLIST_NodeGet(lRespChunkNodeCurrent)))
            {
                CMDC_LOG_ERROR(("Unable to get data present in chunk-node"));
                break;
            }

            /* Extra byte for the NULL character to be instered at the end */
            if(NULL == (*responseBuffer = CMDC_MALLOC(lResponseChunk->bufferSize + 1U)))
            {
                retStatus = CMDC_API_STATUS_MEMORY_UNAVAILABLE;
                CMDC_LOG_ERROR(("CMDC memory allocation request failed"));
                break;
            }

            memcpy((void *)*responseBuffer, lResponseChunk->responseBuffer, (size_t)lResponseChunk->bufferSize);
            (*responseBuffer)[lResponseChunk->bufferSize] = '\0';

            /* ULive01293336 */
            CMDC_FREE(lResponseChunk->responseBuffer);
            lResponseChunk->responseBuffer = NULL;

            retStatus = CMDC_API_STATUS_OK;
        }
        else    /* more than one node => Chunk Encoding */
        {
            CMDC_LOG_INFO(("Multiple chunk nodes - chunked-encoding"));

            /* First Get a big enough buffer to hold all the chunks and the extra NULL at the end */
            if((*responseBuffer = (uint8_t *)CMDC_MALLOC(httpResponseNode->totalResponseSize + 1U)) == NULL)
            {
                retStatus = CMDC_API_STATUS_MEMORY_UNAVAILABLE;
                CMDC_LOG_ERROR(("CMDC memory allocation request failed"));
            }
            else
            {
                retStatus = CMDC_API_STATUS_OK;

                /* Get the first Node */
                lRespChunkNodeCurrent = SYSTEMUTIL_DLIST_First(httpResponseNode->chunkList);

                /* If the first node is not NULL */
                if(lRespChunkNodeCurrent!= NULL)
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
                                (size_t)lResponseChunk->bufferSize);

                        /* Increment the offset */
                        lOffset += lResponseChunk->bufferSize;

                        /* Get the next node */
                        lRespChunkNodeTemp = SYSTEMUTIL_DLIST_Next(httpResponseNode->chunkList, lRespChunkNodeCurrent);

                        /* Assign the node to the current node */
                        lRespChunkNodeCurrent = lRespChunkNodeTemp;

                        /* ULive01293336 */
                        CMDC_FREE(lResponseChunk->responseBuffer);
                        lResponseChunk->responseBuffer = NULL;

                    }while(NULL != lRespChunkNodeCurrent);  /* we've reached the last node */

                    /* If there is a mismatch between the offset and the totalResponse Size, it
                        means there was an error */
                    if(lOffset != httpResponseNode->totalResponseSize)
                    {
                        retStatus = CMDC_API_STATUS_FAILED;
                        CMDC_FREE(*responseBuffer);
                        *responseBuffer = NULL;
                        CMDC_LOG_ERROR(("Mismatch between the offset and the totalResponse size"));
                    }
                    else    /* Weve copied the exact number of bytes, add a null at the end */
                    {
                        (*responseBuffer)[lOffset] = '\0';
                        retStatus = CMDC_API_STATUS_OK;
                    }

                    break;  /* Break Out of outer do-while(0) */
                }
                else
                {
                    CMDC_LOG_ERROR(("Unable to get first chunk-node from HTTP response node"));
                }
            }
        }

    }while(0);

    CMDC_FN_EXIT(retStatus);
    return retStatus;
}


static SYSTEM_STATUS Cmdc_GetHttpResponseBuffer(const HTTP_API_Handle_t *httpSessionHdl,
                                                uint8_t **responseBuffer)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;
    SYSTEMUTIL_DLIST_ListNode_t node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    Cmdc_HttpResponseNode_t *lHttpResponseNode = NULL;

    CMDC_FN_ENTRY("Cmdc_GetHttpResponseBuffer");

    node = SYSTEMUTIL_DLIST_Find(g_httpResponseList, httpSessionHdl, Cmdc_ResponseListCompareHttpSessionHdl);
    if(SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE == node)
    {
        CMDC_LOG_ERROR(("Unable to get HTTP response node"));
    }
    else
    {
        lHttpResponseNode = (Cmdc_HttpResponseNode_t *)SYSTEMUTIL_DLIST_NodeGet(node);
        if(NULL == lHttpResponseNode)
        {
            CMDC_LOG_ERROR(("SYSTEMUTIL_DLIST_NodeGet failed"));
        }
        else
        {
            status = Cmdc_AggregateResponseBuffer(lHttpResponseNode, responseBuffer);
        }
    }

    CMDC_FN_EXIT(status);
    return status;
}


/* Find all chunk nodes, free their buffers and remove the nodes. Destroy the chunk data Link List */
static SYSTEM_STATUS Cmdc_ResetHttpResponseNode(Cmdc_HttpResponseNode_t *lResponseNode)
{
    SYSTEM_STATUS lStatus = CMDC_API_STATUS_FAILED;
    SYSTEMUTIL_DLIST_ListNode_t lRespChunkNodeCurrent = NULL;
    Cmdc_HttpResponseChunk_t *lResponseChunk = NULL;
    uint32_t lnodeCount = 0U;

    SYSTEMUTIL_DLIST_Count(lResponseNode->chunkList, &lnodeCount);

    /* Start removing the nodes from the first */
    while((lnodeCount > 0U) && (SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_DLIST_RemoveFirst(lResponseNode->chunkList, &lRespChunkNodeCurrent)))
    {
        /* Get the chunk node pointer from the removed node */
        if((NULL == lRespChunkNodeCurrent)
           ||(NULL == (lResponseChunk=(Cmdc_HttpResponseChunk_t *)SYSTEMUTIL_DLIST_NodeGet(lRespChunkNodeCurrent))) )
        {
            lStatus = CMDC_API_STATUS_OK;
            break;
        }

        /** We would have already freed this buffer in Cmdc_AggregateResponseBuffer().
         * But as safe check, if not freed earlier trying to free the buffer here.
         */
        if(NULL != lResponseChunk->responseBuffer)
        {
            CMDC_FREE(lResponseChunk->responseBuffer);
            lResponseChunk->responseBuffer = NULL;
        }

        CMDC_FREE(lResponseChunk);
        lResponseChunk = NULL;

        (void)SYSTEMUTIL_DLIST_NodeDestroy(lRespChunkNodeCurrent);
        lRespChunkNodeCurrent = NULL;
        lnodeCount--;
    }

    /* All Nodes have been removed and their response buffers freed, now destroy the linked list */
    (void)SYSTEMUTIL_DLIST_Destroy(lResponseNode->chunkList);

    return lStatus;
}


/* Free all the chunk buffers and remove+delete the all nodes related to the response */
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
    Cmdc_HttpResponseNode_t *lHttpResponseNode      = NULL;
    HTTP_API_Handle_t       *lHttpSessionHdl    = NULL;

    CMDC_FN_ENTRY("Cmdc_ResponseListCompareHttpSessionHdl");

    lHttpResponseNode = ((Cmdc_HttpResponseNode_t *)node);
    lHttpSessionHdl = (HTTP_API_Handle_t *)     value;

    if(lHttpResponseNode->httpSessionHdl == lHttpSessionHdl)
    {
        CMDC_LOG_INFO(("Matching http session: nodeHttpHdl = 0x%x, lHttpSessionHdl = 0x%x", lHttpResponseNode->httpSessionHdl, lHttpSessionHdl));
        returnVal = 0;
    }
    else
    {
        CMDC_LOG_INFO(("HttpSessionHdls not matching: nodeHttpHdl = 0x%x, lHttpSessionHdl = 0x%x", lHttpResponseNode->httpSessionHdl, lHttpSessionHdl));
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


SYSTEM_STATUS Cmdc_SendRequestToHttp(Cmdc_Http_UserData_t       tUserData,
                                     HTTP_API_Handle_t          *httpSessionHdl,
                                     Cmdc_Http_Request_Method_t requestMethod,
                                     uint8_t                     *url,
                                     SYSTEM_STATUS               *httpOutStatus,
                                     HTTP_API_Slist_t            *httpPrivHeaderList,
                                     cmdc_Client_Version         version)
{
    Cmdc_Http_UserData_t *pUserData = NULL;
    SYSTEM_STATUS cmdcIntStatus = CMDC_API_STATUS_FAILED;
    SYSTEM_STATUS httpStatus = HTTP_API_E_INTERNAL_ERROR;
    HTTP_API_Slist_t *tempPtr = NULL;

    CMDC_FN_ENTRY("Cmdc_SendRequestToHttp");

    if(NULL != httpPrivHeaderList)
    {
        tempPtr = httpPrivHeaderList;
    }
    else if(NULL != g_cmdcHttpHostHeader)
    {
        tempPtr = g_cmdcHttpHostHeader;
    }
    if(requestMethod == CMDC_HTTP_REQUEST_METHOD_POST)
    {
        if(HTTP_API_SlistAppend(g_cmdcHttpHostHeader,"Content-Type: application/json; charset=UTF-8") == NULL)
        {
            CMDC_LOG_ERROR(("HTTP_API_SlistAppend : Content-Type to header failed"));
        }
        else if(HTTP_API_SlistAppend(g_cmdcHttpHostHeader,"Accept: application/json") == NULL)
        {
            CMDC_LOG_ERROR(("HTTP_API_SlistAppend : Accept: application/json to header failed"));
        }
        else if(HTTP_API_SlistAppend(g_cmdcHttpHostHeader,"Accept-Charset: UTF-8") == NULL)
        {
            CMDC_LOG_ERROR(("HTTP_API_SlistAppend : Accept-Charset to header failed"));
        }
        else if(HTTP_API_Setopt(httpSessionHdl, HTTP_API_OPT_POST, 1L) != HTTP_API_E_OK)
        {
            CMDC_LOG_ERROR(("HTTP_API_Setopt:HTTP_API_OPT_POST failed"));
        }
        else if(HTTP_API_E_OK != HTTP_API_Setopt(httpSessionHdl, HTTP_API_OPT_HTTPHEADER, g_cmdcHttpHostHeader))
        {
            CMDC_LOG_ERROR(("HTTP_API_Setopt: HTTP_API_OPT_HTTPHEADER failed"));
        }
        else
        {
            CMDC_LOG_ERROR(("Setopt successfully set for CMDC_HEP_HTTP_REQUEST_METHOD_POST"));
        }
    }
    else
    {
        if(HTTP_API_E_OK != HTTP_API_Setopt(httpSessionHdl, HTTP_API_OPT_HTTPHEADER, tempPtr))
        {
            CMDC_LOG_ERROR(("HTTP_API_Setopt: HTTP_API_OPT_HTTPHEADER failed"));
        }
    }

    if(HTTP_API_Setopt(httpSessionHdl, HTTP_API_OPT_URL, url) != HTTP_API_E_OK)
    {
        CMDC_LOG_ERROR(("HTTP_API_Setopt: HTTP_API_OPT_URL failed"));
    }
    else if (HTTP_API_Setopt(httpSessionHdl, HTTP_API_OPT_HTTP_VERSION, HTTP_API_VERSION_1_1) != HTTP_API_E_OK)
    {
        CMDC_LOG_ERROR(("HTTP_API_Setopt: HTTP_API_OPT_HTTP_VERSION failed"));
    }
    else if (HTTP_API_Setopt(httpSessionHdl, HTTP_API_OPT_TIMEOUT, g_Cmdc_HttpResponseTimeout) != HTTP_API_E_OK)
    {
        CMDC_LOG_ERROR(("HTTP_API_Setopt: HTTP_API_OPT_TIMEOUT failed"));
    }
    else if (HTTP_API_Setopt(httpSessionHdl, HTTP_API_OPT_WRITEFUNCTION, Cmdc_HttpWriteCB) != HTTP_API_E_OK)
    {
        CMDC_LOG_ERROR(("HTTP_API_Setopt: HTTP_API_OPT_WRITEFUNCTION failed"));
    }
    else if (HTTP_API_Setopt(httpSessionHdl, HTTP_API_OPT_WRITEDATA, httpSessionHdl) != HTTP_API_E_OK)
    {
        CMDC_LOG_ERROR(("HTTP_API_Setopt: HTTP_API_OPT_WRITEDATA failed"));
    }
    else 
    {
        if( CMDC_CLIENT_VERSION_v1 == version )
        {
            if((pUserData = CMDC_MALLOC(sizeof(Cmdc_Http_UserData_t))) == NULL)
            {
                cmdcIntStatus = CMDC_API_STATUS_MEMORY_UNAVAILABLE;
                httpStatus = HTTP_API_E_OK; /* as only CMDC issue, and not HTTP issue */
                CMDC_LOG_ERROR(("pUserData = CMDC_MALLOC() failed"));
            }
            else
            {
        
                memcpy(pUserData, &tUserData, sizeof(Cmdc_Http_UserData_t));

                httpStatus = HTTP_API_ASYNC_Perform(cmdcHttpQueueHdl,
                                                    httpSessionHdl,
                                                    Cmdc_HttpAsyncNotificationCBv1,
                                                    (void *)pUserData);
            }
        }
        else
        {
            httpStatus = HTTP_API_ASYNC_Perform(cmdcHttpQueueHdl,
                                                httpSessionHdl,
                                                Cmdc_HttpAsyncNotificationCBv2,
                                                (void *)tUserData.tUserData.tRequestHdl);
        }
        
        if(HTTP_API_E_OK != httpStatus)
        {
            CMDC_LOG_ERROR(("HTTP_API_ASYNC_Perform failed"));
        }
        else
        {
            CMDC_LOG_INFO(("Request successfully sent"));
            httpStatus = HTTP_API_E_OK;
            cmdcIntStatus = CMDC_API_STATUS_OK;
        }
    }

    *httpOutStatus = httpStatus;

    CMDC_FN_EXIT(cmdcIntStatus);
    return cmdcIntStatus;
}


/*!
 * @brief
 * This function reads integer key value from the config file.
 *
 * @param[in]
 * cfgFileName - name of the config file
 * sectionName - name of the section in the config file
 * keyword - name of the keyword with in section of the config file
 *
 * @param[in-out]
 * value - location to read integer value into
 *
 * @retval CMDC_API_STATUS_OK - if able to read the value succesfully
 * @retval CMDC_API_STATUS_FAILED - otherwise
 */
static SYSTEM_STATUS readIntegerFromCfgFile(uint8_t *cfgFileName,
                                            uint8_t *sectionName,
                                            uint8_t *keyword,
                                            uint32_t *value)
{
    SYSTEMCONFIG_HANDLE cfgHndl = SYSTEMCONFIG_HANDLE_INVALID;
    SYSTEM_STATUS cfgStatus = SYSTEMCONFIG_STATUS_NOT_OK;
    SYSTEM_STATUS retStatus = CMDC_API_STATUS_FAILED;

    CMDC_FN_ENTRY("readIntegerFromCfgFile");

    /* open config file */
    cfgStatus = SYSTEMCONFIG_OpenFile((const char *)cfgFileName,
                                      &cfgHndl);
    if(SYSTEMCONFIG_STATUS_OK == cfgStatus)
    {
        /* read the keyword value from specified sectionName */
        cfgStatus = SYSTEMCONFIG_GetIntegerValue(cfgHndl,
                                                 (const char *)sectionName,
                                                 (const char *)keyword,
                                                 value);

        /* not checking return value as we can do nothing in failure case */
        (void)SYSTEMCONFIG_CloseFile(cfgHndl);
        cfgHndl = SYSTEMCONFIG_HANDLE_INVALID;
    }
    else
    {
        CMDC_LOG_ERROR(("Unable to open %s config file", cfgFileName));
    }

    retStatus = ((SYSTEMCONFIG_STATUS_OK == cfgStatus) ? CMDC_API_STATUS_OK : CMDC_API_STATUS_FAILED);
    CMDC_FN_EXIT(retStatus);
    return retStatus;
}


/*!
 * @brief
 * This function reads integer key value from the config file.
 *
 * @param[in]
 * cfgFileName - name of the config file
 * sectionName - name of the section in the config file
 * keyword - name of the keyword with in section of the config file
 *
 * @param[in-out]
 * bufLen - on input tells length of the supplied buffer
 *          on return tells actual length of the read string
 * buffer - location to read the string content into
 *
 * @retval CMDC_API_STATUS_OK - if able to read string succesfully
 * @retval CMDC_API_STATUS_FAILED - otherwise
 */
static SYSTEM_STATUS readStringFromCfgFile(uint8_t *cfgFileName,
                                           uint8_t *sectionName,
                                           uint8_t *keyword,
                                           uint32_t *bufLen,
                                           uint8_t *buffer)
{
    SYSTEMCONFIG_HANDLE cfgHndl = SYSTEMCONFIG_HANDLE_INVALID;
    SYSTEM_STATUS cfgStatus = SYSTEMCONFIG_STATUS_NOT_OK;
    SYSTEM_STATUS retStatus = CMDC_API_STATUS_FAILED;

    CMDC_FN_ENTRY("readStringFromCfgFile");

    /* open config file */
    cfgStatus = SYSTEMCONFIG_OpenFile((const char *)cfgFileName,
                                      &cfgHndl);
    if(SYSTEMCONFIG_STATUS_OK == cfgStatus)
    {
        /* read the keyword value from specified sectionName */
        cfgStatus = SYSTEMCONFIG_GetStringValue(cfgHndl,
                                                (const char *)sectionName,
                                                (const char *)keyword,
                                                bufLen,
                                                (char *)buffer);

        /* not checking return value as we can do nothing in failure case */
        (void)SYSTEMCONFIG_CloseFile(cfgHndl);
        cfgHndl = SYSTEMCONFIG_HANDLE_INVALID;
    }
    else
    {
        CMDC_LOG_ERROR(("Unable to open %s config file", cfgFileName));
    }

    retStatus = ((SYSTEMCONFIG_STATUS_OK == cfgStatus) ? CMDC_API_STATUS_OK : CMDC_API_STATUS_FAILED);
    CMDC_FN_EXIT(retStatus);
    return retStatus;
}


/*!
 * @brief
 * This function reads default HTTP timeout value (from cfg file) to be applied
 * to all CMDC queries. Value is read into g_Cmdc_HttpResponseTimeout global variable
 * and is set with HTTP component using HTTP_API_SetOpt while performing request.
 *
 * @param[in]
 * None
 *
 * @param[out]
 * None
 *
 * @retval CMDC_API_STATUS_OK - if able to read timeout value succesfully
 * @retval CMDC_API_STATUS_FAILED - otherwise
 *
 * NOTE: This value is meant to override default timeout of HTTP queries.
 * CMDC_MAX_HTTP_RESPONSE_TIMEOUT is used as timeout in absence of cfg entry
 */
static SYSTEM_STATUS Cmdc_GetHttpTimeoutValue(void)
{
    SYSTEM_STATUS retStatus = CMDC_API_STATUS_FAILED;
    uint32_t timeOut = 0U;

    CMDC_FN_ENTRY("Cmdc_GetHttpTimeoutValue");

    retStatus = readIntegerFromCfgFile((uint8_t *)CMDC_CONFIG_FILENAME,
                                       (uint8_t *)CMDC_RESPONSE_SECTION_NAME,
                                       (uint8_t *)CMDC_RESPONSE_HTTP_TIMEOUT_CFG_STR,
                                       &timeOut);

    if(CMDC_API_STATUS_OK == retStatus)
    {
        g_Cmdc_HttpResponseTimeout = ((timeOut <= 0) ? CMDC_MAX_HTTP_RESPONSE_TIMEOUT : timeOut);
        CMDC_LOG_INFO(("HTTP response timeout read from cfg = %d secs", g_Cmdc_HttpResponseTimeout));
    }
    else
    {
        CMDC_LOG_WARN(("Unable to read %s entry from cfg file", CMDC_RESPONSE_HTTP_TIMEOUT_CFG_STR));
    }

    CMDC_FN_EXIT(retStatus);
    return retStatus;
}

/*!
 * @brief
 * This function reads default tag mask value (from cfg file) which will be AND
 * with the values which need to be appended in cmdc url
 *
 * @param[in]
 * None
 *
 * @param[out]
 * None
 *
 * @retval CMDC_API_STATUS_OK - if able to read mask value succesfully
 * @retval CMDC_API_STATUS_FAILED - otherwise
 *
 */
static SYSTEM_STATUS Cmdc_GetTagPropertyMaskValue(void)
{
    SYSTEM_STATUS retStatus = CMDC_API_STATUS_FAILED;
    uint32_t mask_value = 0;

    CMDC_FN_ENTRY("Cmdc_GetTagPropertyMaskValue");

    retStatus = readIntegerFromCfgFile((uint8_t *)CMDC_CONFIG_FILENAME,
                                       (uint8_t *)CMDC_TAG_PROPERTY_SECTION,
                                       (uint8_t *)CMDC_TAG_MASK_VALUE,
                                       &mask_value);
    if(CMDC_API_STATUS_OK == retStatus)
    {
        g_Cmdc_tag_property_mask = mask_value;
        CMDC_LOG_INFO(("Tag Property Mask Value read from cfg = %x ", g_Cmdc_tag_property_mask));
    }
    else
    {
        CMDC_LOG_WARN(("Unable to read %s entry from cfg file", CMDC_TAG_MASK_VALUE));
    }

    CMDC_FN_EXIT(retStatus);
    return retStatus;
}


/*!
 * @brief
 * This function reads default HTTP HOST entity header value (from cfg file) to be
 * used for all CMDC queries by underlying HTTP comonent. Value is read into
 * g_cmdcHttpHostHeader global variable and is set with HTTP component using
 * HTTP_API_SetOpt while performing request.
 *
 * @param[in]
 * None
 *
 * @param[out]
 * None
 *
 * @retval CMDC_API_STATUS_OK - if able to read header value succesfully
 * @retval CMDC_API_STATUS_FAILED - otherwise
 *
 * NOTE: This value is meant to override default HOST header entity value generated
 * by HTTP component for all CMDC queries. No overriding happens to value generated
 * by HTTP component in absence of this config param
 */
static SYSTEM_STATUS Cmdc_GetDefaultHttpHostEntityHeader(void)
{
    SYSTEM_STATUS retStatus = CMDC_API_STATUS_FAILED;
    uint8_t *bufferPtr = NULL;
    uint32_t bufferLen = 0U;

    CMDC_FN_ENTRY("Cmdc_GetDefaultHttpHostEntityHeader");

    bufferPtr = (uint8_t *)CMDC_MALLOC(MAX_HTTP_HOST_HEADER_VALUE_LEN);
    if(NULL != bufferPtr)
    {
        memset((void *)bufferPtr, 0x0, MAX_HTTP_HOST_HEADER_VALUE_LEN);
        bufferLen = (MAX_HTTP_HOST_HEADER_VALUE_LEN - 1U);    /* leave 1byte space for NULL */

        retStatus= readStringFromCfgFile((uint8_t *)CMDC_CONFIG_FILENAME,
                                         (uint8_t *)CMDC_RESPONSE_SECTION_NAME,
                                         (uint8_t *)CMDC_RESPONSE_HTTP_HOST_HEADER_CFG_STR,
                                         &bufferLen,
                                         bufferPtr);

        if(CMDC_API_STATUS_OK == retStatus)
        {
            /* Frame the HOST header as per HTTP RFC doc */
            retStatus = Cmdc_FrameHttpHostEntityHeader(bufferPtr,
                                                       &g_cmdcHttpHostHeader);

            if(CMDC_API_STATUS_OK == retStatus)
            {
                CMDC_LOG_INFO(("Default HTTP Host entity is framed succesfully"));
            }
        }
        else
        {
            CMDC_LOG_WARN(("Unable to read %s entry from cfg file", CMDC_RESPONSE_HTTP_HOST_HEADER_CFG_STR));
        }

        CMDC_FREE(bufferPtr);
        bufferPtr = NULL;
    }
    else
    {
        CMDC_LOG_ERROR(("CMDC memory allocation request failed"));
        retStatus = CMDC_API_STATUS_MEMORY_UNAVAILABLE;
    }

    CMDC_FN_EXIT(retStatus);
    return retStatus;
}


/*!
 * @brief
 * This function set the HOST parameter to be used for CMDC requests
 *
 * @param[in]
 *  hostHdrStr: Pointer to Host header
 *
 * @param[out]
 * None
 *
 * @retval CMDC_API_STATUS_OK - if able to read header value succesfully
 * @retval CMDC_API_STATUS_FAILED - otherwise
 * @retval CMDC_API_STATUS_INVALID_PARAMETER - Null pointer passed
 *
 */

SYSTEM_STATUS Cmdc_SetHttpHostEntityHeader(const uint8_t *hostHdrStr)
{
    SYSTEM_STATUS retStatus = CMDC_API_STATUS_INVALID_PARAMETER;

    CMDC_FN_ENTRY("Cmdc_SetHttpHostEntityHeader");

    /* Check Input Parameter */
    if(hostHdrStr != NULL )
    {
        CMDC_LOG_INFO(("Cmdc_SetHttpHostEntityHeader: Host Header - [%s]", hostHdrStr));

        /* destroy HTTP host-header if any */
        if(NULL != g_cmdcHttpHostHeader)
        {
            HTTP_API_SlistFreeAll(g_cmdcHttpHostHeader);
            g_cmdcHttpHostHeader = NULL;
        }

        /* Frame the HOST header as per HTTP RFC doc */
        retStatus = Cmdc_FrameHttpHostEntityHeader(hostHdrStr,
                                               &g_cmdcHttpHostHeader);

        CMDC_LOG_INFO(("Cmdc_SetHttpHostEntityHeader: HTTP Host entity is framed succesfully"));
    }
    CMDC_FN_EXIT(retStatus);
    return retStatus;
}

