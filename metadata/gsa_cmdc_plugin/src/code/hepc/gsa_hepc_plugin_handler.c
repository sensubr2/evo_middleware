/*****************************************************************************
*  Copyright (c) 2014  : CISCO Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in CISCO Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : GSA HEPC Plugin
*  Task/Module Name    : Handler Interfaces Implementation
*  File Name           :
*  Author              : Karuppaiya.K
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


/* Internal Includes cmdc related */
#include "gsa_cmdc_plugin_int.h"
#include "gsa_cmdc_plugin_mem.h"
#include "gsa_cmdc_plugin_handler.h"

/* hepc module related includes */
#include "cmdc_hep_api_common.h"
#include "cmdc_hep_filter_sort.h"
#include "cmdc_hep_response_property.h"
#include "cmdc_hep_property.h"

/* Internal Includes hepc related */
#include "gsa_hepc_plugin_private.h"
#include "gsa_hepc_plugin_handler.h"


/*lint +e19 +e612* +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830*/

extern DIAG_LOG_uiSegmentId_t g_gsa_cmdc_plugin_diagsegId;
extern SYSTEMUTIL_CTX_Context g_gsa_cmdc_plugin_context;

/*******************************************************************************
*
*  Function Name : GSA_HEPC_Plugin_StartSearchSessHandler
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
void GSA_HEPC_Plugin_StartSearchSessHandler(GSA_CMDC_PLUGIN_EV_TYPE event_type,
                                            void *handler_param)
{
    GSA_PLUGIN_STATUS hepc_plugin_status = GSA_PLUGIN_STATUS_NOT_OK;
    GSA_HEPC_PLUGIN_SEARCH_SESSION *search_session = NULL;
    GSA_HEPC_PLUGIN_START_SEARCH_PAYLOAD *start_search_payload = NULL;
    SYSTEM_STATUS hepc_req_status = CMDC_HEP_API_STATUS_FAILED;
    CMDC_HEP_API_RequestConfigParams_t config_params = {CMDC_HEP_API_RETRIEVAL_TYPE_UNDEF, 0, NULL};
    GSA_PLUGIN_SEARCH_RESPONSE notify_search_response = {GSA_PLUGIN_SEARCH_STATUS_FAILED, GSA_ERROR_SOURCE_UNDEF, GSA_ERROR_ID_UNDEF, NULL};
    GSA_HEPC_PLUGIN_SEARCH_STATE session_state = GSA_HEPC_PLUGIN_SEARCH_STATE_FAILED;
    GSA_HEPC_PLUGIN_RETRIEVE_INFO *retrieve_info = NULL;
    CMDC_HEP_API_RequestHandle_t hepc_req_handle = (CMDC_HEP_API_RequestHandle_t) CMDC_HEP_API_INVALID_HANDLE;
    GSA_HEPC_PLUGIN_OPERATION_CRITERIA operation_criteria = {0};
    GSA_HEPC_PLUGIN_HISTORY_REQUEST_PARAMS history_request = {{0}};
    uint32_t counter = 0;

    GCPL_DBG_ENTER("GSA_HEPC_Plugin_StartSearchSessHandler");
    GCPL_UNUSED_VARIABLE(event_type);

    start_search_payload = (GSA_HEPC_PLUGIN_START_SEARCH_PAYLOAD *)handler_param;
    if(NULL != start_search_payload)
    {
        search_session = GSA_HEPC_Plugin_GetSearchSessionDetails(start_search_payload->search_handle);
        retrieve_info = GSA_HEPC_PLUGIN_MALLOC((sizeof(GSA_CMDC_PLUGIN_RETRIEVE_INFO)));

        if((NULL != search_session) && (NULL != retrieve_info))
        {
            GSA_HEPC_Plugin_InitializeSearchSession(search_session, start_search_payload, retrieve_info);

            hepc_req_status = CMDC_HEP_API_Create_RequestHandle(GSA_HEPC_Plugin_GetClienthandle(),
                                                            &hepc_req_handle);

            GCPL_DBG_INFO(("Created CMDC request handle = 0x%X, cmdc_req_status = 0x%X", hepc_req_handle,
                                                                                         hepc_req_status));

            if((CMDC_HEP_API_STATUS_OK == hepc_req_status) && (((CMDC_HEP_API_RequestHandle_t)CMDC_HEP_API_INVALID_HANDLE) != hepc_req_handle))
            {
                /* Update hepc_req_handle values to search session info structure */
                operation_criteria.request_handle = search_session->cmdc_search_req_handle = hepc_req_handle;
                operation_criteria.operation_type = GSA_HEPC_PLUGIN_SEARCH_OPERATION;
                operation_criteria.criteria_handle = search_session->criteria_bag;

                /* Set request configuration retrieval type and may be updated
                   while parsing filter criteria */
                config_params.req_id = CMDC_HEP_API_RETRIEVAL_TYPE_PURCHASE_HISTORY;
                operation_criteria.cmdc_retrv_type = ((CMDC_API_Retrieval_Type_t*) &(config_params.req_id));

                hepc_plugin_status = GSA_HEPC_Plugin_Get_Session_Criteria((GSA_CMDC_PLUGIN_OPERATION_CRITERIA*)(&operation_criteria));

                if(GSA_PLUGIN_STATUS_OK == hepc_plugin_status)
                {
                    if (NULL != operation_criteria.operation_config)
                    {
                        search_session->search_config =
                                    (GSA_SEARCH_CONFIGURATIONS *)operation_criteria.operation_config;

                        /* In start, it is always first page, so no need to set page num explicitly */
                        /* use results_window_size as page size while we request for the very first page */
                        if(search_session->search_config->results_window_size == 0)
                        {
                            search_session->search_config->results_window_size = GSA_PURCHASE_HISTORY_PAGE_SIZE;
                        }

                        history_request.paging.page_size = search_session->search_config->results_window_size;
                        retrieve_info->nb_required = search_session->search_config->results_window_size;

                        GCPL_DBG_INFO(("search_config->results_window_size %u ", search_session->search_config->results_window_size));

                       /*
                         * as of now, decided to have purchase date based sorting by hardcoding.
                         * in future if need it shall be constructed by using search_config
                         */
                        history_request.display.sort_by = CMDC_HEP_API_SORT_TYPE_PURCHASE_DATE;
                       /* Assumiing num_sort_criterion is only one */
                        history_request.display.sort_dir = search_session->search_config->sort_criteria.criteria[0].order_type;

                        for (counter = 0; counter < operation_criteria.num_criteria; counter++, operation_criteria.criteria_param_bag++)
                        {
                            switch(operation_criteria.criteria_param_bag->type)
                            {
                                case GSA_PARAM_TYPE_PURCHASE_HISTORY_DEVICE_ADDRESS:
                                if((operation_criteria.criteria_param_bag->validity == GSA_PARAMETER_VALID) && (hepc_plugin_status == GSA_PLUGIN_STATUS_OK))
                                {
                                    GCPL_DBG_INFO((" pData %p ", operation_criteria.criteria_param_bag->data.aggr_data.pData));
                                    hepc_plugin_status |= GSA_HEPC_Plugin_SetDeviceInfo((GSA_DEVICE_ADDR*)
                                                operation_criteria.criteria_param_bag->data.aggr_data.pData);
                                }
                                break;
                                case GSA_PARAM_TYPE_PURCHASE_HISTORY_START_DATE:
                                if((operation_criteria.criteria_param_bag->validity == GSA_PARAMETER_VALID) && (hepc_plugin_status == GSA_PLUGIN_STATUS_OK))
                                {
                                    GCPL_DBG_INFO((" start_date %u ", operation_criteria.criteria_param_bag->data.int_value));
                                    history_request.filter.start_date = operation_criteria.criteria_param_bag->data.int_value;
                                    hepc_plugin_status |= GSA_HEPC_Plugin_SetFilters(hepc_req_handle, &history_request);
                                    GCPL_DBG_INFO(("GSA_PARAM_TYPE_PURCHASE_HISTORY_START_DATE  hepc_plugin_status 0x%X", hepc_plugin_status));
                                }
                                break;
                                default:
                                break;
                            }
                        }

                        if(GSA_PLUGIN_STATUS_OK == hepc_plugin_status)
                        {
                            GCPL_DBG_INFO(("req_id 0x%x", config_params.req_id));

                            config_params.callback = GSA_HEPC_Plugin_NotifySearchStatus;
                            config_params.user_tag = search_session->results_user_tag;

                            hepc_req_status = CMDC_HEP_API_Configure_Request(hepc_req_handle,
                                                                         CMDC_HEP_API_REQUEST_CONFIG_PARAMS,
                                                                         (void *)&config_params);
                            GSA_HEPC_PLUGIN_MUTEX_LOCK();
                            search_session->state = GSA_HEPC_PLUGIN_SEARCH_STATE_START_INIT;
                            GSA_HEPC_PLUGIN_MUTEX_UNLOCK();


                            if((CMDC_HEP_API_STATUS_OK == hepc_req_status)&&
                               (CMDC_HEP_API_PerformRequest(hepc_req_handle) == CMDC_HEP_API_STATUS_OK))
                            {
                                GCPL_DBG_INFO(("CMDC search request initiated, req_handle = 0X%X", hepc_req_handle));
                                session_state = GSA_HEPC_PLUGIN_SEARCH_STATE_STARTED;
                                notify_search_response.search_status = GSA_PLUGIN_SEARCH_STATUS_INITIATED;
                            }
                            else
                            {
                                session_state = GSA_HEPC_PLUGIN_SEARCH_STATE_FAILED;
                                notify_search_response.search_status = GSA_PLUGIN_SEARCH_STATUS_FAILED;
                                hepc_req_status = GSA_PLUGIN_STATUS_NOT_OK;
                            }
                        }
                    }
                    else
                    {
                        GCPL_DBG_ERROR(("operation_config is NULL"));
                        GSA_HEPC_PLUGIN_FREE((operation_criteria.operation_config));
                        GSA_HEPC_Plugin_CloseSearchSessHandler(event_type,handler_param);
                        hepc_plugin_status = GSA_PLUGIN_STATUS_NOT_OK;
                    }
                }
            }
        }

        if(NULL != search_session)
        {
            GSA_HEPC_PLUGIN_MUTEX_LOCK();
            search_session->state = session_state;
            GSA_HEPC_PLUGIN_MUTEX_UNLOCK();
        }

        if(NULL != start_search_payload->status_notify_cb)
        {
            GCPL_DBG_INFO(("Notifying search status %lu to GSA", notify_search_response.search_status));
            start_search_payload->status_notify_cb(start_search_payload->search_handle,
                                                   &notify_search_response,
                                                   0,
                                                   start_search_payload->user_ctxt);
        }

        GSA_HEPC_PLUGIN_FREE(((void *)start_search_payload));
        start_search_payload = NULL;
    }

    GCPL_DBG_EXIT(hepc_plugin_status);
}


/****************************************************************************
*
*  Function Name : GSA_HEPC_Plugin_StopSearchSessHandler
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
void GSA_HEPC_Plugin_StopSearchSessHandler(GSA_CMDC_PLUGIN_EV_TYPE event_type,
                                           void *handler_param)
{
    GSA_HEPC_PLUGIN_SEARCH_SESSION *search_session = NULL;
    GSA_HEPC_PLUGIN_STOP_SEARCH_PAYLOAD *stop_search_payload = NULL;
    GSA_PLUGIN_SEARCH_STATUS stop_search_status = GSA_PLUGIN_SEARCH_STATUS_FAILED;
    SYSTEM_STATUS cmdc_req_status = CMDC_API_STATUS_FAILED;
    GSA_HEPC_PLUGIN_RETRIEVE_INFO *retrieve_info = NULL;

    GCPL_DBG_ENTER("GSA_HEPC_Plugin_StopSearchSessHandler");
    GCPL_UNUSED_VARIABLE(event_type);

    stop_search_payload = (GSA_HEPC_PLUGIN_STOP_SEARCH_PAYLOAD *)handler_param;
    if(NULL != stop_search_payload)
    {
        search_session = GSA_HEPC_Plugin_GetSearchSessionDetails(stop_search_payload->search_handle);
        if(NULL != search_session)
        {
            if(GSA_HEPC_PLUGIN_SEARCH_STATE_STARTED == search_session->state)
            {
                cmdc_req_status = CMDC_HEP_API_DestroyRequest(search_session->cmdc_search_req_handle);
            }

            GSA_HEPC_PLUGIN_MUTEX_LOCK();
            search_session->state = GSA_HEPC_PLUGIN_SEARCH_STATE_STOPPED;
            search_session->search_status_notify_cb = NULL;
            search_session->search_user_ctxt = 0;
            GSA_HEPC_PLUGIN_MUTEX_UNLOCK();

            /* free the retrieval context if any */
            retrieve_info = (GSA_HEPC_PLUGIN_RETRIEVE_INFO *)search_session->results_user_tag;
            if(NULL != retrieve_info)
            {
                GSA_HEPC_PLUGIN_FREE((retrieve_info));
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

        GSA_HEPC_PLUGIN_FREE(((void *)stop_search_payload));
        stop_search_payload = NULL;
    }

    GCPL_UNUSED_VARIABLE(cmdc_req_status);
    GCPL_DBG_EXIT(cmdc_req_status);
}


/****************************************************************************
*
*  Function Name : GSA_HEPC_Plugin_CloseSearchSessHandler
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
void GSA_HEPC_Plugin_CloseSearchSessHandler(GSA_CMDC_PLUGIN_EV_TYPE event_type,
                                            void *handler_param)
{
    GSA_HEPC_PLUGIN_SEARCH_SESSION *search_session = NULL;
    GSA_HEPC_PLUGIN_CLOSE_SEARCH_PAYLOAD *close_search_payload = NULL;

    GCPL_DBG_ENTER("GSA_HEPC_Plugin_CloseSearchSessHandler");
    GCPL_UNUSED_VARIABLE(event_type);

    close_search_payload = (GSA_HEPC_PLUGIN_CLOSE_SEARCH_PAYLOAD *)handler_param;
    if(NULL != close_search_payload)
    {
        search_session = GSA_HEPC_Plugin_GetSearchSessionDetails(close_search_payload->search_handle);
        if(NULL != search_session)
        {
            if(((CMDC_HEP_API_RequestHandle_t)CMDC_HEP_API_INVALID_HANDLE) != search_session->cmdc_search_req_handle)
            {
                GCPL_DBG_INFO((" req handle %d", search_session->cmdc_search_req_handle));

                CMDC_HEP_API_Clear_Filter(search_session->cmdc_search_req_handle, NULL);
                CMDC_HEP_API_Clear_Sort(search_session->cmdc_search_req_handle, NULL);

                CMDC_HEP_API_DestroyRequest(search_session->cmdc_search_req_handle);
            }

            if(CMDC_HEP_API_INVALID_HANDLE != ((CMDC_HEP_API_ObjectHandle_t)search_session->response_info.response_handle))
            {
                CMDC_HEP_API_DestroyResponse(search_session->response_info.response_handle);
                search_session->response_info.response_handle = (CMDC_API_Object_Handle) CMDC_HEP_API_INVALID_HANDLE;
            }

            if(NULL != search_session->search_config)
            {
                GSA_HEPC_PLUGIN_FREE((search_session->search_config));
            }

            /* If retrieval failed but still waiting for CMDC-C callback and close arrived then
               retrieval info provided as user context should be destroyed. */
            if(NULL != (void *)(search_session->results_user_tag))
            {
                GSA_HEPC_PLUGIN_FREE(((void *)(search_session->results_user_tag)));
                search_session->results_user_tag = 0;
            }

            GSA_HEPC_PLUGIN_MUTEX_LOCK();
            memset(search_session, 0x0, sizeof(GSA_HEPC_PLUGIN_SEARCH_SESSION));
            search_session->in_use = false;
            GSA_HEPC_PLUGIN_MUTEX_UNLOCK();
        }

        GSA_HEPC_PLUGIN_FREE(((void *)close_search_payload));
        close_search_payload = NULL;
    }

    GCPL_DBG_EXIT(0);
}


void GSA_HEPC_Plugin_NotifySearchStatusHandler(GSA_CMDC_PLUGIN_EV_TYPE event_type,
                                               void *handler_param)
{
    GSA_PLUGIN_STATUS hepc_plugin_status = GSA_PLUGIN_STATUS_NOT_OK;
    SYSTEM_STATUS hepc_api_status = CMDC_HEP_API_STATUS_FAILED;
    GSA_HEPC_PLUGIN_SEARCH_SESSION *search_session = NULL;
    SYSTEM_STATUS cmdc_req_status = CMDC_API_STATUS_FAILED;
    GSA_HEPC_PLUGIN_SEARCH_STATUS_PAYLOAD *search_status_payload = NULL;
    uint32_t total_available_results = 0U;
    uint32_t results_acquired = 0U;
    uint32_t num_elem_required = 1;
    GSA_HEPC_PLUGIN_RETRIEVE_INFO *retrieve_info = NULL;
    GSA_PLUGIN_SEARCH_RESPONSE notify_search_response = {GSA_PLUGIN_SEARCH_STATUS_UNDEF, GSA_ERROR_SOURCE_UNDEF, GSA_ERROR_ID_UNDEF, NULL};

    GCPL_DBG_ENTER("GSA_HEPC_Plugin_NotifySearchStatusHandler");
    GCPL_UNUSED_VARIABLE(event_type);

    search_status_payload = (GSA_HEPC_PLUGIN_SEARCH_STATUS_PAYLOAD *)handler_param;
    if(NULL != search_status_payload)
    {
        search_session = GSA_HEPC_Plugin_GetSearchSessDetailsByReqHandle(search_status_payload->cmdc_req_hdl);

        if((NULL != search_session) && (GSA_HEPC_PLUGIN_SEARCH_STATE_STARTED == search_session->state))
        {
            search_session->response_info.response_handle = search_status_payload->response_handle;
            search_session->retrieval_type = search_status_payload->response_type;
            retrieve_info = (GSA_HEPC_PLUGIN_RETRIEVE_INFO *)search_session->results_user_tag;

            hepc_api_status = CMDC_HEP_API_Get_PropertyInt(search_status_payload->response_handle,
                                                     CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_HISTORY_RESPONSE_I_TOTAL_PURCHASE_RECORDS,
                                                     0,
                                                     &num_elem_required,
                                                     &total_available_results);

            /* check whether application configured max search results */
            if(NULL != search_session->search_config)
            {

                /* Check if max_results_req is not zero, so that the total_available_results takes a non-zero value
                   for successful retrieval of the results */
                if((search_session->search_config->max_results_req != 0U) &&
                   (total_available_results > search_session->search_config->max_results_req))
                {
                    total_available_results = search_session->search_config->max_results_req;
                }
            }

            search_status_payload->total_available_results = total_available_results;

            GSA_HEPC_PLUGIN_MUTEX_LOCK();
            search_session->state = GSA_HEPC_PLUGIN_SEARCH_STATE_COMPLETED;
            GSA_HEPC_PLUGIN_MUTEX_UNLOCK();

            if(NULL != search_session->search_status_notify_cb)
            {
                notify_search_response.search_status = GSA_PLUGIN_SEARCH_STATUS_COMPLETED;
                GCPL_DBG_INFO(("Search is completed, notifying %lu results as available to GSA", total_available_results));
                search_session->search_status_notify_cb(search_session->session_handle,
                                                        &notify_search_response,
                                                        total_available_results,
                                                        search_session->search_user_ctxt);
            }

            hepc_api_status = CMDC_HEP_API_Get_PropertyInt(search_session->response_info.response_handle,
                                CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_HISTORY_RESPONSE_I_NUM_PURCHASE_RECORDS,
                                                         0,
                                                         &num_elem_required,
                                       &results_acquired);

           GCPL_DBG_INFO(("total_available_results = %lu, results_acquired = %d,application configured count = %lu",
            total_available_results,results_acquired,search_session->search_config->max_results_req));

            if((results_acquired > 0U) && (NULL != retrieve_info) && (CMDC_HEP_API_STATUS_OK == hepc_api_status))
            {
                GSA_HEPC_Plugin_UpdateResponseIndices(results_acquired,
                                                      total_available_results,
                                                      search_status_payload->response_handle,
                                                      retrieve_info,
                                                      &(search_session->response_info));
            }

            hepc_plugin_status = GSA_PLUGIN_STATUS_OK;
        }
        else
        {
            CMDC_HEP_API_DestroyResponse(search_status_payload->response_handle);
        }

        GSA_HEPC_PLUGIN_FREE(((void *)search_status_payload));
        search_status_payload = NULL;
    }

    GCPL_UNUSED_VARIABLE(hepc_plugin_status);
    GCPL_DBG_EXIT(hepc_plugin_status);
}

void GSA_HEPC_Plugin_RtrvSearchResultsHandler(GSA_CMDC_PLUGIN_EV_TYPE event_type,
                                              void *handler_param)
{
    GSA_HEPC_PLUGIN_SEARCH_SESSION *search_session = NULL;
    GSA_HEPC_PLUGIN_RTRV_SEARCH_RESULTS_PAYLOAD *rtrv_results_payload = NULL;
    GSA_PLUGIN_STATUS hepc_plugin_status = GSA_PLUGIN_STATUS_NOT_OK;
    bool destroy_resp_flag = false;
    SYSTEM_STATUS system_util_status;
    GSA_HEPC_PLUGIN_RETRIEVAL_INFO calc_rtrv_info = {0};
    uint32_t start_index = 0;

    GCPL_DBG_ENTER("GSA_HEPC_Plugin_RtrvSearchResultsHandler");
    GCPL_UNUSED_VARIABLE(event_type);

    rtrv_results_payload = (GSA_CMDC_PLUGIN_RTRV_SEARCH_RESULTS_PAYLOAD *)handler_param;
    if(NULL != rtrv_results_payload)
    {
        search_session = GSA_HEPC_Plugin_GetSearchSessionDetails(rtrv_results_payload->search_handle);
        if(NULL != search_session)
        {
            search_session->result_dlist = SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;

            hepc_plugin_status = GSA_HEPC_Plugin_CalculateCopyAndRequestIndex(search_session, rtrv_results_payload, &calc_rtrv_info);

            /* Initiate a search request if results are required on-demand */
            if((calc_rtrv_info.request_required == true) && (GSA_PLUGIN_STATUS_OK == hepc_plugin_status))
            {

                hepc_plugin_status |= GSA_HEPC_Plugin_RequestSearchContents(search_session, &calc_rtrv_info);

                if(GSA_PLUGIN_STATUS_OK == hepc_plugin_status)
                {
                    destroy_resp_flag = true;
                }
            }

            if(((calc_rtrv_info.copy_required == true) && (GSA_PLUGIN_STATUS_OK == hepc_plugin_status)) &&
               (CMDC_HEP_API_INVALID_HANDLE != ((CMDC_HEP_API_ObjectHandle_t) search_session->response_info.response_handle)))
            {
                hepc_plugin_status = GSA_PLUGIN_STATUS_NOT_OK;

                system_util_status = SYSTEMUTIL_DLIST_Create(&(search_session->result_dlist),
                                                             g_gsa_cmdc_plugin_context,
                                                             rtrv_results_payload->req_num_elements);

                if(SYSTEMUTIL_STATUS_OK == system_util_status)
                {

                    start_index = (calc_rtrv_info.copy_start_index % search_session->search_config->results_window_size);

                    hepc_plugin_status = GSA_HEPC_Plugin_ExtractHistorySearchResults(search_session,
                                                                                 start_index,
                                                                                 &calc_rtrv_info.copy_num_of_elem,
                                                                                 GSA_HEPC_PLUGIN_RETRIEVE_LIST_ELE_APPEND);
                }

                if(GSA_PLUGIN_STATUS_OK != hepc_plugin_status)
                {
                    destroy_resp_flag = false;

                    if(SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE != search_session->result_dlist)
                    {
                        (void)GSA_HEPC_PLUGIN_DESTORY_DLIST((search_session->result_dlist,
                                                           GSA_RESULT_TYPE_SEARCH_RESULT_ELEM));
                        search_session->result_dlist = SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;
                    }
                }
                else
                {
                    GSA_HEPC_PLUGIN_MUTEX_LOCK();
                    search_session->retrieved_num_results += calc_rtrv_info.copy_num_of_elem;
                    GSA_HEPC_PLUGIN_MUTEX_UNLOCK();
                }
            }

            GCPL_DBG_INFO((" rtrv_status 0x%x req_req 0x%x plugin_status 0x%x",search_session->retrieval_status,
                                                 calc_rtrv_info.request_required,
                                                 hepc_plugin_status));

            GSA_HEPC_PLUGIN_MUTEX_LOCK();

            if((GSA_HEPC_PLUGIN_RETRIEVAL_STATE_IN_PROGRESS == search_session->retrieval_status) &&
               (((!calc_rtrv_info.request_required) && (GSA_PLUGIN_STATUS_OK == hepc_plugin_status)) ||
                (GSA_PLUGIN_STATUS_NOT_OK == hepc_plugin_status)))
            {
                if(GSA_PLUGIN_STATUS_OK == hepc_plugin_status)
                {
                    search_session->retrieval_status = GSA_HEPC_PLUGIN_RETRIEVAL_STATE_SUCCESS;
                    GCPL_DBG_INFO((" GSA_CMDC_PLUGIN_RETRIEVAL_STATE_SUCCESS"));
                }
                else
                {
                    search_session->retrieval_status = GSA_HEPC_PLUGIN_RETRIEVAL_STATE_FAILED;
                    destroy_resp_flag = false;
                    GCPL_DBG_ERROR((" GSA_CMDC_PLUGIN_RETRIEVAL_STATE_FAILED"));
                }

                /* Notify the retrieval results/status */
                hepc_plugin_status = GSA_HEPC_PLUGIN_RTRV_SEARCH_RESULT_NOTIFY((search_session));
                if(GSA_PLUGIN_STATUS_OK != hepc_plugin_status)
                {
                    GCPL_DBG_ERROR(("GSA_CMDC_Plugin_RtrvSearchResultsNotify failed = %d",hepc_plugin_status));
                }
            }
            GSA_HEPC_PLUGIN_MUTEX_UNLOCK();
        }

        if((destroy_resp_flag) && (NULL != search_session))
        {
            CMDC_HEP_API_DestroyResponse(search_session->response_info.response_handle);

            search_session->response_info.response_handle = (CMDC_API_Object_Handle) CMDC_HEP_API_INVALID_HANDLE;
        }

        GSA_HEPC_PLUGIN_FREE(((void *)rtrv_results_payload));
        rtrv_results_payload = NULL;
    }

    GCPL_DBG_EXIT(hepc_plugin_status);
}

void GSA_HEPC_Plugin_RtrvSearchResultsCbHandler(GSA_CMDC_PLUGIN_EV_TYPE event_type,
                                                void *handler_param)
{
    GSA_HEPC_PLUGIN_SEARCH_SESSION *search_session = NULL;
    GSA_HEPC_PLUGIN_SEARCH_STATUS_PAYLOAD *search_status_payload = NULL;
    GSA_PLUGIN_STATUS hepc_plugin_status = GSA_PLUGIN_STATUS_NOT_OK;
    GSA_CMDC_PLUGIN_RETRIEVE_INFO *retrieve_info = NULL;
    uint32_t resp_result_count = 0U, total_available_results = 0U, num_elem_required = 1U;
    SYSTEM_STATUS hepc_req_status = CMDC_HEP_API_STATUS_FAILED;
    SYSTEM_STATUS system_util_status;
    SYSTEMUTIL_DLIST_List_t temp_result_dlist = SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;
    bool is_resp_valid = false;
    SYSTEM_STATUS hepc_api_status = CMDC_HEP_API_STATUS_FAILED;
    uint32_t start_index = 0;

    GCPL_DBG_ENTER("GSA_HEPC_Plugin_RtrvSearchResultsCbHandler");
    GCPL_UNUSED_VARIABLE(event_type);

    search_status_payload = (GSA_HEPC_PLUGIN_SEARCH_STATUS_PAYLOAD *)handler_param;

    do
    {
        if(NULL == search_status_payload)
        {
            GCPL_DBG_ERROR(("search_status_payload is NULL"));
            break;
        }

        search_session = GSA_HEPC_Plugin_GetSearchSessDetailsByReqHandle(search_status_payload->cmdc_req_hdl);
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

        retrieve_info = (GSA_HEPC_PLUGIN_RETRIEVE_INFO *)search_session->results_user_tag;
        if(NULL == retrieve_info)
        {
            GCPL_DBG_ERROR(("retrieve_info is NULL"));
            break;
        }

        /* Reset retrieval User context */
        search_session->results_user_tag = 0U;

        if(GSA_PLUGIN_SEARCH_STATUS_COMPLETED != search_status_payload->search_status_response.search_status)
        {
            GCPL_DBG_ERROR(("Search Status 0x%x ", search_status_payload->search_status_response.search_status));
            break;
        }

        if(GSA_HEPC_PLUGIN_RETRIEVAL_STATE_IN_PROGRESS == search_session->retrieval_status)
        {
            system_util_status = SYSTEMUTIL_STATUS_OK;

            hepc_api_status = CMDC_HEP_API_Get_PropertyInt(search_status_payload->response_handle,
                                                     CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_HISTORY_RESPONSE_I_TOTAL_PURCHASE_RECORDS,
                                                     0,
                                                     &num_elem_required,
                                                     &total_available_results);

            num_elem_required = 1;

            hepc_api_status |= CMDC_HEP_API_Get_PropertyInt(search_status_payload->response_handle,
                                                         CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_HISTORY_RESPONSE_I_NUM_PURCHASE_RECORDS,
                                                         0,
                                                         &num_elem_required,
                                                         &resp_result_count);

            GCPL_DBG_INFO(("resp_result_count %d,retrieve_info->nb_required %d,retrieve_info->requested_indx %d, total_available_results %d",
                                         resp_result_count,retrieve_info->nb_required,retrieve_info->requested_indx,total_available_results));

            /* Retrieval is treated as failed when required elements are more than retrieved results */
            if(resp_result_count < retrieve_info->nb_required)
            {
                GCPL_DBG_ERROR(("Retrieved less results than required num elements"));
                break;
            }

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

            if((resp_result_count > 0U) && (NULL != retrieve_info) && (CMDC_HEP_API_STATUS_OK == hepc_api_status))
            {
                GSA_HEPC_Plugin_UpdateResponseIndices(resp_result_count,
                                                      total_available_results,
                                                      search_status_payload->response_handle,
                                                      retrieve_info,
                                                      &(search_session->response_info));
            }

            start_index = retrieve_info->requested_indx % search_session->search_config->results_window_size ;
            GCPL_DBG_INFO(("retrieve_info->req_direction %x, start index %d ",retrieve_info->req_direction,start_index));

            hepc_plugin_status = GSA_HEPC_Plugin_ExtractHistorySearchResults(search_session,
                                                                          start_index,
                                                                          &retrieve_info->nb_required,
                                                                          retrieve_info->req_direction);

            if(GSA_PLUGIN_STATUS_OK == hepc_plugin_status)
            {
                search_session->retrieved_num_results += retrieve_info->nb_required;
            }
        }
    }while(false);

    if((is_resp_valid)&&(NULL != search_session))
    {
        GSA_HEPC_PLUGIN_MUTEX_LOCK();
        if(GSA_HEPC_PLUGIN_RETRIEVAL_STATE_IN_PROGRESS == search_session->retrieval_status)
        {
            if(GSA_PLUGIN_STATUS_OK == hepc_plugin_status)
            {
                GCPL_DBG_INFO(("GSA_HEPC_PLUGIN_RETRIEVAL_STATE_SUCCESS"));
                search_session->retrieval_status = GSA_HEPC_PLUGIN_RETRIEVAL_STATE_SUCCESS;
            }
            else
            {
                GCPL_DBG_INFO(("GSA_HEPC_PLUGIN_RETRIEVAL_STATE_FAILED list 0x%x", search_session->result_dlist));

                if(SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE != search_session->result_dlist)
                {
                    temp_result_dlist = search_session->result_dlist;
                    search_session->result_dlist = SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;
                    search_session->retrieved_num_results = 0;
                }
                hepc_plugin_status = GSA_PLUGIN_STATUS_NOT_OK;
                search_session->retrieval_status = GSA_HEPC_PLUGIN_RETRIEVAL_STATE_FAILED;
            }

            /* Notify the retrieval results/status */
            hepc_plugin_status = GSA_HEPC_PLUGIN_RTRV_SEARCH_RESULT_NOTIFY((search_session));
            if(GSA_PLUGIN_STATUS_OK != hepc_plugin_status)
            {
                GCPL_DBG_ERROR(("GSA_CMDC_Plugin_RtrvSearchResultsNotify failed = %d",hepc_plugin_status));
            }
        }
        else
        {
            GCPL_DBG_INFO(("Retrieval is not in progress - state 0x%x", search_session->retrieval_status));
            temp_result_dlist = search_session->result_dlist;
            search_session->result_dlist = SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;
            search_session->retrieved_num_results = 0;
        }
        GSA_HEPC_PLUGIN_MUTEX_UNLOCK();
    }

    if(SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE != temp_result_dlist)
    {
        GSA_HEPC_PLUGIN_DESTORY_DLIST((temp_result_dlist, GSA_RESULT_TYPE_SEARCH_RESULT_ELEM));
    }

    if(NULL != retrieve_info)
    {
        GSA_HEPC_PLUGIN_FREE(((void *)retrieve_info));
        retrieve_info = NULL;
    }

    if(NULL != search_status_payload)
    {
        /* Response needs to be destroyed in case of failure */
        if(GSA_PLUGIN_STATUS_OK != hepc_plugin_status)
        {
            if(CMDC_HEP_API_INVALID_HANDLE != ((CMDC_HEP_API_ObjectHandle_t) search_status_payload->response_handle))
            {
                CMDC_HEP_API_DestroyResponse(search_status_payload->response_handle);
            }
        }

        GSA_HEPC_PLUGIN_FREE(((void *)search_status_payload));
        search_status_payload = NULL;
    }

    GCPL_DBG_EXIT(hepc_plugin_status);
}


/****************************************************************************
*
*  Function Name : GSA_HEPC_Plugin_DestroyCMDCRespHandler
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
void GSA_HEPC_Plugin_DestroyHEPCRespHandler(GSA_CMDC_PLUGIN_EV_TYPE event_type,
                                            void *handler_param)
{
    GSA_HEPC_PLUGIN_DESTROY_RESPONSE_PAYLOAD *destroy_payload = NULL;

    GCPL_DBG_ENTER("GSA_HEPC_Plugin_DestroyCMDCRespHandler");
    GCPL_UNUSED_VARIABLE(event_type);

    destroy_payload = (GSA_HEPC_PLUGIN_DESTROY_RESPONSE_PAYLOAD *)handler_param;
    if(NULL != destroy_payload)
    {
        CMDC_HEP_API_DestroyResponse(destroy_payload->response_handle);

        GSA_HEPC_PLUGIN_FREE((destroy_payload));
    }

    GCPL_DBG_EXIT(0);

}



/****************************************************************************
*
*  Function Name : GSA_HEPC_Plugin_DestroySrchDlistHandler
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
void GSA_HEPC_Plugin_DestroySrchDlistHandler(GSA_CMDC_PLUGIN_EV_TYPE event_type, void *handler_param)
{
    GSA_PLUGIN_STATUS cmdc_plugin_status = GSA_PLUGIN_STATUS_NOT_OK;
    GSA_HEPC_PLUGIN_SEARCH_SESSION *search_session = NULL;
    GSA_HEPC_PLUGIN_DESTROY_SRCH_DLIST_PAYLOAD *srch_dlist_payload = NULL;

    GCPL_DBG_ENTER("GSA_HEPC_Plugin_DestroySrchDlistHandler");

    event_type = event_type;

    srch_dlist_payload = (GSA_HEPC_PLUGIN_DESTROY_SRCH_DLIST_PAYLOAD *)handler_param;

    if(NULL != srch_dlist_payload)
    {
        search_session = GSA_HEPC_Plugin_GetSearchSessionDetails(srch_dlist_payload->search_handle);

        if((NULL != search_session) &&
           (SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE != search_session->result_dlist))
        {
            (void)GSA_HEPC_PLUGIN_DESTORY_DLIST((search_session->result_dlist,
                                               GSA_RESULT_TYPE_SEARCH_RESULT_ELEM));

            search_session->result_dlist = SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;
            cmdc_plugin_status = GSA_PLUGIN_STATUS_OK;
        }
        GSA_CMDC_Plugin_Free((void *)srch_dlist_payload);
        srch_dlist_payload = NULL;
    }

    cmdc_plugin_status = cmdc_plugin_status;

    GCPL_DBG_EXIT(cmdc_plugin_status);
}

