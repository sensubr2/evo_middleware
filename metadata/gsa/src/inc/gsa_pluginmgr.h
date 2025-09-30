/*******************************************************************************
*  Copyright (c) 2009  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
********************************************************************************
*
*  Project Name        : Global Search Engine
*  Task/Module Name    : PlugIn Manager
*  File Name           :
*  Author              : Chethan Rudramuni, Akshay Ravindra
*  Originated          : 23rd Nov 2009
*
*  Description         : Interface of PlugIn Manager
*
*                      :
********************************************************************************
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*******************************************************************************/
#ifndef _GSA_PLUGINMGR_H_
#define _GSA_PLUGINMGR_H_


#include "gsa_plugin.h"
#include "systemutil_handle.h"

#define GSA_PLUGINMRG_AUTOCOMPLETE_DEFAULT_MAX_RESULT   (10U)
#define GSA_MAX_NUM_PRECEDENCE    (5U)


typedef uint32_t GSA_PLUGINMGR_RESULT_LIST_ID;


typedef enum _gsa_pluginmgr_search_type
{
    GSA_PLUGINMGR_SEARCH_TYPE_SEARCH,
    GSA_PLUGINMGR_SEARCH_TYPE_AUTOCOMPLETE
}GSA_PLUGINMGR_SEARCH_TYPE;


typedef enum _plugin_search_state
{
    PLUGIN_SEARCH_STATE_INACTIVE,
    PLUGIN_SEARCH_STATE_FAILED,
    PLUGIN_SEARCH_STATE_RUNNING,
    PLUGIN_SEARCH_STATE_INTERRUPTED,
    PLUGIN_SEARCH_STATE_COMPLETE,
    PLUGIN_SEARCH_STATE_STOP_INIT,
    PLUGIN_SEARCH_STATE_UNKNOWN_SIZE,
    PLUGIN_SEARCH_STATE_STOP_FAILED
}PLUGIN_SEARCH_STATE;

/* Enum for various plugin search retrieval states possible */
typedef enum _plugin_search_retrieval_state
{
    PLUGIN_SEARCH_RETRIEVAL_STATE_INIT,
    PLUGIN_SEARCH_RETRIEVAL_STATE_PROGRESS,
    PLUGIN_SEARCH_RETRIEVAL_STATE_FAILED,
    PLUGIN_SEARCH_RETRIEVAL_STATE_FINISHED
}PLUGIN_SEARCH_RETRIEVAL_STATE;

/* States that AutoComplete session can be in */
typedef enum _gsa_pluginmgr_autocomplete_state
{
    GSA_PLUGINMGR_AUTOCOMPLETE_STATE_INVALID,
    GSA_PLUGINMGR_AUTOCOMPLETE_STATE_INITIALIZED,
    GSA_PLUGINMGR_AUTOCOMPLETE_STATE_RUNNING,
    GSA_PLUGINMGR_AUTOCOMPLETE_STATE_COMPLETE,
    GSA_PLUGINMGR_AUTOCOMPLETE_STATE_FAILED,
    GSA_PLUGINMGR_AUTOCOMPLETE_STATE_INTERRUPTED,
    GSA_PLUGINMGR_AUTOCOMPLETE_STATE_STOP_INIT
}GSA_PLUGINMGR_AUTOCOMPLETE_STATE;


typedef enum _gsa_pluginmgr_sublist_state
{
    GSA_PLUGINMGR_SUBLIST_STATE_INCOMPLETE,        /* Search is in-progress */
    GSA_PLUGINMGR_SUBLIST_STATE_COMPLETE,          /* Search is complete */
    GSA_PLUGINMGR_SUBLIST_STATE_FAILED,             /* Search has failed */
    GSA_PLUGINMGR_SUBLIST_STATE_UNKNOWN             /* Number of results unknown*/

}GSA_PLUGINMGR_SUBLIST_STATE;



/* Autocomplete Configuration */
typedef struct _gsa_pluginmgr_autocomplete_config
{
    uint32_t max_results_count;
    /* Any extra config can go here */
}GSA_PLUGINMGR_AUTOCOMPLETE_CONFIG;

/* Structure to hold all the user context info */
typedef struct _gsa_pluginmgr_autocomplete_user_cntx
{
    int dummy;
}GSA_PLUGINMGR_AUTOCOMPLETE_USER_CNTX;


typedef struct _gsa_pluginmgr_autocomplete_result_list
{
    GSA_AUTOCOMPLETE_RESULT_ELEMENT *result_list;
    uint32_t num_results;
}GSA_PLUGINMGR_AUTOCOMPLETE_RESULT_LIST;

/* Structure to hold callbacks */
typedef struct _gsa_pluginmgr_autocomplete_callbacks
{
    int dummy;
}GSA_PLUGINMGR_AUTOCOMPLETE_CALLBACKS;



/* Struct used while preparing plugins for search */
typedef struct _gsa_plugin_select_info
{
    uint32_t          num_criteria;
    GSA_SEARCH_SOURCE source;
    GSA_PARAM_TYPE    *types;
}GSA_PLUGIN_SELECT_INFO;

typedef struct _gsa_autocomplete_result_items
{
    GSA_RESULT_SYSTEM_DLIST result_list;
    uint32_t                result_list_len;
    GSA_SYSTEM_STRING next_char_set;
    uint32_t          max_available_results;
}GSA_PLUGINMGR_AUTOCOMPLETE_RESULT_ITEMS;

typedef struct _gsa_search_result_items
{
    GSA_RESULT_SYSTEM_DLIST result_list;
    uint32_t                num_elems;
    PLUGIN_SEARCH_RETRIEVAL_STATE retrieval_state;
}GSA_PLUGINMGR_SEARCH_RESULT_ITEMS;

/* Structure to hold the state of all the plugins selected for a perticular search */
typedef struct _gsa_pluginmgr_plugin_info
{
    GSA_INT_AVAILABILITY   availability;
    PLUGIN_SEARCH_STATE    state;
    GSA_SEARCH_SOURCE_MASK search_sources;        /* Bitmap of Sources that this plugin is searching */
    GSA_PLUGIN_CLASS       *plugin_class;         /* Will only hold reference to the plugin_class in reg_info, don't try to free this */
    uint32_t               result_count;
    uint32_t               plugin_search_handle;
    uint32_t               plugin_register_handle;
    void                  *start_search_user_cntxt;
    SYSTEMUTIL_HDL_Handle_t  *start_context_handle;
    SYSTEMUTIL_HDL_Handle_t  *stop_context_handle;
    /* Result list is only used for Autocomplete */
     union
    {
        GSA_PLUGINMGR_AUTOCOMPLETE_RESULT_ITEMS autocomplete_result_items;
        GSA_PLUGINMGR_SEARCH_RESULT_ITEMS       search_result_items;
    }result_items;
}GSA_PLUGINMGR_PLUGIN_INFO;

/* Structure to hold the GSA plugin source flags supported by the validated plugin*/
typedef struct _gsa_plugin_precedence_info
{
    bool gsa_aggregation_enabled;         /*Flag to tell if search source is to be distributed within plug-ins*/
    uint32_t num_sub_precedences;
    /* Will hold the source flag value according to the sub precedence of the source flags*/
    GSA_PLUGIN_SOURCE_FLAGS *source_flag_level;
}GSA_PLUGINMGR_PRECEDENCE_INFO;

/* retrieval info */
typedef struct _gsa_pluginmgr_retrieval_info
{
    uint32_t retrieval_num_plugins;                        /* Initialised with zero.
                                                            * Afer initiating retrieval in each plugin, this variable is incremented.
                                                            */
}GSA_PLUGINMGR_RETRIVAL_INFO;

typedef GSA_BASIC_STATUS (*GSA_PLUGINMGR_NotifyResultCB) (GSA_PLUGINMGR_INSTANCE plugin_mgr_inst,
                                                          GSA_SEARCH_RESPONSE search_response,
                                                          uint32_t searchResultCount,
                                                          GSA_PARAMETER_BAG search_details,
                                                          GSA_USER_COOKIE user_cntx );

typedef GSA_BASIC_STATUS (*GSA_PLUGINMGR_StopSearchCB) (GSA_PLUGINMGR_INSTANCE pluginmgr_instance,
                                                        GSA_SEARCH_STOP_STATUS stop_status,
                                                        GSA_USER_COOKIE user_cntx );

typedef GSA_BASIC_STATUS (*GSA_PLUGINMGR_StopAutocompleteCB) (GSA_AUTOCOMPLETE_STOP_STATUS stop_status,
                                                              GSA_PLUGINMGR_INSTANCE plugin_mgr_instance,
                                                              GSA_USER_COOKIE user_cntxt );

typedef GSA_BASIC_STATUS (*GSA_PLUGINMGR_RetrieveResultCB) (GSA_PLUGINMGR_INSTANCE plugin_mgr_instance,
                                                            uint32_t plugin_index,
                                                            GSA_USER_COOKIE user_ctx);


typedef GSA_BASIC_STATUS (*GSA_PLUGINMGR_AutoCompleteNotifyResultCB)( GSA_PLUGINMGR_INSTANCE pluginmgr_instance,
																	 GSA_AUTOCOMPLETE_RESULT_ELEMENT * ac_result_element,
                                                                     uint32_t num_ac_result_element,
                                                                     uint32_t ac_status);   /* KRC - Correct it later */


/* Prototypes */
GSA_BASIC_STATUS GSA_PLUGINMGR_GetSourceSpecificCriteriaCount( const GSA_PLUGINMGR_PLUGIN_INFO *pPlugin_info,
                                                                      GSA_PARAMETER_BAG criteria_handle,
                                                                      uint32_t *criteria_count );


GSA_BASIC_STATUS GSA_PLUGINMGR_INT_GetSettingsCriteriaCount( const GSA_PLUGINMGR_PLUGIN_INFO *pPlugin_info,
                                                             GSA_PARAMETER_BAG criteria_handle,
                                                             GSA_PLUGINMGR_SEARCH_TYPE search_type,
                                                             uint32_t *num_criteria );


GSA_BASIC_STATUS GSA_PLUGINMGR_INT_GetSourceSpecificCriteria( GSA_SEARCH_SOURCE sources,
                                                              GSA_PARAMETER_BAG criteria_handle,
                                                              GSA_PARAMETER_BAG_PARAMETER *l_gsa_criteria,
                                                              uint32_t src_cri_count );

GSA_BASIC_STATUS GSA_PLUGINMGR_CreateAutoCompleteSession( GSA_PLUGINMGR_INSTANCE *pPlugin_mgr_instance,
                                                        GSA_PARAMETER_BAG criteria_handle );

GSA_BASIC_STATUS GSA_PLUGINMGR_CreateSearchInstance ( GSA_PLUGINMGR_INSTANCE *pPlugin_mgr_instance,
                                                    GSA_PARAMETER_BAG criteria_handle,
                                                    GSA_PLUGINMGR_SEARCH_TYPE search_type );

GSA_BASIC_STATUS GSA_PLUGINMGR_Init( void );
GSA_BASIC_STATUS GSA_PLUGINMGR_Term( void );


GSA_BASIC_STATUS GSA_PLUGINMGR_CreateSyncSem( void );

GSA_BASIC_STATUS GSA_PLUGINMGR_DestroyAutoCompleteInstance(GSA_PLUGINMGR_INSTANCE pluginmgr_instance);

GSA_BASIC_STATUS GSA_PLUGINMGR_DestroyInstance (__IN__ GSA_PLUGINMGR_INSTANCE pPlugin_mgr_instance);

GSA_BASIC_STATUS GSA_PLUGINMGR_GetAutoCompleteResults( GSA_PLUGINMGR_INSTANCE pluginmgr_inst,
                                                       uint32_t sublist_id,
                                                       GSA_SYSTEM_STRING *next_char_set,
                                                       uint32_t *max_results_avail,
                                                       GSA_RESULT_SYSTEM_DLIST *sublist_result_list );


GSA_BASIC_STATUS GSA_PLUGINMGR_GetNumAutoCompleteLists( GSA_PLUGINMGR_INSTANCE pluginmgr_inst,
                                                      uint32_t *sublist_ids_array,
                                                      uint32_t *num_sublists);

GSA_BASIC_STATUS GSA_PLUGINMGR_GetNumResultLists ( __IN__ GSA_PLUGINMGR_INSTANCE pluginmgr_handle,
                                                 __OUT__ uint32_t *pNum_result_lists );

GSA_BASIC_STATUS GSA_PLUGINMGR_GetResultListsIds ( __IN__ GSA_PLUGINMGR_INSTANCE pluginmgr_handle,
                                                 __OUT__ GSA_PLUGINMGR_RESULT_LIST_ID *pList_id_arr,
                                                 __IN__ uint32_t num_result_lists );

GSA_BASIC_STATUS GSA_PLUGINMGR_RetrieveResultsFromList ( __IN__ GSA_PLUGINMGR_INSTANCE pluginmgr_handle,
                                                         __IN__ GSA_PLUGINMGR_RESULT_LIST_ID list_id,
                                                         __IN__ PLUGIN_RETRIEVAL_BEHAVIOUR retrieval_behaviour,
                                                         __IN__ uint32_t retrieval_index,
                                                         __IN__ uint32_t *num_results,
                                                         __IN__ GSA_RESULT_SYSTEM_DLIST *result_list );

GSA_BASIC_STATUS GSA_PLUGINMGR_ExpandResultsFromPlugin ( __IN__ GSA_PLUGINMGR_INSTANCE pluginmgr_handle,
                                                         __IN__ GSA_GROUP_ID CollapseID,
                                                         __IN__ GSA_SEARCH_SOURCE source,
                                                         __IN__ GSA_USER_COOKIE user_ctx,
                                                         const __OUT__ GSA_RESULT_SYSTEM_DLIST *expanded_list );

void GSA_PLUGINMGR_AUTOCOMPLETE_GetActivePlugInCnt(
                                      GSA_PLUGINMGR_INSTANCE pluginmgr_inst,
                                      uint32_t              *active_plugin_cnt);

GSA_BASIC_STATUS GSA_PLUGINMGR_isAutoCompleteFinished( GSA_PLUGINMGR_INSTANCE pluginmgr_inst,
                                                     bool *isComplete );

GSA_BASIC_STATUS GSA_PLUGINMGR_StartAutocomplete ( __IN__ GSA_PLUGINMGR_INSTANCE pluginmgr_inst,
                                                 __IN__ GSA_STRING_DATA* pAutocomplete_str,
                                                 __IN__ uint32_t num_results,
                                                 __IN__ GSA_SESSMGR_AUTOCOMPLETERESULTHANDLER_FN sessmgr_result_handler_fn,
                                                 __IN__ void* sessmgr_handler_payload,
                                                 __IN__ GSA_INT_WORKER_THREAD_PAYLOAD_TYPE sessmgr_handler_payload_type );

GSA_PLUGIN_STATUS GSA_PLUGINMGR_StartAutocompleteNotifyCB( GSA_PLUGIN_AUTOCOMPLETE_HANDLE autocomplete_handle,
                                                           GSA_PLUGIN_SEARCH_STATUS autocomplete_status,
                                                           GSA_RESULT_SYSTEM_DLIST result_list,
                                                           uint32_t num_ac_result_element,
                                                           GSA_SYSTEM_STRING next_char_set,
                                                           uint32_t max_available_results,
                                                           GSA_PLUGIN_USER_CTX user_ctx );

void GSA_PLUGINMGR_StartAutoCompleteNotifyHandler( GSA_INT_WORKER_THREAD_PAYLOAD_TYPE payload_type,
                                                   void* pHandler_param );


GSA_BASIC_STATUS GSA_PLUGINMGR_StartSearch ( __IN__ GSA_PLUGINMGR_INSTANCE pluginmgr_instance,
                                           __IN__ GSA_PLUGINMGR_NotifyResultCB notify_cb,
                                           __IN__ GSA_USER_COOKIE user_ctxt);

GSA_BASIC_STATUS GSA_PLUGINMGR_StopAutoComplete( GSA_PLUGINMGR_INSTANCE plugin_mgr_inst,
                                               GSA_PLUGINMGR_StopAutocompleteCB stopAcCB,
                                               GSA_USER_COOKIE user_ctx );

GSA_PLUGIN_STATUS GSA_PLUGINMGR_StopAutoCompleteNotifyCB( GSA_PLUGIN_AUTOCOMPLETE_HANDLE autocomplete_handle,
                                                        GSA_PLUGIN_SEARCH_STATUS autocomplete_status,
                                                        GSA_PLUGIN_USER_CTX user_ctx );

GSA_BASIC_STATUS GSA_PLUGINMGR_StopSearch ( __IN__ GSA_PLUGINMGR_INSTANCE plugin_mgr_instance,
                                          __IN__ GSA_PLUGINMGR_StopSearchCB stopSearchCB,
                                          __IN__ GSA_USER_COOKIE user_cntxt);
GSA_BASIC_STATUS GSA_PLUGINMGR_GetSublistState( GSA_PLUGINMGR_INSTANCE pluginmgr_handle,
                                                uint32_t result_list,
                                                GSA_PLUGINMGR_SUBLIST_STATE *state);

GSA_BASIC_STATUS GSA_PLUGINMG_GetSublistResultCount( GSA_PLUGINMGR_INSTANCE pluginmgr_handle,
                                                     uint32_t list_id,
                                                     uint32_t *count );

GSA_BASIC_STATUS GSA_PLUGINMGR_GetTotalNumAutoCompleteResults( GSA_PLUGINMGR_INSTANCE pluginmgr_inst,
                                                               const uint32_t *sublist_ids,
                                                               uint32_t num_sublist_ids,
                                                               uint32_t *total_count);
GSA_BASIC_STATUS GSA_PLUGINMGR_CreateQueryInstance ( GSA_PLUGINMGR_INSTANCE *pluginmgr_instance,
                                                     GSA_PARAMETER_BAG      query_bag);
GSA_BASIC_STATUS GSA_PLUGINMGR_INT_StartParamQuery(
                                                 GSA_PLUGINMGR_INSTANCE pluginmgr_inst,
                                                            GSA_PARAMETER_BAG query_bag,
                                                            GSA_PARAM_TYPE *pParam_list,
                                                                     uint32_t nb_params,
                                                                   uint32_t max_results,
                           GSA_SESSMGR_START_QUERY_HANDLER_FN result_hanlder_payload_fun,
                                                           void* sessmgr_handler_payload,
                          GSA_INT_WORKER_THREAD_PAYLOAD_TYPE sessmgr_handler_payload_type );

GSA_BASIC_STATUS    GSA_INT_Pluginmgr_CheckForParamValues(
                                     GSA_PLUGINMGR_INSTANCE pluginmgr_handle,
                                     uint32_t plugin_index,
                                     GSA_BOOLEAN *values_ready);
GSA_BASIC_STATUS GSA_PLUGINMGR_RetrieveParamValues(
                                        GSA_PLUGINMGR_INSTANCE pluginmgr_handl,
                                        uint32_t plugin_index,
                                        GSA_RESULT_SYSTEM_DLIST *pResult_list,
                                        GSA_PARAM_TYPE  param_type,
                                        uint32_t        *pNum_values,
                                        GSA_SORT_ORDER *pSort_order);
GSA_BASIC_STATUS GSA_PLUGINMGR_GetNbValuesForParam(
                                    GSA_PLUGINMGR_INSTANCE pluginmgr_handl,
                                                        GSA_PARAM_TYPE param,
                                                        uint32_t *p_NbValues);

GSA_BASIC_STATUS GSA_PLUGINMGR_ParameterQueryClose(GSA_PLUGINMGR_INSTANCE pluginmgr_instance);


GSA_BASIC_STATUS GSA_PLUGINMGR_RetrieveSourceErrorInfo(GSA_PLUGINMGR_INSTANCE pluginmgr_instance , GSA_SEARCH_SOURCE_MASK *source_mask);


GSA_BASIC_STATUS GSA_PLUGINMGR_INT_GetCarouselMode( GSA_PLUGINMGR_INSTANCE pluginmgr_handle,
                                                    GSA_CAROUSEL_MODE *crousel_mode );


GSA_BASIC_STATUS GSA_PLUGINMGR_INT_GetResultCount( GSA_PLUGINMGR_INSTANCE pluginmgr_handle,
                                                   uint32_t *result_count );


GSA_BASIC_STATUS GSA_PLUGINMGR_GetAutocompleteConfig(GSA_PLUGIN_AUTOCOMPLETE_HANDLE pluginmgr_instance_hdl,
                                                     GSA_AUTOCOMPLETE_CONFIGURATIONS *ac_config);

GSA_BASIC_STATUS GSA_PLUGINMGR_ResetACResultsSet(GSA_PLUGIN_AUTOCOMPLETE_HANDLE pluginmgr_instance );

GSA_BASIC_STATUS GSA_PLUGINMGR_DestroyStopAutoCompleteResults( GSA_PLUGINMGR_INSTANCE plugin_mgr_inst);

/*******************************************************************************
*
*  Function Name : GSA_GetPrecedenceInfo
*
*******************************************************************************/
/*!
*  \brief       : This function will get the number of precedences and precedence info.
*
*  \param[out]  : gsa_num_precedences - Number of precedences.
*  \param[out]  : precedence_info - Precedence info.
*
*  \return      : GSA_BASIC_STATUS
*
*******************************************************************************/

GSA_BASIC_STATUS GSA_GetPrecedenceInfo(uint32_t *gsa_num_precedences,GSA_PLUGINMGR_PRECEDENCE_INFO * gsa_precedence_info );

void GSA_PLUGINMGR_SetRetrievalInfo(GSA_PLUGINMGR_INSTANCE pluginmgr_hndl,
                                    GSA_PLUGINMGR_RETRIVAL_INFO retrieval_info);

void GSA_PLUGINMGR_GetRetrievalInfo(GSA_PLUGINMGR_INSTANCE pluginmgr_hndl,
                                    GSA_PLUGINMGR_RETRIVAL_INFO *retrieval_info);

void GSA_PLUGINMGR_SetRetrievalCallBack(GSA_PLUGINMGR_INSTANCE pluginmgr_hndl,
                                        GSA_PLUGINMGR_RetrieveResultCB search_retrieval_cb,
                                        GSA_USER_COOKIE search_retrieval_user_cntx);

void GSA_PLUGINMGR_SetRetrievalTimeoutState( GSA_PLUGINMGR_INSTANCE pluginmgr_handle);

void GSA_PLUGINMGR_SetRetrievalState( GSA_PLUGINMGR_INSTANCE pluginmgr_handle,
                            uint32_t plugin_index,
                            PLUGIN_SEARCH_RETRIEVAL_STATE retrieval_state);

void GSA_PLUGINMGR_GetRetrievalState( GSA_PLUGINMGR_INSTANCE pluginmgr_handle,
                            uint32_t plugin_index,
                            PLUGIN_SEARCH_RETRIEVAL_STATE *retrieval_state);

void GSA_PLUGINMGR_GetRetrievalItems( GSA_PLUGINMGR_INSTANCE pluginmgr_handle,
                            uint32_t plugin_index,
                            GSA_PLUGINMGR_SEARCH_RESULT_ITEMS *retrieval_items);

bool GSA_PLUGINMGR_IsAnyPluginInThisRetrievalState( GSA_PLUGINMGR_INSTANCE pluginmgr_handle,
                                                       PLUGIN_SEARCH_RETRIEVAL_STATE plugin_state);

bool GSA_PLUGINMGR_IsAllPluginsInThisRetrievalState( GSA_PLUGINMGR_INSTANCE pluginmgr_handle,
                                                       PLUGIN_SEARCH_RETRIEVAL_STATE plugin_state);

bool GSA_PLUGINMGR_IsAllPluginsEitherFinishedORFailed( GSA_PLUGINMGR_INSTANCE pluginmgr_handle);

#ifdef GSA_TEST_MODE
/* test config file redirection */
extern const char *g_gsa_test_cfg_file_name;
#define COMPONENT_CONFIG_FILE_NAME     (g_gsa_test_cfg_file_name)
#else
/* normal config file */
#define COMPONENT_CONFIG_FILE_NAME     ("gsa.cfg")
#endif

#endif

