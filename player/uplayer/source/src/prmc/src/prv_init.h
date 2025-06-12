/*****************************************************************************
*  Copyright (c) 2013  : CISCO Systems
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name      :
*  Task/Module Name  : PRV
*  File Name                : prv_int.h
*  Author                     : Amit Katyal
*  Originated                : 12/02/2015
*
*  Description       : Prototypes of PRV internal interfaces.
*
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
#ifndef _PRV_INT_H_
#define _PRV_INT_H_


extern MEMMAN_API_MemoryPoolHandle *g_prv_memory_pool;
extern DIAG_LOG_uiSegmentId_t       g_prv_diag_segId;

#define PRV_FN_ENTRY(x)      DIAG_DECLARE_FUNCTION((char*)x);            \
                              DIAG_LOG_FN_ENTRY(g_prv_diag_segId);

#if 0
//#define PRV_FN_ENTRY(msg)     do{printf("\n%s:%s:%d[ENTRY]:  ",__FILE__, __FUNCTION__, __LINE__); printf msg; printf("\n");}while(0)
#define PRV_FN_EXIT(value)      do{printf("\n%s:%s:%d[EXIT]:  %d",__FILE__, __FUNCTION__, __LINE__,value); printf("\n");}while(0)
#define PRV_DBG_PARAMS(msg)     do{printf("\n%s:%s:%d[PARAMS]: ",__FILE__, __FUNCTION__, __LINE__); printf msg; printf("\n");}while(0)
#define PRV_DBG_RETURN(msg)     do{printf("\n%s:%s:%d[RETURN]: ",__FILE__, __FUNCTION__, __LINE__); printf msg; printf("\n");}while(0)
#define PRV_DBG_INFO(msg)       do{printf("\n%s:%s:%d[INFO]:   ",__FILE__, __FUNCTION__, __LINE__); printf msg; printf("\n");}while(0)
#define PRV_DBG_EVENT(msg)      do{printf("\n%s:%s:%d[EVENT]:  ",__FILE__, __FUNCTION__, __LINE__); printf msg; printf("\n");}while(0)
#define PRV_DBG_WARN(msg)       do{printf("\n%s:%s:%d[WARN]:   ",__FILE__, __FUNCTION__, __LINE__); printf msg; printf("\n");}while(0)
#define PRV_DBG_ERROR(msg)      do{printf("\n%s:%s:%d[ERROR]:  ",__FILE__, __FUNCTION__, __LINE__); printf msg; printf("\n");}while(0)
#define PRV_DBG_FATAL(msg)      do{printf("\n%s:%s:%d[FATAL]:  ",__FILE__, __FUNCTION__, __LINE__); printf msg; printf("\n");}while(0)


#else

#define PRV_FN_ENTRY(x)      DIAG_DECLARE_FUNCTION((char*)x);DIAG_LOG_FN_ENTRY(g_prv_diag_segId);
#define PRV_FN_EXIT(value)   DIAG_LOG_FN_EXIT(g_prv_diag_segId, value);
#define PRV_DBG_PARAMS(msg)  DIAG_LOG_PARAMS(g_prv_diag_segId, msg);
#define PRV_DBG_RETURN(msg)  DIAG_LOG_RETURN(g_prv_diag_segId, msg);
#define PRV_DBG_INFO(msg)    DIAG_LOG_INFO(g_prv_diag_segId, msg);
#define PRV_DBG_EVENT(msg)   DIAG_LOG_EVENT(g_prv_diag_segId, msg);
#define PRV_DBG_WARN(msg)    DIAG_LOG_WARN(g_prv_diag_segId, msg);
#define PRV_DBG_ERROR(msg)   DIAG_LOG_ERROR(g_prv_diag_segId, msg);
#define PRV_DBG_FATAL(msg)   DIAG_LOG_FATAL(g_prv_diag_segId, msg);

#endif

#define PRV_LOCK_MUTEX(x)                                \
if( SYSTEMUTIL_THR_MutexLock(x) != SYSTEMUTIL_STATUS_OK ) \
{                                                         \
    PRV_DBG_INFO(("Mutex Lock Failed"));                 \
}

#define PRV_UNLOCK_MUTEX(x)                                \
if( SYSTEMUTIL_THR_MutexUnlock(x) != SYSTEMUTIL_STATUS_OK ) \
{                                                           \
    PRV_DBG_INFO(("Mutex Unlock Failed"));                 \
}

#define PRV_MALLOC(size)           PRV_MEM_POOL_AllocateMemory(size)
#define PRV_FREE(ptr)              PRV_MEM_POOL_FreeMemory(ptr)
#define PRV_REALLOC(ptr, newsize)  MEMMAN_API_ReallocStaticP(g_prv_memory_pool, (ptr), (newsize))
#ifdef ENABLE_ABR_SESSION_MANAGEMENT
#define PRV_CONFIG_FILE                   ("prmc.cfg")
#else
#define PRV_CONFIG_FILE                   ("mdrm.cfg")
#define PRV_SYSTEMCOMMON_CONFIG_FILENAME  ("systemcommon.cfg")
#define PRV_SYSTEMCOMMON_HTTPS_SSL_OPTIONS_SECTION          ("HTTPS_SSL_OPTIONS")

#define PRV_SYSTEMCOMMON_HTTPS_SSL_CA_INFO_KEY              ("HTTPS_SSL_CA_INFO")
#define PRV_SYSTEMCOMMON_HTTPS_SSL_CIPHER_LIST_KEY          ("HTTPS_SSL_CIPHER_LIST")

#define PRV_HTTPS_SSL_CA_INFO_LENGTH           (128)
#define PRV_HTTPS_SSL_CIPHER_LIST_LENGTH       (128)

#endif
#define MAX_ROOT_REQUEST_URI_LENGTH        (256)
#define MAX_REQUEST_URI_LENGTH             (5120)

typedef uint32_t PRV_REQUEST_HANDLE;
typedef uint32_t PRV_USER_TAG;

#ifdef ENABLE_ABR_SESSION_MANAGEMENT
#define PRV_REQUEST_TYPE PRMC_API_REQUEST_TYPE
#define PRV_RESPONSE_CALLBACK PRMC_API_RESPONSE_CALLBACK
#define PRV_CONFIG_INFO PRMC_API_CONFIG_INFO
#else
#define PRV_REQUEST_TYPE MDRM_API_REQUEST_TYPE
#define PRV_RESPONSE_CALLBACK MDRM_API_RESPONSE_CALLBACK
#define PRV_CONFIG_INFO MDRM_API_CONFIG_INFO
#endif

typedef enum _prv_status
{
    PRV_STATUS_OK,
    PRV_STATUS_NOT_OK
} PRV_STATUS;

typedef struct _prv_server_config
{
    uint32_t    no_of_retry;
    uint32_t    time_out;
    uint8_t*    server_url;
    uint8_t*    additional_info;
    uint8_t*    house_hold_id;
} PRV_SERVER_CONFIG;

typedef enum _prv_init_state
{
    PRV_INIT_STATE_UNINITIALIZED,
    PRV_INIT_STATE_DIAG_INITIALZED,
    PRV_INIT_STATE_CONFIG_INITIALZED,
    PRV_INIT_STATE_MEMMAN_INITIALZED,
    PRV_INIT_STATE_QUEUE_INITIALZED,
    PRV_INIT_STATE_CONTEXT_INITIALZED,
    PRV_INIT_STATE_DLIST_INITIALZED,
    PRV_INIT_STATE_REQUEST_LIST_INITIALZED,
    PRV_INIT_STATE_INITIALIZATION_DONE
} PRV_INIT_STATE;

//Http request methods
typedef enum _prv_http_request_methood
{
    PRV_HTTP_REQUEST_METHOD_START,
    PRV_HTTP_REQUEST_METHOD_GET,
    PRV_HTTP_REQUEST_METHOD_POST,
    PRV_HTTP_REQUEST_METHOD_PUT,
    PRV_HTTP_REQUEST_METHOD_DELETE,
    PRV_HTTP_REQUEST_METHOD_INVALID,
    PRV_HTTP_REQUEST_METHOD_END
}PRV_HTTP_REQUEST_METHOD;

typedef enum _prv_request_state
{
    PRV_REQUEST_STATE_START,
    PRV_REQUEST_STATE_IDLE,                /* State after creating the request node */
    PRV_REQUEST_STATE_IN_PROGRESS,         /* State after copying the params to request node and before posting the event to PRV task */
    PRV_REQUEST_STATE_AWAITING_RESPONSE,   /* State before forwarding the  request to the PRM server - check whether we can transition to this state */
    PRV_REQUEST_STATE_RESPONSE_RECVD,      /* State after receiving the response */
    PRV_REQUEST_STATE_RESPONSE_PROCESSED,  /* State after processing and notifying the response to the client */
    PRV_REQUEST_STATE_DESTROYED,           /* State after destroying the request */
    PRV_REQUEST_STATE_END,
} PRV_REQUEST_STATE;

typedef enum _prv_node_search_type
{
    PRV_NODE_SEARCH_TYPE_START,
    PRV_NODE_SEARCH_TYPE_HTTP_SESSION_HANDLE,
    PRV_NODE_SEARCH_TYPE_CLIENT_REQ_HANDLE,
    PRV_NODE_SEARCH_TYPE_END
} PRV_NODE_SEARCH_TYPE;

// http headers "headername: headerVal" to define all genric headers in http request
typedef struct _prv_http_header
{
    uint32_t http_header_len;       /*! \brief  http header length */
    char    *http_header;           /*! \brief  http header */
}PRV_HTTP_HEADER_INFO;


typedef struct _prv_request_node    /* node to be removed from the list in destory request handling */
{
    /* Rquest Params */
    char request_uri[MAX_REQUEST_URI_LENGTH];
    PRV_REQUEST_TYPE       request_type;
    PRV_REQUEST_STATE      request_state;
    PRV_USER_TAG           user_tag;
    PRV_REQUEST_HANDLE     request_handle;
    PRV_RESPONSE_CALLBACK  response_callback;
    PRV_HTTP_REQUEST_METHOD request_method;
    HTTP_API_Slist_t        *http_headers_list;         /*http wraper list of http headers*/
    MRDRM_API_DRM_CONTENT_SOURCE_TYPE content_source;   /*synamedia or 3rd party source*/
    PRV_HTTP_HEADER_INFO    *header_list;               /*List of request http headers*/
    char                    *json_request_body;         /* memory to be freed in destroy request handling */
    /* http and Response params */
    SYSTEMUTIL_DLIST_List_t     response_body_chunkList;   /* memory to be freed in destroy request handling */
    SYSTEMUTIL_DLIST_List_t     response_header_chunkList; /* memory to be freed in destroy request handling */
    HTTP_API_Handle_t          *http_session_handle;       /* destory http session during download complete */
    uint32_t                    response_body_total_size;
    uint32_t                    response_header_total_size;
    uint32_t                    no_of_headers;              /*Total no of request headers*/
} PRV_REQUEST_NODE;

SYSTEM_STATUS     PRV_MEM_POOL_FreeMemory(void *prv_alloc_ptr);
PRV_STATUS        PRV_Term(PRV_INIT_STATE init_state);
PRV_STATUS        PRV_PostEvent(PL_PRV_TASK_MSG *msg);
PRV_STATUS        PRV_StoreServerConfiguration(PRV_CONFIG_INFO *src_config_info);
PRV_STATUS        PRV_HandleStateTransition(PRV_REQUEST_NODE *request_node, PRV_REQUEST_STATE new_state);
PRV_STATUS        PRV_ResetRequestNode(SYSTEMUTIL_DLIST_ListNode_t node);
PRV_STATUS        PRV_SearchRequestNode(PRV_NODE_SEARCH_TYPE search_type, const void* key, SYSTEMUTIL_DLIST_ListNode_t *node);
PRV_INIT_STATE    PRV_GetInitState(void);
PRV_REQUEST_STATE PRV_GetRequestState(PRV_REQUEST_NODE *request_node);
void              PRV_Init(void);
void              *PRV_MEM_POOL_AllocateMemory(uint32_t size_to_allocate);
void              PRV_GetRootRequestURI(char *root_uri);
bool              PRV_IsServerParamsConfigured(void);

#ifdef PRV_MEMORY_LEAK_ANALYSIS
void PRV_AnalyzeMemoryLeak(void);
#endif

#endif /* _PRV_INT_H_ */

