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
*  File Name         : ppsc_int.h
*  Author            : Abhijit Pal
*  Originated        :
*
*  Description       : Contains the declarations of functions for internal
*                      working of PPS client
*
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/

#define PPSC_CONFIG_FILE                "ppsc.cfg"      /* Configuration file of PPSC */

#define PPSC_INT_STATUS_OK              (0)             /* Internal status of PPSC for OK */
#define PPSC_INT_STATUS_NOT_OK          (1)             /* Internal status of PPSC for NOT OK */

#define RESPONSE_HEADER_DELIMITER       "\n"            /* Delimiter of Response header */
#define RESPONSE_BODY_DELIMITER         NULL            /* Delimiter of Response body */
#define LOCATION_HEADER_NAME            "Location:"     /* String name of location header */

#define HTTP_REQUEST_URL_MAX_LEN        (1024)          /* Maximum length of HTTP request URL */
#define PPSC_MAX_SOURCE_TYPE_LEN        (32)            /* Maximum length of Source type string */

extern DIAG_LOG_uiSegmentId_t g_ppsc_diag_segId;

#define PPSC_FN_ENTRY(x)     DIAG_DECLARE_FUNCTION(x); \
                              DIAG_LOG_FN_ENTRY(g_ppsc_diag_segId);

#define PPSC_FN_EXIT(value)  DIAG_LOG_FN_EXIT(g_ppsc_diag_segId, value);
#define PPSC_DBG_PARAMS(msg)  DIAG_LOG_PARAMS(g_ppsc_diag_segId, msg);
#define PPSC_DBG_RETURN(msg)  DIAG_LOG_RETURN(g_ppsc_diag_segId, msg);
#define PPSC_DBG_INFO(msg)    DIAG_LOG_INFO(g_ppsc_diag_segId, msg);
#define PPSC_DBG_EVENT(msg)   DIAG_LOG_EVENT(g_ppsc_diag_segId, msg);
#define PPSC_DBG_WARN(msg)    DIAG_LOG_WARN(g_ppsc_diag_segId, msg);
#define PPSC_DBG_ERROR(msg)   DIAG_LOG_ERROR(g_ppsc_diag_segId, msg);
#define PPSC_DBG_FATAL(msg)   DIAG_LOG_FATAL(g_ppsc_diag_segId, msg);

#ifndef _DO_NOT_USE_MEMMAN_
extern MEMMAN_API_MemoryPoolHandle *g_ppsc_memory_pool;

#define PPSC_MALLOC(size)           MEMMAN_API_AllocStaticP(g_ppsc_memory_pool, size)

#define PPSC_FREE(ptr)              MEMMAN_API_FreeStaticP(g_ppsc_memory_pool, (ptr))

#define PPSC_REALLOC(ptr, newsize)  MEMMAN_API_ReallocStaticP(g_ppsc_memory_pool, (ptr), (newsize))
#else
#define PPSC_MALLOC(size)           malloc(size)
#define PPSC_FREE(ptr)              free(ptr)
#endif

#define CHECK_SYSTEM_STATUS_AND_UPDATE_LEVEL(status,init_level,level_value)    \
if(SYSTEM_STATUS_IS_OK(status))                                                \
    (init_level = level_value);                                                \
else                                                                           \
    break;                                                                     \

/* Internal status of PPSC */
typedef uint32_t PPSC_INT_STATUS;

/* States of PPSC request */
typedef enum _ppsc_request_state
{
    PPSC_REQUEST_STATE_IDLE,                /* PPSC Request state representing request is created. */
    PPSC_REQUEST_STATE_IN_PROGRESS,         /* PPSC Request state representing request processing is in progress. */
    PPSC_REQUEST_STATE_AWAITING_RESP,       /* PPSC Request state for awaiting PPS response. */
    PPSC_REQUEST_STATE_RESP_RECVD,          /* PPSC Request state for partly/fully received PPS response. */
    PPSC_REQUEST_STATE_PROCESSED,           /* PPSC Request state for processed response. */
    PPSC_REQUEST_STATE_CANCELLED,           /* PPSC Request state for cancelled request. */
    PPSC_REQUEST_STATE_FAILED,              /* PPSC Request state for failed perform request. */
    PPSC_REQUEST_STATE_AWAITING_CANCEL,     /* PPSC Request state for awaiting cancel download. */
                                            /* This state is set when PPSC request state is awaiting
                                               response and PPSC_CancelRequest() is called. */
    PPSC_REQUEST_STATE_AWAITING_DESTROY     /* PPSC Request state for awaiting destroy */
                                            /* This state is set when PPSC request state is awaiting
                                               response and PPSC_DestroyRequest() is called. */
}PPSC_REQUEST_STATE;

/* Internal Query Planner request */
typedef struct _ppsc_int_query_planner_request
{
    PPSC_API_QUERY_PLANNER_MODE       query_mode;           /* Query mode of PPSC planner request. */
    uint32_t                          num_query_params;     /* Number of query request params. */
    PPSC_API_REQUEST_PARAM            *query_params;        /* list of query request params. */
    PPSC_API_LIST_SORT_PARAM          sort_param;           /* list of PPSC query sort params. */
} PPSC_INT_QUERY_PLANNER_REQUEST;

/* This struture will be used to configure the internal request parameters. */
typedef struct _ppsc_int_request_parameters
{
    PPSC_API_REQUEST_TYPE  request_type;                         /* PPSC request type. */
    union
    {
        PPSC_API_BOOKING_REQUEST                *booking_request;
        PPSC_API_UPDATE_REQUEST                 *update_request;
        PPSC_API_DELETE_REQUEST                 *delete_request;
        PPSC_INT_QUERY_PLANNER_REQUEST          *query_planner_request;
        PPSC_API_PERSONAL_CATALOG_ITEM_REQUEST  *personal_catalog_item_request;
        PPSC_API_GET_PVR_REQUEST                *get_pvr_request;
    } request;                                                   /* request information for PPSC request type. */
} PPSC_INT_REQUEST_PARAMETERS;

/* Request node of PPSC request. */
typedef struct PPSC_REQUEST_NODE
{
    PPSC_API_REQUEST_HANDLE      request_handle;            /* Handle of PPSC request. */
    HTTP_API_Handle_t            *http_session_handle;      /* HTTP session handle associated with PPSC request. */
    PPSC_API_RESPONSE_LISTENER   client_res_cb;             /* Client response callback handler for PPS response. */
    PPSC_TAG                     client_user_tag;           /* Client user tag identifying specific PPSC request. */
    PPSC_INT_REQUEST_PARAMETERS  req_params;                /* Internal request parameters of PPSC request. */
    uint8_t                      *request_body;             /* Request body for certain HTTP request methods like PUT. */
    PPSC_REQUEST_STATE           req_state;                 /* State of PPSC request. */
    bool                         body_read_complete;        /* Flag indicating status of PPSC request body reading. */
}PPS_CLIENT_REQUEST_NODE;

/* PPSC Config File Generic information */
typedef struct _ppsc_config_file_info
{
    uint8_t                     source_type[PPSC_MAX_SOURCE_TYPE_LEN];   /* Source type string to be used as HTTP header value. */
    HTTP_API_SECURITY_MODE_t    security_mode;                           /* Security mode to be set as HTTP option. */
}PPSC_CONFIG_FILE_INFO;

int32_t PPSC_MatchResponseWithRequestNode(const void *node,const void *value);

PPSC_INT_STATUS PPSC_SetRequestState(PPS_CLIENT_REQUEST_NODE *request_node,PPSC_REQUEST_STATE req_state);

PPSC_REQUEST_STATE PPSC_GetRequestState(PPS_CLIENT_REQUEST_NODE *request_node);

PPSC_INT_STATUS PPSC_AddRequest(PPSC_API_REQUEST_TYPE req_type,PPSC_API_REQUEST_HANDLE *request_handle);

void PPSC_FreeBookingRequest(PPSC_API_BOOKING_REQUEST *booking_request);

void PPSC_FreeUpdateRequestData(PPSC_API_UPDATE_REQUEST *update_request);

void PPSC_FreeDeleteRequestData(PPSC_API_DELETE_REQUEST *delete_request);

void PPSC_FreeRequestParams(PPSC_API_REQUEST_PARAM *req_params,
                            uint32_t                num_params);

void PPSC_FreeQueryPlannerRequestData(PPSC_INT_QUERY_PLANNER_REQUEST *query_planner_request);

void PPSC_FreePersonalCatalogItemRequestData(PPSC_API_PERSONAL_CATALOG_ITEM_REQUEST *personal_planner_item_request);

void PPSC_FreeGetPVRRequestData(PPSC_API_GET_PVR_REQUEST *get_pvr_request);

SYSTEMUTIL_DLIST_ListNode_t IsValidRequestHandle(PPSC_API_REQUEST_HANDLE request_handle);

void PPSC_RequestMutexLock(void);

void PPSC_RequestMutexUnlock(void);

PPSC_INT_STATUS PPSC_GenerateRequestURL(char *req_url,uint32_t *p_url_len,PPSC_INT_REQUEST_PARAMETERS req_params);

void FreeHeaderList(void);

uint32_t PPSC_GetUniqueHandle(void);

PPSC_INT_STATUS PPSC_RemoveRequestAndFreeRequestNode(PPS_CLIENT_REQUEST_NODE *request_node);

PPSC_INT_STATUS PPSC_ConvertHttpErrorCodeToPPSCErrorStatus(
                                                uint8_t                  *code_str,
                                                PPSC_API_ERROR_STATUS    *error_status);

