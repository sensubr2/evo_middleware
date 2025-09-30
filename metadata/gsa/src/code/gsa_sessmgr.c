/*****************************************************************************
*  Copyright (c) 2009  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Global Search Engine
*  Task/Module Name    : API Implementation
*  File Name           :
*  Author              : Chethan KR/ Akshay R/ Felix J
*  Originated          :
*
*  Description         :
*
*                      :
******************************************************************************
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
/* Note - "The best code is no code at all." */
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72*/

#include <string.h>

#include "systemutil_thread.h"
#include "systemutil_dlist.h"
#include "diag_log.h"

#include "gsa_types.h"
#include "gsa.h"
#include "gsa_api.h"
#include "gsa_int.h"
#include "gsa_os_port.h"
#include "gsa_mem_port.h"
#include "gsa_parammgr.h"
#include "gsa_sessmgr.h"
#include "gsa_pluginmgr.h"
#include "gsa_util.h"
#include "gsa_list.h"
#include "gsa_listmgr.h"
/*lint +e19 +e612* +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72*/
extern DIAG_LOG_uiSegmentId_t g_gsaDiagSegId;
extern SYSTEMUTIL_CTX_Context g_gsa_context;

#define GSA_SESSMGR_MAX_UNIQUE_HANDLES             (GSA_MAX_SEARCH_SESSIONS + GSA_MAX_AUTOCOMPLETE_SESSIONS + GSA_MAX_QUERY_SESSIONS)

/* Enum for session states */
typedef enum _gsa_session_state
{
    GSA_SESSION_STATE_FREE,
    GSA_SESSION_STATE_UNINITIALIZED,
    GSA_SESSION_STATE_ALLOCATED
}GSA_SESSION_STATE;

/* Enum for various search states possible */
typedef enum _gsa_search_state
{
    GSA_SEARCH_STATE_INIT,
    GSA_SEARCH_STATE_RUNNING,
    GSA_SEARCH_STATE_FINISHED,
    GSA_SEARCH_STATE_INTERRUPTED,
    GSA_SEARCH_STATE_FAILED,
    GSA_SEARCH_STATE_STOP_INIT         /* Stop Search has been initiated */
}GSA_SEARCH_STATE;

/* Enum for various search retrieval states possible */
typedef enum _gsa_search_retrieval_state
{
    GSA_SEARCH_RETRIEVAL_STATE_INIT,
    GSA_SEARCH_RETRIEVAL_STATE_PROGRESS,
    GSA_SEARCH_RETRIEVAL_STATE_FAILED,
    GSA_SEARCH_RETRIEVAL_STATE_FINISHED
}GSA_SEARCH_RETRIEVAL_STATE;

/* KRC */
typedef enum _gsa_autocomplete_state
{
    GSA_AUTOCOMPLETE_STATE_UNINITIATED,
    GSA_AUTOCOMPLETE_STATE_NOT_RUNNING,
    GSA_AUTOCOMPLETE_STATE_RUNNING,
    GSA_AUTOCOMPLETE_STATE_STOPPING_SELF_INITIATED,
    GSA_AUTOCOMPLETE_STATE_STOPPING_USER_INITIATED,
    GSA_AUTOCOMPLETE_STATE_FAILED
}GSA_AUTOCOMPLETE_STATE;

typedef enum _gsa_query_state
{
    GSA_QUERY_STATE_UNINITIATED,
    GSA_QUERY_STATE_INTIATED,
    GSA_QUERY_STATE_RUNNING,
    GSA_QUERY_STATE_QUERY_SUCESS,
    GSA_QUERY_STATE_QUERY_FAILED,
    GSA_QUERY_STATE_GET_VALUE_SUCESS,
    GSA_QUERY_STATE_GET_VALUE_FAILED,
    GSA_QUERY_STATE_CLOSED
}GSA_QUERY_STATE;

typedef struct _gsa_sessmgr_unique_handle
{
    GSA_INT_AVAILABILITY state;
    uint32_t             unique_handle;     /* Unique handle associated - To help verify */
    void                 *real_handle;      /* Real handle - This will be returned after decoding */
}GSA_SESSMGR_UNIQUE_HANDLE;


typedef struct _gsa_search_state_info
{
    GSA_SEARCH_STATE state;
    uint32_t result_count;
    /* This variable will keep track of when previous partial complete was reported */
    uint32_t prev_reported_partial_result_level;
}GSA_SEARCH_STATE_INFO;


typedef struct _gsa_client_callbacks
{
    GSA_SEARCH_NOTIFY_STATUS_CALLBACK_FN client_search_callback;
    GSA_SEARCH_STOP_CALLBACK_FN          search_stop;
    GSA_SEARCH_CLOSE_CALLBACK_FN         client_close_cb;
    GSA_SEARCH_RETRIEVE_RESULTS_CALLBACK_FN client_retrieval_cb;
}GSA_CLIENT_CALLBACKS;


typedef struct _gsa_client_user_ctx
{
    GSA_USER_COOKIE search;
    GSA_USER_COOKIE search_stop;
    GSA_USER_COOKIE search_close;
    GSA_USER_COOKIE search_retrieval;
}GSA_CLIENT_USER_CTX;


typedef struct _gsa_search_session_setting
{
    uint32_t partial_threshold_value;
    uint32_t requested_max_results;
}GSA_SEARCH_SESSION_SETTING;
typedef struct _gsa_session
{
    GSA_SESSION_STATE       status;             /* status of the session */
    GSA_SEARCH_STATE_INFO   current_state;      /* current state info of the session */
    GSA_PARAMETER_BAG       search_criteria;    /* Search criteria for this session */
    GSA_LISTMGR_INSTANCE    listmgr_instance;   /* List manager instance */
    GSA_PLUGINMGR_INSTANCE  pluginmgr_instance; /* Plugin manager instance */
    GSA_SEARCH_SESSION_SETTING settings;        /* Search settings */
    GSA_CLIENT_CALLBACKS    client_callbacks;   /* Client callbacks */
    GSA_CLIENT_USER_CTX     client_user_ctxt;   /* Client User context */
    GSA_ALARM_INFO          alram_info;         /* Information regarding the alarm*/
    uint32_t                handle;             /* unique handle for the session*/
    GSA_SEARCH_RETRIEVAL_STATE       search_retrieval_state; /* state of the search retrieval */
    GSA_SEARCH_PLUGIN_RETRIEVAL_BEHAVIOUR search_retrieval_behaviour;  /* search retrieval type (Async/Sync) */
    GSA_ALARM_INFO          retrieval_alram_info;            /* Information regarding the retrieval alarm*/
    uint32_t                retrieval_time_out_limit; /* Currently this timeout value is same as search time out value */
    uint32_t                user_ctxt_handle;   /* Handle used to get the user cookie */
}GSA_SESSION;


/* Local user context packages */
/* This will be given as the user_cntx to the plugin_mgr */
typedef struct _gsa_sessmgr_retrieve_info_store
{
    GSA_SEARCH_RETRIEVE_RESULTS_CALLBACK_FN client_retrieveCB;
    GSA_USER_COOKIE                         client_user_cntx;
    GSA_SESSION                             *session_handle;
}GSA_SESSMGR_RETRIEVE_INFO_STORE;

/* Search Start payload */
typedef struct _gsa_sessmgr_search_start_param
{
    GSA_SESSIONMGR_SEARCH_INSTANCE       session_instance;
    GSA_PARAMETER_BAG                    search_criteria;
    GSA_SEARCH_NOTIFY_STATUS_CALLBACK_FN client_search_callback;
    GSA_USER_COOKIE                      client_user_ctxt;
}GSA_SESSMGR_SEARCH_START_PARAM;

typedef struct GSA_SESS_MGR_PARAM_VALUE_MAP_
{
    GSA_PARAM_TYPE  param;                   /*!< @parameter. */
    uint32_t        nb_values;               /*!< @number of values associated*/
}GSA_SESS_MGR_PARAM_VALUE_MAP;

typedef struct _gsa_sessmgr_query_session
{
    GSA_INT_AVAILABILITY            availability;             /* state of the session */
    GSA_SESSION_STATE               state;
    GSA_QUERY_STATE                 query_state;
    GSA_PARAMETER_BAG               query;                    /* Search criteria for this session */
    GSA_PLUGIN_PARAM_QUERY_HANDLE   pluginmgr_query_instance;
    GSA_LISTMGR_INSTANCE            listmgr_instance;         /* List manager instance */
    GSA_SESS_MGR_PARAM_VALUE_MAP    *p_Sess_mgr_param_value_map;
    uint32_t                        nb_params;
    uint32_t                        handle;                   /*unique handle for GSA*/
 }GSA_SESSMGR_QUERY_SESSION;

typedef struct GSA_SESSMGR_START_QUERY_PARAM_
{
    GSA_SESSIONMGR_QUERY_INSTANCE        query_instance;
    GSA_SESSMGR_QUERY_SESSION            *query_session;
    GSA_PARAMETER_BAG                    query_bag;
    GSA_PARAM_TYPE                       *pParam_list;
    uint32_t                             nb_params;
    uint32_t                             max_results;
    GSA_START_PARAM_QUERY_NOTIFY_STATUS_CALLBACK_FN  client_start_query_callback;
    GSA_USER_COOKIE                      client_user_ctxt;
}GSA_SESSMGR_START_QUERY_PARAM;


/* Create Autocomplete Session */
typedef struct _gsa_sessmgr_create_autocomplete_session
{
    GSA_SESSIONMGR_AUTOCOMPLETE_INSTANCE ac_handle;
    GSA_PARAMETER_BAG criteria;
    GSA_AUTOCOMPLETE_CREATE_SESSION_CALLBACK_FN client_callback;
    GSA_USER_COOKIE client_cntx;
}GSA_SESSMGR_AC_SESSION_PAYLOAD;


/* Destroy Autocomplete Session Payload */
typedef struct _gsa_sessmgr_destroy_ac_session_payload_
{
    GSA_SESSIONMGR_AUTOCOMPLETE_INSTANCE ac_handle;
    GSA_AUTOCOMPLETE_DESTROY_SESSION_CALLBACK_FN client_callback;
    GSA_USER_COOKIE client_cntx;
}GSA_SESSMGR_DESTROY_AC_SESSION_PAYLOAD;


/* Retrieve payload */
typedef struct _gsa_sessmgr_retrieve_results_param
{
    GSA_OPERATION_HANDLE                    pSearchHandle;
    GSA_SEARCH_RETRIEVE_RESULTS_CALLBACK_FN retieveCB;
    int32_t                                 skip_count;
    uint32_t                                nbElem;
    GSA_SEARCH_RESULT_RETRIEVE_DIRECTION    direction;
    GSA_USER_COOKIE                         user_ctx;
}GSA_SESSMGR_RETRIEVE_RESULTS_PARAM;

/*Expand Payload*/
typedef struct _gsa_sessmgr_expand_results_param
{
    GSA_OPERATION_HANDLE                    pSearchHandle;
    GSA_SEARCH_EXPAND_RESULTS_CALLBACK_FN   expandCB;
    GSA_GROUP_ID                            CollapseID;
    GSA_SEARCH_SOURCE                       source;
    GSA_USER_COOKIE                         user_ctx;
}GSA_SESSMGR_EXPAND_RESULTS_PARAM;

/* Retrieve param values payload */
typedef struct GSA_SESSMGR_QUERY_RETREAVE_VALUES_PARAM_
{
    GSA_OPERATION_HANDLE                            queryHandle;
    GSA_PARAM_QUERY_RETRIEVE_VALUES_CALLBACK_FN     clientQueryCB;
    GSA_PARAM_TYPE                                  param_type;
    uint32_t                                        nbElemRqd;
    GSA_USER_COOKIE                                 user_ctx;
}GSA_SESSMGR_QUERY_RETREAVE_VALUES_PARAM;

/*Param Query Close payload*/
typedef struct _gsa_sessmgr_close_query_payload
{
    GSA_SESSIONMGR_QUERY_INSTANCE query_handle;
    GSA_PARAM_QUERY_CLOSE_QUERY_CALLBACK_FN client_close_query_callback;
    GSA_USER_COOKIE client_cntx;
}GSA_SESSMGR_CLOSE_QUERY_SESSION_PAYLOAD;

typedef struct _gsa_sessmgr_reset_index_param
{
    GSA_SESSION *sess_handle;
    GSA_SEARCH_RESET_RESULT_INDEX_CALLBACK_FN reset_index_cb;
    GSA_USER_COOKIE user_ctx;
}GSA_SESSMGR_RESET_INDEX_PARAM;


/* Stop Search Payload */
typedef struct _gsa_sessmgr_search_stop_param_
{
    GSA_OPERATION_HANDLE        search_handle;
    GSA_SEARCH_STOP_CALLBACK_FN client_stop_search_cb;
    GSA_PLUGINMGR_StopSearchCB  sess_mgr_stop_search_CB;
    GSA_USER_COOKIE             user_ctx;
    bool                     alarm_trigger;    /* Set to True only if Stop-Search
	                                             triggered by alarm time-out. */
}GSA_SESSMGR_SEARCH_STOP_PARAM;

typedef struct _gsa_sessmgr_search_time_client_info_
{
    GSA_SEARCH_NOTIFY_STATUS_CALLBACK_FN client_search_Cb;
    GSA_USER_COOKIE             user_ctx;
}GSA_SESSMGR_SEARCH_TIME_OUT_CLIENT_INFO;



typedef struct _gsa_sessmgr_search_close_param_
{
    GSA_OPERATION_HANDLE         search_handle;
    GSA_SEARCH_CLOSE_CALLBACK_FN close_search_cb;
    GSA_USER_COOKIE              user_ctx;
}GSA_SESSMGR_SEARCH_CLOSE_PARAM;


typedef struct _gsa_sessmgr_stop_before_close_user_cntx
{
    GSA_SESSION     session_handle;
    GSA_USER_COOKIE client_close_cntx;
}GSA_SESSMGR_STOP_BEFORE_CLOSE_USER_CNTX;


/** Autocomplete related structures start here **/
/* This is just to break the tie, change later */
typedef struct _gsa_sessmgr_autocomplete_session GSA_SESSMGR_AUTOCOMPLETE_SESSION;

/* AutoComplete Related payloads */
typedef struct _gsa_sessmgr_autocomplete_start_param_
{
    GSA_STRING_DATA                    autocomplete_str;
    GSA_SESSMGR_AUTOCOMPLETE_SESSION   *session_handle;
    uint32_t                           num_result_elems;
    GSA_AUTOCOMPLETE_START_CALLBACK_FN autocomplete_start_cb;
    GSA_USER_COOKIE                    user_ctx;
}GSA_SESSMGR_AUTOCOMPLETE_START_PARAM;

/*  */
typedef struct _gsa_sessmgr_autocomplete_request_buff
{
    bool                              isValid;
    GSA_SESSMGR_AUTOCOMPLETE_START_PARAM *payload;
    GSA_USER_COOKIE                      user_cntx;
}GSA_SESSMGR_AC_REQUEST_BUFF;

/* Session Manager Autocomplete session structure */
struct _gsa_sessmgr_autocomplete_session
{
    GSA_INT_AVAILABILITY            availability;             /* status of the session */
    GSA_AUTOCOMPLETE_STATE          state;                    /* State of the session */
    GSA_PARAMETER_BAG               search_criteria;          /* Search criteria for this session */
    GSA_LISTMGR_INSTANCE            listmgr_ac_instance;      /* List mgr instance handle */
    GSA_PLUGIN_AUTOCOMPLETE_HANDLE  pluginmgr_ac_instance;    /* Plugin mgr instance handle */
    GSA_SESSMGR_AC_REQUEST_BUFF     search_req_queue;         /* Will buffer a search request when session is still in process of resetting */
    GSA_STRING_DATA                 autocomplete_str;         /* Autocomplete string */
    GSA_ALARM_INFO                  alarm_info;               /* Information regarding the alarm*/
    void                            *timeout_payload;         /* Payload for result handler incase of timeout */
    uint32_t                        handle;                   /*unique handle for autocomplete session*/
};

typedef struct _gsa_sessmgr_autocomplete_stop_user_cntx
{
    GSA_SESSMGR_AUTOCOMPLETE_SESSION *sessmgr_handle;
    GSA_AUTOCOMPLETE_STOP_CALLBACK_FN client_cb;
    GSA_USER_COOKIE client_user_cntx;
}GSA_SESSMGR_AUTOCOMPLETE_STOP_USER_CNTX;


typedef struct _gsa_sessmgr_autocomplete_stop_param
{
    GSA_SESSMGR_AUTOCOMPLETE_SESSION  *sess_handle;
    GSA_AUTOCOMPLETE_STOP_CALLBACK_FN autocomplete_stop_cb;
    GSA_USER_COOKIE user_ctx;
}GSA_SESSMGR_AUTOCOMPLETE_STOP_PARAM;

typedef struct _gsa_sessmgr_result_handler_payload
{
    GSA_SESSMGR_AUTOCOMPLETE_SESSION   *ac_session;
    uint32_t                            reqd_count;
    GSA_AUTOCOMPLETE_START_CALLBACK_FN client_search_cb;
    GSA_USER_COOKIE                    client_user_cntx;
}GSA_SESSMGR_RESULT_HANDLER_PAYLOAD;

typedef struct _gsa_sessmgr_start_query_handler_payload
{
    GSA_SESSMGR_QUERY_SESSION                       *query_session;
    GSA_START_PARAM_QUERY_NOTIFY_STATUS_CALLBACK_FN client_query_cb;
    GSA_USER_COOKIE                                 client_user_cntx;
}GSA_SESSMGR_START_QUERY_HANDLER_PAYLOAD;

/* Used to map the unique handle given to client with the real handle */
static GSA_SESSMGR_UNIQUE_HANDLE f_gsa_sessmgr_handle_list[GSA_SESSMGR_MAX_UNIQUE_HANDLES];

/* Default list init data */

static SYSTEMUTIL_THR_Mutex_t f_gsa_sessmgr_sem;

/* collection of session instances */
static GSA_SESSION l_session_instance[GSA_MAX_SEARCH_SESSIONS];

/* Autocomplete Sessions */
static GSA_SESSMGR_AUTOCOMPLETE_SESSION f_autocomplete_session[GSA_MAX_AUTOCOMPLETE_SESSIONS];

/* Query Sessions */
static GSA_SESSMGR_QUERY_SESSION f_query_session[GSA_MAX_QUERY_SESSIONS];

static GSA_BASIC_STATUS GSA_SESSMGR_CreateInstance ( GSA_SESSIONMGR_SEARCH_INSTANCE *sess_mgr );

static GSA_BASIC_STATUS GSA_SESSMGR_SearchSessionInitialize(const GSA_SESSMGR_SEARCH_START_PARAM *payload );

static GSA_BASIC_STATUS GSA_SESSMGR_NotifyResultCBFuncs (GSA_PLUGINMGR_INSTANCE plugin_mgr_instance,
                                                         GSA_SEARCH_RESPONSE search_response,
                                                         uint32_t searchResultCount,
                                                         GSA_PARAMETER_BAG search_details,
                                                         GSA_USER_COOKIE user_cntx );

static GSA_BASIC_STATUS GSA_SESSMGR_NotifyStopSearchCBFunc (GSA_PLUGINMGR_INSTANCE pluginmgr_instance,
                                                            GSA_SEARCH_STOP_STATUS stop_status,
                                                            GSA_USER_COOKIE user_cntx);

GSA_BASIC_STATUS GSA_SESSMGR_DestroyInstance ( GSA_SESSION *session_instance );

/* Work Handler Functions */
static void GSA_SESSMGR_StartSearchHandler (GSA_INT_WORKER_THREAD_PAYLOAD_TYPE type,
                                            void *pParam );

static void GSA_SESSMGR_StopSearchHandler (GSA_INT_WORKER_THREAD_PAYLOAD_TYPE payload_type,
                                           void* pHandler_param);

static void GSA_SESSMGR_SearchAlarmCBHandler( GSA_INT_WORKER_THREAD_PAYLOAD_TYPE payload_type,
                                                   void* pHandler_param );

static void GSA_SESSMGR_CloseSearchHandler (GSA_INT_WORKER_THREAD_PAYLOAD_TYPE payload_type,
                                           void* pHandler_param);

static void GSA_SESSMGR_RelinquishSearchSession (const GSA_SESSMGR_SEARCH_CLOSE_PARAM *pClose_param);

static void GSA_SESSMGR_ResultRetrievalHandler (GSA_INT_WORKER_THREAD_PAYLOAD_TYPE type,
                                                void *pParam );

static void GSA_SESSMGR_AutoCompleteDestroy_Handler (GSA_INT_WORKER_THREAD_PAYLOAD_TYPE payload_type,
                                                     void* pHandler_param);

static GSA_BASIC_STATUS GSA_SESSMGR_AutoCompleteStopNotifyCB( GSA_AUTOCOMPLETE_STOP_STATUS stop_status,
                                                              GSA_PLUGINMGR_INSTANCE plugin_mgr_instance,
                                                              GSA_USER_COOKIE user_cntxt ) ;

static void GSA_SESSMGR_INT_SetListInitData( GSA_LISTMGR_INITDATA *list_init_data,
                                             const GSA_SEARCH_CONFIGURATIONS *search_config );

GSA_BASIC_STATUS GSA_SESSMGR_CreateSyncSem( void );
GSA_BASIC_STATUS GSA_SESSMGR_DestroySyncSem( void );


static GSA_BASIC_STATUS GSA_SESSMGR_SemLock(void);

static GSA_BASIC_STATUS GSA_SESSMGR_SemUnlock(void);

GSA_BASIC_STATUS GSA_TASK_PostNewWork(const GSA_INT_WORKER_THREAD_PAYLOAD *new_work);
void GSA_Search_Alarm_CallBack(GSA_ALARM_HANDLE handle,uint32_t user_data_handle);
GSA_API_STATUS GSA_Search_Timeout_Stop(GSA_OPERATION_HANDLE search_handle,
                                                       GSA_SEARCH_STOP_STATUS status,
                                                       GSA_USER_COOKIE user_ctx);
static void GSA_SESSMGR_ExpandResultsHandler (GSA_INT_WORKER_THREAD_PAYLOAD_TYPE payload_type,
                                                void* pHandler_param );

static void GSA_SESSMGR_QueryStartHandler ( GSA_INT_WORKER_THREAD_PAYLOAD_TYPE payload_type,
                                                           void* pHandler_param );
static GSA_BASIC_STATUS GSA_SESSMGR_Query_CreateInstance ( GSA_SESSIONMGR_QUERY_INSTANCE *sess_mgr );

static GSA_BASIC_STATUS GSA_SESSMGR_QuerySessionInitializeAndStart(
                                  const GSA_SESSMGR_START_QUERY_PARAM *payload );
static GSA_BASIC_STATUS GSA_SESSMGR_NotifyStartParamQuery(
                                GSA_INT_WORKER_THREAD_PAYLOAD_TYPE payload_type,
                                                           void* pHandler_param );

static void GSA_SESSMGR_RetreaveQueryValuesHandler(GSA_INT_WORKER_THREAD_PAYLOAD_TYPE payload_type,
                                                   void* pHandler_param );


static void GSA_SEEMGR_ParameterQueryClose_Handler (GSA_INT_WORKER_THREAD_PAYLOAD_TYPE payload_type,
                                                     void* pHandler_param);

static GSA_BASIC_STATUS GSA_SESSMGR_CreateUniqueHandle ( __IN__ void      *real_handle,
                                                              __OUT__ uint32_t *unique_handle );

static void* GSA_SESSMGR_DecodeUniqueHandle ( __IN__ uint32_t unique_handle );

static GSA_BASIC_STATUS GSA_SESSMGR_DestroyUniqueHandle ( __IN__ uint32_t unique_handle );

static GSA_BASIC_STATUS GSA_SESSMGR_INT_CheckValidityofSession(
    GSA_PARAMETER_BAG criteria_handle,
    GSA_PLUGINMGR_INSTANCE pluginmgr_handle,
    bool *is_session_valid);

static void GSA_SESSMGR_AC_Alarm_Callback(GSA_ALARM_HANDLE handle,uint32_t user_data_handle);

static GSA_BASIC_STATUS GSA_SESSMGR_NotifyAutoCompleteResult( GSA_INT_WORKER_THREAD_PAYLOAD_TYPE payload_type,
                                                   void* pHandler_param );

static void GSA_SESSMGR_ACAlarmTimeoutHandler( GSA_INT_WORKER_THREAD_PAYLOAD_TYPE payload_type,
                                                   void* pHandler_param );

static GSA_BASIC_STATUS GSA_SESSMGR_CopyingPluginDlistDataToTempNode(GSA_RESULT_SYSTEM_DLIST plugin_dlist,
                                                         SYSTEMUTIL_DLIST_ListNode_t *temp_node);

static GSA_BASIC_STATUS GSA_SESSMGR_ValidateAndGetPluginDlistHandleFromPluginMgr(GSA_PLUGINMGR_INSTANCE pluginmgr_handl,
                                                      GSA_PARAM_TYPE  param_type,
                                                      GSA_RESULT_SYSTEM_DLIST *plugin_d_list,
                                                      GSA_SORT_ORDER *sort_order,
                                                      uint32_t l_index,
                                                      uint32_t nbElemRqd);

static GSA_BASIC_STATUS GSA_SESSMGR_GetDlistResultData(GEN_LIST_HANDLE temp_list_handle,
                                                       GSA_RESULT_SYSTEM_DLIST result_list,
                                                       uint32_t nb_nodes_sort_list);

static GSA_BASIC_STATUS GSA_SESSMGR_DeleteDuplicatTempDataNode(SYSTEMUTIL_DLIST_ListNode_t temp_node);

static GSA_BASIC_STATUS GSA_SESSMGR_CreateResultDlistHandle(GSA_RESULT_SYSTEM_DLIST *result_list,
                                              uint32_t nbElemRqd);

static GSA_BASIC_STATUS GSA_SESSMGR_CreateAndGetResultDlistData(GSA_RESULT_SYSTEM_DLIST *result_list,
                                                         GEN_LIST_HANDLE list_handle,
                                                         uint32_t nbElemRqd,
                                                         uint32_t nb_nodes_sort_list,
                                                         uint32_t *nb_nodes_result_list);

static GSA_BASIC_STATUS GSA_SESSMGR_AddNodeInGSATempList(GEN_LIST_HANDLE temp_list_handle,
                                                  SYSTEMUTIL_DLIST_ListNode_t temp_node,
                                                  GSA_BOOLEAN *data_exists,
                                                  uint32_t node_index);

static void GSA_SESSMGR_SearchRetrievalAlarmCb (GSA_ALARM_HANDLE handle, uint32_t user_data_handle);

static void GSA_SESSMGR_ResultRetrievalTimoutHandler (GSA_INT_WORKER_THREAD_PAYLOAD_TYPE payload_type,
                                                      void* pHandler_param );

static GSA_BASIC_STATUS GSA_SESSMGR_NotifyRetrievalResultCBFunc (GSA_PLUGINMGR_INSTANCE plugin_mgr_instance,
                                                                 uint32_t plugin_index,
                                                                 GSA_USER_COOKIE user_ctx);

#ifdef _GSA_ENABLE_TIME_TRACES_
extern RETRIVE_TIMING     g_retrieve_time;
#endif

/*
 * This retrieval behaviour is referred for each search session.
 * This is based on support of plugins which are enabled for a project.
 * Possible values :
 *      ASYNC : All plugins are supporting async retrieval for search result
 *      SYNC  : All plugins are supporting sync retrieval for search result
 * Default value : SYNC
 */

extern GSA_SEARCH_PLUGIN_RETRIEVAL_BEHAVIOUR   g_search_plugin_retrieval_behaviour;

/*******************************************************************************
*
*  Function Name : GSA_SESSMGR_NotifyResultCBFuncs
*
*******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*
*******************************************************************************/
GSA_BASIC_STATUS GSA_SESSMGR_Init(void)
{
    GSA_BASIC_STATUS status = GSA_STATUS_OK;

    status = GSA_SESSMGR_CreateSyncSem();

    return status;
}

/*******************************************************************************
*
*  Function Name : GSA_SESSMGR_Term
*
*******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*
*******************************************************************************/

GSA_BASIC_STATUS GSA_SESSMGR_Term(void)
{
    GSA_BASIC_STATUS status = GSA_STATUS_NOT_OK;

    status = GSA_SESSMGR_DestroySyncSem();

    return status;
}

/*******************************************************************************
*
*  Function Name : GSA_SESSMGR_NotifyResultCBFuncs
*
*******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*
*  \return
*
*******************************************************************************/

static GSA_BASIC_STATUS GSA_SESSMGR_NotifyResultCBFuncs (GSA_PLUGINMGR_INSTANCE plugin_mgr_instance,
                                                         GSA_SEARCH_RESPONSE search_response,
                                                         uint32_t searchResultCount,
                                                         GSA_PARAMETER_BAG search_details,
                                                         GSA_USER_COOKIE user_cntx )
{
    GSA_BASIC_STATUS status = GSA_STATUS_OK;
    GSA_SESSION *l_session = NULL ;
    uint32_t partial_thr_diff = 0U;     /* This will store the diff b/w prev partial_level and current_count,
                                          which will be used to decide if I have to give partial complete notification or not*/

    GSA_BOOLEAN stop_the_alarm = GSA_FALSE;

    GSA_DBG_ENTER(("GSA_SESSMGR_NotifyResultCBFuncs"));

    GSA_DBG_INFO(("[Input]Session_handle = 0x%X \n[Input] Search_status = %d\n[Input]ResultCount = %d", l_session, search_response.search_status, searchResultCount));

    l_session = GSA_SESSMGR_DecodeUniqueHandle(user_cntx);

    if( NULL != l_session )
    {
        if( l_session->status == GSA_SESSION_STATE_ALLOCATED )
        {
            if (l_session->current_state.state == GSA_SEARCH_STATE_RUNNING)
            {
                /* I will update the session search info here */
                if( searchResultCount > l_session->current_state.result_count )
                {
                    l_session->current_state.result_count = searchResultCount;

                    GSA_DBG_INFO(("maximum result count =%d total results got = %d",
                        l_session->settings.requested_max_results,
                        l_session->current_state.result_count));

                    if( l_session->current_state.result_count >=
                        l_session->settings.requested_max_results )
                    {/* I reached the max required result level, hence can mark this
                        session as complete. */
                      /* Should I also stop the plugins the way I do in the autocomplete case???
                         If required, please initiate self intiated stop from here */

                    }

                }

                /* Give callback to the client,
                   I guess I can send the same status directly, no need to convert
                   from one status to another otherwise change it here */
                switch(search_response.search_status)
                {
                    case GSA_SEARCH_STATUS_INITIATED:
                    case GSA_SEARCH_STATUS_IN_PROGRESS:
                    {
                        l_session->current_state.state = GSA_SEARCH_STATE_RUNNING;
                        break;
                    }
                    case GSA_SEARCH_STATUS_UNKNOWN:
                    {
                        /* GSA session state will be running
                            AND Please stop the alarm*/
                        l_session->current_state.state = GSA_SEARCH_STATE_RUNNING;
                        stop_the_alarm = GSA_TRUE;
                        break;
                    }
                    case GSA_SEARCH_STATUS_FAILED:
                    {
                        l_session->current_state.state = GSA_SEARCH_STATE_FAILED;
                        stop_the_alarm = GSA_TRUE;
                        break;
                    }
                    case GSA_SEARCH_STATUS_COMPLETE:
                    {
                        l_session->current_state.state = GSA_SEARCH_STATE_FINISHED;
                        stop_the_alarm = GSA_TRUE;
                        break;
                    }
                    case GSA_SEARCH_STATUS_INTERRUPTED:
                    {
                        l_session->current_state.state = GSA_SEARCH_STATE_INTERRUPTED;
                        stop_the_alarm = GSA_TRUE;
                        break;
                    }
                    default:
                    {
                        GSA_DBG_ERROR(("Unexpected Search Status being reported. Reported_status = %d", search_response.search_status));
                        break;
                    }
                }

                /*Once the  search is complete or the search is failed  stop the alarm if it is still running.......*/
                if(GSA_TRUE == stop_the_alarm )
                {
                    if(GSA_TRUE == l_session->alram_info.alarm_is_running)
                    {
                        GSA_INT_Cancel_Alarm(l_session->alram_info.alaram_handle);
                        l_session->alram_info.alarm_is_running = GSA_FALSE;
                        l_session->alram_info.alaram_handle = SYSTEMALARM_HANDLE_ILLEGAL;

                        /*Destroy the systemutil handle*/
                        if(GSA_INVALID_HANDLE != l_session->alram_info.alarm_user_cntx)
                        {
                            (void)GSA_DestroySysUtilHdlObjectAndHdl(&(l_session->alram_info.alarm_user_cntx));
                        }

                        if(GSA_INVALID_HANDLE != l_session->alram_info.alarm_client_time_out_user_cntx)
                        {
                            (void)GSA_DestroySysUtilHdlObjectAndHdl(&(l_session->alram_info.alarm_client_time_out_user_cntx));
                        }
                    }
                }

                if( NULL != l_session->client_callbacks.client_search_callback )
                {
                    /* Call client's callback */

                    /* Just for readability */

                    partial_thr_diff = l_session->current_state.result_count -
                                       l_session->current_state.prev_reported_partial_result_level;

                    if (GSA_SEARCH_STATUS_IN_PROGRESS == search_response.search_status)
                    {
                        if ((0U != l_session->settings.partial_threshold_value) &&
                            (partial_thr_diff >= l_session->settings.partial_threshold_value) )
                        {
                            search_response.search_status = GSA_SEARCH_STATUS_IN_PROGRESS;
                        /* I should be reporting the client only when partial threshold*/
                            /*This is to report only the GSA_SEARCH_STATUS_IN_PROGRESS */
                            /*is reached or search is complete GSA_SEARCH_STATUS_IN_PROGRESS*/
                            GSA_DBG_INFO(("Going to give the INPROGRESS status to clent"));
                            (void)l_session->client_callbacks.client_search_callback ( (GSA_OPERATION_HANDLE)user_cntx,
                                                                                 search_response,
                                                                                 GSA_INVALID_HANDLE,
                                                                               l_session->client_user_ctxt.search );
                            l_session->current_state.prev_reported_partial_result_level = l_session->current_state.result_count;
                        }
                    }
                    else
                    {
                        GSA_DBG_INFO(("The search status going to give to client = %d",
                                                                    search_response.search_status));
                        (void)l_session->client_callbacks.client_search_callback ( (GSA_OPERATION_HANDLE)user_cntx,
                                                                             search_response,
                                                                             GSA_INVALID_HANDLE,
                                                                           l_session->client_user_ctxt.search );

                    }
                }
                else
                {
                     GSA_DBG_ERROR(("No Client callback. Has registered Null Pointer!!!" ));
                }
            }
            else
            {
                if (l_session->current_state.state == GSA_SEARCH_STATE_STOP_INIT)
                {
                    GSA_DBG_INFO(("Ignore this Plug-in MGR callback as Stop Search has been initiated previously"));
                }
                else
                {
                    status = GSA_STATUS_NOT_OK;
                    GSA_DBG_ERROR(("Invalid Session State: %d\n", l_session->current_state.state));
                }
            }
        }
        else
        {
             GSA_DBG_ERROR(("Notification to inactive session. Happy Debugging."));
        }
    }

    if(l_session)
    {
        GSA_DBG_INFO(("[Output] Status = %d \n[State] Session_state (On exit) = %d", status, l_session->current_state.state));
    }

    GSA_DBG_EXIT(status);

    return status;
}


/*******************************************************************************
*
*  Function Name : GSA_SESSMGR_NotifyStopSearchBeforeCloseCBFunc
*
*******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*
*  \return
*
*******************************************************************************/
static GSA_BASIC_STATUS GSA_SESSMGR_NotifyStopSearchBeforeCloseCBFunc ( GSA_PLUGINMGR_INSTANCE pluginmgr_instance,
                                                                        GSA_SEARCH_STOP_STATUS stop_status,
                                                                        GSA_USER_COOKIE user_cntx)
{
    GSA_BASIC_STATUS status = GSA_STATUS_INVALID_PARAM;
    GSA_SESSMGR_SEARCH_STOP_PARAM *l_stop_param = NULL;
    GSA_SESSMGR_SEARCH_CLOSE_PARAM *l_close_param = NULL;   /* Need to pass to get the session destroyed */
    GSA_SESSION *l_session = NULL;
    SYSTEM_STATUS util_status = SYSTEMUTIL_STATUS_FAILED;

    GSA_DBG_ENTER(("GSA_SESSMGR_NotifyStopSearchBeforeCloseCBFunc"));

    GSA_DBG_INFO(("[Input] Stop_status = %d\n [Input] user_cntx = %d", stop_status, user_cntx));

    util_status = SYSTEMUTIL_HDL_GetObject(user_cntx, (void **) &l_stop_param);

    if( (SYSTEMUTIL_STATUS_OK == util_status) && (NULL != l_stop_param) )
    {
        l_session = GSA_SESSMGR_DecodeUniqueHandle(l_stop_param->search_handle);

        status = GSA_STATUS_OK;
        /* Mark Session as stopped */
        l_session->current_state.state = GSA_SEARCH_STATE_INTERRUPTED;

        util_status = SYSTEMUTIL_HDL_GetObject(l_stop_param->user_ctx, (void **) &l_close_param);

        if( (SYSTEMUTIL_STATUS_OK == util_status) && (NULL != l_close_param) )
        {
            GSA_SESSMGR_RelinquishSearchSession(l_close_param);
        }
        /*Destroy the systemutil handle*/
        if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HDL_Destroy(l_stop_param->user_ctx))
        {
            GSA_DBG_ERROR(("SYSTEMUTIL_HDL_Destroy failed"));
            status = GSA_STATUS_NOT_OK;
        }
        /*Destroy the systemutil handle*/
        if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HDL_Destroy(user_cntx))
        {
            GSA_DBG_ERROR(("SYSTEMUTIL_HDL_Destroy failed"));
            status = GSA_STATUS_NOT_OK;
        }
    }
    GSA_DBG_INFO(("[Output] status = %d", status));
    GSA_DBG_EXIT(status);
    return status;
}


/*******************************************************************************
*
*  Function Name : GSA_SESSMGR_NotifyStopSearchCBFunc
*
*******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*
*  \return
*
*******************************************************************************/
static GSA_BASIC_STATUS GSA_SESSMGR_NotifyStopSearchCBFunc (GSA_PLUGINMGR_INSTANCE pluginmgr_instance,
                                                            GSA_SEARCH_STOP_STATUS stop_status,
                                                            GSA_USER_COOKIE user_cntx)
{
    GSA_BASIC_STATUS status = GSA_STATUS_INVALID_PARAM;
    GSA_SESSMGR_SEARCH_STOP_PARAM *pStop_search_param = NULL;
    GSA_SESSION *l_sess_handle = NULL;
    SYSTEM_STATUS util_status = SYSTEMUTIL_STATUS_FAILED;

    GSA_DBG_ENTER(("GSA_SESSMGR_NotifyStopSearchCBFunc"));

    GSA_DBG_INFO(("[Input] Stop_status = %d \n [Input] pluginmgr_instance = 0x%X", stop_status, pluginmgr_instance));

    util_status = SYSTEMUTIL_HDL_GetObject(user_cntx, (void **) &pStop_search_param);

    if( (SYSTEMUTIL_STATUS_OK == util_status) && (NULL != pStop_search_param) )
    {
        GSA_DBG_INFO(("Address of pStop_search_param = 0X%X",pStop_search_param));

        l_sess_handle = GSA_SESSMGR_DecodeUniqueHandle(pStop_search_param->search_handle);

        if (NULL != l_sess_handle)
        {
            if ((l_sess_handle->pluginmgr_instance == pluginmgr_instance) &&
                (l_sess_handle->current_state.state == GSA_SEARCH_STATE_STOP_INIT))
            {/* Just for extra protection :) */
                l_sess_handle->current_state.state = GSA_SEARCH_STATE_INTERRUPTED;
                status = GSA_STATUS_OK;
            }

            /* Notify Client */
            if(NULL != pStop_search_param->client_stop_search_cb)
            {
                (void)pStop_search_param->client_stop_search_cb((GSA_OPERATION_HANDLE)pStop_search_param->search_handle,
                                                             stop_status,
                                                             pStop_search_param->user_ctx);
            }
            else
            {
                GSA_DBG_ERROR(("pStop_search_param->client_stop_search_cb is NULL"));
            }
        }
        else
        {
            GSA_DBG_ERROR(("l_sess_handle is NULL"));
        }


        /*Destroy the systemutil handle*/
        if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HDL_Destroy(user_cntx))
        {
            GSA_DBG_ERROR(("SYSTEMUTIL_HDL_Destroy failed"));
        }

        GSA_PORT_free(pStop_search_param);
    }

    GSA_DBG_INFO(("[Output] status = %d \n", status));
    GSA_DBG_EXIT(status);
    return status;
}


/*******************************************************************************
*
*  Function Name : GSA_SESSMGR_CleanUp
*
*******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*
*  \return
*
*******************************************************************************/
static GSA_BASIC_STATUS GSA_SESSMGR_CleanUp(GSA_SESSION *sess_handle)
{
    /* An utility to clean-up the session */
    GSA_BASIC_STATUS status = GSA_STATUS_INVALID_PARAM;

    if( NULL!= sess_handle )
    {
        status = GSA_STATUS_OK;

        if( GSA_INVALID_HANDLE != sess_handle->listmgr_instance )
        {
            (void)GSA_LISTMGR_DestroyInstance( sess_handle->listmgr_instance );
             sess_handle->listmgr_instance = GSA_INVALID_HANDLE;
        }
        if( GSA_INVALID_HANDLE != sess_handle->pluginmgr_instance )
        {
            (void)GSA_PLUGINMGR_DestroyInstance( sess_handle->pluginmgr_instance );
            sess_handle->pluginmgr_instance = GSA_INVALID_HANDLE;
        }
        if(GSA_INVALID_HANDLE != sess_handle->search_criteria)
        {
            (void)GSA_PARAMMGR_ParameterBagDestroy(sess_handle->search_criteria);
            sess_handle->search_criteria = GSA_INVALID_HANDLE;
        }
    }
    return status;
}

/****************************************************************************
*
*  Function Name : GSA_SESSMGR_CreateUniqueHandle
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
/* Unique handle given will have
   LSB byte    - Index in the handles list, Helping quicker Decoding
   3 MSB bytes - Unique number, hence helping each handle generated to be unique and also helps
                 in identifying closed handles if passed */
static GSA_BASIC_STATUS GSA_SESSMGR_CreateUniqueHandle ( __IN__ void      *real_handle,
                                                              __OUT__ uint32_t *unique_handle )
{
    static uint8_t first_call = (uint8_t)TRUE;
    static uint32_t unique_num = 0U;
    uint32_t l_index;
    GSA_BASIC_STATUS status = GSA_STATUS_OUT_OF_RESOURCE;

    GSA_DBG_ENTER(("GSA_SESSMGR_CreateUniqueHandle"));

    if( (uint8_t)TRUE == first_call )
    {
        GSA_DBG_INFO(("First call going to intialise"));
        /* Its the first call, lets initialize */
        for( l_index = 0U; l_index < GSA_SESSMGR_MAX_UNIQUE_HANDLES; l_index++ )
        {
            f_gsa_sessmgr_handle_list[l_index].state       = GSA_FREE;
            f_gsa_sessmgr_handle_list[l_index].real_handle = NULL;
        }
        first_call = (uint8_t)FALSE;
    }

    if( (NULL != unique_handle) &&
        (NULL != real_handle) )
    {
        for(l_index = 0U; l_index < GSA_SESSMGR_MAX_UNIQUE_HANDLES; l_index++)
        {
            GSA_DBG_INFO(("Index = %d state = %d",l_index, f_gsa_sessmgr_handle_list[l_index].state));
            if( GSA_FREE == f_gsa_sessmgr_handle_list[l_index].state )
            {
                GSA_DBG_INFO(("Got a hanlde as free.. index = %d",l_index));
                status = GSA_STATUS_OK;
                unique_num++;

                *unique_handle = (uint32_t)(((unique_num<<8U)&0xFFFFFF00U) | (l_index & 0x000000FFU));

                f_gsa_sessmgr_handle_list[l_index].state         = GSA_ALLOCATED;
                f_gsa_sessmgr_handle_list[l_index].real_handle   = real_handle;
                f_gsa_sessmgr_handle_list[l_index].unique_handle = *unique_handle;
                break;
            }
        }
        GSA_DBG_INFO(("unique_handle created = 0X%X",*unique_handle));
        if( (l_index == (GSA_SESSMGR_MAX_UNIQUE_HANDLES - 1U))
                                                            &&
                                    (  GSA_STATUS_OK != status) )
        {
            GSA_DBG_ERROR(("No more handles left........"));
        }
    }
    else
    {
        GSA_DBG_ERROR(("Invalid params"));
        status = GSA_STATUS_INVALID_PARAM;
    }
    GSA_DBG_EXIT(status);
    return status;
}

/****************************************************************************
*
*  Function Name : GSA_SESSMGR_DecodeUniqueHandle
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
/* Making not to return status to make its usage easy */
static void* GSA_SESSMGR_DecodeUniqueHandle ( __IN__ uint32_t unique_handle )
{
    uint32_t l_index;
    void *ret_handle = NULL;

    GSA_DBG_ENTER(("GSA_SESSMGR_DecodeUniqueHandle"));

    l_index = (unique_handle & 0x000000FFU); /* Lot of unnecessary zeroes? To stress the bit positions */

    if(l_index < GSA_SESSMGR_MAX_UNIQUE_HANDLES)
    { /* Bound checking */
        if( (f_gsa_sessmgr_handle_list[l_index].state == GSA_ALLOCATED) &&
            (f_gsa_sessmgr_handle_list[l_index].unique_handle == unique_handle) )
        {
            ret_handle = f_gsa_sessmgr_handle_list[l_index].real_handle;
        }
        else
        {
            GSA_DBG_ERROR(("Can't decode handle. MSG:: %s",
                      ( GSA_ALLOCATED == f_gsa_sessmgr_handle_list[l_index].state ) ?
                      "Id verify mismatch" : "Unallocated handle or freed handle" ));
        }
    }
    else
    {
        GSA_DBG_ERROR(("Out of range. Bound checking failed, l_index = %d", l_index));
    }
    GSA_DBG_EXIT(ret_handle);
    return ret_handle;
}

/****************************************************************************
*
*  Function Name : GSA_SESSMGR_DestroyUniqueHandle
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
static GSA_BASIC_STATUS GSA_SESSMGR_DestroyUniqueHandle ( __IN__ uint32_t unique_handle )
{
    uint32_t l_index = 0U;
    GSA_BASIC_STATUS status = GSA_STATUS_INVALID_PARAM;

    GSA_DBG_ENTER(("GSA_SESSMGR_DestroyUniqueHandle"));
    GSA_DBG_INFO(("unique_handle going to destroy=0X%X",unique_handle));

    l_index = (unique_handle & 0x000000FFU); /* Lot of unnecessary zeroes? To stress the bit positions */
    GSA_DBG_INFO(("l_index = %d",l_index));

    if(l_index < GSA_SESSMGR_MAX_UNIQUE_HANDLES)
    {/* Bound checking */
        if( GSA_ALLOCATED == f_gsa_sessmgr_handle_list[l_index].state )
        {
            GSA_DBG_INFO(("Going to free the handle with index %d",l_index));
            status = GSA_STATUS_OK;
            f_gsa_sessmgr_handle_list[l_index].state         = GSA_FREE;
            f_gsa_sessmgr_handle_list[l_index].unique_handle = GSA_INVALID_HANDLE;
            f_gsa_sessmgr_handle_list[l_index].real_handle   = NULL;
        }
        else
        {
            GSA_DBG_ERROR(("handle with %d index is not in allocated stae",l_index));
        }
    }
    GSA_DBG_EXIT(status);
    return status;
}

/*******************************************************************************
*
*  Function Name : GSA_SESSMGR_CreateInstance
*
*******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*
*  \return
*
*******************************************************************************/
static GSA_BASIC_STATUS GSA_SESSMGR_CreateInstance ( GSA_SESSIONMGR_SEARCH_INSTANCE *sess_mgr )
{
    GSA_BASIC_STATUS status = GSA_STATUS_INVALID_PARAM;
    uint32_t l_index;

    GSA_DBG_ENTER(("GSA_SESSMGR_CreateInstance"));

    GSA_DBG_INFO(("[Input] pSessMgr_handle = 0x%X", sess_mgr));
    if( NULL != sess_mgr )
    {
        (void)GSA_SESSMGR_SemLock();
        for( l_index = 0U; l_index < GSA_MAX_SEARCH_SESSIONS; l_index++ )
        {
            if( GSA_SESSION_STATE_FREE == l_session_instance[l_index].status )
            {
                status = GSA_STATUS_OK;
                l_session_instance[l_index].status                     = GSA_SESSION_STATE_UNINITIALIZED;
                l_session_instance[l_index].search_criteria            = GSA_INVALID_HANDLE;
                l_session_instance[l_index].listmgr_instance           = GSA_INVALID_HANDLE;
                l_session_instance[l_index].pluginmgr_instance         = GSA_INVALID_HANDLE;
                l_session_instance[l_index].current_state.result_count = 0U;
                l_session_instance[l_index].current_state.state        = GSA_SEARCH_STATE_INIT;
                l_session_instance[l_index].client_callbacks.client_search_callback = NULL;
                /* Initialize anything else required, later */

                status = GSA_SESSMGR_CreateUniqueHandle(&l_session_instance[l_index],&l_session_instance[l_index].handle);
                if(GSA_STATUS_OK == status)
                {
                    *sess_mgr = l_session_instance[l_index].handle;
                }
                else
                {
                    l_session_instance[l_index].status = GSA_SESSION_STATE_FREE;
                    *sess_mgr = GSA_INVALID_HANDLE;
                }
                break;
            }
        }
        (void)GSA_SESSMGR_SemUnlock();
    }
    GSA_DBG_INFO(("[Output] Status = %d", status));
    GSA_DBG_EXIT(status);
    return status;
}
/*********************************************************************************/
static GSA_BASIC_STATUS GSA_SESSMGR_Query_CreateInstance ( GSA_SESSIONMGR_QUERY_INSTANCE *sess_mgr )
{
    GSA_BASIC_STATUS status = GSA_STATUS_INVALID_PARAM;
    uint32_t l_index;

    GSA_DBG_ENTER(("GSA_SESSMGR_Query_CreateInstance"));

    GSA_DBG_INFO(("[Input] pSessMgr_handle = 0x%X", sess_mgr));
    if( NULL != sess_mgr )
    {
        (void)GSA_SESSMGR_SemLock();
        for( l_index = 0U; l_index < GSA_MAX_SEARCH_SESSIONS; l_index++ )
        {
            if( GSA_SESSION_STATE_FREE == f_query_session[l_index].state )
            {
                status = GSA_STATUS_OK;
                f_query_session[l_index].availability = GSA_ALLOCATED;
                f_query_session[l_index].state        = GSA_SESSION_STATE_UNINITIALIZED;
                f_query_session[l_index].query        = GSA_INVALID_HANDLE;

                status = GSA_SESSMGR_CreateUniqueHandle(&f_query_session[l_index],&f_query_session[l_index].handle);
                if(GSA_STATUS_OK == status)
                {
                    *sess_mgr = f_query_session[l_index].handle;
                }
                else
                {
                    f_query_session[l_index].state = GSA_SESSION_STATE_FREE;
                    *sess_mgr = GSA_INVALID_HANDLE;
                }
                break;
            }
        }
        (void)GSA_SESSMGR_SemUnlock();
    }
    GSA_DBG_INFO(("[Output] Status = %d", status));
    GSA_DBG_EXIT(status);
    return status;
}

/*******************************************************************************
*
*  Function Name : GSA_SESSMGR_Initialize
*
*******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*
*  \return
*
*******************************************************************************/
static GSA_BASIC_STATUS GSA_SESSMGR_INT_SetSearchSettings( GSA_SESSION *session,
                                                           GSA_PARAMETER_BAG criteria )
{
    GSA_PARAMETER_BAG_PARAMETER param;
    GSA_SEARCH_CONFIGURATIONS   search_config;

    (void)GSA_PORT_memset(&search_config, 0, sizeof(GSA_SEARCH_CONFIGURATIONS));

    param.data.aggr_data.pData    = &search_config;
    param.data.aggr_data.data_len = sizeof(GSA_SEARCH_CONFIGURATIONS);
    param.type                    = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
    param.sources                 = GSA_SEARCH_SOURCE_ALL;
    param.validity                = GSA_PARAMETER_INVALID;

    (void)GSA_PARAMMGR_ParameterBagGetParameter( criteria,
                                           &param,
                                           1U );
    if( GSA_PARAMETER_INVALID != param.validity)
    {
        session->settings.requested_max_results   = search_config.max_results_req;
        session->settings.partial_threshold_value = search_config.partial_threshold;
    }
    else
    {
        session->settings.requested_max_results   = 0xEFFFFFFFU;
        session->settings.partial_threshold_value = 0U;
    }
    return GSA_STATUS_OK;
}


/****************************************************************************
*
*  Function Name : GSA_SESSMGR_INT_CheckValidityofSession
*
******************************************************************************/
/*!
*  \brief Validate the session.
*
*  \param[in]  : GSA_PARAMETER_BAG criteria_handle      : Param bag handle
*  \param[in]  : GSA_PLUGINMGR_INSTANCE pluginmgr_handle: pluginmgr handle
*  \param[out] : bool *is_session_valid                         : Validity flag
*  \return     : #GSA_STATUS_OK     : success
*                #GSA_STATUS_NOT_OK : Failure
*
******************************************************************************/
static GSA_BASIC_STATUS GSA_SESSMGR_INT_CheckValidityofSession(
    GSA_PARAMETER_BAG criteria_handle,
    GSA_PLUGINMGR_INSTANCE pluginmgr_handle,
    bool *is_session_valid)
{
    GSA_BASIC_STATUS status = GSA_STATUS_NOT_OK;
    uint32_t                    num_sublists = 0;
    GSA_PARAMETER_BAG_PARAMETER l_parambag;

    GSA_DBG_ENTER(("GSA_SESSMGR_INT_CheckValidityofSession"));

    if(NULL != is_session_valid)
    {
        *is_session_valid = FALSE;
    }

    if(NULL == is_session_valid)
    {
        /* Null pointer */
        GSA_DBG_ERROR(("Null input"));
    }
    else if(GSA_STATUS_OK != (status = GSA_PLUGINMGR_GetNumResultLists(pluginmgr_handle,&num_sublists)) )
    {
        GSA_DBG_ERROR(("GSA_PLUGINMGR_GetNumResultLists Failed with status = %d", status));
    }
    else if(GSA_SINGLE_PLUGIN_VALUE == num_sublists)
    {
        /* Only one plugin is available, hence other condition
         * check is not required as of now. If it is required, needs to be added later.
         */
        *is_session_valid = TRUE;
        GSA_DBG_INFO(("Only one plugin is available"));
    }
    else if(GSA_NO_PLUGIN_VALUE == num_sublists)
    {
        /* No plug-in is available for search, Event though this conidtion is already handled,
         * it is better to handle here also
         */
        GSA_DBG_ERROR(("No plug-in is available for search"));
    }
    else
    {
        (void)GSA_PORT_memset(&l_parambag, 0, sizeof(GSA_PARAMETER_BAG_PARAMETER));

        l_parambag.type     = GSA_PARAM_TYPE_CAROUSEL_MODE;
        l_parambag.validity = GSA_PARAMETER_INVALID;
        l_parambag.sources  = GSA_SEARCH_SOURCE_ALL;

        status = GSA_PARAMMGR_ParameterBagGetParameter( criteria_handle,
                                                        &l_parambag,
                                                        1U );
        /*
         * If the parameter is not set, this function will return error.
         * Hence below condition is not required.
         *
         * if(GSA_STATUS_OK != status)
         * {
         *    GSA_DBG_ERROR(("GSA_PARAMMGR_ParameterBagGetParameter Failed with status = %d", status));
         *    break;
         * }
         */

        if((GSA_PARAMETER_VALID == l_parambag.validity) &&
           (GSA_CAROUSEL_MODE_ON == (GSA_CAROUSEL_MODE)l_parambag.data.int_value))
        {
            /* GSA_CAROUSEL_MODE_ON (circular navigation) is applicable only for single plug-in case */
            GSA_DBG_ERROR(("GSA_CAROUSEL_MODE_ON is applicable only for single plug-in case"));
        }
        else
        {
            (void)GSA_PORT_memset(&l_parambag, 0, sizeof(GSA_PARAMETER_BAG_PARAMETER));

            l_parambag.type     = GSA_PARAM_TYPE_JUMP_STRING;
            l_parambag.validity = GSA_PARAMETER_INVALID;
            l_parambag.sources  = GSA_SEARCH_SOURCE_ALL;

            status = GSA_PARAMMGR_ParameterBagGetParameter( criteria_handle,
                                                            &l_parambag,
                                                            1U );
            /*
             * If the parameter is not set, this function will return error.
             * Hence below condition is not required.
             *
             * if(GSA_STATUS_OK != status)
             * {
             *    GSA_DBG_ERROR(("GSA_PARAMMGR_ParameterBagGetParameter Failed with status = %d", status));
             *    break;
             * }
             */

            if(GSA_PARAMETER_VALID == l_parambag.validity)
            {
                /* JUMP_STRING is applicable only for single plug-in case */
                GSA_DBG_ERROR(("JUMP_STRING is applicable only for single plug-in case"));
            }
            else
            {
                /* Some more conditions can be added here whenever it is required */

                /* All conditions are met, we can consider as valid */
                *is_session_valid = TRUE;
                status = GSA_STATUS_OK;
            }
        }
    }


    if(NULL != is_session_valid)
    {
        GSA_DBG_INFO(("is_session_valid = %d", *is_session_valid ));
    }

    GSA_DBG_EXIT(status);

    return status;
}


/*******************************************************************************
*
*  Function Name : GSA_SESSMGR_SearchSessionInitialize
*
*******************************************************************************/
/*!
*  \brief     : Initialise the search session
*
*  \param[in] : const GSA_SESSMGR_SEARCH_START_PARAM *payload : search start params
*
*  \return    : #GSA_STATUS_OK : Success
*               Not equal to #GSA_STATUS_OK : Failure
*******************************************************************************/
static GSA_BASIC_STATUS GSA_SESSMGR_SearchSessionInitialize( const GSA_SESSMGR_SEARCH_START_PARAM *payload )
{
    GSA_BASIC_STATUS status = GSA_STATUS_INVALID_PARAM;
    GSA_SESSION *l_sess_handle = NULL;
    GSA_LISTMGR_INITDATA list_init_data;
    GSA_PARAMETER_BAG_PARAMETER l_parambag;
    GSA_SEARCH_CONFIGURATIONS   l_search_config;
    GSA_BASIC_STATUS            fun_status;
    GSA_CAROUSEL_MODE           crousel_mode = GSA_CAROUSEL_MODE_OFF;
    bool                        is_session_valid = FALSE;

    GSA_DBG_ENTER(("GSA_SESSMGR_SearchSessionInitialize"));

    if(NULL != payload)
    {
        l_sess_handle  = GSA_SESSMGR_DecodeUniqueHandle(payload->session_instance);

        if( NULL != l_sess_handle )
        {
            if( GSA_INVALID_HANDLE != payload->search_criteria )
            {


                /* A copy of search criteria bag was already created and given and
                   I don't expect myself to copy it here... */
                                /* Lets get search criteria */
                l_sess_handle->search_criteria = payload->search_criteria;
                status = GSA_STATUS_OK;
            }

            if( GSA_STATUS_OK == status )
            {
                /* Need to get this data from PARAMMGR and then set - Finalize the
                   format in PARAMMGR and then implement here */

                l_parambag.validity                = GSA_PARAMETER_INVALID;
                l_parambag.data.aggr_data.pData    = &l_search_config;
                l_parambag.data.aggr_data.data_len = sizeof(GSA_SEARCH_CONFIGURATIONS);
                l_parambag.type                    = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
                l_parambag.sources                 = GSA_SEARCH_SOURCE_ALL;

                status = GSA_PARAMMGR_ParameterBagGetParameter( payload->search_criteria,
                                                                &l_parambag,
                                                                1U );
                if(GSA_PARAMETER_INVALID == l_parambag.validity)
                {
                    GSA_DBG_ERROR(("Failed to get user search config." ));
                    status = GSA_STATUS_NOT_OK;
                }
                else
                {
                    (void)GSA_SESSMGR_INT_SetListInitData( &list_init_data,
                                                     &l_search_config);

                    status = GSA_LISTMGR_CreateInstance( &(l_sess_handle->listmgr_instance),
                                                         &(list_init_data));
                }

                if(GSA_STATUS_OK != status)
                {
                    GSA_DBG_ERROR(("GSA_LISTMGR_CreateInstance Failed with status = %d", status));
                }
            }

            if( GSA_STATUS_OK == status )
            {   /* (CQ01143779) */
                (void)GSA_PORT_memset(&l_parambag, 0, sizeof(GSA_PARAMETER_BAG_PARAMETER));

                l_parambag.type     = GSA_PARAM_TYPE_CAROUSEL_MODE;
                l_parambag.validity = GSA_PARAMETER_INVALID;
                l_parambag.sources  = GSA_SEARCH_SOURCE_ALL;

                status = GSA_PARAMMGR_ParameterBagGetParameter( payload->search_criteria,
                                                                &l_parambag,
                                                                1U );
                if((GSA_PARAMETER_VALID == l_parambag.validity) && (GSA_STATUS_OK == status))
                {
                    /* Update the pointer with valid value */
                    crousel_mode       = (GSA_CAROUSEL_MODE)l_parambag.data.int_value;
                }

                status = GSA_LISTMGR_INT_SetCarouselMode( l_sess_handle->listmgr_instance,
                                                          crousel_mode);
            }

            if( GSA_STATUS_OK == status )
            {
                status = GSA_PLUGINMGR_CreateSearchInstance( &(l_sess_handle->pluginmgr_instance),
                                                             l_sess_handle->search_criteria,
                                                             GSA_PLUGINMGR_SEARCH_TYPE_SEARCH );
                if(GSA_STATUS_OK != status)
                {
                    GSA_DBG_ERROR(("GSA_PLUGINMGR_CreateSearchInstance Failed with status = %d", status));
                }
            }
            /* (CQ01143779) */
            if( GSA_STATUS_OK == status )
            {
                status= GSA_SESSMGR_INT_CheckValidityofSession(payload->search_criteria,
                                                               l_sess_handle->pluginmgr_instance,
                                                               &is_session_valid);
                if(GSA_STATUS_OK != status)
                {
                    GSA_DBG_ERROR(("GSA_SESSMGR_INT_CheckValidityofSession Failed with status = %d", status));
                }

                if(!is_session_valid)
                {
                    /* Session is not valid, hence it is considered as failure */
                    status = GSA_STATUS_NOT_OK;
                    GSA_DBG_ERROR(("Session is not valid"));
                }
            }

            if( GSA_STATUS_OK == status )
            {
                l_sess_handle->client_callbacks.client_search_callback = payload->client_search_callback;
                l_sess_handle->client_user_ctxt.search                 =  payload->client_user_ctxt;
                l_sess_handle->current_state.result_count = 0U;
                l_sess_handle->alram_info.alaram_handle = 0U;
                l_sess_handle->alram_info.alarm_is_running = GSA_FALSE;
                l_sess_handle->alram_info.alaram_handle = SYSTEMALARM_HANDLE_ILLEGAL;

                l_sess_handle->current_state.state        = GSA_SEARCH_STATE_RUNNING;
                fun_status = GSA_SESSMGR_INT_SetSearchSettings( l_sess_handle,
                                                   payload->search_criteria );
                fun_status= fun_status;
            }
            else
            {
                l_sess_handle->current_state.state        = GSA_SEARCH_STATE_FAILED;
            }

            if(status == GSA_STATUS_OK)
            {
                /* Update search retrieval type from global */
                l_sess_handle->search_retrieval_behaviour = g_search_plugin_retrieval_behaviour;

                /* Assign inital retrieval state */
                l_sess_handle->search_retrieval_state = GSA_SEARCH_RETRIEVAL_STATE_INIT;

                /* Mark session as ready and complete */
                l_sess_handle->status = GSA_SESSION_STATE_ALLOCATED;

                /* Initialize the retrieval timeout value */
                l_sess_handle->retrieval_time_out_limit = 0;
            }
            else
            {
                fun_status = GSA_SESSMGR_CleanUp(l_sess_handle);
                fun_status = fun_status;

            }
        }
    }
    GSA_DBG_INFO(("[Output] status = %d", status ));
    GSA_DBG_EXIT(status);
    return status;
}


/*******************************************************************************
*
*  Function Name : GSA_SESSMGR_StartSearchHandler
*
*******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*
*  \return
*
*******************************************************************************/
static void GSA_SESSMGR_StartSearchHandler ( GSA_INT_WORKER_THREAD_PAYLOAD_TYPE payload_type,
                                             void* pHandler_param )
{
    GSA_BASIC_STATUS status = GSA_STATUS_INVALID_PARAM;
    GSA_SESSION *l_sess_handle = NULL;
    GSA_SESSMGR_SEARCH_START_PARAM *payload = (GSA_SESSMGR_SEARCH_START_PARAM *)pHandler_param;
    GSA_SYS_ALRAM_TIMEOUT_CONFIG alarm_config;
    GSA_SEARCH_CONFIGURATIONS   l_search_config;
    GSA_PARAMETER_BAG_PARAMETER l_parambag;
    GSA_SESSMGR_SEARCH_STOP_PARAM *pStop_search_param = NULL;
    GSA_SESSMGR_SEARCH_TIME_OUT_CLIENT_INFO *pTimeOutClientInfo = NULL;
    GSA_SEARCH_RESPONSE search_response = {GSA_SEARCH_STATUS_UNDEF, GSA_ERROR_SOURCE_UNDEF, GSA_ERROR_ID_UNDEF, SYSTEMSTRING_NULL_HANDLE};
    SYSTEMUTIL_HDL_Handle_t        pTime_out_client_info_user_cntx_handle = SYSTEMUTIL_INVALID_HANDLE;
    SYSTEMUTIL_HDL_Handle_t        pStop_search_param_user_cntx_handle = SYSTEMUTIL_INVALID_HANDLE;

    GSA_DBG_ENTER(("GSA_SESSMGR_StartSearchHandler"));

    if( NULL != payload )
    {
        GSA_DBG_INFO(("[Input] Session_instance = 0x%X", payload->session_instance));

        l_sess_handle = (GSA_SESSION *)GSA_SESSMGR_DecodeUniqueHandle(payload->session_instance);
        /* Lets try to initialize this session, and then attempt to start the search
           on this session */
        status = GSA_SESSMGR_SearchSessionInitialize( payload );
        if( GSA_STATUS_OK == status )
        {
            /*l_sess_handle = (GSA_SESSION *)payload->session_instance;*/
            if( NULL != l_sess_handle )
            {
                status = GSA_PLUGINMGR_StartSearch( l_sess_handle->pluginmgr_instance,
                                                    GSA_SESSMGR_NotifyResultCBFuncs,
                                                    (GSA_USER_COOKIE)payload->session_instance );

                if( GSA_STATUS_OK == status )
                {
                    /*CQ:986439 - Crash seen in GSA becasue of not NULL check*/
                    if(NULL != payload->client_search_callback)
                    {
                        search_response.search_status = GSA_SEARCH_STATUS_INITIATED;
                        (void)payload->client_search_callback ( payload->session_instance,
                                                      search_response,      /* OK as of now, I can't promoise anything more */
                                                      GSA_INVALID_HANDLE,
                                                      payload->client_user_ctxt );
                    }
                    GSA_DBG_INFO(( "Pluginmgr_SearchStart Success" ));

                    (void)GSA_PORT_memset(&l_search_config, 0, sizeof(GSA_SEARCH_CONFIGURATIONS));

                    /*Get the search configuraion to get the time out value*/
                    l_parambag.validity                = GSA_PARAMETER_INVALID;
                    l_parambag.data.aggr_data.pData    = &l_search_config;
                    l_parambag.data.aggr_data.data_len = sizeof(GSA_SEARCH_CONFIGURATIONS);
                    l_parambag.type                    = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
                    l_parambag.sources                 = GSA_SEARCH_SOURCE_ALL;

                    status = GSA_PARAMMGR_ParameterBagGetParameter( payload->search_criteria,
                                                                &l_parambag,
                                                                1U );
                    if(GSA_PARAMETER_INVALID == l_parambag.validity)
                    {
                        GSA_DBG_ERROR(("Failed to read the time out value from the earch configuration..."));
                        status = GSA_STATUS_NOT_OK;
                    }
                    else
                    {
                        GSA_DBG_INFO(("The configured timeout = %d",l_search_config.time_out_limit));

                        if(l_search_config.time_out_limit)
                        {
                            /* Storing search timeout value as retrieval timeout value */
                            l_sess_handle->retrieval_time_out_limit = l_search_config.time_out_limit;

                            pTimeOutClientInfo = (GSA_SESSMGR_SEARCH_TIME_OUT_CLIENT_INFO*)
                            GSA_PORT_malloc(sizeof(GSA_SESSMGR_SEARCH_TIME_OUT_CLIENT_INFO));

                            pTimeOutClientInfo ->client_search_Cb = payload->client_search_callback;
                            pTimeOutClientInfo ->user_ctx =payload->client_user_ctxt;

                            pStop_search_param = (GSA_SESSMGR_SEARCH_STOP_PARAM*)
                                                  GSA_PORT_malloc(sizeof(GSA_SESSMGR_SEARCH_STOP_PARAM));
                            GSA_DBG_INFO(("Address of pStop_search_param = 0X%X",pStop_search_param));
                            if(pStop_search_param)
                            {
                                if( (GSA_STATUS_OK == GSA_CreateSysUtilHandle((void *)pTimeOutClientInfo,&pTime_out_client_info_user_cntx_handle))
                                    && (SYSTEMUTIL_INVALID_HANDLE != pTime_out_client_info_user_cntx_handle) )
                                {
                                    (void)GSA_PORT_memset(pStop_search_param, 0, sizeof(GSA_SESSMGR_SEARCH_STOP_PARAM));
                                    /*Form the stop handler msg*/
                                    pStop_search_param->search_handle           = payload->session_instance;
                                    pStop_search_param->client_stop_search_cb   = GSA_Search_Timeout_Stop;
                                    pStop_search_param->sess_mgr_stop_search_CB = GSA_SESSMGR_NotifyStopSearchCBFunc;   /* This is the callback when called for stoping search */
                                    pStop_search_param->user_ctx                = pTime_out_client_info_user_cntx_handle;
                                    pStop_search_param->alarm_trigger           = TRUE;
                                }

                                if( (GSA_STATUS_OK == GSA_CreateSysUtilHandle((void *)pStop_search_param,&pStop_search_param_user_cntx_handle)) &&
                                    (SYSTEMUTIL_INVALID_HANDLE != pStop_search_param_user_cntx_handle) )
                                {
                                    /*set the alram*/
                                    alarm_config.alarm_callback = GSA_Search_Alarm_CallBack;
                                    alarm_config.pUsr_cnxt      = payload->session_instance;
                                    alarm_config.timeout        = l_search_config.time_out_limit;

                                    /*Make the alaram handle to zero and clear the flag beofre creating it */
                                    l_sess_handle->alram_info.alaram_handle = 0U;
                                    l_sess_handle->alram_info.alarm_is_running = GSA_FALSE;
                                    l_sess_handle->alram_info.alaram_handle = SYSTEMALARM_HANDLE_ILLEGAL;

                                    GSA_INT_Set_Alarm(&alarm_config,&l_sess_handle->alram_info.alaram_handle);
                                    if(l_sess_handle->alram_info.alaram_handle != SYSTEMALARM_HANDLE_ILLEGAL)
                                    {

                                            l_sess_handle->alram_info.alarm_is_running = GSA_TRUE;
                                            /*Saving the systemutil handles created could not be destroyed in case CB didnt come */
                                            l_sess_handle->alram_info.alarm_user_cntx = pStop_search_param_user_cntx_handle;
                                            l_sess_handle->alram_info.alarm_client_time_out_user_cntx = pTime_out_client_info_user_cntx_handle;
                                           GSA_DBG_INFO(("Alarm started...."));
                                    }
                                }
                            }
                        }
                        else
                        {
                            GSA_DBG_INFO(("Time out value is zero... no alarm is going to set..."));
                        }
                    }
                }
                else
                {
                    l_sess_handle->current_state.state = GSA_SEARCH_STATE_FAILED;
                    GSA_DBG_ERROR(("Failed to initiate search in plugin manager.Status: %d", status));
                }
            }
            else
            {
                status = GSA_STATUS_NOT_OK;
            }
        }

        if(GSA_STATUS_OK != status)
        {
            /*CQ:986439 - Crash seen in GSA becasue of not NULL check*/
            if(NULL != payload->client_search_callback)
            {
                search_response.search_status = GSA_SEARCH_STATUS_FAILED;
                (void)payload->client_search_callback ( payload->session_instance,
                                              search_response,
                                              GSA_INVALID_HANDLE,       /* I don't have much to say, its just that, sorry I screwed up and search failed */
                                              payload->client_user_ctxt );
            }

            GSA_DBG_ERROR(("Session Mgr Initialization failed. Status: %d", status));

            /*(void)GSA_SESSMGR_DestroyInstance(l_sess_handle);
            status = GSA_SESSMGR_DestroyUniqueHandle(payload->session_instance);
            if (status != GSA_STATUS_OK)
            {
                GSA_DBG_ERROR(("Session Mgr GSA_SESSMGR_DestroyUniqueHandle failed. Status: %d", status));
            }*/
        }
        (void)GSA_PORT_free((void *)payload);/*sankar*/
    }

    GSA_DBG_INFO(("[Int_Status] Status = %d", status));
    GSA_DBG_EXIT(0);
}


/*******************************************************************************
*
*  Function Name : GSA_SESSMGR_StopSearchHandler
*
*******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*
*  \return
*
*******************************************************************************/
static void GSA_SESSMGR_StopSearchHandler (GSA_INT_WORKER_THREAD_PAYLOAD_TYPE payload_type,
                                           void* pHandler_param)
{
    GSA_BASIC_STATUS status = GSA_STATUS_INVALID_PARAM;
    GSA_SESSION *l_sess_handle = NULL;
    GSA_SESSMGR_SEARCH_STOP_PARAM *pStop_search_param = (GSA_SESSMGR_SEARCH_STOP_PARAM *)pHandler_param;
    SYSTEMUTIL_HDL_Handle_t       stop_search_user_cntx_sysutil_handle = SYSTEMUTIL_INVALID_HANDLE;

    GSA_DBG_ENTER(("GSA_SESSMGR_StopSearchHandler"));

    GSA_DBG_INFO(("[Input] Session_handle = 0x%X", pStop_search_param->search_handle));

    if ((GSA_INT_WORKER_THREAD_PAYLOAD_TYPE_STOP_SEARCH == payload_type) &&
        (NULL != pStop_search_param))
    {
        l_sess_handle = GSA_SESSMGR_DecodeUniqueHandle(pStop_search_param->search_handle);

        if (l_sess_handle != NULL)
        {
            GSA_DBG_INFO(("Session_state = %d", l_sess_handle->current_state.state));

            if (l_sess_handle->alram_info.alarm_is_running == GSA_TRUE)
            {
                /* If stop is initiated other than by alarm then Alarm needs to be cancelled */
                if(pStop_search_param->alarm_trigger == FALSE)
                {
                    GSA_INT_Cancel_Alarm(l_sess_handle->alram_info.alaram_handle);

                    if(GSA_INVALID_HANDLE != l_sess_handle->alram_info.alarm_user_cntx)
                    {
                        (void)GSA_DestroySysUtilHdlObjectAndHdl(&(l_sess_handle->alram_info.alarm_user_cntx));
                    }

                    if(GSA_INVALID_HANDLE != l_sess_handle->alram_info.alarm_client_time_out_user_cntx)
                    {
                        (void)GSA_DestroySysUtilHdlObjectAndHdl(&(l_sess_handle->alram_info.alarm_client_time_out_user_cntx));
                    }
                }
                else
                {
                    /* If stop is triggered due to timeout then use alarm context handle. */
                    stop_search_user_cntx_sysutil_handle = (SYSTEMUTIL_HDL_Handle_t)l_sess_handle->alram_info.alarm_user_cntx;
                }
                l_sess_handle->alram_info.alarm_is_running = GSA_FALSE;
                l_sess_handle->alram_info.alaram_handle = SYSTEMALARM_HANDLE_ILLEGAL;
            }

            if((pStop_search_param->alarm_trigger == FALSE) ||
               ((l_sess_handle->current_state.state == GSA_SEARCH_STATE_INIT)||
                (l_sess_handle->current_state.state == GSA_SEARCH_STATE_RUNNING)))
            {
                l_sess_handle->client_callbacks.search_stop = pStop_search_param->client_stop_search_cb;
                l_sess_handle->client_user_ctxt.search_stop = pStop_search_param->user_ctx;

                /* If stop is triggered from application then create new handle and use it. */
                if(pStop_search_param->alarm_trigger == FALSE)
                {

                    GSA_CreateSysUtilHandle((void *)pStop_search_param, &stop_search_user_cntx_sysutil_handle);
                }

                if(SYSTEMUTIL_INVALID_HANDLE != stop_search_user_cntx_sysutil_handle)
                {
                    status = GSA_PLUGINMGR_StopSearch( l_sess_handle->pluginmgr_instance,
                                                       pStop_search_param->sess_mgr_stop_search_CB,  /* Contextual callback given by the caller */
                                                       (GSA_USER_COOKIE) stop_search_user_cntx_sysutil_handle );
                }

                if (status == GSA_STATUS_OK)
                {
                    l_sess_handle->current_state.state = GSA_SEARCH_STATE_STOP_INIT;
                }
            }

            if (GSA_STATUS_OK != status)
            {
                GSA_DBG_ERROR(("GSA Plugin Mgr Stop Search Failed. Status: %d", status));
            }
        }
    }
    GSA_DBG_INFO(("[Int_status] Exit_status = %d", status));
    GSA_DBG_EXIT(0);
}

/*******************************************************************************
*
*  Function Name :  GSA_SESSMGR_SearchAlarmCBHandler
*
*******************************************************************************/
/*!
*  \brief           This function will handle search start operation
*                   timeout scenario.
*
*  \param[in]       payload_type - Type of Payload to handler
*  \param[in]       pHandler_param - Payload corresponding to payload type.
*
*  \return          None
*
*******************************************************************************/
static void GSA_SESSMGR_SearchAlarmCBHandler( GSA_INT_WORKER_THREAD_PAYLOAD_TYPE payload_type,
                                                   void* pHandler_param )
{
    GSA_SESSION *l_srch_session = (GSA_SESSION *)pHandler_param;
    SYSTEM_STATUS sysutil_status = SYSTEMUTIL_STATUS_FAILED;
    void *p_stop_search_payload = NULL;

    GSA_DBG_ENTER(("GSA_SESSMGR_SearchAlarmCBHandler"));

    GSA_DBG_INFO((" l_srch_session = 0x%X", l_srch_session));

    if((NULL != l_srch_session) &&
       (GSA_TRUE == l_srch_session->alram_info.alarm_is_running))
    {
        if(GSA_INVALID_HANDLE != l_srch_session->alram_info.alarm_user_cntx)
        {
            sysutil_status = SYSTEMUTIL_HDL_GetObject(l_srch_session->alram_info.alarm_user_cntx,
                                                                 (void **) &p_stop_search_payload);

            if((SYSTEMUTIL_STATUS_OK == sysutil_status) &&
               (NULL != p_stop_search_payload))
            {
                GSA_SESSMGR_StopSearchHandler(payload_type, p_stop_search_payload);
            }
            else
            {
                GSA_DBG_ERROR(("Failed to stop Srch for alarm CB sysutil status 0x%x", sysutil_status));
            }
        }
        else
        {
            GSA_DBG_ERROR(("Invalid alarm CB user context"));
        }
    }

    GSA_DBG_EXIT(0);
}

/*******************************************************************************
*
*  Function Name : GSA_SESSMGR_RelinquishSearchSession
*
*******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*
*  \return
*
*******************************************************************************/
static void GSA_SESSMGR_RelinquishSearchSession( const GSA_SESSMGR_SEARCH_CLOSE_PARAM *pClose_param )
{

    GSA_SESSION *session = NULL;
    GSA_BASIC_STATUS status = GSA_STATUS_OK;

    GSA_DBG_ENTER(("GSA_SESSMGR_RelinquishSearchSession"));


    if( NULL != pClose_param )
    {
        session = GSA_SESSMGR_DecodeUniqueHandle(pClose_param->search_handle);

        GSA_DBG_INFO(("[Input] Session = 0x%X \n", pClose_param->search_handle ));
        if( NULL != session )
        {
            GSA_DBG_INFO(("[Input] Session_state = %d",session->current_state.state));

            switch(session->current_state.state)
            {
                case GSA_SEARCH_STATE_INTERRUPTED:
                case GSA_SEARCH_STATE_FAILED:
                case GSA_SEARCH_STATE_FINISHED:
                {
                    /* Release all the sub modules */
                    if( GSA_INVALID_HANDLE != session->listmgr_instance )
                    {
                        status = GSA_LISTMGR_DestroyInstance(session->listmgr_instance);
                        session->listmgr_instance = GSA_INVALID_HANDLE;
                        if(GSA_STATUS_OK != status)
                        {
                            GSA_DBG_ERROR(("GSA_LISTMGR_DestroyInstance failed, status = %d", status));
                        }
                    }
                    if( GSA_INVALID_HANDLE != session->pluginmgr_instance )
                    {
                        status = GSA_PLUGINMGR_DestroyInstance(session->pluginmgr_instance);
                        session->pluginmgr_instance = GSA_INVALID_HANDLE;
                        if(GSA_STATUS_OK != status)
                        {
                            GSA_DBG_ERROR(("GSA_PLUGINMGR_DestroyInstance failed, status = %d", status));
                        }
                    }
                    if( GSA_INVALID_HANDLE != session->search_criteria )
                    {
                        status = GSA_PARAMMGR_ParameterBagDestroy(session->search_criteria);
                        session->search_criteria = GSA_INVALID_HANDLE;
                        if(GSA_STATUS_OK != status)
                        {
                            GSA_DBG_ERROR(("GSA_PARAMMGR_ParameterBagDestroy failed, status = %d", status));
                        }
                    }

                    /* Clean-up the session, Lock is only necessary here */
                    (void)GSA_SESSMGR_SemLock();

                    (void)GSA_PORT_memset(session, 0, sizeof(GSA_SESSION));   /* Or should I reset member by member and hence increase my LOC? :) */
                    session->status = GSA_SESSION_STATE_FREE;           /* Must do this... */

                    status = GSA_SESSMGR_DestroyUniqueHandle(pClose_param->search_handle);
                    if(GSA_STATUS_OK != status)
                    {
                        GSA_DBG_ERROR(("GSA_SESSMGR_DestroyUniqueHandle failed"));
                    }

                    (void)GSA_SESSMGR_SemUnlock();

                    if( NULL != pClose_param->close_search_cb )
                    {
                        (void)pClose_param->close_search_cb( (GSA_OPERATION_HANDLE) pClose_param->search_handle,
                                                       GSA_SEARCH_CLOSE_SUCCESS,
                                                       pClose_param->user_ctx);
                    }
                    else
                    {
                        GSA_DBG_ERROR(("Failed to call client_close_cb bcoz its NULL!!!"));
                    }
                    /*session->current_state.state = GSA_SEARCH_STATE_FINISHED;*/     /* Not required I think */
                    break;
                }
                default:
                {
                    GSA_DBG_ERROR(("Unexpected session_state, state = %d", session->current_state.state));
                    break;
                }
            }
        }
        else
        {
            GSA_DBG_ERROR(("Invalid session handle passed!!!"));
        }
        GSA_PORT_free((void *) pClose_param);
    }
    GSA_DBG_INFO(("[Int_status] exit_Status = %d", status));
    GSA_DBG_EXIT(0);
}


/*******************************************************************************
*
*  Function Name : GSA_SESSMGR_CloseSearchHandler
*
*******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*
*  \return
*
*******************************************************************************/
static void GSA_SESSMGR_CloseSearchHandler (GSA_INT_WORKER_THREAD_PAYLOAD_TYPE payload_type,
                                            void* pHandler_param)
{
    GSA_SESSMGR_SEARCH_STOP_PARAM *pStopHandlerParam = NULL;
    GSA_SESSMGR_SEARCH_CLOSE_PARAM *l_close_param = (GSA_SESSMGR_SEARCH_CLOSE_PARAM *)pHandler_param;
    GSA_SESSION *l_session = (GSA_SESSION *)NULL;
    SYSTEMUTIL_HDL_Handle_t close_search_user_cntx = SYSTEMUTIL_INVALID_HANDLE;

    GSA_DBG_ENTER(("GSA_SESSMGR_CloseSearchHandler"));


    if( NULL != l_close_param)
    {
        l_session = GSA_SESSMGR_DecodeUniqueHandle(l_close_param->search_handle);
        if( NULL != l_session)
        {
           GSA_DBG_INFO(("[Input]Session = 0x%X\n Session_state = %d", l_session, l_session->current_state.state));
           switch(l_session->current_state.state)
           {
               case GSA_SEARCH_STATE_FINISHED:
               case GSA_SEARCH_STATE_INTERRUPTED:
               case GSA_SEARCH_STATE_FAILED:
               {/* Fall through for all the cases */
                   GSA_SESSMGR_RelinquishSearchSession(l_close_param);
                   break;
               }
               case GSA_SEARCH_STATE_INIT:         /* INIT, should it go to previous block? */
               case GSA_SEARCH_STATE_RUNNING:
               {
                   /* First stop the running search and then close
                      (will start close call from the stopCallback) */
                   pStopHandlerParam = GSA_PORT_malloc(sizeof(GSA_SESSMGR_SEARCH_STOP_PARAM));
                   if( NULL != pStopHandlerParam )
                   {
                       l_session->client_callbacks.client_close_cb = l_close_param->close_search_cb;   /* Will be used later */

                       (void)GSA_PORT_memset(pStopHandlerParam, 0, sizeof(GSA_SESSMGR_SEARCH_STOP_PARAM));

                       if( (GSA_STATUS_OK == GSA_CreateSysUtilHandle((void *)l_close_param, &close_search_user_cntx)) &&
                           (SYSTEMUTIL_INVALID_HANDLE != close_search_user_cntx) )
                       {
                           pStopHandlerParam->client_stop_search_cb   = NULL;
                           pStopHandlerParam->search_handle           = l_close_param->search_handle;
                           pStopHandlerParam->sess_mgr_stop_search_CB = GSA_SESSMGR_NotifyStopSearchBeforeCloseCBFunc;
                           pStopHandlerParam->user_ctx                = (GSA_USER_COOKIE)close_search_user_cntx;
                           pStopHandlerParam->alarm_trigger           = FALSE;
                       }

                       GSA_SESSMGR_StopSearchHandler ( GSA_INT_WORKER_THREAD_PAYLOAD_TYPE_STOP_SEARCH,
                                                       (void *)pStopHandlerParam );
                   }
                   break;
               }

               case GSA_SEARCH_STATE_STOP_INIT:
               {
                   GSA_DBG_ERROR(("Stop Search has been initiated but not yet serviced. Close Search cannot be serviced now."));
                   if( NULL != l_close_param->close_search_cb )
                   {
                       (void)l_close_param->close_search_cb( (GSA_OPERATION_HANDLE) l_close_param->search_handle,
                                                      GSA_SEARCH_CLOSE_FAILED,
                                                      l_close_param->user_ctx);
                   }
                   else
                   {
                       GSA_DBG_ERROR(("close_search_cb is NULL"));
                   }
                   break;
               }

               default:
               {
                    /*Destroy the systemutil handle*/
                    if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HDL_Destroy(close_search_user_cntx))
                    {
                        GSA_DBG_ERROR(("SYSTEMUTIL_HDL_Destroy failed"));
                    }

                   GSA_DBG_ERROR(("Session state could not be determined"));
                   GSA_PORT_free((void *) l_close_param);
                   break;
               }
           }
        }
    }
    GSA_DBG_EXIT(0);
}

/****************************************************************************
*
*  Function Name : GSA_SESSMGR_ResultRetrievalTimoutHandler
*
******************************************************************************/
/*!
*  \brief    Retrieval timeout handling
*               1. Make unresponded plugin state change to failed
*               2. Notify the existing results to application
*
*  \param[in]   payload_type    : event
*  \param[in]   pHandler_param  : payload
*
*  \return      None
*
******************************************************************************/
static void GSA_SESSMGR_ResultRetrievalTimoutHandler (GSA_INT_WORKER_THREAD_PAYLOAD_TYPE payload_type,
                                                      void* pHandler_param )
{
    GSA_SESSION *l_session = (GSA_SESSION *)pHandler_param;

    GSA_DBG_ENTER(("GSA_SESSMGR_ResultRetrievalTimoutHandler"));

    GSA_DBG_INFO((" search_handle = 0x%X", pHandler_param));

    pHandler_param = pHandler_param;

    if(NULL == l_session)
    {
        GSA_DBG_ERROR(("Payload is Null"));
    }
    else
    {
        if(GSA_TRUE == l_session->retrieval_alram_info.alarm_is_running)
        {
            l_session->retrieval_alram_info.alarm_is_running = GSA_FALSE;

            /* Make unresponded plugin state change to failed */
            GSA_PLUGINMGR_SetRetrievalTimeoutState(l_session->pluginmgr_instance);

            GSA_LISTMGR_SetRetrievalTimeoutState(l_session->listmgr_instance,
                                                 l_session->pluginmgr_instance);

            /* Notify the existing results to application */
            GSA_SESSMGR_NotifyRetrievalResultCBFunc(l_session->pluginmgr_instance,
                                                    GSA_MAX_NUM_OF_PLUGINS,
                                                    l_session->user_ctxt_handle);
        }
        else
        {
            GSA_DBG_INFO(("Alarm is not running"));
        }
    }

    GSA_DBG_EXIT(0);
}

/*******************************************************************************
*
*  Function Name : GSA_SESSMGR_ResultRetrievalHandler
*
*******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*
*  \return
*
*******************************************************************************/
static void GSA_SESSMGR_ResultRetrievalHandler (GSA_INT_WORKER_THREAD_PAYLOAD_TYPE payload_type,
                                                void* pHandler_param )
{
    GSA_BASIC_STATUS status = GSA_STATUS_INVALID_PARAM;
    GSA_SEARCH_RESULT_RETRIEVAL_STATUS list_return_status = GSA_SEARCH_RESULT_RETRIEVAL_FAILED;
    GSA_SESSION *l_session = (GSA_SESSION *)NULL;
    GSA_SESSMGR_RETRIEVE_RESULTS_PARAM *payload = (GSA_SESSMGR_RETRIEVE_RESULTS_PARAM*) pHandler_param;
    GSA_PLUGINMGR_RETRIVAL_INFO retrieval_info = {0};
    uint32_t result_start_index = 0U;
    GSA_RESULT_SYSTEM_DLIST result_list = GSA_INVALID_HANDLE;
    bool is_notifcation_required = false;
    GSA_SYS_ALRAM_TIMEOUT_CONFIG alarm_config;

    GSA_DBG_ENTER(("GSA_SESSMGR_ResultRetrievalHandler"));

    status = status; /*to remove PC Lint warning*/

    if(( NULL == payload ) || (NULL == payload->retieveCB))
    {
        GSA_DBG_ERROR(("Payload or retrieval callback is Null"));
    }
    else if( NULL == (l_session = GSA_SESSMGR_DecodeUniqueHandle(payload->pSearchHandle)) )
    {
        GSA_DBG_ERROR(("Session info is Null"));
    }
    else
    {

        /* While retrieval in progress for a session, retrieval for the same session is not allowed */
        /* This is already handled in GSA_SESSMGR_RetrieveResults.
                * It is handled here also to take care of simulataneous multiple request from application.
              */

        if(GSA_SEARCH_RETRIEVAL_STATE_PROGRESS == l_session->search_retrieval_state)
        {
            GSA_DBG_ERROR(("Another Retrieval in progress already, current request cannot be processed"));
        }
        else if(GSA_SEARCH_PLUGIN_RETRIEVAL_BEHAVIOUR_SYNC == l_session->search_retrieval_behaviour)
        {
            /* Sync retrieval type :
                         * Call the retrieval funciton of each plugin
                         * Inform the retrieval result to application by callback
                    */

            status = GSA_LISTMGR_RetrieveResults ( l_session->listmgr_instance,
                                                   payload->direction,
                                                   payload->skip_count,
                                                   &(payload->nbElem),
                                                   &result_start_index,
                                                   l_session->pluginmgr_instance,
                                                   &result_list,
                                                   &list_return_status);
            /* Notification to application is required */
            is_notifcation_required = true;

            l_session->search_retrieval_state = GSA_SEARCH_RETRIEVAL_STATE_FINISHED;
        }
        else if(GSA_SEARCH_PLUGIN_RETRIEVAL_BEHAVIOUR_ASYNC == l_session->search_retrieval_behaviour)
        {
            /*
                       * Async retrieval type :
                       *      - Call the retrieval funciton of each plugin
                       *      - Inform the retrieval result to application by callback after plugin response
                     */

            l_session->client_callbacks.client_retrieval_cb = payload->retieveCB;
            l_session->client_user_ctxt.search_retrieval    = payload->user_ctx;

            l_session->search_retrieval_state = GSA_SEARCH_RETRIEVAL_STATE_PROGRESS;


            GSA_PLUGINMGR_SetRetrievalCallBack(l_session->pluginmgr_instance,
                                               GSA_SESSMGR_NotifyRetrievalResultCBFunc,
                                               payload->pSearchHandle);

            status = GSA_LISTMGR_RetrieveResultsAsync(l_session->listmgr_instance,
                                                      payload->direction,
                                                      payload->skip_count,
                                                      &(payload->nbElem),
                                                      l_session->pluginmgr_instance,
                                                      &list_return_status);
            if(GSA_STATUS_OK != status)
            {
                /* Incaes of error,
                              *  - we need to notify to application
                              *  - Starting alarm is not required, since no more request sent to plugin
                            */
                is_notifcation_required = true;

                l_session->search_retrieval_state = GSA_SEARCH_RETRIEVAL_STATE_FAILED;
                result_list         = GSA_INVALID_HANDLE;
                payload->nbElem     = GSA_ZERO_NUMBER_OF_RESULTS; /* Incase of failure, give the number of results as zero */
                result_start_index  = GSA_ZERO_START_INDEX;       /* Incase of failure, give the start index as zero */

                GSA_DBG_ERROR(("Retrieval request failed status = %d, list_return_status = %d", status, list_return_status));
            }
            else
            {
                GSA_PLUGINMGR_GetRetrievalInfo(l_session->pluginmgr_instance, &retrieval_info);
                if (0 == retrieval_info.retrieval_num_plugins)
                {
                    /*  Starting alarm is not required, since no more request sent to plugin */
                    is_notifcation_required = true;

                    l_session->search_retrieval_state = GSA_SEARCH_RETRIEVAL_STATE_FINISHED;
                    result_list         = GSA_INVALID_HANDLE;
                    payload->nbElem     = GSA_ZERO_NUMBER_OF_RESULTS; /* Incase of eof, give the number of results as zero */
                    result_start_index  = GSA_ZERO_START_INDEX;       /* Incase of eof, give the start index as zero */

                    GSA_DBG_ERROR(("Retrieval request eof status = %d, list_return_status = %d", status, list_return_status));
                }
                else
                {
                    /* Keep the varaibles initialised before checking timoue value */
                    l_session->retrieval_alram_info.alaram_handle = 0U;
                    l_session->retrieval_alram_info.alarm_is_running = GSA_FALSE;
                    l_session->retrieval_alram_info.alaram_handle = SYSTEMALARM_HANDLE_ILLEGAL;

                    if(0U != l_session->retrieval_time_out_limit)
                    {
                        /* If Timeout value is not specified by application, alarm is not required */
                        alarm_config.alarm_callback = GSA_SESSMGR_SearchRetrievalAlarmCb;
                        alarm_config.pUsr_cnxt      = (uint32_t)payload->pSearchHandle;
                        alarm_config.timeout        = l_session->retrieval_time_out_limit;

                        GSA_INT_Set_Alarm(&alarm_config,&l_session->retrieval_alram_info.alaram_handle);
                        if(SYSTEMALARM_HANDLE_ILLEGAL != l_session->retrieval_alram_info.alaram_handle)
                        {
                            l_session->retrieval_alram_info.alarm_is_running = GSA_TRUE;
                            GSA_DBG_INFO(("Alarm 0x%X started for retrieval with timeout of %d",l_session->retrieval_alram_info.alaram_handle,
                                           alarm_config.timeout));
                        }
                        else
                        {
                            GSA_DBG_ERROR(("Alarm set failure for retrieval"));
                        }
                    }
                }
            }
        }
        else
        {
            GSA_DBG_ERROR(("Invalid retrieval type = %d", l_session->search_retrieval_behaviour));
        }
    }

    if(true == is_notifcation_required && NULL != payload )
    {
        /* Notification is required */
        (void)payload->retieveCB( (GSA_OPERATION_HANDLE)payload->pSearchHandle,
                                    result_list,
                                    list_return_status,
                                    result_start_index,
                                    payload->nbElem,
                                    GSA_INVALID_HANDLE,
                                    payload->user_ctx );
        GSA_DBG_INFO(("Informed Client with list_status  = %d", list_return_status));
    }

    if( NULL != payload )
    {
        GSA_PORT_free((void *)payload);
    }

    GSA_DBG_INFO(("[Exit_status] Status = %d", status ));
    GSA_DBG_EXIT(0);
}

/****************************************************************************
*
*  Function Name : GSA_SESSMGR_NotifyRetrievalResultCBFunc
*
******************************************************************************/
/*!
*  \brief    Result retrieval callback
*               1. Aggregate the results from plugins
*               2. Notify the results to application
*               3. Update session retrieval state
*
*  \param[in]   plugin_mgr_instance : plugin mgr handle
*  \param[in]   user_ctx            : user context
*
*  \return      GSA_STATUS_OK            : success
*               Other than GSA_STATUS_OK : failure
*
******************************************************************************/
static GSA_BASIC_STATUS GSA_SESSMGR_NotifyRetrievalResultCBFunc (GSA_PLUGINMGR_INSTANCE plugin_mgr_instance,
                                                                 uint32_t plugin_index,
                                                                 GSA_USER_COOKIE user_ctx)
{
    GSA_BASIC_STATUS status = GSA_STATUS_NOT_OK;
    GSA_SESSION *l_session = (GSA_SESSION *)NULL;
    GSA_SEARCH_RESULT_RETRIEVAL_STATUS  retrieval_status = GSA_SEARCH_RESULT_RETRIEVAL_STATUS_UNDEF;
    GSA_RESULT_SYSTEM_DLIST             result_list = GSA_INVALID_HANDLE;
    uint32_t                            start_index = 0U;
    uint32_t                            nb_elem     = 0U;
    bool is_notification_required = false;
    GSA_PLUGINMGR_RETRIVAL_INFO retrieval_info;
    GSA_PLUGINMGR_SEARCH_RESULT_ITEMS retrieval_items;
    bool multiple_plugin_with_skip = false;
    int32_t abs_value_skip_count = 0U;
    int32_t l_total_num_results = 0U;
    uint32_t l_list_length = 0U;
    uint32_t l_skip_index = 0U;
    int32_t skip_count = 0;
    uint32_t num_elems = 0U;

    GSA_DBG_ENTER(("GSA_SESSMGR_NotifyRetrievalResultCBFunc"));

    if(NULL == (l_session = GSA_SESSMGR_DecodeUniqueHandle(user_ctx)))
    {
        GSA_DBG_ERROR(("Session info is Null"));
    }
    /* This function should not be called for other than Async retrieval type */
    else if(GSA_SEARCH_PLUGIN_RETRIEVAL_BEHAVIOUR_ASYNC != l_session->search_retrieval_behaviour)
    {
        GSA_DBG_ERROR(("This function should not be called for other than Async retrieval type"));
    }
    /* Callback is required only if retrieval state is GSA_SEARCH_RETRIEVAL_STATE_PROGRESS */
    else if(GSA_SEARCH_RETRIEVAL_STATE_PROGRESS != l_session->search_retrieval_state)
    {
        GSA_DBG_INFO(("Callback is required only if retrieval is intiated"));
    }
    else
    {
        multiple_plugin_with_skip = GSA_LISTMGR_IsMultiplePluginWithSkip(l_session->pluginmgr_instance,
                                                                           l_session->listmgr_instance);

        /* Get the skip count and the number of element requested */
        GSA_LISTMGR_GetNumResultsAndSkipCount(l_session->listmgr_instance, &skip_count, &num_elems);
        GSA_DBG_INFO(("Num results = %d, skip count = %d, multiple_plugin = %d", num_elems, skip_count, multiple_plugin_with_skip));

        if(multiple_plugin_with_skip == true)
        {
            /*If the skip count is a negative value we need to get its absolute value. This is to calculate the
                     total number of elements to be requested.*/
            if(skip_count < GSA_ZERO_SKIP_VALUE)
            {
                abs_value_skip_count = (skip_count * -1);
            }
            else
            {
                abs_value_skip_count = skip_count;
            }

            /* There are some edges case issues with PREV and negative skip count. So we are inverting it to a NEXT direction
                               retreival with a new appropriate skip count */
            (void)GSA_LISTMGR_CalculateForwardDirectionSkip(l_session->listmgr_instance,
                                                            &abs_value_skip_count,
                                                            num_elems,
                                                            &skip_count);

            /* In case of skip, the num_results requested will be skip_count + pNum_elems */
            l_total_num_results = (num_elems + abs_value_skip_count);

            status = GSA_LISTMGR_CalculateListLengthAndSkipValue(l_session->listmgr_instance,
                                                                 l_total_num_results,
                                                                 skip_count,
                                                                 &l_list_length,
                                                                 &l_skip_index);
            if( GSA_STATUS_OK != status )
            {
                GSA_DBG_ERROR(("Not enough number of results available for collation. Status = %d", status ));
            }
        }
        else
        {
            l_list_length = num_elems;
            l_skip_index = 0U;
        }

        GSA_DBG_INFO(("Length of the result list = %d", l_list_length ));
        GSA_DBG_INFO(("Number of elements to be skipped = %d", l_skip_index ));

        GSA_PLUGINMGR_GetRetrievalInfo(l_session->pluginmgr_instance, &retrieval_info);

        if(GSA_MAX_NUM_OF_PLUGINS == plugin_index)
        {
            /* Trigger by timeout. Aggregation might have happended already while plugin notification.
                     * Aggregation is not required now
                     * 1. Moving temp list to application DLIST
                     * 2. notification to application
                     */
            is_notification_required = true;
            status = GSA_STATUS_OK;
        }
        else
        {
            /* Trigger by plugin notification.
                    * 1. cancel the alarm (if all the plugins reported)
                    * 2. Creation of temp list for sorting (if it is not yet created)
                    * 3. Aggregation
                    * 4. Moving temp list to application DLIST
                    * 5. notification to application (if all the plugins reported)
                    */

            if(true == GSA_PLUGINMGR_IsAllPluginsEitherFinishedORFailed(plugin_mgr_instance))
            {
                is_notification_required = true;
            }

            if((true != GSA_PLUGINMGR_IsAnyPluginInThisRetrievalState(plugin_mgr_instance,PLUGIN_SEARCH_RETRIEVAL_STATE_PROGRESS)))
            {
                is_notification_required = true;

                if(GSA_TRUE == l_session->retrieval_alram_info.alarm_is_running)
                {
                    GSA_DBG_INFO(("Alarm is running, cancel the alarm"));

                    if((l_session->retrieval_alram_info.alaram_handle != SYSTEMALARM_HANDLE_ILLEGAL))
                    {
                        GSA_INT_Cancel_Alarm(l_session->retrieval_alram_info.alaram_handle);
                        l_session->retrieval_alram_info.alaram_handle = SYSTEMALARM_HANDLE_ILLEGAL;
                    }

                    l_session->retrieval_alram_info.alarm_is_running = GSA_FALSE;
                }
            }

            /* Temp list for sorting */
            status = GSA_LISTMGR_CreateTempListForSorting(l_session->listmgr_instance, l_list_length);
            if(GSA_STATUS_OK != status)
            {
                status = GSA_STATUS_NOT_OK;
                retrieval_status = GSA_SEARCH_RESULT_RETRIEVAL_FAILED;
                GSA_DBG_ERROR(("temp list creation for sorting failed status = %d",status));
            }
            else
            {
                /* Now fetch results from sublist and aggregate them */
                GSA_PLUGINMGR_GetRetrievalItems(l_session->pluginmgr_instance,plugin_index, &retrieval_items);
                if(PLUGIN_SEARCH_RETRIEVAL_STATE_FINISHED == retrieval_items.retrieval_state)
                {
                    GSA_DBG_ERROR(("PLUGIN_SEARCH_RETRIEVAL_STATE_FINISHED == retrieval_items.retrieval_state"));

                    /* Getting result from plugin DLIST and Aggregation */
                    status = GSA_LISTMGR_AggregateSearchResult(l_session->listmgr_instance, plugin_index, retrieval_items.result_list);
                    if(GSA_STATUS_OK != status)
                    {
                        /* Getting result from plugin DLIST and Aggregation failed */
                        retrieval_status = GSA_SEARCH_RESULT_RETRIEVAL_FAILED;
                        GSA_DBG_ERROR(("Getting result from plugin DLIST and Aggregation failed %d",status));
                        GSA_PLUGINMGR_SetRetrievalState(plugin_mgr_instance,plugin_index,PLUGIN_SEARCH_RETRIEVAL_STATE_FAILED);
                    }
                }
            }
        }

        if((true == is_notification_required) && (status == GSA_STATUS_OK))
        {
            if(multiple_plugin_with_skip == true)
            {
                /* This function will calculate the number of elements skipped from each plugin */
                (void)GSA_LISTMGR_CalculateSkipIndex(l_session->listmgr_instance, l_skip_index);

                /* This function will destroy the result elements skipped from each plugin */
                (void)GSA_LISTMGR_DestroySkippedData(l_session->listmgr_instance, l_skip_index);
            }
            /* Getting result from plugin DLIST and Aggregation */
            status = GSA_LISTMGR_PrepareRetrieveResultsNotify(l_session->listmgr_instance,
                                                              l_session->pluginmgr_instance,
                                                              &start_index,
                                                              &nb_elem,
                                                              &result_list,
                                                              l_skip_index,
                                                              multiple_plugin_with_skip);
            if(GSA_STATUS_OK == status)
            {
                retrieval_status = GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS;
            }
            else
            {
                 if(GSA_STATUS_OK != status)
                 {
                    /* Getting result from plugin DLIST and Aggregation failed */
                    nb_elem = 0;
                    retrieval_status = GSA_SEARCH_RESULT_RETRIEVAL_FAILED;
                    GSA_DBG_ERROR(("GSA_LISTMGR_PrepareRetrieveResultsNotify failed %d",status));
                 }
             }

            if(GSA_SEARCH_RESULT_RETRIEVAL_STATUS_UNDEF == retrieval_status)
            {
                if(GSA_PLUGINMGR_IsAllPluginsInThisRetrievalState(plugin_mgr_instance,PLUGIN_SEARCH_RETRIEVAL_STATE_FINISHED))
                {
                    /* All plugins reported retrieval status and is success in all plugins */
                    retrieval_status = GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS;
                }
                else if(GSA_PLUGINMGR_IsAllPluginsInThisRetrievalState(plugin_mgr_instance,PLUGIN_SEARCH_RETRIEVAL_STATE_FAILED))
                {
                    /* All plugins reported retrieval status and is failure in all plugins */
                    retrieval_status = GSA_SEARCH_RESULT_RETRIEVAL_FAILED;
                }
                else if(GSA_PLUGINMGR_IsAnyPluginInThisRetrievalState(plugin_mgr_instance,PLUGIN_SEARCH_RETRIEVAL_STATE_FAILED))
                {
                    /* 1. Retrieval is failure in few plugins.
                                     * 2. Or few plugin not yet reported (timeout case)
                                  */
                    retrieval_status = GSA_SEARCH_RESULT_RETRIEVAL_INCOMPLETE;
                }
                else if(GSA_PLUGINMGR_IsAnyPluginInThisRetrievalState(plugin_mgr_instance,PLUGIN_SEARCH_RETRIEVAL_STATE_PROGRESS))
                {
                    /* Few plugin not yet reported (timeout case) */
                    retrieval_status = GSA_SEARCH_RESULT_RETRIEVAL_INCOMPLETE;
                }
                else
                {
                    /* In other conditions, make it failure */
                    retrieval_status = GSA_SEARCH_RESULT_RETRIEVAL_FAILED;
                }
            }

            /* Notify the results to application */
            (void)l_session->client_callbacks.client_retrieval_cb( (GSA_OPERATION_HANDLE)user_ctx,
                                                                 result_list,
                                                                 retrieval_status,
                                                                 start_index,
                                                                 nb_elem,
                                                                 GSA_INVALID_HANDLE,
                                                                 l_session->client_user_ctxt.search_retrieval);

            /* Update session retrieval state based on retrieval status */
            if(GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS == retrieval_status)
            {
                l_session->search_retrieval_state = GSA_SEARCH_RETRIEVAL_STATE_FINISHED;
            }
            else
            {
                l_session->search_retrieval_state = GSA_SEARCH_RETRIEVAL_STATE_FAILED;
            }
        }
        else
        {
            /* Some of the plugins not yet reported, do not report to application */
            GSA_DBG_INFO(("Some of the plugins not yet reported"));
        }

        status = GSA_STATUS_OK;
    }

    GSA_DBG_INFO(("[Exit_status] Status = %d", status ));
    GSA_DBG_EXIT(status);
    return status;
}

/*******************************************************************************
*
*  Function Name : GSA_SESSMGR_DestroyInstance
*
*******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*
*  \return
*
*******************************************************************************/
GSA_BASIC_STATUS GSA_SESSMGR_DestroyInstance ( GSA_SESSION *session_instance )
{
    GSA_BASIC_STATUS status = GSA_STATUS_INVALID_PARAM;
    GSA_DBG_ENTER(("GSA_SESSMGR_DestroyInstance"));

    if( NULL != session_instance)
    {
        if( GSA_INVALID_HANDLE != session_instance->listmgr_instance )
        {
            (void)GSA_LISTMGR_DestroyInstance  (session_instance->listmgr_instance);
            session_instance->listmgr_instance = GSA_INVALID_HANDLE;
        }
        if( GSA_INVALID_HANDLE != session_instance->pluginmgr_instance )
        {
            (void)GSA_PLUGINMGR_DestroyInstance(session_instance->pluginmgr_instance);
            session_instance->pluginmgr_instance = GSA_INVALID_HANDLE;

        }
        if( GSA_INVALID_HANDLE != session_instance->search_criteria )
        {
            (void)GSA_PARAMMGR_ParameterBagDestroy (session_instance->search_criteria);
            session_instance->search_criteria = GSA_INVALID_HANDLE;

        }

        (void)GSA_SESSMGR_SemLock();
        (void)GSA_PORT_memset(session_instance, 0, sizeof(GSA_SESSION));
        session_instance->status      = GSA_SESSION_STATE_FREE;
        (void)GSA_SESSMGR_SemUnlock();
    }

    GSA_DBG_EXIT(status);
    return status;
}


/*******************************************************************************
*
*  Function Name :
*
*******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*
*  \return
*
*******************************************************************************/
/* I'm NOT so good @taxonomy :( */
GSA_BASIC_STATUS GSA_SESSMGR_StartSearch (GSA_PARAMETER_BAG param_bag,
                                          GSA_SEARCH_NOTIFY_STATUS_CALLBACK_FN search_callback,
                                          GSA_USER_COOKIE user_ctxt,
                                          GSA_OPERATION_HANDLE *pSearch_handle)
{
    GSA_INT_WORKER_THREAD_PAYLOAD worker_thrd_paylaod;
    GSA_SESSMGR_SEARCH_START_PARAM *payload = NULL;
    GSA_BASIC_STATUS status = GSA_STATUS_INVALID_PARAM;
    GSA_PARAMETER_BAG l_param_bag = GSA_INVALID_HANDLE;
    GSA_SESSION *real_handler = NULL;

    GSA_DBG_ENTER(("GSA_SESSMGR_StartSearch"));

    GSA_DBG_INFO(("[Input] param_bag = 0x%X", param_bag ));

    if(( NULL != pSearch_handle )&&
       ( NULL != search_callback ))
    {
        *pSearch_handle= 0U;
        status = GSA_SESSMGR_CreateInstance ( (GSA_SESSIONMGR_SEARCH_INSTANCE *)pSearch_handle );
        if( GSA_STATUS_OK == status )
        {
            status = GSA_PARAMMGR_CopyParamBag( &l_param_bag, param_bag);
            if( GSA_STATUS_OK == status )
            {
                payload = GSA_PORT_malloc(sizeof(GSA_SESSMGR_SEARCH_START_PARAM));
                if( NULL != payload )
                {
                    payload->session_instance       = (GSA_SESSIONMGR_SEARCH_INSTANCE)*pSearch_handle;
                    payload->search_criteria        = l_param_bag;
                    payload->client_user_ctxt       = user_ctxt;
                    payload->client_search_callback = search_callback;

                    worker_thrd_paylaod.type            = GSA_INT_WORKER_THREAD_PAYLOAD_TYPE_START_SEARCH;
                    worker_thrd_paylaod.pHandler_param  = (void*)payload;
                    worker_thrd_paylaod.handler         = GSA_SESSMGR_StartSearchHandler;

                    status = GSA_TASK_PostNewWork ( &worker_thrd_paylaod );
                }
                else
                {
                    status = GSA_STATUS_OUT_OF_MEMORY;
                    GSA_DBG_ERROR(("Malloc Failed"));
                }
            }
            else
            {
                real_handler = GSA_SESSMGR_DecodeUniqueHandle(*pSearch_handle);
                (void)GSA_SESSMGR_DestroyInstance(real_handler); /* This is the right place to do it I guess... ??? */

                status = GSA_SESSMGR_DestroyUniqueHandle(*pSearch_handle);

                if (status != GSA_STATUS_OK)
                {
                    GSA_DBG_ERROR(("Session Mgr GSA_SESSMGR_DestroyUniqueHandle failed. Status: %d", status));
                }
                *pSearch_handle = GSA_INVALID_HANDLE;
                status = GSA_STATUS_OUT_OF_RESOURCE;
                GSA_DBG_ERROR(( "Copy Param bag failed"));
            }
        }
        else
        {
            status = GSA_STATUS_OUT_OF_RESOURCE;
            GSA_DBG_ERROR(("Create Instance Failed"));
        }
    }
    else
    {
        GSA_DBG_ERROR(("Search Handle or search_callback pointer is null"));
    }
    if(pSearch_handle)
    {
        GSA_DBG_INFO(("[Output] Status = %d\n[Output] Search_handle = 0x%X", status, *pSearch_handle ));
    }
    GSA_DBG_EXIT(status);
    return status;
}



/*******************************************************************************
*
*  Function Name : GSA_SESSMGR_RetrieveResults
*
*******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*
*  \return
*
*******************************************************************************/
GSA_BASIC_STATUS GSA_SESSMGR_RetrieveResults (GSA_OPERATION_HANDLE search_handle,
                                              GSA_SEARCH_RETRIEVE_RESULTS_CALLBACK_FN pCallBack,
                                              int32_t skip_count,
                                              uint32_t nbElem,
                                              GSA_SEARCH_RESULT_RETRIEVE_DIRECTION direction,
                                              GSA_USER_COOKIE user_ctx)
{

    GSA_INT_WORKER_THREAD_PAYLOAD worker_thrd_payload;
    GSA_SESSMGR_RETRIEVE_RESULTS_PARAM *payload = NULL;
    GSA_SESSION *l_session = NULL ;
    GSA_BASIC_STATUS status = GSA_STATUS_INVALID_PARAM;

    GSA_DBG_ENTER(("GSA_SESSMGR_RetrieveResults"));

    if(     (0U!= search_handle) &&
            (NULL !=pCallBack)&&
            (0U!= nbElem)&&
            (direction >GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_UNDEF)&&
            (direction < GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_LAST_VALUE))
    {
        /* Now it makes sense to check for search_handle*/
        l_session = GSA_SESSMGR_DecodeUniqueHandle(search_handle);
        GSA_DBG_INFO(("[Input] Search_handle = 0x%X\n[Input] Num_elems = %d", search_handle, nbElem));
        if(NULL != l_session)
        {
            /* While retrieval in progress for a session, retrieval for the same session is not allowed */
            if(GSA_SEARCH_RETRIEVAL_STATE_PROGRESS == l_session->search_retrieval_state)
            {
                status = GSA_STATUS_FAILED;
                GSA_DBG_ERROR(("While retrieval in progress for a session, retrieval for the same session is not allowed"));
            }
            else if( (l_session->status == GSA_SESSION_STATE_ALLOCATED) &&
                (l_session->current_state.state != GSA_SEARCH_STATE_FAILED) &&
                (l_session->current_state.state != GSA_SEARCH_STATE_INIT) )
            {
                payload = (GSA_SESSMGR_RETRIEVE_RESULTS_PARAM*)GSA_PORT_malloc(sizeof(GSA_SESSMGR_RETRIEVE_RESULTS_PARAM));
                if( NULL != payload )
                {
                    status = GSA_STATUS_OK;

                    payload->pSearchHandle   = search_handle;
                    payload->retieveCB       = pCallBack;
                    payload->nbElem          = nbElem;
                    payload->direction       = direction;
                    payload->user_ctx        = user_ctx;
                    payload->skip_count      = skip_count;

                    worker_thrd_payload.type           = GSA_INT_WORKER_THREAD_PAYLOAD_TYPE_RETRIEVE_RESULTS;
                    worker_thrd_payload.pHandler_param = (void*)payload;
                    worker_thrd_payload.handler        = GSA_SESSMGR_ResultRetrievalHandler;

                    status = GSA_TASK_PostNewWork ( &worker_thrd_payload );
                }
                else
                {
                    status = GSA_STATUS_OUT_OF_MEMORY;
                    GSA_DBG_ERROR(("Failed to allocate memory for the retrieval"));
                }
            }
            else
            {
                status = GSA_STATUS_ILLEGAL_OPERATION;
            }
        }
    }
    else
    {
        GSA_DBG_ERROR(("Invalid parameter... nbResults = %d",nbElem));
    }
    GSA_DBG_INFO(("[Output] Status = %d", status));
    GSA_DBG_EXIT(status);
    return status;
}

/*******************************************************************************
*
*  Function Name :
*
*******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*
*  \return
*
*******************************************************************************/


GSA_BASIC_STATUS GSA_SESSMGR_ExpandResults(GSA_OPERATION_HANDLE search_handle,
                                                        GSA_GROUP_ID CollapseID,
                                                       GSA_SEARCH_SOURCE source,
                     GSA_SEARCH_EXPAND_RESULTS_CALLBACK_FN result_expanded_cb,
                                                      GSA_USER_COOKIE user_ctx )
{

    GSA_BASIC_STATUS                        ret    = GSA_STATUS_OK;
    GSA_INT_WORKER_THREAD_PAYLOAD           worker_thrd_payload;
    GSA_SESSMGR_EXPAND_RESULTS_PARAM        *payload = NULL;
    GSA_SESSION                             *l_session = NULL;

    GSA_DBG_ENTER(("GSA_SESSMGR_ExpandResults"));

    l_session = GSA_SESSMGR_DecodeUniqueHandle(search_handle);

    if(     (!search_handle)||
            (!source)||
            (!result_expanded_cb)   )
    {
        GSA_DBG_ERROR(("Invalid parameter"));
        ret = GSA_STATUS_INVALID_PARAM;
    }
    else if(SYSTEMSTRING_NULL_HANDLE == CollapseID)
    {
        GSA_DBG_ERROR(("Collapsed ID is invalid"));
        ret = GSA_STATUS_INVALID_PARAM;
    }
    else if(NULL == l_session)
    {
        GSA_DBG_ERROR(("l_session is NULL"));
        ret = GSA_STATUS_INVALID_PARAM;
    }
    else if( (l_session->status == GSA_SESSION_STATE_ALLOCATED) &&
        (l_session->current_state.state != GSA_SEARCH_STATE_FAILED) &&
        (l_session->current_state.state != GSA_SEARCH_STATE_INIT))
    {
        GSA_DBG_INFO(("Search hanlde = 0X%X Collapse ID = 0x%x",
                                            search_handle,CollapseID));
        payload = (GSA_SESSMGR_EXPAND_RESULTS_PARAM*)
                  GSA_PORT_malloc(sizeof(GSA_SESSMGR_EXPAND_RESULTS_PARAM));

        if( NULL == payload )
        {
            ret = GSA_STATUS_OUT_OF_MEMORY;
            GSA_DBG_ERROR(("Failed to allocate memory for the retrieval"));
        }
        else
        {
            payload->CollapseID =  SYSTEMSTRING_NULL_HANDLE;

            /*CQ1137775: string has to be cloned as passed string can be destroyed once API returns */
            if(SYSTEMSTRING_STATUS_OK != SYSTEMSTRING_Clone(CollapseID, &(payload->CollapseID)))
            {
                GSA_DBG_ERROR(("SYSTEMSTRING_Clone() failed"));
                ret = GSA_STATUS_NOT_OK;
            }
            else
            {
                payload->pSearchHandle   = search_handle;
                payload->expandCB        = result_expanded_cb;
                payload->source          = source;
                payload->user_ctx        = user_ctx;

                worker_thrd_payload.type           = GSA_INT_WORKER_THREAD_PAYLOAD_TYPE_RETRIEVE_RESULTS;
                worker_thrd_payload.pHandler_param = (void*)payload;
                worker_thrd_payload.handler        = GSA_SESSMGR_ExpandResultsHandler;

                ret = GSA_TASK_PostNewWork ( &worker_thrd_payload );
            }
        }
    }
    else
    {
        GSA_DBG_ERROR(("Invalid state"));
        ret = GSA_STATUS_NOT_OK;
    }


    if(GSA_STATUS_OK != ret)
    {
        if(NULL != payload)
        {
            if(SYSTEMSTRING_NULL_HANDLE != payload->CollapseID)
            {
                (void)SYSTEMSTRING_Destroy(payload->CollapseID);
            }
            GSA_PORT_free((void *)payload);
        }
    }

    GSA_DBG_EXIT(ret);
    return ret;
}

/*******************************************************************************/
static void GSA_SESSMGR_ExpandResultsHandler (GSA_INT_WORKER_THREAD_PAYLOAD_TYPE payload_type,
                                                void* pHandler_param )
{

    GSA_BASIC_STATUS                status = GSA_STATUS_OK,ret = GSA_STATUS_OK ;
    GSA_SEARCH_RESULT_EXPAND_STATUS list_return_status = GSA_SEARCH_RESULT_EXPAND_SUCCESS;
    GSA_SESSION                     *l_session = (GSA_SESSION *)NULL;
    GSA_SESSMGR_EXPAND_RESULTS_PARAM *payload = (GSA_SESSMGR_EXPAND_RESULTS_PARAM*) pHandler_param;
    GSA_RESULT_SYSTEM_DLIST          expanded_list = GSA_INVALID_HANDLE;
    uint32_t                         nb_of_results = 0U;
    GSA_API_STATUS                   api_status = GSA_API_STATUS_OK;
    SYSTEM_STATUS                    sys_status = SYSTEMUTIL_STATUS_OK;

    GSA_DBG_ENTER(("GSA_SESSMGR_ExpandResultsHandler"));

    ret = ret; /* To Remove PC Lint warning*/
    do
    {
        if(!payload)
        {
            GSA_DBG_ERROR(("Invalid apram"));
            ret = GSA_STATUS_INVALID_PARAM;
        }
        else
        {
            l_session = GSA_SESSMGR_DecodeUniqueHandle(payload->pSearchHandle);

            if(NULL != l_session)
            {
                status = GSA_PLUGINMGR_ExpandResultsFromPlugin ( l_session->pluginmgr_instance,
                                                                 payload->CollapseID,
                                                                 payload->source,
                                                                 payload->user_ctx,
                                                                 &expanded_list );

                /* CQ1137775: Callback should be invoked even when expansion fails */
                if(GSA_STATUS_OK != status)
                {
                    GSA_DBG_ERROR(("GSA_PLUGINMGR_ExpandResultsFromPlugin failed"));
                    ret = GSA_STATUS_FAILED;
                    list_return_status = GSA_SEARCH_RESULT_EXPAND_FAILED;
                }
                else
                {
                    list_return_status = GSA_SEARCH_RESULT_EXPAND_SUCCESS;
                }
            }

            if(NULL == payload->expandCB)
            {
                GSA_DBG_ERROR(("Client callback is NULL"));
                ret = GSA_STATUS_INVALID_PARAM;
            }
            else
            {
                if((GSA_STATUS_OK == status) && (GSA_INVALID_HANDLE != expanded_list))
                {
                    sys_status = SYSTEMUTIL_DLIST_Count((SYSTEMUTIL_DLIST_List_t)expanded_list,
                                                            &nb_of_results );

                    if(SYSTEMUTIL_STATUS_OK != sys_status)
                    {
                        GSA_DBG_ERROR(("SYSTEMUTIL_DLIST_Count failed"));
                        ret = GSA_STATUS_FAILED;
                        break;
                    }
                }

                api_status = payload->expandCB(payload->pSearchHandle,
                        expanded_list,
                        list_return_status,
                        nb_of_results,
                        payload->user_ctx);

                if(GSA_API_STATUS_OK != api_status)
                {
                    GSA_DBG_ERROR(("Client expand cb failed"));
                    ret = GSA_STATUS_FAILED;
                }
            }
        }
    }while(0);

    if(payload)
    {
        /* Cloned string has to be freed */
        if(SYSTEMSTRING_NULL_HANDLE != payload->CollapseID)
        {
            (void)SYSTEMSTRING_Destroy(payload->CollapseID);
        }
        GSA_PORT_free((void *)payload);
    }
    GSA_DBG_EXIT(ret);
    return;
}


/*******************************************************************************
*
*  Function Name :  GSA_SESSMGR_ResetResultIndex
*
*******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*
*  \return
*
*******************************************************************************/
static void GSA_SESSMGR_ResetResultIndexHandler (GSA_INT_WORKER_THREAD_PAYLOAD_TYPE payload_type,
                                          void* pHandler_param )
{
    GSA_SESSMGR_RESET_INDEX_PARAM *payload = pHandler_param;
    GSA_BASIC_STATUS status = GSA_STATUS_INVALID_PARAM;

    GSA_DBG_ENTER(("GSA_SESSMGR_ResetResultIndexHandler"));

    if( GSA_INT_WORKER_THREAD_PAYLOAD_TYPE_AC_RESET_RESULT_INDEX == payload_type)
    {
        if(NULL != payload)
        {
            status = GSA_LISTMGR_ResetResultIndex(payload->sess_handle->listmgr_instance);
            if( GSA_STATUS_OK == status )
            {
                (void)payload->reset_index_cb( (GSA_OPERATION_HANDLE)payload->sess_handle->handle,
                                         GSA_RESET_INDEX_SUCCESSFUL,
                                         payload->user_ctx);
            }
            else
            {
                (void)payload->reset_index_cb( (GSA_OPERATION_HANDLE)payload->sess_handle->handle,
                                         GSA_RESET_INDEX_FAILED,
                                         payload->user_ctx );
                GSA_DBG_ERROR(("Reset failed. Status = %d", status));
            }
            GSA_PORT_free(pHandler_param);
        }
    }
    else if( GSA_INT_WORKER_THREAD_PAYLOAD_TYPE_AC_RESET_RESULT_INDEX_TO_END == payload_type)
    {
        if(NULL != payload)
        {
            status = GSA_LISTMGR_ResetResultIndexToLast(payload->sess_handle->listmgr_instance,payload->sess_handle->pluginmgr_instance);
            if( GSA_STATUS_OK == status )
            {
                (void)payload->reset_index_cb( (GSA_OPERATION_HANDLE)payload->sess_handle->handle,
                                         GSA_RESET_INDEX_SUCCESSFUL_TO_LAST,
                                         payload->user_ctx);
            }
            else
            {
                (void)payload->reset_index_cb( (GSA_OPERATION_HANDLE)payload->sess_handle->handle,
                                         GSA_RESET_INDEX_FAILED,
                                         payload->user_ctx );
                GSA_DBG_ERROR(("Reset failed. Status = %d", status));
            }
            GSA_PORT_free(pHandler_param);
        }
    }
    else
    {
        /*For Misra*/
    }
    GSA_DBG_EXIT(0);
    return;
}




/*******************************************************************************
*
*  Function Name :
*
*******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*
*  \return
*
*******************************************************************************/
GSA_BASIC_STATUS GSA_SESSMGR_SearchResetResultIndex(GSA_OPERATION_HANDLE search_handle,
                                                   GSA_SEARCH_RESET_RESULT_INDEX_CALLBACK_FN reset_index_cb,
                                                   GSA_USER_COOKIE user_ctx )
{
    GSA_INT_WORKER_THREAD_PAYLOAD worker_thrd_payload;
    GSA_SESSMGR_RESET_INDEX_PARAM *payload = NULL;
    GSA_SESSION *l_session  = NULL;
    GSA_BASIC_STATUS status = GSA_STATUS_INVALID_PARAM;

    GSA_DBG_ENTER(("GSA_SESSMGR_SearchResetResultIndex"));

    GSA_DBG_INFO(("[Input] Search_handle = 0x%X", search_handle));

    l_session = GSA_SESSMGR_DecodeUniqueHandle(search_handle);

    if( NULL != l_session )
    {
        status = GSA_STATUS_OK;

        payload = GSA_PORT_malloc(sizeof(GSA_SESSMGR_RESET_INDEX_PARAM));
        if(NULL != payload)
        {
            payload->sess_handle     = l_session;
            payload->reset_index_cb  = reset_index_cb;
            payload->user_ctx        = user_ctx;

            worker_thrd_payload.handler        = GSA_SESSMGR_ResetResultIndexHandler;
            worker_thrd_payload.pHandler_param = payload;
            worker_thrd_payload.type           = GSA_INT_WORKER_THREAD_PAYLOAD_TYPE_AC_RESET_RESULT_INDEX;

            status = GSA_TASK_PostNewWork ( &worker_thrd_payload );
        }
        else
        {
            status = GSA_STATUS_OUT_OF_MEMORY;
        }
    }
    GSA_DBG_INFO(("[Output] Status = %d", status));
    GSA_DBG_EXIT(status);
    return status;
}

/*******************************************************************************
*
*  Function Name : GSA_SESSMGR_SearchResetResultIndexSync
*
*******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*
*  \return
*
*******************************************************************************/
GSA_BASIC_STATUS GSA_SESSMGR_SearchResetResultIndexSync(GSA_OPERATION_HANDLE search_handle)
{

    GSA_BASIC_STATUS status = GSA_STATUS_INVALID_PARAM;

    GSA_SESSION *l_session = NULL;

    GSA_DBG_ENTER(("GSA_SESSMGR_SearchResetResultIndexSync"));
    GSA_DBG_INFO(("search_handle = 0x%X",search_handle));

    l_session = GSA_SESSMGR_DecodeUniqueHandle(search_handle);

    if(NULL != l_session)
    {
        status = GSA_LISTMGR_ResetResultIndex(l_session->listmgr_instance);
    }
    GSA_DBG_EXIT(0);

    return (status);
}



/*******************************************************************************
*
*  Function Name :
*
*******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*
*  \return
*
*******************************************************************************/
GSA_BASIC_STATUS GSA_SESSMGR_SearchGetResultCount( GSA_OPERATION_HANDLE search_handle,
                                                   uint32_t *pResult_count )
{
    GSA_BASIC_STATUS status = GSA_STATUS_INVALID_PARAM;
    GSA_SESSION *l_session = NULL ;

    GSA_DBG_ENTER(("GSA_SESSMGR_SearchGetResultCount"));

    l_session = GSA_SESSMGR_DecodeUniqueHandle(search_handle);

    if(l_session)
    {
        GSA_DBG_INFO(("[Input] Search_handle = 0x%X", search_handle));
        if(NULL != pResult_count)
        {
            status = GSA_STATUS_OK;
            *pResult_count = l_session->current_state.result_count;
        }
        if(pResult_count)
        {
            GSA_DBG_INFO(("[OutPut] Count = %d\n[Output] Status = %d", *pResult_count, status));
        }
    }
    GSA_DBG_EXIT(status);
    return status;
}



/*******************************************************************************
*
*  Function Name :
*
*******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*
*  \return
*
*******************************************************************************/
GSA_BASIC_STATUS GSA_SESSMGR_StopSearch (__IN__ GSA_OPERATION_HANDLE search_handle,
                                         __IN__ GSA_SEARCH_STOP_CALLBACK_FN search_stop_callback,
                                         __IN__ GSA_USER_COOKIE user_ctx)
{
    GSA_INT_WORKER_THREAD_PAYLOAD worker_thrd_payload;
    GSA_SESSMGR_SEARCH_STOP_PARAM *pStop_search_param = NULL;
    GSA_SESSION *l_session = NULL;
    GSA_BASIC_STATUS status = GSA_STATUS_INVALID_PARAM;

    GSA_DBG_ENTER(("GSA_SESSMGR_StopSearch"));

    GSA_DBG_INFO(("[Input] Search_handle = 0x%X", search_handle ));

    l_session = GSA_SESSMGR_DecodeUniqueHandle(search_handle);
    /*CQ:986439 - Crash seen in GSA becasue of not NULL check*/
    if( (NULL != l_session) && (NULL != search_stop_callback))
    {
        /* Search can be stopped only in running or init state */
        if( ( l_session->status == GSA_SESSION_STATE_ALLOCATED ) &&
            (( l_session->current_state.state == GSA_SEARCH_STATE_INIT) ||
             ( l_session->current_state.state == GSA_SEARCH_STATE_RUNNING)) )
        {
            pStop_search_param = (GSA_SESSMGR_SEARCH_STOP_PARAM*)
                                  GSA_PORT_malloc(sizeof(GSA_SESSMGR_SEARCH_STOP_PARAM));
            if (NULL != pStop_search_param)
            {
                (void)GSA_PORT_memset(pStop_search_param, 0, sizeof(GSA_SESSMGR_SEARCH_STOP_PARAM));

                pStop_search_param->search_handle  = search_handle;
                pStop_search_param->client_stop_search_cb = search_stop_callback;
                pStop_search_param->sess_mgr_stop_search_CB = GSA_SESSMGR_NotifyStopSearchCBFunc;   /* This is the callback when called for stoping search */
                pStop_search_param->user_ctx       = user_ctx;
                pStop_search_param->alarm_trigger  = FALSE;

                worker_thrd_payload.type           = GSA_INT_WORKER_THREAD_PAYLOAD_TYPE_STOP_SEARCH;
                worker_thrd_payload.handler        = GSA_SESSMGR_StopSearchHandler;
                worker_thrd_payload.pHandler_param = pStop_search_param;

                status = GSA_TASK_PostNewWork( &worker_thrd_payload );
            }
            else
            {
                status = GSA_STATUS_OUT_OF_MEMORY;
                GSA_DBG_ERROR(("Payload Malloc failed" ));
            }
        }
        else
        {
            status = GSA_STATUS_ILLEGAL_OPERATION;
            GSA_DBG_ERROR(("Trying to stop a session that is not in right state. Failed. state = %d", l_session->current_state.state));
        }
    }
    GSA_DBG_INFO(("[Output] Status = %d", status));
    GSA_DBG_EXIT(status);
    return status;

}


/*******************************************************************************
*
*  Function Name :
*
*******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*
*  \return
*
*******************************************************************************/
GSA_BASIC_STATUS GSA_SESSMGR_CloseSearch(__IN__ GSA_OPERATION_HANDLE search_handle,
                                         __IN__ GSA_SEARCH_CLOSE_CALLBACK_FN search_close_callback,
                                         __IN__ GSA_USER_COOKIE user_ctx)
{
    GSA_INT_WORKER_THREAD_PAYLOAD payload;
    GSA_BASIC_STATUS status = GSA_STATUS_INVALID_PARAM;
    GSA_SESSMGR_SEARCH_CLOSE_PARAM *pClose_param = NULL;
    GSA_SESSION *l_session = NULL ;

    GSA_DBG_ENTER(("GSA_SESSMGR_CloseSearch"));
    GSA_DBG_INFO(("[Input] Search_handle = 0x%X", search_handle));

    l_session = GSA_SESSMGR_DecodeUniqueHandle(search_handle);

    if( NULL != l_session)
    {
        if( l_session->status != GSA_SESSION_STATE_FREE)
        {
            pClose_param = (GSA_SESSMGR_SEARCH_CLOSE_PARAM*)
                           GSA_PORT_malloc(sizeof(GSA_SESSMGR_SEARCH_CLOSE_PARAM));
            if (NULL != pClose_param)
            {
                pClose_param->close_search_cb = search_close_callback;
                pClose_param->user_ctx        = user_ctx;
                pClose_param->search_handle   = search_handle;

                payload.handler        = GSA_SESSMGR_CloseSearchHandler;
                payload.pHandler_param = pClose_param;
                payload.type           = GSA_INT_WORKER_THREAD_PAYLOAD_TYPE_CLOSE_SEARCH;

                status = GSA_TASK_PostNewWork ( &payload );
            }
            else
            {
                status = GSA_STATUS_OUT_OF_MEMORY;
                GSA_DBG_ERROR(("Payload Malloc failed" ));
            }
        }
        else
        {
            GSA_DBG_ERROR(("Trying to stop a session that is not in right state. Failed. state = %d", l_session->current_state.state));
        }
    }
    GSA_DBG_INFO(("[Output] Status = %d", status));
    GSA_DBG_EXIT(status);
    return status;
}

/****************************************************************************
*
*  Function Name : GSA_SESSMGR_AC_Alarm_Callback
*
******************************************************************************/
/*!
*  \brief          This callback function will be invoked from Alarm Context
*                  if autocomplete session alarm expires.
*
*  \param[in]      handle - Handle of alarm
*  \param[in]      user_data_handle - Handle of User data
*
*  \return         None
*
******************************************************************************/
static void GSA_SESSMGR_AC_Alarm_Callback(GSA_ALARM_HANDLE handle,uint32_t user_data_handle)
{
    GSA_INT_WORKER_THREAD_PAYLOAD workerthrd_payload;
    SYSTEM_STATUS util_status = SYSTEMUTIL_STATUS_FAILED;

    GSA_DBG_ENTER(("GSA_SESSMGR_AC_Alarm_Callback"));

    GSA_DBG_INFO((" posting AC alarm Timeout user_data_handle 0x%x", user_data_handle));

    util_status = SYSTEMUTIL_HDL_GetObject(user_data_handle, (void **) &workerthrd_payload.pHandler_param);
    if( (SYSTEMUTIL_STATUS_OK == util_status) && (NULL != workerthrd_payload.pHandler_param) )
    {

        /*Post Work To GSA context Session Mgr */
        workerthrd_payload.handler        = GSA_SESSMGR_ACAlarmTimeoutHandler;
        workerthrd_payload.type           = GSA_INT_WORKER_THREAD_PAYLOAD_TYPE_AC_TIMEOUT;

        (void)GSA_TASK_PostNewWork( &workerthrd_payload );
    }
    else
    {
        GSA_DBG_ERROR(("SYSTEMUTIL_HDL_GetObject failed"));
    }
    GSA_DBG_EXIT(0);
}

/*******************************************************************************
*
*  Function Name :
*
*******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*
*  \return
*
*******************************************************************************/
GSA_BASIC_STATUS GSA_SESSMGR_AC_CreateInstance( GSA_SESSIONMGR_AUTOCOMPLETE_INSTANCE *pAutocomplete_handle )
{
    GSA_BASIC_STATUS status = GSA_STATUS_INVALID_PARAM;
    uint32_t l_index;

    GSA_DBG_ENTER(("GSA_SESSMGR_AC_CreateInstance"));

    (void)GSA_SESSMGR_SemLock();

    status = GSA_STATUS_OUT_OF_RESOURCE;
    for(l_index = 0U; l_index < GSA_MAX_AUTOCOMPLETE_SESSIONS; l_index++)
    {
        if( GSA_FREE == f_autocomplete_session[l_index].availability )
        {
            status = GSA_STATUS_OK;
            f_autocomplete_session[l_index].availability    = GSA_ALLOCATED;
            f_autocomplete_session[l_index].state           = GSA_AUTOCOMPLETE_STATE_NOT_RUNNING;
            f_autocomplete_session[l_index].search_criteria = GSA_INVALID_HANDLE;

            f_autocomplete_session[l_index].search_req_queue.isValid = FALSE;
            f_autocomplete_session[l_index].search_req_queue.payload = NULL;
            /*f_autocomplete_session[l_index].search_req_queue.user_cb = NULL; */   /*chethan*/
            f_autocomplete_session[l_index].search_req_queue.user_cntx = GSA_INVALID_HANDLE;
            f_autocomplete_session[l_index].autocomplete_str.string_type = GSA_STRING_TYPE_UNDEF;

            status = GSA_SESSMGR_CreateUniqueHandle(&f_autocomplete_session[l_index],&f_autocomplete_session[l_index].handle);
            if(GSA_STATUS_OK == status)
            {
                *pAutocomplete_handle = f_autocomplete_session[l_index].handle;
            }
            else
            {
                f_autocomplete_session[l_index].availability = GSA_FREE;
                *pAutocomplete_handle = GSA_INVALID_HANDLE;
            }
            break;
        }
    }
    (void)GSA_SESSMGR_SemUnlock();
    GSA_DBG_INFO((" [OutPut] Handle = 0x%X", *pAutocomplete_handle));


    GSA_DBG_EXIT(status);
    return status;
}


/*******************************************************************************
*
*  Function Name :
*
*******************************************************************************
*
*  \brief
*
*  \param[in]
*
*  \return
*
*******************************************************************************/
static GSA_BASIC_STATUS GSA_SESSMGR_SetListMgrAutoCompleteConfig( GSA_PARAMETER_BAG param_bag,
                                                           GSA_LISTMGR_AUTOCOMPLETE_CONFIG *list_config_info)
{
    GSA_PARAMETER_BAG_PARAMETER l_parameter;
    GSA_BASIC_STATUS status = GSA_STATUS_INVALID_PARAM;
    GSA_AUTOCOMPLETE_CONFIGURATIONS config_info;

    GSA_DBG_ENTER(("GSA_SESSMGR_SetAutoCompleteConfig"));

    GSA_DBG_INFO(("[Input] param_bag = 0x%X \n pListConfigInfo = 0x%X", param_bag, list_config_info));

    if(NULL != list_config_info)
    {
        (void)GSA_PORT_memset( list_config_info, 0, sizeof(GSA_LISTMGR_AUTOCOMPLETE_CONFIG));

        l_parameter.data.aggr_data.pData    = &config_info;
        l_parameter.data.aggr_data.data_len = sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS);
        l_parameter.type                    = GSA_PARAM_TYPE_AUTOCOMPLETE_CONFIGURATION;
        l_parameter.sources                 = GSA_SEARCH_SOURCE_ALL;
        l_parameter.validity                = GSA_PARAMETER_INVALID;

        (void)GSA_PARAMMGR_ParameterBagGetParameter( param_bag,
                                               &l_parameter,
                                               1U );
        if(GSA_PARAMETER_VALID == l_parameter.validity)
        {
            list_config_info->max_results = config_info.max_results;
            list_config_info ->search_type = config_info.search_type;
            list_config_info->search_lang = config_info.search_lang;
            list_config_info->autocomplete_type = config_info.autocomplete_type;
        }
        else
        {
            list_config_info->max_results = GSA_PLUGINMRG_AUTOCOMPLETE_DEFAULT_MAX_RESULT;
        }
    }

    GSA_DBG_INFO(("[Output] Status = %d", status));
    GSA_DBG_EXIT(status);
    return status;
}


/*******************************************************************************
*
*  Function Name :
*
*******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*
*  \return
*
*******************************************************************************/
static void GSA_SESSMGR_AC_CreateSession_Handler( GSA_INT_WORKER_THREAD_PAYLOAD_TYPE payload_type,
                                                  void* pHandler_param )
{
    GSA_SESSMGR_AC_SESSION_PAYLOAD *l_payload = (GSA_SESSMGR_AC_SESSION_PAYLOAD *)pHandler_param;
    GSA_SESSMGR_AUTOCOMPLETE_SESSION *l_session = NULL;
    GSA_LISTMGR_AUTOCOMPLETE_CONFIG list_config_info;   /* Can my Midget Stack hold this? */
    GSA_BASIC_STATUS status = (GSA_BASIC_STATUS)GSA_INVALID_HANDLE;

    GSA_DBG_ENTER(("GSA_SESSMGR_AC_CreateSession_Handler"));


    if(NULL != l_payload)
    {
        GSA_DBG_INFO(("[Input]Session = 0x%X", l_payload->ac_handle));

        l_session = GSA_SESSMGR_DecodeUniqueHandle(l_payload->ac_handle);
        if(l_session)
        {
            l_session->pluginmgr_ac_instance = GSA_INVALID_HANDLE;
            l_session->listmgr_ac_instance   = GSA_INVALID_HANDLE;
            l_session->search_criteria       = l_payload->criteria;

            /* To keep the checks below consistant, not a RAM test :) */
            status = GSA_STATUS_OK;
            if( GSA_STATUS_OK == status )
            {
                status = GSA_PLUGINMGR_CreateAutoCompleteSession( &(l_session->pluginmgr_ac_instance),
                                                                  l_payload->criteria );
            }
            if( GSA_STATUS_OK == status )
            {
                (void)GSA_SESSMGR_SetListMgrAutoCompleteConfig( l_session->search_criteria,
                                                   &list_config_info );
                status = GSA_LISTMGR_CreateAutoCompleteInstance( &l_session->listmgr_ac_instance,
                                                                 &list_config_info);
            }

            /* Done with initializing all the submodules, if anyone has failed, clean up and return
               error */
            if( GSA_STATUS_OK != status )
            {
                if(GSA_INVALID_HANDLE != l_session->listmgr_ac_instance)
                {
                    /* Release this handle later */
                }
                if(GSA_INVALID_HANDLE != l_session->pluginmgr_ac_instance)
                {
                    /* Release this handle later */
                }
            }

            /* Lets give a callback to the client */
            if(GSA_STATUS_OK == status)
            {
                GSA_DBG_INFO(("Success : Informing Client" ));
                /*CQ:986439 - Crash seen in GSA becasue of not NULL check*/
                if(NULL != l_payload->client_callback)
                {
                    (void)l_payload->client_callback( l_payload->ac_handle,
                                            GSA_AUTOCOMPLETE_CREATE_SUCCCESS,
                                            l_payload->client_cntx );
                }
            }
            else
            {
                GSA_DBG_ERROR(("Failed : Informing Client. Status = %d", status ));

                l_session->state = GSA_AUTOCOMPLETE_STATE_FAILED;
                if(NULL != l_payload->client_callback)
                {
                    (void)l_payload->client_callback( l_payload->ac_handle,
                                            GSA_AUTOCOMPLETE_CREATE_FAILED,
                                            l_payload->client_cntx );
                }
                /* Client is expected to close the handle explicitly */
            }
        }
        GSA_PORT_free(l_payload);
    }
    GSA_DBG_INFO(("[Exit]Status = %d", status ));
    GSA_DBG_EXIT(0);
    return;
}


/*******************************************************************************
*
*  Function Name :
*
*******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*
*  \return
*
*******************************************************************************/
GSA_BASIC_STATUS GSA_SESSMGR_AC_CreateSession( GSA_PARAMETER_BAG param_bag,
                                               GSA_OPERATION_HANDLE *pAutocomplete_handle,
                                               GSA_AUTOCOMPLETE_CREATE_SESSION_CALLBACK_FN create_session_cb,
                                               GSA_USER_COOKIE user_ctx )
{
    GSA_BASIC_STATUS status = GSA_STATUS_INVALID_PARAM;
    GSA_SESSMGR_AC_SESSION_PAYLOAD *payload = NULL;
    GSA_PARAMETER_BAG l_param_bag = GSA_INVALID_HANDLE;
    GSA_INT_WORKER_THREAD_PAYLOAD worker_thrd_paylaod;

    GSA_DBG_ENTER(("GSA_SESSMGR_AC_CreateSession"));

    GSA_DBG_INFO(("<GSA_SESSMGR_AC_CreateSession> \n[Input] param_bag = %d", param_bag));

    if(NULL != pAutocomplete_handle)
    {
        /*CQ:986439 - Crash seen in GSA becasue of not NULL check*/
        if(NULL != create_session_cb)
        {
            status = GSA_SESSMGR_AC_CreateInstance(pAutocomplete_handle);   /*  */

            if( GSA_STATUS_OK == status )
            {
                status = GSA_PARAMMGR_CopyParamBag( &l_param_bag, param_bag );
                if( GSA_STATUS_OK == status )
                {
                    payload = GSA_PORT_malloc(sizeof(GSA_SESSMGR_AC_SESSION_PAYLOAD));
                    if( NULL != payload )
                    {
                        payload->ac_handle       = *pAutocomplete_handle;
                        payload->criteria        = l_param_bag;
                        payload->client_callback = create_session_cb;
                        payload->client_cntx     = user_ctx;

                        worker_thrd_paylaod.handler        = GSA_SESSMGR_AC_CreateSession_Handler;
                        worker_thrd_paylaod.pHandler_param = payload;
                        worker_thrd_paylaod.type           = GSA_INT_WORKER_THREAD_PAYLOAD_TYPE_AC_CREATE_SESSION;

                        status = GSA_TASK_PostNewWork ( &worker_thrd_paylaod );
                    }
                    else
                    {
                        status = GSA_STATUS_OUT_OF_MEMORY;
                    }

                    GSA_DBG_INFO(("</GSA_SESSMGR_AC_CreateSession> \n[Output] Session = 0x%X",*pAutocomplete_handle ));
                }
            }
            else
            {
                status = GSA_SESSMGR_DestroyUniqueHandle(*pAutocomplete_handle);
                GSA_DBG_ERROR(( "GSA_SESSMGR_AC_CreateInstance "));
            }
        }
    }

    GSA_DBG_INFO(("</GSA_SESSMGR_AC_CreateSession> \n[Output]Status = %d", status));
    GSA_DBG_EXIT(status);
    return status;
}

/*******************************************************************************
*
*  Function Name : GSA_SESSMGR_NotifyAutoCompleteResult
*  Description   : Function for processing AC results received from the plugins.
*
*  Parameters    : payload_type, *pHandler_param
*  Returns       : void
*
******************************************************************************/
static GSA_BASIC_STATUS GSA_SESSMGR_NotifyAutoCompleteResult( GSA_INT_WORKER_THREAD_PAYLOAD_TYPE payload_type,
                                                   void* pHandler_param )
{
    GSA_BASIC_STATUS status = GSA_STATUS_OK;
    GSA_SESSMGR_RESULT_HANDLER_PAYLOAD *l_payload = (GSA_SESSMGR_RESULT_HANDLER_PAYLOAD *)pHandler_param;
    GSA_RESULT_SYSTEM_DLIST l_result_list = GSA_INVALID_HANDLE;
    GSA_SESSMGR_AUTOCOMPLETE_SESSION   *l_ac_session = NULL;
    GSA_SESSMGR_AUTOCOMPLETE_STOP_USER_CNTX *l_pluginmgr_stop_user_cntx = NULL;
    uint32_t result_count = 0U;
    SYSTEM_STATUS sysstatus;
    GSA_SYSTEM_STRING l_next_char_set = GSA_INVALID_HANDLE;
    uint32_t max_results_in_plugin = 0U;
    uint32_t active_plugin_cnt = 0U;
    bool isComplete= FALSE;
    bool isPluginmgrNotRunning = TRUE;
    GSA_AUTOCOMPLETE_START_STATUS ac_start_status = GSA_AUTOCOMPLETE_START_STATUS_UNDEF;
    SYSTEMUTIL_HDL_Handle_t ac_stop_user_cntx_sysutil_handle = SYSTEMUTIL_INVALID_HANDLE;

    GSA_DBG_ENTER(("GSA_SESSMGR_NotifyAutoCompleteResult"));

    if((NULL != l_payload) && (NULL != l_payload->ac_session))
    {
        GSA_DBG_INFO(("[Input] payload = 0x%X", l_payload));
        l_ac_session = l_payload->ac_session;
        if(GSA_AUTOCOMPLETE_STATE_RUNNING == l_ac_session->state)
        {
            GSA_DBG_INFO(("session = 0x%X \n State = %d \n", l_ac_session, l_ac_session->state ));

            /*If Time out occurs*/
            if(GSA_INT_WORKER_THREAD_PAYLOAD_TYPE_AC_TIMEOUT == payload_type)
            {
                GSA_DBG_INFO(("Auto complete Search timed out..."));

                l_ac_session->alarm_info.alarm_is_running = GSA_FALSE;
                l_ac_session->alarm_info.alaram_handle = SYSTEMALARM_HANDLE_ILLEGAL;
                /* No need to free as current payload is timeout payload and freed at the end */
                l_ac_session->timeout_payload = NULL;

                /*Destroy the systemutil handle*/
                if(GSA_INVALID_HANDLE != l_ac_session->alarm_info.alarm_user_cntx)
                {
                    if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HDL_Destroy(l_ac_session->alarm_info.alarm_user_cntx))
                    {
                        GSA_DBG_ERROR(("SYSTEMUTIL_HDL_Destroy failed"));
                    }
                    else
                    {
                        l_ac_session->alarm_info.alarm_user_cntx = GSA_INVALID_HANDLE;
                    }
                }

                l_ac_session->state = GSA_AUTOCOMPLETE_STATE_STOPPING_SELF_INITIATED;
                l_pluginmgr_stop_user_cntx = GSA_PORT_malloc(sizeof(GSA_SESSMGR_AUTOCOMPLETE_STOP_USER_CNTX));

                if(NULL != l_pluginmgr_stop_user_cntx )
                {
                    l_pluginmgr_stop_user_cntx->sessmgr_handle = l_ac_session;
                    l_pluginmgr_stop_user_cntx->client_cb      = NULL;
                    if( (GSA_STATUS_OK == GSA_CreateSysUtilHandle((void *)l_pluginmgr_stop_user_cntx, &ac_stop_user_cntx_sysutil_handle)) &&
                        (SYSTEMUTIL_INVALID_HANDLE != ac_stop_user_cntx_sysutil_handle) )
                    {

                        (void)GSA_PLUGINMGR_StopAutoComplete( l_ac_session->pluginmgr_ac_instance,
                                                        GSA_SESSMGR_AutoCompleteStopNotifyCB,
                                                        ac_stop_user_cntx_sysutil_handle );
                    }
                }
            }
            else if(GSA_TRUE == l_ac_session->alarm_info.alarm_is_running)
                 /* Cancel the Alarm if it is running as handler triggered for aggregating results */
            {
                GSA_DBG_INFO(("Going to cancel the alarm"));

                GSA_INT_Cancel_Alarm(l_ac_session->alarm_info.alaram_handle);
                l_ac_session->alarm_info.alarm_is_running = GSA_FALSE;
                l_ac_session->alarm_info.alaram_handle = SYSTEMALARM_HANDLE_ILLEGAL;

                /*Destroy the systemutil handle*/
                if(GSA_INVALID_HANDLE != l_ac_session->alarm_info.alarm_user_cntx)
                {
                    if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HDL_Destroy(l_ac_session->alarm_info.alarm_user_cntx))
                    {
                        GSA_DBG_ERROR(("SYSTEMUTIL_HDL_Destroy failed"));
                    }
                }

                /*Free the timeout payload as we are cancelling the alarm*/
                if(NULL != l_ac_session->timeout_payload)
                {
                    GSA_PORT_free(l_ac_session->timeout_payload);
                    /*Just in case Alarm CB is triggered*/
                    l_ac_session->timeout_payload = NULL;
                }
            }
            else
            {
                /* No Alarm is active for AC Session. */
            }

            /* Going to ask List_mgr for collation */
            status = GSA_LISTMGR_RetriveAutoCompleteResults( l_ac_session->listmgr_ac_instance,
                                                             l_ac_session->pluginmgr_ac_instance,
                                                             &l_result_list,
                                                             l_payload->reqd_count,
                                                             &l_next_char_set,
                                                             &max_results_in_plugin,
                                                             &isComplete );

            if(GSA_STATUS_OK == status)
            {
                GSA_DBG_INFO(("[Output] max_results_in_plugin = %d", max_results_in_plugin));
                GSA_DBG_INFO(("GSA_LISTMGR_RetriveAutoCompleteResults-payload_type = %d", payload_type));
                if( (TRUE == isComplete) || (GSA_INT_WORKER_THREAD_PAYLOAD_TYPE_AC_TIMEOUT == payload_type) )
                {
                    /* Collation is done, reset all the result sets */
                    (void)GSA_PLUGINMGR_ResetACResultsSet(l_ac_session->pluginmgr_ac_instance);
                    /* Its complete, chage the state */
                    l_ac_session->state = GSA_AUTOCOMPLETE_STATE_NOT_RUNNING;
                    if(GSA_INVALID_HANDLE != l_result_list)
                    {
                        sysstatus = SYSTEMUTIL_DLIST_Count((SYSTEMUTIL_DLIST_List_t)l_result_list,
                                                &result_count );
                        if(SYSTEMUTIL_STATUS_OK != sysstatus)
                        {
                            GSA_DBG_ERROR(("SYSTEMUTIL_DLIST_Count failed"));
                            status = GSA_STATUS_FAILED;
                        }
                        GSA_DBG_INFO(("Number of auto complete results = %d",result_count));
                    }
                    else
                    {
                        GSA_DBG_WARN(("Result D List is empty.. No results from plugins...Search timed out"));
                    }

                    GSA_PLUGINMGR_AUTOCOMPLETE_GetActivePlugInCnt(
                                                      l_ac_session->pluginmgr_ac_instance,
                                                     &active_plugin_cnt);

                    if((GSA_INT_WORKER_THREAD_PAYLOAD_TYPE_AC_TIMEOUT == payload_type) &&
                       (active_plugin_cnt != 0U))
                    {
                        ac_start_status = GSA_AUTOCOMPLETE_TIME_OUT;
                    }
                    else
                    {
                        ac_start_status = GSA_AUTOCOMPLETE_START_SUCCCESS;
                    }

                    /* Lets see if pluginmgr is still running, if so, will self initiate stop */
                    isPluginmgrNotRunning = FALSE;
                    (void)GSA_PLUGINMGR_isAutoCompleteFinished( l_ac_session->pluginmgr_ac_instance,
                                                          &isPluginmgrNotRunning );
                    if( FALSE == isPluginmgrNotRunning )
                    {/* Search is still running in Pluginmgr, got to stop it */

                        GSA_DBG_INFO(("PluginMgr is still running. Going for self_initiated stop" ));

                        l_ac_session->state = GSA_AUTOCOMPLETE_STATE_STOPPING_SELF_INITIATED;

                        if(NULL == l_pluginmgr_stop_user_cntx)
                        {
                            l_pluginmgr_stop_user_cntx = GSA_PORT_malloc(sizeof(GSA_SESSMGR_AUTOCOMPLETE_STOP_USER_CNTX));
                        }

                        if(NULL != l_pluginmgr_stop_user_cntx )
                        {
                            l_pluginmgr_stop_user_cntx->sessmgr_handle = l_ac_session;
                            l_pluginmgr_stop_user_cntx->client_cb      = NULL;
                            if( (GSA_STATUS_OK == GSA_CreateSysUtilHandle((void *)l_pluginmgr_stop_user_cntx, &ac_stop_user_cntx_sysutil_handle)) &&
                                (SYSTEMUTIL_INVALID_HANDLE != ac_stop_user_cntx_sysutil_handle) )
                            {
                                (void)GSA_PLUGINMGR_StopAutoComplete( l_ac_session->pluginmgr_ac_instance,
                                                                GSA_SESSMGR_AutoCompleteStopNotifyCB,
                                                                (GSA_USER_COOKIE)ac_stop_user_cntx_sysutil_handle );
                            }
                        }
                        else
                        {
                            /* I think this is the best I can do :( */
                            l_ac_session->state = GSA_AUTOCOMPLETE_STATE_NOT_RUNNING;

                            GSA_DBG_ERROR(("Stopping Pluginmgr failed as memory allocation failed!!!" ));
                        }
                    }
                }
            }
            else
            {
                GSA_DBG_ERROR(("Listmgr Failed to collate results. status = %d", status));

                /* If timeout happened and no results available then Timeout status
                   should be provided to client. Otherwise Failure status will be provided. */
                if(GSA_INT_WORKER_THREAD_PAYLOAD_TYPE_AC_TIMEOUT == payload_type)
                {
                    ac_start_status = GSA_AUTOCOMPLETE_TIME_OUT;
                }
                else
                {
                    ac_start_status = GSA_AUTOCOMPLETE_START_FAILED;
                }

                result_count= 0U;
                l_next_char_set = GSA_INVALID_HANDLE;
                max_results_in_plugin = 0U;
            }

            /* CQ:986439 - Crash seen in GSA becasue of not NULL check. */
            if((NULL != l_payload->client_search_cb) &&
               (GSA_AUTOCOMPLETE_START_STATUS_UNDEF < ac_start_status) &&
               (GSA_AUTOCOMPLETE_START_STATUS_LAST_VALUE > ac_start_status))
            {
                    (void)l_payload->client_search_cb( l_ac_session->handle,
                                                   l_result_list,
                                                   result_count,
                                                   l_next_char_set,
                                                   max_results_in_plugin,
                                                   ac_start_status,
                                                   (GSA_USER_COOKIE)l_payload->client_user_cntx );
            }
        }
    }

    if(NULL != l_payload)
    {
        GSA_PORT_free((void *)l_payload);
    }


    GSA_DBG_EXIT(0);
    return status;
}

/*******************************************************************************
*
*  Function Name :  GSA_SESSMGR_ACAlarmTimeoutHandler
*
*******************************************************************************/
/*!
*  \brief           This function will handle autocomplete start operation
*                   timeout scenario.
*
*  \param[in]       payload_type - Type of Payload to handler
*  \param[in]       pHandler_param - Payload corresponding to payload type.
*
*  \return          None
*
*******************************************************************************/
static void GSA_SESSMGR_ACAlarmTimeoutHandler( GSA_INT_WORKER_THREAD_PAYLOAD_TYPE payload_type,
                                                   void* pHandler_param )
{
    GSA_BASIC_STATUS status = GSA_STATUS_OK;
    GSA_SESSMGR_AUTOCOMPLETE_SESSION *l_ac_session = (GSA_SESSMGR_AUTOCOMPLETE_SESSION *)pHandler_param;

    GSA_DBG_ENTER(("GSA_SESSMGR_ACAlarmTimeoutHandler"));

    GSA_DBG_INFO((" l_ac_session = 0x%X", l_ac_session));

    if((NULL != l_ac_session) &&
       (GSA_AUTOCOMPLETE_STATE_RUNNING == l_ac_session->state) &&
       (GSA_TRUE == l_ac_session->alarm_info.alarm_is_running))
    {
        status = GSA_SESSMGR_NotifyAutoCompleteResult(payload_type, l_ac_session->timeout_payload);
    }

    status = status;

    GSA_DBG_INFO((" status = 0x%X ", status));

    GSA_DBG_EXIT(0);
}

/*******************************************************************************
*
*  Function Name :  GSA_SESSMGR_AutoCompleteStart_Handler
*
*******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*
*  \return
*
*******************************************************************************/
static void GSA_SESSMGR_AutoCompleteDestroy_Handler (GSA_INT_WORKER_THREAD_PAYLOAD_TYPE payload_type,
                                                     void* pHandler_param)
{
    GSA_BASIC_STATUS status = GSA_STATUS_INVALID_PARAM;
    GSA_SESSMGR_DESTROY_AC_SESSION_PAYLOAD *pAc_destroy_param =
            (GSA_SESSMGR_DESTROY_AC_SESSION_PAYLOAD*) pHandler_param;
    GSA_SESSMGR_AUTOCOMPLETE_SESSION    *pAc_session = NULL;

    GSA_DBG_ENTER(("GSA_SESSMGR_AutoCompleteDestroy_Handler"));

    (void)GSA_SESSMGR_SemLock();

    if ((pAc_destroy_param != NULL))
    {
        pAc_session = GSA_SESSMGR_DecodeUniqueHandle(pAc_destroy_param->ac_handle);

        if (pAc_session != NULL)
        {
            status = GSA_PLUGINMGR_DestroyAutoCompleteInstance(pAc_session->pluginmgr_ac_instance);

            if(GSA_STATUS_OK != status)
            {
                GSA_DBG_ERROR(("GSA_PLUGINMGR_DestroyAutoCompleteInstance failed with status = %d", status ));
            }

            status = GSA_LISTMGR_DestroyAutoCompleteInstance(pAc_session->listmgr_ac_instance);

            if(GSA_STATUS_OK != status)
            {
                GSA_DBG_ERROR(("GSA_LISTMGR_DestroyAutoCompleteInstance failed with status = %d", status));

            }

            status = GSA_PARAMMGR_ParameterBagDestroy(pAc_session->search_criteria);

            if(GSA_STATUS_OK != status)
            {
                GSA_DBG_ERROR(("GSA_PARAMMGR_ParameterBagDestroy failed with status = %d", status ));

            }
            status = GSA_SESSMGR_DestroyUniqueHandle(pAc_destroy_param->ac_handle);
            if(GSA_STATUS_OK != status)
            {
                GSA_DBG_ERROR(("GSA_SESSMGR_DestroyUniqueHandle failed"));
            }

            /* Fire Callback to client */
            if (GSA_STATUS_OK == status)
            {
                if(NULL != pAc_destroy_param->client_callback)
                {
                    (void)pAc_destroy_param->client_callback(pAc_destroy_param->ac_handle,
                                                   GSA_AUTOCOMPLETE_DESTROY_SUCCESS,
                                                   pAc_destroy_param->client_cntx);
                }
                else
                {
                    GSA_DBG_INFO(("client_callback is NULL"));
                }
            }
            else
            {
                if(NULL != pAc_destroy_param->client_callback)
                {
                    (void)pAc_destroy_param->client_callback(pAc_destroy_param->ac_handle,
                                                   GSA_AUTOCOMPLETE_DESTROY_FAILED,
                                                   pAc_destroy_param->client_cntx);
                }
            }

            pAc_session->search_req_queue.isValid = FALSE;

            if (NULL != pAc_session->search_req_queue.payload)
            {
                GSA_PORT_free(pAc_session->search_req_queue.payload);
            }

            pAc_session->state        = GSA_AUTOCOMPLETE_STATE_UNINITIATED;
            pAc_session->availability = GSA_FREE;
            status = GSA_STATUS_OK;     /* Client can't do anything if one of the module fails to terminate. Logs are enough
                                           so, as far as client is concerned, its successful */

        } /* End of Session Validity */

        GSA_PORT_free((void *) pAc_destroy_param);

    } /* End of Destroy Parameter Validity Check*/

    (void)GSA_SESSMGR_SemUnlock();
    GSA_DBG_EXIT(0);
}


/*******************************************************************************
*
*  Function Name :  GSA_SESSMGR_AutoCompleteStart_Handler
*
*******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*
*  \return
*
*******************************************************************************/
static void GSA_SESSMGR_AutoCompleteStart_Handler( GSA_INT_WORKER_THREAD_PAYLOAD_TYPE payload_type,
                                                   void* pHandler_param)
{
    GSA_BASIC_STATUS status = GSA_STATUS_NOT_OK;
    GSA_SESSMGR_AUTOCOMPLETE_START_PARAM *payload = (GSA_SESSMGR_AUTOCOMPLETE_START_PARAM *)pHandler_param;
    GSA_SESSMGR_RESULT_HANDLER_PAYLOAD *handler_payload = NULL;
    GSA_AUTOCOMPLETE_CONFIGURATIONS auto_config;
    GSA_SYS_ALRAM_TIMEOUT_CONFIG alarm_config;
    bool free_payload = false;
    SYSTEMUTIL_HDL_Handle_t ac_session_sysutil_handle = SYSTEMUTIL_INVALID_HANDLE;

    GSA_DBG_ENTER(("GSA_SESSMGR_AutoCompleteStart_Handler"));

    if(NULL != payload)
    {
        free_payload = true;
        if(NULL != payload->session_handle)
        {
            GSA_DBG_INFO(("[Input] Session_handle = 0x%X\n State = %d", payload->session_handle,
                                                                        payload->session_handle->state));

            switch(payload->session_handle->state)
            {
                case GSA_AUTOCOMPLETE_STATE_NOT_RUNNING:
                {
                    payload->session_handle->alarm_info.alarm_is_running = GSA_FALSE;
                    payload->session_handle->alarm_info.alaram_handle = SYSTEMALARM_HANDLE_ILLEGAL;
                    payload->session_handle->timeout_payload = NULL;
                    payload->session_handle->alarm_info.alarm_user_cntx = GSA_INVALID_HANDLE;
                    payload->session_handle->alarm_info.alarm_client_time_out_user_cntx = GSA_INVALID_HANDLE;

                    payload->session_handle->state = GSA_AUTOCOMPLETE_STATE_RUNNING;

                    handler_payload = GSA_PORT_malloc(sizeof(GSA_SESSMGR_RESULT_HANDLER_PAYLOAD));
                    if( NULL != handler_payload )
                    {
                        handler_payload->ac_session       = payload->session_handle;
                        handler_payload->client_search_cb = payload->autocomplete_start_cb;
                        handler_payload->client_user_cntx = payload->user_ctx;
                        handler_payload->reqd_count = payload->num_result_elems;    /*chethan*/

                        status = GSA_PLUGINMGR_StartAutocomplete( payload->session_handle->pluginmgr_ac_instance,
                                                                  &(payload->autocomplete_str),      /* I don't think this is required, so remove from later */
                                                                  payload->num_result_elems, /* Believe me, you need this */
                                                                  GSA_SESSMGR_NotifyAutoCompleteResult,
                                                                  handler_payload,
                                                                  GSA_INT_WORKER_THREAD_PAYLOAD_TYPE_AC_COLLATE );
                        if(GSA_STATUS_OK != status)
                        {
                            payload->session_handle->state = GSA_AUTOCOMPLETE_STATE_NOT_RUNNING;

                            /* Give a callback to client reporting the error */
                            /*CQ:986439 - Crash seen in GSA becasue of not NULL check*/
                            if(NULL != payload->autocomplete_start_cb)
                            {
                                (void)payload->autocomplete_start_cb( payload->session_handle->handle,
                                                            GSA_INVALID_HANDLE,
                                                            0U,
                                                            GSA_INVALID_HANDLE,
                                                            0U,
                                                            GSA_AUTOCOMPLETE_START_FAILED,
                                                            payload->user_ctx );
                            }
                            GSA_PORT_free(handler_payload);
                            GSA_DBG_ERROR(("Failed to start autocomplete in pluginmgr, status = %d", status));
                        }
                        else
                        {
                            memset(&auto_config, 0x0, sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS));
                            status = GSA_PLUGINMGR_GetAutocompleteConfig(payload->session_handle->pluginmgr_ac_instance, &auto_config);

                            /* Setting alarm for configured timeout limit */
                            if((GSA_STATUS_OK == status) && (auto_config.time_out_limit))
                            {
                                payload->session_handle->timeout_payload = GSA_PORT_malloc(sizeof(GSA_SESSMGR_RESULT_HANDLER_PAYLOAD));

                                if(NULL != payload->session_handle->timeout_payload)
                                {
                                    memcpy(payload->session_handle->timeout_payload, handler_payload, sizeof(GSA_SESSMGR_RESULT_HANDLER_PAYLOAD));
                                    if( (GSA_STATUS_OK == GSA_CreateSysUtilHandle((void *)payload->session_handle, &ac_session_sysutil_handle)) &&
                                                (SYSTEMUTIL_INVALID_HANDLE != ac_session_sysutil_handle) )
                                    {

                                        alarm_config.timeout               = auto_config.time_out_limit;
                                        alarm_config.pUsr_cnxt             = ac_session_sysutil_handle;
                                        alarm_config.alarm_callback        = GSA_SESSMGR_AC_Alarm_Callback;

                                        /*Function to set the alarm data and Get the Alarm handle*/
                                        GSA_INT_Set_Alarm(&alarm_config, &(payload->session_handle->alarm_info.alaram_handle));

                                        payload->session_handle->alarm_info.alarm_is_running = GSA_TRUE;
                                        /*Saving the systemutil handle created could not be destroyed in case CB didnt come */
                                        payload->session_handle->alarm_info.alarm_user_cntx = ac_session_sysutil_handle;
                                    }
                                }
                            }
                            else
                            {
                                GSA_DBG_INFO(("Alarm not initailized"));
                            }
                        }
                    }
                    break;
                }

                case GSA_AUTOCOMPLETE_STATE_STOPPING_SELF_INITIATED:
                {
                    /* GSA is still not ready to start this search, so got to queue this
                       request and then proceed */
                    if( FALSE == payload->session_handle->search_req_queue.isValid )
                    {
                        payload->session_handle->search_req_queue.isValid = TRUE;
                        payload->session_handle->search_req_queue.payload = payload;
                        /*payload->session_handle->search_req_queue.user_cb = (GSA_AUTOCOMPLETE_STOP_CALLBACK_FN)payload->autocomplete_start_cb;*/
                        payload->session_handle->search_req_queue.user_cntx = payload->user_ctx;
                        free_payload = false;
                    }
                    else
                    {
                         /* THis is an illegal operation as the previous search request is still queued and without
                            stopping it, the client is requesting new autocomplete search */
                         GSA_DBG_ERROR(("Illegal operation. Trying to start a new search when previous has not even stated!!!" ));

                         if(NULL != payload->autocomplete_start_cb)
                         {
                             (void)payload->autocomplete_start_cb( payload->session_handle->handle,
                                                         GSA_INVALID_HANDLE,
                                                         0U,
                                                         GSA_INVALID_HANDLE,
                                                         0U,
                                                         GSA_AUTOCOMPLETE_START_FAILED,
                                                         payload->user_ctx );
                         }
                    }
                    break;
                }

                default:
                {
                    GSA_DBG_ERROR(("Session found to be in unexpected state!!! state = %d", payload->session_handle->state));
                    if(NULL != payload->autocomplete_start_cb)
                    {
                        (void)payload->autocomplete_start_cb( payload->session_handle->handle,
                                                    GSA_INVALID_HANDLE,
                                                    0U,
                                                    GSA_INVALID_HANDLE,
                                                    0U,
                                                    GSA_AUTOCOMPLETE_START_FAILED,
                                                    payload->user_ctx );
                    }
                    break;
                }
            }
        }
    }

    if(free_payload)
    {
        GSA_PORT_free((void *)payload);
    }

    GSA_DBG_INFO(("Exit" ));
    GSA_DBG_EXIT(0);
    return;
}

/*******************************************************************************
*
*  Function Name :
*
*******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*
*  \return
*
*******************************************************************************/
GSA_BASIC_STATUS GSA_SESSMGR_AutoCompleteStart( GSA_STRING_DATA *autocomplete_str,
                                                GSA_OPERATION_HANDLE autocomplete_handle,
                                                uint32_t num_result_elems,
                                                GSA_AUTOCOMPLETE_START_CALLBACK_FN autocomplete_start_cb,
                                                GSA_USER_COOKIE user_ctx )
{
    GSA_BASIC_STATUS status = GSA_STATUS_INVALID_PARAM;
    GSA_SESSMGR_AUTOCOMPLETE_SESSION *l_ac_session = NULL;
    GSA_SESSMGR_AUTOCOMPLETE_START_PARAM *payload = NULL;
    GSA_INT_WORKER_THREAD_PAYLOAD worker_thrd_payload;

    GSA_DBG_ENTER(("GSA_SESSMGR_AutoCompleteStart"));

    GSA_DBG_INFO(("[Input] Session = 0x%X", autocomplete_handle));
    l_ac_session = GSA_SESSMGR_DecodeUniqueHandle(autocomplete_handle);
    /* CQ:986439 - Crash seen in GSA becasue of not NULL check */
    /* CQ:1151179 - Input String should be verified */
    if( (NULL == l_ac_session) || (NULL == autocomplete_start_cb) ||
        (NULL == autocomplete_str) )
    {
        GSA_DBG_ERROR(("GSA_SESSMGR_AutoCompleteStart failed as NULL passed "));
    }
    else if((GSA_STATUS_OK != GSA_INT_VerifyString(autocomplete_str)))
    {
        GSA_DBG_ERROR(("GSA_INT_VerifyString failed"));
    }
    else
    {
        status = GSA_STATUS_ILLEGAL_OPERATION;
        if( (GSA_ALLOCATED == l_ac_session->availability) &&
            (GSA_AUTOCOMPLETE_STATE_STOPPING_USER_INITIATED != l_ac_session->state) &&
            ( (GSA_AUTOCOMPLETE_STATE_NOT_RUNNING == l_ac_session->state) ||
              (GSA_AUTOCOMPLETE_STATE_STOPPING_SELF_INITIATED == l_ac_session->state) ))     /* More checks if required */
        {
            /* Proceed only if session is not_running or self_initiated_stop is running (Which
               caller is unaware of) */

           /*Freeing the Autocomplete string which was previously stored( this is not the first AC search)*/
            if(GSA_STRING_TYPE_UNDEF != l_ac_session->autocomplete_str.string_type)
            {
                (void)GSA_INT_StringFree((void *)&(l_ac_session->autocomplete_str),
                                                    GSA_UTIL_STRING_TYPE_API_CRI_STR);

                l_ac_session->autocomplete_str.string_type = GSA_STRING_TYPE_UNDEF;
            }

            status = GSA_STATUS_OUT_OF_MEMORY;
            payload = GSA_PORT_malloc(sizeof(GSA_SESSMGR_AUTOCOMPLETE_START_PARAM));
            if(NULL != payload)
            {
                payload->autocomplete_start_cb = autocomplete_start_cb;
                payload->num_result_elems      = num_result_elems;
                payload->session_handle        = l_ac_session;
                payload->user_ctx              = user_ctx;

                (void)GSA_INT_StringCopy( &(payload->autocomplete_str),
                                    GSA_UTIL_STRING_TYPE_API_CRI_STR,
                                    autocomplete_str,
                                    GSA_UTIL_STRING_TYPE_API_CRI_STR );

                if(GSA_STATUS_OK == GSA_INT_VerifyString(&(payload->autocomplete_str)))
                {
                    if( GSA_STRING_TYPE_PLAIN_STRING == payload->autocomplete_str.string_type)
                    {
                        l_ac_session->autocomplete_str.string_type = GSA_STRING_TYPE_PLAIN_STRING;
                        if(NULL != payload->autocomplete_str.string.plain_string.pString)
                        {
                            l_ac_session->autocomplete_str.string.plain_string.pString = (payload->autocomplete_str.string.plain_string.pString);
                        }
                        else
                        {
                            GSA_DBG_WARN(("Plain string is NULL"));
                        }
                    }
                    else if( GSA_STRING_TYPE_SYSTEM_STRING == payload->autocomplete_str.string_type)
                    {
                        l_ac_session->autocomplete_str.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
                        if(SYSTEMSTRING_NULL_HANDLE != payload->autocomplete_str.string.system_string)
                        {
                            l_ac_session->autocomplete_str.string.system_string = payload->autocomplete_str.string.system_string;
                        }
                        else
                        {
                            GSA_DBG_WARN(("System string in Invalid"));
                        }
                    }
                    else
                    {
                        l_ac_session->autocomplete_str.string_type = GSA_STRING_TYPE_UNDEF;
                    }
                    worker_thrd_payload.handler        = GSA_SESSMGR_AutoCompleteStart_Handler;
                    worker_thrd_payload.pHandler_param = payload;
                    worker_thrd_payload.type           = GSA_INT_WORKER_THREAD_PAYLOAD_TYPE_AC_START_SEARCH;

                    status = GSA_TASK_PostNewWork( &worker_thrd_payload );
                }
                else
                {
                    GSA_DBG_ERROR(("Not able to copy autocomplete string"));
                    status = GSA_STATUS_NOT_OK;
                }
            }
        }
        else
        {
            GSA_DBG_ERROR(("Start Search failed. Invalid condition. Availability = %d  State = %d", l_ac_session->availability,
                      l_ac_session->state));
        }
    }

    if((GSA_STATUS_OK != status) && (NULL != payload))
    {
        GSA_PORT_free((void *)payload);
    }

    GSA_DBG_INFO(( "[Output] Status = %d", status));
    GSA_DBG_EXIT(status);
    return status;
}

/*******************************************************************************
*
*  Function Name :
*
*******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*
*  \return
*
*******************************************************************************/
static GSA_BASIC_STATUS GSA_SESSMGR_AutoCompleteStopNotifyCB( GSA_AUTOCOMPLETE_STOP_STATUS stop_status,
                                                              GSA_PLUGINMGR_INSTANCE plugin_mgr_instance,
                                                              GSA_USER_COOKIE user_cntxt )
{
    GSA_SESSMGR_AUTOCOMPLETE_STOP_USER_CNTX *l_user_cntx = NULL;
    GSA_SESSMGR_AUTOCOMPLETE_SESSION *sessmgr_handle = NULL;
    GSA_BASIC_STATUS status = GSA_STATUS_OK;
    SYSTEM_STATUS util_status = SYSTEMUTIL_STATUS_FAILED;

    GSA_DBG_ENTER(("GSA_SESSMGR_AutoCompleteStopNotifyCB"));
    util_status = SYSTEMUTIL_HDL_GetObject(user_cntxt, (void **) &l_user_cntx);

    if( (SYSTEMUTIL_STATUS_OK == util_status) && (NULL != l_user_cntx) )
    {
        sessmgr_handle = l_user_cntx->sessmgr_handle;

        GSA_DBG_INFO(("Session mgr state 0x%x", sessmgr_handle->state));

        switch(sessmgr_handle->state)
        {
            case GSA_AUTOCOMPLETE_STATE_STOPPING_USER_INITIATED:
            {
                sessmgr_handle->state = GSA_AUTOCOMPLETE_STATE_NOT_RUNNING;
                /*CQ:986439 - Crash seen in GSA becasue of not NULL check*/
                if(NULL != l_user_cntx->client_cb)
                {
                    (void)l_user_cntx->client_cb( sessmgr_handle->handle,
                                        stop_status,
                                        l_user_cntx->client_user_cntx);
                }
                break;
            }

            case GSA_AUTOCOMPLETE_STATE_STOPPING_SELF_INITIATED:
            {
                /* Reset session state to Not running */
                sessmgr_handle->state = GSA_AUTOCOMPLETE_STATE_NOT_RUNNING;
                if( TRUE == sessmgr_handle->search_req_queue.isValid)
                {
                    /* This means that while I was busy stopping plugin_mgr, client
                       has issued new request for autocomplete_search */
                    /* I'm already in GSA_Task context, so, can call this handler directly which is better than self
                       posting */
                    GSA_SESSMGR_AutoCompleteStart_Handler( GSA_INT_WORKER_THREAD_PAYLOAD_TYPE_AC_START_SEARCH,
                                                           sessmgr_handle->search_req_queue.payload );
                    /* GSA_SESSMGR_AutoCompleteStart_Handler will free the payload memory */
                    sessmgr_handle->search_req_queue.payload = NULL;
                    sessmgr_handle->search_req_queue.isValid = FALSE;
                }
                else
                {
                    /* This means no either no new autocomplete request was issued or the requested
                       search operation was stopped */
                    if(NULL != sessmgr_handle->search_req_queue.payload)
                    {
                        GSA_PORT_free(sessmgr_handle->search_req_queue.payload);
                        sessmgr_handle->search_req_queue.payload = NULL;
                    }
                }
                break;
            }

            case GSA_AUTOCOMPLETE_STATE_RUNNING:
            {
                break;
            }

            case GSA_AUTOCOMPLETE_STATE_UNINITIATED:
            {
                break;
            }

            case GSA_AUTOCOMPLETE_STATE_NOT_RUNNING:
            {
                break;
            }

            case GSA_AUTOCOMPLETE_STATE_FAILED:
            {
                break;
            }
            default:
            {
                GSA_DBG_INFO(("Unknown autocomplete state is %d",sessmgr_handle->state));
                break;
            }
        }

        GSA_PORT_free(l_user_cntx);

        /*Destroy the systemutil handle*/
        if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HDL_Destroy(user_cntxt))
        {
            GSA_DBG_ERROR(("SYSTEMUTIL_HDL_Destroy failed"));
        }
    }
    GSA_DBG_EXIT(status);
    return status;
}



/*******************************************************************************
*
*  Function Name :
*
*******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*
*  \return
*
*******************************************************************************/
static void GSA_SESSMGR_AutoCompleteStop_Handler( GSA_INT_WORKER_THREAD_PAYLOAD_TYPE payload_type,
                                                  void* pHandler_param)
{
    GSA_SESSMGR_AUTOCOMPLETE_SESSION    *l_ac_session = NULL;
    GSA_SESSMGR_AUTOCOMPLETE_STOP_PARAM *l_payload = pHandler_param;
    GSA_SESSMGR_AUTOCOMPLETE_STOP_USER_CNTX *l_user_cntx = NULL;
    GSA_BASIC_STATUS status = GSA_STATUS_NOT_OK;
    SYSTEMUTIL_HDL_Handle_t ac_stop_user_cntx_sysutil_handle = SYSTEMUTIL_INVALID_HANDLE;

    GSA_DBG_ENTER(("GSA_SESSMGR_AutoCompleteStop_Handler"));

    if((NULL != l_payload) && (NULL != l_payload->sess_handle))
    {
        l_ac_session = l_payload->sess_handle;

        switch(l_ac_session->state)
        {
            case GSA_AUTOCOMPLETE_STATE_RUNNING:
            {
                GSA_DBG_INFO(("session in GSA_AUTOCOMPLETE_STATE_RUNNING state"));

                /* Cancel the Alarm if it is running */
                if (GSA_TRUE == l_ac_session->alarm_info.alarm_is_running)
                {
                    GSA_INT_Cancel_Alarm(l_ac_session->alarm_info.alaram_handle);
                    l_ac_session->alarm_info.alarm_is_running = GSA_FALSE;
                    l_ac_session->alarm_info.alaram_handle = SYSTEMALARM_HANDLE_ILLEGAL;

                    /*Destroy the systemutil handle*/
                    if(GSA_INVALID_HANDLE != l_ac_session->alarm_info.alarm_user_cntx)
                    {
                        if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HDL_Destroy(l_ac_session->alarm_info.alarm_user_cntx))
                        {
                            GSA_DBG_ERROR(("SYSTEMUTIL_HDL_Destroy failed"));
                        }
                    }

                    /*Free the timeout payload as we are cancelling the alarm*/
                    if(NULL != l_ac_session->timeout_payload)
                    {
                        GSA_PORT_free(l_ac_session->timeout_payload);
                        /*Just in case Alarm CB is triggered*/
                        l_ac_session->timeout_payload = NULL;
                    }
                }

                l_user_cntx = GSA_PORT_malloc(sizeof(GSA_SESSMGR_AUTOCOMPLETE_STOP_USER_CNTX));
                if( NULL != l_user_cntx )
                {
                    l_ac_session->state = GSA_AUTOCOMPLETE_STATE_STOPPING_USER_INITIATED;

                    l_user_cntx->sessmgr_handle   = l_ac_session;
                    l_user_cntx->client_user_cntx = l_payload->user_ctx;
                    l_user_cntx->client_cb        = l_payload->autocomplete_stop_cb;
                    if( (GSA_STATUS_OK == GSA_CreateSysUtilHandle((void *)l_user_cntx, &ac_stop_user_cntx_sysutil_handle)) &&
                        (SYSTEMUTIL_INVALID_HANDLE != ac_stop_user_cntx_sysutil_handle) )
                    {
                        status = GSA_PLUGINMGR_StopAutoComplete( l_ac_session->pluginmgr_ac_instance,
                                                                 GSA_SESSMGR_AutoCompleteStopNotifyCB,
                                                                 ac_stop_user_cntx_sysutil_handle );
                        if(GSA_STATUS_OK != status)
                        {
                            l_ac_session->state = GSA_AUTOCOMPLETE_STATE_RUNNING;

                            /* Report to client here itself as we will not receive any callback */
                            GSA_DBG_ERROR(("Failed to start the auto complete stop operation in plug-ins"));
                            /*CQ:986439 - Crash seen in GSA becasue of not NULL check*/
                            if(NULL != l_payload->autocomplete_stop_cb)
                            {
                                (void)l_payload->autocomplete_stop_cb( l_ac_session->handle,
                                                     GSA_AUTOCOMPLETE_STOP_FAILED,
                                                     l_payload->user_ctx );
                            }
                        }
                        else
                        {
                            GSA_DBG_INFO(("GSA_PLUGINMGR_StopAutoComplete is successfull"));
                            /* Check with the plugins (in COMPLETED state) that the DLIST has to be destroyed or not */
                            (void)GSA_PLUGINMGR_DestroyStopAutoCompleteResults(l_ac_session->pluginmgr_ac_instance);
                        }
                    }
                }
                break;
            }

            case GSA_AUTOCOMPLETE_STATE_STOPPING_SELF_INITIATED:
            {
                GSA_DBG_INFO(("session in GSA_AUTOCOMPLETE_STATE_STOPPING_SELF_INITIATED state"));
                /* User stopping the search that was not even initialized :) */
                /* Will call him and tell that his order was successful :) */
                l_ac_session->search_req_queue.isValid = FALSE;
                if(NULL != l_payload->autocomplete_stop_cb)
                {
                    (void)l_payload->autocomplete_stop_cb( l_ac_session->handle,
                                                 GSA_AUTOCOMPLETE_STOP_SUCCESS,
                                                 l_payload->user_ctx );
                }

                if( NULL != l_ac_session->search_req_queue.payload )
                {
                    GSA_PORT_free(l_ac_session->search_req_queue.payload);
                    l_ac_session->search_req_queue.payload = NULL;
                }
                break;
            }

            default:
            {
                break;
            }
        }
    }

    if(NULL != l_payload)
    {
        GSA_PORT_free((void *)l_payload);
    }

    GSA_DBG_EXIT(0);
    return;
}

/*******************************************************************************
*
*  Function Name :
*
*******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*
*  \return
*
*******************************************************************************/
GSA_BASIC_STATUS GSA_SESSMGR_AutoCompleteStop( GSA_OPERATION_HANDLE autocomplete_handle,
                                               GSA_AUTOCOMPLETE_STOP_CALLBACK_FN autocomplete_stop_cb,
                                               GSA_USER_COOKIE user_ctx )
{
    GSA_BASIC_STATUS status = GSA_STATUS_INVALID_PARAM;
    GSA_SESSMGR_AUTOCOMPLETE_SESSION    *l_ac_session = NULL;
    GSA_SESSMGR_AUTOCOMPLETE_STOP_PARAM *l_payload = NULL;
    GSA_INT_WORKER_THREAD_PAYLOAD worker_thrd_payload;

    GSA_DBG_ENTER(("GSA_SESSMGR_AutoCompleteStop"));
    GSA_DBG_INFO(("[Input] Session = 0x%X", autocomplete_handle));

    l_ac_session = GSA_SESSMGR_DecodeUniqueHandle(autocomplete_handle);

    /*CQ:986439 - Crash seen in GSA becasue of not NULL check*/
    if(( NULL != l_ac_session) && ( autocomplete_stop_cb != NULL ))
    {
        status = GSA_STATUS_ILLEGAL_OPERATION;
        if( (GSA_ALLOCATED == l_ac_session->availability) &&
            (GSA_AUTOCOMPLETE_STATE_STOPPING_USER_INITIATED != l_ac_session->state) &&
            ( (GSA_AUTOCOMPLETE_STATE_RUNNING == l_ac_session->state) ||
              (GSA_AUTOCOMPLETE_STATE_STOPPING_SELF_INITIATED == l_ac_session->state) ) )
        {
            status = GSA_STATUS_OUT_OF_MEMORY;

            if(GSA_AUTOCOMPLETE_STATE_STOPPING_SELF_INITIATED == l_ac_session->state)
            {
                /* To avoid starting of the queued search request mark the queued
                   payload as invalid */
                l_ac_session->search_req_queue.isValid = FALSE;
            }

            l_payload = GSA_PORT_malloc(sizeof(GSA_SESSMGR_AUTOCOMPLETE_STOP_PARAM));
            if( NULL != l_payload )
            {
                l_payload->sess_handle          = l_ac_session;
                l_payload->autocomplete_stop_cb = autocomplete_stop_cb;
                l_payload->user_ctx             = user_ctx;

                worker_thrd_payload.type           = GSA_INT_WORKER_THREAD_PAYLOAD_TYPE_AC_STOP;
                worker_thrd_payload.pHandler_param = l_payload;
                worker_thrd_payload.handler        = GSA_SESSMGR_AutoCompleteStop_Handler;


                status = GSA_TASK_PostNewWork( &worker_thrd_payload );
            }
        }
        else
        {
            GSA_DBG_ERROR(("session state and availability are not valid to stop...session state = %d session avialbility = %d",
                                                        l_ac_session->state,
                                                    l_ac_session->availability));
        }
    }
    else
    {
        GSA_DBG_ERROR(("l_ac_session is NULL or autocomplete_stop_cb is NULL"));
    }
    GSA_DBG_INFO(("[Output] Status = %d", status));
    GSA_DBG_EXIT(status);
    return status;
}


/*******************************************************************************
*
*  Function Name :
*
*******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*
*  \return
*
*******************************************************************************/
GSA_BASIC_STATUS GSA_SESSMGR_AutocompleteDestroySession( GSA_OPERATION_HANDLE autocomplete_handle,
                                                         GSA_AUTOCOMPLETE_DESTROY_SESSION_CALLBACK_FN destroy_session_cb,
                                                         GSA_USER_COOKIE user_ctx )
{
    GSA_SESSMGR_DESTROY_AC_SESSION_PAYLOAD *pAc_payload = NULL;
    GSA_INT_WORKER_THREAD_PAYLOAD worker_thrd_payload;
    GSA_BASIC_STATUS status = GSA_STATUS_INVALID_PARAM;
    GSA_SESSMGR_AUTOCOMPLETE_SESSION    *l_ac_session = NULL;

    GSA_DBG_ENTER(("GSA_SESSMGR_AutocompleteDestroySession"));

    GSA_DBG_INFO(("[Input] Session = %d", autocomplete_handle));
    l_ac_session = GSA_SESSMGR_DecodeUniqueHandle(autocomplete_handle);

    if(NULL != l_ac_session)
    {

        (void)GSA_SESSMGR_SemLock();

        if( (GSA_AUTOCOMPLETE_STATE_NOT_RUNNING == l_ac_session->state) ||
            (GSA_AUTOCOMPLETE_STATE_FAILED == l_ac_session->state)||
            (GSA_AUTOCOMPLETE_STATE_STOPPING_SELF_INITIATED== l_ac_session->state)) /*sankar:has to change this*/
        {
            if( GSA_STRING_TYPE_UNDEF != l_ac_session->autocomplete_str.string_type)
            {
                (void)GSA_INT_StringFree((void *)&(l_ac_session->autocomplete_str),
                                          GSA_UTIL_STRING_TYPE_API_CRI_STR);
            }
            pAc_payload = (GSA_SESSMGR_DESTROY_AC_SESSION_PAYLOAD*)
                           GSA_PORT_malloc(sizeof(GSA_SESSMGR_DESTROY_AC_SESSION_PAYLOAD));

            if (pAc_payload != NULL)
            {
                /* Prepare auto-complete payload */
                pAc_payload->ac_handle       = autocomplete_handle;
                pAc_payload->client_callback = destroy_session_cb;
                pAc_payload->client_cntx     = user_ctx;

                /* Prepare the generic GSE Worker Payload */
                worker_thrd_payload.handler        = GSA_SESSMGR_AutoCompleteDestroy_Handler;
                worker_thrd_payload.pHandler_param = pAc_payload;
                worker_thrd_payload.type           = GSA_INT_WORKER_THREAD_PAYLOAD_TYPE_AC_DESTROY_SESSION;

                status = GSA_TASK_PostNewWork( &worker_thrd_payload );
            }
            else
            {
                status = GSA_STATUS_OUT_OF_MEMORY;
            }
        }
        else
        {
            status = GSA_STATUS_ILLEGAL_OPERATION;
            GSA_DBG_ERROR(("Autocomplete session is in Invalid State for Destroy operation. state = %d", l_ac_session->state));
        }
        (void)GSA_SESSMGR_SemUnlock();
    } /* End of Session Validity Check */

    GSA_DBG_INFO(("[output] Status = %d", status));
    GSA_DBG_EXIT(status);
    return status;
}
/*******************************************************************************
*
*  Function Name :
*
*******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*
*  \return
*
*******************************************************************************/

GSA_BASIC_STATUS GSA_SEEMGR_ParameterQueryStart(    GSA_PARAMETER_BAG  query_bag,
                                            GSA_OPERATION_HANDLE *pQuery_handle,
                                                    const GSA_PARAM_TYPE *pParam_list,
                                                             uint32_t nb_params,
                                                           uint32_t max_results,
                GSA_START_PARAM_QUERY_NOTIFY_STATUS_CALLBACK_FN query_notify_cb,
                                                       GSA_USER_COOKIE user_ctx )

{
    GSA_INT_WORKER_THREAD_PAYLOAD worker_thrd_paylaod;
    GSA_SESSMGR_START_QUERY_PARAM *payload = NULL;
    GSA_BASIC_STATUS status = GSA_STATUS_INVALID_PARAM,ret = GSA_STATUS_OK;
    GSA_PARAMETER_BAG l_param_bag = GSA_INVALID_HANDLE;
    GSA_SESSMGR_QUERY_SESSION *l_query_sess_handle = NULL;

    GSA_DBG_ENTER(("GSA_SEEMGR_ParameterQueryStart"));
    GSA_DBG_INFO(("query_bag = 0x%X",query_bag));

    ret = ret; /*To remove PC Lint warning*/

    if( (!pQuery_handle)||
        (!max_results)||
        (!query_notify_cb)||
        (!pParam_list)||
        (!nb_params)        )
    {
        GSA_DBG_ERROR(("Invalid params..........."));
        ret = GSA_STATUS_INVALID_PARAM;
    }
    else
    {
        *pQuery_handle = 0U;
        status = GSA_SESSMGR_Query_CreateInstance ( (GSA_SESSIONMGR_QUERY_INSTANCE *)pQuery_handle );
        if(GSA_STATUS_OK != status )
        {
            GSA_DBG_ERROR(("GSA_SESSMGR_Query_CreateInstance failed"));
            ret = GSA_STATUS_FAILED;
        }
        else
        {
            l_query_sess_handle = GSA_SESSMGR_DecodeUniqueHandle(*pQuery_handle);
            if(l_query_sess_handle)
            {
                l_query_sess_handle->query_state = GSA_QUERY_STATE_INTIATED;
                status = GSA_PARAMMGR_CopyParamBag( &l_param_bag, query_bag);
                if(GSA_STATUS_OK != status)
                {
                    GSA_DBG_ERROR(("GSA_PARAMMGR_CopyParamBag failed"));
                    ret = GSA_STATUS_FAILED;
                }

                if(GSA_STATUS_OK == status)
                {
                    payload = GSA_PORT_malloc(sizeof(GSA_SESSMGR_START_QUERY_PARAM));
                    if(payload)
                    {
                        payload->query_instance         = (GSA_SESSIONMGR_QUERY_INSTANCE)*pQuery_handle;
                        payload->query_bag              = l_param_bag;
                        payload->nb_params              = nb_params;
                        payload->max_results            = max_results;
                        payload->client_user_ctxt       = user_ctx;
                        payload->client_start_query_callback = query_notify_cb;
                        payload->query_session          = l_query_sess_handle;

                        /*Allocate memmory for the param list array and copy it */
                        payload->pParam_list = NULL;
                        payload->pParam_list = (GSA_PARAM_TYPE*)GSA_PORT_malloc((payload->nb_params)*
                                                                                    sizeof(GSA_PARAM_TYPE) );
                        if(payload->pParam_list)
                        {
                            memcpy(payload->pParam_list,
                                                pParam_list,
                                                            (size_t)(nb_params * (sizeof(GSA_PARAM_TYPE))));

                            worker_thrd_paylaod.type            = GSA_INT_WORKER_THREAD_PAYLOAD_TYPE_START_PARAM_QUERY;
                            worker_thrd_paylaod.pHandler_param  = (void*)payload;
                            worker_thrd_paylaod.handler         = GSA_SESSMGR_QueryStartHandler;

                            ret = GSA_TASK_PostNewWork ( &worker_thrd_paylaod );
                            if (GSA_STATUS_OK != ret)
                            {
                                GSA_PORT_free(payload->pParam_list);
                                GSA_PORT_free((void*)payload);
                            }
                        }
                        else
                        {
                            GSA_DBG_ERROR(("failed to allocate memmory for parameter array"));
                            /*Free the memory allocated for payload*/
                            (void)GSA_PORT_free((void*)payload);
                            ret = GSA_STATUS_OUT_OF_MEMORY;
                        }

                    }
                    else
                    {
                        GSA_DBG_ERROR(("GSA_PORT_malloc failed"));
                        ret = GSA_STATUS_OUT_OF_MEMORY;
                    }
                }
                else
                {
                    (void)GSA_SESSMGR_DestroyInstance((GSA_SESSION *)(l_query_sess_handle));
                    GSA_DBG_ERROR(( "Copy Param bag failed"));
                    ret = GSA_STATUS_FAILED;
                }
            }
        }
    }

    if(pQuery_handle)
    {
        GSA_DBG_INFO((" query handle = 0x%X",*pQuery_handle ));
    }
    GSA_DBG_EXIT(ret);
    return ret;

}
/******************************************************************************/
static void GSA_SESSMGR_QueryStartHandler ( GSA_INT_WORKER_THREAD_PAYLOAD_TYPE payload_type,
                                                           void* pHandler_param )
{
    GSA_BASIC_STATUS status = GSA_STATUS_INVALID_PARAM,ret = GSA_STATUS_OK;
    GSA_SESSMGR_START_QUERY_PARAM *payload = (GSA_SESSMGR_START_QUERY_PARAM *)pHandler_param;

    GSA_DBG_ENTER(("GSA_SESSMGR_QueryStartHandler"));

    ret = ret; /*To remove PC Lint warning*/

    if(!payload)
    {
        GSA_DBG_ERROR(("Invalid parameter........"));
        ret = GSA_STATUS_INVALID_PARAM;
    }
    else
    {
        GSA_DBG_INFO(("Query instance = 0x%X",payload->query_instance));

        status = GSA_SESSMGR_QuerySessionInitializeAndStart(payload);
        if(GSA_STATUS_OK == status)
        {
            GSA_DBG_INFO(("Going to give the status GSA_START_PARAM_QUERY_STATUS_INITIATED to client "));
            /*CQ:986439 - Crash seen in GSA becasue of not NULL check*/
            if(NULL != payload->client_start_query_callback)
            {
                (void)payload->client_start_query_callback(
                                        payload->query_instance,
                                        GSA_START_PARAM_QUERY_STATUS_INITIATED,
                                        payload->client_user_ctxt);
            }
        }
        else
        {
            GSA_DBG_ERROR(("Error..Going to give the status GSA_START_PARAM_QUERY_STATUS_FAILED to client "));
            if(NULL != payload->client_start_query_callback)
            {
                (void)payload->client_start_query_callback(
                                        payload->query_instance,
                                        GSA_START_PARAM_QUERY_STATUS_FAILED,
                                        payload->client_user_ctxt);
            }
        }
    }


    if(NULL != payload)
    {
        /*Free the memory allocated in GSA_SEEMGR_ParameterQueryStart for payload*/
        (void)GSA_PORT_free((void*)payload);
    }
    GSA_DBG_EXIT(ret);

}
/*******************************************************************************/
static GSA_BASIC_STATUS GSA_SESSMGR_QuerySessionInitializeAndStart(
                                  const GSA_SESSMGR_START_QUERY_PARAM *payload )
{
    GSA_BASIC_STATUS status = GSA_STATUS_INVALID_PARAM, ret = GSA_STATUS_OK;
    GSA_SESSMGR_QUERY_SESSION *l_sess_handle = NULL;
    GSA_SESSMGR_START_QUERY_HANDLER_PAYLOAD *p_Handller_payload = NULL;
    uint32_t    l_index = 0U;
    GSA_DBG_ENTER(("GSA_SESSMGR_QuerySessionInitializeAndStart"));
    do
    {
        if(!payload)
        {
            GSA_DBG_ERROR(("Invalid parameter......."));
            ret = GSA_STATUS_INVALID_PARAM;
        }
        else
        {
            l_sess_handle  = payload->query_session;
            if(GSA_INVALID_HANDLE != payload->query_bag)
            {
                l_sess_handle->query = payload->query_bag;
            }
            status = GSA_PLUGINMGR_CreateQueryInstance ( &(l_sess_handle->pluginmgr_query_instance),
                                                          payload->query_bag);
            if(GSA_STATUS_OK != status)
            {
                GSA_DBG_ERROR(("GSA_PLUGINMGR_CreateQueryInstance failed"));
                ret = GSA_STATUS_FAILED;
                break;
            }

            p_Handller_payload = GSA_PORT_malloc(sizeof(GSA_SESSMGR_START_QUERY_HANDLER_PAYLOAD));
            if(p_Handller_payload)
            {
                p_Handller_payload->query_session      = l_sess_handle;
                p_Handller_payload->client_query_cb    = payload->client_start_query_callback;
                p_Handller_payload->client_user_cntx   = payload->client_user_ctxt;

                /*Allocate memmory for the one to one structure*/
                l_sess_handle->p_Sess_mgr_param_value_map = NULL;

                l_sess_handle->p_Sess_mgr_param_value_map = GSA_PORT_malloc(
                                                            payload->nb_params * (sizeof(GSA_SESS_MGR_PARAM_VALUE_MAP)));
                /*fill the one to one strucre with the params requested by the
                application.*/
                if(l_sess_handle->p_Sess_mgr_param_value_map)
                {
                    l_sess_handle->nb_params = payload->nb_params;

                    /*intialize it*/
                    for(l_index = 0U;l_index < payload->nb_params;l_index ++)
                    {
                        l_sess_handle->p_Sess_mgr_param_value_map[l_index].param = payload->pParam_list[l_index];
                        l_sess_handle->p_Sess_mgr_param_value_map[l_index].nb_values = 0U;
                    }
                }
                else
                {
                    GSA_DBG_ERROR(("failed to allocate memmory for GSA_SESS_MGR_PARAM_VALUE_MAP"));
                    ret = GSA_STATUS_FAILED;
                }

                /*Start the query in plugin mgr*/
                status =  GSA_PLUGINMGR_INT_StartParamQuery(l_sess_handle->pluginmgr_query_instance,
                                                                             payload->query_bag,
                                                                             payload->pParam_list,
                                                                             payload->nb_params,
                                                                             payload->max_results,
                                                                GSA_SESSMGR_NotifyStartParamQuery,
                                                                            p_Handller_payload,
                                               GSA_INT_WORKER_THREAD_PAYLOAD_TYPE_START_PARAM_QUERY);

                if(GSA_STATUS_OK != status)
                {
                    GSA_DBG_ERROR(("GSA_PLUGINMGR_INT_StartParamQuery failed"));
                    ret = GSA_STATUS_FAILED;
                }
            }
        }
    }while(0);

    /*Free the param list first*/
    if((NULL != payload) && (NULL != payload->pParam_list))
    {
        (void)GSA_PORT_free((void*)payload->pParam_list);
    }
    else
    {
        GSA_DBG_WARN(("Payload or payload->pParam_list NULL"));
    }

    GSA_DBG_EXIT(ret);
    return ret;
}
/*******************************************************************************/


/*******************************************************************************
*
*  Function Name : GSA_SESSMGR_NotifyStartParamQuery
*  Description   : GSA event handler for processing any start query events from
*                  the plugins and notifying to sessmgr.
*
*  Parameters    : [in] payload_type - type of the payload to identify the
                        type of work to be performed.
*                  [in] pHandler_param - parameters passed to the handler
*                       payload.
*
******************************************************************************/
static GSA_BASIC_STATUS GSA_SESSMGR_NotifyStartParamQuery(
                                GSA_INT_WORKER_THREAD_PAYLOAD_TYPE payload_type,
                                                           void* pHandler_param )
{
    GSA_BASIC_STATUS  ret = GSA_STATUS_OK;
    GSA_SESSMGR_START_QUERY_HANDLER_PAYLOAD     *l_payload =
                   (GSA_SESSMGR_START_QUERY_HANDLER_PAYLOAD *)pHandler_param;
    GSA_START_PARAM_QUERY_STATUS                query_stauts = GSA_START_PARAM_QUERY_STATUS_SUCCESS;
    uint32_t                                    l_index = 0U;

    GSA_DBG_ENTER(("GSA_SESSMGR_NotifyStartParamQuery"));
    if(NULL != l_payload)
    {
        if(GSA_INT_WORKER_THREAD_PAYLOAD_TYPE_PARAM_QUERY_SUCCESS ==
                                                            payload_type)
        {
            query_stauts = GSA_START_PARAM_QUERY_STATUS_SUCCESS;
        }
        else if(GSA_INT_WORKER_THREAD_PAYLOAD_TYPE_PARAM_QUERY_FAILED ==
                                                            payload_type)
        {
            query_stauts = GSA_START_PARAM_QUERY_STATUS_FAILED;
            ret = GSA_STATUS_FAILED;
        }
        else
        {
            GSA_DBG_ERROR(("invalid query state from plugin"));
            query_stauts = GSA_START_PARAM_QUERY_STATUS_FAILED;
        }
        /*the the number of values for each and every param and update that
        in session mgr*/
        if(l_payload->query_session->p_Sess_mgr_param_value_map)
        {
            for(l_index = 0U;l_index < l_payload->query_session->nb_params;l_index++)
            {
                (void)GSA_PLUGINMGR_GetNbValuesForParam(
                                   l_payload->query_session->pluginmgr_query_instance,
                                   l_payload->query_session->p_Sess_mgr_param_value_map[l_index].param,
                                   &(l_payload->query_session->p_Sess_mgr_param_value_map[l_index].nb_values));
            }
        }
        else
        {
            GSA_DBG_ERROR(("l_payload->query_session->p_Sess_mgr_param_value_map is NULL.. cant get nb values"));
        }
        if(l_payload->client_query_cb)
        {
            GSA_DBG_INFO(("The query handle going to send to cliet = 0x%x",
                                            l_payload->query_session));
            GSA_DBG_INFO(("The query status = %d",query_stauts));

                (void)l_payload->client_query_cb(l_payload->query_session->handle,
                                                 query_stauts,
                                                 l_payload->client_user_cntx);
        }
        else
        {
            GSA_DBG_ERROR(("Client callback is NULL"));
            ret = GSA_STATUS_FAILED;
        }
    }
    (void)GSA_PORT_free(l_payload);
    GSA_DBG_EXIT(ret);
    return ret;
}

/****************************************************************************
*
*  Function Name : GSA_SESSMGR_ParameterQueryGetResultCount
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/

GSA_BASIC_STATUS GSA_SESSMGR_ParameterQueryGetResultCount(GSA_OPERATION_HANDLE query_handle,
                                                                  GSA_PARAM_TYPE param,
                                                                  uint32_t *p_Num_values)
{
    GSA_BASIC_STATUS ret = GSA_STATUS_OK;
    GSA_SESSMGR_QUERY_SESSION *pQuerry_session  = NULL;
    uint32_t    l_index = 0U;

    GSA_DBG_ENTER(("GSA_SESSMGR_ParameterQueryGetResultCount"));
    pQuerry_session  = GSA_SESSMGR_DecodeUniqueHandle(query_handle);
    if(pQuerry_session && p_Num_values)
    {
        if( (pQuerry_session->p_Sess_mgr_param_value_map) &&
            (pQuerry_session->nb_params) )
        {
            *p_Num_values = 0U;
            /*Find the required param from the one to one mapped structure*/
            for(l_index = 0U;l_index < pQuerry_session->nb_params;l_index++)
            {
                if(param == pQuerry_session->p_Sess_mgr_param_value_map[l_index].param)
                {
                    *p_Num_values = pQuerry_session->p_Sess_mgr_param_value_map[l_index].nb_values;
                    break;
                }
            }
            GSA_DBG_INFO(("param =%d nb_values = %d",param,*p_Num_values));
        }
        else
        {
            GSA_DBG_ERROR(("nb_params is zero or p_Sess_mgr_param_value_map is NULL"));
            ret = GSA_STATUS_INVALID_PARAM;
        }
    }
    else
    {
        GSA_DBG_ERROR(("querry session or p_Num_values is NULL"));
        ret = GSA_STATUS_INVALID_PARAM;
    }

    GSA_DBG_EXIT(ret);
    return ret;
}
/****************************************************************************
*
*  Function Name : GSA_SEEMGR_ParameterQueryRetrieveValues
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/

GSA_BASIC_STATUS GSA_SEEMGR_ParameterQueryRetrieveValues(
                                           GSA_OPERATION_HANDLE     query_handle,
                                                       GSA_PARAM_TYPE param_type,
                                                         uint32_t nb_values_rqd,
                    GSA_PARAM_QUERY_RETRIEVE_VALUES_CALLBACK_FN query_notify_cb,
                                                       GSA_USER_COOKIE user_ctx)
{
    GSA_INT_WORKER_THREAD_PAYLOAD worker_thrd_payload;
    GSA_SESSMGR_QUERY_RETREAVE_VALUES_PARAM *payload = NULL;
    GSA_BASIC_STATUS ret = GSA_STATUS_OK;
    GSA_SESSMGR_QUERY_SESSION *pQuerry_session  = NULL;

    GSA_DBG_ENTER(("GSA_SEEMGR_ParameterQueryRetrieveValues"));
    pQuerry_session  = GSA_SESSMGR_DecodeUniqueHandle(query_handle);

    if( !pQuerry_session ||
        !nb_values_rqd   ||
        !query_notify_cb    )
    {
        GSA_DBG_ERROR(("Invalid parameter........."));
        ret = GSA_STATUS_INVALID_PARAM;
    }
    else
    {
        GSA_DBG_INFO(("Query handle = 0x%x number of elements = %d",
                                                query_handle,nb_values_rqd));

        payload = (GSA_SESSMGR_QUERY_RETREAVE_VALUES_PARAM*)GSA_PORT_malloc(
                                sizeof(GSA_SESSMGR_QUERY_RETREAVE_VALUES_PARAM));
        if(payload)
        {
            payload->queryHandle       = query_handle;
            payload->param_type        = param_type;
            payload->nbElemRqd         = nb_values_rqd;
            payload->clientQueryCB     = query_notify_cb;
            payload->user_ctx          = user_ctx;
        }
        worker_thrd_payload.type           = GSA_INT_WORKER_THREAD_PAYLOAD_TYPE_RETRIEVE_QUERY_VALUES;
        worker_thrd_payload.pHandler_param = (void*)payload;
        worker_thrd_payload.handler        = GSA_SESSMGR_RetreaveQueryValuesHandler;

       (void)GSA_TASK_PostNewWork ( &worker_thrd_payload );
    }

    GSA_DBG_EXIT(ret);
    return ret;

}
/*******************************************************************************
*
*  Function Name : GSA_SESSMGR_RetreaveQueryValuesHandler
*  Description   : This function retrieve the query result from each plugin and
*                  and make it one sorted list and give it to application.
*
*  Parameters    :
*  \param[in]       payload_type
*  \param[in]       pHandler_param
*  Changes       : none
*  Returns       : void
*
******************************************************************************/
static void GSA_SESSMGR_RetreaveQueryValuesHandler(GSA_INT_WORKER_THREAD_PAYLOAD_TYPE payload_type,
                                                   void* pHandler_param )
{
    GSA_BASIC_STATUS            status                      = GSA_STATUS_INVALID_PARAM,
                                query_ret_status            = GSA_STATUS_OK;
    GSA_SESSMGR_QUERY_SESSION   *pQuerry_session            = NULL;
    GEN_LIST_HANDLE             temp_list_handle            = GSA_INVALID_HANDLE;
    GSA_RESULT_SYSTEM_DLIST     plugin_d_list               = SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;
    uint32_t                    l_index                     = 0U;
    GSA_RESULT_SYSTEM_DLIST     result_list                 = SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;
    GSA_SORT_ORDER              sort_order                  = GSA_SORT_ORDER_UNDEF,
                                sort_oder_to_list = GSA_SORT_ORDER_ASCENDING;
    uint32_t                    nb_nodes_plugin_list        = 0U;
    uint32_t                    nb_nodes_sort_list          = 0U;
    uint32_t                    nb_nodes_result_list        = 0U;
    uint32_t                    node_index                  = 0U;
    SYSTEMUTIL_DLIST_ListNode_t temp_node                   = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    GSA_BOOLEAN                 data_exists                 = GSA_FALSE;
    GSA_RETRIEVE_PARAM_STATUS   status_to_cb                = GSA_RETRIEVE_PARAM_VALUE_STATUS_SUCCESS;
    GSA_SESSMGR_QUERY_RETREAVE_VALUES_PARAM *payload        = (GSA_SESSMGR_QUERY_RETREAVE_VALUES_PARAM*) pHandler_param;

    GSA_DBG_ENTER(("GSA_SESSMGR_RetreaveQueryValuesHandler"));

    if(payload)
    {
        pQuerry_session  = GSA_SESSMGR_DecodeUniqueHandle(payload->queryHandle);
        if(pQuerry_session)
        {
            for(l_index =0U;l_index < GSA_MAX_NUM_OF_PLUGINS;l_index++)
            {
                /*Retreave the values from plugin_mgr*/
                status = GSA_SESSMGR_ValidateAndGetPluginDlistHandleFromPluginMgr(pQuerry_session->pluginmgr_query_instance,
                                                                                   payload->param_type,
                                                                                   &plugin_d_list,
                                                                                   &sort_order,
                                                                                   l_index,
                                                                                   payload->nbElemRqd);

                GSA_DBG_INFO((" plugin_index = %d  sort_order: %d temp_list_handle :0x%x plugin_d_list:0x%x",l_index,
                                                                                                             sort_order,
                                                                                                             temp_list_handle,
                                                                                                             plugin_d_list));

                if( (status == GSA_STATUS_OK) && (plugin_d_list != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE))
                {
                    /*Create the temp list only first time when we have a valid pluin dlist handle.*/
                    if(temp_list_handle == GSA_INVALID_HANDLE)
                    {
                        sort_oder_to_list = sort_order;

                        GSA_DBG_INFO(("Creating a temp list handle 0x%x  payload->nbElemRqd :%d\n",temp_list_handle,payload->nbElemRqd));

                        status = GSA_INT_ListMgr_CreateListRetrieveParam(&temp_list_handle,
                                                                         payload->nbElemRqd,
                                                                         sort_order);
                        if(GSA_STATUS_OK != status)
                        {
                            GSA_DBG_ERROR(("GSA_INT_ListMgr_CreateListRetreaveParam failed"));
                            query_ret_status = GSA_STATUS_FAILED;
                        }
                    }
                    else
                    {
                        /*Check whether the sort order is same as the order which
                          we got from previous plugin. This should be same.*/
                        if(sort_oder_to_list != sort_order )
                        {
                            GSA_DBG_ERROR(("Sort order is not matching between plugin : l_index =%d",l_index));
                            query_ret_status = GSA_STATUS_FAILED;
                        }
                    }
                    /*In case creation of temp list is failed or SORT order is mismatched then no need to retrieve
                      the node data*/
                    if(query_ret_status == GSA_STATUS_OK)
                    {
                        status = GSA_INT_GetNumberOfNodesFromDList(plugin_d_list,&nb_nodes_plugin_list);

                        if( (status == GSA_STATUS_OK ) && (nb_nodes_plugin_list != 0U))
                        {
                            /*Now retrieve the node information from the particular plugin*/
                            for(node_index = 0U; node_index < nb_nodes_plugin_list; node_index++)
                             {
                                GSA_DBG_INFO((" plugin_index = %d node_index=%d",l_index,node_index));

                                /*Copying the data from plugin list to temp node*/
                                status = GSA_SESSMGR_CopyingPluginDlistDataToTempNode(plugin_d_list,
                                                                                      &temp_node);

                                if(status == GSA_STATUS_OK)
                                {
                                    GSA_DBG_INFO((" GSA_SESSMGR_CopyingPluginDlistDataToTempNode : status is OK"));

                                    /*Check for how many nodes are there in the list.. if it is non zero we have check for duplictes*/

                                    GSA_SESSMGR_AddNodeInGSATempList(temp_list_handle,
                                                                     temp_node,
                                                                     &data_exists ,
                                                                     node_index);

                                    GSA_DBG_INFO(("**** data_exists: %d ****\n",data_exists));

                                    if(data_exists)
                                    {
                                        GSA_DBG_INFO(("This data is already present in the list.. so not inserting"));

                                        GSA_DBG_INFO(("Delete the data from duplicate result.."));

                                        /*Deleting and destroying the temp node becuase of duplicate data*/
                                        status = GSA_SESSMGR_DeleteDuplicatTempDataNode(temp_node);

                                        if(status!= GSA_STATUS_OK)
                                        {
                                            GSA_DBG_ERROR(("GSA_SESSMGR_DeleteDuplicatTempDataNode is failed"));
                                        }
                                        else
                                        {
                                            temp_node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
                                        }
                                    }
                                }
                                /*if any error in second loop then come out from the loop*/
                                if(status != GSA_STATUS_OK)
                                {
                                    GSA_DBG_ERROR(("RetrieveNodeInformation OR Deleting the duplictae results are failed"));
                                    break;
                                }
                            } /*End of each plugin node*/
                        }
                    } /*Error in creation of GSA list OR Sort filed is not matched*/
                }
                /*Freeing the plugin list memory*/
                if(SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE != plugin_d_list)
                {
                    GSA_DBG_INFO(("Freeing the plugin d list memory: 0x%x",plugin_d_list));
                    query_ret_status = GSA_INT_FreeingDlistMemory(plugin_d_list);
                    plugin_d_list = SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;
                }
                /* query return status is not OK then break it from the loop*/
                if(query_ret_status != GSA_STATUS_OK)
                {
                    GSA_DBG_ERROR(("GSA_INT_ListMgr_CreateListRetrieveParam is failed OR SORT order is mismatch"));
                    break;
                }
            } /*End of pluging loop*/

            GSA_DBG_INFO(("Received the all plugig data in temp list"));

            if( GSA_INVALID_HANDLE != temp_list_handle)
            {
                (void)LIST_API_GetListCount(temp_list_handle, &nb_nodes_sort_list);

                GSA_DBG_INFO(("%d nodes are availbale in the sorted list at end",nb_nodes_sort_list));

                if(nb_nodes_sort_list)
                {
                    query_ret_status = GSA_SESSMGR_CreateAndGetResultDlistData(&result_list,
                                                                               temp_list_handle,
                                                                               payload->nbElemRqd,
                                                                               nb_nodes_sort_list,
                                                                               &nb_nodes_result_list);
                }
                (void)LIST_API_DestroyList(temp_list_handle);

                temp_list_handle = GSA_INVALID_HANDLE;

                GSA_DBG_INFO(("temp_list_handle being Destroyed"));
            }

            if(GSA_STATUS_OK == query_ret_status)
            {
                status_to_cb = GSA_RETRIEVE_PARAM_VALUE_STATUS_SUCCESS;
            }
            else
            {
                status_to_cb = GSA_RETRIEVE_PARAM_VALUE_STATUS_FAILED;
            }
            /*Call the client callback*/
            if(payload->clientQueryCB)
            {
                GSA_DBG_INFO(("The values going to send to client->"));
                GSA_DBG_INFO(("query handle = 0x%x",payload->queryHandle));
                GSA_DBG_INFO(("Result_list = 0x%x",result_list));
                GSA_DBG_INFO(("status_to_cb = %d",status_to_cb));
                GSA_DBG_INFO(("number of nodes in the result list = %d",
                                                nb_nodes_result_list));
                GSA_DBG_INFO(("user_ctx = %d",payload->user_ctx));
                (void)payload->clientQueryCB(
                                        payload->queryHandle,
                                        result_list,
                                        status_to_cb,
                                        nb_nodes_result_list,
                                        payload->user_ctx);
            }
            else
            {
                GSA_DBG_ERROR(("Client retreive payload is NULL"));
                query_ret_status = GSA_STATUS_INVALID_PARAM;
            }
        }
        GSA_PORT_free(payload);
    }
    else
    {
        GSA_DBG_ERROR(("payload is NULL"));
        query_ret_status = GSA_STATUS_FAILED;
    }

    GSA_DBG_EXIT(query_ret_status);
}
/*******************************************************************************
*
*  Function Name : GSA_SEEMGR_ParameterQueryClose
*  Description   :
*
*  Parameters    :
*  Changes       : none
*  Returns       : void
*
******************************************************************************/
GSA_BASIC_STATUS GSA_SEEMGR_ParameterQueryClose(
                                               GSA_OPERATION_HANDLE query_handle,
                    GSA_PARAM_QUERY_CLOSE_QUERY_CALLBACK_FN  close_query_notify_cb,
                                                       GSA_USER_COOKIE user_ctx)
{
    GSA_SESSMGR_CLOSE_QUERY_SESSION_PAYLOAD *pQuery_payload = NULL;
    GSA_INT_WORKER_THREAD_PAYLOAD worker_thrd_payload;
    GSA_BASIC_STATUS ret = GSA_STATUS_OK;
    GSA_SESSMGR_QUERY_SESSION *pQuery_session = NULL;

    GSA_DBG_ENTER(("GSA_SEEMGR_ParameterQueryClose"));
    GSA_DBG_INFO(("query_handle = ox%X",query_handle));

    pQuery_session  = GSA_SESSMGR_DecodeUniqueHandle(query_handle);

    if(pQuery_session)
    {
        if(GSA_QUERY_STATE_CLOSED != pQuery_session->query_state)
        {
            pQuery_payload = (GSA_SESSMGR_CLOSE_QUERY_SESSION_PAYLOAD*)
                GSA_PORT_malloc(sizeof(GSA_SESSMGR_CLOSE_QUERY_SESSION_PAYLOAD));
            if(pQuery_payload)
            {
                pQuery_payload->query_handle = query_handle;
                pQuery_payload->client_close_query_callback = close_query_notify_cb;
                pQuery_payload->client_cntx = user_ctx;

                /* Prepare the generic GSA Worker Payload */
                worker_thrd_payload.handler        = GSA_SEEMGR_ParameterQueryClose_Handler;
                worker_thrd_payload.pHandler_param = pQuery_payload;
                worker_thrd_payload.type           = GSA_INT_WORKER_THREAD_PAYLOAD_TYPE_CLOSE_PARAM_QUERY;

                (void)GSA_TASK_PostNewWork( &worker_thrd_payload );
            }
            else
            {
                GSA_DBG_ERROR(("GSA_PORT_malloc failed"));
                ret = GSA_STATUS_OUT_OF_MEMORY;
            }

        }
        else
        {
            GSA_DBG_ERROR(("query session is not in proper state.. The state = %d",pQuery_session->query_state));
            ret = GSA_STATUS_ILLEGAL_OPERATION;
        }
    }
    else
    {
        GSA_DBG_ERROR(("pQuery_session is NULL"));
        ret = GSA_STATUS_INVALID_PARAM;
    }

    GSA_DBG_EXIT(ret);
    return ret;

}
/*******************************************************************************
*
*  Function Name : GSA_SEEMGR_ParameterQueryClose_Handler
*  Description   :
*
*  Parameters    :
*  Changes       : none
*  Returns       : void
*
******************************************************************************/

static void GSA_SEEMGR_ParameterQueryClose_Handler (GSA_INT_WORKER_THREAD_PAYLOAD_TYPE payload_type,
                                                     void* pHandler_param)
{
    GSA_BASIC_STATUS status = GSA_STATUS_INVALID_PARAM,
                     ret = GSA_STATUS_OK;
    GSA_SESSMGR_CLOSE_QUERY_SESSION_PAYLOAD *pcloseQuerypayLoad =
            (GSA_SESSMGR_CLOSE_QUERY_SESSION_PAYLOAD*) pHandler_param;
    GSA_SESSMGR_QUERY_SESSION    *pCloseQuerySession = NULL;
    GSA_PARAM_QUERY_CLOSE_STATUS client_status = GSA_PARAM_QUERY_CLOSE_STATUS_SUCCESS;


    GSA_DBG_ENTER(("GSA_SEEMGR_ParameterQueryClose_Handler"));


    if(pcloseQuerypayLoad)
    {
        pCloseQuerySession  = GSA_SESSMGR_DecodeUniqueHandle(pcloseQuerypayLoad->query_handle);

        if(NULL == pCloseQuerySession)
        {
            GSA_DBG_ERROR(("NULL query handle"));
            ret = GSA_STATUS_FAILED;
        }
        else
        {
            status = GSA_PLUGINMGR_ParameterQueryClose(pCloseQuerySession->pluginmgr_query_instance);
            if(GSA_STATUS_OK != status)
            {
                GSA_DBG_ERROR(("GSA_PLUGINMGR_ParameterQueryClose failed"));
                ret = GSA_STATUS_FAILED;
            }

            status = GSA_PARAMMGR_ParameterBagDestroy(pCloseQuerySession->query);
            if(GSA_STATUS_OK != status)
            {
                GSA_DBG_ERROR(("GSA_PARAMMGR_ParameterBagDestroy failed"));
            }
            /*Free the memmory allocated for the one to one mapped
            structure in the sess_mgr*/
            if(pCloseQuerySession->p_Sess_mgr_param_value_map)
            {
                GSA_DBG_INFO(("Going to free sess_mrg one to one arrya"));
                GSA_PORT_free(pCloseQuerySession->p_Sess_mgr_param_value_map);
            }
            status = GSA_SESSMGR_DestroyUniqueHandle(pcloseQuerypayLoad->query_handle);
            if(GSA_STATUS_OK != status)
            {
                GSA_DBG_ERROR(("GSA_SESSMGR_DestroyUniqueHandle failed"));
            }

            if (pcloseQuerypayLoad->client_close_query_callback)
            {
                if(GSA_STATUS_OK == ret)
                {
                    client_status = GSA_PARAM_QUERY_CLOSE_STATUS_SUCCESS;
                    pCloseQuerySession->query_state = GSA_QUERY_STATE_CLOSED;
                }
                else
                {
                    client_status = GSA_PARAM_QUERY_CLOSE_STATUS_FAILED;
                }
                (void)pcloseQuerypayLoad->client_close_query_callback(
                                            pcloseQuerypayLoad->query_handle,
                                            client_status,
                                            pcloseQuerypayLoad->client_cntx);
            }
            else
            {
                GSA_DBG_ERROR(("client callback is NULL"));
                ret = GSA_STATUS_INVALID_PARAM;
            }
            /* CQ 1142761 : Free the Query session state */
            if (pCloseQuerySession != NULL)
            {
                pCloseQuerySession->state = GSA_SESSION_STATE_FREE;
            }
            GSA_PORT_free(pcloseQuerypayLoad);
        }
    }
    else
    {
        GSA_DBG_ERROR(("pcloseQuerypayLoad is NULL"));
        ret = GSA_STATUS_INVALID_PARAM;
    }

    GSA_DBG_EXIT(ret);
}

/*******************************************************************************
*
*  Function Name : GSA_SESSMGR_CreateSyncSem
*  Description   :
*
*  Parameters    :
*  Changes       : none
*  Returns       : void
*
******************************************************************************/
GSA_BASIC_STATUS GSA_SESSMGR_CreateSyncSem( void )
{
    GSA_BASIC_STATUS status = GSA_STATUS_NOT_OK;

    status = GSA_PORT_CreateSyncSem(&f_gsa_sessmgr_sem);

    return status;
}

/********************************************************************************/
GSA_BASIC_STATUS GSA_SESSMGR_DestroySyncSem( void )
{
    GSA_BASIC_STATUS status = GSA_STATUS_NOT_OK;

    status = GSA_PORT_DestroySyncSem(&f_gsa_sessmgr_sem);
    return status;
}
/********************************************************************************/

/****************************************************************************
*
*  Function Name : GSA_SESSMGR_SemLock
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
static GSA_BASIC_STATUS GSA_SESSMGR_SemLock( void )
{
    GSA_BASIC_STATUS status = GSA_STATUS_OK;
    SYSTEM_STATUS sys_status;

    GSA_DBG_ENTER(("GSA_SESSMGR_SemLock"));

    sys_status = SYSTEMUTIL_THR_MutexLock(&f_gsa_sessmgr_sem);
    if(SYSTEMUTIL_STATUS_OK != sys_status)
    {
        GSA_DBG_INFO(("Pending on f_gsa_pluginmgr_sem returned sys_status = 0x%X\n", sys_status));
        status = GSA_STATUS_NOT_OK;
    }
    GSA_DBG_EXIT(status);
    return status;
}



/****************************************************************************
*
*  Function Name : GSA_SESSMGR_SemUnlock
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
static GSA_BASIC_STATUS GSA_SESSMGR_SemUnlock( void )
{

    GSA_BASIC_STATUS status = GSA_STATUS_OK;
    SYSTEM_STATUS sys_status;

    GSA_DBG_ENTER(("GSA_SESSMGR_SemUnlock"));
    sys_status = SYSTEMUTIL_THR_MutexUnlock(&f_gsa_sessmgr_sem);
    if(SYSTEMUTIL_STATUS_OK != sys_status)
    {
        GSA_DBG_ERROR(("Pending on f_gsa_pluginmgr_sem returned error"));
        status = GSA_STATUS_NOT_OK;
    }
    GSA_DBG_EXIT(status);
    return status;
}



/*******************************************************************************
*
*  Function Name :
*
*******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*
*  \return
*
*******************************************************************************/
static void GSA_SESSMGR_INT_SetListInitData( GSA_LISTMGR_INITDATA *list_init_data,
                                             const GSA_SEARCH_CONFIGURATIONS *search_config )
{
     /* Init Field type */
    uint32_t l_index = 0U;
    uint8_t  source_index = 0U;

    GSA_DBG_ENTER(("GSA_SESSMGR_INT_SetListInitData"));

    GSA_DBG_INFO(("Total Number of sort criteria=%d",search_config->sort_criteria.num_sort_criterion));

    memset(&list_init_data->source_ordering_info,0U,sizeof(GSA_SOURCE_ORDERING_PRIORITY));

    for( l_index = 0U;
         l_index < search_config->sort_criteria.num_sort_criterion;
         l_index++ )
    {
        GSA_DBG_INFO(("sort field type =%d order type =%d loop_count=%d",
            search_config->sort_criteria.criteria[l_index].field_type,
            search_config->sort_criteria.criteria[l_index].order_type,
            l_index));

        switch(search_config->sort_criteria.criteria[l_index].field_type)
        {
            case GSA_RESULT_SORT_FIELD_UNDEF:
            {
                    list_init_data->list_sort_criteria.sort_criteria[l_index].field =
                        GSA_LISTMGR_SORT_FIELD_NONE;
                break;
            }
            case GSA_RESULT_SORT_FIELD_RESULT_NAME:
            {
                    list_init_data->list_sort_criteria.sort_criteria[l_index].field =
                        GSA_LISTMGR_SORT_FIELD_RESULT_NAME;
                break;
            }
            case GSA_RESULT_SORT_FIELD_START_TIME:
            {
                    list_init_data->list_sort_criteria.sort_criteria[l_index].field =
                        GSA_LISTMGR_SORT_FIELD_RESULT_START_TIME;
                break;
            }
            case GSA_RESULT_SORT_FIELD_RESULT_SOURCE:
            {
                    list_init_data->list_sort_criteria.sort_criteria[l_index].field =
                        GSA_LISTMGR_SORT_FIELD_SOURCE_ORDER;

                        /*Copy the source list which will use for source sorting*/
                    list_init_data->source_ordering_info.num_sources =
                    search_config->source_list.num_sources;

                    for(source_index = 0U;
                        source_index < (search_config->source_list.num_sources);
                        source_index ++)
                    {
                        list_init_data->source_ordering_info.source[source_index] =
                        search_config->source_list.source[source_index];
                    }
                break;
            }
            case GSA_RESULT_SORT_FIELD_RELEVANCY:
            {
                    list_init_data->list_sort_criteria.sort_criteria[l_index].field =
                        GSA_LISTMGR_SORT_FIELD_RELEVANCY;
                break;
            }
            case GSA_RESULT_SORT_FIELD_GENRE:
            {
                    list_init_data->list_sort_criteria.sort_criteria[l_index].field =
                        GSA_LISTMGR_SORT_FIELD_GENRE;
                break;
            }
            case GSA_RESULT_SORT_FIELD_SPECIAL_CHRONOLOGICAL:
            {
                    list_init_data->list_sort_criteria.sort_criteria[l_index].field =
                        GSA_LISTMGR_SORT_FIELD_SPECIAL_CHRONOLOGICAL;
                break;
            }
            case GSA_RESULT_SORT_FIELD_STAR_RATING:
            {
                    list_init_data->list_sort_criteria.sort_criteria[l_index].field =
                        GSA_LISTMGR_SORT_FIELD_STAR_RATING;
                break;
            }
            case GSA_RESULT_SORT_FIELD_YEAR_OF_RELEASE:
            {
                    list_init_data->list_sort_criteria.sort_criteria[l_index].field =
                        GSA_LISTMGR_SORT_FIELD_YEAR_OF_RELEASE;
                break;
            }
            case GSA_RESULT_SORT_FIELD_VIDEO_TYPE:
            {
                    list_init_data->list_sort_criteria.sort_criteria[l_index].field =
                        GSA_LISTMGR_SORT_FIELD_VIDEO_FORMAT;
                break;
            }
            case GSA_RESULT_SORT_FIELD_ARTIST_NAME:
            {
                list_init_data->list_sort_criteria.sort_criteria[l_index].field =
                    GSA_LISTMGR_SORT_FIELD_RESULT_ARTIST_NAME;
                break;
            }
            case GSA_RESULT_SORT_FIELD_ALBUM_NAME:
            {
                list_init_data->list_sort_criteria.sort_criteria[l_index].field =
                    GSA_LISTMGR_SORT_FIELD_RESULT_ALBUM_NAME;
                break;
            }
        	case GSA_RESULT_SORT_FIELD_ADDED_TIME:
        	{
        		list_init_data->list_sort_criteria.sort_criteria[l_index].field =
        			GSA_LISTMGR_SORT_FIELD_RESULT_ADDED_TIME;
        		break;
        	}
            case GSA_RESULT_SORT_FIELD_VIEWED_TIME:
            {
                list_init_data->list_sort_criteria.sort_criteria[l_index].field =
                GSA_LISTMGR_SORT_FIELD_RESULT_VIEW_TIME;
                break;
            }
            case GSA_RESULT_SORT_FIELD_EXPIRATION_TIME:
            {
                list_init_data->list_sort_criteria.sort_criteria[l_index].field =
                GSA_LISTMGR_SORT_FIELD_RESULT_EXPIRATION_TIME;
	        break;
	        }
            case GSA_RESULT_SORT_FIELD_DATE:
            {
                list_init_data->list_sort_criteria.sort_criteria[l_index].field =
                        GSA_LISTMGR_SORT_FIELD_RESULT_ADDED_DATE;
                break;
            }
            case GSA_RESULT_SORT_SONG_TITLE:
            {
                list_init_data->list_sort_criteria.sort_criteria[l_index].field =
                        GSA_LISTMGR_SORT_FIELD_RESULT_SONG_TITLE;
                break;
            }
            case GSA_RESULT_SORT_FIELD_SORT_NAME:
            {
                list_init_data->list_sort_criteria.sort_criteria[l_index].field =
                        GSA_LISTMGR_SORT_FIELD_SORT_NAME;
                break;
            }
            case GSA_RESULT_SORT_FIELD_DEFAULT:
            {
                list_init_data->list_sort_criteria.sort_criteria[l_index].field =
                        GSA_LISTMGR_SORT_FIELD_DEFAULT;
                break;
            }
            case GSA_RESULT_SORT_FIELD_SEASON_NUMBER:
            {
                list_init_data->list_sort_criteria.sort_criteria[l_index].field =
                        GSA_LISTMGR_SORT_FIELD_RESULT_SEASON_NUMBER;
                break;
            }
            case GSA_RESULT_SORT_FIELD_EPISODE_NUMBER:
            {
                list_init_data->list_sort_criteria.sort_criteria[l_index].field =
                        GSA_LISTMGR_SORT_FIELD_RESULT_EPISODE_NUMBER;
                break;
            }
            case GSA_RESULT_SORT_FIELD_LOGICAL_CHANNEL_NUMBER:
            {
                list_init_data->list_sort_criteria.sort_criteria[l_index].field =
                        GSA_LISTMGR_SORT_FIELD_RESULT_LCHANNEL_NUMBER;
                break;
            }
            case GSA_RESULT_SORT_FIELD_EXHIBITION_TIME:
            {
                list_init_data->list_sort_criteria.sort_criteria[l_index].field =
                        GSA_LISTMGR_SORT_FIELD_RESULT_EXHIBITION_TIME;
                break;
            }
            case GSA_RESULT_SORT_FIELD_POPULARITY_RATING:
            {
                list_init_data->list_sort_criteria.sort_criteria[l_index].field =
                        GSA_LISTMGR_SORT_FIELD_RESULT_POPULARITY_RATING;
                break;
            }
            case GSA_RESULT_SORT_FIELD_DOWNLOAD_END_TIME:
            {
                list_init_data->list_sort_criteria.sort_criteria[l_index].field =
                        GSA_LISTMGR_SORT_FIELD_RESULT_DOWNLOAD_END_TIME;
                break;
            }
            case GSA_RESULT_SORT_FIELD_RECORDED_DURATION:
            {
                list_init_data->list_sort_criteria.sort_criteria[l_index].field =
                        GSA_LISTMGR_SORT_FIELD_RESULT_RECORDED_DURATION;
                break;
            }
            case GSA_RESULT_SORT_FIELD_SERIES_FIRST:
            {
                list_init_data->list_sort_criteria.sort_criteria[l_index].field =
                        GSA_LISTMGR_SORT_FIELD_RESULT_SERIES_FIRST;
                break;
            }
            default:
            {
                    list_init_data->list_sort_criteria.sort_criteria[l_index].field =
                        GSA_LISTMGR_SORT_FIELD_NONE;
                GSA_DBG_ERROR(("ERROR : Unhandled Field type = %d", (search_config->sort_criteria.criteria[l_index].field_type)));
                break;
            }
        }

        switch(search_config->sort_criteria.criteria[l_index].order_type)
        {
            case GSA_SORT_ORDER_ASCENDING:
            {
                    list_init_data->list_sort_criteria.sort_criteria[l_index].order =
                            GSA_LISTMGR_SORT_ORDER_ASC;
                break;
            }
            case GSA_SORT_ORDER_DESCENDING:
            {
                    list_init_data->list_sort_criteria.sort_criteria[l_index].order =
                        GSA_LISTMGR_SORT_ORDER_DESC;
                break;
            }
            default:
            {
                    list_init_data->list_sort_criteria.sort_criteria[l_index].order =
                        GSA_LISTMGR_SORT_ORDER_UNSORTED;
                GSA_DBG_ERROR(("ERROR : Unhandled Order type = %d", (search_config->sort_criteria.criteria[l_index].order_type)));
                break;
        }
        }
    }
    list_init_data->list_sort_criteria.num_criteria = l_index;
    list_init_data->lang = search_config->search_lang;

    GSA_DBG_EXIT(0);
    return;
}


/*******************************************************************************
*
*  Function Name :
*
*******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*
*  \return
*
*******************************************************************************/
/*int print_session_info(GSA_OPERATION_HANDLE gsa_handle)
{
    GSA_SESSION *l_session = (GSA_SESSION *)gsa_handle;

    GSA_DBG_ENTER(("print_session_info"));

    if( NULL != l_session)
    {
        GSA_DBG_INFO(("Session_status    =  %d   Current state = %d\n", l_session->status, l_session->current_state.state));
    }
    GSA_DBG_EXIT(0);
    return 0;
}*/

void GSA_Search_Alarm_CallBack(GSA_ALARM_HANDLE handle,uint32_t user_data_handle)
{
    GSA_INT_WORKER_THREAD_PAYLOAD worker_thrd_payload;
    GSA_SESSION *l_sess_handle = NULL;

    GSA_DBG_ENTER(("GSA_Search_Alarm_CallBack"));

    if(GSA_INVALID_HANDLE != user_data_handle)
    {
        l_sess_handle = (GSA_SESSION *)GSA_SESSMGR_DecodeUniqueHandle(user_data_handle);

        if(NULL != l_sess_handle)
        {
            worker_thrd_payload.type           = GSA_INT_WORKER_THREAD_PAYLOAD_TYPE_STOP_SEARCH;
            worker_thrd_payload.handler        = GSA_SESSMGR_SearchAlarmCBHandler;
            worker_thrd_payload.pHandler_param = (void *)l_sess_handle;

            (void)GSA_TASK_PostNewWork( &worker_thrd_payload );
        }
    }
    GSA_DBG_EXIT(0);
}

/****************************************************************************
*
*  Function Name : GSA_SESSMGR_SearchRetrievalAlarmCb
*
******************************************************************************/
/*!
*  \brief    Retrieval timeout alarm callback. It posts event to GSA task
*
*  \param[in]   handle              : Alarm handle
*  \param[in]   user_data_handle    : user context
*
*  \return      None
*
******************************************************************************/
static void GSA_SESSMGR_SearchRetrievalAlarmCb (GSA_ALARM_HANDLE handle, uint32_t user_data_handle)
{
    GSA_INT_WORKER_THREAD_PAYLOAD workerthrd_payload;
    GSA_SESSION *l_sess_handle = NULL;

    GSA_DBG_ENTER(("GSA_SESSMGR_SearchRetrievalAlarmCb"));

    GSA_DBG_INFO((" posting Search retrieval alarm Timeout user_data_handle 0x%x", user_data_handle));

    if(GSA_INVALID_HANDLE != user_data_handle)
    {
        l_sess_handle = (GSA_SESSION *)GSA_SESSMGR_DecodeUniqueHandle(user_data_handle);

        if(NULL != l_sess_handle)
        {
            l_sess_handle->user_ctxt_handle = user_data_handle;
            /*Post Work To GSA context Session Mgr */
            workerthrd_payload.handler        = GSA_SESSMGR_ResultRetrievalTimoutHandler;
            workerthrd_payload.pHandler_param = (void *)l_sess_handle;
            workerthrd_payload.type           = GSA_INT_WORKER_THREAD_PAYLOAD_TYPE_RETRIEVE_TIMEOUT;

            (void)GSA_TASK_PostNewWork( &workerthrd_payload );
        }
    }
    GSA_DBG_EXIT(0);
}

/*-------------------------------------------------------------------------------------------*/

GSA_API_STATUS GSA_Search_Timeout_Stop(GSA_OPERATION_HANDLE search_handle,
                                                       GSA_SEARCH_STOP_STATUS stop_status,
                                                       GSA_USER_COOKIE user_ctx)

{
    GSA_API_STATUS  status = GSA_API_STATUS_OK,cb_status = GSA_API_STATUS_OK;
    GSA_SEARCH_RESPONSE search_start_response = {GSA_SEARCH_STATUS_UNDEF, GSA_ERROR_SOURCE_UNDEF, GSA_ERROR_ID_UNDEF, SYSTEMSTRING_NULL_HANDLE};
    GSA_SESSMGR_SEARCH_TIME_OUT_CLIENT_INFO *p_timeout_client_info;
    GSA_SESSION *pSession = NULL;
    SYSTEM_STATUS util_status = SYSTEMUTIL_STATUS_FAILED;


    GSA_DBG_ENTER(("GSA_Search_Timeout_Stop"));

    util_status = SYSTEMUTIL_HDL_GetObject(user_ctx, (void **) &p_timeout_client_info);

    if( (SYSTEMUTIL_STATUS_OK == util_status) && (NULL != p_timeout_client_info) )
    {
        pSession = GSA_SESSMGR_DecodeUniqueHandle(search_handle);
        if(NULL != pSession)
        {
            switch(stop_status)
            {
                case GSA_SEARCH_STOP_SUCCESS:
                {
                   /*CQ1715704: On timeout, if any results are available, notify application by a different status
                    *       about the same so that they can take further actions such as query results if required.
                    * May be all plugins except one has timedout, but the result of the single plugin can be passed on. */
                   if(pSession->current_state.result_count > 0U)
                   {
                        search_start_response.search_status = GSA_SEARCH_STATUS_TIMEOUT_RESULTS_AVAILABLE;
                   }
                   else
                   {
                        /*CQ1715704: If GSA does not have any results, it needs to notify to app about the timeout from all plugins. */
                        search_start_response.search_status = GSA_SEARCH_STATUS_TIMEOUT_STOPPED;
                   }
                   GSA_DBG_INFO(("Search timed out and stopped the session. result_count.%d status %d.",
                                        pSession->current_state.result_count, search_start_response.search_status));
                   break;
                }
                case GSA_SEARCH_STOP_FAILED:
                {
                    search_start_response.search_status = GSA_SEARCH_STATUS_TIMEOUT_STOP_FAILED;
                    GSA_DBG_INFO(("Search timed out and failed to stop the session.."));
                    break;
                }
                default:
                {
                     search_start_response.search_status = GSA_SEARCH_STATUS_FAILED;
                     GSA_DBG_ERROR(("Search tiomed out.. But unkown status while stopping it ..."));
                     status = GSA_API_STATUS_NOT_OK;
                     break;
                }
            }

            /*Call the user call back*/
            if ((pSession != NULL) &&
                (pSession->current_state.state == GSA_SEARCH_STATE_INTERRUPTED))
            {
                cb_status = p_timeout_client_info->client_search_Cb(search_handle,
                                                           search_start_response,
                                                           GSA_INVALID_HANDLE,
                                                           p_timeout_client_info->user_ctx);
                if(GSA_API_STATUS_OK != cb_status)
                {
                    GSA_DBG_ERROR(("Call back failed. Status = %d", status));
                    status = GSA_API_STATUS_NOT_OK;
                }
                else
                {
                    GSA_DBG_INFO(("Call back Successful."));
                }
            }

            /*free the GSA_SESSMGR_SEARCH_TIME_OUT_CLIENT_INFO*/
            GSA_PORT_free(p_timeout_client_info);

            /*Destroy the systemutil handle*/
            if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HDL_Destroy(user_ctx))
            {
                GSA_DBG_ERROR(("SYSTEMUTIL_HDL_Destroy failed"));
            }
        }
    }
    else
    {
    GSA_DBG_ERROR(("SYSTEMUTIL_HDL_GetObject failed"));
    }



    GSA_DBG_EXIT(status);
    return status;
}

/*******************************************************************************
*
*  Function Name : GSA_SESSMGR_SearchResetResultIndexToEnd
*
*******************************************************************************/
/*!
*  \brief     : Bring the GSA result index to End of search result
*
*  \param[in] : GSA_OPERATION_HANDLE search_handle                       : Search handle
*  \param[in] : GSA_SEARCH_RESET_RESULT_INDEX_CALLBACK_FN reset_index_cb : Callback func
*  \param[in] : GSA_USER_COOKIE user_ctx                                 : User context
*  \return    : #GSA_STATUS_OK               : Success
*               Not equal to #GSA_STATUS_OK  : Failure
*
*******************************************************************************/
GSA_BASIC_STATUS GSA_SESSMGR_SearchResetResultIndexToEnd(GSA_OPERATION_HANDLE search_handle,
                                                   GSA_SEARCH_RESET_RESULT_INDEX_CALLBACK_FN reset_index_cb,
                                                   GSA_USER_COOKIE user_ctx )
{
    GSA_INT_WORKER_THREAD_PAYLOAD worker_thrd_payload;
    GSA_SESSMGR_RESET_INDEX_PARAM *payload = NULL;
    GSA_SESSION *l_session  = NULL;
    GSA_BASIC_STATUS status = GSA_STATUS_INVALID_PARAM;

    GSA_DBG_ENTER(("GSA_SESSMGR_SearchResetResultIndexToEnd"));

    GSA_DBG_INFO(("[Input] Search_handle = 0x%X", search_handle));

    l_session = GSA_SESSMGR_DecodeUniqueHandle(search_handle);

    if( NULL != l_session )
    {
        payload = (void *)GSA_PORT_malloc(sizeof(GSA_SESSMGR_RESET_INDEX_PARAM));
        if((NULL != payload) &&
           (NULL != reset_index_cb)) /* Null check is added (CQ01143779) */
        {
            payload->sess_handle     = l_session;
            payload->reset_index_cb  = reset_index_cb;
            payload->user_ctx        = user_ctx;

            worker_thrd_payload.handler        = GSA_SESSMGR_ResetResultIndexHandler;
            worker_thrd_payload.pHandler_param = payload;
            worker_thrd_payload.type           = GSA_INT_WORKER_THREAD_PAYLOAD_TYPE_AC_RESET_RESULT_INDEX_TO_END;

            status = GSA_TASK_PostNewWork ( &worker_thrd_payload );
        }
        else
        {
            status = GSA_STATUS_OUT_OF_MEMORY;
        }
    }
    else
    {
        status = GSA_STATUS_INVALID_PARAM;
    }
    GSA_DBG_INFO(("[Output] Status = %d", status));
    GSA_DBG_EXIT(status);
    return status;
}

GSA_BASIC_STATUS GSA_SESSMGR_RetrieveSourceErrorInfo( GSA_OPERATION_HANDLE search_handle,
                                                    GSA_SEARCH_SOURCE_MASK *source_mask)
{
    GSA_BASIC_STATUS status = GSA_STATUS_INVALID_PARAM;
    GSA_SESSION *l_sess_handle = NULL;

    GSA_DBG_ENTER(("GSA_SESSMGR_RetrieveSourceErrorInfo"));
    GSA_DBG_INFO(("search_handle = 0x%X", search_handle));

    l_sess_handle  = GSA_SESSMGR_DecodeUniqueHandle(search_handle);

    if(NULL != l_sess_handle)
    {
        status = GSA_PLUGINMGR_RetrieveSourceErrorInfo(l_sess_handle->pluginmgr_instance, source_mask);
    }

    GSA_DBG_INFO(("[Output] Status = %d ", status));
    GSA_DBG_EXIT(status);
    return status;
}

/*******************************************************************************
*
*  Function Name : GSA_SESSMGR_ValidateAndGetPluginDlistHandleFromPluginMgr
*
*******************************************************************************/
/*!
*  \brief     : This function is doing validation if we have valid pluging then get
*               the plugin dlist handle.
*  \param[in] :  pluginmgr_handl Handle on plug in manager instance
*  \param[in] :  param_type Param type
*  \param[in] :  plugin_d_list plugindlist handle
*  \param[out] : sort_order whether is it Acessding to descending
*  \param[in] :  l_index Plugin index  number
*  \param[in] :  nbElemRqd Number of element requested
*
*  \return    : #GSA_STATUS_OK               : Success
*               Not equal to #GSA_STATUS_OK  : Failure
*
*******************************************************************************/

static GSA_BASIC_STATUS GSA_SESSMGR_ValidateAndGetPluginDlistHandleFromPluginMgr(GSA_PLUGINMGR_INSTANCE pluginmgr_handl,
                                                                                  GSA_PARAM_TYPE  param_type,
                                                                                  GSA_RESULT_SYSTEM_DLIST *plugin_d_list,
                                                                                  GSA_SORT_ORDER *sort_order,
                                                                                  uint32_t l_index,
                                                                                  uint32_t nbElemRqd)
{
    GSA_BASIC_STATUS            status           = GSA_STATUS_OK;
    GSA_BOOLEAN                 values_ready        = GSA_FALSE;
    uint32_t                    nb_results_from_one_plugin = nbElemRqd;

    GSA_DBG_ENTER(("GSA_SESSMGR_ValidateAndGetPluginDlistHandleFromPluginMgr"));

    status = GSA_INT_Pluginmgr_CheckForParamValues(pluginmgr_handl,l_index,&values_ready);

    if((GSA_STATUS_OK == status)&&(GSA_TRUE == values_ready))
    {
        /*Now get the plugin dlist handle from the plugin*/
        status = GSA_PLUGINMGR_RetrieveParamValues(pluginmgr_handl,
                                                   l_index,
                                                   plugin_d_list,
                                                   param_type,
                                                   &nb_results_from_one_plugin,
                                                   sort_order);
        if(GSA_STATUS_OK != status)
        {
            GSA_DBG_WARN(("GSA_PLUGINMGR_RetrieveParamValues failed plugin_index = %d",l_index));
        }
        else
        {
            GSA_DBG_INFO(("plugin_d_list handle: 0x%x nb_results_from_one_plugin: %d",*plugin_d_list,nb_results_from_one_plugin));

        }
    }
    else
    {
        GSA_DBG_WARN(("GSA_INT_Pluginmgr_CheckForParamValues failed plugin_index = %d",l_index));
    }

    GSA_DBG_EXIT(status);
    return status;
}

/*******************************************************************************
*
*  Function Name : GSA_SESSMGR_CopyingPluginDlistDataToTempNode
*
*******************************************************************************/
/*!
*  \brief     : This function is Copying the data from plugin Dlist to temp node.
*  \param[in] :  plugin_dlist plugindlist handle
*  \param[out] : temp_node  temp dlist node handle
*  \return    : #GSA_STATUS_OK               : Success
*               Not equal to #GSA_STATUS_OK  : Failure
*
*******************************************************************************/

static GSA_BASIC_STATUS GSA_SESSMGR_CopyingPluginDlistDataToTempNode(GSA_RESULT_SYSTEM_DLIST plugin_dlist,
                                                                     SYSTEMUTIL_DLIST_ListNode_t *temp_node)
{

    GSA_BASIC_STATUS            status           = GSA_STATUS_OK;
    GSA_RESULT_PARAM_VALUE      *pResultData  = NULL;

    GSA_DBG_ENTER(("GSA_SESSMGR_CopyingPluginDlistDataToTempNode"));


    /*Take the first node from the list*/
    if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_DLIST_RemoveFirst((SYSTEMUTIL_DLIST_List_t)plugin_dlist,temp_node ))
    {
        GSA_DBG_ERROR(("SYSTEMUTIL_DLIST_RemoveFirst failed "));
        status = GSA_STATUS_FAILED;
    }
    else
    {

        GSA_DBG_INFO(("Node = 0x%x", *temp_node));

        pResultData = (GSA_RESULT_PARAM_VALUE*)SYSTEMUTIL_DLIST_NodeGet((SYSTEMUTIL_DLIST_ListNode_t)*temp_node);

        if(pResultData)
        {
            if( (pResultData->param > GSA_PARAM_TYPE_STRING_INVLAID_LOW) &&
                (pResultData->param < GSA_PARAM_TYPE_STRING_INVLAID_HIGH) )
            {
                if(GSA_STRING_TYPE_SYSTEM_STRING == pResultData->data.string_data.string_type)
                {
                    GSA_DBG_INFO(("The system string from the node data = 0x%x",
                    pResultData->data.string_data.string.system_string));
                }
            }
            else if( (pResultData->param > GSA_PARAM_TYPE_INTEGER_INVALID_LOW) &&
                     (pResultData->param < GSA_PARAM_TYPE_INTEGER_INVALID_HIGH) )
            {
                GSA_DBG_INFO(("The intiger data from the node = %d",
                pResultData->data.int_value));
            }
            else if( (pResultData->param > GSA_PARAM_TYPE_AGGREGATE_INVALID_LOW) &&
                     (pResultData->param < GSA_PARAM_TYPE_AGGREGATE_INVALID_HIGH) )
            {
                GSA_DBG_INFO(("data is agregate data"));
            }
            else if( (pResultData->param > GSA_PARAM_TYPE_SIGNED_INTEGER_INVALID_LOW) &&
                     (pResultData->param < GSA_PARAM_TYPE_SIGNED_INTEGER_INVALID_HIGH) )
            {
                GSA_DBG_INFO(("The sign intiger data from the node = %d",
                    pResultData->data.int_value));
            }
            else
            {
                /*Misra*/
            }
        }
        else
        {
            GSA_DBG_WARN(("the data from the node is NULL"));
        }
    }

    GSA_DBG_EXIT(status);

    return status;
}

/*******************************************************************************
*
*  Function Name : GSA_SESSMGR_GetDlistResultData
*
*******************************************************************************/
/*!
*  \brief     : This function is Copying the data from temp list to result list which we
*               are going to provide to application
*
*  \param[in] :  temp_list_handle temp Dlist handle
*  \param[out] : result_list Result Dlist handle
*  \param[in] :  nb_nodes_sort_list Number of sorted node in the list
*  \return    : #GSA_STATUS_OK               : Success
*               Not equal to #GSA_STATUS_OK  : Failure
*
*******************************************************************************/
static GSA_BASIC_STATUS GSA_SESSMGR_GetDlistResultData(GEN_LIST_HANDLE temp_list_handle,
                                                       GSA_RESULT_SYSTEM_DLIST result_list,
                                                       uint32_t nb_nodes_sort_list)
{
    GSA_BASIC_STATUS            status           = GSA_STATUS_OK;
    uint32_t                    l_index          = 0U;
    SYSTEMUTIL_DLIST_ListNode_t temp_node;

    GSA_RESULT_PARAM_VALUE *pResultData  = NULL;

    GSA_DBG_ENTER(("GSA_SESSMGR_GetDlistResultData"));

    for( l_index = 0U; l_index < nb_nodes_sort_list; l_index++ )
    {
        (void)LIST_API_GetFromIndex (temp_list_handle,
                                     &temp_node,
                                     (void*)NULL,
                                     (int)l_index );

        GSA_DBG_INFO(("PRINTING THE NODE INFOR BEFORE PUTTING IN TO MAIN RESULT LIST"));

        GSA_DBG_INFO(("Node = 0x%x node_index = %d",temp_node,l_index));

        GSA_DBG_INFO(("The data in the node->"));

        pResultData = (GSA_RESULT_PARAM_VALUE*)SYSTEMUTIL_DLIST_NodeGet((SYSTEMUTIL_DLIST_ListNode_t)temp_node);

        if(pResultData)
        {
            if( (pResultData->param > GSA_PARAM_TYPE_STRING_INVLAID_LOW) &&
                (pResultData->param < GSA_PARAM_TYPE_STRING_INVLAID_HIGH) )
            {
                if(GSA_STRING_TYPE_SYSTEM_STRING ==
                        pResultData->data.string_data.string_type)
                {
                    GSA_DBG_INFO(("The system string from the node data = 0x%x",
                    pResultData->data.string_data.string.system_string));
                }
            }
            else if( (pResultData->param > GSA_PARAM_TYPE_INTEGER_INVALID_LOW) &&
                   (pResultData->param < GSA_PARAM_TYPE_INTEGER_INVALID_HIGH) )
            {
                GSA_DBG_INFO(("The intiger data from the node = %d",
                    pResultData->data.int_value));
            }
            else if( (pResultData->param > GSA_PARAM_TYPE_AGGREGATE_INVALID_LOW) &&
                    (pResultData->param < GSA_PARAM_TYPE_AGGREGATE_INVALID_HIGH) )
            {
                GSA_DBG_INFO(("data is agregate data"));
            }
            else if( (pResultData->param > GSA_PARAM_TYPE_SIGNED_INTEGER_INVALID_LOW) &&
                   (pResultData->param < GSA_PARAM_TYPE_SIGNED_INTEGER_INVALID_HIGH) )
            {
                GSA_DBG_INFO(("The sign intiger data from the node = %d",
                    pResultData->data.int_value));
            }
            else
            {
                /*Misra*/
            }
        }
        else
        {
            GSA_DBG_WARN(("the data in the node is NULL"));
        }

        if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_DLIST_Append(result_list,temp_node))
        {
            GSA_DBG_ERROR(("SYSTEMUTIL_DLIST_Append failed for %d index",l_index));
        }
    }

    GSA_DBG_EXIT(status);

    return status;
}

/*******************************************************************************
*
*  Function Name : GSA_SESSMGR_DeleteDuplicatTempDataNode
*
*******************************************************************************/
/*!
*  \brief     : This function is deleting and destroying the temp node data and node
*
*  \param[in] : temp_node Result Dlist handle
*  \return    : #GSA_STATUS_OK               : Success
*               Not equal to #GSA_STATUS_OK  : Failure
*
*******************************************************************************/
static GSA_BASIC_STATUS GSA_SESSMGR_DeleteDuplicatTempDataNode(SYSTEMUTIL_DLIST_ListNode_t temp_node)
{
    GSA_RESULT_PARAM_VALUE      *pResultData         = NULL;
    GSA_BASIC_STATUS             status           = GSA_STATUS_OK;

    GSA_DBG_ENTER(("GSA_SESSMGR_DeleteDuplicatTempDataNode"));

    pResultData = (GSA_RESULT_PARAM_VALUE*)SYSTEMUTIL_DLIST_NodeGet((SYSTEMUTIL_DLIST_ListNode_t)temp_node);

    if(NULL != pResultData )
    {
        GSA_INT_DestroyResultElement(pResultData, GSA_RESULT_TYPE_QUERY_PARAM_RESULT_ELEM);
    }
    else
    {
        GSA_DBG_ERROR(("pResultData is NULL"));
    }

    if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_DLIST_NodeDestroy(temp_node))
    {
        GSA_DBG_ERROR(("SYSTEMUTIL_DLIST_NodeDestroy is failed"));
        status = GSA_STATUS_FAILED;

    }

    GSA_DBG_EXIT(status);

    return status;
}

/*******************************************************************************
*
*  Function Name : GSA_SESSMGR_CreateResultDlistHandle
*
*******************************************************************************/
/*!
*  \brief     : This function is Creating a result dlist handle
*
*  \param[out] : result_list Result Dlist handle
*  \param[in] :  nbElemRqd  Number of elements
*  \return    : #GSA_STATUS_OK               : Success
*               Not equal to #GSA_STATUS_OK  : Failure
*
*******************************************************************************/
static GSA_BASIC_STATUS GSA_SESSMGR_CreateResultDlistHandle(GSA_RESULT_SYSTEM_DLIST *result_list,
                                                            uint32_t nbElemRqd)
{
    GSA_BASIC_STATUS            status           = GSA_STATUS_OK;
    GSA_RESULT_SYSTEM_DLIST     temp_result_list;

    GSA_DBG_ENTER(("GSA_SESSMGR_CreateResultDlistHandle"));

    if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_DLIST_Create(&temp_result_list,g_gsa_context,nbElemRqd))
    {
        GSA_DBG_ERROR(("SYSTEMUTIL_DLIST_Create is failed"));
        status = GSA_STATUS_INVALID_PARAM;
    }
    else
    {
        *result_list = temp_result_list;
        GSA_DBG_INFO(("Result list created. List handle = 0x%x ",*result_list));
    }

    GSA_DBG_EXIT(status);

    return status;
}

/*******************************************************************************
*
*  Function Name : GSA_SESSMGR_CreateAndGetResultDlistData
*
*******************************************************************************/
/*!
*  \brief     : This function is Creating and get the result dlist data.
*
*  \param[out] : result_list  Result Dlist handle
*  \param[in] : list_handle  Hnadle on temp GSA list
*  \param[in] : nbElemRqd Number of element req.
*  \param[in] : nb_nodes_sort_list Number of nodes in sorted GSA list
*  \param[out] : nb_nodes_result_list Number of element in result list

*  \return    : #GSA_STATUS_OK               : Success
*               Not equal to #GSA_STATUS_OK  : Failure
*
*******************************************************************************/

static GSA_BASIC_STATUS GSA_SESSMGR_CreateAndGetResultDlistData(GSA_RESULT_SYSTEM_DLIST *result_list,
                                                                GEN_LIST_HANDLE list_handle,
                                                                uint32_t nbElemRqd,
                                                                uint32_t nb_nodes_sort_list,
                                                                uint32_t *nb_nodes_result_list)
{
    GSA_BASIC_STATUS            status           = GSA_STATUS_OK;
    GSA_RESULT_SYSTEM_DLIST     temp_result_list = SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;

    GSA_DBG_ENTER(("GSA_SESSMGR_CreateAndGetResultDlistData"));

    *nb_nodes_result_list = 0U;

    *result_list = SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;

    status = GSA_SESSMGR_CreateResultDlistHandle(&temp_result_list,nbElemRqd);

    GSA_DBG_INFO(("result_list = 0x%x",temp_result_list));

    if(GSA_STATUS_OK == status)
    {
        status = GSA_SESSMGR_GetDlistResultData(list_handle,
                                                temp_result_list,
                                                nb_nodes_sort_list);

        /* If dlist return failed or number of nodes in result list are zero then freeing the result list memory*/
        if((SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_DLIST_Count((SYSTEMUTIL_DLIST_List_t)temp_result_list,nb_nodes_result_list )) ||
            (0U == *nb_nodes_result_list))
        {
             GSA_DBG_INFO(("Freeing the result_list_handle memory: 0x%x",temp_result_list));

             GSA_INT_FreeingDlistMemory(temp_result_list);

             temp_result_list = SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;

             status = GSA_STATUS_FAILED;
        }
        else
        {
            *result_list = temp_result_list;
            GSA_DBG_INFO(("result_list handle = 0x%x",*result_list));
            GSA_DBG_INFO(("%d nodes are availbale in the result list: 0x%x at end",*nb_nodes_result_list,temp_result_list));
        }
    }

    GSA_DBG_EXIT(status);

    return status;
}

/*******************************************************************************
*
*  Function Name : GSA_SESSMGR_AddNodeInGSATempList
*
*******************************************************************************/
/*!
*  \brief     : This function is adding a each node information to GSA temporary list
*
*  \param[in] : temp_list_handle  Hsndle on temp GSA list
*  \param[in] : temp_node Node data
*  \param[in] : node_index Index  number
*  \param[out] : data_exists TRUE  if data exist in temp list otheriwse FALSE

*  \return    : #GSA_STATUS_OK               : Success
*               Not equal to #GSA_STATUS_OK  : Failure
*
*******************************************************************************/

static GSA_BASIC_STATUS GSA_SESSMGR_AddNodeInGSATempList(GEN_LIST_HANDLE temp_list_handle,
                                                         SYSTEMUTIL_DLIST_ListNode_t temp_node,
                                                         GSA_BOOLEAN *data_exists,
                                                         uint32_t node_index)
{

    GSA_BASIC_STATUS            status             = GSA_STATUS_OK;
    uint32_t                    nb_nodes_sort_list = 0U;

    GSA_DBG_ENTER(("GSA_SESSMGR_AddNodeInGSATempList"));

    (void)LIST_API_GetListCount(temp_list_handle, &nb_nodes_sort_list);

    GSA_DBG_INFO(("%d nodes are available in the sorted list",nb_nodes_sort_list));

    if(nb_nodes_sort_list)
    {
        /*check whether the data in this node is already presnet in the main list */
        status = GSA_INT_ListMgr_CheckForDuplicateInParamValues(temp_list_handle,
                                                                temp_node,
                                                                data_exists);
    }
    else
    {
        GSA_DBG_INFO(("No nodes are present in the sort list"));
        /*set the data_exists to false as there is no nodes*/
        *data_exists = GSA_FALSE;
    }

    /*Add this node to the apropriate postion of sorting list only if this node  is not there*/
    if(GSA_FALSE == *data_exists)
    {
         (void)GSA_LISTMGR_InserDataForParamValue( temp_list_handle,
                                                   &temp_node,
                                                   node_index );
    }

    GSA_DBG_EXIT(status);
    return status;
}


