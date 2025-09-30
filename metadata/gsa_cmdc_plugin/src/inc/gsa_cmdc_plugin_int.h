/*****************************************************************************
*  Copyright (c) 2011  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name              : GSA CMDC Plugin
*  Task/Module Name          : Internal prototypes
*  File Name                 :
*  Author                    : Dilip Kumar
*  Originated                :
*
*  Description               :
*
*                      :
******************************************************************************
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
#ifndef _GSA_CMDC_PLUGIN_INT_H_
#define _GSA_CMDC_PLUGIN_INT_H_

#include "cmdc_api.h"
#include "cmdc_api_pb.h"

#define GCPL_DBG_ENTER(x)     DIAG_DECLARE_FUNCTION(x); DIAG_LOG_FN_ENTRY(g_gsa_cmdc_plugin_diagsegId)
#define GCPL_DBG_EXIT(value)  DIAG_LOG_FN_EXIT(g_gsa_cmdc_plugin_diagsegId, value);
#define GCPL_DBG_PARAMS(msg)  DIAG_LOG_PARAMS(g_gsa_cmdc_plugin_diagsegId, msg);
#define GCPL_DBG_RETURN(msg)  DIAG_LOG_RETURN(g_gsa_cmdc_plugin_diagsegId, msg);
#define GCPL_DBG_INFO(msg)    DIAG_LOG_INFO(g_gsa_cmdc_plugin_diagsegId, msg);
#define GCPL_DBG_EVENT(msg)   DIAG_LOG_EVENT(g_gsa_cmdc_plugin_diagsegId, msg);
#define GCPL_DBG_WARN(msg)    DIAG_LOG_WARN(g_gsa_cmdc_plugin_diagsegId, msg);
#define GCPL_DBG_ERROR(msg)   DIAG_LOG_ERROR(g_gsa_cmdc_plugin_diagsegId, msg);
#define GCPL_DBG_FATAL(msg)   DIAG_LOG_FATAL(g_gsa_cmdc_plugin_diagsegId, msg);

#define GSA_CMDC_PLUGIN_IF_ID  (1U)

#define GSA_CMDC_PLUGIN_EV_NEW_WORK            (1U)
#define GSA_CMDC_PLUGIN_EV_STOP_THREAD         (2U)
#define GSA_CMDC_PLUGIN_MAX_LABELLED_SUGGESTIONS      (3U)    /* Max supprted properties for labelled suggestion */

#define GSA_CMDC_PLUGIN_RELEVANCY_SCORE        (10U)
#define GSA_CMDC_PLUGIN_POPULARITY_RATING      (1U)
#define GSA_CMDC_PLUGIN_MAX_REQUIRED_RESULTS   (30U)
/** At present maximum number of recommendations is macro.
 * If this needs to be project configurable, then
 * this value can be read from cfg file.
 */
#define GSA_CMDC_PLUGIN_MAX_RECOMMENDATIONS    (40U)


#define GSA_CMDC_PLUGIN_MILLISEC_PER_SECOND    (1000U)
#define GSA_CMDC_PLUGIN_NANO_SEC_PER_MILLISEC  (1000000U)
#define GSA_CMDC_PLUGIN_NANO_SEC_PER_MICROSEC  (1000U)

#define GSA_CMDC_PLUGIN_STRING                    "GSA_CMDC_PLUGIN"
#define GSA_CMDC_PLUGIN_INVALID_HANDLE            (0U)
#define GSA_CMDC_PLUGIN_MAX_AUTOCOMPLETE_SESSIONS (GSA_MAX_AUTOCOMPLETE_SESSIONS)
#define GSA_CMDC_PLUGIN_MAX_SEARCH_SESSIONS       (GSA_MAX_SEARCH_SESSIONS)
#define GSA_CMDC_PLUGIN_MAX_QUERY_SESSIONS        (GSA_MAX_QUERY_SESSIONS)
#define GSA_CMDC_PLUGIN_MAX_SUPPORTED_SOURCES     (4U)    /* CMDC Plugin supports SI, VOD, PVR and Group sources */
#define GSA_CMDC_PLUGIN_MAX_SYSLOC_STRING_SIZE    (128U)
#define GSA_CMDC_PLUGIN_INVALID_NUM_INDENTIFIERS  (0U)
#define GSA_CMDC_PLUGIN_INVALID_NUM_CLASSIFICATION_KEYS    (0U)
#define GSA_CMDC_PLUGIN_INVALID_NUM_SERVICE_ID    (0U)

#define GSA_CMDC_PLUGIN_MAX_GENRE_OR_SUBGENRE_STR_LEN   (17U) /* Max value is defined taking into consideration in futute of
                                                                 16 chars for genre/subgenre including string terminator */

#define GSA_CMDC_PLUGIN_MAX_GENRE_SUBGENRE_STR_LEN  (34U) /* Max value is defined taking into consideration in futute of
                                                             16 chars for genre and other 16 chars for subgenre with
                                                             separator char and string terminator */

#define GSA_CMDC_PLUGIN_INVALID_CONTENT_INSTANCE_TYPE_MASK   (0U)

#define GCPL_UNUSED_VARIABLE(x)                     (x = x)


typedef enum _gsa_cmdc_plugin_ev_type_
{
    GSA_CMDC_PLUGIN_EV_INVALID,
    GSA_CMDC_PLUGIN_EV_REGISTER,
    GSA_CMDC_PLUGIN_EV_VALIDATE,
    GSA_CMDC_PLUGIN_EV_START_AC_SESSION,
    GSA_CMDC_PLUGIN_EV_STOP_AC_SESSION,
    GSA_CMDC_PLUGIN_EV_NOTIFY_AC_RESULTS,
    GSA_CMDC_PLUGIN_EV_DESTROY_AC_SESSION,
    GSA_CMDC_PLUGIN_EV_START_SEARCH_SESSION,
    GSA_CMDC_PLUGIN_EV_STOP_SEARCH_SESSION,
    GSA_CMDC_PLUGIN_EV_CLOSE_SEARCH_SESSION,
    GSA_CMDC_PLUGIN_EV_NOTIFY_SEARCH_STATUS,
    GSA_CMDC_PLUGIN_EV_DESTROY_RESPONSE,
    GSA_CMDC_PLUGIN_EV_RETRIEVE_SEARCH_RESULTS,
    GSA_CMDC_PLUGIN_EV_PROCESS_SEARCH_RESULTS,
    GSA_CMDC_PLUGIN_EV_EXPAND_SEARCH_RESULTS,
    GSA_CMDC_PLUGIN_EV_START_QUERY_SESSION,
    GSA_CMDC_PLUGIN_EV_NOTIFY_QUERY_STATUS,
    GSA_CMDC_PLUGIN_EV_CLOSE_QUERY_SESSION,
    GSA_CMDC_PLUGIN_EV_DESTROY_SRCH_DLIST,
    GSA_CMDC_PLUGIN_EV_NOTIFY_AVAILABILITY_STATUS,
/*
 * first 16bits of range for CMDC related events.
 * next 16bits of range for HEPC related events.
 * So, new events shall be added in both the category without any collapse.
 */
    GSA_CMDC_PLUGIN_EV_HEPC_START_SEARCH_SESSION = 0x00010001,
    GSA_CMDC_PLUGIN_EV_HEPC_STOP_SEARCH_SESSION = 0x00010002,
    GSA_CMDC_PLUGIN_EV_HEPC_CLOSE_SEARCH_SESSION = 0x00010003,
    GSA_CMDC_PLUGIN_EV_HEPC_NOTIFY_SEARCH_STATUS = 0x00010004,
    GSA_CMDC_PLUGIN_EV_HEPC_DESTROY_RESPONSE = 0x00010005,
    GSA_CMDC_PLUGIN_EV_HEPC_RETRIEVE_SEARCH_RESULTS = 0x00010006,
    GSA_CMDC_PLUGIN_EV_HEPC_PROCESS_SEARCH_RESULTS = 0x00010007,
    GSA_CMDC_PLUGIN_EV_HEPC_DESTROY_SRCH_DLIST = 0x00010008,
    GSA_CMDC_PLUGIN_EV_LAST

}GSA_CMDC_PLUGIN_EV_TYPE;


typedef enum _gsa_cmdc_plugin_operation_type_
{
    GSA_CMDC_PLUGIN_AUTOCOMPLETE_OPERATION,
    GSA_CMDC_PLUGIN_SEARCH_OPERATION,
    GSA_CMDC_PLUGIN_QUERY_OPERATION
}GSA_CMDC_PLUGIN_OPERATION_TYPE;


typedef enum _gsa_cmdc_plugin_search_state_
{
    GSA_CMDC_PLUGIN_SEARCH_STATE_INVALID,
    GSA_CMDC_PLUGIN_SEARCH_STATE_STARTED,
    GSA_CMDC_PLUGIN_SEARCH_STATE_COMPLETED,
    GSA_CMDC_PLUGIN_SEARCH_STATE_STOPPED,
    GSA_CMDC_PLUGIN_SEARCH_STATE_FAILED
}GSA_CMDC_PLUGIN_SEARCH_STATE;


typedef enum _gsa_cmdc_plugin_ac_state_
{
    GSA_CMDC_PLUGIN_AC_STATE_INVALID,
    GSA_CMDC_PLUGIN_AC_STATE_CREATED,
    GSA_CMDC_PLUGIN_AC_STATE_START_INIT,
    GSA_CMDC_PLUGIN_AC_STATE_STARTED,
    GSA_CMDC_PLUGIN_AC_STATE_COMPLETED,
    GSA_CMDC_PLUGIN_AC_STATE_STOPPED,
    GSA_CMDC_PLUGIN_AC_STATE_FAILED
}GSA_CMDC_PLUGIN_AC_STATE;


typedef enum _gsa_cmdc_plugin_query_state_
{
    GSA_CMDC_PLUGIN_QUERY_STATE_INVALID,
    GSA_CMDC_PLUGIN_QUERY_STATE_START_INIT,
    GSA_CMDC_PLUGIN_QUERY_STATE_STARTED,
    GSA_CMDC_PLUGIN_QUERY_STATE_COMPLETED,
    GSA_CMDC_PLUGIN_QUERY_STATE_CLOSED,
    GSA_CMDC_PLUGIN_QUERY_STATE_FAILED
}GSA_CMDC_PLUGIN_QUERY_STATE;


typedef enum _gsa_cmdc_plugin_retrieval_state_
{
    GSA_CMDC_PLUGIN_RETRIEVAL_STATE_INVALID,
    GSA_CMDC_PLUGIN_RETRIEVAL_STATE_IN_PROGRESS,
    GSA_CMDC_PLUGIN_RETRIEVAL_STATE_TIMED_OUT,
    GSA_CMDC_PLUGIN_RETRIEVAL_STATE_FAILED,
    GSA_CMDC_PLUGIN_RETRIEVAL_STATE_SUCCESS
}GSA_CMDC_PLUGIN_RETRIEVAL_STATE;

typedef enum _gsa_cmdc_plugin_retrieval_behaviour_
{
    GSA_CMDC_PLUGIN_RETRIEVAL_BEHAVIOUR_UNDEF = 0x0U,
    GSA_CMDC_PLUGIN_RETRIEVAL_BEHAVIOUR_ASYNC,
    GSA_CMDC_PLUGIN_RETRIEVAL_BEHAVIOUR_SYNC,
    GSA_CMDC_PLUGIN_RETRIEVAL_BEHAVIOUR_LAST_VALUE
}GSA_CMDC_PLUGIN_RETRIEVAL_BEHAVIOUR;

typedef enum _gsa_cmdc_plugin_validation_state_
{
    GSA_CMDC_PLUGIN_VALIDATION_STATE_INVALID,
    GSA_CMDC_PLUGIN_VALIDATION_STATE_IN_PROGRESS,
    GSA_CMDC_PLUGIN_VALIDATION_STATE_TIMED_OUT,
    GSA_CMDC_PLUGIN_VALIDATION_STATE_FAILED,
    GSA_CMDC_PLUGIN_VALIDATION_STATE_SUCCESS
}GSA_CMDC_PLUGIN_VALIDATION_STATE;


typedef enum _gsa_cmdc_plugin_int_status_
{
    GSA_CMDC_PLUGIN_STATUS_OK,
    GSA_CMDC_PLUGIN_STATUS_NOT_OK,
    GSA_CMDC_PLUGIN_STATUS_INVALID_PARAM,
    GSA_CMDC_PLUGIN_STATUS_ILLEGAL_OPERATION,
    GSA_CMDC_PLUGIN_STATUS_OUT_OF_MEMORY,
    GSA_CMDC_PLUGIN_STATUS_FAILED,
    GSA_CMDC_PLUGIN_STATUS_NOT_SUPPORTED
}GSA_CMDC_PLUGIN_INT_STATUS;


typedef void (*GSA_CMDC_Plugin_WorkHandler)(GSA_CMDC_PLUGIN_EV_TYPE payload_type,
                                            void *handler_param);


/* Definitions of the payload structures */
typedef struct _gsa_cmdc_plugin_thr_payload_
{
    GSA_CMDC_PLUGIN_EV_TYPE type;
    void *handler_param;
    GSA_CMDC_Plugin_WorkHandler handler;
}GSA_CMDC_PLUGIN_THR_PAYLOAD;


/* structure consisting info for operation criteria validation */
typedef struct _gsa_cmdc_plugin_validation_info
{
    GSA_CMDC_PLUGIN_VALIDATION_STATE status; /* status of validation */
    GSA_SEARCH_SOURCE source;                /* operation sources for validation */
}GSA_CMDC_PLUGIN_VALIDATION_INFO;


/* structure consisting payload for validation */
typedef struct _gsa_cmdc_plugin_validation_payload_
{
    GSA_PARAMETER_BAG criteria_bag;                     /* Param bag handle of operation criteria */
    GSA_VALIDATION_TYPE validation_type;                /* Operation type for validation */
    GSA_CMDC_PLUGIN_VALIDATION_INFO *validation_info;   /* Reference to validation info which needs to be updated */
}GSA_CMDC_PLUGIN_VALIDATION_PAYLOAD;


typedef struct _gsa_cmdc_plugin_start_search_payload_
{
    GSA_PLUGIN_SEARCH_HANDLE search_handle;
    GSA_PARAMETER_BAG criteria_bag;
    GSA_SEARCH_SOURCE search_source;
    GSA_PLUGIN_CB_SEARCH_STATUS_NOTIFY_FN status_notify_cb;
    GSA_PLUGIN_USER_CTX user_ctxt;
}GSA_CMDC_PLUGIN_START_SEARCH_PAYLOAD;


typedef struct _gsa_cmdc_plugin_start_query_payload_
{
    GSA_PLUGIN_PARAM_QUERY_HANDLE        query_handle;
    GSA_PARAMETER_BAG                    query_bag;
    uint32_t                             nb_params;
    uint32_t                             max_results;
    GSA_PLUGIN_START_PARAM_QUERY_NOTITY_FN  status_notify_cb;
    GSA_PLUGIN_USER_CTX                 user_ctxt;
    GSA_PARAM_TYPE                      *pParam_list;
}GSA_CMDC_PLUGIN_START_QUERY_PAYLOAD;


typedef struct _gsa_cmdc_plugin_stop_search_payload_
{
    GSA_PLUGIN_SEARCH_HANDLE search_handle;
    GSA_PLUGIN_CB_STOP_SEARCH_NOTITY_FN stop_notify_cb;
    GSA_PLUGIN_USER_CTX user_ctxt;
}GSA_CMDC_PLUGIN_STOP_SEARCH_PAYLOAD;


typedef struct _gsa_cmdc_plugin_close_search_payload_
{
    GSA_PLUGIN_SEARCH_HANDLE search_handle;
}GSA_CMDC_PLUGIN_CLOSE_SEARCH_PAYLOAD;


typedef struct _gsa_cmdc_plugin_close_query_payload_
{
    GSA_PLUGIN_PARAM_QUERY_HANDLE query_handle;
}GSA_CMDC_PLUGIN_CLOSE_QUERY_PAYLOAD;

typedef struct _gsa_cmdc_plugin_search_response_
{
   GSA_PLUGIN_SEARCH_STATUS search_status;
   GSA_ERROR_SOURCE search_error_source;
   GSA_ERROR_ID search_error_id;
   SYSTEMSTRING_Handle search_error_description;
}GSA_CMDC_PLUGIN_SEARCH_RESPONSE;

typedef struct _gsa_cmdc_plugin_search_status_payload_
{
    CMDC_API_Object_Handle response_handle;
    CMDC_API_Retrieval_Type_t response_type;
    uint32_t total_available_results;
    CMDC_API_UserTag resp_user_tag;
    CMDC_API_Request_Handle cmdc_req_hdl;
    GSA_CMDC_PLUGIN_SEARCH_RESPONSE search_status_response;
}GSA_CMDC_PLUGIN_SEARCH_STATUS_PAYLOAD;


typedef struct _gsa_cmdc_plugin_query_status_payload_
{
    GSA_PLUGIN_PARAM_QUERY_HANDLE query_handle;
    CMDC_API_Object_Handle response_handle;
    uint32_t total_available_results;
}GSA_CMDC_PLUGIN_QUERY_STATUS_PAYLOAD;


typedef struct _gsa_cmdc_plugin_destroy_response_payload_
{
    CMDC_API_Object_Handle response_handle;
}GSA_CMDC_PLUGIN_DESTROY_RESPONSE_PAYLOAD;


typedef struct _gsa_cmdc_plugin_rtrv_search_results_payload_
{
    GSA_PLUGIN_SEARCH_HANDLE search_handle;
    uint32_t retrieval_index;
    uint32_t req_num_elements;
    GSA_CMDC_PLUGIN_RETRIEVAL_BEHAVIOUR retrieval_behaviour;
}GSA_CMDC_PLUGIN_RTRV_SEARCH_RESULTS_PAYLOAD;


typedef struct _gsa_cmdc_plugin_expd_search_results_payload_
{
    GSA_PLUGIN_SEARCH_HANDLE search_handle;
    GSA_GROUP_ID collapse_id;
    GSA_SEARCH_SOURCE source;
}GSA_CMDC_PLUGIN_EXPD_SEARCH_RESULTS_PAYLOAD;


typedef struct _gsa_cmdc_plugin_start_ac_payload
{
    GSA_PLUGIN_AUTOCOMPLETE_HANDLE autocomplete_handle;
    SYSTEMSTRING_Handle autocomplete_string;
    uint32_t num_results_req;
    GSA_PLUGIN_CB_AUTOCOMPLETE_NOTIFY_RESULTS_FN autocomplete_notify_result_cb;
    GSA_PLUGIN_USER_CTX user_ctxt;
}GSA_CMDC_PLUGIN_START_AC_PAYLOAD;


typedef struct _gsa_cmdc_plugin_stop_ac_payload_
{
    GSA_PLUGIN_AUTOCOMPLETE_HANDLE autocomplete_handle;
    GSA_PLUGIN_CB_AUTOCOMPLETE_STOP_NOTIFY_FN ac_stop_notify_cb;
    GSA_PLUGIN_USER_CTX user_ctxt;
}GSA_CMDC_PLUGIN_STOP_AC_PAYLOAD;


typedef struct _gsa_cmdc_plugin_ac_results_payload_
{
    GSA_PLUGIN_AUTOCOMPLETE_HANDLE autocomplete_handle;
    CMDC_API_Request_Handle request_handle;
    CMDC_API_Object_Handle response_handle;
    GSA_PLUGIN_USER_CTX user_ctxt;
}GSA_CMDC_PLUGIN_AC_RESULTS_PAYLOAD;


typedef struct _gsa_cmdc_plugin_destroy_ac_payload_
{
    GSA_PLUGIN_AUTOCOMPLETE_HANDLE autocomplete_handle;
}GSA_CMDC_PLUGIN_DESTROY_AC_PAYLOAD;


/* Payload for destroying search retrieval dlist */
typedef struct _gsa_cmdc_plugin_destroy_srch_dlist_payload_
{
    GSA_PLUGIN_SEARCH_HANDLE search_handle;               /* Handle of search session. */
}GSA_CMDC_PLUGIN_DESTROY_SRCH_DLIST_PAYLOAD;


typedef struct _gsa_cmdc_plugin_operation_criteria_
{
    GSA_PARAMETER_BAG criteria_handle;
    GSA_PARAMETER_BAG_PARAMETER *criteria_param_bag;
    uint32_t num_criteria;
    void *operation_config;
    GSA_CMDC_PLUGIN_OPERATION_TYPE operation_type;
    CMDC_API_Request_Handle request_handle;
    CMDC_API_Retrieval_Type_t *cmdc_retrv_type;
}GSA_CMDC_PLUGIN_OPERATION_CRITERIA;


/* Structure consisting of retrieval information */
typedef struct _gsa_cmdc_plugin_retrieve_info
{
    uint32_t requested_indx;    /* requested content index out of total available results */
    uint32_t req_direction;     /* direction in which results are requested */
    uint32_t nb_required;       /* Number of required elements among requested count */
    bool expand_flag;           /* Flag indicates whether it is retrieval or expansion operation */
}GSA_CMDC_PLUGIN_RETRIEVE_INFO;


typedef struct _gsa_cmdc_plugin_autocomplete_session_
{
    bool in_use;
    GSA_PARAMETER_BAG criteria_bag;
    GSA_PLUGIN_AUTOCOMPLETE_HANDLE session_handle;
    GSA_CMDC_PLUGIN_AC_STATE state;
    GSA_PLUGIN_CB_AUTOCOMPLETE_NOTIFY_RESULTS_FN autocomplete_notify_result_cb;
    GSA_PLUGIN_CB_AUTOCOMPLETE_STOP_NOTIFY_FN autocomplete_stop_session_cb;
    GSA_PLUGIN_USER_CTX user_ctxt;
    CMDC_API_Request_Handle cmdc_request_handle;
    GSA_AUTOCOMPLETE_CONFIGURATIONS *autocomplete_config;
    CMDC_API_PropertyCollection_Handle propCollectionHandle;
}GSA_CMDC_PLUGIN_AUTOCOMPLETE_SESSION;


typedef struct gsa_cmdc_plugin_cmdc_response_info_
{
    uint32_t               response_low_index;          /* index of lowest order content that we have currently with CMDC-C out-of total results in server, wrt 0 */
    uint32_t               response_high_index;         /* index of highest order content that we have currently with CMDC-C out-of total results in server, wrt 0 */
    uint32_t               total_available_results;     /* total results available in server matching search criteria */
    SYSTEMSTRING_Handle    result_locator;              /* locator string of the highest ordered content that we are currently holding */
    CMDC_API_Object_Handle response_handle;             /* response handle given by CMDC-C, Plugin keeps this response session and uses it as result-cache */
    bool                   is_forward_order;            /* are results requested to server in forward direction? true = forward, false = backward */
    bool                   is_results_carouselled;      /* are results carouselled? true = carouselled, false = not-carouselled */
}GSA_CMDC_PLUGIN_CMDC_RESPONSE_INFO;


typedef struct _gsa_cmdc_plugin_search_session_
{
    bool in_use;
    GSA_PLUGIN_SEARCH_HANDLE session_handle;
    GSA_PARAMETER_BAG criteria_bag;
    GSA_CMDC_PLUGIN_SEARCH_STATE state;
    GSA_PLUGIN_CB_SEARCH_STATUS_NOTIFY_FN search_status_notify_cb;
    GSA_PLUGIN_CB_STOP_SEARCH_NOTITY_FN stop_search_notify_cb;
    GSA_PLUGIN_USER_CTX search_user_ctxt;
    GSA_PLUGIN_USER_CTX results_user_tag;
    GSA_SEARCH_CONFIGURATIONS *search_config;
    CMDC_API_Request_Handle cmdc_search_req_handle;
    CMDC_API_Request_Handle cmdc_expand_req_handle;
    uint32_t retrieved_num_results;
    GSA_CMDC_PLUGIN_RETRIEVAL_STATE retrieval_status;
    SYSTEMUTIL_DLIST_List_t result_dlist;
    GSA_CMDC_PLUGIN_CMDC_RESPONSE_INFO response_info;
    GSA_CAROUSEL_MODE carousel_mode;
    CMDC_API_Retrieval_Type_t retrieval_type;
    GSA_SEARCH_ORIGIN search_origin;
    GSA_SEARCH_SOURCE search_source;
    GSA_CMDC_PLUGIN_RETRIEVAL_BEHAVIOUR retrieval_behaviour;
    GSA_PLUGIN_CB_RETRIEVAL_NOTITY_FN   retrieval_notify_cb;
    GSA_PLUGIN_USER_CTX                 retrieval_gsa_user_ctx;
}GSA_CMDC_PLUGIN_SEARCH_SESSION;


/* Structure consisting of computation filters information */
typedef struct _gsa_cmdc_plugin_compute_filters_info_
{
    uint8_t genre_str[GSA_CMDC_PLUGIN_MAX_GENRE_OR_SUBGENRE_STR_LEN];     /* Genre string */
    uint8_t sub_genre_str[GSA_CMDC_PLUGIN_MAX_GENRE_OR_SUBGENRE_STR_LEN]; /* Subgenre string */
    uint8_t max_results_config_arr[GSA_CMDC_PLUGIN_MAX_SUPPORTED_SOURCES];     /* Array to store plugin supported sources
                                                                                  max results filter value */
    uint8_t max_results_config_count;   /* Count indicating Number of array elements */
    uint32_t price_min;                 /* Member to store minimum GSA price filter value */
    uint32_t price_max;                 /* Member to store maximum GSA price filter value */
    uint32_t parental_rating_min;       /* Member to store minimum GSA parental rating filter value */
    uint32_t parental_rating_max;       /* Member to store maximum GSA parental rating filter value */
    uint32_t star_rating_min;           /* Member to store maximum GSA star rating filter value */
    uint32_t star_rating_max;           /* Member to store maximum GSA star rating filter value */
    uint32_t start_time;                /* Member to store broadcast start time */
    uint32_t end_time;                  /* Member to store broadcast end time */
    uint32_t range_start_time;          /* Member to store broadcast start time range */
    uint32_t range_end_time;            /* Member to store broadcast start time range */
    /* Please add new members at the end */
}GSA_CMDC_PLUGIN_COMPUTE_FILTERS_INFO;


typedef struct _gsa_cmdc_plugin_parameter_query_session_
{
    bool in_use;
    GSA_PARAMETER_BAG query_bag;
    GSA_PLUGIN_PARAM_QUERY_HANDLE session_handle;
    GSA_CMDC_PLUGIN_QUERY_STATE state;
    GSA_PLUGIN_START_PARAM_QUERY_NOTITY_FN param_query_notify_cb;
    GSA_PLUGIN_USER_CTX user_ctxt;
    GSA_SEARCH_CONFIGURATIONS *search_config;
    CMDC_API_Request_Handle cmdc_request_handle;
    uint32_t                     nb_params;
    uint32_t                     max_results;
    GSA_PARAM_TYPE               *pParam_list;
    GSA_RESULT_PARAM_VALUE       *pValid_params;
    uint32_t                           num_valid_params;
    GSA_CMDC_PLUGIN_CMDC_RESPONSE_INFO response_info;
    GSA_SEARCH_SOURCE_MASK             source_mask;
}GSA_CMDC_PLUGIN_PARAMETER_QUERY_SESSION;


/* Function prototypes */
void* GSA_CMDC_Plugin_Task (void *pdata);

void GSA_CMDC_Plugin_UnRegister(void);
void GSA_CMDC_Plugin_Register(void);

CMDC_API_Client_Handle GSA_CMDC_Plugin_GetCMDCClienthandle(void);

GSA_CMDC_PLUGIN_INT_STATUS GSA_CMDC_Plugin_SyncSemDestroy(void);
GSA_CMDC_PLUGIN_INT_STATUS GSA_CMDC_Plugin_MutexDestroy(void);
GSA_CMDC_PLUGIN_INT_STATUS GSA_CMDC_Plugin_SyncSemPost(void);
GSA_CMDC_PLUGIN_INT_STATUS GSA_CMDC_Plugin_SyncSemWait(void);
GSA_CMDC_PLUGIN_INT_STATUS GSA_CMDC_Plugin_MutexUnlock(void);
GSA_CMDC_PLUGIN_INT_STATUS GSA_CMDC_Plugin_MutexLock(void);
GSA_CMDC_PLUGIN_INT_STATUS GSA_CMDC_Plugin_SyncSemInit(void);
GSA_CMDC_PLUGIN_INT_STATUS GSA_CMDC_Plugin_MutexInit(void);

GSA_CMDC_PLUGIN_INT_STATUS GSA_CMDC_Plugin_TaskPostNewWork(GSA_CMDC_PLUGIN_EV_TYPE event,
                                                           GSA_CMDC_Plugin_WorkHandler event_handler,
                                                           void *event_payload);

uint32_t GSA_CMDC_Plugin_GenerateSessionHandle(void);

void GSA_CMDC_Plugin_GetFreeAutocompleteSession(GSA_CMDC_PLUGIN_AUTOCOMPLETE_SESSION **p_autcomplete_session);

GSA_CMDC_PLUGIN_AUTOCOMPLETE_SESSION *GSA_CMDC_Plugin_GetAutocompleteSessDetailsByReqHandle(CMDC_API_Request_Handle request_handle);

GSA_CMDC_PLUGIN_AUTOCOMPLETE_SESSION *GSA_CMDC_Plugin_GetAutocompleteSessionDetails(GSA_PLUGIN_AUTOCOMPLETE_HANDLE autocomplete_handle);

void GSA_CMDC_Plugin_GetFreeSearchSession(GSA_CMDC_PLUGIN_SEARCH_SESSION **p_search_session);

GSA_PLUGIN_STATUS GSA_CMDC_Plugin_GetFreeQuerySession(GSA_CMDC_PLUGIN_PARAMETER_QUERY_SESSION **p_query_session);

GSA_CMDC_PLUGIN_SEARCH_SESSION *GSA_CMDC_Plugin_GetSearchSessDetailsByReqHandle(CMDC_API_Request_Handle request_handle);

GSA_CMDC_PLUGIN_PARAMETER_QUERY_SESSION *GSA_CMDC_Plugin_GetQuerySessDetailsByReqHandle(CMDC_API_Request_Handle request_handle);

GSA_CMDC_PLUGIN_SEARCH_SESSION *GSA_CMDC_Plugin_GetSearchSessionDetails(GSA_PLUGIN_SEARCH_HANDLE search_handle);

GSA_CMDC_PLUGIN_PARAMETER_QUERY_SESSION *GSA_CMDC_Plugin_GetQuerySessionDetails(GSA_PLUGIN_PARAM_QUERY_HANDLE query_handle);

GSA_PLUGIN_STATUS GSA_CMDC_Plugin_GetSessionCriteria(GSA_CMDC_PLUGIN_OPERATION_CRITERIA *operation_criteria);

GSA_PLUGIN_STATUS GSA_CMDC_Plugin_SetCMDCFilterParams(GSA_CMDC_PLUGIN_OPERATION_CRITERIA operation_criteria,
                                                      void *session);

GSA_PLUGIN_STATUS GSA_CMDC_Plugin_SetCMDCSortParams(GSA_CMDC_PLUGIN_OPERATION_CRITERIA operation_criteria);

GSA_PLUGIN_STATUS GSA_CMDC_Plugin_FrameCMDCContentRequest(GSA_CMDC_PLUGIN_OPERATION_CRITERIA operation_criteria,
                                                          void *session);

GSA_CMDC_PLUGIN_INT_STATUS GSA_CMDC_Plugin_DestroyDList(SYSTEMUTIL_DLIST_List_t result_list,
                                                        GSA_RESULT_TYPE result_type);

GSA_PLUGIN_STATUS GSA_CMDC_Plugin_ValidateSortCriteria(GSA_SORT_FIELD sort_type);

GSA_PLUGIN_STATUS GSA_CMDC_Plugin_CreateAutoCompletePropertyCollection(GSA_CMDC_PLUGIN_OPERATION_CRITERIA oper_criteria,
                                                                       CMDC_API_PropertyCollection_Handle *prop_collection_handle);

GSA_PLUGIN_STATUS GSA_CMDC_Plugin_ExtractCMDCSearchResults(CMDC_API_Object_Handle *content_handle,
                                                           GSA_CMDC_PLUGIN_SEARCH_SESSION *search_session,
                                                           uint32_t *num_required_elements,
                                                           bool append_flag);

void GSA_CMDC_Plugin_AutocompleteNotifyResults_Cb(CMDC_API_Notify_Response_t *response);

void GSA_CMDC_Plugin_NotifySearchStatus(CMDC_API_Notify_Response_t *response);

void GSA_CMDC_Plugin_RetrieveSearchResults_Cb(CMDC_API_Notify_Response_t *response);

GSA_PLUGIN_STATUS GSA_CMDC_Plugin_SetCMDCExpandFilters(GSA_CMDC_PLUGIN_SEARCH_SESSION *session_info,
                                                       GSA_GROUP_ID collapse_id);

GSA_PLUGIN_STATUS GSA_CMDC_Plugin_SetCMDCFacetParams(GSA_CMDC_PLUGIN_PARAMETER_QUERY_SESSION *query_session);

void GSA_CMDC_Plugin_NotifyQueryStatus(CMDC_API_Notify_Response_t *response);

GSA_PLUGIN_STATUS GSA_CMDC_Plugin_ProcessCMDCFacetResponse(GSA_CMDC_PLUGIN_PARAMETER_QUERY_SESSION *query_session);

void GSA_CMDC_Plugin_SetAvailabilityStatus(CMDC_API_AvailabilityStatus_t availability_status);

CMDC_API_AvailabilityStatus_t GSA_CMDC_Plugin_GetAvailabilityStatus(void);

void GSA_CMDC_Plugin_CreateGlobalPropertyCollection(void);

void GSA_CMDC_Plugin_DestroyGlobalPropertyCollection(void);

/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_RequestSearchContents
*
******************************************************************************/
/*!
*  \brief           This function will trigger CMDC request for Content results which are not present
*                   with CMDC Client.
*
*
*  \param[in]       search_session -search session holds request info used in the session.
*  \param[in]       request_skip_index -skip index from stored content locator.
*  \param[in]       num_request_elems -Number of required results from the above index.
*  \param[in]       request_direction -Direction of contents request.
*  \param[in]       append_flag -Flag to indicate whether results to be appended or prepended.
*  \param[out]      None
*  \return          GSA_PLUGIN_STATUS
*
******************************************************************************/
GSA_PLUGIN_STATUS GSA_CMDC_Plugin_RequestSearchContents(GSA_CMDC_PLUGIN_SEARCH_SESSION *search_session,
                                                        uint32_t locator_index,
                                                        int32_t request_skip_index,
                                                        uint32_t num_request_elems,
                                                        uint32_t request_direction);

/*******************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_GetContentObjHdlAndPropId
*
*******************************************************************************/
/*!
*  \brief           Given the retrieval type and CMDC response handle, this
*                   function gets the top-level-content object handle, and the
*                   property id to be used for querying content object.
*
*  \param[in]       response_hndl - response handle received from CMDC.
*  \param[in]       retrieval_type - type of request made.
*  \param[out]      object_hndl - top level content object handle.
*  \param[out]      property_id - poperty id to be used for querying content object.
*  \return          GSA_CMDC_PLUGIN_INT_STATUS
*
*******************************************************************************/
GSA_CMDC_PLUGIN_INT_STATUS GSA_CMDC_Plugin_GetContentObjHdlAndPropId(CMDC_API_Object_Handle response_hndl,
                                                                     CMDC_API_Retrieval_Type_t retrieval_type,
                                                                     CMDC_API_Object_Handle *object_hndl,
                                                                     uint32_t *property_id);

/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_CollectCMDCRespContents
*
******************************************************************************/
/*!
*  \brief           This function will fetch required Content results from skip index which are present
*                   with CMDC Client.
*
*
*  \param[in]       search_session -search session which holds response info.
*  \param[in]       resp_rtrv_index -object index of contents response from where results are required.
*  \param[in/out]   p_num_resp_elems -Number of required results from the retrieval index.
*  \return          GSA_PLUGIN_STATUS
*
******************************************************************************/
GSA_PLUGIN_STATUS GSA_CMDC_Plugin_CollectCMDCRespContents(GSA_CMDC_PLUGIN_SEARCH_SESSION *search_session,
                                                          uint32_t resp_rtrv_index,
                                                          uint32_t *p_num_resp_elems);

/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_InsertACResultsInDlist
*
******************************************************************************/
/*!
*  \brief           This function will insert autocomplete results into dlist by extracting them from CMDC
*                      Client using content handle.
*
*  \param[in]       content_handle	-Reference handle to content.
*  \param[in]       result_dlist	-Dlist hanadle where results has to be inserted.
*  \param[in]       num_results		-Number of results objects required.
*  \param[in]       ac_session		-Reference handle to auto complete suggestion.
*  \return          GSA_CMDC_PLUGIN_INT_STATUS
*
******************************************************************************/
GSA_CMDC_PLUGIN_INT_STATUS GSA_CMDC_Plugin_InsertACResultsInDlist(CMDC_API_Object_Handle content_handle,
                                                                  SYSTEMUTIL_DLIST_List_t result_dlist,
                                                                  uint32_t num_results,
                                                                  GSA_CMDC_PLUGIN_AUTOCOMPLETE_SESSION *ac_session);

/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_InsertACLabelledSugessionResultsInDlist
*
******************************************************************************/
/*!
*  \brief           This function will insert labelled MW sugession AC results into dlist
*                   by extracting them from CMDC Client using content handle.
*
*  \param[in]       content_handle	- Reference handle to content.
*  \param[in]       result_dlist	- Dlist hanadle where results has to be inserted.
*  \param[in]       *prop_id_array	- array of property list.
*  \param[in]       num_results		- Number of results objects required.
*  \return          GSA_CMDC_PLUGIN_INT_STATUS
*
******************************************************************************/
GSA_CMDC_PLUGIN_INT_STATUS GSA_CMDC_Plugin_InsertACLabelledSugessionResultsInDlist(CMDC_API_Object_Handle content_handle,
                                                                                   SYSTEMUTIL_DLIST_List_t result_dlist,
                                                                                   uint32_t *prop_id_array,
                                                                                   uint32_t num_results);

/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_CreateACDListResults
*
******************************************************************************/
/*!
*  \brief           This function will create and insert AC results into dlist
*                   by extracting them from CMDC Client using content handle.
*
*  \param[in]       content_handle	-Reference handle to content.
*  \param[in]       ac_session		-Reference handle to auto complete suggestion.
*  \param[in/out]   result_dlist	-Dlist hanadle where results has to be inserted.
*  \param[in]       *prop_id_array	-array of property list.
*  \param[in]       num_results		-Number of results objects required.
*  \return          GSA_CMDC_PLUGIN_INT_STATUS
*
******************************************************************************/
GSA_CMDC_PLUGIN_INT_STATUS GSA_CMDC_Plugin_CreateACDListResults(CMDC_API_Object_Handle suggestion_handle,
                                                         GSA_CMDC_PLUGIN_AUTOCOMPLETE_SESSION *ac_session,
                                                         SYSTEMUTIL_DLIST_List_t *dlist,
                                                         uint32_t *prop_id_array,
                                                         uint32_t *num_result_elems);

/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_FreeParamDataMem
*
******************************************************************************/
/*!
*  \brief           This function will free allocated GSA parameter data memory.
*
*  \param[in]       operation_criteria - Reference to operation criteria structure.
*
*  \return          GSA_CMDC_PLUGIN_INT_STATUS
*
******************************************************************************/
GSA_CMDC_PLUGIN_INT_STATUS GSA_CMDC_Plugin_FreeParamDataMem(GSA_CMDC_PLUGIN_OPERATION_CRITERIA *operation_criteria);

/*******************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_isRequestStartIndexInCacheRange
*
*******************************************************************************/
/*!
*  \brief : This function checks whether requested start index falls under cache
*           range. If index falls under range, this function returns response
*           retrieval index and maximum matching elements in forward direction.
*
*  \param[in] resp_info - holds information about cache response
*  \param[in] request_start_indx - start index of the request
*  \param[in] request_end_indx - end index of the request
*  \param[out] matching_resp_elements - maximum elements matched in cache starting
*              from given start index
*  \param[out] resp_retrieval_indx - relative index w.r.t to response start from
*              which results should be retrieved and given
*  \return true - when request start index falls in range
*          false - otherwise
*
*******************************************************************************/
bool GSA_CMDC_Plugin_isRequestStartIndexInCacheRange(GSA_CMDC_PLUGIN_CMDC_RESPONSE_INFO *resp_info,
                                                     uint32_t request_start_indx,
                                                     uint32_t request_end_indx,
                                                     uint32_t *matching_resp_elements,
                                                     uint32_t *resp_retrieval_indx);

/*******************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_isRequestEndIndexInCacheRange
*
*******************************************************************************/
/*!
*  \brief : This function checks whether request end index falls under cache
*           range. If index falls under range, this function returns response
*           retrieval index and maximum matching elements in forward direction.
*
*  \param[in] resp_info - holds information about cache response
*  \param[in] request_start_indx - start index of the request
*  \param[in] request_end_indx - end index of the request
*  \param[out] matching_resp_elements - maximum elements matched in cache starting
*              from given start index
*  \param[out] resp_retrieval_indx - relative index w.r.t to response start from
*              which results should be retrieved and given
*  \return true - when request end index falls in range
*          false - otherwise
*
*******************************************************************************/
bool GSA_CMDC_Plugin_isRequestEndIndexInCacheRange(GSA_CMDC_PLUGIN_CMDC_RESPONSE_INFO *resp_info,
                                                   uint32_t request_start_indx,
                                                   uint32_t request_end_indx,
                                                   uint32_t *matching_resp_elements,
                                                   uint32_t *resp_retrieval_indx);

/*******************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_GetNearestSkipIndex
*
*******************************************************************************/
/*!
*  \brief : This function calculates best possible skipIndex value when requested
*           data doesn't fall in inband cache. As server has a limit on number
*           of elements it can skip, we should arrive at the best possible value.
*
*  \param[in] resp_info - holds information about cache response
*  \param[in] request_start_indx - start index of the request
*  \param[in] request_end_indx - end index of the request
*  \param[in] carousel_mode - false, when application wants results in linear way
*  \param[out] skipIndex - number of contents to skip from current locator.
*  \param[out] skipDirection - direction of the skip (forward/backward)
*  \return
*
*******************************************************************************/
void GSA_CMDC_Plugin_GetNearestSkipIndex(GSA_CMDC_PLUGIN_CMDC_RESPONSE_INFO *resp_info,
                                         uint32_t request_start_indx,
                                         uint32_t request_end_indx,
                                         GSA_CAROUSEL_MODE carousel_mode,
                                         int32_t *skipIndex,
                                         uint32_t *skipDirection);

/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_GetReqIdByACType
*
******************************************************************************/
/*!
*  \brief
*  This function will give the request id based on the autocomplete type.
*  \param[in]   autocomplete_type         Autocomplete type.
*  \return    retrieval type for filling the request id.
******************************************************************************/
CMDC_API_Retrieval_Type_t GSA_CMDC_Plugin_GetReqIdByACType(GSA_AUTOCOMPLETE_TYPE autocomplete_type);

/****************************************************************************
*
*  Function Name : GSA_CMDC_PLUGIN_AC_GetNextCharSetHandle
*
******************************************************************************/
/*!
*  \brief
*  This function will give the next char set string handle.
*  \param[in]   suggestion_handle         Autocomplete suggestion handle.
*  \param[in]   lang_handle               Autocomplete search string language handle.
*  \param[out]  next_char_set             Next char set string handle.
*  \param[out]  num_of_available_letters  Number of available letters for which the string handle should be returned.
*  \return    GSA_CMDC_PLUGIN_INT_STATUS
******************************************************************************/
GSA_CMDC_PLUGIN_INT_STATUS GSA_CMDC_PLUGIN_AC_GetNextCharSetHandle(CMDC_API_Object_Handle suggestion_handle,
                                                                                    GSA_SYSTEMLANG_ISO639_HANDLE lang_handle,
                                                                                    GSA_SYSTEM_STRING *next_char_set,
                                                                                    uint32_t *num_of_available_letters);

/*****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_DestroyArrOfSysLocators
*
******************************************************************************/
/*!
*  \brief           This function will destroy array of system locators.
*
*  \param[in]       p_locator_handles - Reference to system locator handles
*  \param[in]       nb_handles - number of system loctor handles in the reference
*
*  \return          GSA_CMDC_PLUGIN_STATUS_OK - if success
*                   GSA_CMDC_PLUGIN_STATUS_INVALID_PARAM - if invalid param given
******************************************************************************/
GSA_CMDC_PLUGIN_INT_STATUS GSA_CMDC_Plugin_DestroyArrOfSysLocators(SYSTEMLOCATOR_Handle *p_locator_handles,
                                                                   uint32_t   nb_handles);

/*****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_CreateSysLocFromStr
*
******************************************************************************/
/*!
*  \brief           This function will create system locator using given string
*
*  \param[in]       property_id - It can be CRID,IMI,CDS_ID,PRODUCT_ID,MEDIA_URI...
*  \param[in]       loc_type - system locator type(VOD,CAROUSEL,SERVICE,URI...)
*  \param[in]       protocol_type - protcol type of System locator.
*  \param[in]       prop_str - This is the plain string and which will be encapsulated with
*                              content identifier
*  \param[Out]      p_sys_handle - system locator handle will be generated and returned.
*
*  \return          GSA_CMDC_PLUGIN_STATUS_OK - if success
*                   GSA_CMDC_PLUGIN_STATUS_INVALID_PARAM - if invalid param given by user
*                   GSA_CMDC_PLUGIN_STATUS_NOT_OK - if failed to create system locator
******************************************************************************/
GSA_CMDC_PLUGIN_INT_STATUS GSA_CMDC_Plugin_CreateSysLocFromStr(SYSTEMLOCATOR_Propid property_id,
                                                               SYSTEMLOCATOR_Type loc_type,
                                                               SYSTEMLOCATOR_Protocol protocol_type,
                                                               uint8_t *prop_str,
                                                               SYSTEMLOCATOR_Handle *p_sys_handle);


/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_SetCMDCSourceFilter
*
******************************************************************************/
/*!
*  \brief           This function sets CMDC source filter, given the GSA search
*                   source mask and CMDC request handle
*
*  \param[in]       gsa_source_mask - GSA source mask
*  \param[in]       content_instance_flag - Content instance type mask
*  \param[out]      request_handle - CMDC request handle
*
*  \return          GSA_CMDC_PLUGIN_STATUS_OK - Success
*                   GSA_CMDC_PLUGIN_STATUS_NOT_OK - Otherwise
*
******************************************************************************/
GSA_CMDC_PLUGIN_INT_STATUS GSA_CMDC_Plugin_SetCMDCSourceFilter(GSA_SEARCH_SOURCE_MASK gsa_source_mask,
                                                               uint32_t content_instance_flag,
                                                               CMDC_API_Request_Handle request_handle);

/*******************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_UpdateResponseIndices
*
*******************************************************************************/
/*!
*  \brief           This function updates information about the response that
*                   currently Plugin is holding (with CMDC client). This information
*                   includes starting index of the response, end indx, total available
*                   resutls, locator string, and indx of the locator (for further navigations).
*
*  \param[in]       num_results - number of results acquired
*                   total_results_available - total results matching given search criteria
*                   locator_str - locator string handle
*                   resp_hndl - response handle given by CMDC-C
*                   retrieve_info - info about data Plugin requested to CMDC-C
*
*  \param[in-out]   resp_info - updates the response datastructures
*
*  \return          void
*
*  \TODO            This function can be enhanced to given the CMDC response
*                   handle it internally gets required content-object handle,
*                   locator-string and updates the datastructures accordingly.
*******************************************************************************/
void GSA_CMDC_Plugin_UpdateResponseIndices(uint32_t num_results,
                                           uint32_t total_results_available,
                                           SYSTEMSTRING_Handle locator_str,
                                           CMDC_API_Object_Handle resp_hndl,
                                           GSA_CMDC_PLUGIN_RETRIEVE_INFO *retrieve_info,
                                           GSA_CMDC_PLUGIN_CMDC_RESPONSE_INFO *resp_info);

/*******************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_RtrvSearchResultsNotify
*
*******************************************************************************/
/*!
*  \brief    Async retrieval behaviour : Notifies retrieval results to GSA
*            Sync retrieval behaviour  : Releases sync semaphore
*
*  \param[in]   GSA_CMDC_PLUGIN_SEARCH_SESSION search_session : search session details
*  \param[out]  None               
*  \return      GSA_PLUGIN_STATUS_NOT_OK : Failure
*               GSA_PLUGIN_STATUS_OK     : Success
*
*******************************************************************************/
GSA_PLUGIN_STATUS GSA_CMDC_Plugin_RtrvSearchResultsNotify(GSA_CMDC_PLUGIN_SEARCH_SESSION *search_session);

/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_INT_isValidSearchCriteriaPresent
*
******************************************************************************/
/*!
*  \brief           Checks search criteria, if any user wishlist present in the criteria, it returns false,and
*                     also if service locator present is not valid it returns false and returns true otherwise.
*
*  \param[in]       operation_criteria -operation criteria to search.
*
*  \return          boolean - true/false
*
******************************************************************************/
bool GSA_CMDC_Plugin_INT_isValidSearchCriteriaPresent( GSA_CMDC_PLUGIN_OPERATION_CRITERIA* operation_criteria);

/****************************************************************************
*
*  Function Name : GSA_CMDC_PLUGIN_isValidServiceLocatorPresent
*
******************************************************************************/
/*!
*  \brief           This function checks if service id locator present for the search criteria is valid or not.
*
*  \param[in]       serviceIdList - Reference to service id locator  structure.
*
*  \return          boolean - true/false
*
******************************************************************************/
bool GSA_CMDC_PLUGIN_isValidServiceLocatorPresent( GSA_SERVICE_ID_LOCATOR_LIST* serviceIdList);


/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_GetSearchFieldsCount
*
******************************************************************************/
/*!
*  \brief
*  This function returns the total bits set in the given search fields.
*  \param[in] search_fields This is the search fields set by application
*  \return count total fields set.
******************************************************************************/
uint32_t GSA_CMDC_Plugin_GetSearchFieldsCount(unsigned int search_fields);

#endif /* _GSA_CMDC_PLUGIN_INT_H_ */


