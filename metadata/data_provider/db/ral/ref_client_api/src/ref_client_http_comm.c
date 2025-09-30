/*****************************************************************************
*  Copyright (c) 1997-99  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Broadcast Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name     : CORE
*  Task/Module Name : REF Client
*  File Name        : ref_client_http_comm.c
*  Author           : Logeshkumar D
*  Originated       : 07/02/2017
*
*  Description      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.26  $$Author:     $$Date:     $
*
******************************************************************************/

#ifdef IP_REF_SI_CLIENT

#include <stdio.h>
#include <string.h>
#include <diag_log.h>
#include <memman.h>
#include <memman_api.h>
#include <systemstring.h>
#include <systemlocator.h>
#include <systemalarm.h>
#include <system_common.h>
#include <systemconfig.h>
#include <systemconfig_common.h>
#include <systemitc_api.h>
#include <systemutil_thread.h>
#include <systemutil_dlist.h>
#include <systemutil_handle.h>
#include <http_api.h>
#include <http_api_async.h>

#include "ref_client_api.h"
#include "ref_client_statemachine.h"
#include "ref_client_internal.h"
#include "ref_client_req_resp.h"
#include "ref_client_http_comm.h"
#include "ref_client_registration.h"

#define REF_HTTP_RESPONSE_THREAD_NAME      "REF_HTTP_RESPONSE_THREAD"
#define REF_MAX_HTTP_RESPONSES             10U
#define REF_MAX_HTTP_RESPONSE_TIMEOUT      90U
#define MAX_HTTP_HOST_HEADER_VALUE_LEN      32U /* including NULL byte */

#define REF_SERVER_SECTION_NAME            "REF_SERVER_CONFIGURATION"
#define REF_SERVER_NAME                    "REF_SERVER_NAME"
#define REF_SERVER_SCHEME                  "REF_SERVER_SCHEME"
#define REF_SERVER_PORTNUM                 "REF_SERVER_PORTNUM"
#define REF_SERVER_CHANNEL_LIST_PATH       "REF_SERVER_CHANNEL_LIST_PATH"
#define REF_SERVER_CONFIG_STR_LEN_MAX      32U

#define REF_REQUEST_CHANNELS_LIST_STR  "/channels"
#define REF_REQUEST_CHANNELS_LIST_STR_LEN  strlen(REF_REQUEST_CHANNELS_LIST_STR)

/* Maximum chunks supported in a chunked encoded message */
#define REF_MAX_HTTP_RESPONSE_CHUNKS       (SYSTEMUTIL_DLIST_COUNT_T_MAX)


#define REF_HTTP_ASYNC_GET_CLIENT_HDL(X)          ( (REF_ClientRegister_Handle)((((REF_Http_UserData_t *)(X->pUserData))->tUserData).tClientHdl))

/**
 * typedefs
 */
typedef struct
{
    uint8_t             *responseBuffer;
    uint32_t             bufferSize;
}REF_HttpResponseChunk_t;

typedef struct
{
    SYSTEMUTIL_DLIST_List_t chunkList;  /* List to hold REF_HttoResponseChunk_t nodes */
    uint32_t totalResponseSize;         /* Total size of the response (sum of all chunks)   */
    HTTP_API_Handle_t *httpSessionHdl;  /* Used to identify the request */
}REF_HttpResponseNode_t;

typedef struct ref_resp_thread_event_handler
{
    uint32_t event;
    void (*event_handler_func_ptr)(void *eventPayload);
}REF_RespThreadEventHandler_t;


/**
 * static function prototypes
 */
void* REF_HttpResponseThread(void* args);
void  REF_HttpAsyncNotificationCBv1(HTTP_API_Handle_t *sessionHandle,
                                   HTTP_API_ASYNC_Event_t event,
                                   SYSTEM_STATUS status,
                                   void *userData);

void  REF_HttpAsyncNotificationCBv2(HTTP_API_Handle_t *sessionHandle,
                                     HTTP_API_ASYNC_Event_t event,
                                     SYSTEM_STATUS status,
                                     void *userData);

size_t REF_HttpWriteCB(const char *buffer, size_t size, size_t nitems, void *outstream);
static SYSTEM_STATUS REF_HttpResponseThreadInit(void);
static SYSTEM_STATUS REF_HttpResponseThreadTerm(void);
static SYSTEM_STATUS REF_HttpResponseListCreate(SYSTEMUTIL_DLIST_List_t *httpResponseList);
static SYSTEM_STATUS REF_HttpResponseListDestroy(SYSTEMUTIL_DLIST_List_t httpResponseList);
static SYSTEM_STATUS REF_AddHttpResponse(REF_HttpResponse_t *httpResponse);
static SYSTEM_STATUS REF_HandleHttpResponse(REF_HttpResponse_t *httpResponse);
static SYSTEM_STATUS REF_GetHttpResponseBuffer(const HTTP_API_Handle_t *httpSessionHdl,
                                                uint8_t **responseBuffer);
static SYSTEM_STATUS REF_HandleHttpAsync(const REF_HttpAsync_t *httpAsync);
static SYSTEM_STATUS REF_HandleHttpAsyncV2(const REF_HttpAsync_t *httpAsync);
static int32_t REF_ResponseListCompareHttpSessionHdl(const void *node, const void * value);

static SYSTEM_STATUS REF_DeleteHttpResponse(const HTTP_API_Handle_t *httpSessionHdl);
static SYSTEM_STATUS REF_GetHttpTimeoutValue(void);

static SYSTEM_STATUS REF_ResetHttpResponseNode(REF_HttpResponseNode_t *lResponseNode);

static REF_API_Extnd_Error_Group REF_DetermineExtndErrorGroup(SYSTEM_STATUS httpStatus,
                                                                SYSTEM_STATUS refStatus);
static void REF_SetExtendedErrorInfo(const REF_HttpAsync_t *httpAsync,
                             SYSTEM_STATUS refIntStatus,
                             REF_Request_Data_Instance *pReqDataInfo,
                             uint32_t httpCode,
                             REF_API_Notify_Response_t *tNotifyResponse);

static void REF_WriteCallbackEventHandler(void *eventPayload);
static void REF_AsyncCallbackEventHandler(void *eventPayload);
static SYSTEM_STATUS REF_HandleHTTPBufferCleanUp(HTTP_API_Handle_t *httpSessionHdl,
                                                  SYSTEM_STATUS statusToClient);
static SYSTEM_STATUS REF_AddEvolutionHttpResponse(REF_HttpResponse_t *httpResponse);
static SYSTEM_STATUS REF_AddLibCurlHttpResponse(REF_HttpResponse_t *httpResponse);
static SYSTEM_STATUS readIntegerFromCfgFile(uint8_t *cfgFileName,
                                            uint8_t *sectionName,
                                            uint8_t *keyword,
                                            uint32_t *value);
static SYSTEM_STATUS readStringFromCfgFile(uint8_t *cfgFileName,
                                           uint8_t *sectionName,
                                           uint8_t *keyword,
                                           uint32_t *bufLen,
                                           uint8_t *buffer);


/**
 * Static variable declarations
 */
static SYSTEMITC_API_QUEUE          g_refHttpResponseQueue    = {0};
static SYSTEMUTIL_THR_Cond_t        refCondition               = SYSTEMUTIL_THR_COND_INITIALIZER;
static SYSTEMUTIL_THR_Thread_t      refItcThreadId             = SYSTEMUTIL_THR_INITIALIZER;
HTTP_API_Handle_t                   *refHttpSessionHdl         = NULL;
HTTP_API_ASYNC_Handle_t             *refHttpQueueHdl           = NULL;
uint32_t                            refMaxHttpParallelRequest  = 0U;
bool                                ref_thread_shutdown             = false;
SYSTEMUTIL_DLIST_List_t             g_refHttpResponseList          = NULL;
static uint32_t                     g_refHttpResponseTimeout  = REF_MAX_HTTP_RESPONSE_TIMEOUT;
static HTTP_API_Slist_t             *g_refHttpHostHeader = NULL;
SYSTEMUTIL_THR_Mutex_t              refRequestConfgMutex = SYSTEMUTIL_THR_MUTEX_INITIALIZER;


static REF_RespThreadEventHandler_t ref_thread_event_handlers[] =
{
    {REF_ITC_HTTP_WRITE_CB, REF_WriteCallbackEventHandler},
    {REF_ITC_HTTP_ASYNC_NOTIFICATION_CB, REF_AsyncCallbackEventHandler},
    {REF_ITC_INVALID_EVENT, NULL} /* New event handlers shall be added before this */
};



/**
 * Function definitions start from here
 */
SYSTEM_STATUS REF_CommunicationInit(void)
{
    SYSTEM_STATUS status = REF_API_STATUS_FAILED;

    REF_FN_ENTRY("REF_CommunicationInit");

    /* Initialize HTTP */
    if (HTTP_API_Init() != HTTP_API_E_OK)
    {
        REF_LOG_ERROR(("HTTP_API_Init() failed"));
    }
    else if (HTTP_API_ASYNC_Init() != HTTP_API_E_OK)
    {
        REF_LOG_ERROR(("HTTP_API_ASYNC_Init() failed"));
    }
    else if ((refHttpQueueHdl = HTTP_API_ASYNC_CreateQueue(HTTP_API_ASYNC_THR_PRIORITY_DEFAULT, &refMaxHttpParallelRequest)) == NULL)
    {
        REF_LOG_ERROR(("HTTP_API_ASYNC_CreateQueue() failed"));
    }
    else if (REF_HttpResponseListCreate(&g_refHttpResponseList) != REF_API_STATUS_OK)
    {
        REF_LOG_ERROR(("REF_HttpResponseListCreate() failed"));
    }
    /* Initialize HTTP response thread */
    else if (REF_HttpResponseThreadInit() != REF_API_STATUS_OK)
    {
        REF_LOG_ERROR(("REF_HttpResponseThreadInit() failed"));
    }
    else
    {
        (void)REF_GetHttpTimeoutValue();
        REF_LOG_INFO(("REF Max http parallel download per queue supported %x", refMaxHttpParallelRequest));
        REF_LOG_INFO(("Successfully initialized communication"));
        status = REF_API_STATUS_OK;
    }

    REF_FN_EXIT(status);
    return status;
}


SYSTEM_STATUS REF_CommunicationTerm(void)
{
    SYSTEM_STATUS status = REF_API_STATUS_FAILED;

    REF_FN_ENTRY("REF_CommunicationTerm");

    /* Terminate HTTP */
    if (HTTP_API_ASYNC_DestroyQueue(refHttpQueueHdl) != HTTP_API_E_OK)
    {
        REF_LOG_ERROR(("HTTP_API_ASYNC_DestroyQueue() failed"));
    }
    else if (HTTP_API_ASYNC_Term() != HTTP_API_E_OK)
    {
        REF_LOG_ERROR(("HTTP_API_ASYNC_Term() failed"));
    }
    else if (HTTP_API_Term() != HTTP_API_E_OK)
    {
        REF_LOG_ERROR(("HTTP_API_Term() failed"));
    }
    else if (REF_HttpResponseListDestroy(g_refHttpResponseList) != REF_API_STATUS_OK)
    {
        REF_LOG_ERROR(("REF_HttpResponseListDestroy() failed"));
    }
    /* Terminate HTTP response thread */
    else if (REF_HttpResponseThreadTerm() != REF_API_STATUS_OK)
    {
        REF_LOG_ERROR(("REF_HttpResponseThreadTerm() failed"));
    }
    else
    {
        /* destroy HTTP host-header if any */
        if(NULL != g_refHttpHostHeader)
        {
            HTTP_API_SlistFreeAll(g_refHttpHostHeader);
            g_refHttpHostHeader = NULL;
        }

        REF_LOG_INFO(("Successfully terminated communication"));
        status = REF_API_STATUS_OK;
    }

    REF_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS REF_HttpResponseThreadInit(void)
{
    SYSTEM_STATUS status = REF_API_STATUS_FAILED;

    REF_FN_ENTRY("REF_InitHttpResponseThread");

    /* Create a queue to hold HTTP responses */
    if (SYSTEMITC_API_Init() != SYSTEMITC_OK)
    {
        REF_LOG_ERROR(("SYSTEMITC_Init() failed"));
    }
    else if (SYSTEMITC_API_CreateEventQueue(&g_refHttpResponseQueue) != SYSTEMITC_OK)
    {
        REF_LOG_ERROR(("Failed to create ITC queue"));
    }
    else if (SYSTEMUTIL_THR_Init() != SYSTEMUTIL_STATUS_OK)
    {
        REF_LOG_ERROR(("Failed to initialise SYSTEMUTIL_THR"));
    }
    else if (SYSTEMUTIL_THR_CondInit(&refCondition, NULL) != SYSTEMUTIL_STATUS_OK)
    {
        REF_LOG_ERROR(("Failed to initialise Condition Variable"));
    }
    else if (SYSTEMUTIL_THR_InitThreadParamFromConfigFile(&refItcThreadId,
                                        REF_CONFIG_FILENAME,
                                        REF_HTTP_RESPONSE_THREAD_NAME) != SYSTEMUTIL_STATUS_OK)
    {
        REF_LOG_ERROR(("Failed to initialise thread"));
    }
    else if (SYSTEMUTIL_THR_SetDetachState(&refItcThreadId,
                                        SYSTEMUTIL_THR_STATE_DETACHED) != SYSTEMUTIL_STATUS_OK)
    {
        REF_LOG_ERROR(("Failed to initialise thread to detatched/joinable state"));
    }
    else if (SYSTEMUTIL_THR_Create(&refItcThreadId, REF_HTTP_RESPONSE_THREAD_NAME,
                                    REF_HttpResponseThread, (void*)NULL,
                                    refSysUtilCtx) != SYSTEMUTIL_STATUS_OK)
    {
        REF_LOG_ERROR(("Failed to create thread"));
    }
    else
    {
        REF_LOG_INFO(("Successfully created HTTP response thread"));
        status = REF_API_STATUS_OK;
    }

    REF_FN_EXIT(status);
    return status;
}


static SYSTEM_STATUS REF_HttpResponseThreadTerm(void)
{
    SYSTEM_STATUS status = REF_API_STATUS_FAILED;

    REF_FN_ENTRY("REF_TermHttpResponseThread");

    ref_thread_shutdown = true;

    (void)SYSTEMUTIL_THR_CondWait(&refCondition, NULL);

    if (SYSTEMUTIL_THR_Term() != SYSTEMUTIL_STATUS_OK)
    {
        REF_LOG_ERROR(("Failed to terminate SYSTEMUTIL_THR "));
    }
    else if (SYSTEMITC_API_DeleteEventQueue(&g_refHttpResponseQueue) != SYSTEMITC_OK)
    {
        REF_LOG_ERROR(("Failed to delete Event Queue"));
    }
    else if (SYSTEMITC_API_Term() != SYSTEMITC_OK)
    {
        REF_LOG_ERROR(("SYSTEMITC_API_Term() failed"));
    }
    else
    {
        REF_LOG_INFO(("Successfully destroyed HTTP response thread"));
        status = REF_API_STATUS_OK;
    }

    REF_FN_EXIT(status);
    return status;
}


static void REF_WriteCallbackEventHandler(void *eventPayload)
{
    REF_HttpResponse_t *writeCbPayload = (REF_HttpResponse_t *)eventPayload;
    SYSTEM_STATUS retStatus = REF_API_STATUS_FAILED;

    REF_FN_ENTRY("REF_WriteCallbackEventHandler");

    if(NULL != writeCbPayload)
    {
        retStatus = REF_HandleHttpResponse(writeCbPayload);
        if(REF_API_STATUS_OK != retStatus)
        {
            REF_LOG_ERROR(("REF_HandleHttpResponse() failed with status = 0x%X", retStatus));
        }
    }

    REF_FN_EXIT(0);
    return;
}


static void REF_AsyncCallbackEventHandler(void *eventPayload)
{
    REF_HttpAsync_t *asyncCbPayload = (REF_HttpAsync_t *)eventPayload;
    SYSTEM_STATUS retStatus = REF_API_STATUS_FAILED;

    REF_FN_ENTRY("REF_AsyncCallbackEventHandler");

    if(NULL != asyncCbPayload)
    {
        if(REF_CLIENT_VERSION_v1 == asyncCbPayload->version)
        {
            retStatus = REF_HandleHttpAsync(asyncCbPayload);
        }
        else if(REF_CLIENT_VERSION_v2 == asyncCbPayload->version)
        {
            if(SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_THR_MutexLock(&refRequestConfgMutex))
            {
                retStatus = REF_HandleHttpAsyncV2(asyncCbPayload);

                if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_MutexUnlock(&refRequestConfgMutex))
                {
                    REF_LOG_ERROR(("Failed to unlock refRequestConfgMutex mutex"));
                    retStatus = REF_API_STATUS_FAILED;
                }
            }
            else
            {
                REF_LOG_ERROR(("Failed to lock refRequestConfgMutex mutex"));
                retStatus = REF_API_STATUS_FAILED;
            }
        }
    }

    REF_FN_EXIT(retStatus);
    return;
}


void* REF_HttpResponseThread(void* args)
{
    uint8_t payloadBuffer[SYSTEMITC_API_MAX_PAYLOAD_SIZE];
#ifdef ENABLE_LP64_SUPPORT	
    size_t payloadBufferSize = SYSTEMITC_API_MAX_PAYLOAD_SIZE;
    uintptr_t event = REF_ITC_INVALID_EVENT;
#else
    uint32_t payloadBufferSize = SYSTEMITC_API_MAX_PAYLOAD_SIZE;
    uint32_t event = REF_ITC_INVALID_EVENT;
#endif

    REF_RespThreadEventHandler_t *eventHandler = NULL;
    SYSTEM_STATUS status = SYSTEMITC_OK;
    bool eventHandlerFound = false;

    REF_FN_ENTRY("REF_HttpResponseThread");
    args = args; /* To keep Misra happy */

    ref_thread_shutdown = false;

    while(true != ref_thread_shutdown)
    {
        /* wait for event */
        status = SYSTEMITC_API_PendEvent(&g_refHttpResponseQueue,
                                         SYSTEMITC_API_PEND_FOREVER);
        if(SYSTEMITC_OK == status)
        {
            /* read event */
            payloadBufferSize = SYSTEMITC_API_MAX_PAYLOAD_SIZE;
            status = SYSTEMITC_API_ReadEvent(&g_refHttpResponseQueue,
                                             &event,
                                             payloadBuffer,
                                             &payloadBufferSize);

            if(SYSTEMITC_OK == status)
            {
                eventHandler = ref_thread_event_handlers;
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
                    REF_LOG_ERROR(("Unknown event = %u posted to REF response queue", event));
                }
            }
            else
            {
                REF_LOG_ERROR(("Unable to read event from REF response queue, status = 0x%X", status));
            }
        }
    }

    (void)SYSTEMUTIL_THR_CondSignal(&refCondition);

    /** Below function will never be called in evolution and at present this is
     * not implemented in CMCF Evolution framework. So commenting this out.
     */
    //SYSTEMUTIL_THR_Exit(0);

    REF_FN_EXIT(0);
    return NULL;
}


void REF_HttpAsyncNotificationCBv1(HTTP_API_Handle_t *sessionHandle,
                                  HTTP_API_ASYNC_Event_t event,
                                  SYSTEM_STATUS status,
                                  void *userData)
{
    REF_HttpAsync_t lHttpAsync = {HTTP_API_ASYNC_EVENT_UNDEF};

    REF_FN_ENTRY("REF_HttpAsyncNotificationCBv1");

    REF_LOG_INFO(("event = %d, status = 0x%X, userData = 0x%X", event, status, (REF_ClientRegister_Handle)userData));

    lHttpAsync.httpSessionHdl = sessionHandle;
    lHttpAsync.event = event;
    lHttpAsync.status = status;
    lHttpAsync.pUserData = (REF_Http_UserData_t *)userData;
    lHttpAsync.version = REF_CLIENT_VERSION_v1;

    if(SYSTEMITC_API_PostEvent(&g_refHttpResponseQueue,
#ifdef ENABLE_LP64_SUPPORT
                               (uintptr_t)REF_ITC_HTTP_ASYNC_NOTIFICATION_CB,
#else
                               REF_ITC_HTTP_ASYNC_NOTIFICATION_CB,
#endif
                               (void *)&lHttpAsync,
                               sizeof(REF_HttpAsync_t)) != SYSTEMITC_OK)
    {
        REF_LOG_ERROR(("Failed to post HTTP_ASYNC_NOTIFICATION_CB event"));
    }
    else
    {
        REF_LOG_INFO(("HTTP_ASYNC_NOTIFICATION_CB event posted"));
    }

    REF_FN_EXIT(0);
    return;
}

void REF_HttpAsyncNotificationCBv2(HTTP_API_Handle_t *sessionHandle,
                                    HTTP_API_ASYNC_Event_t event,
                                    SYSTEM_STATUS status,
                                    void *userData)
{
    REF_HttpAsync_t lHttpAsync = {HTTP_API_ASYNC_EVENT_UNDEF};

    REF_FN_ENTRY("REF_HttpAsyncNotificationCBv2");

    REF_LOG_INFO(("event = %d, status = 0x%X, userData = 0x%X", event, status, (REF_ClientRegister_Handle)userData));

    lHttpAsync.httpSessionHdl = sessionHandle;
    lHttpAsync.event = event;
    lHttpAsync.status = status;
/* userData is request handle, which was passed during REF_SendRequestToHttp */
    lHttpAsync.pUserData = (REF_Http_UserData_t *)userData;
    lHttpAsync.version = REF_CLIENT_VERSION_v2;

    if(SYSTEMITC_API_PostEvent(&g_refHttpResponseQueue,
#ifdef ENABLE_LP64_SUPPORT
                               (uintptr_t)REF_ITC_HTTP_ASYNC_NOTIFICATION_CB,
#else
                               REF_ITC_HTTP_ASYNC_NOTIFICATION_CB,
#endif
                               (void *)&lHttpAsync,
                               sizeof(REF_HttpAsync_t)) != SYSTEMITC_OK)
    {
        REF_LOG_ERROR(("Failed to post HTTP_ASYNC_NOTIFICATION_CB event"));
    }
    else
    {
        REF_LOG_INFO(("HTTP_ASYNC_NOTIFICATION_CB event posted"));
    }

    REF_FN_EXIT(REF_API_STATUS_OK);
    return;
}


/* This is the call back that we are going to get from the HTTP module  */
/* when there is some data available.                                   */
/* In case of evolution, we are going to get nitems as some Max value   */
/* In fusion it would usually be 1 or a small number. This would help   */
/* in knowing if this callback is from the Evolution HTTP or from the   */
/* Fusion HTTP (libcurl).                                               */
/* In case of Evolution, REF has to again query for the size and then  */
/* allocate the memory in its context and give that memory to the       */
/* HTTP client for a direct read. Where as in the Fusion case, we copy  */
/* the data here in the call back itself (Libcurl Context).             */
size_t REF_HttpWriteCB(const char *buffer,
                        size_t size,
                        size_t nitems,
                        void *outstream)
{
    REF_HttpResponse_t lHttpResponse = {0U};
    SYSTEM_STATUS lStatus = REF_API_STATUS_FAILED;
    uint8_t *lHttpResponseBuffer = NULL;
    size_t lBytes = 0U;

    REF_FN_ENTRY("REF_HttpWriteCB");

    lBytes = size * nitems;

    /* If nitems is less than 0, then size is unknown(Evolution case) */
    if((int32_t)nitems < 0)
    {
        /* as we dont know the size, we pass the buffer as NULL with size as 0 */
        lHttpResponse.httpSessionHdl = (HTTP_API_Handle_t *)outstream;
        lHttpResponse.responseBuffer = NULL;
        lHttpResponse.bufferSize = (uint32_t)lBytes;
        lStatus = REF_API_STATUS_OK;
    }
    else    /* this is for fusion case */
    {
        lHttpResponseBuffer = (uint8_t *)REF_MALLOC((uint32_t)lBytes);
        if(NULL == lHttpResponseBuffer)
        {
            REF_LOG_ERROR(("REF_MALLOC failed; size = %u", lBytes));
            lStatus = REF_API_STATUS_MEMORY_UNAVAILABLE;
        }
        else
        {
            (void)memcpy(lHttpResponseBuffer, buffer, lBytes);

            lHttpResponse.httpSessionHdl = (HTTP_API_Handle_t *)outstream;
            lHttpResponse.responseBuffer = lHttpResponseBuffer;
            lHttpResponse.bufferSize = (uint32_t)lBytes;
            lStatus = REF_API_STATUS_OK;
        }
    }

    if(REF_API_STATUS_OK != lStatus)
    {
        REF_LOG_ERROR(("Error occured in the REF_HttpWriteCB"));
        lBytes = 0U;
    }
    else if(SYSTEMITC_API_PostEvent(&g_refHttpResponseQueue,
#ifdef ENABLE_LP64_SUPPORT
                                    (uintptr_t)REF_ITC_HTTP_WRITE_CB,
#else
                                    REF_ITC_HTTP_WRITE_CB,
#endif
                                    (void *)&lHttpResponse,
                                    sizeof(REF_HttpResponse_t)) != SYSTEMITC_OK)
    {
        REF_LOG_ERROR(("Failed to post HTTP_WRITE_CB event"));

        /* Free the allocated memory incase of error */
        if(NULL != lHttpResponseBuffer)
        {
            REF_FREE(lHttpResponseBuffer);
            lHttpResponseBuffer = NULL;
        }
        lBytes = 0U;
    }
    else
    {
        REF_LOG_INFO(("HTTP_WRITE_CB event posted"));
    }

    REF_FN_EXIT(lBytes);
    return lBytes;
}


static SYSTEM_STATUS REF_HttpResponseChunkListCreate(SYSTEMUTIL_DLIST_List_t *httpResponseChunkList)
{
    SYSTEM_STATUS status = REF_API_STATUS_FAILED;

    REF_FN_ENTRY("REF_HttpResponseChunkListCreate");

    if(REF_ListCreate(httpResponseChunkList, REF_MAX_HTTP_RESPONSE_CHUNKS) != REF_API_STATUS_OK)
    {
        REF_LOG_ERROR(("REF_ListCreate failed"));
    }
    else
    {
        REF_LOG_INFO(("Http response successfully created"));
        status = REF_API_STATUS_OK;
    }

    REF_FN_EXIT(status);
    return status;
}


static SYSTEM_STATUS REF_HttpResponseChunkListDestroy(SYSTEMUTIL_DLIST_List_t httpResponseChunkList)
{
    SYSTEM_STATUS status = REF_API_STATUS_FAILED;

    REF_FN_ENTRY("REF_HttpResponseChunkListDestroy");

    if (REF_ListDestroy(httpResponseChunkList) != REF_API_STATUS_OK)
    {
        REF_LOG_ERROR(("REF_ListDestroy failed"));
    }
    else
    {
        REF_LOG_INFO(("Http response chunk-list successfully destroyed"));
        status = REF_API_STATUS_OK;
    }

    REF_FN_EXIT(status);
    return status;
}


static SYSTEM_STATUS REF_HttpResponseListCreate(SYSTEMUTIL_DLIST_List_t *httpResponseList)
{
    SYSTEM_STATUS status = REF_API_STATUS_FAILED;

    REF_FN_ENTRY("REF_HttpResponseListCreate");

    if (REF_ListCreate(httpResponseList, REF_MAX_HTTP_RESPONSES) != REF_API_STATUS_OK)
    {
        REF_LOG_ERROR(("REF_ListCreate failed"));
    }
    else
    {
        REF_LOG_INFO(("Http response successfully created"));
        status = REF_API_STATUS_OK;
    }

    REF_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS REF_HttpResponseListDestroy(SYSTEMUTIL_DLIST_List_t httpResponseList)
{
    SYSTEM_STATUS status = REF_API_STATUS_FAILED;

    REF_FN_ENTRY("REF_HttpResponseListDestroy");

    if (REF_ListDestroy(httpResponseList) != REF_API_STATUS_OK)
    {
        REF_LOG_ERROR(("REF_ListCreate failed"));
    }
    else
    {
        REF_LOG_INFO(("Http response list successfully destroyed"));
        status = REF_API_STATUS_OK;
    }

    REF_FN_EXIT(status);
    return status;
}



static SYSTEM_STATUS REF_HandleHTTPBufferCleanUp(HTTP_API_Handle_t *httpSessionHdl,
                                                  SYSTEM_STATUS statusToClient)
{
    SYSTEM_STATUS retStatus = REF_API_STATUS_FAILED;
    REF_STATE previous_state = REF_STATE_INVALID;
    REF_API_Request_Handle lReqHdl;
    REF_API_Notify_Response_t tNotifyResponse = {0};
    REF_Request_Data_Instance *pReqDataInfo = NULL;

    REF_FN_ENTRY("REF_HandleHTTPBufferCleanUp");

    if(REF_API_STATUS_OK == REF_GetRequestHandleByHttpHandle(httpSessionHdl,
                                                                   &lReqHdl))
    {
        if(SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_THR_MutexLock(&refRequestConfgMutex))
        {

            if(REF_API_STATUS_OK == attempt_to_state_Change(lReqHdl,
                                                             httpSessionHdl,
                                                             REF_EVENT_PARSE_DATA,
                                                             &previous_state))
            {

                if(REF_API_STATUS_OK == attempt_to_state_Change(lReqHdl,
                                                                 httpSessionHdl,
                                                                 REF_EVENT_NOTIFY_RESPONSE,
                                                                 &previous_state))
                {
                    if(REF_API_STATUS_OK == REF_GetRequestInfo(lReqHdl, &pReqDataInfo))
                    {
                        /** Notify client that some error occured while adding HTTP response chunks.
                         * Destroy the on-going HTTP-Session, and delete the http response chunks.
                         */
                        (void)REF_DeleteHttpResponse(httpSessionHdl);

                        HTTP_API_SessionDestroy(httpSessionHdl);
                        pReqDataInfo->httpSessionHdl = NULL;

                        tNotifyResponse.user_tag = pReqDataInfo->req_config_params.user_tag;
                        tNotifyResponse.request_handle = pReqDataInfo->request_handle;
                        tNotifyResponse.responseType = pReqDataInfo->req_config_params.reqId;
                        tNotifyResponse.status = statusToClient;

                        pReqDataInfo->req_config_params.callback(&tNotifyResponse);
                        REF_LOG_INFO(("Error occured while adding HTTP Responses. Notifying the client"));

                        if(REF_API_STATUS_OK != attempt_to_state_Change(lReqHdl,
                                                                         NULL,
                                                                         REF_EVENT_RESPONSE_NOTIFIED,
                                                                         &previous_state))
                        {
                            if(REF_STATE_PENDING_DESTROY == previous_state)
                            {
                                REF_DestroyRequest(pReqDataInfo->request_handle);
                            }
                            else
                            {
                                REF_LOG_WARN(("Response removed succesfully, Request is not in PENDING_DESTROY State."));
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
                        REF_LOG_ERROR(("Unable to find requestDataInstance based on request handle"));
                    }
                }
                else
                {
                    /** We are here because client would have destroyed the request by this time
                     * During destroy HTTP_Async_Cancel_Download() would have been called which
                     * eventually generates cancel event. Cleaning of HTTP buffers and
                     * HTTP_API_SessionDestroy() is done while processing cancel event.
                     * So not calling HTTP_API_SessionDestroy() here. Calling REF_DeleteHttpResponse()
                     * one-more time is not problem as it is called from REF context only(serialized).
                     */
                     //HTTP_API_SessionDestroy(httpSessionHdl);
                     REF_DeleteHttpResponse(httpSessionHdl);
                }

            }
            else
            {
                /** We are here because client would have destroyed the request by this time
                 * During destroy HTTP_Async_Cancel_Download() would have been called which
                 * eventually generates cancel event. Cleaning of HTTP buffers and
                 * HTTP_API_SessionDestroy() is done while processing cancel event.
                 * So not calling HTTP_API_SessionDestroy() here. Calling REF_DeleteHttpResponse()
                 * one-more time is not problem as it is called from REF context only(serialized).
                 */
                 //HTTP_API_SessionDestroy(httpSessionHdl);
                 REF_DeleteHttpResponse(httpSessionHdl);
            }

            SYSTEMUTIL_THR_MutexUnlock(&refRequestConfgMutex);
        }
    }
    else
    {
        /** We are here because client would have destroyed the request by this time
         * During destroy HTTP_Async_Cancel_Download() would have been called which
         * eventually generates cancel event. Cleaning of HTTP buffers and
         * HTTP_API_SessionDestroy() is done while processing cancel event.
         * So not calling HTTP_API_SessionDestroy() here. Calling REF_DeleteHttpResponse()
         * one-more time is not problem as it is called from REF context only(serialized).
         */
         //HTTP_API_SessionDestroy(httpSessionHdl);
         REF_DeleteHttpResponse(httpSessionHdl);
    }

    REF_FN_EXIT(retStatus);
    return retStatus;
}


static SYSTEM_STATUS REF_HandleHttpResponse(REF_HttpResponse_t *httpResponse)
{
    SYSTEM_STATUS retStatus = REF_API_STATUS_FAILED;
    REF_STATE previousState = REF_STATE_INVALID;
    REF_API_Request_Handle lReqHdl;

    REF_FN_ENTRY("REF_HandleHttpResponse");

    if(REF_API_STATUS_OK == REF_GetRequestHandleByHttpHandle(httpResponse->httpSessionHdl,
                                                                   &lReqHdl))
    {
        /** CAUTION: After we have changed the state to CAPTURE_DATA, if CANCEL
         * or DESTROY is called, HTTP_API_Session_CancelDownload would have called
         * and request state would have been changed in client context.
         * DESTROY will remove the request data instance from RCM list and
         * hence no reference to it must be made in below AddHTTPResponse calls.
         */
        if(REF_API_STATUS_OK == attempt_to_state_Change(lReqHdl,
                                                         httpResponse->httpSessionHdl,
                                                         REF_EVENT_RECV_DATA,
                                                         &previousState))
        {
            retStatus = REF_AddHttpResponse(httpResponse);

            if(REF_API_STATUS_OK != retStatus)
            {
                REF_HandleHTTPBufferCleanUp(httpResponse->httpSessionHdl,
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

    /** Incase of libcurl HTTP, in write callback REF-C might have copied
     * HTTP response locally. This needs to be freed-up when unable to find
     * any request handle based on http session handle or in error scenarios.
     */
    if(REF_API_STATUS_OK != retStatus)
    {
        if(NULL != httpResponse->responseBuffer)
        {
            REF_FREE(httpResponse->responseBuffer);
            httpResponse->responseBuffer = NULL;
        }
    }

    REF_FN_EXIT(retStatus);
    return retStatus;
}


static REF_API_Extnd_Error_Group REF_DetermineExtndErrorGroup(SYSTEM_STATUS httpStatus,
                                                                SYSTEM_STATUS refStatus)
{
    REF_API_Extnd_Error_Group extndErrGroup = REF_API_EXTND_ERROR_GROUP_UNDEF;

    REF_FN_ENTRY("REF_DetermineExtndErrorGroup");

/** If there is memory/parser error in REF, we will be giving prority to
 * internal error eventhough there is HTTP error at that time.
 */
    if((REF_API_STATUS_PARSER_ERROR == refStatus) ||
       (REF_API_STATUS_MEMORY_UNAVAILABLE == refStatus))
    {
        extndErrGroup = REF_API_EXTND_ERROR_GROUP_INTERNAL;
    }
    else /* for remaining all other errors, give the priority to HTTP errors */
    {
        switch(httpStatus)
        {
            case HTTP_API_E_OK:
            {
                if(REF_API_STATUS_OK != refStatus)
                {
                    extndErrGroup = REF_API_EXTND_ERROR_GROUP_INTERNAL;
                }
            }
            break;

            case HTTP_API_E_LOGIN_DENIED:
            case HTTP_API_E_HTTP_RETURNED_ERROR:
            case HTTP_API_E_TOO_MANY_REDIRECTS:
            {
                extndErrGroup = REF_API_EXTND_ERROR_GROUP_SERVER;
            }
            break;

            case HTTP_API_E_UNSUPPORTED_PROTOCOL:
            case HTTP_API_E_COULDNT_RESOLVE_HOST:
            case HTTP_API_E_COULDNT_CONNECT:
            default:
            {
                extndErrGroup = REF_API_EXTND_ERROR_GROUP_COMMUNICATION;
            }
            break;
        }
    }

    REF_FN_EXIT(extndErrGroup);
    return extndErrGroup;
}


static SYSTEM_STATUS REF_HandleHttpAsyncV2(const REF_HttpAsync_t *httpAsync)
{
    SYSTEM_STATUS retStatus = REF_API_STATUS_FAILED;
    SYSTEM_STATUS refIntStatus = REF_API_STATUS_OK;
    SYSTEM_STATUS HTTPStatus = HTTP_API_E_OK;
    uint8_t *buffer = NULL;
    uint32_t httpCode = 0U;
    REF_Request_Data_Instance *pReqDataInfo = NULL;
    REF_API_Notify_Response_t tNotifyResponse = {0};
    uint8_t notifyClient = false;   /* notifies the client through callback */
    REF_STATE previous_state = REF_STATE_INVALID;

    REF_FN_ENTRY("REF_HandleHttpAsyncV2");
    REF_LOG_INFO(("event = %d, status = %d, httpSessionHdl = %p", httpAsync->event, httpAsync->status, httpAsync->httpSessionHdl));

    do
    {
        if(REF_GetRequestInfo((REF_API_Request_Handle)(httpAsync->pUserData), &pReqDataInfo) != REF_API_STATUS_OK)
        {
            REF_LOG_ERROR(("REF_RCM_GetRequestInfo failed"));
            if(REF_DeleteHttpResponse(httpAsync->httpSessionHdl) != REF_API_STATUS_OK)
            {
                REF_LOG_ERROR(("REF_DeleteHttpResponse failed"));
            }
            HTTP_API_SessionDestroy(httpAsync->httpSessionHdl);
            break;
        }

/* Shall be able to notify client from now on, as we got info about client */
        notifyClient = true;
        HTTPStatus = HTTP_API_GetInfo(httpAsync->httpSessionHdl, HTTP_API_INFO_RESPONSE_CODE, &httpCode);
        if(HTTP_API_E_OK != HTTPStatus)
        {
            REF_LOG_INFO(("HTTP_API_GetInfo failed while reading HTTP response code"));
        }

        switch(httpAsync->event)
        {
            case HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED:
            {
                if( REF_API_STATUS_OK == attempt_to_state_Change( (REF_API_Request_Handle)(httpAsync->pUserData),
                                                                   httpAsync->httpSessionHdl,
                                                                   REF_EVENT_PARSE_DATA,
                                                                   &previous_state) )
                {
                    refIntStatus = REF_GetHttpResponseBuffer(httpAsync->httpSessionHdl, &buffer);
                    if(REF_API_STATUS_OK != refIntStatus)
                    {
                        REF_LOG_ERROR(("Unable to get HTTP response buffer"));
                    }

                    (void)REF_DeleteHttpResponse(httpAsync->httpSessionHdl);

                    if(NULL != buffer)
                    {
                        REF_LOG_INFO(("Buffer is retrived successfully"));
                        REF_LOG_INFO(("buffer = %s", buffer));
                        tNotifyResponse.responseType = pReqDataInfo->req_config_params.reqId;
                        refIntStatus  = REF_HandleResponseV2(pReqDataInfo,
                                                               buffer,
                                                               &tNotifyResponse,
                                                               httpCode);
                        REF_FREE(buffer);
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

                    REF_LOG_ERROR(("Cancel/Destroy has been given could not parse."));
                    if( REF_API_STATUS_OK != REF_DeleteHttpResponse(httpAsync->httpSessionHdl) )
                    {
                        REF_LOG_ERROR(("REF_DeleteHttpResponse failed"));
                    }
                }
                retStatus = REF_API_STATUS_OK;
            }
            break;

            case HTTP_API_ASYNC_EVENT_ERROR:
            {
                REF_DeleteHttpResponse(httpAsync->httpSessionHdl);
                if(REF_API_STATUS_OK == attempt_to_state_Change( (REF_API_Request_Handle)(httpAsync->pUserData),
                                                                  httpAsync->httpSessionHdl,
                                                                  REF_EVENT_RECV_DATA,
                                                                  &previous_state) )
                {
                    if(REF_API_STATUS_OK != attempt_to_state_Change( (REF_API_Request_Handle)(httpAsync->pUserData),
                                                                      httpAsync->httpSessionHdl,
                                                                      REF_EVENT_PARSE_DATA,
                                                                      &previous_state) )
                    {
                        notifyClient = false;
/* HTTP_API_SessionCancelDownload() would have been called in both CANCEL and DESTROY
   This will produce the CANCEL_DOWNLOAD event, where cleanup will be done.*/
                       REF_LOG_ERROR(("Cancel/Destroy has been given could not parse."));
                    }
                }
                else
                {
                    notifyClient = false;

/* HTTP_API_SessionCancelDownload() would have been called in both CANCEL and DESTROY
   This will produce the CANCEL_DOWNLOAD event, where cleanup will be done.*/

                   REF_LOG_ERROR(("Cancel/Destroy has been given could not parse."));
                }
                retStatus = REF_API_STATUS_OK;
            }
            break;

            case HTTP_API_ASYNC_EVENT_DOWNLOAD_CANCELED:
            {
/* If application cancel the request, don't notify through callback */
                notifyClient = false;

/* delete the data that was received before cancelling the request */
                (void)REF_DeleteHttpResponse(httpAsync->httpSessionHdl);
                retStatus = REF_API_STATUS_OK;
            }
            break;

            default:
            {
                REF_LOG_ERROR(("Invalid HTTP Async event received. Not processing this"));
            }
            break;
        }



        if(true == notifyClient)
        {
            if(REF_API_STATUS_OK == attempt_to_state_Change( (REF_API_Request_Handle)(httpAsync->pUserData),
                                                               httpAsync->httpSessionHdl,
                                                               REF_EVENT_NOTIFY_RESPONSE,
                                                               &previous_state) )
            {

/** Extended error group basically depends on HTTP status which tells
 * about HTTP communication or server returned errors if any, and
 * refIntStatus tells about error that occured internal to REF-C.
 */
                REF_SetExtendedErrorInfo(httpAsync,
                                         refIntStatus,
                                         pReqDataInfo,
                                         httpCode,
                                         &tNotifyResponse);

                tNotifyResponse.user_tag = pReqDataInfo->req_config_params.user_tag;
                tNotifyResponse.request_handle = (REF_API_Request_Handle)(httpAsync->pUserData);
                tNotifyResponse.responseType = pReqDataInfo->req_config_params.reqId;
/* callback to client is provided here */
                pReqDataInfo->req_config_params.callback(&tNotifyResponse);

                REF_LOG_INFO(("client successfully notified"));

                if(REF_API_STATUS_OK != attempt_to_state_Change( (REF_API_Request_Handle)(httpAsync->pUserData),
                                                                                  NULL,
                                                                                  REF_EVENT_RESPONSE_NOTIFIED,
                                                                                  &previous_state) )
                {
/* This could happen only if there is some internal ERROR */
                    if(REF_STATE_PENDING_DESTROY == previous_state)
                    {
                        if( REF_API_STATUS_OK != REF_DestroyRequest((REF_API_Request_Handle)(httpAsync->pUserData))  )
                        {
                            REF_LOG_ERROR(("Request Destroy FAILED!"));
                        }
                    }
                    else
                    {
                        REF_LOG_WARN(("Response removed succesfully, Request is not in PENDING_DESTROY State."));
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
                //REF_ResponseMgr_Response_Destroy(tNotifyResponse.response_handle);
                if(REF_STATE_PENDING_DESTROY == previous_state)
                {
                    if(REF_API_STATUS_OK != (refIntStatus = REF_DestroyRequest((REF_API_Request_Handle)(httpAsync->pUserData))))
                    {
                        REF_LOG_ERROR(("Request Destroy FAILED!"));
                    }
                }
                else
                {
                    REF_LOG_WARN(("Response removed succesfully, Request is not in PENDING_DESTROY State."));
                }

            }
        }

/* ULive01287729 : [VIASAT-OTT] [MAIN] Box crashes on boot-up with OTT CI build */
        if(tNotifyResponse.error_response != NULL)
        {
            freeRefErrorResponse(tNotifyResponse.error_response);

            REF_FREE(tNotifyResponse.error_response);
            tNotifyResponse.error_response = NULL;
        }

        if(REF_API_STATUS_OK == REF_ResetRequestHttpHandle((REF_API_Request_Handle)(httpAsync->pUserData), httpAsync->httpSessionHdl))
        {
            REF_LOG_INFO(("REF_ResetRequestHttpHandle succesfull"));
        }

        HTTP_API_SessionDestroy(httpAsync->httpSessionHdl);

    }while(0);

    REF_FN_EXIT(retStatus);
    return retStatus;
}

static void REF_SetExtendedErrorInfo(const REF_HttpAsync_t *httpAsync,
                             SYSTEM_STATUS refIntStatus,
                             REF_Request_Data_Instance *pReqDataInfo,
                             uint32_t httpCode,
                             REF_API_Notify_Response_t *tNotifyResponse)
{

    SYSTEM_STATUS HTTPStatus = HTTP_API_E_OK;
    REF_API_Extnd_Error_Group errorGroup = REF_API_EXTND_ERROR_GROUP_UNDEF;

    REF_FN_ENTRY("REF_SetExtendedErrorInfo");

/** Extended error group basically depends on HTTP status which tells
 * about HTTP communication or server returned errors if any, and
 * refIntStatus tells about error that occured internal to REF-C.
 */
    HTTPStatus = httpAsync->status;
    errorGroup = REF_DetermineExtndErrorGroup(HTTPStatus, refIntStatus);
    switch(errorGroup)
    {
        case REF_API_EXTND_ERROR_GROUP_INTERNAL:
        {
            (void)REF_Set_ExtndInternalError(pReqDataInfo, refIntStatus);
            tNotifyResponse->status = refIntStatus ;
        }
        break;

        case REF_API_EXTND_ERROR_GROUP_COMMUNICATION:
        {
            (void)REF_Set_ExtndComunicationError(pReqDataInfo, HTTPStatus);
            tNotifyResponse->status = REF_API_STATUS_HTTP_COMM_ERROR;
        }
        break;

        case REF_API_EXTND_ERROR_GROUP_SERVER:
        {
            (void)REF_Set_ExtndServerError(pReqDataInfo, HTTPStatus, httpCode, tNotifyResponse->error_response);
            tNotifyResponse->status = REF_API_STATUS_SERVER_ERROR;
        }
        break;

        default:
        {
            tNotifyResponse->status = refIntStatus;
        }
        break;
    }

    REF_FN_EXIT(0);

}


static SYSTEM_STATUS REF_HandleHttpAsync(const REF_HttpAsync_t *httpAsync)
{
    SYSTEM_STATUS                   status              = REF_API_STATUS_FAILED;
    SYSTEM_STATUS                   cbStatus            = REF_API_STATUS_OK;
    uint8_t                         *buffer             = NULL;
    REF_API_Response_t             lResponse           = {0U};
    REF_RegisteredClient_t         lRegisteredClient   = {0};
    REF_ClientRequest_t            *lClientRequest     = NULL;
    SYSTEMUTIL_DLIST_ListNode_t     node                = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    REF_API_UserTag                userTag             = 0U;
    uint32_t                        http_code           = 0U;

    REF_FN_ENTRY("REF_HandleHttpAsync");

    REF_LOG_INFO(("event = %d, status = %d, clientHdl = 0x%x", httpAsync->event, httpAsync->status, (REF_ClientRegister_Handle)REF_HTTP_ASYNC_GET_CLIENT_HDL(httpAsync)));

    switch(httpAsync->event)
    {
        case HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED:
            if(REF_GetClient((REF_ClientRegister_Handle)REF_HTTP_ASYNC_GET_CLIENT_HDL(httpAsync), &lRegisteredClient) != REF_API_STATUS_OK)
            {
                REF_LOG_ERROR(("REF_GetClient failed"));
            }
            else if((node = SYSTEMUTIL_DLIST_Find(lRegisteredClient.requestList, httpAsync->httpSessionHdl, REF_RequestListCompareHttpSessionHdl))
                                                  == SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
            {
                REF_LOG_ERROR(("SYSTEMUTIL_DLIST_Find failed"));
            }
            else if((lClientRequest = (REF_ClientRequest_t *)SYSTEMUTIL_DLIST_NodeGet(node)) == NULL)
            {
                REF_LOG_ERROR(("SYSTEMUTIL_DLIST_NodeGet failed"));
            }
            else
            {
                if(HTTP_API_GetInfo(httpAsync->httpSessionHdl, HTTP_API_INFO_RESPONSE_CODE, &http_code) != HTTP_API_E_OK)
                {
                    REF_LOG_INFO(("HTTP_API_GetInfo failed"));
                }
                REF_LOG_INFO(("http_code = %d", http_code));

                if(lClientRequest->httpRequestMethod == REF_HTTP_REQUEST_METHOD_GET)
                {
                    if(REF_GetHttpResponseBuffer(httpAsync->httpSessionHdl, &buffer) != REF_API_STATUS_OK)
                    {
                        REF_LOG_ERROR(("REF_GetHttpResponseBuffer failed"));
                    }
                }

                (void)memset(&lResponse, 0, sizeof(REF_API_Response_t));
                lResponse.responseType = lClientRequest->requestType;

                if(lClientRequest->httpRequestMethod == REF_HTTP_REQUEST_METHOD_GET)
                {
                    cbStatus = REF_HandleResponse(lClientRequest->requestType,
                                                   &lClientRequest->requestParams,
                                                   buffer,
                                                   &lResponse,
                                                   http_code);

                    if(NULL != buffer)
                    {
                        REF_FREE(buffer);
                        buffer = NULL;
                    }
                }
                else
                {
                    initRefErrorResponse(&(lResponse.error_response));
                    if(http_code != 204U)
                    {
                        cbStatus = REF_API_STATUS_FAILED;
                    }
                }

                if(cbStatus != REF_API_STATUS_OK)
                {
                    if (SYSTEMUTIL_THR_MutexLock(&refMonitorErrMutex) != SYSTEMUTIL_STATUS_OK)
                    {
                        REF_LOG_ERROR(("Failed to lock mutex"));
                    }
                    else
                    {
                        if (SYSTEMUTIL_THR_MutexUnlock(&refMonitorErrMutex) != SYSTEMUTIL_STATUS_OK)
                        {
                            REF_LOG_ERROR(("Failed to Unlock mutex"));
                        }
                    }
                }

                if(REF_DeleteHttpResponse(httpAsync->httpSessionHdl) != REF_API_STATUS_OK)
                {
                    REF_LOG_ERROR(("REF_DeleteHttpResponse failed"));
                }

                userTag = lClientRequest->userTag;
                lClientRequest->clientCB(lClientRequest->requestHandle, userTag, cbStatus, &lResponse);

                if(lClientRequest->httpRequestMethod == REF_HTTP_REQUEST_METHOD_GET)
                {
                    REF_FreeResponse(&lResponse);
                }

                if(SYSTEMUTIL_DLIST_Remove(lRegisteredClient.requestList, node) != SYSTEMUTIL_STATUS_OK)
                {
                    REF_LOG_ERROR(("SYSTEMUTIL_DLIST_Remove failed"));
                }
                else if(SYSTEMUTIL_DLIST_NodeDestroy(node) != SYSTEMUTIL_STATUS_OK)
                {
                    REF_LOG_ERROR(("SYSTEMUTIL_DLIST_NodeDestroy failed"));
                }
                else if(REF_ClientRequestHandleDestroy(lClientRequest->requestHandle) != REF_API_STATUS_OK)
                {
                    REF_LOG_ERROR(("REF_ClientRequestHandleDestroy failed"));
                }
                else
                {
                    REF_FREE(lClientRequest);
                    lClientRequest = NULL;
                    REF_LOG_INFO(("Response successfully retrieved; client notified"));
                    status = REF_API_STATUS_OK;
                }
            }
            break;

        case HTTP_API_ASYNC_EVENT_ERROR:
            if(REF_GetClient((REF_ClientRegister_Handle)REF_HTTP_ASYNC_GET_CLIENT_HDL(httpAsync), &lRegisteredClient) != REF_API_STATUS_OK)
            {
                REF_LOG_ERROR(("REF_GetClient failed"));
            }
            else if((node = SYSTEMUTIL_DLIST_Find(lRegisteredClient.requestList, httpAsync->httpSessionHdl, REF_RequestListCompareHttpSessionHdl))
                    != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
            {
                REF_LOG_INFO(("Node of httpSessionHdl 0x%x exists", httpAsync->httpSessionHdl));
                if((lClientRequest = (REF_ClientRequest_t *)SYSTEMUTIL_DLIST_NodeGet(node)) == NULL)
                {
                    REF_LOG_ERROR(("SYSTEMUTIL_DLIST_NodeGet failed"));
                }
                else
                {
                    REF_LOG_INFO(("requestType = %d, sessionHdl = 0x%x", lClientRequest->requestType, lClientRequest->sessionHandle));

                    if(REF_DeleteHttpResponse(httpAsync->httpSessionHdl) != REF_API_STATUS_OK)
                    {
                        REF_LOG_ERROR(("REF_DeleteHttpResponse failed"));
                    }

                    userTag = lClientRequest->userTag;

                    if(httpAsync->status == HTTP_API_E_OPERATION_TIMEOUTED)
                    {
                        REF_LOG_ERROR(("HTTP timeout occurred"));
                        lClientRequest->clientCB(lClientRequest->requestHandle, userTag, REF_API_STATUS_TIMEOUT, NULL);
                    }
                    else
                    {
                        initRefErrorResponse(&(lResponse.error_response));

                        if (SYSTEMUTIL_THR_MutexLock(&refMonitorErrMutex) != SYSTEMUTIL_STATUS_OK)
                        {
                            REF_LOG_ERROR(("Failed to lock mutex"));
                        }
                        else
                        {
                            if (SYSTEMUTIL_THR_MutexUnlock(&refMonitorErrMutex) != SYSTEMUTIL_STATUS_OK)
                            {
                                REF_LOG_ERROR(("Failed to Unlock mutex"));
                            }
                        }

                        lClientRequest->clientCB(lClientRequest->requestHandle, userTag, REF_API_STATUS_FAILED, &lResponse);
                    }

                    if(SYSTEMUTIL_DLIST_Remove(lRegisteredClient.requestList, node) != SYSTEMUTIL_STATUS_OK)
                    {
                        REF_LOG_ERROR(("SYSTEMUTIL_DLIST_Remove failed"));
                    }
                    else if(SYSTEMUTIL_DLIST_NodeDestroy(node) != SYSTEMUTIL_STATUS_OK)
                    {
                        REF_LOG_ERROR(("SYSTEMUTIL_DLIST_NodeDestroy failed"));
                    }
                    else if(REF_ClientRequestHandleDestroy(lClientRequest->requestHandle) != REF_API_STATUS_OK)
                    {
                        REF_LOG_ERROR(("REF_ClientRequestHandleDestroy failed"));
                    }
                    else
                    {
                        REF_FREE(lClientRequest);
                        lClientRequest = NULL;
                        REF_LOG_INFO(("Error in retrieving the response; client notified"));
                        status = REF_API_STATUS_OK;
                    }
                }
            }
            else
            {
                /* Misra is happy */
            }
            break;

        case HTTP_API_ASYNC_EVENT_DOWNLOAD_CANCELED:
            REF_LOG_INFO(("Request successfully cancelled"));
            if (REF_GetClient((REF_ClientRegister_Handle)REF_HTTP_ASYNC_GET_CLIENT_HDL(httpAsync), &lRegisteredClient) != REF_API_STATUS_OK)
            {
                REF_LOG_ERROR(("REF_GetClient failed"));
            }
            else if ((node = SYSTEMUTIL_DLIST_Find(lRegisteredClient.requestList, httpAsync->httpSessionHdl, REF_RequestListCompareHttpSessionHdl))
                    != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
            {
                REF_LOG_INFO(("Node of httpSessionHdl 0x%x exists", httpAsync->httpSessionHdl));
                if ((lClientRequest = (REF_ClientRequest_t *)SYSTEMUTIL_DLIST_NodeGet(node)) == NULL)
                {
                    REF_LOG_ERROR(("SYSTEMUTIL_DLIST_NodeGet failed"));
                }
                else
                {
                    /* If any data was received before the request was cancelled, remove the response buffer */
                    if (REF_DeleteHttpResponse(httpAsync->httpSessionHdl) != REF_API_STATUS_OK)
                    {
                        REF_LOG_ERROR(("REF_DeleteHttpResponse failed"));
                    }

                    /* Remove the request */
                    if (SYSTEMUTIL_DLIST_Remove(lRegisteredClient.requestList, node) != SYSTEMUTIL_STATUS_OK)
                    {
                        REF_LOG_ERROR(("SYSTEMUTIL_DLIST_Remove failed"));
                    }
                    else if (SYSTEMUTIL_DLIST_NodeDestroy(node) != SYSTEMUTIL_STATUS_OK)
                    {
                        REF_LOG_ERROR(("SYSTEMUTIL_DLIST_NodeDestroy failed"));
                    }
                    else if (REF_ClientRequestHandleDestroy(lClientRequest->requestHandle) != REF_API_STATUS_OK)
                    {
                        REF_LOG_ERROR(("REF_ClientRequestHandleDestroy failed"));
                    }
                    else
                    {
                        REF_FREE(lClientRequest);
                        lClientRequest = NULL;
                        status = REF_API_STATUS_OK;
                    }
                }
            }
            else
            {
                REF_LOG_INFO(("To keep Misra happy"));
            }
            break;

        default:
            REF_LOG_ERROR(("Invalid Http async event"));
    }

    /* Destroy the HTTP session */
    HTTP_API_SessionDestroy(httpAsync->httpSessionHdl);

    REF_FN_EXIT(status);
    return status;
}


static SYSTEM_STATUS REF_StoreResponse(const REF_HttpResponse_t *httpResponse)
{
    SYSTEMUTIL_DLIST_ListNode_t lRespNode = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    SYSTEMUTIL_DLIST_ListNode_t lChunkNode = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    REF_HttpResponseNode_t *lHttpResponseNode = NULL;
    REF_HttpResponseChunk_t *lHttpResponseChunk = NULL;
    SYSTEM_STATUS retStatus = REF_API_STATUS_FAILED;
    bool listFull = false;

    REF_FN_ENTRY("REF_StoreResponse");

    /* If the node with "httpResponse->httpSessionHdl" already exists, append the response buffer */
    if ((lRespNode = SYSTEMUTIL_DLIST_Find(g_refHttpResponseList, httpResponse->httpSessionHdl, REF_ResponseListCompareHttpSessionHdl))
            != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
    {
        do
        {
            /* first get the response node */
            if((lHttpResponseNode = (REF_HttpResponseNode_t *)SYSTEMUTIL_DLIST_NodeGet(lRespNode)) == NULL)
            {
                REF_LOG_ERROR(("Unable to get the HTTP response node in DList"));
                goto ERR_RESPONSE_CHUNK_NODE_NOTHING;
            }

            /* check if the chunked link list is full */
            if (SYSTEMUTIL_DLIST_IsFull(lHttpResponseNode->chunkList, &listFull) != SYSTEMUTIL_STATUS_OK)
            {
                REF_LOG_ERROR(("SYSTEMUTIL_DLIST_IsFull returns NOT_OK for HTTP response chunk-list"));
                goto ERR_RESPONSE_CHUNK_NODE_NOTHING;
            }

            if(listFull == true)
            {
                REF_LOG_ERROR(("HTTP response chunk list is full"));
                goto ERR_RESPONSE_CHUNK_NODE_NOTHING;
            }

            /* allocate memory for the chunk node */
            if((lHttpResponseChunk = (REF_HttpResponseChunk_t *)REF_MALLOC(sizeof(REF_HttpResponseChunk_t))) == NULL)
            {
                retStatus = REF_API_STATUS_MEMORY_UNAVAILABLE;
                REF_LOG_ERROR(("REF memory allocation request failed"));
                goto ERR_RESPONSE_CHUNK_NODE_MALLOC_FAILED;
            }

            lHttpResponseChunk->bufferSize = httpResponse->bufferSize;
            lHttpResponseChunk->responseBuffer = httpResponse->responseBuffer;

            if(SYSTEMUTIL_DLIST_NodeCreate(&lChunkNode, refSysUtilCtx, lHttpResponseChunk) != SYSTEMUTIL_STATUS_OK)
            {
                REF_LOG_ERROR(("Unable to create the chunk node"));
                goto ERR_RESPONSE_CHUNK_NODE_CREATE_FAILED;
            }

            if(SYSTEMUTIL_DLIST_Append(lHttpResponseNode->chunkList, lChunkNode) != SYSTEMUTIL_STATUS_OK)
            {
                REF_LOG_ERROR(("Unable to append the chunk node to HTTP response chunk-list"));
                goto ERR_RESPONSE_CHUNK_NODE_APPEND_FAILED;
            }

            /* Now we increment the total response size */
            lHttpResponseNode->totalResponseSize += lHttpResponseChunk->bufferSize;
            REF_LOG_INFO(("Chunk appended succesfully to chunk-list, response size = %u", lHttpResponseNode->totalResponseSize));
            retStatus = REF_API_STATUS_OK;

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
                REF_FREE(lHttpResponseChunk);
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
            if(SYSTEMUTIL_DLIST_IsFull(g_refHttpResponseList, &listFull) != SYSTEMUTIL_STATUS_OK)
            {
                REF_LOG_ERROR(("SYSTEMUTIL_DLIST_IsFull returns NOT_OK for HTTP response list"));
                goto ERR_FIRST_CHUNK_NOTHING;
            }

            if(listFull == true)
            {
                REF_LOG_ERROR(("HTTP response DList full, new addition not possible"));
                goto ERR_FIRST_CHUNK_NOTHING;
            }

            if(NULL == (lHttpResponseNode = (REF_HttpResponseNode_t *)REF_MALLOC(sizeof(REF_HttpResponseNode_t))) )
            {
                retStatus = REF_API_STATUS_MEMORY_UNAVAILABLE;
                REF_LOG_ERROR(("REF Memory allocation request failed"));
                goto ERR_FIRST_CHUNK_RESPONSE_NODE_MALLOC_FAILED;
            }

            if(REF_API_STATUS_OK != REF_HttpResponseChunkListCreate(&(lHttpResponseNode->chunkList)))
            {
                REF_LOG_ERROR(("Unable to create HTTP response chunk list"));
                goto ERR_FIRST_CHUNK_CHUNK_LIST_CREATE_FAILED;
            }

            lHttpResponseNode->httpSessionHdl = httpResponse->httpSessionHdl;
            lHttpResponseNode->totalResponseSize = 0U;

            /* allocate memory for the chunk node */
            if((lHttpResponseChunk = (REF_HttpResponseChunk_t *)REF_MALLOC(sizeof(REF_HttpResponseChunk_t))) == NULL)
            {
                retStatus = REF_API_STATUS_MEMORY_UNAVAILABLE;
                REF_LOG_ERROR(("REF memory allocation request failed"));
                goto ERR_FIRST_CHUNK_CHUNK_NODE_MALLOC_FAILED;
            }

            lHttpResponseChunk->bufferSize = httpResponse->bufferSize;
            lHttpResponseChunk->responseBuffer = httpResponse->responseBuffer;

            if(SYSTEMUTIL_DLIST_NodeCreate(&lChunkNode, refSysUtilCtx, lHttpResponseChunk) != SYSTEMUTIL_STATUS_OK)
            {
                REF_LOG_ERROR(("Unable to create HTTP response chunk node"));
                goto ERR_FIRST_CHUNK_CHUNK_NODE_CREATE_FAILED;
            }

            if(SYSTEMUTIL_DLIST_Append(lHttpResponseNode->chunkList, lChunkNode) != SYSTEMUTIL_STATUS_OK)
            {
                REF_LOG_ERROR(("Unable to append HTTP response chunk node"));
                goto ERR_FIRST_CHUNK_CHUNK_NODE_APPEND_FAILED;
            }

            /* Now we increment the total response size */
            /* This will come in handy when aggregating the chunks at the last */
            lHttpResponseNode->totalResponseSize += lHttpResponseChunk->bufferSize;

            if(SYSTEMUTIL_DLIST_NodeCreate(&lRespNode, refSysUtilCtx, lHttpResponseNode) != SYSTEMUTIL_STATUS_OK)
            {
                REF_LOG_ERROR(("Unable to create HTTP response node"));
                goto ERR_FIRST_CHUNK_RESPONSE_NODE_CREATE_FAILED;
            }

            if(SYSTEMUTIL_DLIST_Append(g_refHttpResponseList, lRespNode) != SYSTEMUTIL_STATUS_OK)
            {
                REF_LOG_ERROR(("Unable to append HTTP response node to DList"));
                goto ERR_FIRST_CHUNK_RESPONSE_NODE_APPEND_FAILED;
            }

            retStatus = REF_API_STATUS_OK;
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
                REF_FREE(lHttpResponseChunk);
                lHttpResponseChunk = NULL;
            }
        }
        ERR_FIRST_CHUNK_CHUNK_NODE_MALLOC_FAILED :
        {
            (void)REF_HttpResponseChunkListDestroy(lHttpResponseNode->chunkList);
        }
        ERR_FIRST_CHUNK_CHUNK_LIST_CREATE_FAILED:
        {
            if(NULL != lHttpResponseNode)
            {
                REF_FREE(lHttpResponseNode);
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

    REF_FN_EXIT(retStatus);
    return retStatus;
}


/** Incase of Evolution HTTP stack, REF wouldn't be knowing the size of HTTP
 * response at this stage. REF has to query HTTP module for the response size
 * and give the buffer based on size, for filling the response. Filling of buffer
 * happens in HTTP task context and after completion REF would be notified through
 * an event. In this function REF just stores the buffer pointer in linked-list
 * and contents of the buffer will be accessed only after Async callback notification.
 */
static SYSTEM_STATUS REF_AddEvolutionHttpResponse(REF_HttpResponse_t *httpResponse)
{
    SYSTEM_STATUS retStatus = REF_API_STATUS_FAILED;
    SYSTEM_STATUS httpStatus;
    uint32_t bufferSize = 0U;
    uint8_t *buffer = NULL;
    REF_HttpResponse_t newHttpResponse = {0};

    REF_FN_ENTRY("REF_AddEvolutionHttpResponse");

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
        buffer = (uint8_t *)REF_MALLOC(bufferSize);
        if(NULL != buffer)
        {
            newHttpResponse.httpSessionHdl = httpResponse->httpSessionHdl;
            newHttpResponse.bufferSize = bufferSize;
            newHttpResponse.responseBuffer = buffer;

            /* Step 3: Store the link to buffer in HTTP response linked-list */
            retStatus = REF_StoreResponse(&newHttpResponse);
        }
        else
        {
            REF_LOG_ERROR(("REF_MALLOC failed for response buffer allocation"));
            retStatus = REF_API_STATUS_MEMORY_UNAVAILABLE;
        }
    }
    else
    {
        REF_LOG_ERROR(("Unable to get content-length of HTTP response"));
    }

    /** Step 4: Tell HTTP, the buffer to use and its size and Ask HTTP to perform
     * the read into this buffer.
     *
     * CAUTION: This should be the last call in add http response. If we perform
     * any other operation that can lead to failure, free-ing up of HTTP buffers
     * becomes problem as HTTP-buffers would have been given to OFS for filling.
     */

    if(REF_API_STATUS_OK == retStatus)
    {
        httpStatus = HTTP_API_Setopt(httpResponse->httpSessionHdl,
                                     HTTP_API_OPT_BUFFERSIZE,
                                     buffer,
                                     bufferSize);

        if(HTTP_API_E_OK != httpStatus)
        {
            /** At this stage, buffer pointer was stored in http response linked-list
             * When add http response fails, a clean-up self event will be posted
             * to REF thread which will do the clean-up. At present we dont have
             * an API to delete the recently added node. So keeping it as it is.
             */
            //REF_FREE(lBuffer);
            REF_LOG_ERROR(("Error while reading data from HTTP module"));
            retStatus = REF_API_STATUS_FAILED;
        }
    }
    else
    {
        /* free-up the allocated buffer if any in error-case */
        if(NULL != buffer)
        {
            REF_FREE(buffer);
            buffer = NULL;
        }
    }

    REF_FN_EXIT(retStatus);
    return retStatus;
}


static SYSTEM_STATUS REF_AddLibCurlHttpResponse(REF_HttpResponse_t *httpResponse)
{
    SYSTEM_STATUS retStatus = REF_API_STATUS_FAILED;

    REF_FN_ENTRY("REF_AddLibCurlHttpResponse");

    /** Incase of Libcurl HTTP stack, buffer being passed to this function in
     * 'httpResponse' would already been filled in write callback REF_HttpWriteCB()
     * running under HTTP task context and this data can be directly stored.
     */
    retStatus = REF_StoreResponse(httpResponse);

    REF_FN_EXIT(retStatus);
    return retStatus;
}


static SYSTEM_STATUS REF_AddHttpResponse(REF_HttpResponse_t *httpResponse)
{
    SYSTEM_STATUS retStatus = REF_API_STATUS_FAILED;

    REF_FN_ENTRY("REF_AddHttpResponse");

    if((httpResponse->bufferSize < 0U) ||
       (NULL == httpResponse->responseBuffer))
    {
        retStatus = REF_AddEvolutionHttpResponse(httpResponse);
    }
    else
    {
        retStatus = REF_AddLibCurlHttpResponse(httpResponse);
    }

    REF_FN_EXIT(retStatus);
    return retStatus;
}


static SYSTEM_STATUS REF_AggregateResponseBuffer(REF_HttpResponseNode_t *httpResponseNode,
                                                  uint8_t **responseBuffer)
{
    SYSTEM_STATUS retStatus = REF_API_STATUS_FAILED;
    SYSTEMUTIL_DLIST_Count_t lNumNodes = 0U;
    SYSTEMUTIL_DLIST_ListNode_t lRespChunkNodeCurrent = NULL;
    SYSTEMUTIL_DLIST_ListNode_t lRespChunkNodeTemp = NULL;
    REF_HttpResponseChunk_t *lResponseChunk = NULL;
    uint32_t lOffset = 0U;

    REF_FN_ENTRY("REF_AggregateResponseBuffer");

    do
    {
        if(NULL == httpResponseNode)
        {
            retStatus = REF_API_STATUS_INVALID_PARAMETER;
            REF_LOG_ERROR(("Invalid parameter passed"));
            break;
        }

        REF_LOG_INFO(("total HTTP response size = %u bytes", httpResponseNode->totalResponseSize));
        if(0U == httpResponseNode->totalResponseSize)
        {
            retStatus = REF_API_STATUS_INVALID_PARAMETER;
            REF_LOG_ERROR(("Invalid HTTP response size"));
            break;
        }

        if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_DLIST_Count(httpResponseNode->chunkList, &lNumNodes))
        {
            REF_LOG_ERROR(("Unable to get number of chunks present in HTTP response node"));
            break;
        }

        /* If its not chunk encoding, it will always have a single node. */
        if(lNumNodes == 1U)
        {
            REF_LOG_INFO(("Single chunk node - no chunked-encoding"));

            /* Get the Only Node */
            if(NULL == (lRespChunkNodeCurrent=SYSTEMUTIL_DLIST_First(httpResponseNode->chunkList)) )
            {
                REF_LOG_ERROR(("Unable to get chunk-node from HTTP response node"));
                break;
            }

            /* Get the node that has the entire response */
            if(NULL == (lResponseChunk=(REF_HttpResponseChunk_t *)SYSTEMUTIL_DLIST_NodeGet(lRespChunkNodeCurrent)))
            {
                REF_LOG_ERROR(("Unable to get data present in chunk-node"));
                break;
            }
            /* Extra byte for the NULL character to be instered at the end */
            if(NULL == (*responseBuffer = REF_MALLOC(lResponseChunk->bufferSize + 1U)))
            {
                retStatus = REF_API_STATUS_MEMORY_UNAVAILABLE;
                REF_LOG_ERROR(("REF memory allocation request failed"));
                break;
            }

            memcpy((void *)*responseBuffer, lResponseChunk->responseBuffer, (size_t)lResponseChunk->bufferSize);
            (*responseBuffer)[lResponseChunk->bufferSize] = '\0';

            /* ULive01293336 */
            REF_FREE(lResponseChunk->responseBuffer);
            lResponseChunk->responseBuffer = NULL;

            retStatus = REF_API_STATUS_OK;
        }
        else    /* more than one node => Chunk Encoding */
        {
            REF_LOG_INFO(("Multiple chunk nodes - chunked-encoding"));

            /* First Get a big enough buffer to hold all the chunks and the extra NULL at the end */
            if((*responseBuffer = (uint8_t *)REF_MALLOC(httpResponseNode->totalResponseSize + 1U)) == NULL)
            {
                retStatus = REF_API_STATUS_MEMORY_UNAVAILABLE;
                REF_LOG_ERROR(("REF memory allocation request failed"));
            }
            else
            {
                retStatus = REF_API_STATUS_OK;

                /* Get the first Node */
                lRespChunkNodeCurrent = SYSTEMUTIL_DLIST_First(httpResponseNode->chunkList);

                /* If the first node is not NULL */
                if(lRespChunkNodeCurrent!= NULL)
                {
                    do
                    {
                        lResponseChunk = NULL;

                        /* Get the pointer to the first chunk */
                        if( NULL == (lResponseChunk=(REF_HttpResponseChunk_t *)SYSTEMUTIL_DLIST_NodeGet(lRespChunkNodeCurrent)))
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
                        REF_FREE(lResponseChunk->responseBuffer);
                        lResponseChunk->responseBuffer = NULL;

                    }while(NULL != lRespChunkNodeCurrent);  /* we've reached the last node */

                    /* If there is a mismatch between the offset and the totalResponse Size, it
                        means there was an error */
                    if(lOffset != httpResponseNode->totalResponseSize)
                    {
                        retStatus = REF_API_STATUS_FAILED;
                        REF_FREE(*responseBuffer);
                        *responseBuffer = NULL;
                        REF_LOG_ERROR(("Mismatch between the offset and the totalResponse size"));
                    }
                    else    /* Weve copied the exact number of bytes, add a null at the end */
                    {
                        (*responseBuffer)[lOffset] = '\0';
                        retStatus = REF_API_STATUS_OK;
                    }

                    break;  /* Break Out of outer do-while(0) */
                }
                else
                {
                    REF_LOG_ERROR(("Unable to get first chunk-node from HTTP response node"));
                }
            }
        }

    }while(0);

    REF_FN_EXIT(retStatus);
    return retStatus;
}


static SYSTEM_STATUS REF_GetHttpResponseBuffer(const HTTP_API_Handle_t *httpSessionHdl,
                                                uint8_t **responseBuffer)
{
    SYSTEM_STATUS status = REF_API_STATUS_FAILED;
    SYSTEMUTIL_DLIST_ListNode_t node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    REF_HttpResponseNode_t *lHttpResponseNode = NULL;

    REF_FN_ENTRY("REF_GetHttpResponseBuffer");

    node = SYSTEMUTIL_DLIST_Find(g_refHttpResponseList, httpSessionHdl, REF_ResponseListCompareHttpSessionHdl);
    if(SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE == node)
    {
        REF_LOG_ERROR(("Unable to get HTTP response node"));
    }
    else
    {
        lHttpResponseNode = (REF_HttpResponseNode_t *)SYSTEMUTIL_DLIST_NodeGet(node);
        if(NULL == lHttpResponseNode)
        {
            REF_LOG_ERROR(("SYSTEMUTIL_DLIST_NodeGet failed"));
        }
        else
        {
            status = REF_AggregateResponseBuffer(lHttpResponseNode, responseBuffer);
        }
    }

    REF_FN_EXIT(status);
    return status;
}


/* Find all chunk nodes, free their buffers and remove the nodes. Destroy the chunk data Link List */
static SYSTEM_STATUS REF_ResetHttpResponseNode(REF_HttpResponseNode_t *lResponseNode)
{
    SYSTEM_STATUS lStatus = REF_API_STATUS_FAILED;
    SYSTEMUTIL_DLIST_ListNode_t lRespChunkNodeCurrent = NULL;
    REF_HttpResponseChunk_t *lResponseChunk = NULL;
    uint32_t lnodeCount = 0U;

    SYSTEMUTIL_DLIST_Count(lResponseNode->chunkList, &lnodeCount);

    /* Start removing the nodes from the first */
    while((lnodeCount > 0U) && (SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_DLIST_RemoveFirst(lResponseNode->chunkList, &lRespChunkNodeCurrent)))
    {
        /* Get the chunk node pointer from the removed node */
        if((NULL == lRespChunkNodeCurrent)
           ||(NULL == (lResponseChunk=(REF_HttpResponseChunk_t *)SYSTEMUTIL_DLIST_NodeGet(lRespChunkNodeCurrent))) )
        {
            lStatus = REF_API_STATUS_OK;
            break;
        }

        /** We would have already freed this buffer in REF_AggregateResponseBuffer().
         * But as safe check, if not freed earlier trying to free the buffer here.
         */
        if(NULL != lResponseChunk->responseBuffer)
        {
            REF_FREE(lResponseChunk->responseBuffer);
            lResponseChunk->responseBuffer = NULL;
        }

        REF_FREE(lResponseChunk);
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
static SYSTEM_STATUS REF_DeleteHttpResponse(const HTTP_API_Handle_t *httpSessionHdl)
{
    SYSTEM_STATUS                   lStatus         = REF_API_STATUS_FAILED;
    SYSTEMUTIL_DLIST_ListNode_t     lNode           = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    REF_HttpResponseNode_t         *lHttpResponseNode  = NULL;
    bool                            lListEmpty      = false;

    REF_FN_ENTRY("REF_DeleteHttpResponse");

    if (SYSTEMUTIL_DLIST_IsEmpty(g_refHttpResponseList, &lListEmpty) != SYSTEMUTIL_STATUS_OK)
    {
        REF_LOG_ERROR(("SYSTEMUTIL_DLIST_IsEmpty failed"));
    }
    else
    {
        if (lListEmpty == true)
        {
            REF_LOG_INFO(("List is empty. Nothing to delete"));
            lStatus = REF_API_STATUS_OK;
        }
        else
        {
            if ((lNode = SYSTEMUTIL_DLIST_Find(g_refHttpResponseList, httpSessionHdl, REF_ResponseListCompareHttpSessionHdl))
                    == SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
            {
                REF_LOG_ERROR(("SYSTEMUTIL_DLIST_Find failed"));
            }
            else if ((lHttpResponseNode = (REF_HttpResponseNode_t *)SYSTEMUTIL_DLIST_NodeGet(lNode)) == NULL)
            {
                REF_LOG_ERROR(("SYSTEMUTIL_DLIST_NodeGet failed"));
            }
            else
            {
                (void)REF_ResetHttpResponseNode(lHttpResponseNode);

                REF_FREE(lHttpResponseNode);
                lHttpResponseNode = NULL;

                if (SYSTEMUTIL_DLIST_Remove(g_refHttpResponseList, lNode) != SYSTEMUTIL_STATUS_OK)
                {
                    REF_LOG_ERROR(("SYSTEMUTIL_DLIST_Remove failed"));
                }
                else if (SYSTEMUTIL_DLIST_NodeDestroy(lNode) != SYSTEMUTIL_STATUS_OK)
                {
                    REF_LOG_ERROR(("SYSTEMUTIL_DLIST_NodeDestroy failed"));
                }
                else
                {
                    REF_LOG_INFO(("HTTP response removed"));
                    lStatus = REF_API_STATUS_OK;
                }
            }
        }
    }

    REF_FN_EXIT(lStatus);
    return lStatus;
}

static int32_t REF_ResponseListCompareHttpSessionHdl(const void *node, const void * value)
{
    int32_t                 returnVal           = 1;
    REF_HttpResponseNode_t *lHttpResponseNode      = NULL;
    HTTP_API_Handle_t       *lHttpSessionHdl    = NULL;

    REF_FN_ENTRY("REF_ResponseListCompareHttpSessionHdl");

    lHttpResponseNode = ((REF_HttpResponseNode_t *)node);
    lHttpSessionHdl = (HTTP_API_Handle_t *)     value;

    if(lHttpResponseNode->httpSessionHdl == lHttpSessionHdl)
    {
        REF_LOG_INFO(("Matching http session: nodeHttpHdl = 0x%x, lHttpSessionHdl = 0x%x", lHttpResponseNode->httpSessionHdl, lHttpSessionHdl));
        returnVal = 0;
    }
    else
    {
        REF_LOG_INFO(("HttpSessionHdls not matching: nodeHttpHdl = 0x%x, lHttpSessionHdl = 0x%x", lHttpResponseNode->httpSessionHdl, lHttpSessionHdl));
    }

    REF_FN_EXIT(returnVal);
    return returnVal;
}


SYSTEM_STATUS REF_CancelDownload(HTTP_API_Handle_t *sessionHandle)
{
    SYSTEM_STATUS lStatus = REF_API_STATUS_FAILED;

    REF_FN_ENTRY("REF_CancelDownload");

    if (HTTP_API_ASYNC_CancelDownload(refHttpQueueHdl, sessionHandle) == HTTP_API_E_OK)
    {
        lStatus = REF_API_STATUS_OK;
    }
    else
    {
        REF_LOG_ERROR(("HTTP_API_ASYNC_CancelDownload failed"));
    }

    REF_FN_EXIT(lStatus);
    return lStatus;
}

void REF_GetHttpRequestMethod(REF_API_Retrieval_Type_t requestType,
                               REF_Http_Request_Method_t *httpRequestMethod)
{
    switch (requestType)
    {
        case REF_API_RETRIEVAL_TYPE_SERVICE_LIST:
        default:
            *httpRequestMethod = REF_HTTP_REQUEST_METHOD_GET;
            break;
    }
    return;
}

SYSTEM_STATUS REF_SendRequestToHttp(REF_Http_UserData_t       tUserData,
                                     HTTP_API_Handle_t          *httpSessionHdl,
                                     REF_Http_Request_Method_t requestMethod,
                                     uint8_t                     *url,
                                     SYSTEM_STATUS               *httpOutStatus,
                                     HTTP_API_Slist_t            *httpPrivHeaderList,
                                     ref_Client_Version         version)
{
    REF_Http_UserData_t *pUserData = NULL;
    SYSTEM_STATUS refIntStatus = REF_API_STATUS_FAILED;
    SYSTEM_STATUS httpStatus = HTTP_API_E_INTERNAL_ERROR;
    HTTP_API_Slist_t *tempPtr = NULL;

    REF_FN_ENTRY("REF_SendRequestToHttp");

    if(NULL != httpPrivHeaderList)
    {
        tempPtr = httpPrivHeaderList;
    }
    else if(NULL != g_refHttpHostHeader)
    {
        tempPtr = g_refHttpHostHeader;
    }
    if(requestMethod == REF_HTTP_REQUEST_METHOD_POST)
    {
        if(HTTP_API_SlistAppend(g_refHttpHostHeader,"Content-Type: application/json; charset=UTF-8") == NULL)
        {
            REF_LOG_ERROR(("HTTP_API_SlistAppend : Content-Type to header failed"));
        }
        else if(HTTP_API_SlistAppend(g_refHttpHostHeader,"Accept: application/json") == NULL)
        {
            REF_LOG_ERROR(("HTTP_API_SlistAppend : Accept: application/json to header failed"));
        }
        else if(HTTP_API_SlistAppend(g_refHttpHostHeader,"Accept-Charset: UTF-8") == NULL)
        {
            REF_LOG_ERROR(("HTTP_API_SlistAppend : Accept-Charset to header failed"));
        }
        else if(HTTP_API_Setopt(httpSessionHdl, HTTP_API_OPT_POST, 1L) != HTTP_API_E_OK)
        {
            REF_LOG_ERROR(("HTTP_API_Setopt:HTTP_API_OPT_POST failed"));
        }
        else if(HTTP_API_E_OK != HTTP_API_Setopt(httpSessionHdl, HTTP_API_OPT_HTTPHEADER, g_refHttpHostHeader))
        {
            REF_LOG_ERROR(("HTTP_API_Setopt: HTTP_API_OPT_HTTPHEADER failed"));
        }
        else
        {
            REF_LOG_ERROR(("Setopt successfully set for REF_HEP_HTTP_REQUEST_METHOD_POST"));
        }
    }
    else
    {
        if(HTTP_API_E_OK != HTTP_API_Setopt(httpSessionHdl, HTTP_API_OPT_HTTPHEADER, tempPtr))
        {
            REF_LOG_ERROR(("HTTP_API_Setopt: HTTP_API_OPT_HTTPHEADER failed"));
        }
    }

    if(HTTP_API_Setopt(httpSessionHdl, HTTP_API_OPT_URL, url) != HTTP_API_E_OK)
    {
        REF_LOG_ERROR(("HTTP_API_Setopt: HTTP_API_OPT_URL failed"));
    }
    else if (HTTP_API_Setopt(httpSessionHdl, HTTP_API_OPT_HTTP_VERSION, HTTP_API_VERSION_1_1) != HTTP_API_E_OK)
    {
        REF_LOG_ERROR(("HTTP_API_Setopt: HTTP_API_OPT_HTTP_VERSION failed"));
    }
    else if (HTTP_API_Setopt(httpSessionHdl, HTTP_API_OPT_TIMEOUT, g_refHttpResponseTimeout) != HTTP_API_E_OK)
    {
        REF_LOG_ERROR(("HTTP_API_Setopt: HTTP_API_OPT_TIMEOUT failed"));
    }
    else if (HTTP_API_Setopt(httpSessionHdl, HTTP_API_OPT_WRITEFUNCTION, REF_HttpWriteCB) != HTTP_API_E_OK)
    {
        REF_LOG_ERROR(("HTTP_API_Setopt: HTTP_API_OPT_WRITEFUNCTION failed"));
    }
    else if (HTTP_API_Setopt(httpSessionHdl, HTTP_API_OPT_WRITEDATA, httpSessionHdl) != HTTP_API_E_OK)
    {
        REF_LOG_ERROR(("HTTP_API_Setopt: HTTP_API_OPT_WRITEDATA failed"));
    }
    else
    {
        if( REF_CLIENT_VERSION_v1 == version )
        {
            if((pUserData = REF_MALLOC(sizeof(REF_Http_UserData_t))) == NULL)
            {
                refIntStatus = REF_API_STATUS_MEMORY_UNAVAILABLE;
                httpStatus = HTTP_API_E_OK; /* as only REF issue, and not HTTP issue */
                REF_LOG_ERROR(("pUserData = REF_MALLOC() failed"));
            }
            else
            {

                memcpy(pUserData, &tUserData, sizeof(REF_Http_UserData_t));

                httpStatus = HTTP_API_ASYNC_Perform(refHttpQueueHdl,
                                                    httpSessionHdl,
                                                    REF_HttpAsyncNotificationCBv1,
                                                    (void *)pUserData);
            }
        }
        else
        {
            httpStatus = HTTP_API_ASYNC_Perform(refHttpQueueHdl,
                                                httpSessionHdl,
                                                REF_HttpAsyncNotificationCBv2,
                                                (void *)tUserData.tUserData.tRequestHdl);
        }

        if(HTTP_API_E_OK != httpStatus)
        {
            REF_LOG_ERROR(("HTTP_API_ASYNC_Perform failed"));
        }
        else
        {
            REF_LOG_INFO(("Request successfully sent"));
            httpStatus = HTTP_API_E_OK;
            refIntStatus = REF_API_STATUS_OK;
        }
    }

    *httpOutStatus = httpStatus;

    REF_FN_EXIT(refIntStatus);
    return refIntStatus;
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
 * @retval REF_API_STATUS_OK - if able to read string succesfully
 * @retval REF_API_STATUS_FAILED - otherwise
 */
static SYSTEM_STATUS readStringFromCfgFile(uint8_t *cfgFileName,
                                           uint8_t *sectionName,
                                           uint8_t *keyword,
                                           uint32_t *bufLen,
                                           uint8_t *buffer)
{
    SYSTEMCONFIG_HANDLE cfgHndl = SYSTEMCONFIG_HANDLE_INVALID;
    SYSTEM_STATUS cfgStatus = SYSTEMCONFIG_STATUS_NOT_OK;
    SYSTEM_STATUS retStatus = REF_API_STATUS_FAILED;

    REF_FN_ENTRY("readStringFromCfgFile");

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
        REF_LOG_ERROR(("Unable to open %s config file", cfgFileName));
    }

    retStatus = ((SYSTEMCONFIG_STATUS_OK == cfgStatus) ? REF_API_STATUS_OK : REF_API_STATUS_FAILED);
    REF_FN_EXIT(retStatus);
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
 * value - location to read integer value into
 *
 * @retval REF_API_STATUS_OK - if able to read the value succesfully
 * @retval REF_API_STATUS_FAILED - otherwise
 */
static SYSTEM_STATUS readIntegerFromCfgFile(uint8_t *cfgFileName,
                                            uint8_t *sectionName,
                                            uint8_t *keyword,
                                            uint32_t *value)
{
    SYSTEMCONFIG_HANDLE cfgHndl = SYSTEMCONFIG_HANDLE_INVALID;
    SYSTEM_STATUS cfgStatus = SYSTEMCONFIG_STATUS_NOT_OK;
    SYSTEM_STATUS retStatus = REF_API_STATUS_FAILED;

    REF_FN_ENTRY("readIntegerFromCfgFile");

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
        REF_LOG_ERROR(("Unable to open %s config file", cfgFileName));
    }

    retStatus = ((SYSTEMCONFIG_STATUS_OK == cfgStatus) ? REF_API_STATUS_OK : REF_API_STATUS_FAILED);
    REF_FN_EXIT(retStatus);
    return retStatus;
}

/*!
 * @brief
 * This function reads default HTTP timeout value (from cfg file) to be applied
 * to all REF queries. Value is read into g_refHttpResponseTimeout global variable
 * and is set with HTTP component using HTTP_API_SetOpt while performing request.
 *
 * @param[in]
 * None
 *
 * @param[out]
 * None
 *
 * @retval REF_API_STATUS_OK - if able to read timeout value succesfully
 * @retval REF_API_STATUS_FAILED - otherwise
 *
 * NOTE: This value is meant to override default timeout of HTTP queries.
 * REF_MAX_HTTP_RESPONSE_TIMEOUT is used as timeout in absence of cfg entry
 */
static SYSTEM_STATUS REF_GetHttpTimeoutValue(void)
{
    SYSTEM_STATUS retStatus = REF_API_STATUS_OK;
    uint32_t timeOut = 0U; /* In seconds */
    SYSTEMCONFIG_HANDLE     configHandle = SYSTEMCONFIG_HANDLE_INVALID;

    REF_FN_ENTRY("REF_GetHttpTimeoutValue");

    if (SYSTEMCONFIG_OpenFile(REF_CONFIG_FILENAME, &configHandle) != SYSTEMCONFIG_STATUS_OK)
    {
        REF_LOG_FATAL(("Cannot open config file"));
    }
    else if (SYSTEMCONFIG_GetIntegerValue(configHandle, "REF_RESPONSE",
            "REF_HTTP_RESPONSE_TIMEOUT", &timeOut) != SYSTEMCONFIG_STATUS_OK)
    {
        REF_LOG_FATAL(("Cannot read timeout value"));
    }
    else if (SYSTEMCONFIG_CloseFile(configHandle) != SYSTEMCONFIG_STATUS_OK)
    {
        REF_LOG_FATAL(("Cannot close config file"));
    }
    else
    {
        g_refHttpResponseTimeout = ((timeOut <= 0) ? REF_MAX_HTTP_RESPONSE_TIMEOUT : timeOut);
        REF_LOG_INFO(("HTTP response timeout read from cfg = %d secs", g_refHttpResponseTimeout));
    }

    REF_FN_EXIT(retStatus);
    return retStatus;
}

SYSTEM_STATUS REF_GenerateRequestURL(char *query, REF_API_Retrieval_Type_t requestType, uint8_t **pUrl)
{
    SYSTEM_STATUS              retStatus = REF_API_STATUS_OK;
    uint8_t *bufferPtr = NULL;
    uint32_t buffLen = 0U;

    REF_FN_ENTRY("REF_GenerateRequestURL");

    bufferPtr = (uint8_t *)REF_MALLOC(REF_SERVER_CONFIG_STR_LEN_MAX);
    if(NULL != bufferPtr)
    {
        buffLen = REF_SERVER_CONFIG_STR_LEN_MAX;
        memset((void *)bufferPtr, 0x0, REF_SERVER_CONFIG_STR_LEN_MAX);
        /* Reading server scheme from config file */
        retStatus= readStringFromCfgFile((uint8_t *)REF_CONFIG_FILENAME,
                                         (uint8_t *)REF_SERVER_SECTION_NAME,
                                         (uint8_t *)REF_SERVER_SCHEME,
                                         &buffLen,
                                         bufferPtr);

        if(REF_API_STATUS_OK == retStatus)
        {
            strncpy((char *)*pUrl, (const char *)bufferPtr, (size_t)buffLen);
        }
        else
        {
            REF_LOG_WARN(("Unable to read %s entry from cfg file", REF_SERVER_SCHEME));
        }

        buffLen = REF_SERVER_CONFIG_STR_LEN_MAX;
        memset((void *)bufferPtr, 0x0, REF_SERVER_CONFIG_STR_LEN_MAX);
        /* Reading server name(IP) from config file */
        retStatus= readStringFromCfgFile((uint8_t *)REF_CONFIG_FILENAME,
                                         (uint8_t *)REF_SERVER_SECTION_NAME,
                                         (uint8_t *)REF_SERVER_NAME,
                                         &buffLen,
                                         bufferPtr);

        if(REF_API_STATUS_OK == retStatus)
        {
            strncat((char *)*pUrl, (const char *)bufferPtr, (size_t)buffLen);
            strncat((char *)*pUrl, ":", 1);
        }
        else
        {
            REF_LOG_WARN(("Unable to read %s entry from cfg file", REF_SERVER_NAME));
        }

        buffLen = REF_SERVER_CONFIG_STR_LEN_MAX;
        memset((void *)bufferPtr, 0x0, REF_SERVER_CONFIG_STR_LEN_MAX);
        /* Reading server port number from config file */
        retStatus= readStringFromCfgFile((uint8_t *)REF_CONFIG_FILENAME,
                                         (uint8_t *)REF_SERVER_SECTION_NAME,
                                         (uint8_t *)REF_SERVER_PORTNUM,
                                         &buffLen,
                                         bufferPtr);

        if(REF_API_STATUS_OK == retStatus)
        {
            strncat((char *)*pUrl, (const char *)bufferPtr, (size_t)buffLen);
        }
        else
        {
            REF_LOG_WARN(("Unable to read %s entry from cfg file", REF_SERVER_PORTNUM));
        }

        switch(requestType)
        {
            case REF_API_RETRIEVAL_TYPE_SERVICE_LIST:
                strncat((char *)*pUrl, REF_REQUEST_CHANNELS_LIST_STR, REF_REQUEST_CHANNELS_LIST_STR_LEN);

                if (NULL != query)
                {
                    /* TODO : Append query string if any */
                }
                REF_LOG_INFO(("Len = %d pReqURL = %s", strlen(*pUrl), *pUrl));
                break;

            default:
                REF_LOG_ERROR(("REF Request type is Invalid !!"));
                retStatus = REF_API_STATUS_FAILED;
                break;
        }
        REF_FREE(bufferPtr);
        bufferPtr = NULL;

    }
    else
    {
        REF_LOG_ERROR(("REF memory allocation request failed"));
        retStatus = REF_API_STATUS_MEMORY_UNAVAILABLE;
    }

    REF_FN_EXIT(retStatus);
    return retStatus;
}

#endif /* IP_REF_SI_CLIENT */

