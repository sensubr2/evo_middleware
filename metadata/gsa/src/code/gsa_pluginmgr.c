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
*  Task/Module Name    : GSE PLuginMgr
*  File Name           :
*  Author              :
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
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830*/

#include <string.h>

/* CMCF includes */
#include "system_common.h"
#include "systemutil_thread.h"
#include "diag_log.h"
#include "systemutil_dlist.h"

#include "gsa_types.h"          /*To remove dependancy*/
#include "gsa.h"
#include "gsa_api.h"
#include "gsa_mem_port.h"
#include "gsa_os_port.h"
#include "gsa_int.h"
#include "gsa_sessmgr.h"
#include "gsa_parammgr.h"
#include "gsa_list.h"
#include "gsa_listmgr.h"
#include "gsa_util.h"

#include "gsa_plugin.h"
#include "gsa_pluginmgr.h"
#include "gsa_pluginmgr_util.h"

/*lint +e19 +e612* +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830*/
/* All local defines goes here */
#define GSA_PLUGINMGR_MAX_UNIQUE_HANDLES    (GSA_MAX_NUM_OF_PLUGINS + GSA_MAX_SEARCH_SESSIONS \
                                                 + GSA_MAX_AUTOCOMPLETE_SESSIONS + GSA_MAX_QUERY_SESSIONS)

/* enums */

/* States that Search Session can be in */
typedef enum _pluginmgr_search_state
{
    PLUGINMGR_SEARCH_STATE_INACTIVE,
    PLUGINMGR_SEARCH_STATE_INITIALISED,
    PLUGINMGR_SEARCH_STATE_RUNNING,
    PLUGINMGR_SEARCH_STATE_INTERRUPTED,
    PLUGINMGR_SEARCH_STATE_COMPLETE
}PLUGINMGR_SEARCH_STATE;

typedef enum _gsa_pluginmgr_source_ordering_setting
{
    GSA_PLUGINMGR_SOURCE_ORDERING_REQUIRED,
    GSA_PLUGINMGR_SOURCE_ORDERING_NOT_REQUIRED
}GSA_PLUGINMGR_SOURCE_ORDERING_SETTING;

typedef enum _pluginmgr_query_state
{
    PLUGINMGR_QUERY_STATE_INACTIVE,
    PLUGINMGR_QUERY_STATE_INITIALISED,
    PLUGINMGR_QUERY_STATE_RUNNING,
    PLUGINMGR_QUERY_STATE_STOPPED,
    PLUGINMGR_QUERY_STATE_COMPLETE
}PLUGINMGR_QUERY_STATE;

/* Typedefs */


/* Structures */
/* Structure used for Unique ID handling */
typedef struct _gsa_pluginmgr_unique_handle
{
    GSA_INT_AVAILABILITY state;
    uint32_t             unique_handle;     /* Unique handle associated - To help verify */
    void                 *real_handle;      /* Real handle - This will be returned after decoding */
}GSA_PLUGINMGR_UNIQUE_HANDLE;



/* Plugin details */
typedef struct _gsa_plugin_reg_info
{
    GSA_INT_AVAILABILITY state;
    GSA_PLUGIN_CLASS     plugin_info;
    uint32_t             num_active_references;  /* Experimental - Depend on it @ur own risk :) */
    GSA_PLUGIN_HANDLE    plugin_register_handle;
}GSA_PLUGIN_REG_INFO;


/* Plugin Registry - contains all registration details */
typedef struct _gsa_plugin_registry
{
    GSA_PLUGIN_REG_INFO info[GSA_MAX_NUM_OF_PLUGINS];      /* will hold the data regarding the registered plugins */
    uint32_t plugin_count;                                 /* Count of plugins that are registered */
}GSA_PLUGIN_REGISTRY;

/* Plugin details */
typedef struct _gsa_plugin_short_listed_info
{
    GSA_PLUGIN_CLASS              *plugin_class;
    GSA_SEARCH_SOURCE             plugin_search_sources;/* The sources supported by the plug-ins */
    GSA_PLUGIN_HANDLE             plugin_register_handle;
}GSA_PLUGIN_SHORT_LISTED_INFO;

/* Structure to hold all the callbacks related to particular search session */
typedef struct _gsa_pluginmgr_search_callbacks
{
    GSA_PLUGINMGR_StopSearchCB               search_stop_CB;
    GSA_PLUGINMGR_NotifyResultCB             search_notify_cb;
    GSA_PLUGINMGR_AutoCompleteNotifyResultCB autocomplete_notify_cb;
    GSA_PLUGINMGR_RetrieveResultCB           search_retrieval_cb;
}GSA_PLUGINMGR_SEARCH_CALLBACKS;



/* Structure to hold all the user context info */
typedef struct _gsa_pluginmgr_search_user_cntx
{
    GSA_USER_COOKIE search_user_cntxt;
    GSA_USER_COOKIE search_stop_user_cntx;
    GSA_USER_COOKIE autocomplete_user_cntx;
    GSA_USER_COOKIE search_retrieval_user_cntx;
}GSA_PLUGINMGR_SEARCH_USER_CNTX;


/* Pluginmgr search state */
typedef struct _gsa_pluginmgr_search_state
{
    PLUGINMGR_SEARCH_STATE search_state;    /* Not being used yet */
    uint32_t               result_count;
    /* Any more state info required will go here */
}GSA_PLUGINMGR_SEARCH_STATE;

/* Search setting */
typedef struct _gsa_pluginmgr_search_setting
{
    GSA_SOURCE_ORDERING_PRIORITY   source_order_priority;
    GSA_PLUGINMGR_SOURCE_ORDERING_SETTING source_ordering_setting;
    uint32_t max_results;
    uint32_t partial_threshold;
    uint32_t  time_out_limit;
    GSA_STRING_TYPE   string_type;
    bool is_collapse_disabled;
}GSA_PLUGINMGR_SEARCH_SETTING;

/* Search session definition */
typedef struct _gsa_pluginmgr_search_instance
{
    GSA_INT_AVAILABILITY           availability;
    GSA_PLUGINMGR_SEARCH_SETTING   settings;
    GSA_PLUGINMGR_SEARCH_STATE     search_state;
    GSA_PARAMETER_BAG              criteria;
    GSA_PLUGINMGR_PLUGIN_INFO      plugin_info[GSA_MAX_NUM_OF_PLUGINS];
    uint32_t num_running_plugins;   /* While initiating search in each plugin, this variable is incremented.
                                     * After response from each plugin, this is decremented.
                                     * Once this becomes zero, it is assumed that all plugins are responded
                                     */
    GSA_PLUGINMGR_SEARCH_CALLBACKS callbacks;
    GSA_PLUGINMGR_SEARCH_USER_CNTX user_cntx;
    GSA_CAROUSEL_MODE              crousel_mode; /*(CQ01143779)*/
    GSA_PLUGINMGR_RETRIVAL_INFO    retrieval_info; /* Before making async retrieval, these information are filled */
}GSA_PLUGINMGR_SEARCH_INSTANCE;

typedef struct _gsa_pluginmgr_autocomplete_instance
{
    GSA_INT_AVAILABILITY                 availability;
    GSA_PLUGINMGR_AUTOCOMPLETE_STATE     session_state;
    uint32_t                             result_count;
    uint32_t                             num_active_plugin;
    GSA_AUTOCOMPLETE_CONFIGURATIONS      config_info;
    GSA_PLUGINMGR_PLUGIN_INFO            plugin_info[GSA_MAX_NUM_OF_PLUGINS];
    GSA_PLUGINMGR_AUTOCOMPLETE_CALLBACKS callbacks;
    GSA_PLUGINMGR_AUTOCOMPLETE_USER_CNTX user_cntx;
    GSA_PARAMETER_BAG                    criteria;
}GSA_PLUGINMGR_AUTOCOMPLETE_INSTANCE;



typedef struct _gsa_pluginmgr_query_instance
{
    GSA_INT_AVAILABILITY                 availability;
    PLUGINMGR_QUERY_STATE                query_state;
    uint32_t                             num_active_plugin;
    GSA_PLUGINMGR_PLUGIN_INFO            plugin_info[GSA_MAX_NUM_OF_PLUGINS];
    GSA_PLUGINMGR_AUTOCOMPLETE_USER_CNTX user_cntx;
    GSA_PLUGIN_PARAM_VALUE_MAP           *pParam_value_map;
    uint32_t                             nb_params;
    GSA_PARAMETER_BAG                    criteria;
}GSA_PLUGINMGR_QUERY_INSTANCE;



/* Pluginmgr search state */
typedef struct _gsa_pluginmgr_query_state
{
    PLUGINMGR_QUERY_STATE  query_state;    /* Not being used yet */
    uint32_t               result_count;
    /* Any more state info required will go here */
}GSA_PLUGINMGR_QUERY_STATE;


/* User context Structures go here */
/* Search notify callback's user context */
typedef struct _gsa_pluginmgr_search_cb_user_cntx
{
    GSA_PLUGINMGR_SEARCH_INSTANCE *pluginmgr_instance;
    uint32_t plugin_index;
}GSA_PLUGINMGR_SEARCH_CB_USER_CNTX;


/* Structure used while preparing a plugin for search */
typedef struct _gsa_pluginmgr_stop_cb_user_cntx
{
    GSA_PLUGINMGR_SEARCH_INSTANCE *pluginmgr_instance;
    uint32_t plugin_index;
}GSA_PLUGINMGR_STOP_CB_USER_CNTX;

/* Retrieval notify callback's user context */
typedef struct _gsa_pluginmgr_search_retrieval_cb_user_cntx
{
    GSA_PLUGINMGR_INSTANCE pluginmgr_instance;
    uint32_t plugin_index;
}GSA_PLUGINMGR_SEARCH_RETRIEVAL_CB_USER_CNTX;

/* Structure used while preparing a plugin for search */
typedef struct _gsa_pluginmgr_startautocomplete_user_cntx
{
    GSA_PLUGINMGR_AUTOCOMPLETE_INSTANCE *pluginmgr_handle;
    uint32_t plugin_index;
    uint32_t num_results_allocated;     /* Required, as the plugin return found num of results */
    GSA_ALARM_HANDLE alarm_handle;

    GSA_SESSMGR_AUTOCOMPLETERESULTHANDLER_FN sessmgr_result_handler;
    void* sessmgr_handler_payload;
    GSA_INT_WORKER_THREAD_PAYLOAD_TYPE sessmgr_handler_payload_type;
}GSA_PLUGINMGR_STARTAUTOCOMPLETE_USER_CNTX;

typedef struct _gsa_pluginmgr_startQuery_user_cntx
{
    GSA_PLUGINMGR_QUERY_INSTANCE *pluginmgr_handle;
    uint32_t plugin_index;
    GSA_SESSMGR_START_QUERY_HANDLER_FN sessmgr_result_handler;
    void* sessmgr_handler_payload;
    GSA_INT_WORKER_THREAD_PAYLOAD_TYPE sessmgr_handler_payload_type;
}GSA_PLUGINMGR_STARTQUERY_USER_CNTX;


typedef struct _gsa_pluginmgr_stopautocomplete_user_cntx
{
    GSA_PLUGINMGR_AUTOCOMPLETE_INSTANCE *pluginmgr_handle;
    uint32_t plugin_index;
    GSA_PLUGINMGR_StopAutocompleteCB user_callback;
    GSA_USER_COOKIE client_user_cntx;
}GSA_PLUGINMGR_STOPAUTOCOMPLETE_USER_CNTX;


/* Handler payload structures go here */
/* GSE Search Notify handler parameter */
typedef struct _gsa_pluginmgr_search_notify_handler_param
{
    GSA_SEARCH_STATUS             search_status;
    GSA_PLUGINMGR_SEARCH_INSTANCE *pluginmgr_instance;
    uint32_t                      plugin_index;
    uint32_t                      plugin_num_results;
}GSA_PLUGINMGR_SEARCH_NOTIFY_HANDLER_PARAM;


/* GSE Search Notify handler parameter */
typedef struct _gsa_pluginmgr_search_stop_handler_param
{
    GSA_PLUGINMGR_SEARCH_INSTANCE *pluginmgr_instance;
}GSA_PLUGINMGR_SEARCH_STOP_HANDLER_PARAM;

/* GSE Retrieval Notify handler parameter */
typedef struct _gsa_pluginmgr_search_retrieval_handler_param
{
    GSA_PLUGINMGR_INSTANCE          pluginmgr_instance;
    uint32_t                        plugin_index;
    GSA_PLUGIN_RETRIEVAL_STATUS     retrieval_status;
    uint32_t                        num_elems;
    GSA_RESULT_SYSTEM_DLIST         output_result_list;
}GSA_PLUGINMGR_SEARCH_RETRIEVAL_HANDLER_PARAM;

typedef struct _gsa_pluginmgr_plugin_selection_list
{
    uint32_t *plugin_list_indices;
    uint32_t num_plugins_selected;
}GSA_PLUGINMGR_PLUGIN_SELECTION_LIST;

/* GS CB Notify handler parameter */
typedef struct _gsa_pluginmgr_search_status_cb_notify_payload
{
    GSA_PLUGIN_SEARCH_RESPONSE search_response;
    GSA_PLUGIN_USER_CTX       user_cntx;
    uint32_t                  plugin_num_results;
}GSA_PLUGINMGR_SEARCH_STATUS_CB_NOTIFY_PAYLOAD;


typedef struct _gsa_pluginmgr_stop_search_cb_notify_payload
{
    GSA_PLUGIN_SEARCH_STATUS search_status;
    GSA_PLUGIN_USER_CTX      user_cntx;
}GSA_PLUGINMGR_STOP_SEARCH_CB_NOTIFY_PAYLOAD;

typedef struct _gsa_pluginmgr_start_ac_notify_cb_payload
{
    GSA_RESULT_SYSTEM_DLIST result_list;
    GSA_PLUGIN_AUTOCOMPLETE_HANDLE autocomplete_handle;
    GSA_PLUGIN_SEARCH_STATUS autocomplete_status;
    GSA_PLUGIN_USER_CTX      user_ctx;
    GSA_SYSTEM_STRING        next_char_set;
    uint32_t                 max_available_results;
}GSA_PLUGINMGR_START_AC_NOTIFY_CB_PAYLOAD;

typedef struct _gsa_pluginmgr_stop_ac_cb_notify_payload
{
    GSA_PLUGIN_SEARCH_STATUS autocomplete_status;
    GSA_PLUGIN_USER_CTX      user_ctx;
}GSA_PLUGINMGR_STOP_AC_CB_NOTIFY_PAYLOAD;


typedef struct _gsa_pluginmgr_query_notify_cb_payload
{
    GSA_PLUGIN_PARAM_VALUE_MAP  *pParam_value_map;
    GSA_PLUGIN_SEARCH_STATUS    query_status;
    GSA_PLUGIN_USER_CTX         user_ctx;
    uint32_t                    nb_params;
}GSA_PLUGINMGR_QUERY_NOTIFY_CB_PAYLOAD;

extern DIAG_LOG_uiSegmentId_t g_gsaDiagSegId;


/* Pluginmgr Semaphore */
static SYSTEMUTIL_THR_Mutex_t f_gsa_pluginmgr_sem;

/* Array to handle the Unique handles */
static GSA_PLUGINMGR_UNIQUE_HANDLE f_gsa_pluginmgr_handle_list[GSA_PLUGINMGR_MAX_UNIQUE_HANDLES];

/* Registration details */
static GSA_PLUGIN_REGISTRY f_gsa_pluginmgr_plugin_reg_info;

/* Search session */
static GSA_PLUGINMGR_SEARCH_INSTANCE       f_gsa_pluginmgr_search_instance[GSA_MAX_SEARCH_SESSIONS];
static GSA_PLUGINMGR_AUTOCOMPLETE_INSTANCE f_gsa_pluginmgr_autocomplete_instance[GSA_MAX_AUTOCOMPLETE_SESSIONS];
static GSA_PLUGINMGR_QUERY_INSTANCE        f_gsa_pluginmgr_query_instance[GSA_MAX_QUERY_SESSIONS];



/* Function prototype */
static GSA_BASIC_STATUS GSA_PLUGINMGR_INT_SetAutocompleteConfig( GSA_PLUGINMGR_AUTOCOMPLETE_INSTANCE *l_ac_pluginmgr_instance,
                                                          GSA_PARAMETER_BAG param_bag );
static GSA_BASIC_STATUS GSA_PLUGINMGR_INT_CreateUniqueHandle ( __IN__ void      *real_handle,
                                                               __OUT__ uint32_t *unique_handle );
static void* GSA_PLUGINMGR_INT_DecodeUniqueHandle ( __IN__ uint32_t unique_handle );

static GSA_BASIC_STATUS GSA_PLUGINMGR_INT_DestroyUniqueHandle ( __IN__ uint32_t unique_handle );

static GSA_SEARCH_STATUS GSA_PLUGINMGR_INT_GenerateClientSearchStatus (const GSA_PLUGINMGR_SEARCH_INSTANCE *l_pluginmgr_instance);

static uint32_t GSA_PLUGINMGR_INT_GetUniqueHandleFromRealHandle ( __IN__ const void *real_handle );

static void GSA_PLUGINMGR_INT_ValidateMatchingPlugIns(
                                                      GSA_PARAMETER_BAG criteria_handle,
                                                      GSA_SEARCH_SOURCE search_sources,
                                                      GSA_PLUGINMGR_SEARCH_TYPE search_type,
                                                      GSA_PLUGIN_SHORT_LISTED_INFO *update_infor,
                                                      uint32_t *num_of_plugin_validated);

static GSA_BASIC_STATUS GSA_PLUGINMGR_INT_PreparePluginList( GSA_PARAMETER_BAG criteria_handle,
                                                             GSA_PLUGINMGR_PLUGIN_INFO *plugin_info,
                                                             uint32_t num_plugin_info_elems,
                                                             GSA_PLUGINMGR_SEARCH_TYPE search_type,
                                                             GSA_PLUGINMGR_SOURCE_ORDERING_SETTING src_ordering_setting );

static GSA_BASIC_STATUS GSA_PLUGINMGR_INT_SemPend(void);

static GSA_BASIC_STATUS GSA_PLUGINMGR_INT_SemPost(void);

static GSA_PLUGIN_STATUS GSA_PLUGINMGR_SearchStatusNotify_CB ( GSA_PLUGIN_SEARCH_HANDLE search_handle,
                                                               GSA_PLUGIN_SEARCH_RESPONSE *search_response,
                                                               uint32_t num_results,
                                                               GSA_PLUGIN_USER_CTX user_cntx );

static void GSA_PLUGINMGR_SearchStatusNotify_Handler ( GSA_INT_WORKER_THREAD_PAYLOAD_TYPE payload_type,
                                                       void* pHandler_param);


static void GSA_PLUGINMGR_NotifySearchResults ( GSA_SEARCH_RESPONSE    search_response,
                                                       GSA_PLUGINMGR_SEARCH_INSTANCE *pluginmgr_instance,
                                                       uint32_t    plugin_index,
                                                       uint32_t    plugin_num_results);

static void GSA_PLUGINMGR_NotifyStopSearchHandler( GSA_INT_WORKER_THREAD_PAYLOAD_TYPE payload_type,
                                                          void* pHandler_param );

static void GSA_PLUGINMGR_StopAutocompleteNotify_Handler( GSA_INT_WORKER_THREAD_PAYLOAD_TYPE payload_type,
                                                          void* pHandler_param );

static void GSA_PLUGINMGR_NotifyStopAutocomplete( GSA_PLUGINMGR_AUTOCOMPLETE_INSTANCE *pluginmgr_handle,
                                                GSA_PLUGINMGR_StopAutocompleteCB user_callback,
                                                GSA_USER_COOKIE client_user_cntx );

static GSA_PLUGIN_STATUS GSA_PLUGINMGR_StopSearchCBFn ( GSA_PLUGIN_SEARCH_HANDLE search_handle,
                                                        GSA_PLUGIN_SEARCH_STATUS search_status,
                                                        GSA_PLUGIN_USER_CTX user_ctx );

static void GSA_PLUGINMGR_StopSearch_Handler ( GSA_INT_WORKER_THREAD_PAYLOAD_TYPE payload_type,
                                              void* pHandler_param );

int print_all_plugins_state( const GSA_PLUGINMGR_PLUGIN_INFO *plugin_info,
                             uint32_t num_plugins );

GSA_BASIC_STATUS GSA_TASK_PostNewWork(const GSA_INT_WORKER_THREAD_PAYLOAD *new_work);

GSA_BASIC_STATUS GSA_PLUGINMGR_DestroySyncSem( void );

static GSA_PLUGIN_STATUS GSA_PLUGINMGR_StartQueryNotifyCB (GSA_PLUGIN_PARAM_QUERY_HANDLE query_handle,
                                                                    GSA_PLUGIN_SEARCH_STATUS query_status,
                                                                    GSA_PLUGIN_PARAM_VALUE_MAP *pParam_value_map,
                                                                    uint32_t nb_params,
                                                                    GSA_PLUGIN_USER_CTX user_ctx);

static void  GSA_PLUGINMGR_StartParamQueryNotify_Handler(
                                GSA_INT_WORKER_THREAD_PAYLOAD_TYPE payload_type,
                                                           void* pHandler_param );

static GSA_BASIC_STATUS GSA_PLUGINMGR_INT_AssignSourceToPlugin( GSA_PLUGIN_CLASS *pPlugin_class,
                                                                    GSA_SEARCH_SOURCE search_source,
                                                                    GSA_PLUGINMGR_PLUGIN_INFO *plugin_list,
                                                                    uint32_t num_plugin_info_elems,
                                                                    GSA_PLUGIN_HANDLE gsa_plugin_handle,
                                                                    GSA_PLUGINMGR_SOURCE_ORDERING_SETTING src_ordering_setting);

static GSA_PLUGIN_STATUS GSA_PLUGINMGR_RetrieveResultsNotify_CB (GSA_PLUGIN_SEARCH_HANDLE search_handle,
                                                          GSA_PLUGIN_RETRIEVAL_RESULT_PARAM retrieval_result_params,
                                                          GSA_PLUGIN_USER_CTX user_ctx);

static GSA_BASIC_STATUS GSA_PLUGINMGR_INT_UpdatePluginList(GSA_PLUGIN_SHORT_LISTED_INFO * update_info,
                                                           GSA_SEARCH_SOURCE search_sources,
                                                           uint32_t num_plugin_validated,
                                                           GSA_PLUGINMGR_PLUGIN_SELECTION_LIST * plugin_selection_list);

static void GSA_PLUGINMGR_INT_UpdatePluginListWithAggregationDisabled(const GSA_PLUGIN_SHORT_LISTED_INFO * source_info,
                                                                      GSA_PLUGINMGR_PLUGIN_SELECTION_LIST *plugin_selection_list,
                                                                      GSA_SEARCH_SOURCE plugin_search_source,
                                                                      uint32_t num_precedence_index,
                                                                      uint32_t num_plugin_validated,
                                                                      const GSA_PLUGINMGR_PRECEDENCE_INFO * gsa_precedence_info);

static void GSA_PLUGINMGR_INT_UpdatePluginListWithAggregationEnabled(GSA_PLUGIN_SHORT_LISTED_INFO * source_info,
                                                                     GSA_PLUGINMGR_PLUGIN_SELECTION_LIST *plugin_selection_list,
                                                                     GSA_SEARCH_SOURCE plugin_search_source,
                                                                     uint32_t num_precedence_index,
                                                                     uint32_t num_plugin_validated,
                                                                     const GSA_PLUGINMGR_PRECEDENCE_INFO * gsa_precedence_info);


static GSA_BASIC_STATUS GSA_PLUGINMGR_GetSourceAndTargetListParam(
                                GSA_PARAMETER_BAG criteria_handle,
                                GSA_SEARCH_SOURCE_MASK search_sources,
                                GSA_SEARCH_SOURCE_TARGET_LIST *search_instance_list);


/* GSA_PLUGIMGR APIs exposed to Plugins will go here */

/****************************************************************************
*
*  Function Name : GSA_PLUGINMGR_Init
*
******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*
*******************************************************************************/
GSA_BASIC_STATUS GSA_PLUGINMGR_Init(void)
{
    GSA_BASIC_STATUS status = GSA_STATUS_OK;

    status = GSA_PLUGINMGR_CreateSyncSem();

    return status;
}

/****************************************************************************
*
*  Function Name : GSA_PLUGINMGR_Term
*
******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*
*******************************************************************************/
GSA_BASIC_STATUS GSA_PLUGINMGR_Term(void)
{
    GSA_BASIC_STATUS status = GSA_STATUS_NOT_OK;

    status = GSA_PLUGINMGR_DestroySyncSem();

    return status;
}

GSA_API_STATUS GSA_PLUGINMGR_API_Register ( __IN__ GSA_PLUGIN_CLASS  *plugin_reg_class,
                                               __OUT__ GSA_PLUGIN_HANDLE *plugin_handle )
{
    uint32_t l_index;
    GSA_BASIC_STATUS status = GSA_STATUS_INVALID_PARAM;
    GSA_PLUGIN_CLASS *l_plugin_class_info;
    void *  p_mem_cpy_ret;
    GSA_BASIC_STATUS sem_ret = GSA_STATUS_OK;

    GSA_DBG_ENTER(("GSA_PLUGINMGR_API_Register"));

    GSA_DBG_INFO(("Entry" ));
    if(( NULL != plugin_reg_class ) &&
       ( NULL != plugin_handle ))
    {
        *plugin_handle = GSA_INVALID_HANDLE;
        sem_ret= GSA_PLUGINMGR_INT_SemPend();
        sem_ret= sem_ret;
        if( f_gsa_pluginmgr_plugin_reg_info.plugin_count < GSA_MAX_NUM_OF_PLUGINS )
        {
            for(l_index = 0U; l_index < GSA_MAX_NUM_OF_PLUGINS; l_index++)
            {
                if(GSA_FREE == f_gsa_pluginmgr_plugin_reg_info.info[l_index].state)
                {
                    status = GSA_STATUS_OK;
                    f_gsa_pluginmgr_plugin_reg_info.info[l_index].state = GSA_ALLOCATED;

                    l_plugin_class_info = &(f_gsa_pluginmgr_plugin_reg_info.info[l_index].plugin_info);  /* For the sake of readability */

                    p_mem_cpy_ret= GSA_PORT_memcpy ( l_plugin_class_info,
                                      plugin_reg_class,
                                      sizeof(GSA_PLUGIN_CLASS) );

                    p_mem_cpy_ret = p_mem_cpy_ret;
                    /* Kudos!!! - Your registration is complete, wait for ur unique id */
                    status = GSA_PLUGINMGR_INT_CreateUniqueHandle( &(f_gsa_pluginmgr_plugin_reg_info.info[l_index]),
                                                                    (uint32_t *)plugin_handle );

                    f_gsa_pluginmgr_plugin_reg_info.info[l_index].plugin_register_handle = *plugin_handle;

                    if( GSA_STATUS_OK != status )
                    {
                        GSA_DBG_ERROR(("Creating Unique id failed!, status = %d", status));
                    }
                    else
                    {
                        /* Successfully registered */
                        f_gsa_pluginmgr_plugin_reg_info.plugin_count++;     /* Increment the registered count */
                        GSA_DBG_INFO(("A plugin Registered for source = 0x%X", l_plugin_class_info->plugin_capability.sources_supported));
                    }
                    break;
                }
            }
            if((l_index < GSA_MAX_NUM_OF_PLUGINS) &&
               (GSA_STATUS_OK != status))
            {   /* Some error occured while allocating a session. clean-up */
                f_gsa_pluginmgr_plugin_reg_info.info[l_index].state = GSA_FREE;
            }
        }
        else
        {
            status = GSA_STATUS_OUT_OF_RESOURCE;
        }
        sem_ret = GSA_PLUGINMGR_INT_SemPost();
        sem_ret = sem_ret;
    }

    GSA_DBG_INFO(("[Output] status = %d", status));
    GSA_DBG_EXIT(status);
    return  (SYSTEM_MAKE_COMPONENT_STATUS(GSA_COMP_ID, GSA_IF_ID, GSA_INT_Get_Severity(status),status));
}


/****************************************************************************
*
*  Function Name : GSA_PLUGINMGR_API_Deregister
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
GSA_API_STATUS GSA_PLUGINMGR_API_Deregister( __IN__ GSA_PLUGIN_HANDLE plugin_handle )
{
    GSA_PLUGIN_REG_INFO *l_plugin_reg_info;
    GSA_BASIC_STATUS status = GSA_STATUS_INVALID_PARAM;
    GSA_BASIC_STATUS gsa_status = GSA_STATUS_OK;
    /* Get the real address */

    GSA_DBG_ENTER(("GSA_PLUGINMGR_API_Deregister"));

    l_plugin_reg_info = (GSA_PLUGIN_REG_INFO *)GSA_PLUGINMGR_INT_DecodeUniqueHandle(plugin_handle);
    if( NULL != l_plugin_reg_info )
    {
        gsa_status = GSA_PLUGINMGR_INT_SemPend();
        gsa_status = gsa_status;
        if( GSA_ALLOCATED == l_plugin_reg_info->state )
        {
            status = GSA_STATUS_OK;
            status = GSA_PLUGINMGR_INT_DestroyUniqueHandle(plugin_handle);
            if(GSA_STATUS_OK != status)
            {
                GSA_DBG_ERROR(("Destroying Unique id failed!, status = %d", status));
                status = GSA_STATUS_NOT_OK;
            }
            /* memset is not required so to speak */
            (void)GSA_PORT_memset( &(l_plugin_reg_info->plugin_info),
                             0,
                             sizeof(GSA_PLUGIN_CLASS));

            l_plugin_reg_info->state = GSA_FREE;

            f_gsa_pluginmgr_plugin_reg_info.plugin_count--;     /* Decrement now */
        }
        (void)GSA_PLUGINMGR_INT_SemPost();
    }
    GSA_DBG_INFO(("[Output] status = %d", status));
    GSA_DBG_EXIT(status);
    return  (SYSTEM_MAKE_COMPONENT_STATUS(GSA_COMP_ID, GSA_IF_ID, GSA_INT_Get_Severity(status),status));
}

/****************************************************************************
*
*  Function Name : GSA_API_GetResultElement
*
******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*  \param[in]
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
void* GSA_API_GetResultElement(GSA_RESULT_TYPE result_type)
{
    void *p_result= NULL;

    p_result = GSA_INT_GetResultElement( result_type );
    return p_result;
}


/****************************************************************************
*
*  Function Name : GSA_PLUGINMGR_INT_SetSearchSettings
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
static GSA_BASIC_STATUS GSA_PLUGINMGR_INT_SetSearchSettings( GSA_PLUGINMGR_SEARCH_SETTING *settings,
                                                             GSA_PARAMETER_BAG criteria_handle)
{
    GSA_BASIC_STATUS status = GSA_STATUS_OK;
    GSA_SEARCH_CONFIGURATIONS search_config;
    GSA_PARAMETER_BAG_PARAMETER l_param;
    uint32_t sort_criteria_index = 0U;

    memset(&search_config, 0, sizeof(GSA_SEARCH_CONFIGURATIONS));
    memset(&settings->source_order_priority,0U,sizeof(GSA_SOURCE_ORDERING_PRIORITY));

    l_param.data.aggr_data.pData    = &search_config;
    l_param.data.aggr_data.data_len = sizeof(GSA_SEARCH_CONFIGURATIONS);
    l_param.type     = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
    l_param.validity = GSA_PARAMETER_INVALID;
    l_param.sources  = GSA_SEARCH_SOURCE_ALL;

    status = GSA_PARAMMGR_ParameterBagGetParameter( criteria_handle,
                                                    &l_param,
                                                    1U );
    if(GSA_PARAMETER_VALID == l_param.validity)
    {
        status = GSA_STATUS_OK; /*can remove later*/

        settings->max_results       = search_config.max_results_req;
        settings->partial_threshold = search_config.partial_threshold;
        settings->string_type       = search_config.string_type;
        settings->time_out_limit    = search_config.time_out_limit;
        settings->is_collapse_disabled = search_config.is_collapse_disabled;

        /*By Default*/
        settings->source_ordering_setting = GSA_PLUGINMGR_SOURCE_ORDERING_NOT_REQUIRED;

        /*If "GSA_RESULT_SORT_FIELD_RESULT_SOURCE" is set by client then only GSA should do source
          ordering even if the sort criteria num sources is set to some non-zero value*/
        for(sort_criteria_index = 0U; sort_criteria_index < search_config.sort_criteria.num_sort_criterion;
            sort_criteria_index++)
        {
            if(GSA_RESULT_SORT_FIELD_RESULT_SOURCE == search_config.sort_criteria.criteria[sort_criteria_index].field_type)
            {
                settings->source_ordering_setting = GSA_PLUGINMGR_SOURCE_ORDERING_REQUIRED;
                (void)GSA_PORT_memcpy( &(settings->source_order_priority),
                                         &(search_config.source_list),
                                         sizeof(GSA_SOURCE_ORDERING_PRIORITY));
                break;
            }
        }
    }
    else
    {
        /* Nothing set */
    }
    return status;
}

/****************************************************************************
*
*  Function Name : GSA_PLUGINMGR_INT_SetCarouselMode
*
******************************************************************************/
/*!
*  \brief Get the carousel mode configured by client.
*         Update the same into given pointer
*
*  \param[in]  : GSA_PARAMETER_BAG criteria_handle : Param bag handle
*  \param[out] : GSA_CAROUSEL_MODE *crousel_mode   : Carousel mode
*  \return     : #GSA_STATUS_OK
*
******************************************************************************/
static GSA_BASIC_STATUS GSA_PLUGINMGR_INT_SetCarouselMode( GSA_CAROUSEL_MODE *crousel_mode,
                                                           GSA_PARAMETER_BAG criteria_handle)
{
    GSA_BASIC_STATUS status = GSA_STATUS_OK;
    GSA_PARAMETER_BAG_PARAMETER l_param;

    (void)GSA_PORT_memset(&l_param, 0, sizeof(GSA_PARAMETER_BAG_PARAMETER));

    l_param.type     = GSA_PARAM_TYPE_CAROUSEL_MODE;
    l_param.validity = GSA_PARAMETER_INVALID;
    l_param.sources  = GSA_SEARCH_SOURCE_ALL;

    status = GSA_PARAMMGR_ParameterBagGetParameter( criteria_handle,
                                                    &l_param,
                                                    1U );
    if((GSA_PARAMETER_VALID == l_param.validity) && (GSA_STATUS_OK == status))
    {
        /* Update the pointer with valid value */
        *crousel_mode       = (GSA_CAROUSEL_MODE)l_param.data.int_value;
    }
    else
    {
        /* Update OFF mode as default value */
        *crousel_mode       = GSA_CAROUSEL_MODE_OFF;
    }
    return GSA_STATUS_OK;
}


/****************************************************************************
*
*  Function Name : GSA_PLUGINMGR_INT_GetCarouselMode
*
******************************************************************************/
/*!
*  \brief Get carousel mode
*
*  \param[in]  : GSA_PLUGINMGR_INSTANCE pluginmgr_handle   : pluginmgr handle
*  \param[out] : GSA_CAROUSEL_MODE *crousel_mode           : pointer to carousel mode
*  \return     : #GSA_STATUS_OK     : success
*                #GSA_STATUS_NOT_OK : Failure
*
******************************************************************************/
GSA_BASIC_STATUS GSA_PLUGINMGR_INT_GetCarouselMode( GSA_PLUGINMGR_INSTANCE pluginmgr_handle,
                                                    GSA_CAROUSEL_MODE *crousel_mode )
{
    GSA_BASIC_STATUS status = GSA_STATUS_NOT_OK;

    GSA_PLUGINMGR_SEARCH_INSTANCE *l_pluginmgr_instance = NULL;

    *crousel_mode = GSA_CAROUSEL_MODE_UNDEF;

    /* Decode pluginmgr handle */
    l_pluginmgr_instance = (GSA_PLUGINMGR_SEARCH_INSTANCE *)GSA_PLUGINMGR_INT_DecodeUniqueHandle(pluginmgr_handle);
    if(NULL != l_pluginmgr_instance)
    {
        /* Update result count */
        *crousel_mode = l_pluginmgr_instance->crousel_mode;
        status = GSA_STATUS_OK ;
    }
    return status;
}

/****************************************************************************
*
*  Function Name : GSA_PLUGINMGR_INT_GetResultCount
*
******************************************************************************/
/*!
*  \brief Get result count from pluginmgr
*
*  \param[in]  : GSA_PLUGINMGR_INSTANCE pluginmgr_handle   : pluginmgr handle
*  \param[out] : uint32_t *result_count                    : pointer to result count
*  \return     : #GSA_STATUS_OK     : success
*                #GSA_STATUS_NOT_OK : Failure
*
******************************************************************************/
GSA_BASIC_STATUS GSA_PLUGINMGR_INT_GetResultCount( GSA_PLUGINMGR_INSTANCE pluginmgr_handle,
                                                   uint32_t *result_count )
{
    GSA_BASIC_STATUS status = GSA_STATUS_NOT_OK;
    GSA_PLUGINMGR_SEARCH_INSTANCE *l_pluginmgr_instance = NULL;

    /* Null check */
    if(NULL != result_count)
    {
        *result_count = 0;

        /* Decode pluginmgr handle */
        l_pluginmgr_instance = (GSA_PLUGINMGR_SEARCH_INSTANCE *)GSA_PLUGINMGR_INT_DecodeUniqueHandle(pluginmgr_handle);
        if(NULL != l_pluginmgr_instance)
        {
            /* Update status as OK */
            status = GSA_STATUS_OK;

            /* Update result count */
            *result_count = l_pluginmgr_instance->search_state.result_count;
        }
    }

    return status;
}


/* GSA_PLUGIN intra-modular APIs goes here */

/****************************************************************************
*
*  Function Name : GSA_PLUGINMGR_CreateSearchInstance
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
GSA_BASIC_STATUS GSA_PLUGINMGR_CreateSearchInstance ( GSA_PLUGINMGR_INSTANCE *pPlugin_mgr_instance,
                                                      GSA_PARAMETER_BAG criteria_handle,
                                                      GSA_PLUGINMGR_SEARCH_TYPE search_type )
{
    GSA_BASIC_STATUS status = GSA_STATUS_INVALID_PARAM;
    uint32_t l_index;

    GSA_DBG_ENTER(("GSA_PLUGINMGR_CreateSearchInstance"));

    search_type = search_type; /* PC Lint */

    if( NULL != pPlugin_mgr_instance )
    {
        *pPlugin_mgr_instance = 0U;
        status = GSA_STATUS_OUT_OF_RESOURCE;
        for(l_index = 0U; l_index < GSA_MAX_SEARCH_SESSIONS; l_index++)
        {
            if( GSA_FREE == f_gsa_pluginmgr_search_instance[l_index].availability)
            {
                status = GSA_STATUS_OK;
                f_gsa_pluginmgr_search_instance[l_index].availability       = GSA_ALLOCATED;
                f_gsa_pluginmgr_search_instance[l_index].criteria    = criteria_handle;

                f_gsa_pluginmgr_search_instance[l_index].search_state.search_state = PLUGINMGR_SEARCH_STATE_INITIALISED;
                f_gsa_pluginmgr_search_instance[l_index].search_state.result_count = 0U;
                f_gsa_pluginmgr_search_instance[l_index].num_running_plugins       = 0U;
                /* Initialise retrieval related parameters */
                f_gsa_pluginmgr_search_instance[l_index].retrieval_info.retrieval_num_plugins = 0U;
                status = GSA_PLUGINMGR_INT_SetSearchSettings( &f_gsa_pluginmgr_search_instance[l_index].settings,
                                                     criteria_handle );
                if(GSA_STATUS_OK != status)
                {
                    GSA_DBG_ERROR(("GSA_PLUGINMGR_INT_SetSearchSettings failed"));
                }
                /* (CQ01143779) */
                else if( GSA_STATUS_OK != (status = GSA_PLUGINMGR_INT_SetCarouselMode( &f_gsa_pluginmgr_search_instance[l_index].crousel_mode,
                                                     criteria_handle )) )
                {
                    GSA_DBG_ERROR(("GSA_PLUGINMGR_INT_SetCarouselMode failed"));
                }
                else
                {
                    if( GSA_STATUS_OK == (status = GSA_PLUGINMGR_INT_CreateUniqueHandle( &f_gsa_pluginmgr_search_instance[l_index],
                                                               (uint32_t *)pPlugin_mgr_instance )) )
                    {
                        GSA_DBG_INFO(("Search session created successfully, session handle = %d, Real Handle = 0x%X", *pPlugin_mgr_instance, &f_gsa_pluginmgr_search_instance[l_index]));
                        /* Prepare list of plugins that are going to be used in this search */
                        status = GSA_PLUGINMGR_INT_PreparePluginList ( criteria_handle,
                                                                       f_gsa_pluginmgr_search_instance[l_index].plugin_info,
                                                                       GSA_MAX_NUM_OF_PLUGINS,
                                                                       GSA_PLUGINMGR_SEARCH_TYPE_SEARCH,
                                                                       f_gsa_pluginmgr_search_instance[l_index].settings.source_ordering_setting );
                        if( GSA_STATUS_OK != status )
                        {
                            GSA_DBG_ERROR(("Too bad, Preparing plugins failed!!! Status = %d", status));

                            status = GSA_PLUGINMGR_INT_DestroyUniqueHandle(*pPlugin_mgr_instance);

                            if (status != GSA_STATUS_OK)
                            {
                                GSA_DBG_ERROR(("Destroy Unique handle failed. Status: %d", status ));
                            }

                            (*pPlugin_mgr_instance) = GSA_INVALID_HANDLE;
                            status = GSA_STATUS_NOT_OK;
                        }
                        (void)print_all_plugins_state( f_gsa_pluginmgr_search_instance[l_index].plugin_info,
                                                 GSA_MAX_NUM_OF_PLUGINS );
                    }
                    else
                    {
                        GSA_DBG_ERROR(("Creating Unique handle failed!!!" ));
                    }
                }
                break;
            }
        }

        if( GSA_MAX_SEARCH_SESSIONS <= l_index )
        {
            GSA_DBG_ERROR(("Creating new session failed. No free sessions left!!!"));
        }
        else if( GSA_STATUS_OK != status )
        {
            /* Plugin preparation failed!!! Release this session */
            GSA_DBG_ERROR(("Creating failed. Some error. This search will fail!!!"));

            /* Mark the search instance as Free */
            f_gsa_pluginmgr_search_instance[l_index].availability = GSA_FREE;
        }
        else
        {
            /*MISRA*/
        }
    }
    GSA_DBG_EXIT(status);
    return status;
}

/*******************************************************************************/
GSA_BASIC_STATUS GSA_PLUGINMGR_CreateQueryInstance ( GSA_PLUGINMGR_INSTANCE *pluginmgr_instance,
                                                     GSA_PARAMETER_BAG      query_bag)
{
    GSA_BASIC_STATUS status = GSA_STATUS_INVALID_PARAM,ret = GSA_STATUS_OK;
    uint32_t l_index;

    GSA_DBG_ENTER(("GSA_PLUGINMGR_CreateQueryInstance"));

    if(pluginmgr_instance)
    {
        *pluginmgr_instance = 0U;
        status = GSA_STATUS_OUT_OF_RESOURCE;

        for(l_index = 0U; l_index < GSA_MAX_QUERY_SESSIONS; l_index++)
        {
            if( GSA_FREE == f_gsa_pluginmgr_query_instance[l_index].availability)
            {
                status = GSA_STATUS_OK;
                f_gsa_pluginmgr_query_instance[l_index].availability        = GSA_ALLOCATED;
                f_gsa_pluginmgr_query_instance[l_index].query_state         = PLUGINMGR_QUERY_STATE_INITIALISED;
                f_gsa_pluginmgr_query_instance[l_index].num_active_plugin   = 0U;
                f_gsa_pluginmgr_query_instance[l_index].criteria            = query_bag;

                status = GSA_PLUGINMGR_INT_CreateUniqueHandle( &f_gsa_pluginmgr_query_instance[l_index],
                                                               (uint32_t *)pluginmgr_instance );
                if(GSA_STATUS_OK == status)
                {
                    GSA_DBG_INFO(("Query session created successfully, query session handle = %d, Real Handle = 0x%X",
                                   *pluginmgr_instance, &f_gsa_pluginmgr_search_instance[l_index]));
                }
                break;
            }
        }
        if( GSA_MAX_QUERY_SESSIONS <= l_index )
        {
            GSA_DBG_ERROR(("Creating new query session failed. No free sessions left!!!"));
        }
    }
    GSA_DBG_EXIT(ret);
    return ret;
}
/***********************************************************************************/
GSA_BASIC_STATUS GSA_PLUGINMGR_INT_StartParamQuery(
                                                 GSA_PLUGINMGR_INSTANCE pluginmgr_inst,
                                                            GSA_PARAMETER_BAG query_bag,
                                                            GSA_PARAM_TYPE *pParam_list,
                                                                     uint32_t nb_params,
                                                                   uint32_t max_results,
                           GSA_SESSMGR_START_QUERY_HANDLER_FN result_hanlder_payload_fun,
                                                           void* sessmgr_handler_payload,
                          GSA_INT_WORKER_THREAD_PAYLOAD_TYPE sessmgr_handler_payload_type )
{
    GSA_BASIC_STATUS status = GSA_STATUS_INVALID_PARAM,
                     ret    = GSA_STATUS_OK;
    GSA_PLUGIN_STATUS plugin_status;
    uint32_t l_index;
    GSA_PLUGINMGR_QUERY_INSTANCE        *l_pluginmgr_instance = NULL;
    GSA_PLUGINMGR_PLUGIN_INFO           *l_plugin_info_handle = NULL;
    GSA_PLUGINMGR_STARTQUERY_USER_CNTX  *l_user_cntxt = NULL;
    GSA_SEARCH_SOURCE                   source_mask;
    GSA_PLUGIN_CLASS                    *pPlugin_class = NULL;
    SYSTEMUTIL_HDL_Handle_t             start_query_user_cntx_handle = SYSTEMUTIL_INVALID_HANDLE;

    GSA_DBG_ENTER(("GSA_PLUGINMGR_INT_StartParamQuery"));

    (void)GSA_PLUGINMGR_INT_SemPend();
    status = GSA_PARAMMGR_GetSource(query_bag,&source_mask);
    if(GSA_STATUS_OK != status)
    {
        GSA_DBG_ERROR(("GSA_PARAMMGR_GetSource failed"));
        ret = GSA_STATUS_FAILED;
    }
    else
    {
        GSA_DBG_INFO(("The source got from query bag = 0x%x",source_mask));
        l_pluginmgr_instance = GSA_PLUGINMGR_INT_DecodeUniqueHandle(pluginmgr_inst);
        if(l_pluginmgr_instance)
        {
            l_pluginmgr_instance->num_active_plugin = 0U;

            l_pluginmgr_instance->query_state = PLUGINMGR_QUERY_STATE_RUNNING;

            /*Allocate the memmory for one to one mappting structure.
            Values has to be filled in the Notify Cb.*/
            l_pluginmgr_instance->pParam_value_map = NULL;
            l_pluginmgr_instance->pParam_value_map = GSA_PORT_malloc(nb_params * (sizeof(GSA_PLUGIN_PARAM_VALUE_MAP)));

            if(NULL != l_pluginmgr_instance->pParam_value_map)
            {
                l_pluginmgr_instance->nb_params = nb_params;
                /*Intialize them with the prameteres requested by application*/
                for(l_index = 0U; l_index < nb_params;l_index++)
                {
                    l_pluginmgr_instance->pParam_value_map->nb_values = 0U;
                    l_pluginmgr_instance->pParam_value_map->param = pParam_list[l_index];
                }
            }
            else
            {
                GSA_DBG_ERROR(("failed to allocate memmory for GSA_PLUGIN_PARAM_VALUE_MAP"));
                ret = GSA_STATUS_FAILED;
            }

            if(GSA_STATUS_OK == ret)
            {
                for(l_index = 0U; l_index < GSA_MAX_NUM_OF_PLUGINS; l_index++)
                {
                    l_user_cntxt = NULL;
                    pPlugin_class = &(f_gsa_pluginmgr_plugin_reg_info.info[l_index].plugin_info);

                    l_plugin_info_handle = &(l_pluginmgr_instance->plugin_info[l_index]);
                    l_plugin_info_handle->plugin_class = pPlugin_class;
                    l_pluginmgr_instance->plugin_info[l_index].plugin_class = pPlugin_class;

                    if( (pPlugin_class->plugin_capability.sources_supported & source_mask) &&
                                            (l_plugin_info_handle->plugin_class->xStartParameterQuery) )
                    {

                        GSA_DBG_INFO(("plugin index = %d Source supported = 0x%X ",
                                       l_index,pPlugin_class->plugin_capability.sources_supported));
                        GSA_DBG_INFO(("plugin_index =%d availabily = %d",
                                       l_index,l_plugin_info_handle->availability));

                        l_pluginmgr_instance->plugin_info[l_index].plugin_register_handle = f_gsa_pluginmgr_plugin_reg_info.info[l_index].plugin_register_handle;

                        l_user_cntxt = (GSA_PLUGINMGR_STARTQUERY_USER_CNTX*)GSA_PORT_malloc(sizeof(GSA_PLUGINMGR_STARTQUERY_USER_CNTX));

                        if(l_user_cntxt)
                        {
                            l_user_cntxt->pluginmgr_handle      = l_pluginmgr_instance;
                            l_user_cntxt->plugin_index          = l_index;

                            l_user_cntxt->sessmgr_result_handler       = result_hanlder_payload_fun;
                            l_user_cntxt->sessmgr_handler_payload_type = sessmgr_handler_payload_type;
                            l_user_cntxt->sessmgr_handler_payload      = sessmgr_handler_payload;

                            if( (GSA_STATUS_OK == GSA_CreateSysUtilHandle((void *)l_user_cntxt, &start_query_user_cntx_handle)) &&
                                (SYSTEMUTIL_INVALID_HANDLE != start_query_user_cntx_handle) )
                            {
                                    l_plugin_info_handle->availability = GSA_ALLOCATED;
                                    l_plugin_info_handle->start_context_handle = (SYSTEMUTIL_HDL_Handle_t *)GSA_PORT_malloc(sizeof(SYSTEMUTIL_HDL_Handle_t));
                                    /*To delete the systemutil handle if start CB is not called*/
                                    if(NULL != l_plugin_info_handle->start_context_handle)
                                    {
                                        *l_plugin_info_handle->start_context_handle = start_query_user_cntx_handle;

                                        plugin_status = l_plugin_info_handle->plugin_class->xStartParameterQuery(
                                                                     &l_pluginmgr_instance->plugin_info[l_index].plugin_search_handle,
                                                                     query_bag,
                                                                     pParam_list,
                                                                     nb_params,
                                                                     max_results,
                                                                     GSA_PLUGINMGR_StartQueryNotifyCB,
                                                                     (GSA_PLUGIN_USER_CTX)start_query_user_cntx_handle );

                                        if(GSA_PLUGIN_STATUS_OK != plugin_status)
                                        {
                                            GSA_DBG_WARN(("Plugin start query failed for %d plugin",l_index));

                                            /*Destroy the systemutil handle*/
                                            if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HDL_Destroy(start_query_user_cntx_handle))
                                            {
                                                GSA_DBG_ERROR(("SYSTEMUTIL_HDL_Destroy failed"));
                                            }

                                            GSA_PORT_free(l_plugin_info_handle->start_context_handle);
                                            l_plugin_info_handle->start_context_handle = NULL;

                                            /* If PLUGIN fails to start parameter query,callback will never be invoked
                                                 so freeing the l_user_cntxt here */
                                            GSA_PORT_free((void *)l_user_cntxt);
                                            l_plugin_info_handle->state = PLUGIN_SEARCH_STATE_FAILED;
                                        }
                                        else
                                        {
                                            GSA_DBG_INFO(("Parameter Query started in %d Plugin",l_index));
                                            GSA_DBG_INFO(("plugin handle for %d plugin = 0x%x",
                                                        l_index,l_plugin_info_handle->plugin_search_handle));
                                            l_plugin_info_handle->state = PLUGIN_SEARCH_STATE_RUNNING;
                                            l_pluginmgr_instance->num_active_plugin++;
                                        }
                                    }
                            }
                        }
                        else
                        {
                            GSA_DBG_ERROR(("failed to allocate mem for user_ctx"));
                            ret = GSA_STATUS_OUT_OF_MEMORY;
                        }
                    }
                    else
                    {
                        GSA_DBG_WARN(("Either sources are not supported Or Plugin start query Cb is NULL for %d Plugin",l_index));
                    }
                }
                if(0U == l_pluginmgr_instance->num_active_plugin)
                {
                    GSA_DBG_ERROR(("Parameter Query has not started in any plugins.."));
                    ret = GSA_STATUS_FAILED;

                    if(NULL != l_pluginmgr_instance->pParam_value_map)
                    {
                        GSA_PORT_free((void *)l_pluginmgr_instance->pParam_value_map);
                        l_pluginmgr_instance->pParam_value_map = NULL;
                    }
                }
                else
                {
                    GSA_DBG_INFO(("Parameter Query has started in %d plugins",l_pluginmgr_instance->num_active_plugin));
                    ret = GSA_STATUS_OK;
                }
            }
        }
    }
    (void)GSA_PLUGINMGR_INT_SemPost();
    GSA_DBG_EXIT(ret);
    return ret;
}

/**********************************************************************************/

static GSA_PLUGIN_STATUS GSA_PLUGINMGR_StartQueryNotifyCB (GSA_PLUGIN_PARAM_QUERY_HANDLE query_handle,
                                                                    GSA_PLUGIN_SEARCH_STATUS query_status,
                                                                    GSA_PLUGIN_PARAM_VALUE_MAP *pParam_value_map,
                                                                    uint32_t nb_params,
                                                                    GSA_PLUGIN_USER_CTX user_ctx)
{
    GSA_PLUGINMGR_QUERY_NOTIFY_CB_PAYLOAD *l_query_cb_payload = NULL;
    GSA_INT_WORKER_THREAD_PAYLOAD workerthrd_payload;
    GSA_BASIC_STATUS gsa_status = GSA_STATUS_NOT_OK;
    GSA_PLUGIN_STATUS ret_status = GSA_PLUGIN_STATUS_OK;

    GSA_DBG_ENTER(("GSA_PLUGINMGR_StartQueryNotifyCB"));

    GSA_DBG_INFO(("The plugin query handle = 0x%x query status = %d nb_params [%d]", query_handle, query_status, nb_params));

    query_handle = query_handle; /* PC-Lint */

    l_query_cb_payload = (GSA_PLUGINMGR_QUERY_NOTIFY_CB_PAYLOAD *)
                                GSA_PORT_malloc(sizeof(GSA_PLUGINMGR_QUERY_NOTIFY_CB_PAYLOAD));

    if(NULL != l_query_cb_payload)
    {
        l_query_cb_payload->query_status = query_status;
        l_query_cb_payload->user_ctx     = user_ctx;
        l_query_cb_payload->nb_params    = nb_params;


        l_query_cb_payload->pParam_value_map = NULL;

        if(0U != l_query_cb_payload->nb_params)
        {
            l_query_cb_payload->pParam_value_map = (GSA_PLUGIN_PARAM_VALUE_MAP *)
                                    GSA_PORT_malloc( (l_query_cb_payload->nb_params) * sizeof(GSA_PLUGIN_PARAM_VALUE_MAP) );

            if(l_query_cb_payload->pParam_value_map)
            {
                memcpy(l_query_cb_payload->pParam_value_map,
                                    pParam_value_map,
                                    (size_t)(l_query_cb_payload->nb_params * (sizeof(GSA_PLUGIN_PARAM_VALUE_MAP))));
            }
            else
            {
                GSA_DBG_ERROR(("failed to allocate memmory for parameter array"));
                gsa_status = GSA_STATUS_OUT_OF_MEMORY;
            }
        }

        /* This New_work is handled by Pluginmgr */
        workerthrd_payload.handler        =  GSA_PLUGINMGR_StartParamQueryNotify_Handler;
        workerthrd_payload.pHandler_param = l_query_cb_payload;
        workerthrd_payload.type           = GSA_INT_WORKER_THREAD_PAYLOAD_TYPE_START_PARAM_QUERY_NOTIFY;

        gsa_status = GSA_TASK_PostNewWork ( &workerthrd_payload );

        if(gsa_status != GSA_STATUS_OK)
        {
            /*Free memory allocated related to l_query_cb_payload */
            if(NULL != l_query_cb_payload->pParam_value_map)
            {
                GSA_PORT_free((void *)l_query_cb_payload->pParam_value_map);
            }

            GSA_PORT_free((void *)l_query_cb_payload);
        }
    }
    else
    {
        GSA_DBG_ERROR(("failed to allocate memmory for l_query_cb_payload"));
        gsa_status = GSA_STATUS_OUT_OF_MEMORY;
    }

    if (GSA_STATUS_OK != gsa_status)
    {
        /* Destroy the systemutil handle */
        if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HDL_Destroy(user_ctx))
        {
            GSA_DBG_ERROR(("SYSTEMUTIL_HDL_Destroy failed"));
        }
        ret_status = GSA_PLUGIN_STATUS_NOT_OK;
    }

    GSA_DBG_EXIT(ret_status);
    return ret_status;

}

/*******************************************************************************
*
*  Function Name : GSA_PLUGINMGR_StartParamQueryNotify_Handler
*  Description   : Function for processing any start query events from the plugins.
*
*  Parameters    : [in] payload_type - type of the payload to identify the
                        type of work to be performed.
*                  [in] pHandler_param - parameters passed to the handler
*                       payload.
*
******************************************************************************/
static void GSA_PLUGINMGR_StartParamQueryNotify_Handler(
                                GSA_INT_WORKER_THREAD_PAYLOAD_TYPE payload_type,
                                                           void* pHandler_param )
{
    GSA_PLUGINMGR_STARTQUERY_USER_CNTX *l_user_cntxt = NULL;
    GSA_PLUGINMGR_QUERY_INSTANCE *l_pluginmgr_handle = NULL;
    GSA_PLUGINMGR_PLUGIN_INFO *l_reporting_plugin_info = NULL;
    uint32_t     plugin_index = 0U;
    uint32_t    l_index = 0U;
    uint32_t    l_param_plugin_index = 0U;
    SYSTEM_STATUS util_status = SYSTEMUTIL_STATUS_FAILED;



    GSA_PLUGINMGR_QUERY_NOTIFY_CB_PAYLOAD     *l_payload =
                   (GSA_PLUGINMGR_QUERY_NOTIFY_CB_PAYLOAD *)pHandler_param;

    GSA_DBG_ENTER(("GSA_PLUGINMGR_StartParamQueryNotify_Handler"));

    payload_type = payload_type;  /* PC-Lint */

    if (NULL != l_payload)
    {
        util_status = SYSTEMUTIL_HDL_GetObject(l_payload->user_ctx, (void **) &l_user_cntxt);

        if( (SYSTEMUTIL_STATUS_OK == util_status) && (NULL != l_user_cntxt) )
        {
            l_pluginmgr_handle = l_user_cntxt->pluginmgr_handle;
            if( (NULL != l_pluginmgr_handle) &&
                (l_user_cntxt->plugin_index < GSA_MAX_NUM_OF_PLUGINS) &&
                (GSA_ALLOCATED == l_pluginmgr_handle->plugin_info[l_user_cntxt->plugin_index].availability) &&
                (PLUGINMGR_QUERY_STATE_RUNNING == l_pluginmgr_handle->query_state )  )
            {
                (l_pluginmgr_handle->num_active_plugin)--;       /* Mark that query is complete in one of the plugin */
                l_reporting_plugin_info = &(l_pluginmgr_handle->plugin_info[l_user_cntxt->plugin_index]);

                switch(l_payload->query_status)
                {
                    case GSA_PLUGIN_SEARCH_STATUS_COMPLETED:
                    {
                        /*Go through the one to one mapping structure and
                        fill it.*/
                        if(NULL != l_pluginmgr_handle->pParam_value_map)
                        {
                            if(NULL != l_payload->pParam_value_map)
                            {
                                for(l_index = 0U; l_index<l_pluginmgr_handle->nb_params ;l_index ++)
                                {
                                    for(l_param_plugin_index = 0U;l_param_plugin_index < l_payload->nb_params;l_param_plugin_index++)
                                    {
                                        if(l_pluginmgr_handle->pParam_value_map[l_index].param ==
                                                  l_payload->pParam_value_map[l_param_plugin_index].param)
                                        {
                                            l_pluginmgr_handle->pParam_value_map[l_index].nb_values =
                                                    l_pluginmgr_handle->pParam_value_map[l_index].nb_values +
                                                    l_payload->pParam_value_map[l_param_plugin_index].nb_values;
                                            break;

                                        }
                                    }
                                }
                            }
                            else
                            {
                                GSA_DBG_ERROR(("The payload list which contains the pParam_value_map is NULL"));
                            }
                        }
                        else
                        {
                            GSA_DBG_ERROR(("The list which contains the Nb of parm is NULL"));
                        }

                        l_reporting_plugin_info->state = PLUGIN_SEARCH_STATE_COMPLETE;

                        break;
                    }
                    case GSA_PLUGIN_SEARCH_STATUS_INITIATED:
                    case GSA_PLUGIN_SEARCH_STATUS_PARTIAL:
                    case GSA_PLUGIN_SEARCH_STATUS_INTERRUPTED:
                    case GSA_PLUGIN_SEARCH_STATUS_FAILED:
                    case GSA_PLUGIN_SEARCH_STATUS_CLOSED:
                    {
                        l_reporting_plugin_info->state = PLUGIN_SEARCH_STATE_FAILED;
                        break;
                    }
                    default:
                    {
                        break;
                    }
                }

                GSA_DBG_INFO(("Number of active plugins = %d",l_pluginmgr_handle->num_active_plugin));

                if( l_pluginmgr_handle->num_active_plugin == 0U)
                {
                    /* Query completed in all the plugins. Now can move the Session state to
                       initialized and allow new search */
                    l_pluginmgr_handle->query_state = PLUGINMGR_QUERY_STATE_COMPLETE;
                    GSA_DBG_INFO(("Query compleetd in all plugins"));

                    /*Check whether any of the plugins reported the status as complete
                        if so call the sess_mgr cb with the status COMPLETE.
                        else call it with status FAILIURE*/
                    payload_type = GSA_INT_WORKER_THREAD_PAYLOAD_TYPE_PARAM_QUERY_FAILED;
                    for(plugin_index = 0U; plugin_index < GSA_MAX_NUM_OF_PLUGINS; plugin_index++)
                    {
                        if( PLUGIN_SEARCH_STATE_COMPLETE == l_pluginmgr_handle->plugin_info[plugin_index].state)
                        {
                            GSA_DBG_INFO(("Got PLUGIN_SEARCH_STATE_COMPLETE staus form the plugin with %d index",
                                plugin_index));
                            payload_type = GSA_INT_WORKER_THREAD_PAYLOAD_TYPE_PARAM_QUERY_SUCCESS;
                            break;
                        }

                    }
                    if(GSA_INT_WORKER_THREAD_PAYLOAD_TYPE_PARAM_QUERY_FAILED == payload_type)
                    {
                        GSA_DBG_ERROR(("None of the plugins have complete staus....."));
                    }

                    l_user_cntxt->sessmgr_result_handler (payload_type, l_user_cntxt->sessmgr_handler_payload);
                }

                if(NULL != l_reporting_plugin_info->start_context_handle)
                {
                    GSA_PORT_free(l_reporting_plugin_info->start_context_handle);
                    l_reporting_plugin_info->start_context_handle = NULL;
                }

            }
            /*Free the memory Allocatd in GSA_PLUGINMGR_INT_StartParamQuery for each plugin*/
            /* Cq: ULive01265663 l_user_cntxt  created in  GSA_PLUGINMGR_INT_StartParamQuery is leaking*/
            GSA_PORT_free((void *)l_user_cntxt);

            /*Destroy the systemutil handle*/
            if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HDL_Destroy(l_payload->user_ctx))
            {
                GSA_DBG_ERROR(("SYSTEMUTIL_HDL_Destroy failed"));
            }

        }

        /*Free memory allocated for l_payload in  GSA_PLUGINMGR_StartQueryNotifyCB() */
        if (NULL != l_payload->pParam_value_map)
        {
            GSA_PORT_free(l_payload->pParam_value_map);
            l_payload->pParam_value_map = NULL;
        }
        GSA_PORT_free(l_payload);
        l_payload = NULL;
    }

    GSA_DBG_EXIT(0);
    return;
}


/****************************************************************************
*
*  Function Name : GSA_INT_Pluginmgr_CheckForParamValues
*
******************************************************************************/
/*!
*  \brief    This function will check whether the plugin with soecified index
             had succedded in the query param or not.
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
GSA_BASIC_STATUS    GSA_INT_Pluginmgr_CheckForParamValues(
                                     GSA_PLUGINMGR_INSTANCE pluginmgr_handle,
                                     uint32_t plugin_index,
                                     GSA_BOOLEAN *values_ready)
{
   GSA_BASIC_STATUS ret = GSA_STATUS_OK;
   GSA_PLUGINMGR_QUERY_INSTANCE        *l_pluginmgr_instance = NULL;


   GSA_DBG_ENTER(("GSA_INT_Pluginmgr_CheckForParamValues"));

   l_pluginmgr_instance = GSA_PLUGINMGR_INT_DecodeUniqueHandle(pluginmgr_handle);
   if(l_pluginmgr_instance)
   {
        if(PLUGINMGR_QUERY_STATE_COMPLETE == l_pluginmgr_instance->query_state )
        {
            if(PLUGIN_SEARCH_STATE_COMPLETE == l_pluginmgr_instance->plugin_info[plugin_index].state)
            {
                *values_ready = GSA_TRUE;
            }
            else
            {
                *values_ready = GSA_FALSE;
            }
        }
        else
        {
            GSA_DBG_ERROR(("Query is not completed in this session.. cant get values"));
            ret = GSA_STATUS_FAILED;
        }

   }
   else
   {
        GSA_DBG_ERROR(("Invalid param..."));
        ret = GSA_STATUS_INVALID_PARAM;
   }

   GSA_DBG_EXIT(ret);
   return ret;

}

/****************************************************************************
*
*  Function Name : GSA_PLUGINMGR_RetrieveParamValues
*
******************************************************************************/
/*!
*  \brief    This function will give the Dlist which contains the param values.

*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
GSA_BASIC_STATUS GSA_PLUGINMGR_RetrieveParamValues(
                                        GSA_PLUGINMGR_INSTANCE pluginmgr_handl,
                                        uint32_t plugin_index,
                                        GSA_RESULT_SYSTEM_DLIST *pResult_list,
                                        GSA_PARAM_TYPE  param_type,
                                        uint32_t        *pNum_values,
                                        GSA_SORT_ORDER *pSort_order)
{
    GSA_BASIC_STATUS                    ret = GSA_STATUS_OK;
    GSA_PLUGIN_STATUS                   plugin_status;
    GSA_PLUGINMGR_QUERY_INSTANCE        *pPluginmgr_instance = NULL;
    GSA_BASIC_STATUS                    status = GSA_STATUS_OK;

    GSA_DBG_ENTER(("GSA_PLUGINMGR_RetrieveParamValues"));
    pPluginmgr_instance = GSA_PLUGINMGR_INT_DecodeUniqueHandle(pluginmgr_handl);

    if(pPluginmgr_instance)
    {
        if(PLUGINMGR_QUERY_STATE_COMPLETE == pPluginmgr_instance->query_state )
        {
            GSA_DBG_INFO(("plugin handle for %d plugin = 0X%X",
                plugin_index,pPluginmgr_instance->plugin_info[plugin_index].plugin_search_handle));
            if(PLUGIN_SEARCH_STATE_COMPLETE ==
                        pPluginmgr_instance->plugin_info[plugin_index].state)
            {
                if(pPluginmgr_instance->plugin_info[plugin_index].plugin_class->xRetreiveParamValue)
                {
                    plugin_status =
                    pPluginmgr_instance->plugin_info[plugin_index].plugin_class->xRetreiveParamValue(
                                            pPluginmgr_instance->plugin_info[plugin_index].plugin_search_handle,
                                            param_type,
                                            pNum_values,
                                            pResult_list,
                                            pSort_order);
                    status = GSA_PLUGINMGR_INT_ConvertPluginStatusToGSAStatus( plugin_status );
                    if( GSA_STATUS_OK != status )
                    {
                        GSA_DBG_ERROR(("Retrieve failed. plugin_Status = %d plugin_index = %d",
                                                                    status,plugin_index));
                        ret = GSA_STATUS_FAILED;
                    }
                }
                else
                {
                    GSA_DBG_ERROR(("Retreave interface hanlder is NULL"));
                    ret = GSA_STATUS_INVALID_PARAM;
                }
            }
        }
    }
    GSA_DBG_EXIT(ret);
    return ret;
}
/****************************************************************************
*
*  Function Name : GSA_PLUGINMGR_GetNbValuesForParam
*
******************************************************************************/
/*!
*  \brief    This function get the number of values associated with a pamrater
*    after the parramter query.
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
GSA_BASIC_STATUS GSA_PLUGINMGR_GetNbValuesForParam(
                                      GSA_PLUGINMGR_INSTANCE pluginmgr_handl,
                                                        GSA_PARAM_TYPE param,
                                                        uint32_t *p_NbValues)
{
    uint32_t                            l_index;
    GSA_BASIC_STATUS                    ret = GSA_STATUS_OK;
    GSA_PLUGINMGR_QUERY_INSTANCE        *pPluginmgr_instance = NULL;

    GSA_DBG_ENTER(("GSA_PLUGINMGR_GetNbValuesForParam"));
    pPluginmgr_instance = GSA_PLUGINMGR_INT_DecodeUniqueHandle(pluginmgr_handl);
    if(pPluginmgr_instance)
    {
        if(pPluginmgr_instance->pParam_value_map)
        {
            /*Go through the list of params and take the count for the required param.*/
            for(l_index = 0U;l_index < pPluginmgr_instance->nb_params;l_index++)
            {
                if((pPluginmgr_instance->pParam_value_map[l_index].param) ==
                                                                              param)
                {
                    *p_NbValues = pPluginmgr_instance->pParam_value_map[l_index].nb_values;
                    break;
                }
            }
        }
        else
        {
            GSA_DBG_ERROR(("pPluginmgr_instance->pParam_value_map is NULL"));
            ret = GSA_STATUS_INVALID_PARAM;
        }
    }
    else
    {
        GSA_DBG_ERROR(("pPluginmgr_instance is NULL"));
        ret = GSA_STATUS_INVALID_PARAM;
    }
    GSA_DBG_EXIT(ret);
    return ret;
}


/****************************************************************************
*
*  Function Name : GSA_PLUGINMGR_ParameterQueryClose
*
******************************************************************************/
/*!
*  \brief    This function will call the sloce_query interface of
             all the plugins..
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
GSA_BASIC_STATUS   GSA_PLUGINMGR_ParameterQueryClose(GSA_PLUGINMGR_INSTANCE pluginmgr_instance)
{
    GSA_BASIC_STATUS                ret             = GSA_STATUS_OK;
    GSA_PLUGIN_STATUS               plugin_status;
    GSA_PLUGINMGR_QUERY_INSTANCE   *pPluginmgr_inst = NULL;
    GSA_PLUGINMGR_PLUGIN_INFO      *l_plugin_info   = NULL;
    uint32_t                        plugin_index    = 0U;

    GSA_DBG_ENTER(("GSA_PLUGINMGR_ParameterQueryClose"));
    pPluginmgr_inst = GSA_PLUGINMGR_INT_DecodeUniqueHandle(pluginmgr_instance);
    if(pPluginmgr_inst)
    {
        for(plugin_index = 0U;plugin_index < GSA_MAX_NUM_OF_PLUGINS;plugin_index++)
        {
            if( GSA_ALLOCATED == pPluginmgr_inst->plugin_info[plugin_index].availability )
            {
                l_plugin_info = &(pPluginmgr_inst->plugin_info[plugin_index]);
                if(l_plugin_info->plugin_class->xCloseParamQuery)
                {
                    plugin_status = l_plugin_info->plugin_class->xCloseParamQuery(l_plugin_info->plugin_search_handle);
                    if(GSA_PLUGIN_STATUS_OK == plugin_status)
                    {
                        if(NULL != l_plugin_info->start_context_handle)
                        {
                                /*Destroy the systemutil handle*/
                            if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HDL_Destroy(*(l_plugin_info->start_context_handle)))
                            {
                                GSA_DBG_ERROR(("SYSTEMUTIL_HDL_Destroy failed"));
                            }
                            GSA_PORT_free(l_plugin_info->start_context_handle);
                            l_plugin_info->start_context_handle = NULL;
                        }
                        ret = GSA_STATUS_OK;
                    }
                    else
                    {
                        GSA_DBG_ERROR(("plugin failed to close query session plugin inxdex = %d",plugin_index));
                        ret = GSA_STATUS_FAILED;
                    }
                }
                else
                {
                    GSA_DBG_WARN(("plugin close interface is NULL"));
                }
                pPluginmgr_inst->plugin_info[plugin_index].availability = GSA_FREE;
            }

        }
        /*Free the one to one structure*/
        GSA_DBG_INFO(("going to free the one to one mapped structure in plugin_mgr"));
        if(pPluginmgr_inst->pParam_value_map)
        {
            GSA_PORT_free(pPluginmgr_inst->pParam_value_map);
        }
        GSA_PORT_memset(pPluginmgr_inst,0,sizeof(GSA_PLUGINMGR_QUERY_INSTANCE));
        pPluginmgr_inst->availability = GSA_FREE;

        /* Destroy/Deregister the unique handle */
        (void)GSA_PLUGINMGR_INT_DestroyUniqueHandle(pluginmgr_instance);
    }

    GSA_DBG_EXIT(ret);
    return ret;
}


/****************************************************************************
*
*  Function Name : GSA_PLUGINMGR_INT_GetSettingsCriteriaCount
*
******************************************************************************/
/*!
*  \brief    This function will return the total num of criteria applicable to this
*            plugin counting source specific criteria and search settings applicable
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
GSA_BASIC_STATUS GSA_PLUGINMGR_INT_GetSettingsCriteriaCount( const GSA_PLUGINMGR_PLUGIN_INFO *pPlugin_info,
                                                                    GSA_PARAMETER_BAG criteria_handle,
                                                                    GSA_PLUGINMGR_SEARCH_TYPE search_type,
                                                                    uint32_t *num_criteria )
{
    GSA_BASIC_STATUS status = GSA_STATUS_OK;
    GSA_PARAMETER_BAG_PARAMETER l_param;
    uint32_t settings_count = 0U;

    /* Save some stack */
    union
    {
        GSA_SEARCH_CONFIGURATIONS l_search_config;
        GSA_AUTOCOMPLETE_CONFIGURATIONS l_ac_config;
    }config;


    GSA_DBG_ENTER(("GSA_PLUGINMGR_INT_GetSettingsCriteriaCount"));

    pPlugin_info = pPlugin_info; /* PC Lint */

    *num_criteria = 0U;      /* Init */
    /* Get the search settings and count set settings */
    switch( search_type )
    {
        case GSA_PLUGINMGR_SEARCH_TYPE_SEARCH:
        {
            memset(&(config.l_search_config), 0, sizeof(GSA_SEARCH_CONFIGURATIONS));

            l_param.data.aggr_data.pData     = &(config.l_search_config);
            l_param.data.aggr_data.data_len = sizeof(config.l_search_config);
            l_param.sources  = GSA_SEARCH_SOURCE_ALL;
            l_param.type     = GSA_PARAM_TYPE_SEARCH_CONFIGURATION;
            l_param.validity = GSA_PARAMETER_INVALID;

            status = GSA_PARAMMGR_ParameterBagGetParameter( criteria_handle,
                                                            &l_param,
                                                            1U );
            if(GSA_PARAMETER_VALID == l_param.validity)
            {
                settings_count++;   /* For sort criteria, which is compulsory to set (with no sort option atleast) */

                if(config.l_search_config.max_results_req != 0U)
                {
                    settings_count++;
                }
                if(config.l_search_config.partial_threshold != 0U)
                {
                    settings_count++;
                }
            }
            break;
        }
        case GSA_PLUGINMGR_SEARCH_TYPE_AUTOCOMPLETE:
        {
            memset(&(config.l_ac_config), 0, sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS));

            l_param.data.aggr_data.pData     = &(config.l_ac_config);
            l_param.data.aggr_data.data_len = sizeof(config.l_ac_config);
            l_param.sources  = GSA_SEARCH_SOURCE_ALL;
            l_param.type     = GSA_PARAM_TYPE_AUTOCOMPLETE_CONFIGURATION;
            l_param.validity = GSA_PARAMETER_INVALID;

            status = GSA_PARAMMGR_ParameterBagGetParameter( criteria_handle,
                                                            &l_param,
                                                            1U );
            if(GSA_PARAMETER_VALID == l_param.validity)
            {
                if(config.l_ac_config.max_results != 0U)
                {
                    settings_count++;
                }
            }
            break;
        }
        default:
        {
            status = GSA_STATUS_INVALID_PARAM;
            GSA_DBG_INFO(("Unknown Search type. SearchType = %d", search_type));
            break;
        }
    }
    *num_criteria = settings_count;
    GSA_DBG_EXIT(0);
    return status;
}


/****************************************************************************
*
*  Function Name : GSA_PLUGINMGR_GetSourceSpecificCriteriaCount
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
GSA_BASIC_STATUS GSA_PLUGINMGR_GetSourceSpecificCriteriaCount( const GSA_PLUGINMGR_PLUGIN_INFO *pPlugin_info,
                                                                      GSA_PARAMETER_BAG criteria_handle,
                                                                      uint32_t *criteria_count )
{
    GSA_BASIC_STATUS status = GSA_STATUS_OK;
    uint32_t l_index;
    uint32_t source_bitmask;
    uint32_t temp_count;

    GSA_DBG_ENTER(("GSA_PLUGINMGR_GetSourceSpecificCriteriaCount"));
    *criteria_count = 0U;

    source_bitmask = 0x01U;
    for(l_index = 0U; l_index < GSA_MAX_SEARCH_SOURCES; l_index++)
    {
        if( 0U!= ((pPlugin_info->search_sources) & source_bitmask) )
        {
            temp_count = 0U;
            status = GSA_PARAMMGR_GetCriteriaCount( criteria_handle,
                                           source_bitmask,
                                           &temp_count );
            if(GSA_STATUS_OK != status)
            {
                GSA_DBG_ERROR(("GSA_PARAMMGR_GetCriteriaCount failed"));
                break;
            }

            (*criteria_count) = (*criteria_count) + temp_count;
        }
        source_bitmask = source_bitmask << 1;
    }
    return status;
}


/****************************************************************************
*
*  Function Name : GSA_PLUGINMGR_INT_GetSourceSpecificCriteria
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
#if 0
GSA_BASIC_STATUS GSA_PLUGINMGR_INT_GetSourceSpecificCriteria_old( GSA_SEARCH_SOURCE sources,
                                                              GSA_PARAMETER_BAG criteria_handle,
                                                              GSA_PARAMETER_BAG_PARAMETER *l_gsa_criteria,
                                                              uint32_t src_cri_count )
{
    GSA_BASIC_STATUS status = GSA_STATUS_INVALID_PARAM;
    GSA_PLUGIN_SELECT_INFO l_plugin_selection_info;
    uint32_t l_index;
    uint32_t source_bitmask;
    uint32_t num_criteria = 0;

    GSA_PORT_memset(&l_plugin_selection_info, 0, sizeof(l_plugin_selection_info));

    source_bitmask = 0x01;
    for( l_index = 0; l_index < GSA_MAX_SEARCH_SOURCES; l_index++)
    {
        if( 0 != (sources & source_bitmask) )
        {/* This source is supported - mark it and get some basic info */
            l_plugin_selection_info.source = source_bitmask;

            /* Get the num of criteria for this source */
            GSA_PARAMMGR_GetCriteriaCount ( criteria_handle,
                                            source_bitmask,
                                            &(l_plugin_selection_info.num_criteria) );

            /* THere is no limit on max num_criteria, so dynamic memory is ineviteble :( */
            l_plugin_selection_info.types = (GSA_PARAM_TYPE *)GSA_PORT_malloc((sizeof(GSA_PARAM_TYPE) * (l_plugin_selection_info.num_criteria)));
            if( NULL == l_plugin_selection_info.types)
            {
                status = GSA_STATUS_OUT_OF_MEMORY;
                break;
            }
            /* Now get the criteria types set */
            GSA_PARAMMGR_GetCriteriaTypeSet( criteria_handle,
                                               source_bitmask,
                                               l_plugin_selection_info.types,
                                               &(l_plugin_selection_info.num_criteria));

            GSA_PLUGINMGR_INT_InitializeCriteria( &l_plugin_selection_info,
                                                  l_gsa_criteria,
                                                  num_criteria );

            /* Keep track of total num of criteria elems required for this plugin*/
            num_criteria += l_plugin_selection_info.num_criteria;
        }
        source_bitmask = source_bitmask << 1;
    }

    status = GSA_PARAMMGR_ParameterBagGetParameter( criteria_handle,
                                                    l_gsa_criteria,
                                                    num_criteria );
    return status;
}
#endif

/****************************************************************************
*
*  Function Name : GSA_PLUGINMGR_StartSearch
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
GSA_BASIC_STATUS GSA_PLUGINMGR_StartSearch ( __IN__ GSA_PLUGINMGR_INSTANCE pluginmgr_instance,
                                             __IN__ GSA_PLUGINMGR_NotifyResultCB notify_cb,
                                             __IN__ GSA_USER_COOKIE user_ctxt)
{
    GSA_BASIC_STATUS status = GSA_STATUS_INVALID_PARAM;
    GSA_PLUGIN_STATUS plugin_status = GSA_PLUGIN_STATUS_NOT_OK;
    GSA_PLUGINMGR_SEARCH_INSTANCE *l_pluginmgr_instance = NULL;
    GSA_PLUGINMGR_SEARCH_CB_USER_CNTX *l_search_user_cntx = NULL;
    uint32_t                plugin_index;
    GSA_PLUGIN_HANDLE       gsa_plugin_handle = 0U;
    SYSTEMUTIL_HDL_Handle_t start_search_user_ctx_sysutil_handle = SYSTEMUTIL_INVALID_HANDLE;

    GSA_DBG_ENTER(("GSA_PLUGINMGR_StartSearch"));

    (void)GSA_PLUGINMGR_INT_SemPend();

    l_pluginmgr_instance = (GSA_PLUGINMGR_SEARCH_INSTANCE*)GSA_PLUGINMGR_INT_DecodeUniqueHandle( pluginmgr_instance );

    if(NULL != l_pluginmgr_instance)
    {
        l_pluginmgr_instance->callbacks.search_notify_cb  = notify_cb;
        l_pluginmgr_instance->user_cntx.search_user_cntxt = user_ctxt;
        l_pluginmgr_instance->num_running_plugins         = 0U;

        for(plugin_index = 0U; plugin_index < GSA_MAX_NUM_OF_PLUGINS; plugin_index++)
        {   /* Look @ which all plugins are selected for search - Selected during Validation*/
            if( GSA_ALLOCATED == l_pluginmgr_instance->plugin_info[plugin_index].availability )
            {
                /* Mark this plugin reference accordingly in the session and start the search */
                l_pluginmgr_instance->plugin_info[plugin_index].result_count = 0U;
                l_pluginmgr_instance->plugin_info[plugin_index].state        = PLUGIN_SEARCH_STATE_RUNNING;

                /* Should be malloced as these are asynchronous calls - should be freed on last callback */
                l_search_user_cntx = (GSA_PLUGINMGR_SEARCH_CB_USER_CNTX *)GSA_PORT_malloc(sizeof(GSA_PLUGINMGR_SEARCH_CB_USER_CNTX));
                GSA_DBG_INFO(("l_search_user_cntx address = 0x%X",l_search_user_cntx));
                if(l_search_user_cntx)
                {
                    l_search_user_cntx->pluginmgr_instance = l_pluginmgr_instance;
                    l_search_user_cntx->plugin_index       = plugin_index;

                    if( (GSA_STATUS_OK == GSA_CreateSysUtilHandle((void *)l_search_user_cntx, &start_search_user_ctx_sysutil_handle)) &&
                                (SYSTEMUTIL_INVALID_HANDLE != start_search_user_ctx_sysutil_handle) )
                    {
                        gsa_plugin_handle = l_pluginmgr_instance->plugin_info[plugin_index].plugin_register_handle;

                        /* Now, search */
                        GSA_DBG_INFO(("Starting search in Source = 0x%X\n", l_pluginmgr_instance->plugin_info[plugin_index].search_sources ));

                        l_pluginmgr_instance->plugin_info[plugin_index].start_context_handle = (SYSTEMUTIL_HDL_Handle_t *)GSA_PORT_malloc(sizeof(SYSTEMUTIL_HDL_Handle_t));
                        /*To delete the systemutil handle if start CB is not called*/

                        if(NULL != l_pluginmgr_instance->plugin_info[plugin_index].start_context_handle)
                        {
                            *l_pluginmgr_instance->plugin_info[plugin_index].start_context_handle = start_search_user_ctx_sysutil_handle;
                            if(l_pluginmgr_instance->plugin_info[plugin_index].plugin_class->xSearchStartInterface != NULL)
                            {
                                plugin_status = l_pluginmgr_instance->plugin_info[plugin_index].plugin_class->xSearchStartInterface( l_pluginmgr_instance->criteria,
                                                                                                                          l_pluginmgr_instance->plugin_info[plugin_index].search_sources,
                                                                                                                          &(l_pluginmgr_instance->plugin_info[plugin_index].plugin_search_handle),
                                                                                                                          GSA_PLUGINMGR_SearchStatusNotify_CB,
                                                                                                                          (GSA_PLUGIN_USER_CTX)start_search_user_ctx_sysutil_handle );
                                l_pluginmgr_instance->plugin_info[plugin_index].start_search_user_cntxt = (void *)l_search_user_cntx;
                            }
                            else if (l_pluginmgr_instance->plugin_info[plugin_index].plugin_class->xSearchStartExInterface != NULL)
                            {
                                plugin_status = l_pluginmgr_instance->plugin_info[plugin_index].plugin_class->xSearchStartExInterface( gsa_plugin_handle,
                                                                                                                      l_pluginmgr_instance->criteria,
                                                                                                                      l_pluginmgr_instance->plugin_info[plugin_index].search_sources,
                                                                                                                      &(l_pluginmgr_instance->plugin_info[plugin_index].plugin_search_handle),
                                                                                                                      GSA_PLUGINMGR_SearchStatusNotify_CB,
                                                                                                                      (GSA_PLUGIN_USER_CTX)start_search_user_ctx_sysutil_handle );
                                l_pluginmgr_instance->plugin_info[plugin_index].start_search_user_cntxt = (void *)l_search_user_cntx;
                            }
                            else
                            {
                                plugin_status = GSA_PLUGIN_STATUS_INTERNAL_ERROR;
                            }
                        }
                    }

                    GSA_DBG_INFO(("Plugin_search returned status = %d, plginSchHandle = 0x%X\n", plugin_status,
                                                                                             l_pluginmgr_instance->plugin_info[plugin_index].plugin_search_handle));
                    status  =  GSA_PLUGINMGR_INT_ConvertPluginStatusToGSAStatus(plugin_status);
                    if(GSA_STATUS_OK != status)
                    {
                        l_pluginmgr_instance->plugin_info[plugin_index].state = PLUGIN_SEARCH_STATE_FAILED;
                        GSA_DBG_ERROR(("Plugin search returned status = %d. Marking this plugin state as failed", status));

                        /* Destroy the systemutil handle */
                        if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HDL_Destroy(start_search_user_ctx_sysutil_handle))
                        {
                            GSA_DBG_ERROR(("SYSTEMUTIL_HDL_Destroy failed"));
                        }

                        GSA_PORT_free((void *)l_pluginmgr_instance->plugin_info[plugin_index].start_context_handle);
                        l_pluginmgr_instance->plugin_info[plugin_index].start_context_handle = NULL;

                        /* If PLUGIN fails to start search,callback will never be invoked so freeing the l_search_user_cntx here */
                        GSA_PORT_free((void *)l_search_user_cntx);
                        /* Initialize it back to NULL */
                        l_pluginmgr_instance->plugin_info[plugin_index].start_search_user_cntxt =  NULL;
                    }
                    else
                    {
                        l_pluginmgr_instance->num_running_plugins++;
                    }
                }
            }
        }
        if(0U == l_pluginmgr_instance->num_running_plugins)
        {
            GSA_DBG_ERROR(("search is not started in any plugins"));
        }
        else
        {
            GSA_DBG_INFO(("Search is started in %d plugins",l_pluginmgr_instance->num_running_plugins));
            GSA_DBG_INFO(("The specified alarm timeout = %d",l_pluginmgr_instance->settings.time_out_limit));
        }
    }

    status = GSA_STATUS_NOT_OK;
    if((l_pluginmgr_instance) && (l_pluginmgr_instance->num_running_plugins > 0U))
    {
        status = GSA_STATUS_OK;
    }
    (void)GSA_PLUGINMGR_INT_SemPost();
    GSA_DBG_INFO((" [Output] Exit_status = %d", status));
    GSA_DBG_EXIT(status);
    return status;
}



/*******************************************************************************
*
*  Function Name : GSA_PLUGINMGR_GetNumResultLists
*  Description   :
*
*  Parameters    :
*  Changes       : none
*  Returns       : GSA_BASIC_STATUS
*
******************************************************************************/
GSA_BASIC_STATUS GSA_PLUGINMGR_GetNumResultLists ( __IN__ GSA_PLUGINMGR_INSTANCE pluginmgr_handle,
                                                   __OUT__ uint32_t *pNum_result_lists )
{
    GSA_BASIC_STATUS status = GSA_STATUS_INVALID_PARAM;
    GSA_PLUGINMGR_SEARCH_INSTANCE *l_pluginmgr_instance = NULL;
    uint32_t l_index;

    l_pluginmgr_instance = GSA_PLUGINMGR_INT_DecodeUniqueHandle(pluginmgr_handle);

    if(( NULL != pNum_result_lists ) &&
       ( NULL != l_pluginmgr_instance ))
    {
        status = GSA_STATUS_OK;
        *pNum_result_lists = 0U;
        for(l_index = 0U; l_index < GSA_MAX_NUM_OF_PLUGINS; l_index++)
        {
            if(GSA_ALLOCATED == l_pluginmgr_instance->plugin_info[l_index].availability)
            {
                *pNum_result_lists += 1U;
            }
        }
    }
    return status;
}



/*******************************************************************************
*
*  Function Name : GSA_PLUGINMGR_GetResultListsIds
*  Description   :
*
*  Parameters    :
*  Changes       : none
*  Returns       : GSA_BASIC_STATUS
*
******************************************************************************/
GSA_BASIC_STATUS GSA_PLUGINMGR_GetResultListsIds ( __IN__  GSA_PLUGINMGR_INSTANCE pluginmgr_handle,
                                                   __OUT__ GSA_PLUGINMGR_RESULT_LIST_ID *pList_id_arr,
                                                   __IN__  uint32_t num_result_lists )
{
    GSA_BASIC_STATUS status = GSA_STATUS_INVALID_PARAM;
    GSA_PLUGINMGR_SEARCH_INSTANCE *l_pluginmgr_instance = NULL;
    uint32_t plugin_index = 0U, l_index = 0U;

    l_pluginmgr_instance = GSA_PLUGINMGR_INT_DecodeUniqueHandle( pluginmgr_handle );

    if( ( NULL != l_pluginmgr_instance ) &&
        ( NULL != pList_id_arr) )
    {
        status = GSA_STATUS_OK;
        for(plugin_index = 0U; plugin_index < GSA_MAX_NUM_OF_PLUGINS; plugin_index++)
        {
            if( GSA_ALLOCATED == l_pluginmgr_instance->plugin_info[plugin_index].availability)
            {
                pList_id_arr[l_index++] = plugin_index;
                if( l_index > num_result_lists )
                {
                    break;
                }
            }
        }
    }
    return status;
}


/*******************************************************************************
*
*  Function Name : GSA_PLUGINMGR_GetSublistState
*  Description   :
*
*  Parameters    :
*  Changes       : none
*  Returns       : GSA_BASIC_STATUS
*
******************************************************************************/
GSA_BASIC_STATUS GSA_PLUGINMG_GetSublistResultCount( GSA_PLUGINMGR_INSTANCE pluginmgr_handle,
                                                     uint32_t list_id,
                                                     uint32_t *count )
{
    GSA_BASIC_STATUS status = GSA_STATUS_OK;

    GSA_PLUGINMGR_SEARCH_INSTANCE *l_pluginmgr_instance = NULL;

    l_pluginmgr_instance = (GSA_PLUGINMGR_SEARCH_INSTANCE *)GSA_PLUGINMGR_INT_DecodeUniqueHandle(pluginmgr_handle);
    if(NULL != l_pluginmgr_instance)
    {
        *count = l_pluginmgr_instance->plugin_info[list_id].result_count;
    }
    return status;
}


/*******************************************************************************
*
*  Function Name : GSA_PLUGINMGR_GetSublistState
*  Description   :
*
*  Parameters    :
*  Changes       : none
*  Returns       : GSA_BASIC_STATUS
*
******************************************************************************/
GSA_BASIC_STATUS GSA_PLUGINMGR_GetSublistState( GSA_PLUGINMGR_INSTANCE pluginmgr_handle,
                                                uint32_t result_list,
                                                GSA_PLUGINMGR_SUBLIST_STATE *state)
{
    GSA_BASIC_STATUS status = GSA_STATUS_OK;
    GSA_PLUGINMGR_PLUGIN_INFO     *l_list_plugin_info = NULL;
    GSA_PLUGINMGR_SEARCH_INSTANCE *l_pluginmgr_instance = NULL;

    GSA_DBG_ENTER(("GSA_PLUGINMGR_GetSublistState"));
    l_pluginmgr_instance = (GSA_PLUGINMGR_SEARCH_INSTANCE *)GSA_PLUGINMGR_INT_DecodeUniqueHandle(pluginmgr_handle);
    if(NULL != l_pluginmgr_instance)
    {
        status = GSA_STATUS_OK;

        l_list_plugin_info = &(l_pluginmgr_instance->plugin_info[result_list]);

        switch(l_list_plugin_info->state)
        {
            case PLUGIN_SEARCH_STATE_RUNNING:
            case PLUGIN_SEARCH_STATE_INACTIVE:
            case PLUGIN_SEARCH_STATE_STOP_INIT:
            {
                *state = GSA_PLUGINMGR_SUBLIST_STATE_INCOMPLETE;
                break;
            }
            case PLUGIN_SEARCH_STATE_FAILED:
            {
                *state = GSA_PLUGINMGR_SUBLIST_STATE_FAILED;
                break;
            }
            case PLUGIN_SEARCH_STATE_COMPLETE:
            case PLUGIN_SEARCH_STATE_INTERRUPTED:
            {
                *state = GSA_PLUGINMGR_SUBLIST_STATE_COMPLETE;
                break;
            }
            case PLUGIN_SEARCH_STATE_UNKNOWN_SIZE:
            {
                /* Sublist state has unknown*/
                *state = GSA_PLUGINMGR_SUBLIST_STATE_UNKNOWN;
                break;
            }
            default:
            {
                *state = GSA_PLUGINMGR_SUBLIST_STATE_FAILED;
                GSA_DBG_INFO(("Failed state!!!" ));
                break;
            }
        }
    }
    GSA_DBG_INFO((" plugin search state %d ",*state));

    GSA_DBG_EXIT(status);
    return status;
}


/****************************************************************************
*
*  Function Name : GSA_PLUGINMGR_IsAllPluginsEitherFinishedORFailed
*
******************************************************************************/
/*!
*  \brief    Check whether all plugins has the requested retrieval state.
*
*  \param[in]   pluginmgr_handle: pluginmgr handle
*
*  \return      true  : All plugins have either finished or failed
*               false : Atleast one of the plugins does not have the requested retrieval state
*
******************************************************************************/
bool GSA_PLUGINMGR_IsAllPluginsEitherFinishedORFailed( GSA_PLUGINMGR_INSTANCE pluginmgr_handle)
{
    GSA_PLUGINMGR_SEARCH_INSTANCE *l_pluginmgr_instance = NULL;
    bool return_flag = false;
    uint32_t loop_var = 0;

    GSA_DBG_ENTER(("GSA_PLUGINMGR_IsAllPluginsEitherFinishedORFailed"));

    l_pluginmgr_instance = (GSA_PLUGINMGR_SEARCH_INSTANCE *)GSA_PLUGINMGR_INT_DecodeUniqueHandle(pluginmgr_handle);

    if(NULL != l_pluginmgr_instance)
    {
        return_flag = true;

        for(loop_var = 0; loop_var < l_pluginmgr_instance->retrieval_info.retrieval_num_plugins; loop_var++)
        {
            if((PLUGIN_SEARCH_RETRIEVAL_STATE_FAILED != l_pluginmgr_instance->plugin_info[loop_var].result_items.search_result_items.retrieval_state) ||
               (PLUGIN_SEARCH_RETRIEVAL_STATE_FINISHED != l_pluginmgr_instance->plugin_info[loop_var].result_items.search_result_items.retrieval_state))
            {
                /* Atleast one of the plugins does not have the requested retrieval state */
                return_flag = false;
                break;
            }
        }
    }

    GSA_DBG_EXIT(return_flag);

    return return_flag;
}

/****************************************************************************
*
*  Function Name : GSA_PLUGINMGR_IsAllPluginsInThisRetrievalState
*
******************************************************************************/
/*!
*  \brief    Check whether all plugins has the requested retrieval state.
*
*  \param[in]   pluginmgr_handle: pluginmgr handle
*  \param[in]   plugin_state    : plugin retrieval state
*
*  \return      true  : All plugins have the requested retrieval state
*               false : Atleast one of the plugins does not have the requested retrieval state
*
******************************************************************************/
bool GSA_PLUGINMGR_IsAllPluginsInThisRetrievalState( GSA_PLUGINMGR_INSTANCE pluginmgr_handle,
                                                     PLUGIN_SEARCH_RETRIEVAL_STATE plugin_state)
{
    GSA_PLUGINMGR_SEARCH_INSTANCE *l_pluginmgr_instance = NULL;
    bool return_flag = false;
    uint32_t loop_var = 0;

    GSA_DBG_ENTER(("GSA_PLUGINMGR_IsAllPluginsInThisRetrievalState"));

    l_pluginmgr_instance = (GSA_PLUGINMGR_SEARCH_INSTANCE *)GSA_PLUGINMGR_INT_DecodeUniqueHandle(pluginmgr_handle);

    if(NULL != l_pluginmgr_instance)
    {
        return_flag = true;

        for(loop_var = 0; loop_var < l_pluginmgr_instance->retrieval_info.retrieval_num_plugins; loop_var++)
        {
            if(plugin_state != l_pluginmgr_instance->plugin_info[loop_var].result_items.search_result_items.retrieval_state)
            {
                /* Atleast one of the plugins does not have the requested retrieval state */
                return_flag = false;
                break;
            }
        }
    }

    GSA_DBG_EXIT(return_flag);

    return return_flag;
}

/****************************************************************************
*
*  Function Name : GSA_PLUGINMGR_IsAnyPluginInThisRetrievalState
*
******************************************************************************/
/*!
*  \brief    Check whether any plugin has the requested retrieval state.
*
*  \param[in]   pluginmgr_handle: pluginmgr handle
*
*  \return      true  : Atleast one plugin has the requested retrieval state
*               false : None of the plugin has the requested retrieval state
*
******************************************************************************/
bool GSA_PLUGINMGR_IsAnyPluginInThisRetrievalState( GSA_PLUGINMGR_INSTANCE pluginmgr_handle,
                                                       PLUGIN_SEARCH_RETRIEVAL_STATE plugin_state)
{
    GSA_PLUGINMGR_SEARCH_INSTANCE *l_pluginmgr_instance = NULL;
    bool return_flag = false;
    uint32_t loop_var = 0;

    l_pluginmgr_instance = (GSA_PLUGINMGR_SEARCH_INSTANCE *)GSA_PLUGINMGR_INT_DecodeUniqueHandle(pluginmgr_handle);

    if(NULL != l_pluginmgr_instance)
    {
        for(loop_var = 0; loop_var < l_pluginmgr_instance->retrieval_info.retrieval_num_plugins; loop_var++)
        {
            /* Check whether any plugin has the requested retrievalstate */
            if(plugin_state == l_pluginmgr_instance->plugin_info[loop_var].result_items.search_result_items.retrieval_state)
            {
                return_flag = true;
                break;
            }
        }
    }
    return return_flag;
}

/****************************************************************************
*
*  Function Name : GSA_PLUGINMGR_SetRetrievalTimeoutState
*
******************************************************************************/
/*!
*  \brief    Set retrieval timeout state as failure in plugin info, if the existing state is "in progress".
*            If the existing state is other than "in progress", do not change the state.
*
*  \param[in]   pluginmgr_handle: pluginmgr handle
*
*  \return      None
*
******************************************************************************/
void GSA_PLUGINMGR_SetRetrievalTimeoutState( GSA_PLUGINMGR_INSTANCE pluginmgr_handle)
{
    GSA_PLUGINMGR_SEARCH_INSTANCE *l_pluginmgr_instance = NULL;
    uint32_t loop_var = 0;

    GSA_DBG_ENTER(("GSA_PLUGINMGR_SetRetrievalTimeoutState"));

    l_pluginmgr_instance = (GSA_PLUGINMGR_SEARCH_INSTANCE *)GSA_PLUGINMGR_INT_DecodeUniqueHandle(pluginmgr_handle);

    if(NULL != l_pluginmgr_instance)
    {
        for(loop_var = 0; loop_var < l_pluginmgr_instance->retrieval_info.retrieval_num_plugins; loop_var++)
        {
            /*
             * Set retrieval timeout state as failure in plugin info, if the existing state is "in progress".
             * If the existing state is other than "in progress", retrieval is already completed (failure or success).
             * hence do not change the state.
             */
            if(PLUGIN_SEARCH_RETRIEVAL_STATE_PROGRESS == l_pluginmgr_instance->plugin_info[loop_var].result_items.search_result_items.retrieval_state)
            {
                l_pluginmgr_instance->plugin_info[loop_var].result_items.search_result_items.retrieval_state = PLUGIN_SEARCH_RETRIEVAL_STATE_FAILED;
                GSA_DBG_INFO(("Plugin [%d] is not responded - state change to Failed",loop_var));
            }
        }
    }
    GSA_DBG_EXIT(0);
    return;
}

/****************************************************************************
*
*  Function Name : GSA_PLUGINMGR_SetRetrievalState
*
******************************************************************************/
/*!
*  \brief    Set the retrieval state of the plugin
*
*  \param[in]   pluginmgr_handle: pluginmgr handle
*  \param[in]   plugin_index    : plugin index
*  \param[in]   retrieval_state : retrieval state
*
*  \return      None
*
******************************************************************************/
void GSA_PLUGINMGR_SetRetrievalState( GSA_PLUGINMGR_INSTANCE pluginmgr_handle,
                            uint32_t plugin_index,
                            PLUGIN_SEARCH_RETRIEVAL_STATE retrieval_state)
{
    GSA_PLUGINMGR_SEARCH_INSTANCE *l_pluginmgr_instance = NULL;

    GSA_DBG_ENTER(("GSA_PLUGINMGR_SetRetrievalState"));

    l_pluginmgr_instance = (GSA_PLUGINMGR_SEARCH_INSTANCE *)GSA_PLUGINMGR_INT_DecodeUniqueHandle(pluginmgr_handle);

    if((NULL != l_pluginmgr_instance) &&
       (plugin_index < GSA_MAX_NUM_OF_PLUGINS))
    {
        /* Set retrieval state */
        l_pluginmgr_instance->plugin_info[plugin_index].result_items.search_result_items.retrieval_state = retrieval_state;
        GSA_DBG_INFO(("retrieval state of Plugin [%d] is set as %d",plugin_index, retrieval_state));
    }

    GSA_DBG_EXIT(0);
    return;
}

/****************************************************************************
*
*  Function Name : GSA_PLUGINMGR_GetRetrievalState
*
******************************************************************************/
/*!
*  \brief    Get the retrieval state of the plugin
*
*  \param[in]   pluginmgr_handle: pluginmgr handle
*  \param[in]   plugin_index    : plugin index
*  \param[in]   retrieval_state : pointer to retrieval state
*
*  \return      None
*
******************************************************************************/
void GSA_PLUGINMGR_GetRetrievalState( GSA_PLUGINMGR_INSTANCE pluginmgr_handle,
                            uint32_t plugin_index,
                            PLUGIN_SEARCH_RETRIEVAL_STATE *retrieval_state)
{
    GSA_PLUGINMGR_SEARCH_INSTANCE *l_pluginmgr_instance = NULL;

    GSA_DBG_ENTER(("GSA_PLUGINMGR_GetRetrievalState"));

    l_pluginmgr_instance = (GSA_PLUGINMGR_SEARCH_INSTANCE *)GSA_PLUGINMGR_INT_DecodeUniqueHandle(pluginmgr_handle);

    if((NULL != l_pluginmgr_instance) &&
       (plugin_index < GSA_MAX_NUM_OF_PLUGINS))
    {
        /* Set retrieval state */
        *retrieval_state= l_pluginmgr_instance->plugin_info[plugin_index].result_items.search_result_items.retrieval_state;
        GSA_DBG_INFO(("retrieval state of Plugin [%d] is %d",plugin_index, *retrieval_state));
    }

    GSA_DBG_EXIT(0);
    return;
}

/****************************************************************************
*
*  Function Name : GSA_PLUGINMGR_GetRetrievalItems
*
******************************************************************************/
/*!
*  \brief    Get the retrieval items of the plugin
*
*  \param[in]   pluginmgr_handle: pluginmgr handle
*  \param[in]   plugin_index    : plugin index
*  \param[in]   retrieval_items : pointer to retrieval items
*
*  \return      None
*
******************************************************************************/
void GSA_PLUGINMGR_GetRetrievalItems( GSA_PLUGINMGR_INSTANCE pluginmgr_handle,
                            uint32_t plugin_index,
                            GSA_PLUGINMGR_SEARCH_RESULT_ITEMS *retrieval_items)
{
    GSA_PLUGINMGR_SEARCH_INSTANCE *l_pluginmgr_instance = NULL;

    GSA_DBG_ENTER(("GSA_PLUGINMGR_GetRetrievalItems"));

    l_pluginmgr_instance = (GSA_PLUGINMGR_SEARCH_INSTANCE *)GSA_PLUGINMGR_INT_DecodeUniqueHandle(pluginmgr_handle);

    if((NULL != l_pluginmgr_instance) &&
       (NULL != retrieval_items) &&
       (plugin_index < GSA_MAX_NUM_OF_PLUGINS))
    {
        retrieval_items->result_list     = l_pluginmgr_instance->plugin_info[plugin_index].result_items.search_result_items.result_list;
        retrieval_items->num_elems       = l_pluginmgr_instance->plugin_info[plugin_index].result_items.search_result_items.num_elems;
        retrieval_items->retrieval_state = l_pluginmgr_instance->plugin_info[plugin_index].result_items.search_result_items.retrieval_state;
    }

    GSA_DBG_EXIT(0);
    return;
}

/****************************************************************************
*
*  Function Name : GSA_PLUGINMGR_NotifyRetrievalResultsHandler
*
******************************************************************************/
/*!
*  \brief    Plugin result dlist notification
*               1. Gett result from plugin DLIST and Aggregate
*               2. If all plugins are responded, start Notification process
*
*  \param[in]   payload_type   : event
*  \param[in]   pHandler_param : payload for the event
*
*  \return      None
*
******************************************************************************/
static void GSA_PLUGINMGR_NotifyRetrievalResultsHandler( GSA_INT_WORKER_THREAD_PAYLOAD_TYPE payload_type,
                                                         void* pHandler_param )
{
    GSA_PLUGINMGR_SEARCH_RETRIEVAL_HANDLER_PARAM *retrieval_handler_param = (GSA_PLUGINMGR_SEARCH_RETRIEVAL_HANDLER_PARAM *)pHandler_param;
    GSA_PLUGINMGR_SEARCH_INSTANCE *l_pluginmgr_instance = NULL;
    uint32_t                        plugin_index = 0;
    GSA_BASIC_STATUS                status = GSA_STATUS_NOT_OK;

    GSA_DBG_ENTER(("GSA_PLUGINMGR_NotifyRetrievalResultsHandler"));

    if((NULL == retrieval_handler_param) || (GSA_INVALID_HANDLE == retrieval_handler_param->pluginmgr_instance))
    {
        GSA_DBG_ERROR(("retrieval_handler_param or pluginmgr_instance is NULL"));
    }
    else
    {
        plugin_index         = retrieval_handler_param->plugin_index;
        l_pluginmgr_instance = GSA_PLUGINMGR_INT_DecodeUniqueHandle((uint32_t)(retrieval_handler_param->pluginmgr_instance));

        if(NULL == l_pluginmgr_instance)
        {
            GSA_DBG_ERROR(("l_pluginmgr_instance is NULL"));
        }
        else if(PLUGIN_SEARCH_RETRIEVAL_STATE_PROGRESS != l_pluginmgr_instance->plugin_info[plugin_index].result_items.search_result_items.retrieval_state)
        {
            GSA_DBG_ERROR(("retrieval state of GSA is not in progress"));
        }
        else if(GSA_PLUGIN_RETRIEVAL_STATUS_COMPLETED != retrieval_handler_param->retrieval_status)
        {
            /* retrieval status of plugin is not proper, plugin results cannot be retrieved */
            l_pluginmgr_instance->plugin_info[plugin_index].result_items.search_result_items.retrieval_state = PLUGIN_SEARCH_RETRIEVAL_STATE_FAILED;
            GSA_DBG_ERROR(("retrieval status of plugin is not proper"));
        }
        else
        {
            status = GSA_STATUS_OK;
            /* Make the retrival satatus of this plugin as completed */
            l_pluginmgr_instance->plugin_info[plugin_index].result_items.search_result_items.retrieval_state = PLUGIN_SEARCH_RETRIEVAL_STATE_FINISHED;
            l_pluginmgr_instance->plugin_info[plugin_index].result_items.search_result_items.result_list = retrieval_handler_param->output_result_list;
            l_pluginmgr_instance->plugin_info[plugin_index].result_items.search_result_items.num_elems   = retrieval_handler_param->num_elems;
        }
    }

    if( NULL != retrieval_handler_param && GSA_INVALID_HANDLE != retrieval_handler_param->pluginmgr_instance && NULL != l_pluginmgr_instance)
    {
        /* Start aggregate and notification process */

        /* GSA_SESSMGR_NotifyRetrievalResultCBFunc() */
        l_pluginmgr_instance->callbacks.search_retrieval_cb(retrieval_handler_param->pluginmgr_instance,
                                                            plugin_index,
                                                            (GSA_USER_COOKIE)(l_pluginmgr_instance->user_cntx.search_retrieval_user_cntx));
    }

    if((GSA_STATUS_OK != status) &&( NULL != retrieval_handler_param &&(GSA_INVALID_HANDLE != retrieval_handler_param->output_result_list)))
    {
        /* In case of error, destroy the temporary list created by the sublist (plugin) */
        (void)SYSTEMUTIL_DLIST_Destroy((SYSTEMUTIL_DLIST_List_t)retrieval_handler_param->output_result_list );
    }

    if(NULL != retrieval_handler_param)
    {
        /* Free the palyload originated from GSA_PLUGINMGR_RetrieveResultsNotify_CB
         */
        GSA_PORT_free(retrieval_handler_param);
    }

    GSA_DBG_EXIT(status);
    return;
}


/****************************************************************************
*
*  Function Name : GSA_PLUGINMGR_RetrieveResultsNotify_CB
*
******************************************************************************/
/*!
*  \brief    Plugin callback for result dlist notification. Post event to GSA to handle
*
*  \param[in]   search_handle           : search handle
*  \param[in]   retrieval_result_params : retrieval result param
*  \param[in]   user_ctx            : user context
*
*  \return      GSA_STATUS_OK            : success
*               Other than GSA_STATUS_OK : failure
*
******************************************************************************/
static GSA_PLUGIN_STATUS GSA_PLUGINMGR_RetrieveResultsNotify_CB (GSA_PLUGIN_SEARCH_HANDLE search_handle,
                                                          GSA_PLUGIN_RETRIEVAL_RESULT_PARAM retrieval_result_params,
                                                          GSA_PLUGIN_USER_CTX user_cntx)
{
    GSA_BASIC_STATUS status = GSA_STATUS_INVALID_PARAM;
    GSA_PLUGIN_STATUS plugin_status = GSA_PLUGIN_STATUS_INVALID_PARAM;
    GSA_PLUGINMGR_SEARCH_RETRIEVAL_CB_USER_CNTX *l_retrieval_user_cntx = NULL;
    GSA_PLUGINMGR_SEARCH_RETRIEVAL_HANDLER_PARAM *retrieval_handler_payload = NULL;
    GSA_INT_WORKER_THREAD_PAYLOAD worker_thrd_payload;
    SYSTEM_STATUS util_status = SYSTEMUTIL_STATUS_FAILED;

    GSA_DBG_ENTER(("GSA_PLUGINMGR_RetrieveResultsNotify_CB"));

    util_status = SYSTEMUTIL_HDL_GetObject(user_cntx, (void **) &l_retrieval_user_cntx);

    if ((SYSTEMUTIL_STATUS_OK != util_status) || (NULL == l_retrieval_user_cntx))
    {
        /* user context is NULL */
        GSA_DBG_ERROR(("util_status is error of user context is NULL"));
    }
    else if((GSA_INVALID_HANDLE == l_retrieval_user_cntx->pluginmgr_instance) ||
            (l_retrieval_user_cntx->plugin_index >= GSA_MAX_NUM_OF_PLUGINS))
    {
        /* invalid plugin instance or invalid plugin index */
        GSA_DBG_ERROR(("invalid plugin instance or invalid plugin index"));
    }
    else
    {
        /* reason for allocation:
         *      event payload to GSA
         * free places :
         *      1. GSA_PLUGINMGR_NotifyRetrievalResultsHandler() - while successful event posting (GSA context)
         *      2. In this same function - while failure in posting (plugin context)
         */
        retrieval_handler_payload = (GSA_PLUGINMGR_SEARCH_RETRIEVAL_HANDLER_PARAM *)
                                        GSA_PORT_malloc(sizeof(GSA_PLUGINMGR_SEARCH_RETRIEVAL_HANDLER_PARAM));
        if( NULL == retrieval_handler_payload )
        {
            /* Memory allocation failure */
            GSA_DBG_ERROR(("Memory allocation failure"));
        }
        else
        {
            /* Prepare the WorkLoad for WorkerThread */
            worker_thrd_payload.handler        = GSA_PLUGINMGR_NotifyRetrievalResultsHandler;
            worker_thrd_payload.pHandler_param = retrieval_handler_payload;
            worker_thrd_payload.type           = GSA_INT_WORKER_THREAD_PAYLOAD_TYPE_PMGR_RETRIEVE_RESULTS;

            retrieval_handler_payload->pluginmgr_instance = l_retrieval_user_cntx->pluginmgr_instance;
            retrieval_handler_payload->plugin_index       = l_retrieval_user_cntx->plugin_index;
            retrieval_handler_payload->retrieval_status   = retrieval_result_params.retrieval_status;
            retrieval_handler_payload->num_elems          = retrieval_result_params.num_elems;
            retrieval_handler_payload->output_result_list = retrieval_result_params.output_result_list;

            status = GSA_TASK_PostNewWork( &worker_thrd_payload );
            if( GSA_STATUS_OK != status )
            {
                GSA_DBG_ERROR(("Posting to the worker thread failed. Status = %d", status ));

                /* In case of error, destroy the dlist created by the sublist (plugin) */
                (void)SYSTEMUTIL_DLIST_Destroy((SYSTEMUTIL_DLIST_List_t)retrieval_result_params.output_result_list );

                /* Free the payload memory allocated */
                GSA_PORT_free(retrieval_handler_payload);
                status = GSA_STATUS_NOT_OK;
            }
        }
    }

    /* Destroy the systemutil handle */
    if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HDL_Destroy(user_cntx))
    {
        GSA_DBG_ERROR(("SYSTEMUTIL_HDL_Destroy failed"));
    }

    if( NULL != l_retrieval_user_cntx )
    {
        GSA_PORT_free(l_retrieval_user_cntx);
    }

    /* Returning appropriate status */
    if(GSA_STATUS_OK == status)
    {
        plugin_status = GSA_PLUGIN_STATUS_OK;
    }
    else
    {
        plugin_status = GSA_PLUGIN_STATUS_NOT_OK;
    }

    GSA_DBG_EXIT(plugin_status);
    return plugin_status;
}

/****************************************************************************
*
*  Function Name : GSA_PLUGINMGR_RetrieveResultsFromList
*
******************************************************************************/
/*!
*  \brief    Retrieve results from plugins,
*               SYNC
*                   Call plugin retrieval interface
*               ASYNC
*                   Make the pluginmgr retrieval state as RETRIEVAL_STATE_PROGRESS
*                   Call plugin retrieval interface with callback and user context
*
*  \param[in]   pluginmgr_handle    : pluginmgr handle
*  \param[in]   list_id             : plugin id
*  \param[in]   retrieval_index     : retrieval start index
*  \param[in]   retrieval_behaviour : retreival behaviour (SYNC/ASYNC)
*  \param[in]   num_results         : number of elements requested
*  \param[in]   result_list         : dlist point - for sync retrieval
*
*  \return      GSA_STATUS_OK            : Success
*               Other than GSA_STATUS_OK : failure
*
******************************************************************************/
GSA_BASIC_STATUS GSA_PLUGINMGR_RetrieveResultsFromList ( __IN__ GSA_PLUGINMGR_INSTANCE pluginmgr_handle,
                                                         __IN__ GSA_PLUGINMGR_RESULT_LIST_ID list_id,
                                                         __IN__ PLUGIN_RETRIEVAL_BEHAVIOUR retrieval_behaviour,
                                                         __IN__ uint32_t retrieval_index,
                                                         __INOUT__ uint32_t *num_results,
                                                         __OUT__ GSA_RESULT_SYSTEM_DLIST *result_list )
{
    GSA_BASIC_STATUS                status = GSA_STATUS_INVALID_PARAM;
    GSA_PLUGINMGR_SEARCH_INSTANCE   *l_pluginmgr_instance = NULL;
    GSA_PLUGINMGR_PLUGIN_INFO       *l_list_plugin_info = NULL;
    GSA_PLUGIN_STATUS               plugin_status;
    uint32_t                        count_increase = 0U;
    PLUGIN_SEARCH_STATE             prev_state;
    bool                            isStateChanged = FALSE;
    GSA_PLUGINMGR_SEARCH_RETRIEVAL_CB_USER_CNTX *l_retrieval_user_cntx = NULL;
    GSA_PLUGIN_RETRIEVAL_REQUEST_PARAM          retrieval_request_param;
    SYSTEMUTIL_HDL_Handle_t retrieve_res_user_ctx_sysutil_handle = SYSTEMUTIL_INVALID_HANDLE;


    GSA_DBG_ENTER(("GSA_PLUGINMGR_RetrieveResultsFromList"));

    GSA_DBG_INFO(("pluginmgr_handle= 0x%x, list_id = %d,retrieval_index = %d,num_results =%d\n",
                                             pluginmgr_handle,list_id,retrieval_index,*num_results));

    l_pluginmgr_instance = (GSA_PLUGINMGR_SEARCH_INSTANCE *)GSA_PLUGINMGR_INT_DecodeUniqueHandle(pluginmgr_handle);

    if (NULL != l_pluginmgr_instance)
    {
        status = GSA_STATUS_OK;

        if( list_id >=  GSA_MAX_NUM_OF_PLUGINS )
        {/* ID out of range i.e. list_id is more than the MAX number of plugins */
            GSA_DBG_ERROR(("ID out of range"));
            status = GSA_STATUS_INVALID_PARAM;
        }
        else
        {
            l_list_plugin_info = &(l_pluginmgr_instance->plugin_info[list_id]);
            if( l_list_plugin_info->availability != GSA_ALLOCATED )
            {
                GSA_DBG_ERROR(("l_list_plugin_info is not proper"));
                status = GSA_STATUS_INVALID_PARAM;
            }
            else
            {
                GSA_DBG_INFO(("going to retreave %d results from the plugin",*num_results));
                GSA_DBG_INFO(("retrieval_index = %d",retrieval_index));

                status = GSA_STATUS_OK;

                if(PLUGIN_RETRIEVAL_BEHAVIOUR_SYNC == retrieval_behaviour)
                {
                    if (NULL == l_list_plugin_info->plugin_class->xRetrieveResultsInterface)
                    {
                        status = GSA_STATUS_FAILED;
                        GSA_DBG_ERROR(("No Sync retrieve function is registered!!! Plugin_id = %d", list_id));
                    }
                    else if ( NULL == result_list)
                    {
                        status = GSA_STATUS_INVALID_PARAM;
                        GSA_DBG_ERROR(("result_list is NULL"));
                    }
                    else
                    {
                        GSA_DBG_INFO(("num_results requested by client = %d",*num_results));
                        GSA_DBG_INFO(("Retrieval_index = %d",retrieval_index));

                        /* This is just to store the previous state */
                        prev_state = l_list_plugin_info->state;
                        /* Now lets call plugin for retrieval */
                        plugin_status = l_list_plugin_info->plugin_class->xRetrieveResultsInterface( l_list_plugin_info->plugin_search_handle,
                                                                                                     retrieval_index,
                                                                                                     num_results,
                                                                                                     result_list );
                        status = GSA_PLUGINMGR_INT_ConvertPluginStatusToGSAStatus( plugin_status );
                        if( GSA_STATUS_OK != status )
                        {
                            GSA_DBG_INFO(("Retrieve failed. Status = %d", status ));
                            status = GSA_STATUS_FAILED;
                        }
                        else
                        {
                            isStateChanged = ((PLUGIN_SEARCH_STATE_COMPLETE == l_list_plugin_info->state) &&
                                               (PLUGIN_SEARCH_STATE_UNKNOWN_SIZE == prev_state));
                            /* If the state change has taken place  from UNKNOWN to COMPLETE,in that case also result count should be updated */
                            if ((PLUGIN_SEARCH_STATE_UNKNOWN_SIZE == l_list_plugin_info->state) || (TRUE == isStateChanged))
                            {
                                /* Now, the state is Unknown GSA needs to update the result count
                                IFF - (number of results retrieved from this plugin is more than window size)
                                GSA needs to calculate this
                                And During retrieve in prev order, I assume
                                (retrieval_index + *num_results) is always less than result_count of that plugin*/

                                GSA_DBG_INFO(("Plugin with PLUGIN_SEARCH_STATE_UNKNOWN_SIZE\n Total Results in Plugin = %d",l_list_plugin_info->result_count));
                                GSA_DBG_INFO(("Retrieval index= %d \n Plugin returned num_results= %d",retrieval_index,*num_results));

                                if( l_list_plugin_info->result_count >= (retrieval_index + *num_results))
                                {
                                    /* GSA does not have to change anything , count yet to cross the window_size
                                    I mean: Application has not asked for results more than that informed  by the
                                    Plugin with UNKNOWN status*/

                                    GSA_DBG_INFO((" NO need to change total result count, as of now"));
                                }
                                else
                                {
                                    /* Application has asked for results more than informed by plugin
                                    Please update l_list_plugin_info->result_count properly */
                                    count_increase = ( retrieval_index + *num_results) - l_list_plugin_info->result_count;
                                    GSA_DBG_INFO(("count_increase = %d",count_increase));

                                    /*Update total result count in this plugin*/
                                    l_list_plugin_info->result_count = retrieval_index + *num_results;
                                    GSA_DBG_INFO(("Total Results in unknown Plugin = %d",l_list_plugin_info->result_count));

                                    /*Now update search_state.result_count which indicates total results from all
                                    plugins put together Please correct if this should not be done here*/
                                    l_pluginmgr_instance->search_state.result_count += count_increase;

                                    GSA_DBG_INFO(("Total Results in All Plugins = %d",
                                            l_pluginmgr_instance->search_state.result_count));
                                }
                            }
                        }
                    }
                }
                else if(PLUGIN_RETRIEVAL_BEHAVIOUR_ASYNC == retrieval_behaviour)
                {
                    if( NULL == l_list_plugin_info->plugin_class->xRetrieveResultsAsyncInterface)
                    {
                        status = GSA_STATUS_FAILED;
                        GSA_DBG_ERROR(("No Async retrieve function is registered!!! Plugin_id = %d", list_id));
                    }
                    else
                    {
                        /* reason for allocation:
                         *      Retrieval user context from GSA to each plugin
                         * free places :
                         *      1. GSA_PLUGINMGR_RetrieveResultsNotify_CB() - if retrieval requtest is success (plugin context)
                         *      2. In this same function - while failure in retrieval request (GSA context)
                         */

                        l_retrieval_user_cntx = (GSA_PLUGINMGR_SEARCH_RETRIEVAL_CB_USER_CNTX *)GSA_PORT_malloc(sizeof(GSA_PLUGINMGR_SEARCH_RETRIEVAL_CB_USER_CNTX));
                        if (NULL != l_retrieval_user_cntx)
                        {
                            GSA_DBG_INFO(("l_retrieval_user_cntx addeess = 0x%X",l_retrieval_user_cntx));
                            l_retrieval_user_cntx->pluginmgr_instance = pluginmgr_handle;
                            l_retrieval_user_cntx->plugin_index       = (uint32_t)list_id;

                            if ((GSA_STATUS_OK == GSA_CreateSysUtilHandle((void *)l_retrieval_user_cntx, &retrieve_res_user_ctx_sysutil_handle)) &&
                                        (SYSTEMUTIL_INVALID_HANDLE != retrieve_res_user_ctx_sysutil_handle))
                            {
                                /* Before retrieval request, make the retrieval status as "RETRIEVAL_STATE_PROGRESS" */
                                l_list_plugin_info->result_items.search_result_items.retrieval_state = PLUGIN_SEARCH_RETRIEVAL_STATE_PROGRESS;

                                retrieval_request_param.retrieval_index = retrieval_index;
                                retrieval_request_param.num_elems = *num_results;

                                /* Now lets call plugin for retrieval */
                                plugin_status = l_list_plugin_info->plugin_class->xRetrieveResultsAsyncInterface( l_list_plugin_info->plugin_search_handle,
                                                                                                                  retrieval_request_param,
                                                                                                                  GSA_PLUGINMGR_RetrieveResultsNotify_CB,
                                                                                                                  (GSA_PLUGIN_USER_CTX)retrieve_res_user_ctx_sysutil_handle);
                                status = GSA_PLUGINMGR_INT_ConvertPluginStatusToGSAStatus( plugin_status );
                                if(GSA_STATUS_OK != status)
                                {
                                    /* Free the allocated memory while error */
                                    GSA_PORT_free(l_retrieval_user_cntx);

                                    /* Make plugin retrieval state also as failure */
                                    l_list_plugin_info->result_items.search_result_items.retrieval_state = PLUGIN_SEARCH_RETRIEVAL_STATE_FAILED;
                                }

                                /* After initiating retrieval request, keep the plugin count (irrespective of success or failure) */
                                l_pluginmgr_instance->retrieval_info.retrieval_num_plugins++;
                            }
                            else
                            {
                                GSA_PORT_free(l_retrieval_user_cntx);
                            }

                        }
                    }
                }
                else
                {
                    status = GSA_STATUS_FAILED;
                    GSA_DBG_ERROR(("retrieval behaviour is not matching with retrieve function Plugin_id = %d", list_id));
                }
            }
        }
    }
    if( GSA_STATUS_OK != status )
    {
        GSA_DBG_INFO(("Retrieve failed. Status = %d", status ));
        status = GSA_STATUS_FAILED;
    }

    GSA_DBG_EXIT(status);
    return status;
}
/*******************************************************************************
*
*  Function Name : GSA_PLUGINMGR_ExpandResultsFromPlugin
*  Description   :
*
*  Parameters    :
*  Changes       : none
*  Returns       : GSA_BASIC_STATUS
*
******************************************************************************/
GSA_BASIC_STATUS GSA_PLUGINMGR_ExpandResultsFromPlugin ( __IN__ GSA_PLUGINMGR_INSTANCE pluginmgr_handle,
                                                         __IN__ GSA_GROUP_ID CollapseID,
                                                         __IN__ GSA_SEARCH_SOURCE source,
                                                         __IN__ GSA_USER_COOKIE user_ctx,
                                                         const __OUT__ GSA_RESULT_SYSTEM_DLIST *expanded_list )

{
    GSA_BASIC_STATUS ret = GSA_STATUS_OK;
    GSA_PLUGINMGR_SEARCH_INSTANCE   *l_pluginmgr_instance = NULL;
    GSA_PLUGIN_STATUS               plugin_status = GSA_PLUGIN_STATUS_OK;
    uint8_t                         plugin_index = 0U;
    GSA_PLUGINMGR_PLUGIN_INFO       *p_plugin_info = NULL;

    GSA_DBG_ENTER(("GSA_PLUGINMGR_ExpandResultsFromPlugin"));

    GSA_DBG_INFO(("pluginmgr_handle = 0X%X",pluginmgr_handle));

    user_ctx = user_ctx; /* PC Lint */


    l_pluginmgr_instance =
                 (GSA_PLUGINMGR_SEARCH_INSTANCE *)
                     GSA_PLUGINMGR_INT_DecodeUniqueHandle(pluginmgr_handle);

    if(     (!l_pluginmgr_instance)||
            (!expanded_list)||
            (!CollapseID)||
            (!source)               )
    {
        GSA_DBG_ERROR(("Invalid param.."));
        ret = GSA_STATUS_INVALID_PARAM;
    }
    else
    {
        /*Check for the supported source in all the plugins*/
        for(plugin_index=0U; plugin_index < GSA_MAX_NUM_OF_PLUGINS;plugin_index++)
        {
            if( (l_pluginmgr_instance->plugin_info[plugin_index].search_sources)&
                source)
            {
                GSA_DBG_INFO(("Got the pluygin with source %d index = %d",
                                                           source,plugin_index));
                ret = GSA_STATUS_OK;
                break; /*break for for not from while*/
            }
        }

        if(plugin_index >= GSA_MAX_NUM_OF_PLUGINS)
        {
            GSA_DBG_ERROR(("No matching plugin for the source %d",source));
            ret = GSA_STATUS_FAILED;
        }
        else
        {
            p_plugin_info = &l_pluginmgr_instance->plugin_info[plugin_index];
            if(GSA_ALLOCATED != p_plugin_info->availability)
            {
                GSA_DBG_ERROR(("The selected plyugin is not in GSA_ALLOCATED state"));
                ret = GSA_STATUS_ILLEGAL_OPERATION;
            }
            else if(NULL == p_plugin_info->plugin_class->xExpandResultsInterface)
            {
                GSA_DBG_ERROR(("The plugin function for Expansion is NULL"));
                ret = GSA_STATUS_INVALID_PARAM;
            }
            else
            {
                /*If all are fine, Call the plugin function for expanding the results*/


                plugin_status = p_plugin_info ->plugin_class->xExpandResultsInterface(
                                                p_plugin_info->plugin_search_handle,
                                                                         CollapseID,
                                                                             source,
                                             (GSA_RESULT_SYSTEM_DLIST *)expanded_list );
                if(GSA_PLUGIN_STATUS_OK != plugin_status)
                {
                    GSA_DBG_ERROR(("Plugin falied for expaning the result"));
                    ret = GSA_STATUS_FAILED;
                }
            }
        }
    }
    GSA_DBG_EXIT((ret));
    return ret;
}

/*******************************************************************************
*
*  Function Name : GSA_PLUGINMGR_NotifySearchResults
*  Description   : GSA event handler function for calculating the total results
*                  from any plugin and notifying to sessmgr.
*
*  Parameters[in] : search_status, *pluginmgr_instance, plugin_index, plugin_num_results
*  Returns       : none
*
******************************************************************************/
static void GSA_PLUGINMGR_NotifySearchResults ( GSA_SEARCH_RESPONSE    search_response,
                                                       GSA_PLUGINMGR_SEARCH_INSTANCE *pluginmgr_instance,
                                                       uint32_t    plugin_index,
                                                       uint32_t    plugin_num_results)
{

    GSA_PLUGINMGR_PLUGIN_INFO     *l_reporting_plugin = NULL;
    GSA_PLUGINMGR_INSTANCE        pluginmgr_unique_handle;
    uint32_t count_increase = 0U;


    GSA_DBG_ENTER(("GSA_PLUGINMGR_NotifySearchResults"));

    l_reporting_plugin = &(pluginmgr_instance->plugin_info[plugin_index]);

    /* Update the result count for this plugin */
    if( l_reporting_plugin->result_count <= plugin_num_results )
    {/* Should not report less than whatever previously reported */
        count_increase = plugin_num_results - l_reporting_plugin->result_count;
        l_reporting_plugin->result_count = plugin_num_results;
        GSA_DBG_INFO(("plugin_num_results = %d result count = %d", plugin_num_results, l_reporting_plugin->result_count));
    }
    else
    {
        count_increase = 0U;
        GSA_DBG_ERROR(("Weird reporting pattern detected. Reporting total result count less than previous value!!! PLugin handling source = 0x%X", l_reporting_plugin->search_sources));
    }

    /* Update the total search result count */
    pluginmgr_instance->search_state.result_count = pluginmgr_instance->search_state.result_count + count_increase;

    /* Get the unique handle that was given to Session manager */
    pluginmgr_unique_handle = GSA_PLUGINMGR_INT_GetUniqueHandleFromRealHandle(pluginmgr_instance);

    /* Notify the Session manager */
    (void)pluginmgr_instance->callbacks.search_notify_cb( pluginmgr_unique_handle,
                                                      search_response,
                                                      pluginmgr_instance->search_state.result_count,
                                                      GSA_PARAMETER_BAG_INVALID,
                                                      pluginmgr_instance->user_cntx.search_user_cntxt );

    GSA_DBG_EXIT(0);
    return;


}


static void GSA_PLUGINMGR_SearchStatusNotify_Handler ( GSA_INT_WORKER_THREAD_PAYLOAD_TYPE payload_type,
                                                       void* pHandler_param)
{
    GSA_PLUGINMGR_SEARCH_STATUS_CB_NOTIFY_PAYLOAD *search_cb_notify_payload = (GSA_PLUGINMGR_SEARCH_STATUS_CB_NOTIFY_PAYLOAD *)pHandler_param;
    GSA_PLUGINMGR_SEARCH_CB_USER_CNTX *l_search_user_cntx = NULL;
    GSA_PLUGINMGR_SEARCH_INSTANCE *l_pluginmgr_instance = NULL;
    GSA_PLUGINMGR_PLUGIN_INFO *l_reporting_plugin_info = NULL;
    GSA_SEARCH_RESPONSE client_search_response = {GSA_SEARCH_STATUS_UNDEF, GSA_ERROR_SOURCE_UNDEF, GSA_ERROR_ID_UNDEF, SYSTEMSTRING_NULL_HANDLE};

    SYSTEM_STATUS util_status = SYSTEMUTIL_STATUS_FAILED;

    GSA_DBG_ENTER(("GSA_PLUGINMGR_SearchStatusNotify_Handler"));

    if (NULL != search_cb_notify_payload)
    {
        util_status = SYSTEMUTIL_HDL_GetObject(search_cb_notify_payload->user_cntx, (void **) &l_search_user_cntx);

        if( (SYSTEMUTIL_STATUS_OK == util_status) && (NULL != l_search_user_cntx) )
        {
            l_pluginmgr_instance = l_search_user_cntx->pluginmgr_instance;
            if( (NULL != l_pluginmgr_instance) &&
                (GSA_MAX_NUM_OF_PLUGINS > l_search_user_cntx->plugin_index ) )
            {
                if((GSA_ALLOCATED == l_pluginmgr_instance->plugin_info[l_search_user_cntx->plugin_index].availability) &&
                   ((PLUGIN_SEARCH_STATE_RUNNING == l_pluginmgr_instance->plugin_info[l_search_user_cntx->plugin_index].state) ||
                   (PLUGIN_SEARCH_STATE_UNKNOWN_SIZE == l_pluginmgr_instance->plugin_info[l_search_user_cntx->plugin_index].state)))
                {/* Play safe */

                    l_reporting_plugin_info = &(l_pluginmgr_instance->plugin_info[l_search_user_cntx->plugin_index]);   /* For the sake of readability */

                    /* Lets set the state of this plugin according to the status reported */
                    switch(search_cb_notify_payload->search_response.search_status)
                    {
                        case GSA_PLUGIN_SEARCH_STATUS_PARTIAL:
                        case GSA_PLUGIN_SEARCH_STATUS_INITIATED:
                        {
                            /* No need to do anything here, state is already marked RUNNING */
                            break;
                        }
                        case GSA_PLUGIN_SEARCH_STATUS_COMPLETED:
                        {
                            l_reporting_plugin_info->state = PLUGIN_SEARCH_STATE_COMPLETE;
                            l_pluginmgr_instance->num_running_plugins--;
                            break;
                        }
                        case GSA_PLUGIN_SEARCH_STATUS_INTERRUPTED:
                        {
                            l_reporting_plugin_info->state = PLUGIN_SEARCH_STATE_INTERRUPTED;
                            l_pluginmgr_instance->num_running_plugins--;
                            break;
                        }
                        case GSA_PLUGIN_SEARCH_STATUS_FAILED:
                        {
                            l_reporting_plugin_info->state = PLUGIN_SEARCH_STATE_FAILED;
                            l_pluginmgr_instance->num_running_plugins--;
                            break;
                        }
                        case GSA_PLUGIN_SEARCH_STATUS_UNKNOWN:
                        {
                            l_reporting_plugin_info->state = PLUGIN_SEARCH_STATE_UNKNOWN_SIZE;
    /*                      The plugin later may reply with COMPLETE status
                            Please Note: Not mandatory for plugin to reply COMPLETE
    */
                            break;
                        }
                        default:
                        {
                            /* I am marking this as failed and hence am blocking him from sending
                               anymore messages to me. He is a Spammer! */
                            l_reporting_plugin_info->state = PLUGIN_SEARCH_STATE_FAILED;
                            l_pluginmgr_instance->num_running_plugins--;
                            GSA_DBG_ERROR(("Unexpected message sent by plugin searching source = 0x%X. Blocked it.", l_reporting_plugin_info->search_sources ));
                            break;
                        }
                    }
                    GSA_DBG_INFO(("PluginState = %d \n num_results = %d", l_reporting_plugin_info->state , search_cb_notify_payload->plugin_num_results));
                    GSA_DBG_INFO(("num_running_plugins = %d", l_pluginmgr_instance->num_running_plugins));

                    /* Decide upon the search status that has to be sent to the client */
                    client_search_response.search_status = GSA_PLUGINMGR_INT_GenerateClientSearchStatus (l_pluginmgr_instance);

                    client_search_response.search_error_source = search_cb_notify_payload->search_response.search_error_source;
                    client_search_response.search_error_id = search_cb_notify_payload->search_response.search_error_id;
                    client_search_response.search_error_description = search_cb_notify_payload->search_response.search_error_description;

                    GSA_PLUGINMGR_NotifySearchResults(client_search_response,
                                                        l_pluginmgr_instance,
                                                        l_search_user_cntx->plugin_index,
                                                        search_cb_notify_payload->plugin_num_results);

                }
            }

            /* Dont delete USER_CNTX of plugin which gives UNKNOWN, It may reply later*/
            if ((GSA_PLUGIN_SEARCH_STATUS_PARTIAL != search_cb_notify_payload->search_response.search_status) &&
                (GSA_PLUGIN_SEARCH_STATUS_INITIATED != search_cb_notify_payload->search_response.search_status) &&
                (GSA_PLUGIN_SEARCH_STATUS_UNKNOWN != search_cb_notify_payload->search_response.search_status))
            {
                GSA_DBG_INFO(("Going to destroy the user context = 0x%x",search_cb_notify_payload->user_cntx));

                /* Destroy the systemutil handle */
                if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HDL_Destroy(search_cb_notify_payload->user_cntx))
                {
                    GSA_DBG_ERROR(("SYSTEMUTIL_HDL_Destroy failed"));
                }

                if(NULL != l_pluginmgr_instance)
                {
                    if(NULL != l_pluginmgr_instance->plugin_info[l_search_user_cntx->plugin_index].start_context_handle)
                    {
                        GSA_PORT_free(l_pluginmgr_instance->plugin_info[l_search_user_cntx->plugin_index].start_context_handle);
                        l_pluginmgr_instance->plugin_info[l_search_user_cntx->plugin_index].start_context_handle = NULL;
                        l_pluginmgr_instance->plugin_info[l_search_user_cntx->plugin_index].start_search_user_cntxt = NULL;
                    }
                }

                GSA_PORT_free(l_search_user_cntx);
            }
        }
        GSA_PORT_free(search_cb_notify_payload);
        search_cb_notify_payload = NULL;
    }

    GSA_DBG_EXIT(0);
    return;

}

/* Callback functions should go here */

/****************************************************************************
*
*  Function Name : GSA_PLUGINMGR_SearchStatusNotify_CB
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
static GSA_PLUGIN_STATUS GSA_PLUGINMGR_SearchStatusNotify_CB ( GSA_PLUGIN_SEARCH_HANDLE search_handle,
                                                               GSA_PLUGIN_SEARCH_RESPONSE *search_response,
                                                               uint32_t num_results,
                                                               GSA_PLUGIN_USER_CTX user_cntx )
{
    GSA_BASIC_STATUS status = GSA_STATUS_INVALID_PARAM;         /* Will plugin look @status? */
    GSA_PLUGIN_STATUS ret = GSA_PLUGIN_STATUS_INVALID_PARAM;
    GSA_INT_WORKER_THREAD_PAYLOAD worker_thrd_payload;          /* To serialize the calls, all the calls are routed through GSA_TASK */
    GSA_PLUGINMGR_SEARCH_STATUS_CB_NOTIFY_PAYLOAD    *search_cb_notify_payload = NULL;

    GSA_DBG_ENTER(("GSA_PLUGINMGR_SearchStatusNotify_CB"));
    GSA_DBG_INFO(("[Input] Plgin_search_handle = 0x%X\n [Input]SearchStatus = %d [Input]num_results [%d]",
                                search_handle, search_response->search_status, num_results));

    search_handle = search_handle; /* PC Lint */


    /* Don't update any shared global varibles here. Post to GSA_Task for serialization */
    /* Search result count yet to be updated. Mind it */
    search_cb_notify_payload = (GSA_PLUGINMGR_SEARCH_STATUS_CB_NOTIFY_PAYLOAD *)
                                    GSA_PORT_malloc(sizeof(GSA_PLUGINMGR_SEARCH_STATUS_CB_NOTIFY_PAYLOAD));
    if( NULL != search_cb_notify_payload )
    {
        search_cb_notify_payload->user_cntx           = user_cntx;
        search_cb_notify_payload->plugin_num_results  = num_results;

        if(NULL != search_response)
        {
            search_cb_notify_payload->search_response.search_status = search_response->search_status;
            search_cb_notify_payload->search_response.search_error_source = search_response->search_error_source;
            search_cb_notify_payload->search_response.search_error_id = search_response->search_error_id;
            search_cb_notify_payload->search_response.search_error_description = search_response->search_error_description;
        }

        /* Prepare the WorkLoad for WorkerThread */
        worker_thrd_payload.handler        = GSA_PLUGINMGR_SearchStatusNotify_Handler;
        worker_thrd_payload.pHandler_param = search_cb_notify_payload;
        worker_thrd_payload.type           = GSA_INT_WORKER_THREAD_PAYLOAD_TYPE_PMGR_NOTIFY_RESULTS;

        status = GSA_TASK_PostNewWork( &worker_thrd_payload );

        /* Returning appropriate status */
        if(GSA_STATUS_OK == status)
        {
            ret = GSA_PLUGIN_STATUS_OK;
        }
        else
        {
            if(NULL != search_cb_notify_payload->search_response.search_error_description)
            {
                SYSTEMSTRING_Destroy(search_cb_notify_payload->search_response.search_error_description);
            }
            /*Free memory allocated for pHandler_param. */
            GSA_PORT_free(search_cb_notify_payload);
            ret = GSA_PLUGIN_STATUS_NOT_OK;
        }
    }
    else
    {
        GSA_DBG_ERROR(("search_cb_notify_payload is NULL." ));
    }

    GSA_DBG_EXIT(ret);
    return ret;
}




/* Internal utility function go here */

/****************************************************************************
*
*  Function Name : GSA_PLUGINMGR_INT_CreateUniqueHandle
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
static GSA_BASIC_STATUS GSA_PLUGINMGR_INT_CreateUniqueHandle ( __IN__ void      *real_handle,
                                                               __OUT__ uint32_t *unique_handle )
{
    static uint8_t first_call = TRUE;   /* Don't want to be dependent on GSA_FREE = 0 */
    static uint32_t unique_num = 0U;     /* Well, practically */
    uint32_t l_index;
    GSA_BASIC_STATUS status = GSA_STATUS_OUT_OF_RESOURCE;

    GSA_DBG_ENTER(("GSA_PLUGINMGR_INT_CreateUniqueHandle"));

    if( TRUE == first_call )
    {/* Its the first call, lets initialize */
        for( l_index = 0U; l_index < GSA_PLUGINMGR_MAX_UNIQUE_HANDLES; l_index++ )
        {
            f_gsa_pluginmgr_handle_list[l_index].state       = GSA_FREE;
            f_gsa_pluginmgr_handle_list[l_index].real_handle = (void*)NULL;
        }
        first_call = FALSE;
    }

    if( (NULL != unique_handle) &&
        (NULL != real_handle) )
    {
        for(l_index = 0U; l_index < GSA_PLUGINMGR_MAX_UNIQUE_HANDLES; l_index++)
        {
            if( GSA_FREE == f_gsa_pluginmgr_handle_list[l_index].state )
            {
                status = GSA_STATUS_OK;
                unique_num++;

                *unique_handle = (((unique_num<<8)&0xFFFFFF00U) | (l_index & 0x000000FFU));

                f_gsa_pluginmgr_handle_list[l_index].state         = GSA_ALLOCATED;
                f_gsa_pluginmgr_handle_list[l_index].real_handle   = real_handle;
                f_gsa_pluginmgr_handle_list[l_index].unique_handle = *unique_handle;
                break;
            }
        }
    }
    else
    {
        status = GSA_STATUS_INVALID_PARAM;
    }
    GSA_DBG_EXIT(status);
    return status;
}

/****************************************************************************
*
*  Function Name : GSA_PLUGINMGR_INT_DecodeUniqueHandle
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
static void* GSA_PLUGINMGR_INT_DecodeUniqueHandle ( __IN__ uint32_t unique_handle )
{
    uint32_t l_index;
    void *ret_handle = NULL;

    GSA_DBG_ENTER(("GSA_PLUGINMGR_INT_DecodeUniqueHandle"));

    l_index = unique_handle & 0x000000FFU;     /* Lot of unnecessary zeroes? To stress the bit positions */

    if(l_index < GSA_PLUGINMGR_MAX_UNIQUE_HANDLES)
    {/* Bound checking */
        if( (f_gsa_pluginmgr_handle_list[l_index].state == GSA_ALLOCATED) &&
            (f_gsa_pluginmgr_handle_list[l_index].unique_handle == unique_handle) )
        {
            ret_handle = f_gsa_pluginmgr_handle_list[l_index].real_handle;
        }
        else
        {

            GSA_DBG_ERROR(("Can't decode handle. MSG:: %s",
                      ( GSA_ALLOCATED == f_gsa_pluginmgr_handle_list[l_index].state ) ? "Id verify mismatch":"Unallocated handle or freed handle" ));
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
*  Function Name : GSA_PLUGINMGR_INT_DestroyUniqueHandle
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
static GSA_BASIC_STATUS GSA_PLUGINMGR_INT_DestroyUniqueHandle ( __IN__ uint32_t unique_handle )
{
    uint32_t l_index = 0U;
    GSA_BASIC_STATUS status = GSA_STATUS_INVALID_PARAM;

    GSA_DBG_ENTER(("GSA_PLUGINMGR_INT_DestroyUniqueHandle"));

    l_index = unique_handle & 0x000000FFU;     /* Lot of unnecessary zeroes? To stress the bit positions */

    if(l_index < GSA_PLUGINMGR_MAX_UNIQUE_HANDLES)
    {/* Bound checking */
        if( GSA_ALLOCATED == f_gsa_pluginmgr_handle_list[l_index].state )
        {
            status = GSA_STATUS_OK;
            f_gsa_pluginmgr_handle_list[l_index].state         = GSA_FREE;
            f_gsa_pluginmgr_handle_list[l_index].unique_handle = GSA_INVALID_HANDLE;
            f_gsa_pluginmgr_handle_list[l_index].real_handle   = GSA_INVALID_HANDLE;
        }
    }

    GSA_DBG_EXIT(status);
    return status;
}

/****************************************************************************
*
*  Function Name : GSA_PLUGINMGR_INT_DestroyUniqueHandle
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
static uint32_t GSA_PLUGINMGR_INT_GetUniqueHandleFromRealHandle ( __IN__ const void *real_handle )
{
    uint32_t l_index = 0U;
    uint32_t unique_handle = GSA_INVALID_HANDLE;

    for( l_index = 0U; l_index < GSA_PLUGINMGR_MAX_UNIQUE_HANDLES; l_index++ )
    {
        if( (GSA_ALLOCATED == f_gsa_pluginmgr_handle_list[l_index].state) &&
            ( real_handle  == f_gsa_pluginmgr_handle_list[l_index].real_handle ) )
        {
            unique_handle = f_gsa_pluginmgr_handle_list[l_index].unique_handle;
            break;
        }
    }
    return unique_handle;
}


/****************************************************************************
*
*  Function Name : GSA_PLUGINMGR_INT_DestroyUniqueHandle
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
int print_all_plugins_state( const GSA_PLUGINMGR_PLUGIN_INFO *plugin_info,
                             uint32_t num_plugins )
{
    uint32_t l_index;
    GSA_DBG_ENTER(("print_all_plugins_state"));

    plugin_info = plugin_info; /* PC Lint */

    for(l_index= 0U; l_index < num_plugins; l_index++)
    {
        if(GSA_ALLOCATED == plugin_info[l_index].availability)
        {
            GSA_DBG_INFO(("Plugin_num - %d  availability = %d   Source = 0x%X  PluginState = %d", l_index,
                                                                                          plugin_info[l_index].availability,
                                                                                          plugin_info[l_index].search_sources,
                                                                                          plugin_info[l_index].state ));
        }
    }
    GSA_DBG_INFO(("Exit"));

    GSA_DBG_EXIT(0);
    return 0;
}


/****************************************************************************
*
*  Function Name : GSA_PLUGINMGR_INT_AddPluginToSelectionList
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
static GSA_BASIC_STATUS GSA_PLUGINMGR_INT_AddPluginToSelectionList( GSA_PLUGIN_CLASS *pPlugin_class,
                                                                    GSA_SEARCH_SOURCE search_source,
                                                                    GSA_PLUGINMGR_PLUGIN_INFO *plugin_list,
                                                                    uint32_t num_plugin_info_elems,
                                                                    GSA_PLUGIN_HANDLE gsa_plugin_handle)
{
    GSA_BASIC_STATUS status = GSA_STATUS_OUT_OF_RESOURCE;
    uint32_t l_index;

    GSA_DBG_ENTER(("GSA_PLUGINMGR_INT_AddPluginToSelectionList"));

    for( l_index = 0U; l_index < num_plugin_info_elems; l_index++ )
    {/* Try to an empty slot in the list where this plugin can be put */
        if( GSA_FREE == plugin_list[l_index].availability )
        {
            status = GSA_STATUS_OK;

            plugin_list[l_index].availability   = GSA_ALLOCATED;
            plugin_list[l_index].search_sources = search_source;
            plugin_list[l_index].plugin_class   = pPlugin_class;
            plugin_list[l_index].state          = PLUGIN_SEARCH_STATE_INACTIVE;
            plugin_list[l_index].result_count   = 0U;
            plugin_list[l_index].plugin_search_handle = GSA_INVALID_HANDLE;
            /*CQ1255534 : Plugin handle not properly added to the list if more than 1
            plugin is registered.*/
            plugin_list[l_index].plugin_register_handle = gsa_plugin_handle;
            plugin_list[l_index].result_items.search_result_items.retrieval_state   = PLUGIN_SEARCH_RETRIEVAL_STATE_INIT;
            break;
        }
    }
    return status;
}
/****************************************************************************
*
*  Function Name : GSA_PLUGINMGR_INT_UpdatePluginListWithAggregationEnabled
*
******************************************************************************/
    /*!
    *  \brief : This function makes a plugin list just by changing the index of the list and this is called when
                a single plugin cannot satisfy the search source completely.
    *
    *
    *  \param[in/out]       : source_info (plugin list got after validation)
*  \param[in]           : plugin_search_source
*  \param[in]           : num_precedence_index
*  \param[in]           : num_plugin_validated
*  \param[in]           : gsa_precedence_info
*  \param[out]          : plugin_selection_list
*  \return status       : void
*
******************************************************************************/

static void GSA_PLUGINMGR_INT_UpdatePluginListWithAggregationEnabled(GSA_PLUGIN_SHORT_LISTED_INFO * source_info,
                                                                                 GSA_PLUGINMGR_PLUGIN_SELECTION_LIST *plugin_selection_list,
                                                                                 GSA_SEARCH_SOURCE plugin_search_source,
                                                                                 uint32_t num_precedence_index,
                                                                                 uint32_t num_plugin_validated,
                                                                                 const GSA_PLUGINMGR_PRECEDENCE_INFO * gsa_precedence_info)
{
    uint32_t source_flag_index = 0U;
    uint32_t plugin_index = 0U;

    GSA_DBG_ENTER(("GSA_PLUGINMGR_INT_UpdatePluginListWithAggregationEnabled"));
    GSA_DBG_INFO(("The num plugin validated is %x and the plugin search source is %x for precedence %x",num_plugin_validated,
                                                                                                        plugin_search_source,
                                                                                                        num_precedence_index));
    /* Where GSA only has a single precedence & no sub precedence is set*/
    if((0 == num_precedence_index) && (0 == gsa_precedence_info[num_precedence_index].num_sub_precedences))
    {
        for ( plugin_index = 0U; (plugin_index < num_plugin_validated); plugin_index++ )
        {
            plugin_selection_list->plugin_list_indices[plugin_selection_list->num_plugins_selected] = plugin_index;
            plugin_selection_list->num_plugins_selected++;
        }
        GSA_DBG_INFO(("GSA only has a single precedence & no sub precedence is set"));
    }
    /* Where multiple levels of precedence is specified, but falling back to default condition when none of the higher level precedence is satisfied */
    else if((0 != num_precedence_index) && (0 == gsa_precedence_info[num_precedence_index].num_sub_precedences))
    {
        for ( plugin_index = 0U; (plugin_index < num_plugin_validated) && (plugin_selection_list->num_plugins_selected < num_plugin_validated); plugin_index++ )
        {
            GSA_DBG_INFO(("The plugin source is %x ",source_info[plugin_index].plugin_search_sources));
            source_info[plugin_index].plugin_search_sources = (source_info[plugin_index].plugin_search_sources & plugin_search_source);
            if(GSA_SEARCH_SOURCE_INVALID != source_info[plugin_index].plugin_search_sources)
            {
                plugin_selection_list->plugin_list_indices[plugin_selection_list->num_plugins_selected] = plugin_index;
                plugin_selection_list->num_plugins_selected++;

                GSA_DBG_INFO((" Plugin satisfies the requested source"));

                plugin_search_source = plugin_search_source & (~source_info[plugin_index].plugin_search_sources);
                if(0U == plugin_search_source)
                {
                    /*To break from the loop*/
                    plugin_index = num_plugin_validated;
                }
            }
        }
    }
    /*Where source distribution to plugins as per the precedence rule configured */
    else
    {
        for( source_flag_index = 0U; source_flag_index < gsa_precedence_info[num_precedence_index].num_sub_precedences; source_flag_index++ )
        {
            for ( plugin_index = 0U; (plugin_index < num_plugin_validated) && (plugin_selection_list->num_plugins_selected < num_plugin_validated); plugin_index++ )
            {
                GSA_DBG_INFO(("The plugin source is %x ",source_info[plugin_index].plugin_search_sources));
                GSA_DBG_INFO(("The plugin source flag is %x & source flag set in config is %x",source_info[plugin_index].plugin_class->plugin_capability.source_flags,
                                                                                               gsa_precedence_info[num_precedence_index].source_flag_level[source_flag_index]));

                if( (source_info[plugin_index].plugin_search_sources == (source_info[plugin_index].plugin_search_sources & plugin_search_source)) &&
                    (0!=(source_info[plugin_index].plugin_class->plugin_capability.source_flags & gsa_precedence_info[num_precedence_index].source_flag_level[source_flag_index])))
                {
                    source_info[plugin_index].plugin_search_sources = source_info[plugin_index].plugin_search_sources & plugin_search_source;
                    if(GSA_SEARCH_SOURCE_INVALID != source_info[plugin_index].plugin_search_sources)
                    {
                        plugin_selection_list->plugin_list_indices[plugin_selection_list->num_plugins_selected] = plugin_index;
                        plugin_selection_list->num_plugins_selected++;

                        GSA_DBG_INFO((" Plugin satisfies the requested source"));
                        plugin_search_source = plugin_search_source & (~source_info[plugin_index].plugin_search_sources);

                        if(0U == plugin_search_source)
                        {
                            /* Either Search source is exhausted or num plugins selected already equal to num plugin validated */
                            /* so just break out of  the loop */
                            plugin_index = num_plugin_validated;
                            source_flag_index = gsa_precedence_info[num_precedence_index].num_sub_precedences;
                        }
                    }
                }
            }
        }
    }
}

/********************************************************************************************************************************
*
*  Function Name : GSA_PLUGINMGR_INT_UpdatePluginListWithAggregationDisabled
*
********************************************************************************************************************************/
/*!
*  \brief : This function makes a plugin list just by changing the index of the list and this is called only when
            a single plugin can satisfy the complete search source.
*
*
*  \param[in]       : source_info (plugin list got after validation)
*  \param[in]       : plugin_search_source
*  \param[in]       : num_precedence_index
*  \param[in]       : num_plugin_validated
*  \param[in]       : gsa_precedence_info
*  \param[out]      : plugin_selection_list
*  \return status   : void
*
********************************************************************************************************************************/

static void GSA_PLUGINMGR_INT_UpdatePluginListWithAggregationDisabled(const GSA_PLUGIN_SHORT_LISTED_INFO * source_info,
                                                                                  GSA_PLUGINMGR_PLUGIN_SELECTION_LIST *plugin_selection_list,
                                                                                  GSA_SEARCH_SOURCE plugin_search_source,
                                                                                  uint32_t num_precedence_index,
                                                                                  uint32_t num_plugin_validated,
                                                                                  const GSA_PLUGINMGR_PRECEDENCE_INFO * gsa_precedence_info)
{
    uint32_t source_flag_index = 0U;
    uint32_t plugin_index = 0U;


    GSA_DBG_ENTER(("GSA_PLUGINMGR_INT_UpdatePluginListWithAggregationDisabled"));
    GSA_DBG_INFO(("The num plugin validated is %x and the plugin search source is %x for precedence %x",num_plugin_validated,
                                                                                                        plugin_search_source,
                                                                                                        num_precedence_index));

    /* Where GSA aggregation is disabled so to find a single plugin to provide an aggregated set of search results */
    for( source_flag_index = 0U; source_flag_index < gsa_precedence_info[num_precedence_index].num_sub_precedences; source_flag_index++ )
    {
        for ( plugin_index = 0U; (plugin_index < num_plugin_validated) && (plugin_selection_list->num_plugins_selected < num_plugin_validated); plugin_index++ )
        {
            GSA_DBG_INFO(("The plugin source is %x ",source_info[plugin_index].plugin_search_sources));
            GSA_DBG_INFO(("The plugin source flag is %x & source flag set in config is %x",source_info[plugin_index].plugin_class->plugin_capability.source_flags,
                                                                                           gsa_precedence_info[num_precedence_index].source_flag_level[source_flag_index]));

            if((source_info[plugin_index].plugin_search_sources == plugin_search_source) &&
                (0!=(source_info[plugin_index].plugin_class->plugin_capability.source_flags & gsa_precedence_info[num_precedence_index].source_flag_level[source_flag_index])))
            {
                plugin_selection_list->plugin_list_indices[plugin_selection_list->num_plugins_selected] = plugin_index;
                plugin_selection_list->num_plugins_selected++;
                GSA_DBG_INFO(("Plugin supporting the complete search source found !!!"));
                source_flag_index = gsa_precedence_info[num_precedence_index].num_sub_precedences;
                break;
            }
        }
    }
}

static GSA_BASIC_STATUS GSA_PLUGINMGR_INT_UpdatePluginList(GSA_PLUGIN_SHORT_LISTED_INFO * update_info,
                                                           GSA_SEARCH_SOURCE search_sources,
                                                           uint32_t num_plugin_validated,
                                                           GSA_PLUGINMGR_PLUGIN_SELECTION_LIST * plugin_selection_list)
{
    GSA_BASIC_STATUS status = GSA_STATUS_NOT_OK;
    uint32_t l_index = 0U;
    uint32_t gsa_num_precedences = 0U;
    GSA_PLUGINMGR_PRECEDENCE_INFO gsa_precedence_info[GSA_MAX_NUM_PRECEDENCE];

    GSA_DBG_ENTER(("GSA_PLUGINMGR_INT_UpdatePluginList"));

    status = GSA_GetPrecedenceInfo(&gsa_num_precedences , gsa_precedence_info );
    if(GSA_STATUS_OK == status)
    {

        for( l_index = 0U; l_index < gsa_num_precedences; l_index++ )
        {
            if(false == gsa_precedence_info[l_index].gsa_aggregation_enabled)
            {
                GSA_PLUGINMGR_INT_UpdatePluginListWithAggregationDisabled( update_info,
                                                                           plugin_selection_list,
                                                                                   search_sources,
                                                                                   l_index,
                                                                                   num_plugin_validated,
                                                                                   gsa_precedence_info);
                /*If the complete request is satisfied by any one plugin, no further precedences
                need to be checked */
                if(0U != plugin_selection_list->num_plugins_selected)
                {
                    break;
                }
            }
            else
            {
                GSA_DBG_INFO(("GSA_aggregation flag set true"));

                GSA_PLUGINMGR_INT_UpdatePluginListWithAggregationEnabled( update_info,
                                                                          plugin_selection_list,
                                                                                  search_sources,
                                                                                  l_index,
                                                                                  num_plugin_validated,
                                                                                  gsa_precedence_info);
            }
        }
        /*If none of the plugins registered are selected as the plugins couldn't satisfy the requested
        search source even partially*/
        if(0U == plugin_selection_list->num_plugins_selected)
        {
            status = GSA_STATUS_NOT_OK;
        }
    }

    return status;
}

/****************************************************************************
*
*  Function Name : GSA_PLUGINMGR_INT_ValidateMatchingPlugIns
*
******************************************************************************/
/*!
*  \brief       This function identifies the matching pluin's and validates the
*                   plugin's
*
*
*  \param[in]   criteria_handle - param bag handle
*  \param[in]   search_sources - source mack set
*  \param[in]   search_type - search type
*  \param[out]  update_info - plug information gets updated
*  \param[out]  num_of_plugin_validated - number of validated plugin's
*
*  \return  None
*
******************************************************************************/
/* This function looks at the conditions and makes decision on which plugins to use.
   This implementation leaves a little bit of scope for later improvemnt because
   I Respect Donald Knuth and strongly believe that
   "Premature optimization is the root of all evil" */

   /*MSCQ1151779-Implement WP1844.2*/

static void GSA_PLUGINMGR_INT_ValidateMatchingPlugIns(
                                                      GSA_PARAMETER_BAG criteria_handle,
                                                      GSA_SEARCH_SOURCE search_sources,
                                                      GSA_PLUGINMGR_SEARCH_TYPE search_type,
                                                      GSA_PLUGIN_SHORT_LISTED_INFO *update_info,
                                                      uint32_t *num_of_plugin_validated)
{
    uint32_t                            l_index = 0U;
    uint32_t                            list_index = 0U;
    GSA_BASIC_STATUS                    source_target_list_status = GSA_STATUS_NOT_OK;
    GSA_SEARCH_TARGET_MASK              plugin_target_type = 0U;
    GSA_SEARCH_SOURCE_TARGET_LIST       source_target_list = {0U, NULL};
    GSA_SEARCH_SOURCE                   plugin_search_source = 0U;
    GSA_PLUGIN_STATUS                   plugin_status = GSA_PLUGIN_STATUS_UNDEF;
    GSA_VALIDATION_TYPE                 validation_type = GSA_VALIDATION_TYPE_UNDEF;
    GSA_SEARCH_SOURCE                   source_supported_bits = 0U;
    GSA_PLUGIN_HANDLE                   gsa_plugin_handle = 0U;
    uint32_t                            num_plugin_validated = 0U;

    GSA_DBG_ENTER(("GSA_PLUGINMGR_INT_ValidateMatchingPlugIns"));

    validation_type = (GSA_PLUGINMGR_SEARCH_TYPE_SEARCH == search_type)?
                        GSA_VALIDATION_TYPE_SEARCH:
                        GSA_VALIDATION_TYPE_AUTOCOMPLETE;

    source_target_list_status = GSA_PLUGINMGR_GetSourceAndTargetListParam(
                                                criteria_handle,
                                                search_sources,
                                                &source_target_list);

    GSA_DBG_INFO(("source_target_list_status 0x%X", source_target_list_status));

    for( l_index = 0U; l_index < GSA_MAX_NUM_OF_PLUGINS; l_index++ )
    {/* Go to each plugin and see which plugins can be selected */
        plugin_search_source = 0U;

        source_supported_bits =
            ((f_gsa_pluginmgr_plugin_reg_info.info[l_index].plugin_info.plugin_capability.sources_supported) & (search_sources));

        if((GSA_ALLOCATED == f_gsa_pluginmgr_plugin_reg_info.info[l_index].state) && (source_supported_bits))
        {
            GSA_DBG_INFO(("Plugin indx %lu source mask bits 0x%X", l_index, source_supported_bits));

            plugin_target_type =
                (GSA_SEARCH_TARGET_MASK)f_gsa_pluginmgr_plugin_reg_info.info[l_index].plugin_info.plugin_capability.source_flags;

            if(GSA_STATUS_OK == source_target_list_status)
            {
                for(list_index = 0U;
                    list_index < source_target_list.nb_values;
                    list_index++)
                {
                    GSA_DBG_INFO(("Index %u nb %u set source %u target %u plugin source %u target %u",
                                            list_index, source_target_list.nb_values,
                                            source_target_list.search_source_target_list[list_index].source,
                                            source_target_list.search_source_target_list[list_index].targets,
                                            source_supported_bits,
                                            plugin_target_type));
                    if((0U != ((source_target_list.search_source_target_list[list_index].source) &
                                                    (source_supported_bits))) &&
                       (0U != ((source_target_list.search_source_target_list[list_index].targets) &
                                                    ((GSA_SEARCH_TARGET_MASK)plugin_target_type))))
                    {
                        plugin_search_source |=
                            source_target_list.search_source_target_list[list_index].source;
                    }
                }
            }
            else
            {
                plugin_search_source = source_supported_bits;
            }

            /*
             * 1. source_target_list_status is NOT_OK means application has not used
             *      search instance list: go with old logic
             * 2. if the status is OK means plugin_search_source is set properly with
             *      the search list
             */
            GSA_DBG_INFO(("plugin_search_source %u plugin_target_type %u", plugin_search_source, plugin_target_type));
            if(0U != plugin_search_source)
            {
                update_info[num_plugin_validated].plugin_class = &f_gsa_pluginmgr_plugin_reg_info.info[l_index].plugin_info;

                GSA_DBG_INFO(("source mask of %d plugin =0x%x and state of that plugin =%d", l_index,
                            update_info[num_plugin_validated].plugin_class->plugin_capability.sources_supported,
                            f_gsa_pluginmgr_plugin_reg_info.info[l_index].state));

                gsa_plugin_handle = f_gsa_pluginmgr_plugin_reg_info.info[l_index].plugin_register_handle;

                if(update_info[num_plugin_validated].plugin_class->xCriteria_validationInterface != NULL)
                {
                        plugin_status = update_info[num_plugin_validated].plugin_class->xCriteria_validationInterface( criteria_handle,
                                                                                   &plugin_search_source,
                                                                                   validation_type );
                }
                else if(update_info[num_plugin_validated].plugin_class->xCriteriaValidationExInterface != NULL)
                {
                        plugin_status = update_info[num_plugin_validated].plugin_class->xCriteriaValidationExInterface( gsa_plugin_handle,
                                                                                   criteria_handle,
                                                                                   &plugin_search_source,
                                                                                   validation_type );
                }
                else
                {
                        plugin_status = GSA_PLUGIN_STATUS_INTERNAL_ERROR;
                }

                if( (GSA_PLUGIN_STATUS_OK == plugin_status) &&
                    (plugin_search_source != 0U) )
                {
                    update_info[num_plugin_validated].plugin_search_sources = ( plugin_search_source & search_sources );
                    update_info[num_plugin_validated].plugin_register_handle = f_gsa_pluginmgr_plugin_reg_info.info[l_index].plugin_register_handle;
                    /*num_plugin_validated tells how many plug-ins are validated which can satisfy the search source requested*/
                    num_plugin_validated++;
                    GSA_DBG_INFO((" the plugin search source is %x and the num_plugin_validated is %d",update_info[num_plugin_validated].plugin_search_sources,num_plugin_validated));
                }
            }
        }
    }

    *num_of_plugin_validated = num_plugin_validated;
}

/****************************************************************************
*
*  Function Name : GSA_PLUGINMGR_INT_PreparePluginList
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
/* This function looks at the conditions and makes decision on which plugins to use.
   This implementation leaves a little bit of scope for later improvemnt because
   I Respect Donald Knuth and strongly believe that
   "Premature optimization is the root of all evil" */

   /*MSCQ1151779-Implement WP1844.2*/
static GSA_BASIC_STATUS GSA_PLUGINMGR_INT_PreparePluginList( GSA_PARAMETER_BAG criteria_handle,
                                                             GSA_PLUGINMGR_PLUGIN_INFO *plugin_info,
                                                             uint32_t num_plugin_info_elems,
                                                             GSA_PLUGINMGR_SEARCH_TYPE search_type,
                                                             GSA_PLUGINMGR_SOURCE_ORDERING_SETTING src_ordering_setting )
{
    GSA_BASIC_STATUS                    status = GSA_STATUS_NOT_OK;
    GSA_SEARCH_SOURCE                   search_sources = 0U;
    uint32_t                            plugin_index = 0U;
    GSA_PLUGIN_SHORT_LISTED_INFO        *update_info = NULL;
    uint32_t                            num_plugin_validated = 0U;
    GSA_PLUGINMGR_PLUGIN_SELECTION_LIST *plugin_selection_list = NULL;

    GSA_DBG_ENTER(("GSA_PLUGINMGR_INT_PreparePluginList"));

    /* Plugin list would be accessed by plugins - So better lock it here */
    (void)GSA_PLUGINMGR_INT_SemPend();

    if((NULL != plugin_info) &&
        (GSA_INVALID_HANDLE != criteria_handle))
    {
        (void)GSA_PARAMMGR_GetSource( criteria_handle,
                                        &search_sources );
        GSA_DBG_INFO(("The requested search source mask = 0x%x",search_sources));
        /*
          *When the source type is GSA_SEARCH_SOURCE_ALL, the result count was aggregation of PURCHASE_HISTORY
          *and other sources which was not expected result.
          *Hence if condition is added and if true then,read the config value for search_sources
          *which is the result of OR of all GSA source types except GSA_SEARCH_SOURCE_PURCHASE_HISTORY
          *as the source type for fetching purchase history is a constant value.
          */
        if ((search_sources & GSA_SEARCH_SOURCE_ALL) == GSA_SEARCH_SOURCE_ALL)
        {
            search_sources=GSA_ReadSourceMask();
        }
        update_info = (GSA_PLUGIN_SHORT_LISTED_INFO*)GSA_PORT_malloc(sizeof(GSA_PLUGIN_SHORT_LISTED_INFO) *
                                                                            f_gsa_pluginmgr_plugin_reg_info.plugin_count);
        if(NULL == update_info)
        {
            GSA_DBG_ERROR((" The list which needs to be updated is NULL "));
        }
        else
        {

            GSA_PLUGINMGR_INT_ValidateMatchingPlugIns(criteria_handle,
                                                      search_sources,
                                                      search_type,
                                                      update_info,
                                                      &num_plugin_validated);

            if (0U == num_plugin_validated)
            {
                GSA_DBG_INFO(("No plugins are successfully validated"));
            }
            else
            {
                plugin_selection_list =
                    (GSA_PLUGINMGR_PLUGIN_SELECTION_LIST*)(GSA_PORT_malloc(sizeof(GSA_PLUGINMGR_PLUGIN_SELECTION_LIST)));
                if (plugin_selection_list != NULL)
                {
                    plugin_selection_list->plugin_list_indices = (uint32_t*)(GSA_PORT_malloc(sizeof(uint32_t) * num_plugin_validated));
                    if(NULL != plugin_selection_list->plugin_list_indices)
                    {
                        plugin_selection_list->num_plugins_selected = 0U;
                        (void)GSA_PORT_memset(plugin_selection_list->plugin_list_indices,0,(sizeof(uint32_t) * num_plugin_validated));

                        status = GSA_PLUGINMGR_INT_UpdatePluginList(update_info,
                                                                    search_sources,
                                                                    num_plugin_validated,
                                                                    plugin_selection_list);
                        if(GSA_STATUS_OK == status)
                        {
                            for( plugin_index = 0U; plugin_index < plugin_selection_list->num_plugins_selected; plugin_index++ )
                            {
                                GSA_DBG_INFO(("Plugin search source is %d for index %d",update_info[plugin_selection_list->plugin_list_indices[plugin_index]].plugin_search_sources,plugin_selection_list->plugin_list_indices[plugin_index]));
                                status = GSA_PLUGINMGR_INT_AssignSourceToPlugin(update_info[plugin_selection_list->plugin_list_indices[plugin_index]].plugin_class,
                                                                                update_info[plugin_selection_list->plugin_list_indices[plugin_index]].plugin_search_sources,
                                                                                plugin_info,
                                                                                num_plugin_info_elems,
                                                                                update_info[plugin_selection_list->plugin_list_indices[plugin_index]].plugin_register_handle,
                                                                                src_ordering_setting);
                            }
                        }
                        GSA_PORT_free(plugin_selection_list->plugin_list_indices);
                    }

                    GSA_PORT_free(plugin_selection_list);
                }
            }
        }
    }

    if(NULL != update_info)
    {
        GSA_PORT_free(update_info);
    }

    (void)GSA_PLUGINMGR_INT_SemPost();

    GSA_DBG_INFO(("[Output] Status = %d \n", status));
    GSA_DBG_EXIT((status));
    return status;
}

/****************************************************************************
*
*  Function Name : GSA_PLUGINMGR_INT_AssignSourceToPlugin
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
/*This function adds the plug-ins which satisfy the search source criteria to the plug-in list
  depending on the source order setting*/
/*MSCQ1151779-Implement WP1844.2*/
static GSA_BASIC_STATUS GSA_PLUGINMGR_INT_AssignSourceToPlugin( GSA_PLUGIN_CLASS *pPlugin_class,
                                                                    GSA_SEARCH_SOURCE search_source,
                                                                    GSA_PLUGINMGR_PLUGIN_INFO *plugin_list,
                                                                    uint32_t num_plugin_info_elems,
                                                                    GSA_PLUGIN_HANDLE gsa_plugin_handle,
                                                                    GSA_PLUGINMGR_SOURCE_ORDERING_SETTING src_ordering_setting)
{
    GSA_SEARCH_SOURCE source_bit_mask;
    GSA_BASIC_STATUS status = GSA_STATUS_NOT_OK;
    uint32_t plugin_index;

    switch(src_ordering_setting)
    {
        case GSA_PLUGINMGR_SOURCE_ORDERING_REQUIRED:
        {
            if( GSA_PLUGIN_SOURCE_ORDERING_SUPPORTED ==
                pPlugin_class->plugin_capability.source_ordering_capability )
            {/* Plugin can handle source ordering, so, add this plugin once for all the
                sources */
                status = GSA_PLUGINMGR_INT_AddPluginToSelectionList( pPlugin_class,
                                                                     search_source,
                                                                     plugin_list,
                                                                     num_plugin_info_elems,
                                                                     gsa_plugin_handle);
            }
            else if( GSA_PLUGIN_SOURCE_ORDERING_NOT_SUPPORTED ==
                     pPlugin_class->plugin_capability.source_ordering_capability )
            {
                source_bit_mask = 0x01U;
                for(plugin_index = 0U; plugin_index < GSA_MAX_SEARCH_SOURCES; plugin_index++)
                {/* If source can't handle Source handling, add this plugin multiple times for the
                    each source separately */
                    if( 0U != (search_source & source_bit_mask) )
                    {
                        status = GSA_PLUGINMGR_INT_AddPluginToSelectionList( pPlugin_class,
                                                                             (search_source & source_bit_mask),
                                                                             plugin_list,
                                                                             num_plugin_info_elems,
                                                                             gsa_plugin_handle);
                    }
                    source_bit_mask = source_bit_mask<<1;
                }
            }
            else
            {
                /*GSA_DBG_ERROR(("Source ordering support unknown for the plugin is supporting source = 0x%X",
                              pPlugin_class->plugin_capability.sources_supported ));*/
            }
            break;
        }
        case GSA_PLUGINMGR_SOURCE_ORDERING_NOT_REQUIRED:
        {
            /* Source ordering is not required by the client. So, just add this once */
            status = GSA_PLUGINMGR_INT_AddPluginToSelectionList( pPlugin_class,
                                                                 search_source,
                                                                 plugin_list,
                                                                 num_plugin_info_elems,
                                                                 gsa_plugin_handle);
            break;
        }
        default:
        {
            /*GSA_DBG_ERROR(("src_ordering_setting is not proper.."));*/
            break;
	    }
    }
    return status;
}

/****************************************************************************
*
*  Function Name : GSA_PLUGINMGR_ResetACResultsSet
*
******************************************************************************/
/*!
*  \brief     : This function will reset all completed plugins - autocomplete
*               result set handles to invalid values of plugin manager instance.
*
*  \param[in] : pluginmgr_instance - Plugin manager autocomplete instance handle.
*
*  \return    : GSA_STATUS_OK
*
******************************************************************************/
GSA_BASIC_STATUS GSA_PLUGINMGR_ResetACResultsSet(GSA_PLUGIN_AUTOCOMPLETE_HANDLE pluginmgr_instance )
{
    GSA_PLUGINMGR_AUTOCOMPLETE_INSTANCE *l_pluginmgr_instance;
    uint32_t l_index;

    GSA_DBG_ENTER(("GSA_PLUGINMGR_ResetACResultsSet"));
    l_pluginmgr_instance = GSA_PLUGINMGR_INT_DecodeUniqueHandle(pluginmgr_instance);

    if(NULL != l_pluginmgr_instance)
    {
        for(l_index = 0U; l_index <GSA_MAX_NUM_OF_PLUGINS; l_index++)
        {
            if( PLUGIN_SEARCH_STATE_COMPLETE ==
                l_pluginmgr_instance->plugin_info[l_index].state )
            {
                /* CQ1467838: Unused Results are also freed during collation itself, so only
                   handles will be reset to invalid. */
                l_pluginmgr_instance->plugin_info[l_index].result_items.autocomplete_result_items.result_list = GSA_INVALID_HANDLE;
                l_pluginmgr_instance->plugin_info[l_index].result_items.autocomplete_result_items.result_list_len = 0U;
                l_pluginmgr_instance->plugin_info[l_index].result_items.autocomplete_result_items.next_char_set = SYSTEMSTRING_NULL_HANDLE;
                l_pluginmgr_instance->plugin_info[l_index].result_items.autocomplete_result_items.max_available_results = 0U;
            }
        }
    }

    GSA_DBG_EXIT(GSA_STATUS_OK);
    return GSA_STATUS_OK;
}

/****************************************************************************
*
*  Function Name :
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
GSA_BASIC_STATUS GSA_PLUGINMGR_GetTotalNumAutoCompleteResults( GSA_PLUGINMGR_INSTANCE pluginmgr_inst,
                                                               const uint32_t *sublist_ids,
                                                               uint32_t num_sublist_ids,
                                                               uint32_t *total_count)
{
    uint32_t temp_count = 0U;
    uint32_t l_index;
    SYSTEM_STATUS sys_status;
    GSA_PLUGINMGR_AUTOCOMPLETE_INSTANCE *l_pluginmgr_instance;

    GSA_DBG_ENTER(("GSA_PLUGINMGR_GetTotalNumAutoCompleteResults"));
    l_pluginmgr_instance = GSA_PLUGINMGR_INT_DecodeUniqueHandle(pluginmgr_inst);
    if(l_pluginmgr_instance)
    {
        *total_count = 0U;
        for(l_index = 0U; l_index < num_sublist_ids; l_index++)
        {
            temp_count = 0;
            if(GSA_INVALID_HANDLE != l_pluginmgr_instance->plugin_info[sublist_ids[l_index]].result_items.autocomplete_result_items.result_list)
            {
                sys_status = SYSTEMUTIL_DLIST_Count((SYSTEMUTIL_DLIST_List_t)l_pluginmgr_instance->plugin_info[sublist_ids[l_index]].result_items.autocomplete_result_items.result_list,
                                    &temp_count );
                if(SYSTEMUTIL_STATUS_OK != sys_status)
                {
                    GSA_DBG_ERROR(("SYSTEMUTIL_DLIST_Count failed for %d sublist",l_index));
                }
                *total_count = *total_count + temp_count;
            }
            else
            {
                GSA_DBG_WARN(("Invalid list handle from the sublist with index %d",l_index));
            }
        }
    }
    GSA_DBG_EXIT(GSA_STATUS_OK);
    return GSA_STATUS_OK;
}

/****************************************************************************
*
*  Function Name :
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
/* Doesn't need semaphore protection as this is called only under GSA_Task context */
GSA_BASIC_STATUS GSA_PLUGINMGR_CreateAutoCompleteSession( GSA_PLUGINMGR_INSTANCE *pPlugin_mgr_instance,
                                                          GSA_PARAMETER_BAG criteria_handle )
{
    GSA_BASIC_STATUS status = GSA_STATUS_INVALID_PARAM;
    GSA_PLUGIN_STATUS plugin_status = GSA_PLUGIN_STATUS_NOT_OK;
    GSA_PLUGINMGR_AUTOCOMPLETE_INSTANCE *l_pluginmgr_ac_instance = NULL;
    GSA_PLUGIN_CLASS *l_plugin_class = NULL;
    uint32_t l_index, plugin_index;
    GSA_PLUGIN_HANDLE   gsa_plugin_handle = 0U;

    GSA_DBG_ENTER(("GSA_PLUGINMGR_CreateAutoCompleteSession"));

    if( NULL != pPlugin_mgr_instance )
    {
        status = GSA_STATUS_OUT_OF_RESOURCE;
        for(l_index = 0U; l_index < GSA_MAX_AUTOCOMPLETE_SESSIONS; l_index++)
        {
            if( GSA_FREE == f_gsa_pluginmgr_autocomplete_instance[l_index].availability )
            {
                status = GSA_STATUS_OK;
                /* For your safety :) */
                memset( &f_gsa_pluginmgr_autocomplete_instance[l_index],
                        0,
                        sizeof(GSA_PLUGINMGR_AUTOCOMPLETE_INSTANCE) );

                f_gsa_pluginmgr_autocomplete_instance[l_index].availability  = GSA_ALLOCATED;
                f_gsa_pluginmgr_autocomplete_instance[l_index].session_state = GSA_PLUGINMGR_AUTOCOMPLETE_STATE_INITIALIZED;
                f_gsa_pluginmgr_autocomplete_instance[l_index].criteria      = criteria_handle;
                l_pluginmgr_ac_instance = &(f_gsa_pluginmgr_autocomplete_instance[l_index]);
                break;
            }
        }

        if((l_pluginmgr_ac_instance) && (GSA_STATUS_OK == status))
        {   /* If everything went well, process this session further */

            (void)GSA_PLUGINMGR_INT_SetAutocompleteConfig( l_pluginmgr_ac_instance,
                                                     criteria_handle );

            /* Got to select and prepare plugins for this search */
            status = GSA_PLUGINMGR_INT_PreparePluginList( criteria_handle,
                                                          l_pluginmgr_ac_instance->plugin_info,
                                                          GSA_MAX_NUM_OF_PLUGINS,
                                                          GSA_PLUGINMGR_SEARCH_TYPE_AUTOCOMPLETE,
                                                          GSA_PLUGINMGR_SOURCE_ORDERING_NOT_REQUIRED );

            (void)print_all_plugins_state( l_pluginmgr_ac_instance->plugin_info,
                                 GSA_MAX_NUM_OF_PLUGINS );

            if(GSA_STATUS_OK == status)
            {/* Now, try to create plugin sessions to initiate search */
                for(plugin_index = 0U; plugin_index < GSA_MAX_NUM_OF_PLUGINS; plugin_index++)
                {
                    if(GSA_ALLOCATED == l_pluginmgr_ac_instance->plugin_info[plugin_index].availability)
                    {
                        /* For readability */
                        l_plugin_class = l_pluginmgr_ac_instance->plugin_info[plugin_index].plugin_class;

                        gsa_plugin_handle = l_pluginmgr_ac_instance->plugin_info[plugin_index].plugin_register_handle;

                        if (l_plugin_class->xCreateAutoCompleteSession != NULL)
                        {
                            plugin_status = l_plugin_class->xCreateAutoCompleteSession( &(l_pluginmgr_ac_instance->plugin_info[plugin_index].plugin_search_handle),
                                                                        criteria_handle );
                        }
                        else if (l_plugin_class->xCreateAutoCompleteExSession != NULL)
                        {
                            plugin_status = l_plugin_class->xCreateAutoCompleteExSession( gsa_plugin_handle,
                                                                        &(l_pluginmgr_ac_instance->plugin_info[plugin_index].plugin_search_handle),
                                                                        criteria_handle );

                        }
                        else
                        {
                            plugin_status = GSA_PLUGIN_STATUS_INTERNAL_ERROR;
                        }

                        if(GSA_PLUGIN_STATUS_OK != plugin_status)
                        {
                            /* How to handle the reference count here? */
                            l_pluginmgr_ac_instance->plugin_info[plugin_index].availability = GSA_FREE;
                        }
                        GSA_DBG_INFO((" The Autocomplete plugin session handle is = 0x%x", l_pluginmgr_ac_instance->plugin_info[plugin_index].plugin_search_handle));
                        GSA_DBG_INFO((" The Autocomplete plugin register handle is = 0x%x", l_pluginmgr_ac_instance->plugin_info[plugin_index].plugin_register_handle));

                    }
                }
                status = GSA_PLUGINMGR_INT_CreateUniqueHandle( l_pluginmgr_ac_instance,
                                                               (uint32_t *)pPlugin_mgr_instance );
                if(GSA_STATUS_OK != status)
                {
                    /* Free up session later - KRC */
                    GSA_DBG_ERROR(("Creating Unique handle failed. status = %d", status ));
                }
            }
        }
        else
        {
            GSA_DBG_ERROR(("No free AutoComplete Sessions available" ));
        }

        /* CQ1151171 - pluginmgr instance should be freed if unable to create properly */
        if((GSA_STATUS_OK != status) && (NULL != l_pluginmgr_ac_instance))
        {
            GSA_DBG_ERROR(("Freeing instance due to failure"));
            for(plugin_index = 0U; plugin_index < GSA_MAX_NUM_OF_PLUGINS; plugin_index++)
            {
                if(GSA_ALLOCATED == l_pluginmgr_ac_instance->plugin_info[plugin_index].availability)
                {
                    /* For readability */
                    l_plugin_class = l_pluginmgr_ac_instance->plugin_info[plugin_index].plugin_class;

                    plugin_status = l_plugin_class->xDestroyAutoCompleteSession(l_pluginmgr_ac_instance->plugin_info[plugin_index].plugin_search_handle);

                    if(GSA_PLUGIN_STATUS_OK != plugin_status )
                    {
                        GSA_DBG_ERROR(( "Destroying PLugin session failed for plugin with l_index = %d  source = 0x%X", plugin_index,
                                                                            l_pluginmgr_ac_instance->plugin_info[plugin_index].search_sources));
                    }
                }
            }
            l_pluginmgr_ac_instance->availability  = GSA_FREE;
        }
    }
    GSA_DBG_EXIT((status));
    return status;
}





/*******************************************************************************
*
*  Function Name :  GSA_PLUGINMGR_StartAutoCompleteNotifyHandler
*
*******************************************************************************/
/*!
*  \brief           This function will notify autocomplete start operation status
*                   and results if operation is successful. Autocomplete session
*                   will be stopped on alarm time out. Otherwise, alarm will be
*                   cleared.
*
*  \param[in]       payload_type - Type of Payload to handler
*  \param[in]       pHandler_param - Handler payload corresponding to payload type.
*
*  \return          GSA_BASIC_STATUS
*
*******************************************************************************/

void GSA_PLUGINMGR_StartAutoCompleteNotifyHandler( GSA_INT_WORKER_THREAD_PAYLOAD_TYPE payload_type,
                                                   void* pHandler_param )
{
    GSA_PLUGINMGR_START_AC_NOTIFY_CB_PAYLOAD *l_start_ac_cb_payload = (GSA_PLUGINMGR_START_AC_NOTIFY_CB_PAYLOAD *)pHandler_param;
    GSA_PLUGINMGR_AUTOCOMPLETE_INSTANCE *l_pluginmgr_handle = NULL;
    GSA_PLUGINMGR_STARTAUTOCOMPLETE_USER_CNTX *l_user_cntxt = NULL;
    GSA_PLUGINMGR_PLUGIN_INFO *l_plugin_info = NULL;
    SYSTEM_STATUS util_status = SYSTEMUTIL_STATUS_FAILED;
    uint32_t l_num_results = 0U;
    bool shld_report = FALSE;

    GSA_DBG_ENTER(("GSA_PLUGINMGR_StartAutoCompleteNotifyHandler"));


    payload_type = payload_type; /* PC Lint */

    if(NULL != l_start_ac_cb_payload)
    {
        GSA_DBG_INFO(("autocomplete_handle = 0x%x user_ctx 0x%X",l_start_ac_cb_payload->autocomplete_handle, l_start_ac_cb_payload->user_ctx));

        util_status = SYSTEMUTIL_HDL_GetObject(l_start_ac_cb_payload->user_ctx, (void **) &l_user_cntxt);

        if( (SYSTEMUTIL_STATUS_OK == util_status) && (NULL != l_user_cntxt) )
        {
            l_pluginmgr_handle = l_user_cntxt->pluginmgr_handle;
            if(NULL != l_pluginmgr_handle)
            {

                if((l_user_cntxt->plugin_index < GSA_MAX_NUM_OF_PLUGINS) &&
                  (GSA_ALLOCATED == l_pluginmgr_handle->plugin_info[l_user_cntxt->plugin_index].availability) &&
                  (GSA_PLUGINMGR_AUTOCOMPLETE_STATE_RUNNING == l_pluginmgr_handle->session_state ) && /* Frankly this should be inside the block */
                  (PLUGIN_SEARCH_STATE_RUNNING == l_pluginmgr_handle->plugin_info[l_user_cntxt->plugin_index].state)
                  )
                {  /* Sanity check. Should pass. */
                   /* Lets first convert the results to Common format type - Converting in Plugin context
                           as the result arrays passed are not shared b/w plugins we can do this*/

                    (l_pluginmgr_handle->num_active_plugin)--;       /* Mark that Search is complete in one of the plugin */

                    if( l_pluginmgr_handle->num_active_plugin == 0U)
                    {
                        /* Search completed in all the plugins. Now can move the Session state to
                           initialized and allow new search */
                        l_pluginmgr_handle->session_state = GSA_PLUGINMGR_AUTOCOMPLETE_STATE_INITIALIZED;
                        GSA_DBG_INFO(("Search compleetd in all plugins"));
                    }

                    l_plugin_info = &(l_pluginmgr_handle->plugin_info[l_user_cntxt->plugin_index]);
                    switch(l_start_ac_cb_payload->autocomplete_status)
                    {
                        case GSA_PLUGIN_SEARCH_STATUS_COMPLETED:
                        {
                            GSA_DBG_INFO(("auto search type = %d\n",l_pluginmgr_handle->config_info.search_type));
                            if(GSA_INVALID_HANDLE != l_start_ac_cb_payload->result_list)
                            {
                                (void)SYSTEMUTIL_DLIST_Count( (SYSTEMUTIL_DLIST_List_t)l_start_ac_cb_payload->result_list,
                                                        &l_num_results );
                                GSA_DBG_INFO(("Number of available results = %d\n",l_num_results));
                                /* Store autocomplete results fromt this plugin for later collation */
                                l_plugin_info->result_items.autocomplete_result_items.result_list     = l_start_ac_cb_payload->result_list;
                                l_plugin_info->result_items.autocomplete_result_items.result_list_len = l_num_results;
                            }
                            else
                            {
                                l_plugin_info->result_items.autocomplete_result_items.result_list     = GSA_INVALID_HANDLE;
                                l_plugin_info->result_items.autocomplete_result_items.result_list_len = 0U;
                            }
                            if(GSA_NEXT_CHAR_SUPPORT_REQUIRED == l_pluginmgr_handle->config_info.next_char_support)
                            {
                                l_plugin_info->result_items.autocomplete_result_items.next_char_set   = l_start_ac_cb_payload->next_char_set;
                            }
                            else
                            {
                                l_plugin_info->result_items.autocomplete_result_items.next_char_set   = GSA_INVALID_HANDLE;
                            }
                            if(GSA_DISPLAY_AVAILABLE_KEYWORDS_ENBALE == l_pluginmgr_handle->config_info.available_keywords_display)
                            {
                                l_plugin_info->result_items.autocomplete_result_items.max_available_results = l_start_ac_cb_payload->max_available_results;
                            }
                            else
                            {
                                l_plugin_info->result_items.autocomplete_result_items.max_available_results = 0U;
                            }
                            GSA_DBG_INFO(("GSA_PLUGINMGR_StartAutocompleteNotifyCB Value of max_available_results: %d",l_start_ac_cb_payload->max_available_results));
                            l_plugin_info->state        = PLUGIN_SEARCH_STATE_COMPLETE;

                            /* Got to decide if I have to process results are not */
                            /* Locking is required as multiple plugins share the AC_Search session */
                            l_pluginmgr_handle->result_count += l_num_results;

                            if( l_pluginmgr_handle->result_count < l_pluginmgr_handle->config_info.max_results )
                            { /* Not enough results, but if all the plugins are done with search, then still go to
                                             report to session_mgr. So check if the plugins are done with search */
                                GSA_DBG_INFO(("No enough resutls from this plugin.. require %d results",
                                                l_pluginmgr_handle->config_info.max_results ));
                                if( 0U == l_pluginmgr_handle->num_active_plugin )
                                {/* All the plugins are done with the search */
                                    GSA_DBG_INFO(("All pugins done with search and no enough results"));
                                    shld_report = true;
                                }
                            }
                            else
                            {
                                if(GSA_AUTOCOMPLTE_SEARCH_TYPE_QUICK == l_pluginmgr_handle->config_info.search_type)
                                {
                                    shld_report = true;
                                }
                                else
                                {
                                    if( 0U == l_pluginmgr_handle->num_active_plugin )
                                    {/* All the plugins are done with the search */
                                        shld_report = true;
                                    }
                                }
                            }

                            if(shld_report)
                            {
                                if(NULL != l_user_cntxt->sessmgr_result_handler)
                                {
                                    l_user_cntxt->sessmgr_result_handler( GSA_INT_WORKER_THREAD_PAYLOAD_TYPE_AC_COLLATE,
                                                                l_user_cntxt->sessmgr_handler_payload);
                                }
                                else
                                {
                                    GSA_DBG_ERROR(("Here l_user_cntxt->sessmgr_result_handler is NULL."));
                                }
                            }
                            else
                            {
                                GSA_DBG_INFO(("Deciding not to report auto comp search may be configured on complete  (rsult_count, max_result_count) = (%d, %d)\n", l_pluginmgr_handle->result_count ,
                                                                                                                  l_pluginmgr_handle->config_info.max_results ));
                            }

                            break;
                        }
                        case GSA_PLUGIN_SEARCH_STATUS_INITIATED:
                        case GSA_PLUGIN_SEARCH_STATUS_PARTIAL:
                        case GSA_PLUGIN_SEARCH_STATUS_INTERRUPTED:
                        case GSA_PLUGIN_SEARCH_STATUS_FAILED:
                        case GSA_PLUGIN_SEARCH_STATUS_CLOSED:
                        {/* Anything else is as good as Failed */

                            l_plugin_info->result_items.autocomplete_result_items.result_list_len = 0U;
                            l_plugin_info->result_items.autocomplete_result_items.result_list   = GSA_INVALID_HANDLE;
                            l_plugin_info->result_items.autocomplete_result_items.next_char_set = GSA_INVALID_HANDLE;
                            l_plugin_info->result_items.autocomplete_result_items.max_available_results = 0U;

                            l_plugin_info->state = PLUGIN_SEARCH_STATE_FAILED;

                            if( l_pluginmgr_handle->num_active_plugin == 0U)
                            {
                                if(NULL != l_user_cntxt->sessmgr_result_handler)
                                {
                                    l_user_cntxt->sessmgr_result_handler( GSA_INT_WORKER_THREAD_PAYLOAD_TYPE_AC_COLLATE,
                                                                l_user_cntxt->sessmgr_handler_payload);
                                }
                                else
                                {
                                    GSA_DBG_ERROR(("l_user_cntxt->sessmgr_result_handler is NULL."));
                                }


                                GSA_DBG_ERROR(("Last Plugin reported failure in autocomplte. Notifying Sess mgr of operation completenes."));
                            }
                            GSA_DBG_ERROR(("Plugin reported search status = %d. Making it as Failure. Plugin l_index = %d, source = 0x%X",
                                      l_start_ac_cb_payload->autocomplete_status,
                                      l_user_cntxt->plugin_index,
                                      l_plugin_info->search_sources ));
                            break;
                        }
                        default:
                        {
                            GSA_DBG_ERROR(("Plugin reported unknown status = %d.", l_start_ac_cb_payload->autocomplete_status ));
                            break;
                        }
                    }

                    GSA_DBG_INFO(("[State]Session_State = %d \n", l_pluginmgr_handle->session_state ));
                }
                else
                {
                    GSA_DBG_INFO(("Plugin state = %d", l_pluginmgr_handle->plugin_info[l_user_cntxt->plugin_index].state ));
                    /* Delete DList and its Nodes as Plugin is not in running state currently*/
                    GSA_INT_DestroyDListResultsAndDList(l_start_ac_cb_payload->result_list, GSA_RESULT_TYPE_AUTOCOMPLETE_RESULT_ELEM);

                    l_pluginmgr_handle->plugin_info[l_user_cntxt->plugin_index].result_items.autocomplete_result_items.result_list = GSA_INVALID_HANDLE;
                    if(SYSTEMSTRING_NULL_HANDLE != l_start_ac_cb_payload->next_char_set)
                    {
                        SYSTEMSTRING_Destroy((SYSTEMSTRING_Handle )l_start_ac_cb_payload->next_char_set);
                        l_start_ac_cb_payload->next_char_set = SYSTEMSTRING_NULL_HANDLE;
                    }
                }

                l_plugin_info = &(l_pluginmgr_handle->plugin_info[l_user_cntxt->plugin_index]);
                if(NULL != l_plugin_info)
                {
                    GSA_DBG_INFO(("The handle will be freed which is [0x%x]",l_plugin_info->start_context_handle));
                    if(NULL != l_plugin_info->start_context_handle)
                    {
                        GSA_PORT_free(l_plugin_info->start_context_handle);
                        l_plugin_info->start_context_handle = NULL;
                    }
                }

                GSA_DBG_INFO(("going to destroy user_ctx. addr = 0x%X", l_start_ac_cb_payload->user_ctx));

                /*Destroy the systemutil handle*/
                if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HDL_Destroy(l_start_ac_cb_payload->user_ctx))
                {
                    GSA_DBG_ERROR(("SYSTEMUTIL_HDL_Destroy failed"));
                }
                else
                {
                    l_start_ac_cb_payload->user_ctx = GSA_INVALID_HANDLE;
                }

                GSA_PORT_free((void*)l_user_cntxt);
                l_user_cntxt = NULL;

            }
        }

        /*Free memory allocated for pHandler_param in  GSA_PLUGINMGR_StartAutocompleteNotifyCB*/
        GSA_PORT_free(l_start_ac_cb_payload);
        l_start_ac_cb_payload = NULL;
    }

    GSA_DBG_EXIT(0);
    return;
}

/****************************************************************************
*
*  Function Name :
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
GSA_PLUGIN_STATUS GSA_PLUGINMGR_StartAutocompleteNotifyCB( GSA_PLUGIN_AUTOCOMPLETE_HANDLE autocomplete_handle,
                                                           GSA_PLUGIN_SEARCH_STATUS autocomplete_status,
                                                           GSA_RESULT_SYSTEM_DLIST result_list,
                                                           uint32_t num_ac_result_element,
                                                           GSA_SYSTEM_STRING next_char_set,
                                                           uint32_t max_available_results,
                                                           GSA_PLUGIN_USER_CTX user_ctx )
{
    GSA_PLUGINMGR_START_AC_NOTIFY_CB_PAYLOAD *l_start_ac_cb_payload = NULL;
    GSA_INT_WORKER_THREAD_PAYLOAD l_worker_payload;
    GSA_BASIC_STATUS gsa_status = GSA_STATUS_NOT_OK;
    GSA_PLUGIN_STATUS status = GSA_PLUGIN_STATUS_OK;

    GSA_DBG_ENTER(("GSA_PLUGINMGR_StartAutocompleteNotifyCB"));
    GSA_DBG_INFO(("[Input]AC_Handle = 0x%X \n[Input] AC_Status = %d ",
                                             autocomplete_handle, autocomplete_status));

    GSA_DBG_INFO(("[Input]..user_ctx 0x%X .num_ac_result_element = %d", user_ctx, num_ac_result_element));

    num_ac_result_element = num_ac_result_element; /* PC Lint */

    l_start_ac_cb_payload = (GSA_PLUGINMGR_START_AC_NOTIFY_CB_PAYLOAD *)
                                GSA_PORT_malloc(sizeof(GSA_PLUGINMGR_START_AC_NOTIFY_CB_PAYLOAD));

    if(NULL != l_start_ac_cb_payload)
    {
        l_start_ac_cb_payload->user_ctx              = user_ctx;
        l_start_ac_cb_payload->autocomplete_status   = autocomplete_status;
        l_start_ac_cb_payload->autocomplete_handle   = autocomplete_handle;
        l_start_ac_cb_payload->result_list           = result_list;
        l_start_ac_cb_payload->max_available_results = max_available_results;
        l_start_ac_cb_payload->next_char_set         = next_char_set;


        /* This New_work is handled by Plugin mgr */
        l_worker_payload.handler        = GSA_PLUGINMGR_StartAutoCompleteNotifyHandler;
        l_worker_payload.pHandler_param = l_start_ac_cb_payload;
        l_worker_payload.type           = GSA_INT_WORKER_THREAD_PAYLOAD_TYPE_AC_NOTIFY_RESULTS;


        gsa_status = GSA_TASK_PostNewWork ( &l_worker_payload );
        if(gsa_status == GSA_STATUS_OK)
        {
            GSA_DBG_INFO(("Posting to the worker thread successful." ));
        }
        else
        {
            /*Free memory allocated for l_start_ac_cb_payload in  GSA_PLUGINMGR_StartAutocompleteNotifyCB() */
            GSA_PORT_free(l_start_ac_cb_payload);
        }
    }

    if (GSA_STATUS_OK != gsa_status)
    {
        GSA_DBG_INFO(("Delete DList and its Nodes as either payload is null/ posting to GSA queue failed." ));
        GSA_INT_DestroyDListResultsAndDList(result_list, GSA_RESULT_TYPE_AUTOCOMPLETE_RESULT_ELEM);

        if(SYSTEMSTRING_NULL_HANDLE != next_char_set)
        {
            SYSTEMSTRING_Destroy((SYSTEMSTRING_Handle )next_char_set);
            next_char_set = SYSTEMSTRING_NULL_HANDLE;
        }
    }

    GSA_DBG_EXIT((status));
    return status;
}


/****************************************************************************
*
*  Function Name :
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
GSA_BASIC_STATUS GSA_PLUGINMGR_StartAutocomplete ( __IN__ GSA_PLUGINMGR_INSTANCE pluginmgr_inst,
                                                   __IN__ GSA_STRING_DATA* pAutocomplete_str,
                                                   __IN__ uint32_t num_results,
                                                   __IN__ GSA_SESSMGR_AUTOCOMPLETERESULTHANDLER_FN sessmgr_result_handler_fn,
                                                   __IN__ void* sessmgr_handler_payload,
                                                   __IN__ GSA_INT_WORKER_THREAD_PAYLOAD_TYPE sessmgr_handler_payload_type )
{
    GSA_BASIC_STATUS                           status = GSA_STATUS_INVALID_PARAM;
    GSA_PLUGIN_STATUS                          plugin_status;
    uint32_t                                   l_index;
    GSA_PLUGINMGR_AUTOCOMPLETE_INSTANCE        *l_pluginmgr_instance = NULL;
    GSA_PLUGINMGR_PLUGIN_INFO                  *l_plugin_info_handle = NULL;
    GSA_PLUGINMGR_STARTAUTOCOMPLETE_USER_CNTX  *l_user_cntxt = NULL;
    SYSTEMUTIL_HDL_Handle_t                    start_autocomplete_user_cntx_sysutil_handle = SYSTEMUTIL_INVALID_HANDLE;

    GSA_DBG_ENTER(("GSA_PLUGINMGR_StartAutocomplete"));

    GSA_DBG_INFO(("[Input]pluginmgr_inst = 0x%X\n[Input]Num_results = %d", pluginmgr_inst, num_results ));

    (void)GSA_PLUGINMGR_INT_SemPend();  /* To avoid plugins from reporting before this function ends*/

    l_pluginmgr_instance = GSA_PLUGINMGR_INT_DecodeUniqueHandle(pluginmgr_inst);
    if( NULL != l_pluginmgr_instance )
    {
        status = GSA_STATUS_OK;
        l_pluginmgr_instance->num_active_plugin = 0U;
        l_pluginmgr_instance->result_count = 0U;
        l_pluginmgr_instance->config_info.max_results = num_results;

        /* To avoid problem if plugin calls callback before this loop ends */
        l_pluginmgr_instance->session_state = GSA_PLUGINMGR_AUTOCOMPLETE_STATE_RUNNING;

        GSA_DBG_INFO(("search type = %d", l_pluginmgr_instance->config_info.search_type));

        for(l_index = 0U; l_index < GSA_MAX_NUM_OF_PLUGINS; l_index++)
        {
            l_plugin_info_handle = &(l_pluginmgr_instance->plugin_info[l_index]);
            if(GSA_ALLOCATED == l_plugin_info_handle->availability)
            {/* OK, this guy is selected. Good :) */
                /* Reset result related fields before starting AC operation in plugin. */
                l_plugin_info_handle->result_items.autocomplete_result_items.result_list = GSA_INVALID_HANDLE;
                l_plugin_info_handle->result_items.autocomplete_result_items.next_char_set = SYSTEMSTRING_NULL_HANDLE;
                l_plugin_info_handle->result_items.autocomplete_result_items.max_available_results = 0U;
                l_plugin_info_handle->result_items.autocomplete_result_items.result_list_len = 0U;

                l_user_cntxt = GSA_PORT_malloc(sizeof(GSA_PLUGINMGR_STARTAUTOCOMPLETE_USER_CNTX));
                GSA_DBG_INFO(("l_user_cntxt is 0x%X", l_user_cntxt));

                if(NULL != l_user_cntxt)
                {
                    l_user_cntxt->pluginmgr_handle      = l_pluginmgr_instance;
                    l_user_cntxt->plugin_index          = l_index;
                    l_user_cntxt->num_results_allocated = num_results;

                    l_user_cntxt->sessmgr_result_handler       = sessmgr_result_handler_fn;
                    l_user_cntxt->sessmgr_handler_payload_type = sessmgr_handler_payload_type;
                    l_user_cntxt->sessmgr_handler_payload      = sessmgr_handler_payload;

                    if( (GSA_STATUS_OK == GSA_CreateSysUtilHandle((void *)l_user_cntxt, &start_autocomplete_user_cntx_sysutil_handle)) &&
                        (SYSTEMUTIL_INVALID_HANDLE != start_autocomplete_user_cntx_sysutil_handle) )
                    {
                        /* Prepare the result elements */
                        l_plugin_info_handle->state = PLUGIN_SEARCH_STATE_RUNNING;
                        l_pluginmgr_instance->num_active_plugin++;
                        l_pluginmgr_instance->plugin_info[l_index].start_context_handle = (SYSTEMUTIL_HDL_Handle_t *)GSA_PORT_malloc(sizeof(SYSTEMUTIL_HDL_Handle_t));
                        /*To delete the systemutil handle if start CB is not called*/
                        if (NULL != l_pluginmgr_instance->plugin_info[l_index].start_context_handle)
                        {
                            *l_pluginmgr_instance->plugin_info[l_index].start_context_handle = start_autocomplete_user_cntx_sysutil_handle;

                            plugin_status = l_plugin_info_handle->plugin_class->xAutoCompleteStartInterface( l_plugin_info_handle->plugin_search_handle,
                                                                                                             pAutocomplete_str,     /* Not the right type */
                                                                                                             num_results,
                                                                                                             GSA_PLUGINMGR_StartAutocompleteNotifyCB,
                                                                                                             (GSA_PLUGIN_USER_CTX)start_autocomplete_user_cntx_sysutil_handle );
                            if(GSA_PLUGIN_STATUS_OK != plugin_status)
                            {
                                GSA_DBG_ERROR(("Autocomplete Search failed in plugin num = %d   lpugin_status = %d", l_index, plugin_status));
                                l_plugin_info_handle->state = PLUGIN_SEARCH_STATE_FAILED;
                                l_pluginmgr_instance->num_active_plugin--;

                                /*Destroy the systemutil handle*/
                                if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HDL_Destroy(start_autocomplete_user_cntx_sysutil_handle))
                                {
                                    GSA_DBG_ERROR(("SYSTEMUTIL_HDL_Destroy failed"));
                                }

                                GSA_PORT_free(l_pluginmgr_instance->plugin_info[l_index].start_context_handle);
                                l_pluginmgr_instance->plugin_info[l_index].start_context_handle = NULL;

                                /*If the plugin status fails, it means no Call back will be generated
                                  so we have to free the l_user_cntxt */
                                GSA_PORT_free((void *)l_user_cntxt);
                            }
                        }
                    }
                }
            }
        }

        GSA_DBG_INFO(("l_pluginmgr_instance->num_active_plugin = %d",l_pluginmgr_instance->num_active_plugin));

        /* Now check if any plugins are started, if none were started, its an error, report the same
           and move the Pluginmgr_state to initialized state */
        if(l_pluginmgr_instance->num_active_plugin == 0U)
        {
            status = GSA_STATUS_NOT_OK;
            /* Report error and be ready for another search */
            l_pluginmgr_instance->session_state = GSA_PLUGINMGR_AUTOCOMPLETE_STATE_INITIALIZED;
            GSA_DBG_ERROR(("All plugins failed to start search, none were selected" ));
        }
        else
        {
            GSA_DBG_INFO(("Search Started in %d Plugin(s)", l_pluginmgr_instance->num_active_plugin));
            /*l_pluginmgr_instance->session_state = GSA_PLUGINMGR_AUTOCOMPLETE_STATE_RUNNING;*/
        }
    }
    GSA_DBG_INFO(("[Exit_status]Status = %d", status ));
    (void)GSA_PLUGINMGR_INT_SemPost();
    GSA_DBG_EXIT((status));
    return status;
}

/*******************************************************************************
*
*  Function Name : GSA_PLUGINMGR_StopAutocompleteNotify_Handler
*  Description   : Function for processing any events from the plugins.
*
*  Parameters    : [in] payload_type - type of the payload to identify the
                        type of work to be performed.
*                  [in] pHandler_param - parameters passed to the handler
*                       payload.
*
******************************************************************************/
static void GSA_PLUGINMGR_StopAutocompleteNotify_Handler( GSA_INT_WORKER_THREAD_PAYLOAD_TYPE payload_type,
                                                          void* pHandler_param )

{
    GSA_PLUGINMGR_STOPAUTOCOMPLETE_USER_CNTX    *l_user_cntx = NULL;
    GSA_PLUGINMGR_AUTOCOMPLETE_INSTANCE         *pluginmgr_handle;
    GSA_PLUGINMGR_STOP_AC_CB_NOTIFY_PAYLOAD    *l_param = pHandler_param;
    SYSTEM_STATUS                               util_status = SYSTEMUTIL_STATUS_FAILED;

    GSA_DBG_ENTER(("GSA_PLUGINMGR_StopAutocompleteNotify_Handler"));

    if (NULL != l_param)
    {
        util_status = SYSTEMUTIL_HDL_GetObject(l_param->user_ctx, (void **) &l_user_cntx);

        if( (SYSTEMUTIL_STATUS_OK == util_status) && (NULL != l_user_cntx) )
        {
            pluginmgr_handle = l_user_cntx->pluginmgr_handle;
            if( NULL != pluginmgr_handle )
            {
                GSA_DBG_INFO(("autocomplete_status = 0x%X", l_param->autocomplete_status));

                /* When plugin stops the particular START Auto complete[in running state] successfully,
                        The plugin is supposed to reply with INTERRUPTED*/
                if(GSA_PLUGIN_SEARCH_STATUS_INTERRUPTED == l_param->autocomplete_status)
                {
                    pluginmgr_handle->plugin_info[l_user_cntx->plugin_index].state = PLUGIN_SEARCH_STATE_INTERRUPTED;
                }
                else
                {
                    /* CQ1463821 : A new internal state is introduced. There might be a situation when multiple plugins are selected, and before
                       client calls stop autocomplete, one of the Plugin has already replied with StartAutoComplete Callback wih COMPLETED or any
                       other state. So this new state is to distinguish between FAILED state(during StartAutoComplete callback notification) and
                       the actual FAILED state notification during StopAutoComplete */
                    pluginmgr_handle->plugin_info[l_user_cntx->plugin_index].state = PLUGIN_SEARCH_STATE_STOP_FAILED;
                }

                if(NULL != pluginmgr_handle->plugin_info[l_user_cntx->plugin_index].start_context_handle)
                {
                    if(GSA_INVALID_HANDLE !=(*(pluginmgr_handle->plugin_info[l_user_cntx->plugin_index].start_context_handle)))
                    {
                        /*Destroy the systemutil handle*/
                        if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HDL_Destroy(*(pluginmgr_handle->plugin_info[l_user_cntx->plugin_index].start_context_handle)))
                        {
                            GSA_DBG_ERROR(("SYSTEMUTIL_HDL_Destroy failed for handle [0x%x]",*(pluginmgr_handle->plugin_info[l_user_cntx->plugin_index].start_context_handle)));
                        }
                    }

                    GSA_PORT_free(pluginmgr_handle->plugin_info[l_user_cntx->plugin_index].start_context_handle);
                    pluginmgr_handle->plugin_info[l_user_cntx->plugin_index].start_context_handle = NULL;

                }
                if(NULL != pluginmgr_handle->plugin_info[l_user_cntx->plugin_index].stop_context_handle)
                {
                    /*Destroy the systemutil handle*/
                    if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HDL_Destroy(*(pluginmgr_handle->plugin_info[l_user_cntx->plugin_index].stop_context_handle)))
                    {
                        GSA_DBG_ERROR(("SYSTEMUTIL_HDL_Destroy failed"));
                    }
                    GSA_PORT_free(pluginmgr_handle->plugin_info[l_user_cntx->plugin_index].stop_context_handle);
                    pluginmgr_handle->plugin_info[l_user_cntx->plugin_index].stop_context_handle = NULL;
                }

                /* Decrement the number of active plugins */
                pluginmgr_handle->num_active_plugin--;
                GSA_DBG_INFO(("pluginmgr_handle->num_active_plugin = %d",pluginmgr_handle->num_active_plugin));

                /* Notify only if, all the PLUGINs have replied */
                if (0U == (pluginmgr_handle->num_active_plugin))
                {
                    GSA_PLUGINMGR_NotifyStopAutocomplete ( l_user_cntx->pluginmgr_handle,
                                                    l_user_cntx->user_callback,
                                                    l_user_cntx->client_user_cntx );
                }

                GSA_PORT_free(l_user_cntx);
            }
        }

        /*Free memory allocated for pHandler_param in GSA_PLUGINMGR_StopAutoCompleteNotifyCB*/
        GSA_PORT_free((void *)l_param);
        l_param = NULL;
    }

    GSA_DBG_EXIT(0);
    return;
}

/*******************************************************************************
*
*  Function Name : GSA_PLUGINMGR_NotifyStopAutocomplete
*  Description   : This function shall call the notification callback, once
*                  all the plugins have stopped the autocomplete operation.
*
*  Parameters    : *pluginmgr_handle, user_callback, client_user_cntx
*
******************************************************************************/
static void GSA_PLUGINMGR_NotifyStopAutocomplete( GSA_PLUGINMGR_AUTOCOMPLETE_INSTANCE *pluginmgr_handle,
                                                GSA_PLUGINMGR_StopAutocompleteCB user_callback,
                                                GSA_USER_COOKIE client_user_cntx )
{
    uint32_t                                    l_index = 0U;
    GSA_AUTOCOMPLETE_STOP_STATUS                stop_ret_status = GSA_AUTOCOMPLETE_STOP_SUCCESS;

    GSA_DBG_ENTER(("GSA_PLUGINMGR_NotifyStopAutocomplete"));

    for(l_index = 0U; l_index < GSA_MAX_NUM_OF_PLUGINS; l_index++)
    {
        if( (GSA_ALLOCATED == pluginmgr_handle->plugin_info[l_index].availability) &&
            (PLUGIN_SEARCH_STATE_STOP_FAILED == pluginmgr_handle->plugin_info[l_index].state) )
        {
            /* In case of FAILED state, we can straightaway tell the client that STOP has failed and break */
            GSA_DBG_INFO((" NOW BREAKING Inside Auto complete l_index = %d",l_index));
            stop_ret_status = GSA_AUTOCOMPLETE_STOP_FAILED;
            break;
        }
    }

    /* Here all the plugins are checked. So we are always ready to give a callback */
    pluginmgr_handle->result_count = 0U;
    pluginmgr_handle->session_state = GSA_PLUGINMGR_AUTOCOMPLETE_STATE_INTERRUPTED;
    GSA_DBG_INFO(("Auto complete stop status %d",stop_ret_status));
    /*CQ:986439 - Crash seen in GSA becasue of not NULL check*/
    if(NULL != user_callback)
    {
        (void)user_callback( stop_ret_status,
                            GSA_PLUGINMGR_INT_GetUniqueHandleFromRealHandle(pluginmgr_handle),
                            client_user_cntx );
    }

    GSA_DBG_EXIT(0);
    return;
}


/*******************************************************************************
*
*  Function Name : GSA_PLUGINMGR_StopAutoCompleteNotifyCB
*  Description   :
*
*  Parameters    :
*  Changes       : none
*  Returns       : GSA_BASIC_STATUS
*
******************************************************************************/
GSA_PLUGIN_STATUS GSA_PLUGINMGR_StopAutoCompleteNotifyCB( GSA_PLUGIN_AUTOCOMPLETE_HANDLE autocomplete_handle,
                                                          GSA_PLUGIN_SEARCH_STATUS autocomplete_status,
                                                          GSA_PLUGIN_USER_CTX user_ctx )
{
    GSA_PLUGINMGR_STOP_AC_CB_NOTIFY_PAYLOAD  *l_stop_ac_cb_payload = NULL;
    GSA_INT_WORKER_THREAD_PAYLOAD               workerthrd_payload;
    GSA_BASIC_STATUS gsa_status = GSA_STATUS_OK;
    GSA_PLUGIN_STATUS                           plugin_status = GSA_PLUGIN_STATUS_OK;

    GSA_DBG_ENTER(("GSA_PLUGINMGR_StopAutoCompleteNotifyCB"));
    autocomplete_handle = autocomplete_handle; /* PC-Lint */

    l_stop_ac_cb_payload = (GSA_PLUGINMGR_STOP_AC_CB_NOTIFY_PAYLOAD *)
                            GSA_PORT_malloc (sizeof(GSA_PLUGINMGR_STOP_AC_CB_NOTIFY_PAYLOAD));

    if( NULL != l_stop_ac_cb_payload )
    {
        l_stop_ac_cb_payload->user_ctx             = user_ctx;
        l_stop_ac_cb_payload->autocomplete_status  = autocomplete_status;

        workerthrd_payload.pHandler_param = l_stop_ac_cb_payload;
        workerthrd_payload.handler        = GSA_PLUGINMGR_StopAutocompleteNotify_Handler;
        workerthrd_payload.type           = GSA_INT_WORKER_THREAD_PAYLOAD_TYPE_AC_STOP;

        gsa_status = GSA_TASK_PostNewWork ( &workerthrd_payload );
        if(gsa_status == GSA_STATUS_OK)
        {
            GSA_DBG_INFO(("Posting to the worker thread successful." ));
        }
        else
        {
            /*Free memory allocated for l_stop_ac_cb_payload */
            GSA_PORT_free(l_stop_ac_cb_payload);
        }
    }

    GSA_DBG_EXIT(plugin_status);
    return plugin_status;
}

/*******************************************************************************
*
*  Function Name : GSA_PLUGINMGR_Convert_ParamBag_to_Plugin_Criteria
*  Description   :
*
*  Parameters    :
*  Changes       : none
*  Returns       : GSA_BASIC_STATUS
*
******************************************************************************/
GSA_BASIC_STATUS GSA_PLUGINMGR_StopAutoComplete( GSA_PLUGINMGR_INSTANCE plugin_mgr_inst,
                                                 GSA_PLUGINMGR_StopAutocompleteCB stopAcCB,
                                                 GSA_USER_COOKIE user_ctx )
{
    GSA_BASIC_STATUS status = GSA_STATUS_INVALID_PARAM;
    GSA_PLUGINMGR_AUTOCOMPLETE_INSTANCE *l_pluginmgr_instance = NULL;
    GSA_PLUGIN_CLASS *l_plugin_class = NULL;
    GSA_PLUGINMGR_STOPAUTOCOMPLETE_USER_CNTX *l_user_cntx = NULL;
    uint32_t l_index;
    GSA_PLUGIN_STATUS        plugin_status = GSA_PLUGIN_STATUS_NOT_OK;
    uint32_t                 nb_stop_started_plugins = 0U;
    SYSTEMUTIL_HDL_Handle_t  stop_autocomplete_user_cntx_sysutil_handle = SYSTEMUTIL_INVALID_HANDLE;

    GSA_DBG_ENTER(("GSA_PLUGINMGR_StopAutoComplete"));

    l_pluginmgr_instance = GSA_PLUGINMGR_INT_DecodeUniqueHandle(plugin_mgr_inst);
    if( NULL != l_pluginmgr_instance )
    {
        nb_stop_started_plugins = 0U;
        for( l_index = 0U; l_index < GSA_MAX_NUM_OF_PLUGINS; l_index++ )
        {
            if( (GSA_ALLOCATED == l_pluginmgr_instance->plugin_info[l_index].availability ) &&
                (PLUGIN_SEARCH_STATE_RUNNING == l_pluginmgr_instance->plugin_info[l_index].state) )
            {
                l_plugin_class = l_pluginmgr_instance->plugin_info[l_index].plugin_class;

                l_user_cntx = GSA_PORT_malloc(sizeof(GSA_PLUGINMGR_STOPAUTOCOMPLETE_USER_CNTX));
                if(NULL != l_user_cntx)
                {
                    l_user_cntx->pluginmgr_handle = l_pluginmgr_instance;
                    l_user_cntx->plugin_index     = l_index;
                    l_user_cntx->user_callback    = stopAcCB;
                    l_user_cntx->client_user_cntx = user_ctx;
                    status = GSA_CreateSysUtilHandle((void *)l_user_cntx, &stop_autocomplete_user_cntx_sysutil_handle);
                    if( (GSA_STATUS_OK == status) &&
                        (SYSTEMUTIL_INVALID_HANDLE != stop_autocomplete_user_cntx_sysutil_handle) )
                    {
                        (void)GSA_PLUGINMGR_INT_SemPend();
                        l_pluginmgr_instance->plugin_info[l_index].state = PLUGIN_SEARCH_STATE_STOP_INIT;
                        (void)GSA_PLUGINMGR_INT_SemPost();
                        l_pluginmgr_instance->plugin_info[l_index].stop_context_handle = (uint32_t *)GSA_PORT_malloc(sizeof(uint32_t));
                        /*To delete the systemutil handle if start CB is not called*/
                        if(NULL != l_pluginmgr_instance->plugin_info[l_index].stop_context_handle)
                        {
                            *l_pluginmgr_instance->plugin_info[l_index].stop_context_handle = stop_autocomplete_user_cntx_sysutil_handle;
                            plugin_status = l_plugin_class->xAutoCompleteStopInterface( l_pluginmgr_instance->plugin_info[l_index].plugin_search_handle,
                                                                        GSA_PLUGINMGR_StopAutoCompleteNotifyCB,
                                                                        (GSA_PLUGIN_USER_CTX)stop_autocomplete_user_cntx_sysutil_handle );
                            if(GSA_PLUGIN_STATUS_OK == plugin_status)
                            {
                                nb_stop_started_plugins++;
                                /*
                                                         * Move pluginmgr to STOP_INIT as to avoid calbacks from
                                                         * plugin as we have requested to stop them
                                                         */
                                status = GSA_STATUS_OK;
                            }
                            else
                            {
                                (void)GSA_PLUGINMGR_INT_SemPend();
                                l_pluginmgr_instance->plugin_info[l_index].state = PLUGIN_SEARCH_STATE_RUNNING;
                                (void)GSA_PLUGINMGR_INT_SemPost();
                                GSA_DBG_ERROR(("Plugin with %d index failed to start the stop operation",l_index));
                                /*Destroy the systemutil handle*/
                                (void)SYSTEMUTIL_HDL_Destroy(*(l_pluginmgr_instance->plugin_info[l_index].stop_context_handle));
                                GSA_PORT_free(l_pluginmgr_instance->plugin_info[l_index].stop_context_handle);
                                l_pluginmgr_instance->plugin_info[l_index].stop_context_handle  = NULL;
                                /* If PLUGIN fails to stop autocomplete,callback will never be invoked
                                                            so freeing the l_user_cntx here */
                                GSA_PORT_free((void *)l_user_cntx);
                            }
                        }
                    }
                }
            }
        }
    }
    else
    {
        /*Destroy the systemutil handle*/
        if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HDL_Destroy(user_ctx))
        {
            GSA_DBG_ERROR(("SYSTEMUTIL_HDL_Destroy failed"));
        }
    }

    if(!nb_stop_started_plugins)
    {
        status = GSA_STATUS_FAILED;
    }
    else if(NULL != l_pluginmgr_instance)
    {
        /* Pend on Plugin MGR Semaphore as to synchronize session MGR and PLUGIN MGR */
        (void)GSA_PLUGINMGR_INT_SemPend();
        if(l_pluginmgr_instance->session_state == GSA_PLUGINMGR_AUTOCOMPLETE_STATE_RUNNING)
        {
            l_pluginmgr_instance->session_state = GSA_PLUGINMGR_AUTOCOMPLETE_STATE_STOP_INIT;
        }
        (void)GSA_PLUGINMGR_INT_SemPost();
    }
    else
    {
        /* MISRA */
    }

    GSA_DBG_EXIT(status);
    return status;
}


/*******************************************************************************
*
*  Function Name :
*  Description   :
*
*  Parameters    :
*  Changes       : none
*  Returns       : GSA_BASIC_STATUS
*
******************************************************************************/
GSA_BASIC_STATUS GSA_PLUGINMGR_GetAutoCompleteResults( GSA_PLUGINMGR_INSTANCE pluginmgr_inst,
                                                       uint32_t sublist_id,
                                                       GSA_SYSTEM_STRING *next_char_set,
                                                       uint32_t *total_results_avail,
                                                       GSA_RESULT_SYSTEM_DLIST *sublist_result_list )
{
    GSA_BASIC_STATUS status = GSA_STATUS_INVALID_PARAM;
    GSA_PLUGINMGR_AUTOCOMPLETE_INSTANCE *l_autocomplete_inst = NULL;

    l_autocomplete_inst = GSA_PLUGINMGR_INT_DecodeUniqueHandle(pluginmgr_inst);

    if( (NULL != l_autocomplete_inst) &&
        (sublist_id <  GSA_MAX_NUM_OF_PLUGINS) )
    {
        if( PLUGIN_SEARCH_STATE_COMPLETE ==
            l_autocomplete_inst->plugin_info[sublist_id].state)
        {
            *sublist_result_list = (l_autocomplete_inst->plugin_info[sublist_id].result_items.autocomplete_result_items.result_list);
            *next_char_set          = (l_autocomplete_inst->plugin_info[sublist_id].result_items.autocomplete_result_items.next_char_set);
            *total_results_avail      = (l_autocomplete_inst->plugin_info[sublist_id].result_items.autocomplete_result_items.max_available_results);
            status = GSA_STATUS_OK;
        }
    }
    return status;
}

/*******************************************************************************
*
*  Function Name : GSA_PLUGINMGR_AUTOCOMPLETE_GetActivePlugInCnt
*  Description   : returns the number of active plug in count.
*                  if instance is not present it returns 0
*
*  Parameters    : [in] pluginmgr_inst - pluginmgr list
*                  [out]active_plugin_cnt - active plugins in the auto complete
*                       instance
*
******************************************************************************/
void GSA_PLUGINMGR_AUTOCOMPLETE_GetActivePlugInCnt(
                                      GSA_PLUGINMGR_INSTANCE  pluginmgr_inst,
                                      uint32_t               *active_plugin_cnt)
{
    GSA_PLUGINMGR_AUTOCOMPLETE_INSTANCE *l_autocomplete_inst = NULL;

    l_autocomplete_inst = GSA_PLUGINMGR_INT_DecodeUniqueHandle(pluginmgr_inst);
    if(l_autocomplete_inst != NULL)
    {
        *active_plugin_cnt  = l_autocomplete_inst->num_active_plugin;
    }
    else
    {
        *active_plugin_cnt = 0U;
    }
}

/*******************************************************************************
*
*  Function Name : GSA_PLUGINMGR_isAutoCompleteFinished
*  Description   :
*
*  Parameters    :
*  Changes       : none
*  Returns       : GSA_BASIC_STATUS
*
******************************************************************************/
GSA_BASIC_STATUS GSA_PLUGINMGR_isAutoCompleteFinished( GSA_PLUGINMGR_INSTANCE pluginmgr_inst,
                                                       bool *isComplete )
{
    GSA_BASIC_STATUS status = GSA_STATUS_INVALID_PARAM;
    GSA_PLUGINMGR_AUTOCOMPLETE_INSTANCE *l_autocomplete_inst = NULL;

    (void)GSA_PLUGINMGR_INT_SemPend();

    l_autocomplete_inst = GSA_PLUGINMGR_INT_DecodeUniqueHandle(pluginmgr_inst);
    *isComplete = FALSE;

    if((NULL != l_autocomplete_inst) &&
       (l_autocomplete_inst->session_state == GSA_PLUGINMGR_AUTOCOMPLETE_STATE_INITIALIZED))
    {
        *isComplete = TRUE;
    }

    (void)GSA_PLUGINMGR_INT_SemPost();

    return status;
}

/*******************************************************************************
*
*  Function Name : GSA_PLUGINMGR_GetNumAutoCompleteLists
*  Description   :
*
*  Parameters    :
*  Changes       : none
*  Returns       : GSA_BASIC_STATUS
*
******************************************************************************/
GSA_BASIC_STATUS GSA_PLUGINMGR_GetNumAutoCompleteLists( GSA_PLUGINMGR_INSTANCE pluginmgr_inst,
                                                        uint32_t *sublist_ids_array,
                                                        uint32_t *num_sublists)
{
    GSA_BASIC_STATUS status = GSA_STATUS_INVALID_PARAM;
    GSA_PLUGINMGR_AUTOCOMPLETE_INSTANCE *l_autocomplete_inst = NULL;
    uint32_t l_index;
    uint32_t l_list_index = 0U;

    l_autocomplete_inst = GSA_PLUGINMGR_INT_DecodeUniqueHandle(pluginmgr_inst);
    if( NULL != l_autocomplete_inst )
    {
        status = GSA_STATUS_OK;
        for(l_index = 0U; l_index < GSA_MAX_NUM_OF_PLUGINS; l_index++)
        {
            if( (GSA_ALLOCATED == l_autocomplete_inst->plugin_info[l_index].availability) &&
                (PLUGIN_SEARCH_STATE_COMPLETE == l_autocomplete_inst->plugin_info[l_index].state) )
            {
                sublist_ids_array[l_list_index] = l_index;
                l_list_index++;
            }
        }
    }
    *num_sublists = l_list_index;
    return status;
}


/*******************************************************************************
*
*  Function Name : GSA_PLUGINMGR_DestroyAutoCompleteInstance
*  Description   :
*
*  Parameters    :
*  Changes       : none
*  Returns       : GSA_BASIC_STATUS
*
******************************************************************************/
GSA_BASIC_STATUS GSA_PLUGINMGR_DestroyAutoCompleteInstance(GSA_PLUGINMGR_INSTANCE pluginmgr_instance)
{
    GSA_BASIC_STATUS status = GSA_STATUS_INVALID_PARAM;
    GSA_PLUGIN_STATUS plugin_status;
    GSA_PLUGINMGR_AUTOCOMPLETE_INSTANCE *l_pluginmgr_inst = NULL;
    GSA_PLUGINMGR_PLUGIN_INFO *l_plugin_info = NULL;
    uint32_t l_index = 0U;
    GSA_DBG_ENTER(("GSA_PLUGINMGR_DestroyAutoCompleteInstance"));

    GSA_DBG_INFO(("Value of Pluginmgr_instance = %d",pluginmgr_instance));
    l_pluginmgr_inst = GSA_PLUGINMGR_INT_DecodeUniqueHandle(pluginmgr_instance);
    if( NULL != l_pluginmgr_inst )
    {
        status = GSA_STATUS_OK;     /* This is the best I can do */
        for (l_index = 0U; l_index < GSA_MAX_NUM_OF_PLUGINS; l_index++)
        {
            if( GSA_ALLOCATED == l_pluginmgr_inst->plugin_info[l_index].availability )
            {
                l_plugin_info = &(l_pluginmgr_inst->plugin_info[l_index]);

                plugin_status = l_plugin_info->plugin_class->xDestroyAutoCompleteSession(l_plugin_info->plugin_search_handle);
                if(GSA_PLUGIN_STATUS_OK != plugin_status )
                {
                    GSA_DBG_ERROR(( "Destroying PLugin session failed for plugin with l_index = %d  source = 0x%X", l_index, l_plugin_info->search_sources));
                }

                l_pluginmgr_inst->plugin_info[l_index].availability = GSA_FREE;
            }
        }

        /* CQ 1141667 : Destroy the unique handle */
        (void)GSA_PLUGINMGR_INT_DestroyUniqueHandle(pluginmgr_instance);

        l_pluginmgr_inst->availability = GSA_FREE;
    }
    GSA_DBG_EXIT((status));
    return status;
}



/*******************************************************************************
*
*  Function Name : GSA_PLUGINMGR_StopSearch_Handler
*  Description   : Function for processing any events received from the plugins.
*
*  Parameters    : payload_type, *pHandler_param
*  Returns       : void
*
******************************************************************************/
static void GSA_PLUGINMGR_StopSearch_Handler ( GSA_INT_WORKER_THREAD_PAYLOAD_TYPE payload_type,
                                              void* pHandler_param )
{
    GSA_PLUGINMGR_STOP_SEARCH_CB_NOTIFY_PAYLOAD *l_cb_stop_handler_payld = (GSA_PLUGINMGR_STOP_SEARCH_CB_NOTIFY_PAYLOAD *)pHandler_param;
    GSA_PLUGIN_STATUS status = GSA_PLUGIN_STATUS_INVALID_PARAM;
    GSA_PLUGINMGR_STOP_CB_USER_CNTX *l_user_cntx = NULL;
    GSA_PLUGINMGR_SEARCH_INSTANCE *l_pluginmgr_instance = NULL;
    GSA_PLUGINMGR_PLUGIN_INFO *l_reporting_plugin = NULL;
    SYSTEM_STATUS util_status = SYSTEMUTIL_STATUS_FAILED;

    GSA_PLUGINMGR_SEARCH_STOP_HANDLER_PARAM *l_stop_handler_param = NULL;

    GSA_DBG_ENTER(("GSA_PLUGINMGR_StopSearch_Handler"));

    payload_type = payload_type; /* PC Lint */

    if(NULL != l_cb_stop_handler_payld)
    {
        util_status = SYSTEMUTIL_HDL_GetObject(l_cb_stop_handler_payld->user_cntx, (void **) &l_user_cntx);

        if( (SYSTEMUTIL_STATUS_OK == util_status) && (NULL != l_user_cntx) )
        {
            status = GSA_PLUGIN_STATUS_NOT_OK;
            l_pluginmgr_instance = (GSA_PLUGINMGR_SEARCH_INSTANCE *)l_user_cntx->pluginmgr_instance;
            if( NULL != l_pluginmgr_instance )
            {
                if( l_user_cntx->plugin_index < GSA_MAX_NUM_OF_PLUGINS )
                {
                    l_reporting_plugin = &(l_pluginmgr_instance->plugin_info[l_user_cntx->plugin_index]);

                    if( GSA_PLUGIN_SEARCH_STATUS_INTERRUPTED == l_cb_stop_handler_payld->search_status)
                    {
                        l_reporting_plugin->state = PLUGIN_SEARCH_STATE_INTERRUPTED;
                    }
                    else
                    {
                        /* Am still making it as interrupted, for simplicity, change if really reqd */
                        l_reporting_plugin->state = PLUGIN_SEARCH_STATE_INTERRUPTED;
                        GSA_DBG_ERROR(("Reporting unexpected status. Status = %d", l_cb_stop_handler_payld->search_status));
                    }

                    if(NULL != l_reporting_plugin->start_context_handle)
                    {
                        /*Destroying the systemutil handle if we couldn't destroy it in case Start CB didn't come may
                        be due to time out or any other factor*/
                        if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HDL_Destroy(*(l_reporting_plugin->start_context_handle)))
                        {
                            GSA_DBG_ERROR(("SYSTEMUTIL_HDL_Destroy failed"));
                        }
                        GSA_PORT_free(l_reporting_plugin->start_context_handle);
                        l_reporting_plugin->start_context_handle = NULL;
                    }

                    l_stop_handler_param = GSA_PORT_malloc(sizeof(GSA_PLUGINMGR_SEARCH_STOP_HANDLER_PARAM));
                    if(NULL != l_stop_handler_param)
                    {
                        l_stop_handler_param->pluginmgr_instance = l_pluginmgr_instance;

                        GSA_PLUGINMGR_NotifyStopSearchHandler( GSA_INT_WORKER_THREAD_PAYLOAD_TYPE_STOP_SEARCH,
                                                                (void *) l_stop_handler_param );
                        status = GSA_PLUGIN_STATUS_OK;
                    }

                    if(NULL != l_reporting_plugin->stop_context_handle)
                    {
                        GSA_PORT_free(l_reporting_plugin->stop_context_handle);
                        l_reporting_plugin->stop_context_handle = NULL;
                    }
                }
            }

            /*Destroy the systemutil handle*/
            if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HDL_Destroy(l_cb_stop_handler_payld->user_cntx))
            {
                GSA_DBG_ERROR(("SYSTEMUTIL_HDL_Destroy failed"));
            }

            GSA_PORT_free(l_user_cntx);
        }

        /*Free memory allocated for pHandler_param in GSA_PLUGINMGR_StopSearchCBFn() */
        GSA_PORT_free(l_cb_stop_handler_payld);
        l_cb_stop_handler_payld = NULL;
    }

    GSA_DBG_EXIT((status));
    return;
}

/*******************************************************************************
*
*  Function Name : GSA_PLUGINMGR_NotifyStopSearchHandler
*  Description   : GSA event handler for processing stop notification from any
*                  plugins and notifying session mgr.
*
*  Parameters    : payload_type, *pHandler_param
*  Returns       : void
*
******************************************************************************/
static void GSA_PLUGINMGR_NotifyStopSearchHandler( GSA_INT_WORKER_THREAD_PAYLOAD_TYPE payload_type,
                                              void* pHandler_param )
{
    GSA_PLUGINMGR_SEARCH_STOP_HANDLER_PARAM *l_stop_handler_param = (GSA_PLUGINMGR_SEARCH_STOP_HANDLER_PARAM *)pHandler_param;
    GSA_PLUGINMGR_SEARCH_INSTANCE *l_pluginmgr_instance = NULL;
    uint32_t l_index;
    GSA_PLUGINMGR_INSTANCE unique_handle = 0U;

    GSA_DBG_ENTER(("GSA_PLUGINMGR_NotifyStopSearchHandler"));

    payload_type = payload_type; /* PC Lint */

    if(NULL != l_stop_handler_param)
    {
        l_pluginmgr_instance = (GSA_PLUGINMGR_SEARCH_INSTANCE *)l_stop_handler_param->pluginmgr_instance;
        if(NULL != l_pluginmgr_instance)
        {
            /* Check if all the plugins have stopped(Not running), if so inform the client */
            for(l_index = 0U; l_index < GSA_MAX_NUM_OF_PLUGINS; l_index++)
            {
                if( (PLUGIN_SEARCH_STATE_STOP_INIT == l_pluginmgr_instance->plugin_info[l_index].state) &&
                    (GSA_ALLOCATED == l_pluginmgr_instance->plugin_info[l_index].availability) )
                {/* If you find any allocated plugin-in still in running state,
                    break and don't inform client */
                    break;
                }
            }

            if( l_index >= GSA_MAX_NUM_OF_PLUGINS )
            {/* OK, the loop completed => No plugins are running, now can inform client */

                /* Get the unique handle, b'coz session_mgr was given Unique handle */
                unique_handle = GSA_PLUGINMGR_INT_GetUniqueHandleFromRealHandle((void *) l_pluginmgr_instance);

                /* Call Stop callback */
                /*CQ:986439 - Crash seen in GSA becasue of not NULL check*/
                if(NULL != l_pluginmgr_instance->callbacks.search_stop_CB)
                {
                    (void)l_pluginmgr_instance->callbacks.search_stop_CB( unique_handle,
                                                                GSA_SEARCH_STOP_SUCCESS,
                                                                l_pluginmgr_instance->user_cntx.search_stop_user_cntx);
                }
                /* What if some plugin never comes back? Shall I use timer??? */
            }
            else
            {
                GSA_DBG_ERROR(("some plugins are not stoped the search.. can not stop"));
            }
        }

        /* Free memory allocated for pHandler_param in GSA_PLUGINMGR_StopSearch_Handler(). */
        GSA_PORT_free(l_stop_handler_param);
    }

    GSA_DBG_EXIT(0);
    return;
}


/*******************************************************************************
*
*  Function Name : GSA_PLUGINMGR_StopSearchCBFn
*  Description   :
*
*  Parameters    :
*  Changes       : none
*  Returns       : void
*
******************************************************************************/
static GSA_PLUGIN_STATUS GSA_PLUGINMGR_StopSearchCBFn ( GSA_PLUGIN_SEARCH_HANDLE search_handle,
                                                        GSA_PLUGIN_SEARCH_STATUS search_status,
                                                        GSA_PLUGIN_USER_CTX user_ctx )
{
    GSA_PLUGIN_STATUS status = GSA_PLUGIN_STATUS_INVALID_PARAM;
    GSA_INT_WORKER_THREAD_PAYLOAD l_worker_payload;
    GSA_PLUGINMGR_STOP_SEARCH_CB_NOTIFY_PAYLOAD *l_stop_search_cb_payload = NULL;

    GSA_DBG_ENTER(("GSA_PLUGINMGR_StopSearchCBFn"));

    search_handle = search_handle; /* PC Lint */

    l_stop_search_cb_payload = (GSA_PLUGINMGR_STOP_SEARCH_CB_NOTIFY_PAYLOAD *)
                            GSA_PORT_malloc (sizeof(GSA_PLUGINMGR_STOP_SEARCH_CB_NOTIFY_PAYLOAD));

    if(NULL != l_stop_search_cb_payload)
    {
        l_stop_search_cb_payload->user_cntx       = user_ctx;
        l_stop_search_cb_payload->search_status   = search_status;

        l_worker_payload.type           = GSA_INT_WORKER_THREAD_PAYLOAD_TYPE_STOP_SEARCH;
        l_worker_payload.pHandler_param = l_stop_search_cb_payload;
        l_worker_payload.handler        = GSA_PLUGINMGR_StopSearch_Handler;

        if(GSA_STATUS_OK == GSA_TASK_PostNewWork ( &l_worker_payload ))
        {
            status = GSA_PLUGIN_STATUS_OK;
        }
        else
        {
            /*Free memory allocated for pHandler_param */
            GSA_PORT_free(l_stop_search_cb_payload);
        }
    }

    GSA_DBG_EXIT((status));
    return status;
}



/*******************************************************************************
*
*  Function Name : GSA_PLUGINMGR_StopSearch
*  Description   :
*
*  Parameters    :
*  Changes       : none
*  Returns       : void
*
******************************************************************************/
GSA_BASIC_STATUS GSA_PLUGINMGR_StopSearch ( __IN__ GSA_PLUGINMGR_INSTANCE     plugin_mgr_instance,
                                            __IN__ GSA_PLUGINMGR_StopSearchCB stopSearchCB,
                                            __IN__ GSA_USER_COOKIE            user_cntxt)
{
    GSA_BASIC_STATUS status = GSA_STATUS_INVALID_PARAM;
    GSA_PLUGIN_STATUS plugin_status = GSA_PLUGIN_STATUS_OK;
    GSA_PLUGINMGR_SEARCH_INSTANCE *l_pluginmgr_instance = NULL;
    GSA_PLUGINMGR_STOP_CB_USER_CNTX *l_stop_user_cntx;
    GSA_PLUGINMGR_SEARCH_STOP_HANDLER_PARAM *l_stop_handler_param = NULL;   /* Used if required to post notification directly to Handler */
    GSA_INT_WORKER_THREAD_PAYLOAD  l_worker_thrd_paylaod;
    uint32_t                       l_index;
    int                            count = 0;
    SYSTEMUTIL_HDL_Handle_t        stop_search_user_cntx_sysutil_handle = SYSTEMUTIL_INVALID_HANDLE;

    GSA_DBG_ENTER(("GSA_PLUGINMGR_StopSearch"));

    l_pluginmgr_instance = GSA_PLUGINMGR_INT_DecodeUniqueHandle(plugin_mgr_instance);
    if( NULL != l_pluginmgr_instance )
    {
        status = GSA_STATUS_OK;
        l_pluginmgr_instance->user_cntx.search_stop_user_cntx = user_cntxt;
        l_pluginmgr_instance->callbacks.search_stop_CB        = stopSearchCB;

        for(l_index = 0U; l_index < GSA_MAX_NUM_OF_PLUGINS; l_index++)
        {
            if( (GSA_ALLOCATED == l_pluginmgr_instance->plugin_info[l_index].availability) &&
                ((PLUGIN_SEARCH_STATE_RUNNING == l_pluginmgr_instance->plugin_info[l_index].state ) ||
                (PLUGIN_SEARCH_STATE_UNKNOWN_SIZE == l_pluginmgr_instance->plugin_info[l_index].state )))
            {
                if( NULL != l_pluginmgr_instance->plugin_info[l_index].plugin_class->xStopSearchInterface)
                {
                    l_stop_user_cntx = GSA_PORT_malloc(sizeof(GSA_PLUGINMGR_STOP_CB_USER_CNTX ));

                    if(NULL != l_stop_user_cntx)
                    {
                        l_stop_user_cntx->pluginmgr_instance = l_pluginmgr_instance;
                        l_stop_user_cntx->plugin_index       = l_index;
                        status = GSA_CreateSysUtilHandle((void *)l_stop_user_cntx, &stop_search_user_cntx_sysutil_handle);
                        if ((GSA_STATUS_OK == status) &&
                                (SYSTEMUTIL_INVALID_HANDLE != stop_search_user_cntx_sysutil_handle))
                        {
                            l_pluginmgr_instance->plugin_info[l_index].state = PLUGIN_SEARCH_STATE_STOP_INIT;
                            l_pluginmgr_instance->plugin_info[l_index].stop_context_handle = (SYSTEMUTIL_HDL_Handle_t *)GSA_PORT_malloc(sizeof(SYSTEMUTIL_HDL_Handle_t));
                            /* To delete the systemutil handle if start CB is not called */
                            if (NULL != l_pluginmgr_instance->plugin_info[l_index].stop_context_handle)
                            {
                                *l_pluginmgr_instance->plugin_info[l_index].stop_context_handle = stop_search_user_cntx_sysutil_handle;
                                plugin_status = l_pluginmgr_instance->plugin_info[l_index].plugin_class->xStopSearchInterface( l_pluginmgr_instance->plugin_info[l_index].plugin_search_handle,
                                                                                                                          GSA_PLUGINMGR_StopSearchCBFn,
                                                                                                                          (GSA_PLUGIN_USER_CTX)stop_search_user_cntx_sysutil_handle );
                                count++;
                                status = GSA_PLUGINMGR_INT_ConvertPluginStatusToGSAStatus(plugin_status);
                                if (status != GSA_STATUS_OK)
                                {
                                    l_pluginmgr_instance->plugin_info[l_index].state = PLUGIN_SEARCH_STATE_RUNNING;
                                    /*Destroy the systemutil handle*/
                                    if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HDL_Destroy(stop_search_user_cntx_sysutil_handle))
                                    {
                                        GSA_DBG_ERROR(("SYSTEMUTIL_HDL_Destroy failed"));
                                    }

                                    GSA_PORT_free(l_pluginmgr_instance->plugin_info[l_index].stop_context_handle);
                                    GSA_PORT_free((void *)l_stop_user_cntx);
                                    l_pluginmgr_instance->plugin_info[l_index].stop_context_handle = NULL;
                                }
                            }
                        }
                    }
                }
            }
        }

        if( (0 == count) &&
            (NULL != stopSearchCB))
        {
            /*Stop initiated in none. SO, give callback here itself*/
            l_stop_handler_param = (GSA_PLUGINMGR_SEARCH_STOP_HANDLER_PARAM *)
                                        GSA_PORT_malloc(sizeof(GSA_PLUGINMGR_SEARCH_STOP_HANDLER_PARAM));
            if(NULL != l_stop_handler_param)
            {
                l_stop_handler_param->pluginmgr_instance = l_pluginmgr_instance;

                l_worker_thrd_paylaod.type           = GSA_INT_WORKER_THREAD_PAYLOAD_TYPE_STOP_SEARCH;
                l_worker_thrd_paylaod.pHandler_param = l_stop_handler_param;
                l_worker_thrd_paylaod.handler        = GSA_PLUGINMGR_NotifyStopSearchHandler;

                (void)GSA_TASK_PostNewWork ( &l_worker_thrd_paylaod );
            }
        }
    }
    GSA_DBG_EXIT((status));
    return status;
}


/*******************************************************************************
*
*  Function Name : GSA_PLUGINMGR_DestroyInstance
*  Description   :
*
*  Parameters    :
*  Changes       : none
*  Returns       : void
*
******************************************************************************/
GSA_BASIC_STATUS GSA_PLUGINMGR_DestroyInstance (__IN__ GSA_PLUGINMGR_INSTANCE pPlugin_mgr_instance)
{
    GSA_BASIC_STATUS status = GSA_STATUS_INVALID_PARAM;
    GSA_PLUGIN_STATUS plugin_status = GSA_PLUGIN_STATUS_NOT_OK;
    GSA_PLUGINMGR_SEARCH_INSTANCE *l_pluginmgr_instance = NULL;
    GSA_PLUGINMGR_PLUGIN_INFO  *l_plugin_info = NULL;           /* For readability */
    uint32_t l_index;

    GSA_DBG_ENTER(("GSA_PLUGINMGR_DestroyInstance"));

    plugin_status = plugin_status; /* To remove PC lint Warning */
    l_pluginmgr_instance = GSA_PLUGINMGR_INT_DecodeUniqueHandle(pPlugin_mgr_instance);
    if( NULL != l_pluginmgr_instance )
    {
        status = GSA_STATUS_OK;

        /* Destroy search instances of all the plugins used */
        for( l_index = 0U; l_index < GSA_MAX_NUM_OF_PLUGINS; l_index++ )
        {
            l_plugin_info = &(l_pluginmgr_instance->plugin_info[l_index]);

            if( GSA_ALLOCATED == l_plugin_info->availability )
            {
                if ((PLUGIN_SEARCH_STATE_RUNNING != l_plugin_info->state) &&
                    (PLUGIN_SEARCH_STATE_STOP_INIT != l_plugin_info->state)) /* To avoid crash, Null check is added (CQ01143779) */
                {
                    /* Destroy the sessions of all the plugins allocated. */
                    /* If search hook interface has failed then search handle will be invalid.
                       The plugin info will be still allocated which needs to be reset.
                       So Close hook function should be called only if search handle is valid.*/
                    if(GSA_INVALID_HANDLE != l_plugin_info->plugin_search_handle)
                    {
                        plugin_status  = l_plugin_info->plugin_class->xCloseSearchInterface(l_plugin_info->plugin_search_handle);

                        GSA_DBG_INFO(("Closing Plugin handling source(s) = 0x%X. Status = %d", l_plugin_info->search_sources, plugin_status));
                    }

                    if((PLUGIN_SEARCH_STATE_UNKNOWN_SIZE == l_plugin_info->state) ||
                        (PLUGIN_SEARCH_STATE_INTERRUPTED == l_plugin_info->state))
                    {
                        (void)GSA_PLUGINMGR_INT_SemPend();
                        if(NULL != l_plugin_info->start_search_user_cntxt)
                        {
                            GSA_PORT_free((void *)l_plugin_info->start_search_user_cntxt);
                            l_plugin_info->start_search_user_cntxt = NULL;
                        }
                        (void)GSA_PLUGINMGR_INT_SemPost();
                    }
                    l_plugin_info->availability = GSA_FREE;
                }
                else
                {
                    status = GSA_STATUS_ILLEGAL_OPERATION;
                    GSA_DBG_ERROR(("Destroy Instance interrupted due to an Illegal Operation: Trying to close a running plug-in with index: %d and source masks handling: %d",
                                    l_index,l_plugin_info->search_sources));
                    break;
                }
            }
        }

        if (status == GSA_STATUS_OK)
        {
            /* Destroy/Deregister the unique handle */
            (void)GSA_PLUGINMGR_INT_DestroyUniqueHandle(pPlugin_mgr_instance);

            /* Now finally reset the pluginmgr instance */
            (void)GSA_PORT_memset( l_pluginmgr_instance, 0, sizeof(GSA_PLUGINMGR_SEARCH_INSTANCE));
            l_pluginmgr_instance->availability = GSA_FREE;
        }
    }

    GSA_DBG_EXIT((status));
    return status;
}


/*
        AutoComplete related Functions go here
*/

/*******************************************************************************
*
*  Function Name : GSA_PLUGINMGR_INT_GenerateClientSearchStatus
*  Description   :
*
*  Parameters    :
*  Changes       : none
*  Returns       : void
*
******************************************************************************/
/* Utility Function */
static GSA_SEARCH_STATUS GSA_PLUGINMGR_INT_GenerateClientSearchStatus (const GSA_PLUGINMGR_SEARCH_INSTANCE *l_pluginmgr_instance)
{
/*
    Send GSA_SEARCH_STATUS_IN_PROGRESS   => Some of the plugins are in RUNNING state.
    Send GSA_SEARCH_STATUS_FAILED   => All the plugins are in failed state.
    Send GSA_SEARCH_STATUS_COMPLETE => If not all of them are failed and none of them are in RUNNING state

    This is what current requirement says, if that changes, change this function
    accordingly, Best Of Luck
*/
    uint32_t l_index = 0U;
    GSA_SEARCH_STATUS gsa_search_status = GSA_SEARCH_STATUS_INITIATED;  /* Init to default status */

    /* Lets see if All Plugins have replied */
    if( l_pluginmgr_instance->num_running_plugins > 0U)
    {
        gsa_search_status = GSA_SEARCH_STATUS_IN_PROGRESS;
    }

    /* Please check if We need to inform Client UNKNOWN */
    if(GSA_SEARCH_STATUS_IN_PROGRESS == gsa_search_status)
    {
        for( l_index =0U; l_index < GSA_MAX_NUM_OF_PLUGINS; l_index++ )
        {
            /* If one plugin has state unknown And other plugin have replied COMLETE/FAILED
            Please report to Appliction as GSA_SEARCH_STATUS_UNKNOWN
            If even one plugin is partial report IN_PROGRESS*/

            gsa_search_status = GSA_SEARCH_STATUS_UNKNOWN;
            if( (GSA_ALLOCATED == l_pluginmgr_instance->plugin_info[l_index].availability) &&
                ( PLUGIN_SEARCH_STATE_RUNNING == l_pluginmgr_instance->plugin_info[l_index].state) )
            {
                gsa_search_status = GSA_SEARCH_STATUS_IN_PROGRESS;
                break;
            }
        }
    }

    if(GSA_SEARCH_STATUS_INITIATED == gsa_search_status)
    {/* None are running - So, check if its Complete/Failed */

        /* Check if this is a Failed case, or else it will be termed Running */
        gsa_search_status = GSA_SEARCH_STATUS_COMPLETE;
        for( l_index =0U; l_index < GSA_MAX_NUM_OF_PLUGINS; l_index++ )
        {
            if( (GSA_ALLOCATED == l_pluginmgr_instance->plugin_info[l_index].availability) &&
                ( PLUGIN_SEARCH_STATE_FAILED != l_pluginmgr_instance->plugin_info[l_index].state) )
            {
                break;
            }
        }
        if(l_index >= GSA_MAX_NUM_OF_PLUGINS)
        {
            /* Completed loop means, all of the allocated plugins have failed
               or else previously initialized value of GSA_SEARCH_STATUS_COMPLETE remains*/
            gsa_search_status = GSA_SEARCH_STATUS_FAILED;
        }
    }
    return gsa_search_status;
}


/*******************************************************************************
*
*  Function Name : GSA_PLUGINMGR_CreateSyncSem
*  Description   :
*
*  Parameters    :
*  Changes       : none
*  Returns       : void
*
******************************************************************************/
GSA_BASIC_STATUS GSA_PLUGINMGR_CreateSyncSem( void )
{
    GSA_BASIC_STATUS status = GSA_STATUS_NOT_OK;

    status = GSA_PORT_CreateSyncSem(&f_gsa_pluginmgr_sem);

    return status;
}

/*******************************************************************************/
GSA_BASIC_STATUS GSA_PLUGINMGR_DestroySyncSem( void )
{
    GSA_BASIC_STATUS status = GSA_STATUS_NOT_OK;

    status = GSA_PORT_DestroySyncSem(&f_gsa_pluginmgr_sem);

    return status;
}

/********************************************************************************/


/****************************************************************************
*
*  Function Name : GSA_PLUGINMGR_INT_DestroyUniqueHandle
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
static GSA_BASIC_STATUS GSA_PLUGINMGR_INT_SemPend( void )
{
    GSA_BASIC_STATUS status = GSA_STATUS_OK;
    SYSTEM_STATUS sys_status;

    GSA_DBG_ENTER(("GSA_PLUGINMGR_INT_SemPend"));
    sys_status = SYSTEMUTIL_THR_MutexLock(&f_gsa_pluginmgr_sem);
    if(SYSTEMUTIL_STATUS_OK != sys_status)
    {
        GSA_DBG_ERROR(("Pending on f_gsa_pluginmgr_sem returned sys_status = 0x%X\n", sys_status));
        status = GSA_STATUS_NOT_OK;
    }
    GSA_DBG_EXIT(status);
    return status;
}



/****************************************************************************
*
*  Function Name : GSA_PLUGINMGR_INT_DestroyUniqueHandle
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
static GSA_BASIC_STATUS GSA_PLUGINMGR_INT_SemPost( void )
{

    GSA_BASIC_STATUS status = GSA_STATUS_OK;
    SYSTEM_STATUS sys_status;

    GSA_DBG_ENTER(("GSA_PLUGINMGR_INT_SemPost"));
    sys_status = SYSTEMUTIL_THR_MutexUnlock(&f_gsa_pluginmgr_sem);
    if(SYSTEMUTIL_STATUS_OK != sys_status)
    {
        GSA_DBG_ERROR(("Pending on f_gsa_pluginmgr_sem returned error\n"));
        status = GSA_STATUS_NOT_OK;
    }
    GSA_DBG_EXIT(status);
    return status;
}

/******************************************************************************/
static GSA_BASIC_STATUS GSA_PLUGINMGR_INT_SetAutocompleteConfig( GSA_PLUGINMGR_AUTOCOMPLETE_INSTANCE *l_ac_pluginmgr_instance,
                                                          GSA_PARAMETER_BAG param_bag )
{
    GSA_BASIC_STATUS status = GSA_STATUS_INVALID_PARAM;
    GSA_PARAMETER_BAG_PARAMETER l_parameter;

    if( NULL != l_ac_pluginmgr_instance )
    {
        l_parameter.type                    = GSA_PARAM_TYPE_AUTOCOMPLETE_CONFIGURATION;
        l_parameter.sources                 = GSA_SEARCH_SOURCE_ALL;
        l_parameter.validity                = GSA_PARAMETER_INVALID;
        l_parameter.data.aggr_data.pData    = &(l_ac_pluginmgr_instance->config_info);
        l_parameter.data.aggr_data.data_len = sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS);

        status = GSA_PARAMMGR_ParameterBagGetParameter( param_bag,
                                                        &l_parameter,
                                                        1 );
        if( ( GSA_PARAMETER_INVALID == l_parameter.validity ) )
        {/* If fails for god knows what, stick to the default value. */
            status = GSA_STATUS_OK;
            l_ac_pluginmgr_instance->config_info.max_results = GSA_PLUGINMRG_AUTOCOMPLETE_DEFAULT_MAX_RESULT;
            l_ac_pluginmgr_instance->config_info.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
            l_ac_pluginmgr_instance->config_info.search_lang = GSA_SEARCH_LANGUAGE_UNDEF;
            l_ac_pluginmgr_instance->config_info.char_encoding = GSA_SEARCH_CHAR_ENCODING_UNDEF;
        }
        status = GSA_STATUS_OK;
    }
    return status;      /* Yes this is a tautology :) */
}

/*********************************************************************************/
void* GSA_PLUGINMGR_API_GetMemory(GSA_MEM_TYPE mem_type,
                                                                  uint32_t Num)
{
    void *p_result= NULL;

    p_result = GSA_INT_GetMemory( mem_type,Num);
    return p_result;
}
/*********************************************************************************/
GSA_BASIC_STATUS GSA_PLUGINMGR_RetrieveSourceErrorInfo(GSA_PLUGINMGR_INSTANCE pluginmgr_instance ,
                                                    GSA_SEARCH_SOURCE_MASK *source_mask)
{
    uint32_t l_index;
    GSA_BASIC_STATUS status = GSA_STATUS_INVALID_PARAM;
    GSA_PLUGINMGR_SEARCH_INSTANCE *l_pluginmgr_instance = NULL;

    GSA_DBG_ENTER(("GSA_PLUGINMGR_RetrieveSourceErrorInfo"));

    l_pluginmgr_instance = (GSA_PLUGINMGR_SEARCH_INSTANCE*)GSA_PLUGINMGR_INT_DecodeUniqueHandle( pluginmgr_instance );

    if(NULL != l_pluginmgr_instance)
    {
        (void)GSA_PLUGINMGR_INT_SemPend();

        *source_mask = 0x0U;

        for( l_index = 0U; l_index < GSA_MAX_NUM_OF_PLUGINS; l_index++ )
        {
            if(PLUGIN_SEARCH_STATE_FAILED == l_pluginmgr_instance->plugin_info[l_index].state)
            {
                *source_mask = ((*source_mask) | (l_pluginmgr_instance->plugin_info[l_index].search_sources));
            }
        }

        GSA_DBG_INFO(("The value of source mask is = 0x%X", *source_mask));

        status = GSA_STATUS_OK;

        (void)GSA_PLUGINMGR_INT_SemPost();

    }
    return status;
}

GSA_API_STATUS GSA_PLUGINMGR_API_GetParameterBagHandle (GSA_PLUGIN_HANDLE plugin_handle,
                                                        GSA_PLUGIN_HANDLE plugin_session_handle,
                                                        GSA_OPERATION_TYPE operation_type,
                                                        GSA_PARAMETER_BAG *param_bag)
{
    GSA_BASIC_STATUS status = GSA_STATUS_INVALID_PARAM;
    uint32_t session_index = 0U;
    uint32_t plugin_index = 0U;
    GSA_PLUGINMGR_AUTOCOMPLETE_INSTANCE *autocomplete_pluginmgr_instance = NULL ;
    GSA_PLUGINMGR_SEARCH_INSTANCE *search_pluginmgr_instance = NULL;
    GSA_PLUGINMGR_QUERY_INSTANCE *query_pluginmgr_instance = NULL;

    GSA_DBG_ENTER(("GSA_PLUGINMGR_API_GetParameterBagHandle"));
    GSA_DBG_INFO(("plugin handle is = 0x%x, the plugin session handle is 0x%x and the operation type is %d ", plugin_handle,plugin_session_handle,operation_type));

    if( (param_bag != NULL))
    {
        switch(operation_type)
        {
            case GSA_OPERATION_TYPE_AUTOCOMPLETE :
            {

                for(session_index = 0U; session_index < GSA_MAX_AUTOCOMPLETE_SESSIONS; session_index++)
                {
                    autocomplete_pluginmgr_instance = &f_gsa_pluginmgr_autocomplete_instance[session_index];

                    for(plugin_index = 0U; plugin_index < GSA_MAX_NUM_OF_PLUGINS; plugin_index++)
                    {
                        if((autocomplete_pluginmgr_instance->plugin_info[plugin_index].plugin_search_handle == plugin_session_handle) &&
                            (autocomplete_pluginmgr_instance->plugin_info[plugin_index].plugin_register_handle == plugin_handle))
                        {
                            *param_bag = autocomplete_pluginmgr_instance->criteria;
                            GSA_DBG_INFO(("GSA_OPERATION_TYPE_AUTOCOMPLETE Param_bag Handle : %d ",*param_bag));
                            status = GSA_STATUS_OK;
                            break;
                        }
                    }
                    if( status == GSA_STATUS_OK)
                    {
                        break;
                    }
                }
                break;
            }
            case GSA_OPERATION_TYPE_SEARCH :
            {

                for(session_index = 0U; session_index < GSA_MAX_SEARCH_SESSIONS; session_index++)
                {
                    search_pluginmgr_instance = &f_gsa_pluginmgr_search_instance[session_index];

                    for(plugin_index = 0U; plugin_index < GSA_MAX_NUM_OF_PLUGINS; plugin_index++)
                    {
                        if((search_pluginmgr_instance->plugin_info[plugin_index].plugin_search_handle == plugin_session_handle) &&
                            (search_pluginmgr_instance->plugin_info[plugin_index].plugin_register_handle == plugin_handle))
                        {
                            *param_bag = search_pluginmgr_instance->criteria;
                            GSA_DBG_INFO(("GSA_OPERATION_TYPE_SEARCH Param_bag Handle : %d",*param_bag));
                            status = GSA_STATUS_OK;
                            break;
                        }
                    }
                    if( status == GSA_STATUS_OK)
                    {
                        break;
                    }
                }
                break;
            }
            case GSA_OPERATION_TYPE_QUERY_PARAMETER :
            {

                for(session_index = 0U; session_index < GSA_MAX_QUERY_SESSIONS; session_index++)
                {
                    query_pluginmgr_instance = &f_gsa_pluginmgr_query_instance[session_index];

                    for(plugin_index = 0U; plugin_index < GSA_MAX_NUM_OF_PLUGINS; plugin_index++)
                    {
                        if((query_pluginmgr_instance->plugin_info[plugin_index].plugin_search_handle == plugin_session_handle) &&
                            (query_pluginmgr_instance->plugin_info[plugin_index].plugin_register_handle == plugin_handle))
                        {
                            *param_bag = query_pluginmgr_instance->criteria;
                            GSA_DBG_INFO(("GSA_OPERATION_TYPE_QUERY Param_bag Handle : %d",*param_bag));
                            status = GSA_STATUS_OK;
                            break;
                        }
                    }
                    if( status == GSA_STATUS_OK)
                    {
                        break;
                    }
                }
            break;
            }
            default :
            {
                GSA_DBG_ERROR(("Operation type not valid \n"));
                break;
            }
        }
    }
    else
    {
        GSA_DBG_ERROR(("Handle not valid \n"));
    }

    return  (SYSTEM_MAKE_COMPONENT_STATUS(GSA_COMP_ID, GSA_IF_ID, GSA_INT_Get_Severity(status),status));
}

/*******************************************************************************
*
*  Function Name :  GSA_PLUGINMGR_GetAutocompleteConfig
*
*******************************************************************************/
/*!
*  \brief           This function is useful in providing autocomplete configuration
*                   stored in plugin mgr autocomplete instance.
*
*  \param[in]       pluginmgr_instance_hdl - Plugin mgr autocomplete instance handle
*  \param[out]      ac_config - Reference to autocomplete configuration structure to
*                               be updated
*
*  \return          GSA_STATUS_NOT_OK - failure
*                   GSA_STATUS_OK - successful
*
*******************************************************************************/
GSA_BASIC_STATUS GSA_PLUGINMGR_GetAutocompleteConfig(GSA_PLUGIN_AUTOCOMPLETE_HANDLE pluginmgr_instance_hdl,
                                                     GSA_AUTOCOMPLETE_CONFIGURATIONS *ac_config)
{
    GSA_BASIC_STATUS status = GSA_STATUS_NOT_OK;
    GSA_PLUGINMGR_AUTOCOMPLETE_INSTANCE *l_pluginmgr_instance = NULL;

    GSA_DBG_ENTER(("GSA_PLUGINMGR_GetAutocompleteConfig"));

    l_pluginmgr_instance = GSA_PLUGINMGR_INT_DecodeUniqueHandle(pluginmgr_instance_hdl);

    if((NULL != l_pluginmgr_instance) &&
       (NULL != ac_config))

    {
        memcpy(ac_config, &(l_pluginmgr_instance->config_info), sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS));
        status = GSA_STATUS_OK;
    }

    GSA_DBG_EXIT(status);
    return(status);
}



/*******************************************************************************
*
*  Function Name : GSA_PLUGIN_API_GetVersionNum
*
*******************************************************************************/
/*!
  \brief This API is used to get the version of the current GSA.

  \param[out] pMajor_ver_num Pointer to major version number.
  \param[out] pMinor_ver_num Pointer to the minor version number

  \return GSA_API_STATUS_OK               On successful execution.
  \return GSA_API_STATUS_FAILED           For any other error
*/

GSA_PLUGIN_STATUS GSA_PLUGINMGR_API_GetVersionNum (uint32_t *pMajor_ver_num,
                                                   uint32_t *pMinor_ver_num)
{
    GSA_PLUGIN_STATUS ret_status = GSA_PLUGIN_STATUS_UNDEF;

    if((NULL == pMajor_ver_num )||( NULL == pMinor_ver_num))
    {
        ret_status = GSA_PLUGIN_STATUS_INVALID_PARAM;
    }
    else
    {
        /*Just to keep client using this API happy*/
        *pMajor_ver_num = 0U;
        *pMinor_ver_num = 0U;

        /* Return status okay*/
        ret_status = GSA_PLUGIN_STATUS_OK;
    }

    return ret_status;

}

/****************************************************************************
*
*  Function Name : GSA_PLUGINMGR_DestroyStopAutoCompleteResults
*
******************************************************************************/
/*!
*  \brief    This function will destory the Dlist already given by plugins when STOP is called by client.
*            The plugin which has already replied successfully
*            will have plugin state = PLUGIN_SEARCH_STATE_COMPLETE
*
*  \param[in]plugin_mgr_inst
*  \return GSA_STATUS_OK                    on successful execution.
*  \return GSA_API_STATUS_INVALID_PARAM     if the input parameters (plugin_mgr_inst) is NULL.
*
******************************************************************************/

GSA_BASIC_STATUS GSA_PLUGINMGR_DestroyStopAutoCompleteResults( GSA_PLUGINMGR_INSTANCE plugin_mgr_inst)
{
    GSA_BASIC_STATUS status = GSA_STATUS_OK;
    GSA_PLUGINMGR_AUTOCOMPLETE_INSTANCE *l_pluginmgr_instance = NULL;
    uint32_t l_index;
    SYSTEM_STATUS sys_status;

    GSA_DBG_ENTER(("GSA_PLUGINMGR_DestroyStopAutoCompleteResults"));

    l_pluginmgr_instance = GSA_PLUGINMGR_INT_DecodeUniqueHandle(plugin_mgr_inst);
    if( NULL != l_pluginmgr_instance )
    {
        for( l_index = 0U; l_index < GSA_MAX_NUM_OF_PLUGINS; l_index++ )
        {
            if( (GSA_ALLOCATED == l_pluginmgr_instance->plugin_info[l_index].availability ) &&
                (PLUGIN_SEARCH_STATE_COMPLETE == l_pluginmgr_instance->plugin_info[l_index].state) )
            {
                GSA_DBG_INFO(("Plugin:%d is in state PLUGIN_SEARCH_STATE_COMPLETE,so need to delete the nodes &  DLIST", l_index));
                GSA_INT_DestroyDListResultsAndDList(l_pluginmgr_instance->plugin_info[l_index].result_items.autocomplete_result_items.result_list, GSA_RESULT_TYPE_AUTOCOMPLETE_RESULT_ELEM);
                if(SYSTEMSTRING_NULL_HANDLE != l_pluginmgr_instance->plugin_info[l_index].result_items.autocomplete_result_items.next_char_set)
                {
                    sys_status = SYSTEMSTRING_Destroy((SYSTEMSTRING_Handle )l_pluginmgr_instance->plugin_info[l_index].result_items.autocomplete_result_items.next_char_set);
                    if(SYSTEMSTRING_STATUS_OK != sys_status)
                    {
                        GSA_DBG_ERROR(("SYSTEMSTRING_Destroy failed for Next char set"));
                    }
                }
                l_pluginmgr_instance->plugin_info[l_index].result_items.autocomplete_result_items.result_list = GSA_INVALID_HANDLE;
                l_pluginmgr_instance->plugin_info[l_index].result_items.autocomplete_result_items.result_list_len = 0U;
                l_pluginmgr_instance->plugin_info[l_index].result_items.autocomplete_result_items.max_available_results = 0U;
                l_pluginmgr_instance->plugin_info[l_index].result_items.autocomplete_result_items.next_char_set = SYSTEMSTRING_NULL_HANDLE;
            }
        }
    }
    else
    {
        GSA_DBG_ERROR(("l_pluginmgr_instance is NULL"));
        status = GSA_STATUS_INVALID_PARAM;
    }

    GSA_DBG_EXIT(status);
    return status;
}

/****************************************************************************
*
*  Function Name : GSA_PLUGINMGR_GetSourceAndTargetListParam
*
******************************************************************************/
/*!
*  \brief           source target list will be retrieved
*
*  \param[In]       criteria_handle - param bag handle to get instance
*  \param[Out]      search_instance_list - instance list
*  \return          GSA_STATUS_OK - on successful execution.
*
******************************************************************************/
static GSA_BASIC_STATUS GSA_PLUGINMGR_GetSourceAndTargetListParam(
                                GSA_PARAMETER_BAG criteria_handle,
                                GSA_SEARCH_SOURCE_MASK search_sources,
                                GSA_SEARCH_SOURCE_TARGET_LIST *search_instance_list)
{
    GSA_BASIC_STATUS  status = GSA_STATUS_NOT_OK;
    GSA_PARAMETER_BAG_PARAMETER l_parameter;

    l_parameter.type                    = GSA_PARAM_TYPE_SEARCH_SOURCE_TARGET_LIST;
    l_parameter.sources                 = search_sources;
    l_parameter.validity                = GSA_PARAMETER_INVALID;
    l_parameter.data.aggr_data.pData    = search_instance_list;
    l_parameter.data.aggr_data.data_len = sizeof(GSA_SEARCH_SOURCE_TARGET_LIST); /* its unused */

    status = GSA_PARAMMGR_ParameterBagGetParameter(
                    criteria_handle,
                    &l_parameter,
                    1U);

    return status;
}
/****************************************************************************
*
*  Function Name : GSA_PLUGINMGR_SetRetrievalInfo
*
******************************************************************************/
/*!
*  \brief    Configure retrieval information (direction, skip_count..) in pluginmgr
*            before asyn retrieval request
*
*  \param[in]   pluginmgr_hndl  : pluginmgr handle
*  \param[in]   retrieval_info  : retrieval information
*
*  \return      None
*
******************************************************************************/
void GSA_PLUGINMGR_SetRetrievalInfo(GSA_PLUGINMGR_INSTANCE pluginmgr_hndl,
                                    GSA_PLUGINMGR_RETRIVAL_INFO retrieval_info)
{
    GSA_PLUGINMGR_SEARCH_INSTANCE *l_pluginmgr_instance = NULL;

    l_pluginmgr_instance = (GSA_PLUGINMGR_SEARCH_INSTANCE *)GSA_PLUGINMGR_INT_DecodeUniqueHandle(pluginmgr_hndl);
    if(NULL != l_pluginmgr_instance)
    {
        l_pluginmgr_instance->retrieval_info.retrieval_num_plugins   = retrieval_info.retrieval_num_plugins;
    }

    return;
}

/****************************************************************************
*
*  Function Name : GSA_PLUGINMGR_GetRetrievalInfo
*
******************************************************************************/
/*!
*  \brief    Get retrieval information (direction, skip_count..) from pluginmgr
*
*  \param[in]   pluginmgr_hndl  : pluginmgr handle
*  \param[in]   retrieval_info  : pointer to retrieval information
*
*  \return      None
*
******************************************************************************/
void GSA_PLUGINMGR_GetRetrievalInfo(GSA_PLUGINMGR_INSTANCE pluginmgr_hndl,
                                    GSA_PLUGINMGR_RETRIVAL_INFO *retrieval_info)
{
    GSA_PLUGINMGR_SEARCH_INSTANCE *l_pluginmgr_instance = NULL;

    l_pluginmgr_instance = (GSA_PLUGINMGR_SEARCH_INSTANCE *)GSA_PLUGINMGR_INT_DecodeUniqueHandle(pluginmgr_hndl);
    if((NULL != l_pluginmgr_instance) && (NULL != retrieval_info))
    {
        retrieval_info->retrieval_num_plugins   = l_pluginmgr_instance->retrieval_info.retrieval_num_plugins;
    }

    return;
}

/****************************************************************************
*
*  Function Name : GSA_PLUGINMGR_SetRetrievalCallBack
*
******************************************************************************/
/*!
*  \brief    Configure retrieval callback in pluginmgr
*            before asyn retrieval request
*
*  \param[in]   pluginmgr_hndl              : pluginmgr handle
*  \param[in]   search_retrieval_cb         : callback
*  \param[in]   search_retrieval_user_cntx  : user context
*
*  \return      None
*
******************************************************************************/
void GSA_PLUGINMGR_SetRetrievalCallBack(GSA_PLUGINMGR_INSTANCE pluginmgr_hndl,
                                        GSA_PLUGINMGR_RetrieveResultCB search_retrieval_cb,
                                        GSA_USER_COOKIE search_retrieval_user_cntx)
{
    GSA_PLUGINMGR_SEARCH_INSTANCE *l_pluginmgr_instance = NULL;

    l_pluginmgr_instance = (GSA_PLUGINMGR_SEARCH_INSTANCE *)GSA_PLUGINMGR_INT_DecodeUniqueHandle(pluginmgr_hndl);
    if(NULL != l_pluginmgr_instance)
    {
        l_pluginmgr_instance->callbacks.search_retrieval_cb        = search_retrieval_cb;
        l_pluginmgr_instance->user_cntx.search_retrieval_user_cntx = search_retrieval_user_cntx;
    }

    return;
}

/*DONE*/
