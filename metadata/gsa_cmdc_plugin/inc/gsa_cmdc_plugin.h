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
*  Project Name        : GSA CMDC Plugin
*  Task/Module Name    : Interfaces prototypes
*  File Name           :
*  Author              : Dilip Kumar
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

#ifndef _GSA_CMDC_PLUGIN_H
#define _GSA_CMDC_PLUGIN_H

typedef enum GSA_CMDC_PLUGIN_API_STATUS_
{
    GSA_CMDC_PLUGIN_API_STATUS_OK,
    GSA_CMDC_PLUGIN_API_STATUS_NOT_OK,
    GSA_CMDC_PLUGIN_API_STATUS_INVALID_PARAM,
    GSA_CMDC_PLUGIN_API_STATUS_OUT_OF_MEMORY,
    GSA_CMDC_PLUGIN_API_STATUS_FAILED,
    GSA_CMDC_PLUGIN_API_STATUS_NOT_SUPPORTED
}GSA_CMDC_PLUGIN_API_STATUS;

GSA_CMDC_PLUGIN_API_STATUS GSA_CMDC_Plugin_Init(void);
GSA_CMDC_PLUGIN_API_STATUS GSA_CMDC_Plugin_Term(void);

GSA_PLUGIN_STATUS GSA_CMDC_Plugin_ValidateCriteria(GSA_PARAMETER_BAG criteria_bag,
                                                   GSA_SEARCH_SOURCE *psources,
                                                   GSA_VALIDATION_TYPE validation_type);

GSA_PLUGIN_STATUS GSA_CMDC_Plugin_Create_AutocompleteSession(GSA_PLUGIN_AUTOCOMPLETE_HANDLE *pAutocomplete_handle,
                                                             GSA_PARAMETER_BAG pAutocomplete_criteria);

GSA_PLUGIN_STATUS GSA_CMDC_Plugin_Start_AutocompleteSession(GSA_PLUGIN_AUTOCOMPLETE_HANDLE autocomplete_handle,
                                                            GSA_STRING_DATA *pAutocomplete_str,
                                                            uint32_t num_results_req,
                                                            GSA_PLUGIN_CB_AUTOCOMPLETE_NOTIFY_RESULTS_FN autocomplete_notify_result_cb,
                                                            const GSA_PLUGIN_USER_CTX user_ctxt);

GSA_PLUGIN_STATUS GSA_CMDC_Plugin_Stop_AutocompleteSession(GSA_PLUGIN_AUTOCOMPLETE_HANDLE autocomplete_handle,
                                                           GSA_PLUGIN_CB_AUTOCOMPLETE_STOP_NOTIFY_FN ac_stop_notify_cb,
                                                           GSA_PLUGIN_USER_CTX user_ctx);

GSA_PLUGIN_STATUS GSA_CMDC_Plugin_Destroy_AutocompleteSession(GSA_PLUGIN_AUTOCOMPLETE_HANDLE autocomplete_handle);

GSA_PLUGIN_STATUS GSA_CMDC_Plugin_Start_SearchSession(GSA_PARAMETER_BAG criteria_bag,
                                                      GSA_SEARCH_SOURCE search_source,
                                                      GSA_PLUGIN_SEARCH_HANDLE *pSearch_handle,
                                                      GSA_PLUGIN_CB_SEARCH_STATUS_NOTIFY_FN status_notify_cb,
                                                      GSA_PLUGIN_USER_CTX user_ctxt);

GSA_PLUGIN_STATUS GSA_CMDC_Plugin_Stop_SearchSession(GSA_PLUGIN_SEARCH_HANDLE search_handle,
                                                     GSA_PLUGIN_CB_STOP_SEARCH_NOTITY_FN stop_notify_cb,
                                                     GSA_PLUGIN_USER_CTX user_ctx);

GSA_PLUGIN_STATUS GSA_CMDC_Plugin_Close_SearchSession(GSA_PLUGIN_SEARCH_HANDLE search_handle);

GSA_PLUGIN_STATUS GSA_CMDC_Plugin_RetrieveSearchResults(GSA_PLUGIN_SEARCH_HANDLE search_handle,
                                                        uint32_t retrieval_index,
                                                        uint32_t* pNum_elems,
                                                        GSA_RESULT_SYSTEM_DLIST *output_result_list);

GSA_PLUGIN_STATUS GSA_CMDC_Plugin_RetrieveSearchResultsAsync(GSA_PLUGIN_SEARCH_HANDLE search_handle,
                                                             GSA_PLUGIN_RETRIEVAL_REQUEST_PARAM retrieval_request_param,
                                                             GSA_PLUGIN_CB_RETRIEVAL_NOTITY_FN retrieval_notify_cb,
                                                             GSA_PLUGIN_USER_CTX user_ctx );

GSA_PLUGIN_STATUS GSA_CMDC_Plugin_ExpandSearchResults(GSA_PLUGIN_SEARCH_HANDLE search_handle,
                                                      GSA_GROUP_ID collapse_id,
                                                      GSA_SEARCH_SOURCE source,
                                                      GSA_RESULT_SYSTEM_DLIST *pExpanded_result_list);

GSA_PLUGIN_STATUS GSA_CMDC_Plugin_StartParameterQuery(GSA_PLUGIN_PARAM_QUERY_HANDLE *pPlugin_query_handle,
                                                             GSA_PARAMETER_BAG query_bag,
                                                             GSA_PARAM_TYPE *pParam_list,
                                                             uint32_t nb_params,
                                                             uint32_t max_results,
                                                             GSA_PLUGIN_START_PARAM_QUERY_NOTITY_FN start_query_notify_cb,
                                                             GSA_PLUGIN_USER_CTX user_ctx);

GSA_PLUGIN_STATUS GSA_CMDC_Plugin_RetrieveParamValue(GSA_PLUGIN_PARAM_QUERY_HANDLE plugin_query_handle,
                                                            GSA_PARAM_TYPE param_type,
                                                            uint32_t* pNum_values,
                                                            GSA_RESULT_SYSTEM_DLIST *p_Output_param_values_list,
                                                            GSA_SORT_ORDER *pSort_order);

GSA_PLUGIN_STATUS GSA_CMDC_Plugin_CloseParamQuery(GSA_PLUGIN_PARAM_QUERY_HANDLE query_handle);


#endif /* _GSA_CMDC_PLUGIN_H */

