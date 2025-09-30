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
*  Task/Module Name    : Handler Interfaces Implementation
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
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830*/

/* ANSI includes */
#include <stdlib.h>
#include <string.h>

/* General includes */
#include "systemstring.h"
#include "systemutil_dlist.h"
#include "system_common.h"
#include "systemutil_thread.h"
#include "systemitc_common.h"
#include "systemutil_common.h"
#include "systemconfig.h"
#include "diag_log.h"

/* API includes */
#include "gsa.h"
#include "gsa_plugin.h"
#include "cmdc_api_pb.h"

/* Internal Includes */
#include "gsa_cmdc_plugin_int.h"
#include "gsa_cmdc_plugin_mem.h"
#include "gsa_cmdc_plugin_handler.h"

/*lint +e19 +e612* +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830*/

extern SYSTEMUTIL_CTX_Context g_gsa_cmdc_plugin_context;
extern DIAG_LOG_uiSegmentId_t g_gsa_cmdc_plugin_diagsegId;

extern CMDC_API_PropertyCollection_Handle          g_gsa_cmdc_plugin_search_prop_col_hdl;
extern CMDC_API_PropertyCollection_Handle          g_gsa_cmdc_plugin_query_prop_col_hdl;

/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_ValidateCriteriaHandler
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
void GSA_CMDC_Plugin_ValidateCriteriaHandler(GSA_CMDC_PLUGIN_EV_TYPE event_type,
                                             void *handler_param)
{
    GSA_PLUGIN_STATUS cmdc_plugin_status = GSA_PLUGIN_STATUS_NOT_OK;
    GSA_CMDC_PLUGIN_VALIDATION_PAYLOAD *validate_payload = NULL;
    GSA_SEARCH_CONFIGURATIONS *search_config = NULL;
    GSA_AUTOCOMPLETE_CONFIGURATIONS *autocomplete_config = NULL;
    GSA_SORT_FIELD gsa_sort_type = GSA_RESULT_SORT_FIELD_UNDEF;
    GSA_CMDC_PLUGIN_OPERATION_CRITERIA operation_criteria = {0};

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_ValidateCriteriaHandler");

    event_type = event_type;

    validate_payload = (GSA_CMDC_PLUGIN_VALIDATION_PAYLOAD *)handler_param;

    if((NULL != validate_payload) && (NULL != validate_payload->validation_info))
    {
        if(GSA_VALIDATION_TYPE_SEARCH == validate_payload->validation_type)
        {
            operation_criteria.operation_type = GSA_CMDC_PLUGIN_SEARCH_OPERATION;
        }
        else if(GSA_VALIDATION_TYPE_AUTOCOMPLETE == validate_payload->validation_type)
        {
            operation_criteria.operation_type = GSA_CMDC_PLUGIN_AUTOCOMPLETE_OPERATION;
        }
        else
        {
            GCPL_DBG_INFO(("Validation type is neither Search nor Autocomplete"));
        }

        operation_criteria.criteria_handle = validate_payload->criteria_bag;

        cmdc_plugin_status = GSA_CMDC_Plugin_GetSessionCriteria(&operation_criteria);

       if( GSA_PLUGIN_STATUS_OK == cmdc_plugin_status )
        {
            if( !(GSA_CMDC_Plugin_INT_isValidSearchCriteriaPresent(&operation_criteria)) )
            {
                cmdc_plugin_status = GSA_PLUGIN_STATUS_NOT_OK;
            }
        }

        if( GSA_PLUGIN_STATUS_OK == cmdc_plugin_status )
        {
            if(GSA_VALIDATION_TYPE_SEARCH == validate_payload->validation_type)
            {
                search_config = (GSA_SEARCH_CONFIGURATIONS *)operation_criteria.operation_config;

                if((NULL != search_config) && (GSA_PLUGIN_STATUS_OK == cmdc_plugin_status))
                {
                    if(((SYSTEMSTRING_NULL_HANDLE != search_config->search_string_info.search_string.string.system_string) &&
                        (0 != search_config->search_string_info.string_fields)) ||
                        (NULL != operation_criteria.criteria_param_bag))
                    {
                        if(0U == search_config->sort_criteria.num_sort_criterion)
                        {
                            cmdc_plugin_status = GSA_PLUGIN_STATUS_OK;
                        }
                        else
                        {
                            /* Validation of first sort param. */
                            gsa_sort_type = search_config->sort_criteria.criteria[0].field_type;

                            cmdc_plugin_status = GSA_CMDC_Plugin_ValidateSortCriteria(gsa_sort_type);
                        }
                    }
                }
            }
            else if(GSA_VALIDATION_TYPE_AUTOCOMPLETE == validate_payload->validation_type)
            {
                autocomplete_config = (GSA_AUTOCOMPLETE_CONFIGURATIONS *)operation_criteria.operation_config;

                /* Validation has to succeed for autocomplete if autocomplete
                   configuration is fetched successfully. */
                if(NULL != autocomplete_config)
                {
                    cmdc_plugin_status = GSA_PLUGIN_STATUS_OK;
                }
            }
            else
            {
                GCPL_DBG_INFO(("validation type is neither Search nor Autocomplete"));
            }
        }
        GSA_CMDC_Plugin_MutexLock();
        if(GSA_CMDC_PLUGIN_VALIDATION_STATE_IN_PROGRESS == validate_payload->validation_info->status)
        {
            if(GSA_PLUGIN_STATUS_OK == cmdc_plugin_status)
            {
                validate_payload->validation_info->status = GSA_CMDC_PLUGIN_VALIDATION_STATE_SUCCESS;
            }
            else
            {
                validate_payload->validation_info->status = GSA_CMDC_PLUGIN_VALIDATION_STATE_FAILED;
            }
            GSA_CMDC_Plugin_SyncSemPost();
        }
        else
        {
            /* Free validation info as validation status is already updated by caller */
            GSA_CMDC_Plugin_Free(validate_payload->validation_info);
            validate_payload->validation_info = NULL;
        }
        GSA_CMDC_Plugin_MutexUnlock();

        if(NULL != operation_criteria.operation_config)
        {
            GSA_CMDC_Plugin_Free(operation_criteria.operation_config);
            operation_criteria.operation_config = NULL;
        }

        if(NULL != operation_criteria.criteria_param_bag)
        {
            (void)GSA_CMDC_Plugin_FreeParamDataMem(&operation_criteria);
            GSA_CMDC_Plugin_Free((void *)operation_criteria.criteria_param_bag);
            operation_criteria.criteria_param_bag = NULL;
        }

        GSA_CMDC_Plugin_Free((void *)handler_param);
        handler_param = NULL;
    }

    GCPL_DBG_EXIT(cmdc_plugin_status);
}


/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_StartACSessionHandler
*
******************************************************************************/
/*!
*  \brief       : Sets search string, string field and count filter parameters
*                 with CMDC Client & start the Auto complete session. Start
*                 Callback to GSA will be provided in case of failure.
*
*  \param[in]   : event_type - Type of GSA CMDC Plugin event to be handled.
*  \param[out]  : handler_param - Reference to event payload.
*
*  \return      : None
*
******************************************************************************/
void GSA_CMDC_Plugin_StartACSessionHandler(GSA_CMDC_PLUGIN_EV_TYPE event_type,
                                           void *handler_param)
{
    GSA_PLUGIN_STATUS cmdc_plugin_status = GSA_PLUGIN_STATUS_NOT_OK;
    GSA_CMDC_PLUGIN_AUTOCOMPLETE_SESSION *ac_session = NULL;
    GSA_CMDC_PLUGIN_START_AC_PAYLOAD *payload = (GSA_CMDC_PLUGIN_START_AC_PAYLOAD *)handler_param;
    SYSTEM_STATUS cmdc_req_status = CMDC_API_STATUS_FAILED;
    CMDC_API_Request_Config_Params_t configParams;
    GSA_CMDC_PLUGIN_OPERATION_CRITERIA operation_criteria = {0};
    CMDC_API_Filter_Info_t   filter_params;
    SYSTEMLANG_ISO639 syslang_filter = SYSTEMLANG_NONE;
    bool iterator_flag = false;
    uint32_t total_search_fields = 0;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_StartACSessionHandler");

    event_type = event_type;

    do
    {
        if((NULL == payload) ||
           (CMDC_API_INVALID_HANDLE == GSA_CMDC_Plugin_GetCMDCClienthandle()))
        {
            break;
        }

        ac_session = GSA_CMDC_Plugin_GetAutocompleteSessionDetails(payload->autocomplete_handle);

        if(NULL == ac_session)
        {
            break;
        }

        ac_session->autocomplete_notify_result_cb = payload->autocomplete_notify_result_cb;
        ac_session->user_ctxt = payload->user_ctxt;

        /* Start AC is invoked for first time*/
        if(CMDC_API_INVALID_HANDLE == ac_session->cmdc_request_handle)
        {

            operation_criteria.operation_type = GSA_CMDC_PLUGIN_AUTOCOMPLETE_OPERATION;
            operation_criteria.criteria_handle = ac_session->criteria_bag;
            operation_criteria.cmdc_retrv_type = &(configParams.reqId);

            cmdc_plugin_status = GSA_CMDC_Plugin_GetSessionCriteria(&operation_criteria);

            if(GSA_PLUGIN_STATUS_OK != cmdc_plugin_status)
            {
                break;
            }

            ac_session->autocomplete_config = (GSA_AUTOCOMPLETE_CONFIGURATIONS *)operation_criteria.operation_config;

            if (NULL == ac_session->autocomplete_config)
            {
                cmdc_plugin_status = GSA_PLUGIN_STATUS_NOT_OK;
                break;
            }

            /* Set request configuration retrieval type and may be updated
                                while parsing filter criteria */
            configParams.reqId = GSA_CMDC_Plugin_GetReqIdByACType(ac_session->autocomplete_config->autocomplete_type);
            cmdc_req_status = CMDC_API_Create_RequestHandle(GSA_CMDC_Plugin_GetCMDCClienthandle(),
                                                            &(ac_session->cmdc_request_handle));
            if(CMDC_API_STATUS_OK != cmdc_req_status)
            {
                break;
            }
            operation_criteria.request_handle = ac_session->cmdc_request_handle;

            cmdc_plugin_status = GSA_CMDC_Plugin_FrameCMDCContentRequest(operation_criteria,
                                                                         (void *)ac_session);

            if(GSA_PLUGIN_STATUS_OK != cmdc_plugin_status)
            {
                CMDC_API_Destroy_Request(ac_session->cmdc_request_handle);
                ac_session->cmdc_request_handle = CMDC_API_INVALID_HANDLE;
                break;
            }

            cmdc_plugin_status = GSA_CMDC_Plugin_CreateAutoCompletePropertyCollection(operation_criteria,
                                    &(ac_session->propCollectionHandle));
        }
        else
        {
            if (NULL != ac_session->autocomplete_config)
            {
                /* Set request configuration retrieval type and may be updated
                                while parsing filter criteria */
                configParams.reqId = GSA_CMDC_Plugin_GetReqIdByACType(ac_session->autocomplete_config->autocomplete_type);
                cmdc_plugin_status = GSA_PLUGIN_STATUS_OK;
            }
        }

        if((CMDC_API_INVALID_HANDLE != ac_session->cmdc_request_handle) &&
           (GSA_PLUGIN_STATUS_OK != cmdc_plugin_status))
        {
            CMDC_API_Clear_Filter(ac_session->cmdc_request_handle, 0, NULL);
            CMDC_API_Clear_Sort(ac_session->cmdc_request_handle, 0, NULL);

            CMDC_API_Destroy_Request(ac_session->cmdc_request_handle);
            ac_session->cmdc_request_handle = CMDC_API_INVALID_HANDLE;
            break;
        }

        GCPL_DBG_INFO((" req handle %d cmdc_req_status %d", ac_session->cmdc_request_handle,
                                                        cmdc_req_status));

        if(GSA_AUTOCOMPLETE_TYPE_INCREMENTAL == ac_session->autocomplete_config->autocomplete_type)
        {
            /* set facet count filter */
            filter_params.filter_param_id = CMDC_API_FILTER_I_FACET_COUNT;
            filter_params.num_of_values = 1U;
            filter_params.value.int_value = &(payload->num_results_req);
            CMDC_API_Set_FilterParams(ac_session->cmdc_request_handle, 1U, &filter_params);

            /* CQ1467925: We need only facet results and if count filter is set with non zero
               value then content objects also will be provided along with facets in CMDC respone.
               So we should set count filter with 0. */
            GCPL_DBG_INFO(("Resetting num_results_req %d to 0", payload->num_results_req));

            payload->num_results_req = 0U;
        }
        else if (GSA_AUTOCOMPLETE_TYPE_LABELED_SUGGESTION == ac_session->autocomplete_config->autocomplete_type)
        {
            /* In case of Labelled suggestion, the count set by application is applied per field. 
            so set as label count filter */
            filter_params.filter_param_id = CMDC_API_FILTER_I_LABEL_COUNT;
            filter_params.num_of_values = 1U;
            /* In case of labelled suggestions, total results got will be per search fields set.
               i.e. if search fields set are title and case & crew then total results will be 
               reqd_count * total_search_fields set.So diving the requested count by total search fields set.*/
            total_search_fields = GSA_CMDC_Plugin_GetSearchFieldsCount(ac_session->autocomplete_config->string_fields);
            if (total_search_fields > 0)
            {
                payload->num_results_req = (payload->num_results_req / total_search_fields);
            }
            filter_params.value.int_value = &(payload->num_results_req);
            CMDC_API_Set_FilterParams(ac_session->cmdc_request_handle, 1U, &filter_params);
            payload->num_results_req = 0U;
        }

        /* In case of Labelled suggestion, the count is not s supported filter.*/
        if (GSA_AUTOCOMPLETE_TYPE_LABELED_SUGGESTION != ac_session->autocomplete_config->autocomplete_type)
        {
            filter_params.filter_param_id = CMDC_API_FILTER_I_COUNT;
            filter_params.num_of_values = 1U;
            filter_params.value.int_value = &(payload->num_results_req);
            CMDC_API_Set_FilterParams(ac_session->cmdc_request_handle, 1U, &filter_params);
        }

        if(SYSTEMSTRING_NULL_HANDLE != payload->autocomplete_string)
        {
            filter_params.filter_param_id = CMDC_API_FILTER_S_SEARCH_STRING;
            filter_params.num_of_values = 1U;
            filter_params.value.str_handle = &(payload->autocomplete_string);
            CMDC_API_Set_FilterParams(ac_session->cmdc_request_handle, 1U, &filter_params);

            SYSTEMSTRING_GetLanguage(payload->autocomplete_string, &syslang_filter);

            if((SYSTEMLANG_NONE != syslang_filter) && (SYSTEMLANG_ANY != syslang_filter))
            {
                /* Overriding the value in lang_handle, if the language obtained from autocomplete string is valid */
                ac_session->autocomplete_config->lang_handle = syslang_filter;

                filter_params.filter_param_id = CMDC_API_FILTER_SYSLNG_LANGUAGE;
                filter_params.num_of_values = 1U;
                filter_params.value.syslang_handle = &syslang_filter;
                CMDC_API_Set_FilterParams(ac_session->cmdc_request_handle, 1U, &filter_params);
            }
        }
        else
        {
            cmdc_plugin_status = GSA_PLUGIN_STATUS_OK;
        }

        if(GSA_PLUGIN_STATUS_OK != cmdc_plugin_status)
        {
            break;
        }

        configParams.callback = GSA_CMDC_Plugin_AutocompleteNotifyResults_Cb;
        configParams.prop_collection_handle = ac_session->propCollectionHandle;
        configParams.user_tag = ac_session->user_ctxt;
        configParams.prop_set_id = NULL;

        cmdc_req_status = CMDC_API_Configure_Request(ac_session->cmdc_request_handle,
                                                 CMDC_API_REQUEST_CONFIG_PARAMS,
                                                 (void *)&configParams);

        GSA_CMDC_Plugin_MutexLock();
        ac_session->state = GSA_CMDC_PLUGIN_AC_STATE_START_INIT;
        GSA_CMDC_Plugin_MutexUnlock();

        if((CMDC_API_STATUS_OK == cmdc_req_status)&&
           (CMDC_API_Perform_Request(ac_session->cmdc_request_handle) == CMDC_API_STATUS_OK))
        {
            GSA_CMDC_Plugin_MutexLock();
            ac_session->state = GSA_CMDC_PLUGIN_AC_STATE_STARTED;
            GSA_CMDC_Plugin_MutexUnlock();
        }
        else
        {
            cmdc_plugin_status = GSA_PLUGIN_STATUS_NOT_OK;
        }
    }while(iterator_flag);

    if(GSA_PLUGIN_STATUS_OK != cmdc_plugin_status)
    {
        if(NULL != ac_session)
        {
            GSA_CMDC_Plugin_MutexLock();
            ac_session->state = GSA_CMDC_PLUGIN_AC_STATE_FAILED;
            GSA_CMDC_Plugin_MutexUnlock();
        }

        if((NULL != payload) &&
           (NULL != payload->autocomplete_notify_result_cb))
        {
            (void)payload->autocomplete_notify_result_cb(payload->autocomplete_handle,
                                                         GSA_PLUGIN_SEARCH_STATUS_FAILED,
                                                         SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE,
                                                         0U,
                                                         SYSTEMSTRING_NULL_HANDLE,
                                                         0U,
                                                         payload->user_ctxt);
        }
    }

    if(NULL != payload)
    {
        /* destroy the cloned handle */
        SYSTEMSTRING_Destroy(payload->autocomplete_string);

        GSA_CMDC_Plugin_Free(payload);
        payload = NULL;
    }

    GCPL_DBG_EXIT(cmdc_plugin_status);
}


/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_StopACSessionHandler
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
void GSA_CMDC_Plugin_StopACSessionHandler(GSA_CMDC_PLUGIN_EV_TYPE event_type,
                                          void *handler_param)
{
    GSA_CMDC_PLUGIN_AUTOCOMPLETE_SESSION *ac_session = NULL;
    GSA_CMDC_PLUGIN_STOP_AC_PAYLOAD *payload = (GSA_CMDC_PLUGIN_STOP_AC_PAYLOAD *)handler_param;
    GSA_PLUGIN_STATUS cmdc_plugin_status = GSA_PLUGIN_STATUS_NOT_OK;
    GSA_PLUGIN_SEARCH_STATUS search_status = GSA_PLUGIN_SEARCH_STATUS_FAILED;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_StopACSessionHandler");

    event_type = event_type;

    if(NULL != payload)
    {
        ac_session = GSA_CMDC_Plugin_GetAutocompleteSessionDetails(payload->autocomplete_handle);
        if(NULL != ac_session)
        {
            if(GSA_CMDC_PLUGIN_AC_STATE_STARTED == ac_session->state)
            {
                CMDC_API_Cancel_Request(ac_session->cmdc_request_handle);
            }

            GSA_CMDC_Plugin_MutexLock();
            ac_session->state = GSA_CMDC_PLUGIN_AC_STATE_STOPPED;
            ac_session->user_ctxt = payload->user_ctxt;
            ac_session->autocomplete_stop_session_cb = payload->ac_stop_notify_cb;
            GSA_CMDC_Plugin_MutexUnlock();

            search_status = GSA_PLUGIN_SEARCH_STATUS_INTERRUPTED;
            cmdc_plugin_status = GSA_PLUGIN_STATUS_OK;
        }

        if(NULL != payload->ac_stop_notify_cb)
        {
            payload->ac_stop_notify_cb(payload->autocomplete_handle,
                                       search_status,
                                       payload->user_ctxt);
        }

        GSA_CMDC_Plugin_Free(payload);
        payload = NULL;
    }

    cmdc_plugin_status = cmdc_plugin_status;

    GCPL_DBG_EXIT(cmdc_plugin_status);
}


/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_DestroyACSessionHandler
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
void GSA_CMDC_Plugin_DestroyACSessionHandler(GSA_CMDC_PLUGIN_EV_TYPE event_type,
                                             void *handler_param)
{
    GSA_CMDC_PLUGIN_AUTOCOMPLETE_SESSION *ac_session = NULL;
    GSA_CMDC_PLUGIN_DESTROY_AC_PAYLOAD *payload = (GSA_CMDC_PLUGIN_DESTROY_AC_PAYLOAD *)handler_param;
    GSA_PLUGIN_STATUS cmdc_plugin_status = GSA_PLUGIN_STATUS_NOT_OK;
    SYSTEM_STATUS cmdc_req_status = CMDC_API_STATUS_FAILED;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_DestroyACSessionHandler");

    event_type = event_type;

    if(NULL != payload)
    {
        ac_session = GSA_CMDC_Plugin_GetAutocompleteSessionDetails(payload->autocomplete_handle);

        if(NULL != ac_session)
        {
            if(CMDC_API_INVALID_HANDLE != ac_session->cmdc_request_handle)
            {
                CMDC_API_Clear_Filter(ac_session->cmdc_request_handle, 0, NULL);

                CMDC_API_Clear_Sort(ac_session->cmdc_request_handle, 0, NULL);

                cmdc_req_status = CMDC_API_Destroy_PropertyCollection(GSA_CMDC_Plugin_GetCMDCClienthandle(),
                                                ac_session->propCollectionHandle);

                cmdc_req_status = CMDC_API_Destroy_Request(ac_session->cmdc_request_handle);
            }

            cmdc_plugin_status = GSA_PLUGIN_STATUS_OK;

            if(NULL != ac_session->autocomplete_config)
            {
                GSA_CMDC_Plugin_Free(ac_session->autocomplete_config);
                ac_session->autocomplete_config = NULL;
            }

            GSA_CMDC_Plugin_MutexLock();
            memset(ac_session, 0x0, sizeof(GSA_CMDC_PLUGIN_AUTOCOMPLETE_SESSION));
            ac_session->in_use = false;
            GSA_CMDC_Plugin_MutexUnlock();
        }

        GSA_CMDC_Plugin_Free(payload);
        payload = NULL;
    }

    cmdc_req_status = cmdc_req_status;
    cmdc_plugin_status = cmdc_plugin_status;

    GCPL_DBG_EXIT(cmdc_plugin_status);
}


/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_ACNotifyResultHandler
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
void GSA_CMDC_Plugin_ACNotifyResultHandler(GSA_CMDC_PLUGIN_EV_TYPE payload_type,
                                           void *handler_param)
{
    GSA_CMDC_PLUGIN_AC_RESULTS_PAYLOAD *payload = (GSA_CMDC_PLUGIN_AC_RESULTS_PAYLOAD*)handler_param;
    GSA_CMDC_PLUGIN_INT_STATUS int_status = GSA_CMDC_PLUGIN_STATUS_NOT_OK;
    SYSTEMUTIL_DLIST_List_t dlist = SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;
    GSA_SYSTEM_STRING next_char_set = SYSTEMSTRING_NULL_HANDLE;
    GSA_CMDC_PLUGIN_AUTOCOMPLETE_SESSION *ac_session = NULL;
    CMDC_API_Object_Handle suggestion_handle = CMDC_API_INVALID_HANDLE;
    uint32_t property_id[GSA_CMDC_PLUGIN_MAX_LABELLED_SUGGESTIONS] = {0U};
    uint32_t property_object_id = 0U;
    SYSTEM_STATUS cmdc_req_status = CMDC_API_STATUS_FAILED;
    uint32_t num_of_available_letters = 0U;
    uint32_t num_result_elems = 0U;
    int16_t property_index =0;
    bool iterator_flag = false;
    uint32_t num_loc_objects = 1U;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_ACNotifyResultHandler");

    payload_type = payload_type;

    do
    {
        if(NULL == payload)
        {
            GCPL_DBG_ERROR((" Payload is NULL"));
            break;
        }

        ac_session = GSA_CMDC_Plugin_GetAutocompleteSessionDetails(payload->autocomplete_handle);

        if(NULL == ac_session)
        {
            GCPL_DBG_ERROR((" AC session is not existing with ac handle 0x%x", payload->autocomplete_handle));
            break;
        }

        if(NULL == ac_session->autocomplete_config)
        {
            GCPL_DBG_ERROR(("AC config is NULL"));
            break;
        }

        if((CMDC_API_INVALID_HANDLE == payload->response_handle) ||
           (payload->user_ctxt != ac_session->user_ctxt))
        {
            GCPL_DBG_ERROR((" response is invalid or user context is different"));
            break;
        }

        switch (ac_session->autocomplete_config->autocomplete_type)
        {
            case GSA_AUTOCOMPLETE_TYPE_INCREMENTAL:
            {
                property_object_id = CMDC_API_PROPERTY_FACET_OBJECT;
                property_id[property_index] = CMDC_API_PROPERTY_FACET_OBJECT_TEXT_FACET_VALUE;
                break;
            }

            case GSA_AUTOCOMPLETE_TYPE_MULTIWORD:
            {
               suggestion_handle = payload->response_handle;
               property_id[property_index] = CMDC_API_PROPERTY_MULTIWORD_SUGGESTION_S_SUGGESTIONS;
               break;
            }

            case GSA_AUTOCOMPLETE_TYPE_LABELED_SUGGESTION:
            {
                property_object_id = CMDC_API_PROPERTY_LABELED_MULTIWORD_SUGGESTION_OBJECT;
                /* In Labelled suggestion there are multiple properties to query for. */
                property_id[property_index++] = CMDC_API_PROPERTY_LABELED_MULTIWORD_SUGGESTION_S_TITLE;
                property_id[property_index++] = CMDC_API_PROPERTY_LABELED_MULTIWORD_SUGGESTION_S_CAST;
                property_id[property_index] = CMDC_API_PROPERTY_LABELED_MULTIWORD_SUGGESTION_S_KEYWORD;
                break;
            }

            default:
            {
                property_object_id = CMDC_API_PROPERTY_SUGGESTION_OBJECT;
                property_id[property_index] = CMDC_API_PROPERTY_SUGGESTION_OBJECT_KEYWORD;
                break;
            }
        }

        if (GSA_AUTOCOMPLETE_TYPE_MULTIWORD != ac_session->autocomplete_config->autocomplete_type)
        {
            num_loc_objects = 1U;
            cmdc_req_status = CMDC_API_Get_PropertyObject(payload->response_handle,
                                                          property_object_id,
                                                          0U,
                                                          &num_loc_objects,
                                                          &suggestion_handle);

            if((CMDC_API_STATUS_OK != cmdc_req_status) ||
               (CMDC_API_INVALID_HANDLE == suggestion_handle))
            {
                GCPL_DBG_ERROR((" object handles are not acquired cmdc status 0x%x", cmdc_req_status));
                break;
            }

            GCPL_DBG_INFO((" num_loc_objects 0x%x", num_loc_objects));
        }

        if (GSA_CMDC_PLUGIN_STATUS_OK != (int_status = GSA_CMDC_Plugin_CreateACDListResults(suggestion_handle,
                                                      ac_session,
                                                      &dlist,
                                                      property_id,
                                                      &num_result_elems)))
        {
            GCPL_DBG_INFO((" GSA_CMDC_Plugin_CreateACDListResults failed plugin_status = [0x%x]",int_status));
            break;
        }

        /* NEXT_POSSIBLE_LETTERS filter is applicable only for normal suggestion.
           This filter is not required for incremental search. Because incremental search is
           giving multiple words suggestion (like google)*/
        if((GSA_NEXT_CHAR_SUPPORT_REQUIRED == ac_session->autocomplete_config->next_char_support) &&
           (GSA_AUTOCOMPLETE_TYPE_NORMAL == ac_session->autocomplete_config->autocomplete_type))
        {
            /* next_char_set can be a NULL handle when there is no next possible letters but
                         the result DLIST still could be a valid one & GSA should be notified */
            if (GSA_CMDC_PLUGIN_STATUS_OK != GSA_CMDC_PLUGIN_AC_GetNextCharSetHandle(suggestion_handle,
                                                              ac_session->autocomplete_config->lang_handle,
                                                              &next_char_set,
                                                              &num_of_available_letters))
            {
                GCPL_DBG_ERROR(("Not able to retrieve next possible letters"));
            }

            GCPL_DBG_INFO((" Letters handles :0x%x\n",next_char_set));
        }
    }while(iterator_flag);

    if((GSA_CMDC_PLUGIN_STATUS_OK == int_status) && (NULL != ac_session) &&
       (NULL != ac_session->autocomplete_notify_result_cb))
    {
        GCPL_DBG_INFO(("Notify callback with search status GSA_PLUGIN_SEARCH_STATUS_COMPLETED"));

        (void)ac_session->autocomplete_notify_result_cb(ac_session->session_handle,
                                                        GSA_PLUGIN_SEARCH_STATUS_COMPLETED,
                                                        (GSA_RESULT_SYSTEM_DLIST)dlist,
                                                        num_result_elems,
                                                        next_char_set,
                                                        num_of_available_letters,
                                                        ac_session->user_ctxt);
    }
    else
    {
        int_status = GSA_CMDC_PLUGIN_STATUS_NOT_OK;
        num_result_elems = 0U;

        if(SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE != dlist)
        {
            GSA_CMDC_Plugin_DestroyDList(dlist, GSA_RESULT_TYPE_AUTOCOMPLETE_RESULT_ELEM);
        }

        if((NULL != ac_session) &&
           (NULL != ac_session->autocomplete_notify_result_cb))
        {
            GCPL_DBG_ERROR(("Notify callback with search status GSA_PLUGIN_SEARCH_STATUS_FAILED"));

            (void)ac_session->autocomplete_notify_result_cb(ac_session->session_handle,
                                                            GSA_PLUGIN_SEARCH_STATUS_FAILED,
                                                            SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE,
                                                            num_result_elems,
                                                            SYSTEMSTRING_NULL_HANDLE,
                                                            num_of_available_letters,
                                                            ac_session->user_ctxt);
        }
    }

    if(NULL != payload)
    {
        CMDC_API_Destroy_Response(GSA_CMDC_Plugin_GetCMDCClienthandle(),
                                  payload->response_handle);

        GSA_CMDC_Plugin_Free(payload);
        payload = NULL;
    }

    GCPL_DBG_EXIT(int_status);
}

/*******************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_StartSearchSessHandler
*
*******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
*******************************************************************************/
void GSA_CMDC_Plugin_StartSearchSessHandler(GSA_CMDC_PLUGIN_EV_TYPE event_type,
                                            void *handler_param)
{
    GSA_PLUGIN_STATUS cmdc_plugin_status = GSA_PLUGIN_STATUS_NOT_OK;
    GSA_CMDC_PLUGIN_SEARCH_SESSION *search_session = NULL;
    GSA_CMDC_PLUGIN_START_SEARCH_PAYLOAD *start_search_payload = NULL;
    SYSTEM_STATUS cmdc_req_status = CMDC_API_STATUS_FAILED;
    GSA_CMDC_PLUGIN_OPERATION_CRITERIA operation_criteria = {0};
    CMDC_API_Request_Config_Params_t configParams;
    GSA_PLUGIN_SEARCH_RESPONSE notify_search_response = {GSA_PLUGIN_SEARCH_STATUS_FAILED, GSA_ERROR_SOURCE_UNDEF, GSA_ERROR_ID_UNDEF, NULL};
    GSA_CMDC_PLUGIN_SEARCH_STATE session_state = GSA_CMDC_PLUGIN_SEARCH_STATE_FAILED;
    GSA_CMDC_PLUGIN_RETRIEVE_INFO *retrieve_info = NULL;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_StartSearchSessHandler");
    GCPL_UNUSED_VARIABLE(event_type);

    start_search_payload = (GSA_CMDC_PLUGIN_START_SEARCH_PAYLOAD *)handler_param;
    if(NULL != start_search_payload)
    {
        search_session = GSA_CMDC_Plugin_GetSearchSessionDetails(start_search_payload->search_handle);
        retrieve_info = (GSA_CMDC_PLUGIN_RETRIEVE_INFO *)GSA_CMDC_Plugin_Malloc(sizeof(GSA_CMDC_PLUGIN_RETRIEVE_INFO));

        if((NULL != search_session) && (NULL != retrieve_info))
        {
            search_session->search_status_notify_cb = start_search_payload->status_notify_cb;
            search_session->search_user_ctxt = start_search_payload->user_ctxt;
            search_session->criteria_bag = start_search_payload->criteria_bag;
            search_session->cmdc_expand_req_handle = CMDC_API_INVALID_HANDLE;
            search_session->cmdc_search_req_handle = CMDC_API_INVALID_HANDLE;
            search_session->search_source = start_search_payload->search_source;
            search_session->results_user_tag = (GSA_PLUGIN_USER_CTX)retrieve_info;

            /* Initialize retrieve_info structure */
            retrieve_info->requested_indx = 0U;
            retrieve_info->req_direction = CMDC_API_PB_FILTER_DIRECTION_FORWARD;

            /* Reset Response info before starting the session */
            memset(&(search_session->response_info), 0x0, sizeof(GSA_CMDC_PLUGIN_CMDC_RESPONSE_INFO));
            search_session->response_info.result_locator = SYSTEMSTRING_NULL_HANDLE;
            search_session->response_info.response_handle = CMDC_API_INVALID_HANDLE;

            cmdc_req_status = CMDC_API_Create_RequestHandle(GSA_CMDC_Plugin_GetCMDCClienthandle(),
                                                            &(search_session->cmdc_search_req_handle));

            GCPL_DBG_INFO(("Created CMDC request handle = 0x%X, cmdc_req_status = 0x%X", search_session->cmdc_search_req_handle,
                                                                                         cmdc_req_status));

            if(CMDC_API_STATUS_OK == cmdc_req_status)
            {
                operation_criteria.request_handle = search_session->cmdc_search_req_handle;
                operation_criteria.operation_type = GSA_CMDC_PLUGIN_SEARCH_OPERATION;
                operation_criteria.criteria_handle = search_session->criteria_bag;

                /* Set request configuration retrieval type and may be updated
                   while parsing filter criteria */
                configParams.reqId = CMDC_API_RETRIEVAL_TYPE_CONTENT_LIST;
                operation_criteria.cmdc_retrv_type = &(configParams.reqId);

                cmdc_plugin_status = GSA_CMDC_Plugin_GetSessionCriteria(&operation_criteria);

                if(GSA_PLUGIN_STATUS_OK == cmdc_plugin_status)
                {
                    search_session->search_config =
                                (GSA_SEARCH_CONFIGURATIONS *)operation_criteria.operation_config;

                    cmdc_plugin_status = GSA_CMDC_Plugin_FrameCMDCContentRequest(operation_criteria,
                                                                                 (void *)search_session);
                    if(GSA_PLUGIN_STATUS_OK == cmdc_plugin_status)
                    {
                        GCPL_DBG_INFO(("req_id 0x%x", configParams.reqId));

                        configParams.callback = GSA_CMDC_Plugin_NotifySearchStatus;
                        configParams.prop_collection_handle = g_gsa_cmdc_plugin_search_prop_col_hdl;
                        configParams.user_tag = search_session->results_user_tag;
                        configParams.prop_set_id = NULL;

                        cmdc_req_status = CMDC_API_Configure_Request(search_session->cmdc_search_req_handle,
                                                                     CMDC_API_REQUEST_CONFIG_PARAMS,
                                                                     (void *)&configParams);

                        if((CMDC_API_STATUS_OK == cmdc_req_status)&&
                           (CMDC_API_Perform_Request(search_session->cmdc_search_req_handle) == CMDC_API_STATUS_OK))
                        {
                            GCPL_DBG_INFO(("CMDC search request initiated, req_handle = %lu", search_session->cmdc_search_req_handle));
                            session_state = GSA_CMDC_PLUGIN_SEARCH_STATE_STARTED;
                            notify_search_response.search_status = GSA_PLUGIN_SEARCH_STATUS_INITIATED;
                        }
                        else
                        {
                            session_state = GSA_CMDC_PLUGIN_SEARCH_STATE_FAILED;
                            notify_search_response.search_status = GSA_PLUGIN_SEARCH_STATUS_FAILED;
                            cmdc_plugin_status = GSA_PLUGIN_STATUS_NOT_OK;
                        }
                    }
                }
            }
        }

        if(NULL != search_session)
        {
            search_session->state = session_state;
        }

        if(NULL != start_search_payload->status_notify_cb)
        {
            GCPL_DBG_INFO(("Notifying search status %lu to GSA", notify_search_response.search_status));
            start_search_payload->status_notify_cb(start_search_payload->search_handle,
                                                   &notify_search_response,
                                                   0,
                                                   start_search_payload->user_ctxt);
        }

        GSA_CMDC_Plugin_Free((void *)start_search_payload);
        start_search_payload = NULL;
    }

    GCPL_DBG_EXIT(cmdc_plugin_status);
}


/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_StartSearchSessHandler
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
void GSA_CMDC_Plugin_StopSearchSessHandler(GSA_CMDC_PLUGIN_EV_TYPE event_type,
                                           void *handler_param)
{
    GSA_CMDC_PLUGIN_SEARCH_SESSION *search_session = NULL;
    GSA_CMDC_PLUGIN_STOP_SEARCH_PAYLOAD *stop_search_payload = NULL;
    GSA_PLUGIN_SEARCH_STATUS stop_search_status = GSA_PLUGIN_SEARCH_STATUS_FAILED;
    SYSTEM_STATUS cmdc_req_status = CMDC_API_STATUS_FAILED;
    GSA_CMDC_PLUGIN_RETRIEVE_INFO *retrieve_info = NULL;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_StopSearchSessHandler");
    GCPL_UNUSED_VARIABLE(event_type);

    stop_search_payload = (GSA_CMDC_PLUGIN_STOP_SEARCH_PAYLOAD *)handler_param;
    if(NULL != stop_search_payload)
    {
        search_session = GSA_CMDC_Plugin_GetSearchSessionDetails(stop_search_payload->search_handle);
        if(NULL != search_session)
        {
            if(GSA_CMDC_PLUGIN_SEARCH_STATE_STARTED == search_session->state)
            {
                cmdc_req_status = CMDC_API_Cancel_Request(search_session->cmdc_search_req_handle);
            }

            search_session->state = GSA_CMDC_PLUGIN_SEARCH_STATE_STOPPED;
            GSA_CMDC_Plugin_MutexLock();
            search_session->search_status_notify_cb = NULL;
            search_session->search_user_ctxt = 0;
            GSA_CMDC_Plugin_MutexUnlock();

            /* free the retrieval context if any */
            retrieve_info = (GSA_CMDC_PLUGIN_RETRIEVE_INFO *)search_session->results_user_tag;
            if(NULL != retrieve_info)
            {
                GSA_CMDC_Plugin_Free(retrieve_info);
                search_session->results_user_tag = 0;
            }

            stop_search_status = GSA_PLUGIN_SEARCH_STATUS_INTERRUPTED;
        }

        if(NULL != stop_search_payload->stop_notify_cb)
        {
            stop_search_payload->stop_notify_cb(stop_search_payload->search_handle,
                                                stop_search_status,
                                                stop_search_payload->user_ctxt);
        }

        GSA_CMDC_Plugin_Free((void *)stop_search_payload);
        stop_search_payload = NULL;
    }

    GCPL_UNUSED_VARIABLE(cmdc_req_status);
    GCPL_DBG_EXIT(cmdc_req_status);
}


/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_CloseSearchSessHandler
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
void GSA_CMDC_Plugin_CloseSearchSessHandler(GSA_CMDC_PLUGIN_EV_TYPE event_type,
                                            void *handler_param)
{
    GSA_CMDC_PLUGIN_SEARCH_SESSION *search_session = NULL;
    GSA_CMDC_PLUGIN_CLOSE_SEARCH_PAYLOAD *close_search_payload = NULL;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_CloseSearchSessHandler");
    GCPL_UNUSED_VARIABLE(event_type);

    close_search_payload = (GSA_CMDC_PLUGIN_CLOSE_SEARCH_PAYLOAD *)handler_param;
    if(NULL != close_search_payload)
    {
        search_session = GSA_CMDC_Plugin_GetSearchSessionDetails(close_search_payload->search_handle);
        if(NULL != search_session)
        {
            if(CMDC_API_INVALID_HANDLE != search_session->cmdc_expand_req_handle)
            {
                CMDC_API_Clear_Filter(search_session->cmdc_expand_req_handle, 0, NULL);
                CMDC_API_Clear_Sort(search_session->cmdc_expand_req_handle, 0, NULL);

                CMDC_API_Destroy_Request(search_session->cmdc_expand_req_handle);
            }

            if(SYSTEMSTRING_NULL_HANDLE != search_session->response_info.result_locator)
            {
                SYSTEMSTRING_Destroy(search_session->response_info.result_locator);
            }

            if(CMDC_API_INVALID_HANDLE != search_session->cmdc_search_req_handle)
            {
                GCPL_DBG_INFO((" req handle %d", search_session->cmdc_search_req_handle));

                CMDC_API_Clear_Filter(search_session->cmdc_search_req_handle, 0, NULL);
                CMDC_API_Clear_Sort(search_session->cmdc_search_req_handle, 0, NULL);
                CMDC_API_Destroy_Request(search_session->cmdc_search_req_handle);
            }

            if(CMDC_API_INVALID_HANDLE != search_session->response_info.response_handle)
            {
                CMDC_API_Destroy_Response(GSA_CMDC_Plugin_GetCMDCClienthandle(),
                                          search_session->response_info.response_handle);
                search_session->response_info.response_handle = CMDC_API_INVALID_HANDLE;
            }

            if(NULL != search_session->search_config)
            {
                GSA_CMDC_Plugin_Free(search_session->search_config);
            }

            /* If retrieval failed but still waiting for CMDC-C callback and close arrived then
               retrieval info provided as user context should be destroyed. */
            if(NULL != (void *)(search_session->results_user_tag))
            {
                GSA_CMDC_Plugin_Free((void *)(search_session->results_user_tag));
                search_session->results_user_tag = 0;
            }

            GSA_CMDC_Plugin_MutexLock();
            memset(search_session, 0x0, sizeof(GSA_CMDC_PLUGIN_SEARCH_SESSION));
            search_session->in_use = false;
            GSA_CMDC_Plugin_MutexUnlock();
        }

        GSA_CMDC_Plugin_Free((void *)close_search_payload);
        close_search_payload = NULL;
    }

    GCPL_DBG_EXIT(0);
}


/*******************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_NotifySearchStatusHandler
*
*******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
*******************************************************************************/
void GSA_CMDC_Plugin_NotifySearchStatusHandler(GSA_CMDC_PLUGIN_EV_TYPE event_type,
                                               void *handler_param)
{
    GSA_PLUGIN_STATUS cmdc_plugin_status = GSA_PLUGIN_STATUS_NOT_OK;
    GSA_CMDC_PLUGIN_SEARCH_SESSION *search_session = NULL;
    SYSTEM_STATUS cmdc_req_status = CMDC_API_STATUS_FAILED;
    GSA_CMDC_PLUGIN_SEARCH_STATUS_PAYLOAD *search_status_payload = NULL;
    CMDC_API_Object_Handle content_handle = CMDC_API_INVALID_HANDLE;
    CMDC_API_Object_Handle object_handle = 0U;
    SYSTEMSTRING_Handle str_locator = SYSTEMSTRING_NULL_HANDLE;
    uint32_t num_loc_objects = 0U;
    uint32_t total_available_results = 0U;
    uint32_t results_acquired = 0U;
    uint32_t property_id = 0U;
    uint32_t content_needed = 0U;
    GSA_CMDC_PLUGIN_RETRIEVE_INFO *retrieve_info = NULL;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_NotifySearchStatusHandler");
    GCPL_UNUSED_VARIABLE(event_type);

    search_status_payload = (GSA_CMDC_PLUGIN_SEARCH_STATUS_PAYLOAD *)handler_param;
    if(NULL != search_status_payload)
    {
        search_session = GSA_CMDC_Plugin_GetSearchSessDetailsByReqHandle(search_status_payload->cmdc_req_hdl);

        GCPL_DBG_INFO(("Current state 0x%x CMDC gsa_plgn search status 0x%x", search_session->state, search_status_payload->search_status_response.search_status));

        if((NULL != search_session) &&
           (CMDC_API_INVALID_HANDLE != GSA_CMDC_Plugin_GetCMDCClienthandle()) &&
           (search_status_payload->resp_user_tag == (CMDC_API_UserTag)search_session->results_user_tag) &&
           (GSA_CMDC_PLUGIN_SEARCH_STATE_STARTED == search_session->state))
        {

            if(GSA_PLUGIN_SEARCH_STATUS_COMPLETED == search_status_payload->search_status_response.search_status)
            {
                search_session->response_info.response_handle = search_status_payload->response_handle;
                search_session->retrieval_type = search_status_payload->response_type;
                retrieve_info = (GSA_CMDC_PLUGIN_RETRIEVE_INFO *)search_session->results_user_tag;

                total_available_results = search_status_payload->total_available_results;

                /* check whether application configured max search results */
                if(NULL != search_session->search_config)
                {
                    GCPL_DBG_INFO(("total matching results = %lu, application configured count = %lu",
                                                    total_available_results,
                                                    search_session->search_config->max_results_req));

                    /* Check if max_results_req is not zero, so that the total_available_results takes a non-zero value
                       for successful retrieval of the results */
                    if((search_session->search_config->max_results_req != 0U) &&
                       (total_available_results > search_session->search_config->max_results_req))
                    {
                        total_available_results = search_session->search_config->max_results_req;
                    }
                }

                (void)GSA_CMDC_Plugin_GetContentObjHdlAndPropId(search_status_payload->response_handle,
                                                                search_status_payload->response_type,
                                                                &object_handle,
                                                                &property_id);

                CMDC_API_Get_PropertyCount(object_handle,
                                           property_id,
                                           &results_acquired);

                if((results_acquired > 0U) && (NULL != retrieve_info))
                {
                    if(CMDC_API_PB_FILTER_DIRECTION_FORWARD == retrieve_info->req_direction)
                    {
                        content_needed = (results_acquired - 1);
                    }
                    else
                    {
                        content_needed = 0U;
                    }

                    num_loc_objects = 1U;
                    cmdc_req_status = CMDC_API_Get_PropertyObject(object_handle,
                                                                  property_id,
                                                                  content_needed,
                                                                  &num_loc_objects,
                                                                  &content_handle);

                    if(CMDC_API_STATUS_OK == cmdc_req_status)
                    {
                        num_loc_objects = 1U;
                        cmdc_req_status = CMDC_API_Create_PropertyString(content_handle,
                                                                         CMDC_API_PROPERTY_CONTENT_S_LOCATOR,
                                                                         0,
                                                                         &num_loc_objects,
                                                                         &str_locator);
                    }

                    GSA_CMDC_Plugin_UpdateResponseIndices(results_acquired,
                                                          total_available_results,
                                                          str_locator,
                                                          search_status_payload->response_handle,
                                                          retrieve_info,
                                                          &(search_session->response_info));
                }
                cmdc_plugin_status = GSA_PLUGIN_STATUS_OK;
                search_session->state = GSA_CMDC_PLUGIN_SEARCH_STATE_COMPLETED;
            }
            else
            {
                search_session->state = GSA_CMDC_PLUGIN_SEARCH_STATE_FAILED;
                search_session->response_info.total_available_results = 0U;
            }

            if(NULL != search_session->search_status_notify_cb)
            {
                (void)search_session->search_status_notify_cb(search_session->session_handle,
                                                              &search_status_payload->search_status_response,
                                                              total_available_results,
                                                              search_session->search_user_ctxt);
            }
        }
        else
        {
            if(NULL != search_status_payload->search_status_response.search_error_description)
            {
                SYSTEMSTRING_Destroy(search_status_payload->search_status_response.search_error_description);
            }
            CMDC_API_Destroy_Response(GSA_CMDC_Plugin_GetCMDCClienthandle(),
                                      search_status_payload->response_handle);
        }

        GSA_CMDC_Plugin_Free((void *)search_status_payload);
        search_status_payload = NULL;
    }

    GCPL_UNUSED_VARIABLE(cmdc_plugin_status);
    GCPL_DBG_EXIT(cmdc_plugin_status);
}


/*******************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_RtrvSearchResultsHandler
*
*******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
*******************************************************************************/
void GSA_CMDC_Plugin_RtrvSearchResultsHandler(GSA_CMDC_PLUGIN_EV_TYPE event_type,
                                              void *handler_param)
{
    GSA_CMDC_PLUGIN_SEARCH_SESSION *search_session = NULL;
    GSA_CMDC_PLUGIN_RTRV_SEARCH_RESULTS_PAYLOAD *rtrv_results_payload = NULL;
    GSA_PLUGIN_STATUS cmdc_plugin_status = GSA_PLUGIN_STATUS_NOT_OK;
    bool request_required = true;
    bool destroy_resp_flag = false;
    uint32_t request_end_index = 0U;
    int32_t request_skip_index = 0;
    uint32_t num_request_elems = 0U;
    uint32_t req_direction = 0U;
    uint32_t num_resp_elems = 0U;
    uint32_t resp_rtrv_index = 0U;
    SYSTEM_STATUS system_util_status;
    uint32_t matching_resp_elems = 0U;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_RtrvSearchResultsHandler");
    GCPL_UNUSED_VARIABLE(event_type);

    rtrv_results_payload = (GSA_CMDC_PLUGIN_RTRV_SEARCH_RESULTS_PAYLOAD *)handler_param;
    if(NULL != rtrv_results_payload)
    {
        search_session = GSA_CMDC_Plugin_GetSearchSessionDetails(rtrv_results_payload->search_handle);
        if(NULL != search_session)
        {

            GSA_CMDC_Plugin_MutexLock();
            search_session->retrieved_num_results = 0;
            search_session->retrieval_status = GSA_CMDC_PLUGIN_RETRIEVAL_STATE_IN_PROGRESS;
            search_session->result_dlist = SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;
            search_session->retrieval_behaviour = rtrv_results_payload->retrieval_behaviour;
            GSA_CMDC_Plugin_MutexUnlock();

            request_end_index = (rtrv_results_payload->retrieval_index + rtrv_results_payload->req_num_elements) - 1;

            GCPL_DBG_INFO(("response_low_index = %lu, response_high_index = %lu, total_available_results = %lu",
                                    search_session->response_info.response_low_index,
                                    search_session->response_info.response_high_index,
                                    search_session->response_info.total_available_results));

            /* round-off if required last index is greater than available */
            if(request_end_index >= search_session->response_info.total_available_results)
            {
                if(GSA_CAROUSEL_MODE_ON != search_session->carousel_mode)
                {
                    request_end_index = search_session->response_info.total_available_results - 1;
                    rtrv_results_payload->req_num_elements = (request_end_index - rtrv_results_payload->retrieval_index) + 1;

                    GCPL_DBG_INFO(("Non carousel mode, limiting the request_end_indx to results available"));
                }
                else
                {
                    GCPL_DBG_INFO(("carousel mode, not limiting the request_end_indx = %lu", request_end_index));
                }
            }

            /* Identifying number of results required from both stored response and request */
            if(search_session->response_info.total_available_results > rtrv_results_payload->retrieval_index)
            {
                if(true == GSA_CMDC_Plugin_isRequestStartIndexInCacheRange(&(search_session->response_info),
                                                                           rtrv_results_payload->retrieval_index,
                                                                           request_end_index,
                                                                           &matching_resp_elems,
                                                                           &resp_rtrv_index))
                {
                    request_skip_index = 1U;
                    req_direction = CMDC_API_PB_FILTER_DIRECTION_FORWARD;
                }
                else if(true == GSA_CMDC_Plugin_isRequestEndIndexInCacheRange(&(search_session->response_info),
                                                                              rtrv_results_payload->retrieval_index,
                                                                              request_end_index,
                                                                              &matching_resp_elems,
                                                                              &resp_rtrv_index))
                {
                    request_skip_index = (search_session->response_info.response_high_index - search_session->response_info.response_low_index) + 1;
                    req_direction = CMDC_API_PB_FILTER_DIRECTION_BACKWARD;
                }
                else
                {
                    GSA_CMDC_Plugin_GetNearestSkipIndex(&(search_session->response_info),
                                                        rtrv_results_payload->retrieval_index,
                                                        request_end_index,
                                                        search_session->carousel_mode,
                                                        &request_skip_index,
                                                        &req_direction);

                    /* need to go on-demand for all the requested content */
                    matching_resp_elems = 0U;
                }

                /* if all results are available in cache */
                if(matching_resp_elems >= rtrv_results_payload->req_num_elements)
                {
                    cmdc_plugin_status = GSA_PLUGIN_STATUS_OK;
                    request_required = false;

                    num_resp_elems = rtrv_results_payload->req_num_elements;
                    GCPL_DBG_INFO(("on-demand query not reqd, matching results = %lu, required results = %lu", matching_resp_elems,
                                                                                                               num_resp_elems));
                }
                else
                {
                    /* few/no matching results, go on-demand for other contents */
                    num_resp_elems = matching_resp_elems;

                    request_required = true;
                    num_request_elems = (rtrv_results_payload->req_num_elements - matching_resp_elems);

                    GCPL_DBG_INFO(("on-demand query required, matching results = %u, required results = %u", matching_resp_elems,
                                                                                                             num_request_elems));
                }
            }
            else
            {
                GCPL_DBG_ERROR(("GSA requested wrong retrieval index, so not honoring this request"));
                request_required = false;
            }

            GCPL_DBG_INFO(("elements reqd on-demand = %lu, skip_indx = %d", num_request_elems,
                                                                            request_skip_index));

            GCPL_DBG_INFO(("matching resp elems = %lu, resp retrieval indx = %lu", num_resp_elems,
                                                                                   resp_rtrv_index));

            /* Initiate a search request if results are required on-demand */
            if(request_required)
            {
                cmdc_plugin_status = GSA_CMDC_Plugin_RequestSearchContents(search_session,
                                                                           search_session->response_info.response_high_index,
                                                                           request_skip_index,
                                                                           num_request_elems,
                                                                           req_direction);

                if(GSA_PLUGIN_STATUS_OK == cmdc_plugin_status)
                {
                    destroy_resp_flag = true;
                }
            }

            if((0U != num_resp_elems) && (GSA_PLUGIN_STATUS_OK == cmdc_plugin_status) &&
               (CMDC_API_INVALID_HANDLE != search_session->response_info.response_handle))
            {
                cmdc_plugin_status = GSA_PLUGIN_STATUS_NOT_OK;

                system_util_status = SYSTEMUTIL_DLIST_Create(&(search_session->result_dlist),
                                                             g_gsa_cmdc_plugin_context,
                                                             rtrv_results_payload->req_num_elements);

                if(SYSTEMUTIL_STATUS_OK == system_util_status)
                {
                    cmdc_plugin_status = GSA_CMDC_Plugin_CollectCMDCRespContents(search_session,
                                                                                 resp_rtrv_index,
                                                                                 &num_resp_elems);
                }

                if(GSA_PLUGIN_STATUS_OK != cmdc_plugin_status)
                {
                    destroy_resp_flag = false;

                    if(SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE != search_session->result_dlist)
                    {
                        (void)GSA_CMDC_Plugin_DestroyDList(search_session->result_dlist,
                                                           GSA_RESULT_TYPE_SEARCH_RESULT_ELEM);
                        search_session->result_dlist = SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;
                    }
                }
                else
                {
                    GSA_CMDC_Plugin_MutexLock();
                    search_session->retrieved_num_results += num_resp_elems;
                    GSA_CMDC_Plugin_MutexUnlock();
                }
            }

            GCPL_DBG_INFO((" rtrv_status 0x%x req_req 0x%x plugin_status 0x%x",search_session->retrieval_status,
                                                 request_required,
                                                 cmdc_plugin_status));

            GSA_CMDC_Plugin_MutexLock();
            if((GSA_CMDC_PLUGIN_RETRIEVAL_STATE_IN_PROGRESS == search_session->retrieval_status) &&
               (((!request_required) && (GSA_PLUGIN_STATUS_OK == cmdc_plugin_status)) ||
                (GSA_PLUGIN_STATUS_NOT_OK == cmdc_plugin_status)))
            {
                if(GSA_PLUGIN_STATUS_OK == cmdc_plugin_status)
                {
                    search_session->retrieval_status = GSA_CMDC_PLUGIN_RETRIEVAL_STATE_SUCCESS;
                    GCPL_DBG_INFO((" GSA_CMDC_PLUGIN_RETRIEVAL_STATE_SUCCESS"));
                }
                else
                {
                    search_session->retrieval_status = GSA_CMDC_PLUGIN_RETRIEVAL_STATE_FAILED;
                    destroy_resp_flag = false;
                    GCPL_DBG_ERROR((" GSA_CMDC_PLUGIN_RETRIEVAL_STATE_FAILED"));
                }

                /* Notify the retrieval results/status */
                cmdc_plugin_status = GSA_CMDC_Plugin_RtrvSearchResultsNotify(search_session);
                if(GSA_PLUGIN_STATUS_OK != cmdc_plugin_status)
                {
                    GCPL_DBG_ERROR(("GSA_CMDC_Plugin_RtrvSearchResultsNotify failed = %d",cmdc_plugin_status));
                }
            }
            GSA_CMDC_Plugin_MutexUnlock();
        }

        if((destroy_resp_flag) && (NULL != search_session))
        {
            CMDC_API_Destroy_Response(GSA_CMDC_Plugin_GetCMDCClienthandle(),
                                      search_session->response_info.response_handle);

            search_session->response_info.response_handle = CMDC_API_INVALID_HANDLE;
        }

        GSA_CMDC_Plugin_Free((void *)rtrv_results_payload);
        rtrv_results_payload = NULL;
    }

    GCPL_DBG_EXIT(cmdc_plugin_status);
}


/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_RtrvSearchResultsCbHandler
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
void GSA_CMDC_Plugin_RtrvSearchResultsCbHandler(GSA_CMDC_PLUGIN_EV_TYPE event_type,
                                                void *handler_param)
{
    GSA_CMDC_PLUGIN_SEARCH_SESSION *search_session = NULL;
    GSA_CMDC_PLUGIN_SEARCH_STATUS_PAYLOAD *search_status_payload = NULL;
    GSA_PLUGIN_STATUS cmdc_plugin_status = GSA_PLUGIN_STATUS_NOT_OK;
    CMDC_API_Object_Handle *content_handle = NULL;
    GSA_CMDC_PLUGIN_RETRIEVE_INFO *retrieve_info = NULL;
    uint32_t resp_result_count = 0U;
    uint32_t num_objects = 0U;
    SYSTEMSTRING_Handle str_locator = SYSTEMSTRING_NULL_HANDLE;
    SYSTEM_STATUS cmdc_req_status = CMDC_API_STATUS_FAILED;
    SYSTEM_STATUS system_util_status;
    uint32_t num_loc_objects = 0U;
    SYSTEMUTIL_DLIST_List_t temp_result_dlist = SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;
    bool iterator_flag = false;
    bool is_resp_valid = false;
    uint32_t content_needed = 0U;
    bool append_flag;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_RtrvSearchResultsCbHandler");
    GCPL_UNUSED_VARIABLE(event_type);

    search_status_payload = (GSA_CMDC_PLUGIN_SEARCH_STATUS_PAYLOAD *)handler_param;

    do
    {
        if(NULL == search_status_payload)
        {
            GCPL_DBG_ERROR(("search_status_payload is NULL"));
            break;
        }

        if(CMDC_API_INVALID_HANDLE == GSA_CMDC_Plugin_GetCMDCClienthandle())
        {
            break;
        }

        search_session = GSA_CMDC_Plugin_GetSearchSessDetailsByReqHandle(search_status_payload->cmdc_req_hdl);
        if(NULL == search_session)
        {
            GCPL_DBG_ERROR(("search_session is NULL"));
            break;
        }

        /* Cross verify user tag of CMDC response */
        if(search_status_payload->resp_user_tag != search_session->results_user_tag)
        {
            GCPL_DBG_ERROR(("Response user tag mismatch resp_tag %lu plugin_tag %lu",
                                        search_status_payload->resp_user_tag,
                                        search_session->results_user_tag));
            break;
        }

        is_resp_valid = true;

        retrieve_info = (GSA_CMDC_PLUGIN_RETRIEVE_INFO *)search_session->results_user_tag;
        if(NULL == retrieve_info)
        {
            GCPL_DBG_ERROR(("retrieve_info is NULL"));
            break;
        }

        /* Reset retrieval User context */
        search_session->results_user_tag = 0U;

        if(GSA_PLUGIN_SEARCH_STATUS_COMPLETED != search_status_payload->search_status_response.search_status)
        {
            GCPL_DBG_ERROR(("Gsa_plgn_search_status Status 0x%x ", search_status_payload->search_status_response.search_status));
            break;
        }

        cmdc_req_status = CMDC_API_Get_PropertyCount(search_status_payload->response_handle,
                                                     CMDC_API_PROPERTY_CONTENT_OBJECT,
                                                     &resp_result_count);

        GCPL_DBG_INFO(("resp_result_count %lu", resp_result_count));

        if((CMDC_API_STATUS_OK != cmdc_req_status) || (0U == resp_result_count))
        {
            GCPL_DBG_ERROR(("Not able to proper is NULL"));
            break;
        }

        content_handle = GSA_CMDC_Plugin_Malloc(resp_result_count * sizeof(CMDC_API_Object_Handle));
        if(NULL == content_handle)
        {
            GCPL_DBG_ERROR(("content_handle is NULL"));
            break;
        }

        /* Number of results can be known only after results are retrieved in case of expansion */
        if(retrieve_info->expand_flag)
        {
            retrieve_info->nb_required = resp_result_count;
        }

        num_objects = resp_result_count;
        cmdc_req_status = CMDC_API_Get_PropertyObject(search_status_payload->response_handle,
                                                      CMDC_API_PROPERTY_CONTENT_OBJECT,
                                                      0,
                                                      &num_objects,
                                                      content_handle);

        if((CMDC_API_STATUS_OK != cmdc_req_status) || (num_objects != resp_result_count))
        {
            GCPL_DBG_ERROR(("failed to get content objects 0x%x", cmdc_req_status));
            break;
        }

        /* while expanding results, no need to update response indexes */
        if(!retrieve_info->expand_flag)
        {
            /* Store last result locator for navigating next time */
            if(CMDC_API_PB_FILTER_DIRECTION_FORWARD == retrieve_info->req_direction)
            {
                content_needed = resp_result_count - 1;
            }
            else
            {
                /* Last result in forward direction is given as first result in reverse direction.
                   So store first result locator for navigating next time */
                content_needed = 0;
            }

            num_loc_objects = 1U;
            cmdc_req_status = CMDC_API_Create_PropertyString(content_handle[content_needed],
                                                             CMDC_API_PROPERTY_CONTENT_S_LOCATOR,
                                                             0U,
                                                             &num_loc_objects,
                                                             &str_locator);

            if((CMDC_API_STATUS_OK != cmdc_req_status) ||
               (SYSTEMSTRING_NULL_HANDLE == str_locator))
            {
                GCPL_DBG_ERROR(("Unable to get content locator - status 0x%x", cmdc_req_status));
                break;
            }

            GSA_CMDC_Plugin_UpdateResponseIndices(resp_result_count,
                                                  search_status_payload->total_available_results,
                                                  str_locator,
                                                  search_status_payload->response_handle,
                                                  retrieve_info,
                                                  &(search_session->response_info));

            search_status_payload->response_handle = CMDC_API_INVALID_HANDLE;
        }

        if(GSA_CMDC_PLUGIN_RETRIEVAL_STATE_IN_PROGRESS == search_session->retrieval_status)
        {
            system_util_status = SYSTEMUTIL_STATUS_OK;

            if(SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE == search_session->result_dlist)
            {
                system_util_status = SYSTEMUTIL_DLIST_Create(&(search_session->result_dlist),
                                                             g_gsa_cmdc_plugin_context,
                                                             retrieve_info->nb_required);
            }

            if(SYSTEMUTIL_STATUS_OK != system_util_status)
            {
                GCPL_DBG_ERROR(("Not able to create Dlist - status 0x%x", system_util_status));
                break;
            }

            /* Retrieval is treated as failed when required elements are more than retrieved results */
            if(resp_result_count < retrieve_info->nb_required)
            {
                GCPL_DBG_ERROR(("Retrieved less results than required num elements"));
                break;
            }

            append_flag = (CMDC_API_PB_FILTER_DIRECTION_FORWARD == retrieve_info->req_direction) ? true: false;
            cmdc_plugin_status = GSA_CMDC_Plugin_ExtractCMDCSearchResults(content_handle,
                                                                          search_session,
                                                                          &(retrieve_info->nb_required),
                                                                          append_flag);

            if(GSA_PLUGIN_STATUS_OK == cmdc_plugin_status)
            {
                search_session->retrieved_num_results += retrieve_info->nb_required;
            }
        }
    }while(iterator_flag);

    if((is_resp_valid)&&(NULL != search_session))
    {
        GSA_CMDC_Plugin_MutexLock();
        if(GSA_CMDC_PLUGIN_RETRIEVAL_STATE_IN_PROGRESS == search_session->retrieval_status)
        {
            if(GSA_PLUGIN_STATUS_OK == cmdc_plugin_status)
            {
                GCPL_DBG_INFO(("GSA_CMDC_PLUGIN_RETRIEVAL_STATE_SUCCESS"));
                search_session->retrieval_status = GSA_CMDC_PLUGIN_RETRIEVAL_STATE_SUCCESS;
            }
            else
            {
                GCPL_DBG_INFO(("GSA_CMDC_PLUGIN_RETRIEVAL_STATE_FAILED list 0x%x", search_session->result_dlist));

                if(SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE != search_session->result_dlist)
                {
                    temp_result_dlist = search_session->result_dlist;
                    search_session->result_dlist = SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;
                    search_session->retrieved_num_results = 0;
                }
                cmdc_plugin_status = GSA_PLUGIN_STATUS_NOT_OK;
                search_session->retrieval_status = GSA_CMDC_PLUGIN_RETRIEVAL_STATE_FAILED;
            }

            /* Notify the retrieval results/status */
            cmdc_plugin_status = GSA_CMDC_Plugin_RtrvSearchResultsNotify(search_session);
            if(GSA_PLUGIN_STATUS_OK != cmdc_plugin_status)
            {
                GCPL_DBG_ERROR(("GSA_CMDC_Plugin_RtrvSearchResultsNotify failed = %d",cmdc_plugin_status));
            }
        }
        else
        {
            GCPL_DBG_INFO(("Retrieval is not in progress - state 0x%x", search_session->retrieval_status));
            temp_result_dlist = search_session->result_dlist;
            search_session->result_dlist = SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;
            search_session->retrieved_num_results = 0;
        }
        GSA_CMDC_Plugin_MutexUnlock();
    }

    if(SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE != temp_result_dlist)
    {
        GSA_CMDC_Plugin_DestroyDList(temp_result_dlist, GSA_RESULT_TYPE_SEARCH_RESULT_ELEM);
    }

    if(NULL != retrieve_info)
    {
        GSA_CMDC_Plugin_Free((void *)retrieve_info);
        retrieve_info = NULL;
    }

    if(NULL != search_status_payload)
    {
        /* Response needs to be destroyed in case of failure */
        if(CMDC_API_INVALID_HANDLE != search_status_payload->response_handle)
        {
            CMDC_API_Destroy_Response(GSA_CMDC_Plugin_GetCMDCClienthandle(), search_status_payload->response_handle);
        }

        GSA_CMDC_Plugin_Free((void *)search_status_payload);
        search_status_payload = NULL;
    }

    if(NULL != content_handle)
    {
        GSA_CMDC_Plugin_Free((void *)content_handle);
        content_handle = NULL;
    }

    GCPL_DBG_EXIT(cmdc_plugin_status);
}


/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_DestroyCMDCRespHandler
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
void GSA_CMDC_Plugin_DestroyCMDCRespHandler(GSA_CMDC_PLUGIN_EV_TYPE event_type,
                                            void *handler_param)
{
    GSA_CMDC_PLUGIN_DESTROY_RESPONSE_PAYLOAD *destroy_payload = NULL;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_DestroyCMDCRespHandler");
    GCPL_UNUSED_VARIABLE(event_type);

    destroy_payload = (GSA_CMDC_PLUGIN_DESTROY_RESPONSE_PAYLOAD *)handler_param;
    if(NULL != destroy_payload)
    {
        CMDC_API_Destroy_Response(GSA_CMDC_Plugin_GetCMDCClienthandle(),
                                  destroy_payload->response_handle);

        GSA_CMDC_Plugin_Free(destroy_payload);
    }

    GCPL_DBG_EXIT(0);
    return;
}


/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_ExpdSearchResultsHandler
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
void GSA_CMDC_Plugin_ExpdSearchResultsHandler(GSA_CMDC_PLUGIN_EV_TYPE event_type,
                                              void *handler_param)
{
    GSA_CMDC_PLUGIN_SEARCH_SESSION *search_session= NULL;
    GSA_CMDC_PLUGIN_EXPD_SEARCH_RESULTS_PAYLOAD *expd_results_payload = NULL;
    GSA_PLUGIN_STATUS cmdc_plugin_status = GSA_PLUGIN_STATUS_NOT_OK;
    SYSTEM_STATUS cmdc_req_status = CMDC_API_STATUS_OK;
    CMDC_API_Request_Config_Params_t configParams;
    GSA_CMDC_PLUGIN_RETRIEVE_INFO *retrieve_info = NULL;
    uint32_t                 num_reset_filter    = 3U;
    CMDC_API_Filter_Params_t clear_filters[3]    = { CMDC_API_FILTER_S_LOCATOR, CMDC_API_FILTER_I_SKIP_INDEX,
                                                     CMDC_API_FILTER_S_JUMP};

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_ExpdSearchResultsHandler");

    event_type = event_type;

    expd_results_payload = (GSA_CMDC_PLUGIN_EXPD_SEARCH_RESULTS_PAYLOAD *)handler_param;

    if(NULL == expd_results_payload)
    {
        GCPL_DBG_ERROR(("expd_results_payload is NULL"));
    }
    else if(NULL == (search_session = GSA_CMDC_Plugin_GetSearchSessionDetails(
                                                        expd_results_payload->search_handle)))
    {
        GCPL_DBG_ERROR(("search_session is NULL"));
    }
    else
    {
        search_session->result_dlist = SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;

        /* clone the search request to expand result. If the expand req handle is
         * INVALID, then this is the first time we are going to expand for the particular
         * search. In this case, we need to set the filter which we set already for search.
         * So, clone the request [deep copy will be done here] */
        if(CMDC_API_INVALID_HANDLE == search_session->cmdc_expand_req_handle)
        {
            /* clone the existing filter params which is used by search session */
            cmdc_req_status = CMDC_API_Clone_Request(search_session->cmdc_search_req_handle,
                                                     &(search_session->cmdc_expand_req_handle));

            if(CMDC_API_STATUS_OK == cmdc_req_status)
            {
                /* clear the filter param which is not required to expand the results */
                CMDC_API_Clear_Filter(search_session->cmdc_expand_req_handle,
                                      num_reset_filter,
                                      clear_filters);
            }
        }

        if(CMDC_API_STATUS_OK == cmdc_req_status)
        {
            cmdc_plugin_status = GSA_CMDC_Plugin_SetCMDCExpandFilters(search_session, expd_results_payload->collapse_id);

            if(GSA_PLUGIN_STATUS_OK == cmdc_plugin_status)
            {
                retrieve_info = (GSA_CMDC_PLUGIN_RETRIEVE_INFO *)GSA_CMDC_Plugin_Malloc(sizeof(GSA_CMDC_PLUGIN_RETRIEVE_INFO));

                if(NULL != retrieve_info)
                {
                    retrieve_info->expand_flag = true;
                    retrieve_info->nb_required = 0U;

                    if(NULL != (void *)search_session->results_user_tag)
                    {
                        GSA_CMDC_Plugin_Free((void *)search_session->results_user_tag);
                    }

                    search_session->results_user_tag = (GSA_PLUGIN_USER_CTX)retrieve_info;

                    configParams.callback = GSA_CMDC_Plugin_RetrieveSearchResults_Cb;
                    configParams.reqId = CMDC_API_RETRIEVAL_TYPE_CONTENT_LIST;
                    configParams.prop_collection_handle = g_gsa_cmdc_plugin_search_prop_col_hdl;
                    configParams.user_tag = search_session->results_user_tag;
                    configParams.prop_set_id = NULL;

                    cmdc_req_status = CMDC_API_Configure_Request(search_session->cmdc_expand_req_handle,
                                                                 CMDC_API_REQUEST_CONFIG_PARAMS,
                                                                 (void *)&configParams);

                    if((CMDC_API_STATUS_OK != cmdc_req_status)||
                       (CMDC_API_Perform_Request(search_session->cmdc_expand_req_handle) != CMDC_API_STATUS_OK))
                    {
                        cmdc_plugin_status = GSA_PLUGIN_STATUS_NOT_OK;
                        GSA_CMDC_Plugin_Free((void *)retrieve_info);
                        search_session->results_user_tag = 0U;
                        GCPL_DBG_ERROR(("perform/config request failed with cmdc"));
                    }
                }
                else
                {
                    cmdc_plugin_status = GSA_PLUGIN_STATUS_NOT_OK;
                    GCPL_DBG_ERROR(("malloc failed size:%u", sizeof(GSA_CMDC_PLUGIN_RETRIEVE_INFO)));
                }
            }
        }
    }
    cmdc_req_status = cmdc_req_status;

    /* release GSA incase of failure */
    if(GSA_PLUGIN_STATUS_OK != cmdc_plugin_status)
    {
        GSA_CMDC_Plugin_SyncSemPost();
    }

    if(NULL != expd_results_payload)
    {
        /* Destroy System string handle cloned from GSA */
        SYSTEMSTRING_Destroy(expd_results_payload->collapse_id);
        GSA_CMDC_Plugin_Free((void *)expd_results_payload);
    }

    GCPL_DBG_EXIT(cmdc_plugin_status);
}

/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_StartQuerySessHandler
*
******************************************************************************/
/*!
*  \brief
*  Handles Start Parameter query in PLUGIN's context
*  It sets the filter paramters,facet parameters
*  configure CMDC client request and performs it
*  \param[in] event_type This is the posted event type
*  \param[in] handler_param  event handler parameters
*  \return NONE
*
******************************************************************************/
void GSA_CMDC_Plugin_StartQuerySessHandler(GSA_CMDC_PLUGIN_EV_TYPE event_type, void *handler_param)
{
    GSA_PLUGIN_STATUS cmdc_plugin_status = GSA_PLUGIN_STATUS_NOT_OK;
    GSA_CMDC_PLUGIN_START_QUERY_PAYLOAD   *start_query_payload = NULL;
    GSA_CMDC_PLUGIN_PARAMETER_QUERY_SESSION *query_session = NULL;
    SYSTEM_STATUS cmdc_req_status = CMDC_API_STATUS_FAILED;
    GSA_CMDC_PLUGIN_OPERATION_CRITERIA operation_criteria = {0};
    CMDC_API_Request_Config_Params_t configParams;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_StartQuerySessHandler");

    event_type = event_type;
    start_query_payload = (GSA_CMDC_PLUGIN_START_QUERY_PAYLOAD *)handler_param;

    if(NULL != start_query_payload)
    {
        query_session = GSA_CMDC_Plugin_GetQuerySessionDetails(start_query_payload->query_handle);
        if (query_session != NULL)
        {
            query_session->param_query_notify_cb = start_query_payload->status_notify_cb;
            query_session->user_ctxt = start_query_payload->user_ctxt;
            query_session->query_bag = start_query_payload->query_bag;
            query_session->max_results = start_query_payload->max_results;
            query_session->nb_params = start_query_payload->nb_params;
            query_session->cmdc_request_handle = CMDC_API_INVALID_HANDLE;
            query_session->pParam_list = NULL;
            query_session->pParam_list = (GSA_PARAM_TYPE*)GSA_CMDC_Plugin_Malloc(query_session->nb_params*
                                                                            sizeof(GSA_PARAM_TYPE));
            if ((NULL != query_session->pParam_list) &&
                (NULL != start_query_payload->pParam_list))
            {
                memcpy(query_session->pParam_list,start_query_payload->pParam_list,
                                        (size_t)(query_session->nb_params * (sizeof(GSA_PARAM_TYPE))));

                cmdc_req_status = CMDC_API_Create_RequestHandle(GSA_CMDC_Plugin_GetCMDCClienthandle(),
                                                    &(query_session->cmdc_request_handle));

                GCPL_DBG_INFO(("Req handle %d cmdc_req_status %d",query_session->cmdc_request_handle,
                                                        cmdc_req_status));

                /* It's not required any more better to delete */
                GSA_CMDC_Plugin_Free((void *)start_query_payload->pParam_list);
            }

            if (CMDC_API_STATUS_OK == cmdc_req_status)
            {
                /* Parameter query is similar to search */
                operation_criteria.request_handle = query_session->cmdc_request_handle;
                /* As parameter query is a kind a SEARCH only,so operation should be almost similar to SEARCH  */
                operation_criteria.operation_type = GSA_CMDC_PLUGIN_QUERY_OPERATION;
                operation_criteria.criteria_handle = query_session->query_bag;

                /* Retrieval type is also CONTENT_LIST */
                configParams.reqId = CMDC_API_RETRIEVAL_TYPE_CONTENT_LIST;
                operation_criteria.cmdc_retrv_type = &(configParams.reqId);

                cmdc_plugin_status = GSA_CMDC_Plugin_GetSessionCriteria(&operation_criteria);

                if (GSA_PLUGIN_STATUS_OK == cmdc_plugin_status)
                {
                    query_session->search_config =
                                (GSA_SEARCH_CONFIGURATIONS *)operation_criteria.operation_config;

                    /* Need to revisit this for parameter query - should be a simplified version */
                    cmdc_plugin_status = GSA_CMDC_Plugin_FrameCMDCContentRequest(operation_criteria,
                                                                                 (void *)query_session);
                    /* Now we can set the facet */
                    cmdc_plugin_status = GSA_CMDC_Plugin_SetCMDCFacetParams(query_session);

                    if(GSA_PLUGIN_STATUS_OK == cmdc_plugin_status)
                    {
                        GCPL_DBG_INFO(("req_id 0x%x", configParams.reqId));
                        configParams.callback = GSA_CMDC_Plugin_NotifyQueryStatus;
                        configParams.prop_collection_handle = g_gsa_cmdc_plugin_query_prop_col_hdl;
                        configParams.user_tag = query_session->user_ctxt;
                        configParams.prop_set_id = NULL;

                        cmdc_req_status = CMDC_API_Configure_Request(query_session->cmdc_request_handle,
                                                                     CMDC_API_REQUEST_CONFIG_PARAMS,
                                                                     (void *)&configParams);

                        GSA_CMDC_Plugin_MutexLock();
                        query_session->state = GSA_CMDC_PLUGIN_QUERY_STATE_START_INIT;
                        GSA_CMDC_Plugin_MutexUnlock();

                        if((CMDC_API_STATUS_OK == cmdc_req_status)&&
                           (CMDC_API_Perform_Request(query_session->cmdc_request_handle) == CMDC_API_STATUS_OK))
                        {
                            GSA_CMDC_Plugin_MutexLock();
                            query_session->state = GSA_CMDC_PLUGIN_QUERY_STATE_STARTED;
                            GSA_CMDC_Plugin_MutexUnlock();

                            /* May not be required to notify this to GSA - only COMPLETED or FAILED is enough */
                        }
                        else
                        {
                            GSA_CMDC_Plugin_MutexLock();
                            query_session->state = GSA_CMDC_PLUGIN_QUERY_STATE_INVALID;
                            GSA_CMDC_Plugin_MutexUnlock();
                            cmdc_plugin_status = GSA_PLUGIN_STATUS_NOT_OK;
                        }
                    }
                }
            }

            if (GSA_PLUGIN_STATUS_OK != cmdc_plugin_status)
            {
                /* In case of any other error,Callback should return FAILED */
                if(NULL != query_session->param_query_notify_cb)
                {
                    query_session->param_query_notify_cb(query_session->session_handle,
                                                            GSA_PLUGIN_SEARCH_STATUS_FAILED,
                                                            NULL,
                                                            0U,
                                                            query_session->user_ctxt);
                }
            }
        }
        GSA_CMDC_Plugin_Free((void *)start_query_payload);
    }

    cmdc_plugin_status = cmdc_plugin_status;
    GCPL_DBG_EXIT(cmdc_plugin_status);
}


/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_NotifyQueryStatusHandler
*
******************************************************************************/
/*!
*  \brief
*  When CMDC client sends the response notification asnychronously,
*  fetching the detailed response is done in PLUGIN's context
*  \param[in] event_type This is the posted event type
*  \param[in] handler_param  event handler parameters
*  \return NONE
******************************************************************************/
void GSA_CMDC_Plugin_NotifyQueryStatusHandler(GSA_CMDC_PLUGIN_EV_TYPE event_type, void *handler_param)
{
    GSA_PLUGIN_STATUS cmdc_plugin_status = GSA_PLUGIN_STATUS_NOT_OK;
    GSA_CMDC_PLUGIN_PARAMETER_QUERY_SESSION *query_session = NULL;
    GSA_CMDC_PLUGIN_QUERY_STATUS_PAYLOAD *query_status_payload = NULL;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_NotifyQueryStatusHandler");
    GCPL_UNUSED_VARIABLE(event_type);

    query_status_payload = (GSA_CMDC_PLUGIN_QUERY_STATUS_PAYLOAD *)handler_param;
    if (NULL != query_status_payload)
    {
        query_session = GSA_CMDC_Plugin_GetQuerySessionDetails(query_status_payload->query_handle);

        if((NULL != query_session) && (GSA_CMDC_PLUGIN_QUERY_STATE_STARTED == query_session->state))
        {
            query_session->response_info.response_handle = query_status_payload->response_handle;

            GCPL_DBG_INFO(("Total results available 0x%x,Max results 0x%x",
                            query_status_payload->total_available_results,
                            query_session->max_results));

            if(query_status_payload->total_available_results > query_session->max_results)
            {
                query_session->response_info.total_available_results = query_session->max_results;
            }
            else
            {
                query_session->response_info.total_available_results = query_status_payload->total_available_results;
            }

            GSA_CMDC_Plugin_MutexLock();
            query_session->state = GSA_CMDC_PLUGIN_QUERY_STATE_COMPLETED;
            GSA_CMDC_Plugin_MutexUnlock();
            cmdc_plugin_status = GSA_PLUGIN_STATUS_OK;

            (void)GSA_CMDC_Plugin_ProcessCMDCFacetResponse(query_session);
        }
        else
        {
            CMDC_API_Destroy_Response(GSA_CMDC_Plugin_GetCMDCClienthandle(), query_status_payload->response_handle);
        }

        GSA_CMDC_Plugin_Free((void *)query_status_payload);
    }

    cmdc_plugin_status = cmdc_plugin_status;
    GCPL_DBG_EXIT(cmdc_plugin_status);
}


/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_CloseQuerySessHandler
*
******************************************************************************/
/*!
*  \brief
*  Handles Close Parameter query in PLUGIN's context
*  \param[in] event_type This is the posted event type
*  \param[in] handler_param  event handler parameters
*  \return NONE
******************************************************************************/
void GSA_CMDC_Plugin_CloseQuerySessHandler(GSA_CMDC_PLUGIN_EV_TYPE event_type, void *handler_param)
{
    GSA_PLUGIN_STATUS cmdc_plugin_status = GSA_PLUGIN_STATUS_NOT_OK;
    GSA_CMDC_PLUGIN_PARAMETER_QUERY_SESSION *query_session = NULL;
    GSA_CMDC_PLUGIN_CLOSE_QUERY_PAYLOAD *close_query_payload = NULL;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_CloseQuerySessHandler");

    event_type = event_type;

    close_query_payload = (GSA_CMDC_PLUGIN_CLOSE_QUERY_PAYLOAD *)handler_param;

    if(NULL != close_query_payload)
    {
        query_session = GSA_CMDC_Plugin_GetQuerySessionDetails(close_query_payload->query_handle);

        if(NULL != query_session)
        {
            if(CMDC_API_INVALID_HANDLE != query_session->cmdc_request_handle)
            {
                GCPL_DBG_INFO((" req handle 0x%x", query_session->cmdc_request_handle));

                CMDC_API_Clear_Filter(query_session->cmdc_request_handle, 0 , NULL);
                CMDC_API_Clear_Sort(query_session->cmdc_request_handle, 0 , NULL);
                CMDC_API_Destroy_Request(query_session->cmdc_request_handle);
            }

            if(CMDC_API_INVALID_HANDLE != query_session->response_info.response_handle)
            {
                CMDC_API_Destroy_Response(GSA_CMDC_Plugin_GetCMDCClienthandle(), query_session->response_info.response_handle);
                query_session->response_info.response_handle = CMDC_API_INVALID_HANDLE;
            }

            if(NULL != query_session->search_config)
            {
                GSA_CMDC_Plugin_Free(query_session->search_config);
            }

            if (query_session->pValid_params != NULL)
            {
                GSA_CMDC_Plugin_Free(query_session->pValid_params);
                query_session->pValid_params = NULL;
                query_session->num_valid_params = 0U;
            }

            /* Here we can safely delete the param_list no longer required */
            if (query_session->pParam_list != NULL)
            {
               GSA_CMDC_Plugin_MutexLock();
               GSA_CMDC_Plugin_Free(query_session->pParam_list);
               query_session->pParam_list = NULL;
               GSA_CMDC_Plugin_MutexUnlock();
            }

            cmdc_plugin_status = GSA_PLUGIN_STATUS_OK;

            GSA_CMDC_Plugin_MutexLock();
            memset(query_session, 0x0, sizeof(GSA_CMDC_PLUGIN_PARAMETER_QUERY_SESSION));
            query_session->in_use = false;
            GSA_CMDC_Plugin_MutexUnlock();
        }

        GSA_CMDC_Plugin_Free((void *)close_query_payload);
    }

    cmdc_plugin_status = cmdc_plugin_status;

    GCPL_DBG_EXIT(cmdc_plugin_status);
}

/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_CancelOnGoingRetrievalHandler
*
******************************************************************************/
/*!
*  \brief - Handles destroying partially retrieved search results in case of failure
*
*  \param[in] event_type - This is the posted event type
*  \param[in] handler_param - Event handler parameters
*
*  \return NONE
******************************************************************************/
void GSA_CMDC_Plugin_CancelOnGoingRetrievalHandler(GSA_CMDC_PLUGIN_EV_TYPE event_type, void *handler_param)
{
    GSA_CMDC_PLUGIN_SEARCH_SESSION *search_session = NULL;
    GSA_CMDC_PLUGIN_DESTROY_SRCH_DLIST_PAYLOAD *srch_dlist_payload = NULL;
    SYSTEM_STATUS cmdc_ret_status = CMDC_API_STATUS_FAILED;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_CancelOnGoingRetrievalHandler");
    GCPL_UNUSED_VARIABLE(event_type);

    srch_dlist_payload = (GSA_CMDC_PLUGIN_DESTROY_SRCH_DLIST_PAYLOAD *)handler_param;

    if(NULL != srch_dlist_payload)
    {
        search_session = GSA_CMDC_Plugin_GetSearchSessionDetails(srch_dlist_payload->search_handle);
        if(NULL != search_session)
        {
            /** There might be a case where we are doing cancel-request after CMDC has given the callback.
             * e.g. response callback is in plugin-queue piggybacked and we are processing this event.
             * We are relying on CMDC State-Machine to gracefully ignore cancel-requests for perform completed requests.
             * Atpresent if callback is given by CMDC, even if client does cancel it gracefully ignores and returns NOT_OK.
             */
            cmdc_ret_status = CMDC_API_Cancel_Request(search_session->cmdc_search_req_handle);
            if(CMDC_API_STATUS_OK != cmdc_ret_status)
            {
                GCPL_DBG_INFO(("CMDC_API_Cancel_Request returned failure, CMDC might have given callback already"));
            }
            else
            {
                GCPL_DBG_INFO(("CMDC_API_Cancel_Request returned success, CMDC will not be giving callback"));
            }

            if(SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE != search_session->result_dlist)
            {
                (void)GSA_CMDC_Plugin_DestroyDList(search_session->result_dlist,
                                                   GSA_RESULT_TYPE_SEARCH_RESULT_ELEM);

                search_session->result_dlist = SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;
            }
        }

        GSA_CMDC_Plugin_Free((void *)srch_dlist_payload);
        srch_dlist_payload = NULL;
    }

    GCPL_DBG_EXIT(0);
}


/****************************************************************************
*
*  Function Name : GSA_CMDC_Plugin_UpdateAvailabilityStatusHandler
*
******************************************************************************/
/*!
*  \brief
*  Handles notifying avalability status in PLUGIN's context
*  \param[in] event_type This is the posted event type
*  \param[in] handler_param  event handler parameters
*  \return NONE
******************************************************************************/
void GSA_CMDC_Plugin_UpdateAvailabilityStatusHandler(GSA_CMDC_PLUGIN_EV_TYPE event_type, void *handler_param)
{
    CMDC_API_AvailabilityStatus_t *availability_status_payload = (CMDC_API_AvailabilityStatus_t *)handler_param;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_UpdateAvailabilityStatusHandler");
    GCPL_UNUSED_VARIABLE(event_type);

    GSA_CMDC_Plugin_SetAvailabilityStatus(*availability_status_payload);

    GCPL_DBG_INFO(("Availability status after updation = %d", *availability_status_payload));

    GSA_CMDC_Plugin_Free((void *)handler_param);

    GCPL_DBG_EXIT(0);
}

