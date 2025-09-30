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
*  Task/Module Name    : Internal Functions Implementation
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
#include "gsa_cmdc_plugin_cfg.h"

/* hepc module related includes */
#include "cmdc_hep_api_common.h"
#include "cmdc_hep_device_config.h"
#include "cmdc_hep_filter_sort.h"
#include "cmdc_hep_response_property.h"
#include "cmdc_hep_property.h"
#include "cmdc_hep_response_api.h"

/* Internal Includes hepc related */
#include "gsa_hepc_plugin_private.h"
#include "gsa_hepc_plugin_handler.h"

/*lint +e19 +e612* +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830*/
extern DIAG_LOG_uiSegmentId_t g_gsa_cmdc_plugin_diagsegId;
extern SYSTEMUTIL_CTX_Context g_gsa_cmdc_plugin_context;

/*
 * The general rule is to have seperate session pool for each plug-in and it is num of session to be same as max num of
 * search session supported by GSA, so following the same
 */
static GSA_HEPC_PLUGIN_SEARCH_SESSION f_gsa_hepc_plugin_search_session[GSA_HEPC_PLUGIN_MAX_SEARCH_SESSIONS];

static SYSTEM_STATUS GetAssetTitle(SYSTEMSTRING_Handle billing_record,SYSTEMSTRING_Handle *assetTitle);

static SYSTEM_STATUS getStringFromSystemString(SYSTEMSTRING_Handle billing_record,uint8_t **enc_string);

static GSA_ERROR_ID GetGsaErrorIdFromHepcErrorId(HEP_ERROR_REASON hep_error_id);

/****************************************************************************
*
*  Function Name : GSA_HEPC_Plugin_GetFreeSearchSession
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
void GSA_HEPC_Plugin_GetFreeSearchSession(GSA_HEPC_PLUGIN_SEARCH_SESSION **p_search_session)
{
    uint8_t sess_index = 0U;

    GCPL_DBG_ENTER("GSA_HEPC_Plugin_GetFreeSearchSession");

    GSA_CMDC_Plugin_MutexLock();

    for(sess_index = 0U; sess_index < GSA_HEPC_PLUGIN_MAX_SEARCH_SESSIONS; sess_index++)
    {
        if(!f_gsa_hepc_plugin_search_session[sess_index].in_use)
        {
            memset(&f_gsa_hepc_plugin_search_session[sess_index], 0x0, sizeof(GSA_HEPC_PLUGIN_SEARCH_SESSION));
            f_gsa_hepc_plugin_search_session[sess_index].in_use = true;
            f_gsa_hepc_plugin_search_session[sess_index].state = GSA_HEPC_PLUGIN_SEARCH_STATE_INVALID;

            *p_search_session = &f_gsa_hepc_plugin_search_session[sess_index];
            break;
        }
    }

    GSA_CMDC_Plugin_MutexUnlock();

    GCPL_DBG_EXIT(*p_search_session);
    return;
}

/****************************************************************************
*
*  Function Name : GSA_HEPC_Plugin_GetSearchSessionDetails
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
GSA_HEPC_PLUGIN_SEARCH_SESSION *GSA_HEPC_Plugin_GetSearchSessionDetails(GSA_PLUGIN_SEARCH_HANDLE search_handle)
{
    uint8_t sess_index = 0U;
    GSA_HEPC_PLUGIN_SEARCH_SESSION *p_search_session = NULL;

    GCPL_DBG_ENTER("GSA_HEPC_Plugin_GetSearchSessionDetails");

    GSA_CMDC_Plugin_MutexLock();

    for(sess_index = 0U; sess_index < GSA_HEPC_PLUGIN_MAX_SEARCH_SESSIONS; sess_index++)
    {
        if((f_gsa_hepc_plugin_search_session[sess_index].session_handle == search_handle)
            && (f_gsa_hepc_plugin_search_session[sess_index].in_use))
        {
            p_search_session = &f_gsa_hepc_plugin_search_session[sess_index];
            break;
        }
    }

    GSA_CMDC_Plugin_MutexUnlock();

    GCPL_DBG_EXIT(p_search_session);
    return(p_search_session);
}

/****************************************************************************
*
*  Function Name : GSA_HEPC_Plugin_GetSearchSessDetailsByReqHandle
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
GSA_HEPC_PLUGIN_SEARCH_SESSION *GSA_HEPC_Plugin_GetSearchSessDetailsByReqHandle(CMDC_HEP_API_RequestHandle_t request_handle)
{
    uint8_t sess_index = 0U;
    GSA_HEPC_PLUGIN_SEARCH_SESSION *p_search_session = NULL;

    GCPL_DBG_ENTER("GSA_HEPC_Plugin_GetSearchSessDetailsByReqHandle");

    GSA_CMDC_Plugin_MutexLock();

    for(sess_index = 0U; sess_index < GSA_HEPC_PLUGIN_MAX_SEARCH_SESSIONS; sess_index++)
    {
        if(((f_gsa_hepc_plugin_search_session[sess_index].cmdc_search_req_handle == request_handle)
            ||(f_gsa_hepc_plugin_search_session[sess_index].cmdc_expand_req_handle == request_handle))
            &&(f_gsa_hepc_plugin_search_session[sess_index].in_use))
        {
            p_search_session = &f_gsa_hepc_plugin_search_session[sess_index];
            break;
        }
    }

    GSA_CMDC_Plugin_MutexUnlock();

    GCPL_DBG_EXIT(p_search_session);
    return(p_search_session);
}

/*******************************************************************************
*
*  Function Name : GSA_HEPC_Plugin_UpdateResponseIndices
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
*                   resp_hndl - response handle given by HEPC-C
*                   retrieve_info - info about data Plugin requested to HEPC-C
 *
*  \param[in-out]   resp_info - updates the response datastructures
 *
*  \return          void
 *
*  \TODO            This function can be enhanced to given the CMDC response
*                   handle it internally gets required content-object handle,
*                   locator-string and updates the datastructures accordingly.
*******************************************************************************/
void GSA_HEPC_Plugin_UpdateResponseIndices(uint32_t num_results,
                                           uint32_t total_results_available,
                                           CMDC_API_Object_Handle resp_hndl,
                                           GSA_HEPC_PLUGIN_RETRIEVE_INFO *retrieve_info,
                                           GSA_CMDC_PLUGIN_CMDC_RESPONSE_INFO *resp_info)
{
    SYSTEMSTRING_Handle locator_str = NULL;
    uint32_t num_result_ele = 0;
    SYSTEM_STATUS hepc_api_status = CMDC_HEP_API_STATUS_FAILED;

    GCPL_DBG_ENTER("GSA_HEPC_Plugin_UpdateResponseIndices");

    resp_info->response_handle = resp_hndl;
    resp_info->total_available_results = total_results_available;

    if(GSA_HEPC_FILTER_DIRECTION_FORWARD == retrieve_info->req_direction)
    {
        resp_info->response_low_index = retrieve_info->requested_indx;
        resp_info->response_high_index = (resp_info->response_low_index + num_results) - 1U;
        resp_info->is_forward_order = true;
    }
    else /* HEPC response results will be in reverse order */
    {
        resp_info->is_forward_order = false;
        resp_info->response_high_index = retrieve_info->requested_indx;
        resp_info->response_low_index = (resp_info->response_high_index - num_results) + 1;
    }

    GCPL_DBG_INFO(("response_low_index = %lu, response_high_index = %lu",
                            resp_info->response_low_index,
                            resp_info->response_high_index));

    GCPL_DBG_EXIT(0);
    return;
}

/*******************************************************************************
*
*  Function Name : GSA_HEPC_Plugin_NotifySearchStatus
*
*******************************************************************************/
/*!
*  \brief           This function is callback handler invoked from CMDC Client
*                   for CMDC search request. This will trigger immediate callback
*                   to GSA if response status is not ok. Otherwise search notification
*                   event is posted to plugin task.
*
*  \param[in]       response - Reference to response containing status and
*                              response handle/error info.
*  \return          None
*
*******************************************************************************/

void GSA_HEPC_Plugin_NotifySearchStatus(CMDC_HEP_API_NotifyResponse_t *response)
{
    GSA_HEPC_PLUGIN_SEARCH_SESSION *search_session_details = NULL;
    GSA_HEPC_PLUGIN_SEARCH_STATUS_PAYLOAD *search_status_payload = NULL;
    GSA_HEPC_PLUGIN_DESTROY_RESPONSE_PAYLOAD *destroy_resp_payload = NULL;
    GSA_HEPC_PLUGIN_INT_STATUS int_status = GSA_HEPC_PLUGIN_STATUS_NOT_OK;
    GSA_PLUGIN_SEARCH_RESPONSE search_response = {GSA_PLUGIN_SEARCH_STATUS_UNDEF, GSA_ERROR_SOURCE_UNDEF, GSA_ERROR_ID_UNDEF, NULL};
 
    GCPL_DBG_ENTER("GSA_HEPC_Plugin_NotifySearchStatus");

    if((((CMDC_HEP_API_ClientHandle_t)CMDC_HEP_API_INVALID_HANDLE) != GSA_HEPC_Plugin_GetClienthandle()) &&
       (NULL != response))
    {
        search_session_details = GSA_HEPC_Plugin_GetSearchSessDetailsByReqHandle(response->request_handle);

        GCPL_DBG_INFO((" curr state 0x%x resp status 0x%x Req handle 0x%x", search_session_details->state, response->status,response->request_handle));

        if((NULL != search_session_details) &&
           (response->user_tag == (CMDC_API_UserTag)search_session_details->results_user_tag) &&
           ((GSA_HEPC_PLUGIN_SEARCH_STATE_STARTED == search_session_details->state) ||
            (GSA_HEPC_PLUGIN_SEARCH_STATE_START_INIT == search_session_details->state)))
        {
            if(CMDC_HEP_API_STATUS_OK == response->status)
            {
                search_status_payload = GSA_HEPC_PLUGIN_MALLOC((sizeof(GSA_HEPC_PLUGIN_SEARCH_STATUS_PAYLOAD)));
                if(NULL != search_status_payload)
                {
                    search_status_payload->cmdc_req_hdl = response->request_handle;
                    search_status_payload->response_handle = (CMDC_API_Object_Handle) response->response_handle;
                    search_status_payload->search_status_response.search_status = GSA_PLUGIN_SEARCH_STATUS_COMPLETED;
                    search_status_payload->resp_user_tag = response->user_tag;

                    int_status = GSA_HEPC_PLUGIN_TASK_POST_NEW_WORK((GSA_CMDC_PLUGIN_EV_HEPC_NOTIFY_SEARCH_STATUS,
                                                                 GSA_HEPC_Plugin_NotifySearchStatusHandler,
                                                                 (void *)search_status_payload));
                    if(GSA_HEPC_PLUGIN_STATUS_OK != int_status)
                    {
                        GSA_HEPC_PLUGIN_FREE(((void *)search_status_payload));
                        search_status_payload = NULL;
                    }
                }
            }
            else
            {
                if(NULL != response->error_response)
                {
                    GSA_HEPC_PLUGIN_MUTEX_LOCK();
                    search_session_details->state = GSA_HEPC_PLUGIN_SEARCH_STATE_FAILED;
                    search_session_details->response_info.total_available_results = 0U;
                    GSA_HEPC_PLUGIN_MUTEX_UNLOCK();
                    search_response.search_status = GSA_PLUGIN_SEARCH_STATUS_FAILED;
                    search_response.search_error_source = GSA_ERROR_SOURCE_HEP;
                    search_response.search_error_id = GetGsaErrorIdFromHepcErrorId((HEP_ERROR_REASON)response->error_response->error_id);
                    search_response.search_error_description = response->error_response->error_message;
                }

                if(NULL != search_session_details->search_status_notify_cb)
                {
                    GCPL_DBG_INFO(("search notify cb invoked with status 0x%x", search_response.search_status));

                    (void)search_session_details->search_status_notify_cb(search_session_details->session_handle,
                                                                          &search_response,
                                                                          0,
                                                                          search_session_details->search_user_ctxt);
                }
            }
        }
    }

    if((GSA_HEPC_PLUGIN_STATUS_NOT_OK == int_status) &&
       (NULL != response))
    {
        destroy_resp_payload = GSA_HEPC_PLUGIN_MALLOC((sizeof(GSA_HEPC_PLUGIN_DESTROY_RESPONSE_PAYLOAD)));
        if(NULL != destroy_resp_payload)
        {
            destroy_resp_payload->response_handle = (CMDC_API_Object_Handle) response->response_handle;

            int_status = GSA_HEPC_PLUGIN_TASK_POST_NEW_WORK((GSA_CMDC_PLUGIN_EV_HEPC_DESTROY_RESPONSE,
                                                         GSA_HEPC_Plugin_DestroyHEPCRespHandler,
                                                         (void *)destroy_resp_payload));
            if(GSA_HEPC_PLUGIN_STATUS_OK != int_status)
            {
                GSA_HEPC_PLUGIN_FREE(((void *)destroy_resp_payload));
                destroy_resp_payload = NULL;
            }
        }
    }

    GCPL_DBG_EXIT(int_status);
}

void GSA_HEPC_Plugin_InitializeSearchSession(GSA_HEPC_PLUGIN_SEARCH_SESSION *search_session,
                                                        GSA_HEPC_PLUGIN_START_SEARCH_PAYLOAD *start_search_payload,
                                                         GSA_HEPC_PLUGIN_RETRIEVE_INFO *retrieve_info)
{
    /* Initialize session_info structure */
    search_session->search_status_notify_cb = start_search_payload->status_notify_cb;
    search_session->search_user_ctxt = start_search_payload->user_ctxt;
    search_session->criteria_bag = start_search_payload->criteria_bag;
    search_session->cmdc_expand_req_handle = (CMDC_API_Request_Handle) CMDC_HEP_API_INVALID_HANDLE;
    search_session->cmdc_search_req_handle = (CMDC_API_Request_Handle) CMDC_HEP_API_INVALID_HANDLE;
    search_session->search_source = start_search_payload->search_source;
    search_session->results_user_tag = (GSA_PLUGIN_USER_CTX)retrieve_info;

    /* Initialize retrieve_info structure */
    retrieve_info->requested_indx = 0U;
    retrieve_info->req_direction = 1U; /* for forward */
    retrieve_info->expand_flag = false;
    retrieve_info->nb_required = 0;

    /* Reset Response info before starting the session */
    memset(&(search_session->response_info), 0x0, sizeof(GSA_CMDC_PLUGIN_CMDC_RESPONSE_INFO));
    search_session->response_info.result_locator = SYSTEMSTRING_NULL_HANDLE;
    search_session->response_info.response_handle = (CMDC_API_Object_Handle)CMDC_HEP_API_INVALID_HANDLE;

}

/******************************************************************************
 *
 *  Function Name : HepcPurchaseREQUESTSetDeviceInfo
 *  Description   : Sets the device id/household id to HEPC
 *
 *  Params        : [IN] request_info- purchase request info
 *  Changes       : None
 *  Returns       : GCA_STATUS
 *
 ******************************************************************************/
GSA_PLUGIN_STATUS GSA_HEPC_Plugin_SetDeviceInfo(GSA_DEVICE_ADDR* device_prop_ptr)
{
    GSA_PLUGIN_STATUS plugin_status = GSA_PLUGIN_STATUS_NOT_OK;
    uint32_t num_params = 1; /* this has to modified if the number of device info changes */
    CMDC_HEP_API_DeviceInfo_t dev_info;

    GCPL_DBG_ENTER("GSA_HEPC_Plugin_SetDeviceInfo");

    if(device_prop_ptr != NULL)
    {
        GCPL_DBG_PARAMS((" GSA_HEPC_Plugin_SetDeviceInfo device_prop_ptr->type = %d ", device_prop_ptr->type));
        if(device_prop_ptr->type == GSA_DEVICE_ADDRESS_TYPE_HOUSEHOLD_INFO)
        {
            dev_info.device_property_id = CMDC_HEP_API_DEVICE_PROPERTY_S_HOUSEHOLD_ID;
            if(device_prop_ptr->data.household_info.string_type == GSA_STRING_TYPE_SYSTEM_STRING)
            {
                dev_info.device_property_value.str_handles = &device_prop_ptr->data.household_info.string.system_string;
                dev_info.num_of_device_values = 1;
                plugin_status = GSA_PLUGIN_STATUS_OK;
            }
        }
        else if(device_prop_ptr->type == GSA_DEVICE_ADDRESS_TYPE_DEVICE_INFO)
        {
            dev_info.device_property_id = CMDC_HEP_API_DEVICE_PROPERTY_S_DEVICE_ID;
            GCPL_DBG_PARAMS((" string_type = %d ", device_prop_ptr->data.device_info.device_id.string_type));
            if(device_prop_ptr->data.device_info.device_id.string_type == GSA_STRING_TYPE_SYSTEM_STRING)
            {
                dev_info.device_property_value.str_handles = &device_prop_ptr->data.device_info.device_id.string.system_string;
                GCPL_DBG_PARAMS(("str_handles = 0x%x ", (*(dev_info.device_property_value.str_handles))));
                dev_info.num_of_device_values = 1;
                plugin_status = GSA_PLUGIN_STATUS_OK;
            }
        }
        else
        {
            /* Do nothing */
        }
    }

    if(GSA_PLUGIN_STATUS_OK == plugin_status)
    {
        if((CMDC_HEP_API_STATUS_OK != CMDC_HEP_API_SetDeviceInfo(num_params, &dev_info)))
        {
            plugin_status = GSA_PLUGIN_STATUS_NOT_OK;
        }
    }

    GCPL_DBG_RETURN(("plugin_status 0x%x ",plugin_status));

    GCPL_DBG_EXIT(plugin_status);
    return plugin_status;
}

/******************************************************************************
 *
 *  Function Name : GSA_HEPC_Plugin_SetFilters
 *  Description   : Sets the filter params to HEPC
 *
 *  Params        : [IN] hepc_req_handle- handle corresponds to the request.
 *                : [IN] req_params- history request info
 *  Changes       : None
 *  Returns       : SYSTEM_STATUS
 *
 ******************************************************************************/
GSA_PLUGIN_STATUS GSA_HEPC_Plugin_SetFilters( CMDC_HEP_API_RequestHandle_t hepc_req_handle,
                                                                GSA_HEPC_PLUGIN_HISTORY_REQUEST_PARAMS* req_params)
{
    CMDC_HEP_API_Filter_Info_t              filter_info;
    CMDC_HEP_API_Sort_Info_t               sort_info;
    SYSTEM_STATUS hepc_status = CMDC_HEP_API_STATUS_OK;
    GSA_PLUGIN_STATUS plugin_status = GSA_PLUGIN_STATUS_OK;

    GCPL_DBG_ENTER("GSA_HEPC_Plugin_SetFilters");


    filter_info.filter_param_id = CMDC_HEP_API_FILTER_SYSTIME_START_DATE;
    filter_info.num_of_values = 1;
    filter_info.value.int_value = &(req_params->filter.start_date);
    filter_info.value.int_value[0] = req_params->filter.start_date;

    hepc_status |= CMDC_HEP_API_Set_FilterParam(hepc_req_handle, &filter_info);
    GCPL_DBG_RETURN(("GSA_HEPC_Plugin_SetFilters-1 hepc_status 0x%X", hepc_status));

    filter_info.filter_param_id = CMDC_HEP_API_FILTER_I_PAGE_SIZE;
    filter_info.num_of_values = 1;
    filter_info.value.int_value = &(req_params->paging.page_size);
    filter_info.value.int_value[0] = req_params->paging.page_size;

    hepc_status |= CMDC_HEP_API_Set_FilterParam(hepc_req_handle, &filter_info);
    GCPL_DBG_RETURN(("GSA_HEPC_Plugin_SetFilters-2 hepc_status 0x%X", hepc_status));

    /* Setting Sort parameters */
    sort_info.sort_criteria = req_params->display.sort_by;
    sort_info.sort_direction = req_params->display.sort_dir;
    sort_info.num_of_values = 0;

    hepc_status |= CMDC_HEP_API_Set_SortParam(hepc_req_handle, &sort_info);
    GCPL_DBG_RETURN(("GSA_HEPC_Plugin_SetFilters-3 hepc_status 0x%X", hepc_status));

    if (CMDC_HEP_API_STATUS_OK != hepc_status)
    {
          plugin_status = GSA_PLUGIN_STATUS_NOT_OK;
    }

    GCPL_DBG_EXIT(plugin_status);
    return (plugin_status);

}

/******************************************************************************
 *
 *  Function Name : GSA_HEPC_Plugin_ReSetFilters
 *  Description   : Sets the filter params to HEPC
 *
 *  Params        : [IN] hepc_req_handle- handle corresponds to the request.
 *                : [IN] req_params- history request info
 *  Changes       : None
 *  Returns       : SYSTEM_STATUS
 *
 ******************************************************************************/
GSA_PLUGIN_STATUS GSA_HEPC_Plugin_ReSetFilters( CMDC_HEP_API_RequestHandle_t hepc_req_handle,
                    GSA_HEPC_PLUGIN_RETRIEVAL_INFO *calc_rtrv_info, uint32_t result_w_size)
{
    CMDC_HEP_API_Filter_Info_t              filter_info;
    SYSTEM_STATUS hepc_req_status = CMDC_HEP_API_STATUS_OK;
    GSA_PLUGIN_STATUS plugin_status = GSA_PLUGIN_STATUS_OK;
    uint32_t page_num = 0;
    uint32_t page_size = 0;

    GCPL_DBG_ENTER("GSA_HEPC_Plugin_ReSetFilters");

    /* HEPC does the update param internally. however clearing was done by plug-in also, to be on safer side.*/
    hepc_req_status = CMDC_HEP_API_Clear_Filter(hepc_req_handle,
                                CMDC_HEP_API_FILTER_I_PAGE_NUM);

    hepc_req_status = CMDC_HEP_API_Clear_Filter(hepc_req_handle,
                                CMDC_HEP_API_FILTER_I_PAGE_SIZE);

    page_size = result_w_size;

    filter_info.filter_param_id = CMDC_HEP_API_FILTER_I_PAGE_SIZE;
    filter_info.num_of_values = 1;
    filter_info.value.int_value = &page_size;
    filter_info.value.int_value[0] = page_size;

    hepc_req_status |= CMDC_HEP_API_Set_FilterParam(hepc_req_handle, &filter_info);

    /* As per HEP ICD, history page number starts with 1(by default) */

    page_num = (calc_rtrv_info->request_start_index / result_w_size) + 1;

    filter_info.filter_param_id = CMDC_HEP_API_FILTER_I_PAGE_NUM;
    filter_info.num_of_values = 1;
    filter_info.value.int_value = &page_num;
    filter_info.value.int_value[0] = page_num;

    GCPL_DBG_INFO(("page_num %d",page_num));

    hepc_req_status |= CMDC_HEP_API_Set_FilterParam(hepc_req_handle, &filter_info);

    if (CMDC_HEP_API_STATUS_OK != hepc_req_status)
    {
          plugin_status = GSA_PLUGIN_STATUS_NOT_OK;
    }
    GCPL_DBG_INFO(("plugin_status %x",plugin_status));

    GCPL_DBG_EXIT(plugin_status);

    return (plugin_status);

}

GSA_PLUGIN_STATUS GSA_HEPC_Plugin_CalculateCopyAndRequestIndex(GSA_HEPC_PLUGIN_SEARCH_SESSION *search_session,
                                                        GSA_HEPC_PLUGIN_RTRV_SEARCH_RESULTS_PAYLOAD *rtrv_request_info,
                                                        GSA_HEPC_PLUGIN_RETRIEVAL_INFO *calc_rtrv_info)
{
    uint32_t request_end_index = 0U;
    GSA_PLUGIN_STATUS hepc_plugin_status = GSA_PLUGIN_STATUS_NOT_OK;

    GCPL_DBG_ENTER("GSA_HEPC_Plugin_CalculateCopyAndRequestIndex");

    request_end_index = (rtrv_request_info->retrieval_index + rtrv_request_info->req_num_elements) - 1;

    GCPL_DBG_INFO(("response_low_index = %lu, response_high_index = %lu, total_available_results = %lu",
                            search_session->response_info.response_low_index,
                            search_session->response_info.response_high_index,
                            search_session->response_info.total_available_results));

    /* Identifying number of results required from both stored response and request */
    if((search_session->response_info.response_low_index <= rtrv_request_info->retrieval_index)
        && (search_session->response_info.response_high_index >= request_end_index))
    {
        /* we have All the required number of elements, so no need of new request */
        calc_rtrv_info->request_required = false;
        calc_rtrv_info->request_start_index = 0;
        calc_rtrv_info->request_num_of_elem = 0;
        calc_rtrv_info->copy_start_index = rtrv_request_info->retrieval_index;
        calc_rtrv_info->copy_num_of_elem = rtrv_request_info->req_num_elements;
        calc_rtrv_info->copy_required = true;
        calc_rtrv_info->retr_direction = GSA_HEPC_PLUGIN_RETRIEVE_LIST_ELE_APPEND;
        hepc_plugin_status = GSA_PLUGIN_STATUS_OK;
    }
    else if((search_session->response_info.response_low_index > rtrv_request_info->retrieval_index)
        && (search_session->response_info.response_high_index < request_end_index))
    {
        /* requested retrieval range is wider than the cached range in both side, so need new request for complete request range */
        calc_rtrv_info->request_required = true;
        calc_rtrv_info->copy_start_index = 0;
        calc_rtrv_info->copy_num_of_elem = 0;
        calc_rtrv_info->request_start_index = rtrv_request_info->retrieval_index;
        calc_rtrv_info->request_num_of_elem = rtrv_request_info->req_num_elements;
        calc_rtrv_info->copy_required = false;
        calc_rtrv_info->retr_direction = GSA_HEPC_PLUGIN_RETRIEVE_LIST_ELE_APPEND;
        hepc_plugin_status = GSA_PLUGIN_STATUS_OK;
    }
    else if ((search_session->response_info.response_low_index < rtrv_request_info->retrieval_index)
        && (search_session->response_info.response_high_index > rtrv_request_info->retrieval_index)
        && (request_end_index > search_session->response_info.response_high_index))
    {
        /* Available partially, So post request for remaining (first half available) */
        calc_rtrv_info->request_required = true;
        calc_rtrv_info->copy_start_index = rtrv_request_info->retrieval_index;
        calc_rtrv_info->copy_num_of_elem = (search_session->response_info.response_high_index + 1) - rtrv_request_info->retrieval_index;
        calc_rtrv_info->request_start_index = search_session->response_info.response_high_index + 1;
        calc_rtrv_info->request_num_of_elem = rtrv_request_info->req_num_elements - calc_rtrv_info->copy_num_of_elem;
        calc_rtrv_info->copy_required = true;
        calc_rtrv_info->retr_direction = GSA_HEPC_PLUGIN_RETRIEVE_LIST_ELE_APPEND;
        hepc_plugin_status = GSA_PLUGIN_STATUS_OK;
    }
    else if ((search_session->response_info.response_low_index > rtrv_request_info->retrieval_index)
        && (request_end_index > search_session->response_info.response_low_index)
        && (request_end_index <  search_session->response_info.response_high_index))
    {
        /* Available partially, So post request for remaining (second  half available) */
        calc_rtrv_info->request_required = true;
        calc_rtrv_info->copy_start_index = search_session->response_info.response_low_index;
        calc_rtrv_info->copy_num_of_elem = (request_end_index - calc_rtrv_info->copy_start_index) + 1;
        calc_rtrv_info->request_start_index = rtrv_request_info->retrieval_index;
        calc_rtrv_info->request_num_of_elem = rtrv_request_info->req_num_elements - calc_rtrv_info->copy_num_of_elem;
        calc_rtrv_info->copy_required = true;
        calc_rtrv_info->retr_direction = GSA_HEPC_PLUGIN_RETRIEVE_LIST_ELE_PREPEND;
        hepc_plugin_status = GSA_PLUGIN_STATUS_OK;
    }
    else if ((search_session->response_info.response_low_index == rtrv_request_info->retrieval_index)
            && (search_session->response_info.response_high_index < request_end_index))
    {
        /* boundary case where lower part is in cache and upper part needs to be requested */
        calc_rtrv_info->request_required = true;
        calc_rtrv_info->copy_start_index = search_session->response_info.response_low_index;
        calc_rtrv_info->copy_num_of_elem = (search_session->response_info.response_high_index -
                                                                               search_session->response_info.response_low_index) + 1;
        calc_rtrv_info->request_start_index = search_session->response_info.response_high_index + 1;
        calc_rtrv_info->request_num_of_elem = rtrv_request_info->req_num_elements - calc_rtrv_info->copy_num_of_elem;
        calc_rtrv_info->copy_required = true;
        calc_rtrv_info->retr_direction = GSA_HEPC_PLUGIN_RETRIEVE_LIST_ELE_APPEND;
        hepc_plugin_status = GSA_PLUGIN_STATUS_OK;
    }
    else if ((search_session->response_info.response_high_index == request_end_index)
            && (rtrv_request_info->retrieval_index < search_session->response_info.response_low_index))
    {
        /* boundary case where upper part is in cache and lower part needs to be requested */
        calc_rtrv_info->request_required = true;
        calc_rtrv_info->copy_start_index = search_session->response_info.response_low_index;
        calc_rtrv_info->copy_num_of_elem = (search_session->response_info.response_high_index -
                                                                               search_session->response_info.response_low_index) + 1;
        calc_rtrv_info->request_start_index = rtrv_request_info->retrieval_index;
        calc_rtrv_info->request_num_of_elem = rtrv_request_info->req_num_elements - calc_rtrv_info->copy_num_of_elem;
        calc_rtrv_info->copy_required = true;
        calc_rtrv_info->retr_direction = GSA_HEPC_PLUGIN_RETRIEVE_LIST_ELE_PREPEND;
        hepc_plugin_status = GSA_PLUGIN_STATUS_OK;
    }
    else
    {
        /* all other case false here */
        /* we dont have any of the required number of elements, so need new request for complete request range */
        calc_rtrv_info->request_required = true;
        calc_rtrv_info->copy_start_index = 0;
        calc_rtrv_info->copy_num_of_elem = 0;
        calc_rtrv_info->request_start_index = rtrv_request_info->retrieval_index;
        calc_rtrv_info->request_num_of_elem = rtrv_request_info->req_num_elements;
        calc_rtrv_info->copy_required = false;
        calc_rtrv_info->retr_direction = GSA_HEPC_PLUGIN_RETRIEVE_LIST_ELE_APPEND;
        hepc_plugin_status = GSA_PLUGIN_STATUS_OK;
    }

    GCPL_DBG_INFO(("request_required = %u request_start_index = %lu, request_num_of_elem = %lu"
                                                                           , calc_rtrv_info->request_required
                                                                           , calc_rtrv_info->request_start_index
                                                                           , calc_rtrv_info->request_num_of_elem));

    GCPL_DBG_INFO(("copy_required = %u copy_start_index = %lu, copy_num_of_elem = %lu"
                                                                           , calc_rtrv_info->copy_required
                                                                           , calc_rtrv_info->copy_start_index
                                                                           , calc_rtrv_info->copy_num_of_elem));
    GCPL_DBG_EXIT(hepc_plugin_status);

    return hepc_plugin_status;

}

GSA_PLUGIN_STATUS GSA_HEPC_Plugin_RequestSearchContents(GSA_HEPC_PLUGIN_SEARCH_SESSION *search_session,
                                                        GSA_HEPC_PLUGIN_RETRIEVAL_INFO *calc_rtrv_info)
{
    GSA_PLUGIN_STATUS hepc_plugin_status = GSA_PLUGIN_STATUS_NOT_OK;
    SYSTEM_STATUS hepc_req_status = CMDC_HEP_API_STATUS_FAILED;
    GSA_HEPC_PLUGIN_RETRIEVE_INFO *retrieve_info = NULL;
    CMDC_HEP_API_RequestConfigParams_t config_params = {CMDC_HEP_API_RETRIEVAL_TYPE_UNDEF, 0, NULL};
    CMDC_HEP_API_Filter_Info_t  filter_info = {0};
    CMDC_HEP_API_RequestHandle_t request_handle = 0;

    GCPL_DBG_ENTER("GSA_HEPC_Plugin_RequestSearchContents");

    do
    {
         if((NULL == search_session) || (NULL == calc_rtrv_info))
        {
            GCPL_DBG_ERROR(("Input Param is NULL"));
            break;
        }

        request_handle = (CMDC_HEP_API_RequestHandle_t)search_session->cmdc_search_req_handle;
        if(((CMDC_HEP_API_RequestHandle_t)CMDC_HEP_API_INVALID_HANDLE) == request_handle)
        {
            GCPL_DBG_ERROR(("HEPC search request handle is invalid"));
            break;
        }

        retrieve_info = GSA_HEPC_PLUGIN_MALLOC((sizeof(GSA_HEPC_PLUGIN_RETRIEVE_INFO)));
        if(NULL == retrieve_info)
        {
            GCPL_DBG_ERROR(("retrieve_info is NULL"));
            break;
        }

        /* this condition check is specific to hepc logic */
        if (calc_rtrv_info->request_num_of_elem > search_session->search_config->results_window_size)
        {
            GCPL_DBG_ERROR(("request_num_of_elem > Max possible which is not a valid senario"));
            break;
        }

        retrieve_info->req_direction = calc_rtrv_info->retr_direction;

        if((calc_rtrv_info->request_start_index + calc_rtrv_info->request_num_of_elem)
                                    >= search_session->response_info.total_available_results)
        {
                retrieve_info->nb_required = search_session->response_info.total_available_results - calc_rtrv_info->request_start_index;
        }
        else
        {
                retrieve_info->nb_required = calc_rtrv_info->request_num_of_elem;
        }

        retrieve_info->requested_indx = calc_rtrv_info->request_start_index;
        retrieve_info->expand_flag = false;

        GCPL_DBG_INFO(("on-demand request for contents = %u, starting indx = %u, direction = %u", calc_rtrv_info->request_num_of_elem,
                                                                                                  retrieve_info->requested_indx,
                                                                                                  retrieve_info->req_direction));

        /* If new request is invoked before HEPC-C response for previous request
           then destroy retrieval info provided as user context of previous request. */
        if(NULL != (void *)search_session->results_user_tag)
        {
            GSA_HEPC_PLUGIN_FREE(((void *)search_session->results_user_tag));
            search_session->results_user_tag = 0U;
        }

        search_session->results_user_tag = (GSA_PLUGIN_USER_CTX)retrieve_info;

        config_params.callback = GSA_HEPC_Plugin_RetrieveSearchResults_Cb;
        config_params.user_tag = search_session->results_user_tag;
        config_params.req_id = CMDC_HEP_API_RETRIEVAL_TYPE_PURCHASE_HISTORY;

        hepc_req_status = CMDC_HEP_API_Configure_Request(request_handle,
                                                     CMDC_HEP_API_REQUEST_CONFIG_PARAMS,
                                                     (void *)&config_params);

        hepc_plugin_status = GSA_HEPC_Plugin_ReSetFilters(request_handle, calc_rtrv_info, search_session->search_config->results_window_size);

        if(GSA_PLUGIN_STATUS_OK != hepc_plugin_status)
        {
            GCPL_DBG_ERROR(("configure request failed cmdc status 0x%x", hepc_req_status));
            break;
        }

        if(CMDC_HEP_API_STATUS_OK != hepc_req_status)
        {
            GCPL_DBG_ERROR(("Not able to set filters cmdc status 0x%x", hepc_req_status));
            break;
        }

        hepc_req_status = CMDC_HEP_API_PerformRequest(request_handle);

        if(CMDC_HEP_API_STATUS_OK != hepc_req_status)
        {
            GCPL_DBG_ERROR(("Not able to perform request cmdc status 0x%x", hepc_req_status));
            break;
        }

        hepc_plugin_status = GSA_PLUGIN_STATUS_OK;

    }while(false);

    if(GSA_PLUGIN_STATUS_OK != hepc_plugin_status)
    {
        if(NULL != retrieve_info)
        {
            GSA_HEPC_PLUGIN_FREE((retrieve_info));
            search_session->results_user_tag = 0U;
            retrieve_info = NULL;
        }
    }

    GCPL_DBG_EXIT(hepc_plugin_status);
    return(hepc_plugin_status);
}


/****************************************************************************
*
*  Function Name : GSA_HEPC_Plugin_RetrieveSearchResults_Cb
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
void GSA_HEPC_Plugin_RetrieveSearchResults_Cb(CMDC_HEP_API_NotifyResponse_t *response)
{
    GSA_HEPC_PLUGIN_SEARCH_SESSION *search_session_details = NULL;
    GSA_HEPC_PLUGIN_SEARCH_STATUS_PAYLOAD *search_status_payload = NULL;
    GSA_HEPC_PLUGIN_DESTROY_RESPONSE_PAYLOAD *destroy_resp_payload = NULL;
    GSA_HEPC_PLUGIN_INT_STATUS int_status = GSA_HEPC_PLUGIN_STATUS_NOT_OK;
    GSA_PLUGIN_STATUS hepc_plugin_status = GSA_PLUGIN_STATUS_NOT_OK;

    GCPL_DBG_ENTER("GSA_HEPC_Plugin_RetrieveSearchResults_Cb");
    GCPL_UNUSED_VARIABLE(response);

    if((((CMDC_HEP_API_ClientHandle_t)CMDC_HEP_API_INVALID_HANDLE) != GSA_HEPC_Plugin_GetClienthandle()) &&
       (NULL != response))
    {
        search_session_details = GSA_HEPC_Plugin_GetSearchSessDetailsByReqHandle(response->request_handle);

        if((NULL != search_session_details) &&
           (response->user_tag == (CMDC_API_UserTag)search_session_details->results_user_tag))
        {
            search_status_payload = GSA_HEPC_PLUGIN_MALLOC((sizeof(GSA_CMDC_PLUGIN_SEARCH_STATUS_PAYLOAD)));
            if(NULL != search_status_payload)
            {
                search_status_payload->cmdc_req_hdl = response->request_handle;
                search_status_payload->response_handle = (CMDC_API_Object_Handle) response->response_handle;

                if(CMDC_HEP_API_STATUS_OK == response->status)
                {
                    search_status_payload->search_status_response.search_status = GSA_PLUGIN_SEARCH_STATUS_COMPLETED;
                }
                else
                {
                    search_status_payload->search_status_response.search_status = GSA_PLUGIN_SEARCH_STATUS_FAILED;
                }
                search_status_payload->resp_user_tag = response->user_tag;

                int_status = GSA_HEPC_PLUGIN_TASK_POST_NEW_WORK((GSA_CMDC_PLUGIN_EV_HEPC_PROCESS_SEARCH_RESULTS,
                                                             GSA_HEPC_Plugin_RtrvSearchResultsCbHandler,
                                                             (void *)search_status_payload));
                if(GSA_CMDC_PLUGIN_STATUS_OK != int_status)
                {
                    GSA_HEPC_PLUGIN_FREE(((void *)search_status_payload));
                    search_status_payload = NULL;
                }
            }
        }
    }

    if(GSA_HEPC_PLUGIN_STATUS_NOT_OK == int_status)
    {
        /* Notify the retrieval results/status */
        hepc_plugin_status = GSA_HEPC_PLUGIN_RTRV_SEARCH_RESULT_NOTIFY(((GSA_CMDC_PLUGIN_SEARCH_SESSION*)search_session_details));
        if(GSA_PLUGIN_STATUS_OK != hepc_plugin_status)
        {
            GCPL_DBG_ERROR(("GSA_CMDC_Plugin_RtrvSearchResultsNotify failed = %d",hepc_plugin_status));
        }

        if(NULL != response)
        {
            destroy_resp_payload = GSA_HEPC_PLUGIN_MALLOC((sizeof(GSA_CMDC_PLUGIN_DESTROY_RESPONSE_PAYLOAD)));
            if(NULL != destroy_resp_payload)
            {
                destroy_resp_payload->response_handle = (CMDC_API_Object_Handle) response->response_handle;

                int_status = GSA_HEPC_PLUGIN_TASK_POST_NEW_WORK((GSA_CMDC_PLUGIN_EV_HEPC_DESTROY_RESPONSE,
                                                             GSA_HEPC_Plugin_DestroyHEPCRespHandler,
                                                             (void *)destroy_resp_payload));
                if(GSA_HEPC_PLUGIN_STATUS_OK != int_status)
                {
                    GSA_HEPC_PLUGIN_FREE(((void *)destroy_resp_payload));
                    destroy_resp_payload = NULL;
                }
            }
        }
    }

    GCPL_DBG_EXIT(int_status);
}

GSA_PLUGIN_STATUS GSA_HEPC_Plugin_RecordContentToDList(
                                            GSA_CMDC_PLUGIN_SEARCH_SESSION *search_session,
                                            GSA_RESULT_ELEM *search_result_elem, uint32_t direction)
{
    SYSTEM_STATUS system_util_status = SYSTEMUTIL_STATUS_FAILED;
    GSA_PLUGIN_STATUS hepc_plugin_status = GSA_PLUGIN_STATUS_NOT_OK;
    SYSTEMUTIL_DLIST_ListNode_t dlist_node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;

    GCPL_DBG_ENTER("GSA_HEPC_Plugin_RecordContentToDList");

    do{
        if((NULL == search_session) && (NULL == search_result_elem))
        {
            GCPL_DBG_ERROR(("Input Parameter not valid"));
            break;
        }

        system_util_status = SYSTEMUTIL_DLIST_NodeCreate(&dlist_node,
                                                         g_gsa_cmdc_plugin_context,
                                                         (void *)search_result_elem);

        /* Need to check whether results has to be added in the end or beginning */
        if(SYSTEMUTIL_STATUS_OK != system_util_status)
        {
            GCPL_DBG_ERROR(("Not able to create dlist node status 0x%x", system_util_status));
            hepc_plugin_status = GSA_PLUGIN_STATUS_NOT_OK;
            break;
        }

        if(GSA_HEPC_PLUGIN_RETRIEVE_LIST_ELE_PREPEND == direction)
        {
            system_util_status = SYSTEMUTIL_DLIST_Prepend(search_session->result_dlist, dlist_node);
        }
        else if(GSA_HEPC_PLUGIN_RETRIEVE_LIST_ELE_APPEND == direction)
        {
            system_util_status = SYSTEMUTIL_DLIST_Append(search_session->result_dlist, dlist_node);
        }
        else
        {
            GCPL_DBG_ERROR(("Unknown Direction for Retrieve elements %u ", direction));
        }

        if(SYSTEMUTIL_STATUS_OK != system_util_status)
        {
            GCPL_DBG_ERROR(("Not able to append node into dlist status 0x%x", system_util_status));
            system_util_status = SYSTEMUTIL_DLIST_NodeDestroy(dlist_node);
            hepc_plugin_status = GSA_PLUGIN_STATUS_NOT_OK;
            break;
        }
    }while(false);

    if(SYSTEMUTIL_STATUS_OK == system_util_status)
    {
        hepc_plugin_status = GSA_PLUGIN_STATUS_OK;
    }

    GCPL_DBG_INFO(("Return hepc_plugin_status 0X%X",hepc_plugin_status));
    GCPL_DBG_EXIT(hepc_plugin_status);
    return(hepc_plugin_status);
}

GSA_PLUGIN_STATUS GSA_HEPC_Plugin_ExtractHistoryRecordContent(CMDC_HEP_API_ObjectHandle_t object_handle,
                                                                             GSA_RESULT_ELEMENT_PURCHASE_HISTORY*record_content)
{
    GSA_PLUGIN_STATUS hepc_plugin_status = GSA_PLUGIN_STATUS_NOT_OK;
    SYSTEM_STATUS hepc_api_status = CMDC_HEP_API_STATUS_FAILED;
    uint32_t num_req_elements = 1;
    SYSTEMSTRING_Handle price_sys_handle = SYSTEMSTRING_NULL_HANDLE ;
    SYSTEMSTRING_Handle content_name_sys_handle = SYSTEMSTRING_NULL_HANDLE ;
    SYSTEMSTRING_Handle billingrecord_sys_handle = SYSTEMSTRING_NULL_HANDLE ;
    GSA_CMDC_PLUGIN_CONFIG_TYPE config_type = GSA_CMDC_PLUGIN_CONFIG_HEP_HISTORY_ASSET_TITLE_FIELD;
    GSA_CMDC_PLUGIN_CFG_INFO cfg_info = {0};

    CMDC_HEP_API_ObjectHandle_t handle_meta_data_obj = CMDC_HEP_API_INVALID_HANDLE;

    GCPL_DBG_ENTER("GSA_HEPC_Plugin_ExtractHistoryRecordContent");

    if(record_content != NULL)
    {

        hepc_api_status &= CMDC_HEP_API_Create_PropertyTime(object_handle,
                                                           CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_RECORD_SYSTIME_PURCHASE_DATE,
                                                           0,
                                                           &num_req_elements,
                                                           ((SYSTEMTIME_TIMEDATE)&record_content->purchase_date));
        GCPL_DBG_INFO(("hepc_api_status 0x%X, Purchase_date is %d",hepc_api_status,record_content->purchase_date));

        num_req_elements = 1;
        hepc_api_status &= CMDC_HEP_API_Create_PropertyString(object_handle,
                                                             CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_RECORD_S_PRICE,
                                                             0,
                                                             &num_req_elements,
                                                             (&price_sys_handle));
        GCPL_DBG_INFO(("hepc_api_status 0X%X",hepc_api_status));

        num_req_elements = 1;
        hepc_api_status &= CMDC_HEP_API_Get_PropertyObject(object_handle,
                                                             CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_METADATA_OBJECT,
                                                             0,
                                                             &num_req_elements,
                                                             &handle_meta_data_obj);

        num_req_elements = 1;
        if(hepc_api_status == CMDC_HEP_API_STATUS_OK)
        {
            hepc_api_status &= CMDC_HEP_API_Create_PropertyTime(handle_meta_data_obj,
                                                               CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_METADATA_SYSTIME_END_DATE,
                                                               0,
                                                               &num_req_elements,
                                                               ((SYSTEMTIME_TIMEDATE)&record_content->expiry_date));
            GCPL_DBG_INFO(("hepc_api_status 0x%X expiry_date is %d",hepc_api_status, record_content->expiry_date));
         }

        if ((CMDC_HEP_API_STATUS_OK == hepc_api_status) && 
            (GSA_CMDC_PLUGIN_STATUS_OK == GSA_CMDC_Plugin_RetrieveCfgInfoByType(config_type,&cfg_info)))
        {
            num_req_elements = 1;
            if (GCPL_HEP_HISTORY_TITLE_FIELD_PRODUCT_NAME == cfg_info.hep_history_title_field)
            {
                hepc_api_status &= CMDC_HEP_API_Create_PropertyString(handle_meta_data_obj,
                                                               CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_METADATA_S_PRODUCT_NAME,
                                                               0,
                                                               &num_req_elements,
                                                               (&content_name_sys_handle));
                GCPL_DBG_INFO(("hepc_api_status 0x%X content_name_sys_handle is %u",hepc_api_status, content_name_sys_handle));
            }
            else if (GCPL_HEP_HISTORY_TITLE_FIELD_ASSET_TITLE == cfg_info.hep_history_title_field)
            {
                 hepc_api_status &= CMDC_HEP_API_Create_PropertyString(handle_meta_data_obj,
                                                               CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_METADATA_S_ASSET_TITLE,
                                                               0,
                                                               &num_req_elements,
                                                               (&content_name_sys_handle));
                GCPL_DBG_INFO(("hepc_api_status 0x%X content_name_sys_handle is %u",hepc_api_status, content_name_sys_handle));
            }
            else if (GCPL_HEP_HISTORY_TITLE_FIELD_BIILING_RECORD == cfg_info.hep_history_title_field)
            {
                hepc_api_status &= CMDC_HEP_API_Create_PropertyString(object_handle,
                                                             CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_RECORD_S_BILLING_RECORD,
                                                             0,
                                                             &num_req_elements,
                                                             (&billingrecord_sys_handle));
                GCPL_DBG_INFO(("hepc_api_status 0X%X,billingrecord_sys_handle %X",hepc_api_status,billingrecord_sys_handle));

                /* Need to parse the billing Record to get the assetTitle*/
                hepc_api_status &=  GetAssetTitle (billingrecord_sys_handle,&content_name_sys_handle);
                (void)SYSTEMSTRING_Destroy(billingrecord_sys_handle);
            }
            else
            {
                GCPL_DBG_ERROR(("unknown hep_history_title_field"));
                hepc_api_status &= CMDC_HEP_API_STATUS_FAILED;
            }
        }
        else
        {
            hepc_api_status &= CMDC_HEP_API_STATUS_FAILED;
        }
    }

    if(hepc_api_status == CMDC_HEP_API_STATUS_OK)
    {
        record_content->price.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
        record_content->price.string.system_string = (GSA_SYSTEM_STRING)price_sys_handle;

        record_content->content_name.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
        record_content->content_name.string.system_string = (GSA_SYSTEM_STRING) content_name_sys_handle;
        hepc_plugin_status = GSA_PLUGIN_STATUS_OK;
    }
    else
    {
        /*Free the system Strings to aviod memory leaks in case of failure */
        if(price_sys_handle != SYSTEMSTRING_NULL_HANDLE)
        {
            SYSTEMSTRING_Destroy(price_sys_handle);
        }
 
        if(content_name_sys_handle != SYSTEMSTRING_NULL_HANDLE)
        {
            SYSTEMSTRING_Destroy(content_name_sys_handle);
        }
    }
     GCPL_DBG_INFO(("Returns 0X%X",hepc_plugin_status));

     GCPL_DBG_EXIT(hepc_plugin_status);
     return hepc_plugin_status;

}

static SYSTEM_STATUS GetAssetTitle(SYSTEMSTRING_Handle billing_record,SYSTEMSTRING_Handle *assetTitle)
{
    uint32_t len = 0;
    SYSTEM_STATUS sys_status =SYSTEMSTRING_STATUS_FAILED;
    SYSTEM_STATUS hepc_api_status = CMDC_HEP_API_STATUS_FAILED;
    uint8_t *enc_string = NULL;
    uint8_t *asset_string = NULL;
    const uint8_t *start =NULL;
    const uint8_t *end =NULL;

    uint32_t asset_name_len=0;

    GCPL_DBG_ENTER("GetAssetTitle");

    if(billing_record != SYSTEMSTRING_NULL_HANDLE )
    {
        sys_status = getStringFromSystemString(billing_record, &enc_string);
    }

    if(sys_status == SYSTEMSTRING_STATUS_OK)
    {
        /* Parsing the assetTitle  from Billing Record*/
        if((start = strstr(enc_string, "<assetTitle>")) != NULL)
        {
            start += strlen("<assetTitle>");
            if((end = strstr(start, "</assetTitle>")) != NULL)
            {
                asset_name_len = end - start;
                GCPL_DBG_INFO(("Asset Length %d ",asset_name_len));
                if (SYSTEMSTRING_STATUS_OK != SYSTEMSTRING_CreateLong(start,
                                                     asset_name_len,
                                                     SYSTEMSTRING_ENCODING_UTF8,
                                                     SYSTEMLANG_ANY,
                                                     (bool)TRUE,
                                                     assetTitle))
                {
                   GCPL_DBG_ERROR(("Failed to  Create the SystemString "));
                }
                else
                {
                    hepc_api_status = CMDC_HEP_API_STATUS_OK;
                }

            }
        }
        else
        {
            GCPL_DBG_ERROR(("Unable to Parse the Billing Record"));
        }

    }

    if(enc_string != NULL )
    {
        GSA_HEPC_PLUGIN_FREE(((void *)enc_string));
        enc_string = NULL;
    }

    GCPL_DBG_EXIT(hepc_api_status);
    return hepc_api_status;
}


static SYSTEM_STATUS getStringFromSystemString(SYSTEMSTRING_Handle billing_record,uint8_t **enc_string)
{
    SYSTEM_STATUS sys_status =SYSTEMSTRING_STATUS_FAILED;
    uint32_t copied_len = 0;
    uint32_t len = 0;
    uint8_t *str_billing_record = NULL;

    GCPL_DBG_ENTER("getStringFromSystemString");

    sys_status = SYSTEMSTRING_GetByteLength((SYSTEMSTRING_Handle)billing_record,
         SYSTEMSTRING_ENCODING_UNCHANGED, (uint32_t *)&len);

    if ((sys_status == SYSTEMSTRING_STATUS_OK) && (len > 0))
    {

        str_billing_record = GSA_HEPC_PLUGIN_MALLOC(((len+1) * (sizeof(uint8_t))));
        if(str_billing_record != NULL)
        {
            sys_status = SYSTEMSTRING_GetBytes(billing_record, SYSTEMSTRING_ENCODING_UNCHANGED, len,(uint32_t *)&copied_len, str_billing_record);
            if (sys_status == SYSTEMSTRING_STATUS_OK)
            {
                str_billing_record[copied_len] = '\0';
                GCPL_DBG_INFO(("str_billing_record %s,copied_len %d",str_billing_record,copied_len));
            }
        }
        else
        {
            GCPL_DBG_ERROR(("Allocation Failed for the str_billing_record "));
        }
    }

    if(sys_status == SYSTEMSTRING_STATUS_OK)
    {
        *enc_string = str_billing_record;
    }
    GCPL_DBG_EXIT(sys_status);
    return sys_status;

}


GSA_PLUGIN_STATUS GSA_HEPC_Plugin_ExtractListElementsInForwardOrder(
                                                                            GSA_HEPC_PLUGIN_SEARCH_SESSION* search_session,
                                                                            uint32_t start_index,
                                                                            uint32_t* num_elem_extracted)
{
    CMDC_HEP_API_ObjectHandle_t response_handle = CMDC_HEP_API_INVALID_HANDLE;
    CMDC_HEP_API_ObjectHandle_t sub_object_handle = CMDC_HEP_API_INVALID_HANDLE;
    SYSTEM_STATUS hepc_api_status = CMDC_HEP_API_STATUS_FAILED;
    GSA_PLUGIN_STATUS hepc_plugin_status = GSA_PLUGIN_STATUS_OK;
    uint32_t record_count, numResultElems = 1, number_extracted = 0;
    GSA_RESULT_ELEM *search_result_elem = NULL;
    uint32_t num_of_elem_req = 0;
    bool free_result_ele_mem = true;

    GCPL_DBG_ENTER("GSA_HEPC_Plugin_ExtractListElementsInForwardOrder");

    /* NULL check was done in the caller function */
    response_handle = (CMDC_HEP_API_ObjectHandle_t) search_session->response_info.response_handle;
    num_of_elem_req = (*num_elem_extracted);

    for(record_count = start_index; record_count < (num_of_elem_req + start_index); record_count++)
    {

        search_result_elem = (GSA_RESULT_ELEM *)GSA_API_GetResultElement(GSA_RESULT_TYPE_SEARCH_RESULT_ELEM);

        hepc_api_status = CMDC_HEP_API_Get_PropertyObject(response_handle,
                                    CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_HISTORY_RESPONSE_OBJECT_PURCHASE_RECORD,
                                    record_count,
                                    &numResultElems,
                                    &sub_object_handle);

        if((hepc_api_status == CMDC_HEP_API_STATUS_OK) && (numResultElems > 0) && (NULL != search_result_elem))
        {
            search_result_elem->type = GSA_RESULT_ELEM_TYPE_PURCHASE_HISTORY;
            hepc_plugin_status = GSA_HEPC_Plugin_ExtractHistoryRecordContent(sub_object_handle,
                                                                                       &search_result_elem->elem.purchase_record);
            GCPL_DBG_INFO(("hepc_plugin_status1 0X%X",hepc_plugin_status));
            if(hepc_plugin_status == GSA_PLUGIN_STATUS_OK)
            {
                hepc_plugin_status = GSA_HEPC_Plugin_RecordContentToDList(
                                                         search_session, search_result_elem, GSA_HEPC_PLUGIN_RETRIEVE_LIST_ELE_APPEND);
                GCPL_DBG_INFO(("hepc_plugin_status2 0X%X",hepc_plugin_status));
                if(hepc_plugin_status == GSA_PLUGIN_STATUS_OK)
                {
                    free_result_ele_mem = false;
                    number_extracted++;
                }
            }
        }

        if(free_result_ele_mem && (NULL != search_result_elem))
        {
            GSA_API_DestroyResultElement(search_result_elem, GSA_RESULT_TYPE_SEARCH_RESULT_ELEM);
        }

        /* Reset looping varriables before starting next iteration */
        numResultElems = 1;
        search_result_elem = NULL;
        free_result_ele_mem = true;

    }

    (*num_elem_extracted) = number_extracted;

    GCPL_DBG_EXIT(hepc_plugin_status);
    return hepc_plugin_status;
}

GSA_PLUGIN_STATUS GSA_HEPC_Plugin_ExtractListElementsInBackwardOrder(
                                                                            GSA_HEPC_PLUGIN_SEARCH_SESSION* search_session,
                                                                            uint32_t start_index,
                                                                            uint32_t* num_elem_extracted)
{
    CMDC_HEP_API_ObjectHandle_t response_handle = CMDC_HEP_API_INVALID_HANDLE;
    CMDC_HEP_API_ObjectHandle_t sub_object_handle = CMDC_HEP_API_INVALID_HANDLE;
    SYSTEM_STATUS hepc_api_status = CMDC_HEP_API_STATUS_FAILED;
    GSA_PLUGIN_STATUS hepc_plugin_status = GSA_PLUGIN_STATUS_OK;
    uint32_t record_count, numResultElems = 1, number_extracted = 0;
    GSA_RESULT_ELEM *search_result_elem = NULL;
    int32_t num_of_elem_req = 0;
    bool free_result_ele_mem = true;


    GCPL_DBG_ENTER("GSA_HEPC_Plugin_ExtractListElementsInBackwardOrder");

    /* NULL check was done in the caller function */
    response_handle = (CMDC_HEP_API_ObjectHandle_t) search_session->response_info.response_handle;
    num_of_elem_req = (*num_elem_extracted);

    for(record_count = start_index + num_of_elem_req; num_of_elem_req > 0; num_of_elem_req--)
    {
        search_result_elem = (GSA_RESULT_ELEM *)GSA_API_GetResultElement(GSA_RESULT_TYPE_SEARCH_RESULT_ELEM);

        hepc_api_status = CMDC_HEP_API_Get_PropertyObject(response_handle,
                                                CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_HISTORY_RESPONSE_OBJECT_PURCHASE_RECORD,
                                                (--record_count),
                                                &numResultElems,
                                                &sub_object_handle);

        GCPL_DBG_INFO(("hepc_api_status 0X%X",hepc_api_status));

        if((hepc_api_status == CMDC_HEP_API_STATUS_OK) && (numResultElems > 0) && (NULL != search_result_elem))
        {
            search_result_elem->type = GSA_RESULT_ELEM_TYPE_PURCHASE_HISTORY;
            hepc_plugin_status = GSA_HEPC_Plugin_ExtractHistoryRecordContent(sub_object_handle,
                                                           &search_result_elem->elem.purchase_record);

            GCPL_DBG_INFO(("hepc_plugin_status1 0X%X",hepc_plugin_status));

            if(hepc_plugin_status == GSA_PLUGIN_STATUS_OK)
            {
                hepc_plugin_status = GSA_HEPC_Plugin_RecordContentToDList(
                                               search_session, search_result_elem, GSA_HEPC_PLUGIN_RETRIEVE_LIST_ELE_PREPEND);
                GCPL_DBG_INFO(("hepc_plugin_status1 0X%X",hepc_plugin_status));
                if(hepc_plugin_status == GSA_PLUGIN_STATUS_OK)
                {
                    free_result_ele_mem = false;
                    number_extracted++;
                }
            }
        }

        if(free_result_ele_mem && (NULL != search_result_elem))
        {
            GSA_API_DestroyResultElement(search_result_elem, GSA_RESULT_TYPE_SEARCH_RESULT_ELEM);
        }

        /* Reset looping varriables before starting next iteration */
        numResultElems = 1;
        search_result_elem = NULL;
        free_result_ele_mem = true;

    }

    (*num_elem_extracted) = number_extracted;

    GCPL_DBG_EXIT(hepc_plugin_status);
    return hepc_plugin_status;
}

GSA_PLUGIN_STATUS GSA_HEPC_Plugin_ExtractHistorySearchResults(
                                                                            GSA_HEPC_PLUGIN_SEARCH_SESSION* search_session,
                                                                            uint32_t start_index,
                                                                            uint32_t* num_of_elem_need,
                                                                            uint32_t direction)
{
    GSA_PLUGIN_STATUS hepc_plugin_status = GSA_PLUGIN_STATUS_NOT_OK;
    SYSTEM_STATUS hepc_api_status = CMDC_HEP_API_STATUS_FAILED;
    CMDC_HEP_API_ObjectHandle_t response_handle = CMDC_HEP_API_INVALID_HANDLE;
    uint32_t numResultRecord = 0, num_of_elem_req = 0, numResult = 1;


    GCPL_DBG_ENTER("GSA_HEPC_Plugin_ExtractHistorySearchResults");

    do{
        if((NULL != search_session) && (NULL != num_of_elem_need))
        {
            num_of_elem_req = (*num_of_elem_need);
            response_handle = (CMDC_HEP_API_ObjectHandle_t) search_session->response_info.response_handle;
            hepc_api_status = CMDC_HEP_API_Get_PropertyInt(response_handle,
                                                           CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_HISTORY_RESPONSE_I_NUM_PURCHASE_RECORDS,
                                                           0,
                                                           &numResult,
                                                           &numResultRecord);

            if ((hepc_api_status != CMDC_HEP_API_STATUS_OK) || (numResultRecord == 0) || (num_of_elem_req == 0))
            {
                GCPL_DBG_INFO(("CMDC_HEP_API_Get_PropertyCount FAIL hepc_status %u", hepc_api_status));
                break;
            }

            if(num_of_elem_req > numResultRecord)
            {
                num_of_elem_req = numResultRecord;
            }

            if(GSA_HEPC_PLUGIN_RETRIEVE_LIST_ELE_APPEND == direction)
            {
                 hepc_plugin_status = GSA_HEPC_Plugin_ExtractListElementsInForwardOrder(search_session, start_index, &num_of_elem_req);
            }
            else if(GSA_HEPC_PLUGIN_RETRIEVE_LIST_ELE_PREPEND == direction)
            {
                hepc_plugin_status = GSA_HEPC_Plugin_ExtractListElementsInBackwardOrder(search_session, start_index, &num_of_elem_req);
            }
            else
            {
                GCPL_DBG_ERROR(("Unknown Direction for Retrieve elements %u ", direction));
            }

            (*num_of_elem_need) = num_of_elem_req;

        }
    }while (false);

    GCPL_DBG_EXIT(hepc_plugin_status);
    return hepc_plugin_status;
}

static GSA_ERROR_ID GetGsaErrorIdFromHepcErrorId(HEP_ERROR_REASON hep_error_id)
{
    GSA_ERROR_ID gsa_error_id = GSA_ERROR_ID_UNDEF;

	GCPL_DBG_ENTER("GetGsaErrorIdFromHepcErrorId");

    switch(hep_error_id)
    {
        case HEPC_ERROR_REASON_ACCOUNT_NOT_IN_SERVICE:
            gsa_error_id = GSA_ERROR_ID_DOMAIN_NOT_AUTHORIZED;
            break;
        case HEPC_ERROR_REASON_PARAM_VALUE_INVALID:
            gsa_error_id = GSA_ERROR_ID_BAD_REQUEST;
            break;
        case HEPC_ERROR_REASON_DEVICE_NOT_AUTHORIZED:
            gsa_error_id = GSA_ERROR_ID_REGISTER_ERROR;
            break;
        case HEPC_ERROR_REASON_SERVER_BUSY:
            gsa_error_id = GSA_ERROR_ID_SERVER_TOO_BUSY;
            break;
        case HEPC_ERROR_REASON_COMMUNICATION_ERROR:
            gsa_error_id = GSA_ERROR_ID_DATA_COMMS_ERROR;
            break;
        default: /*all unhandled errors maped to unknown GSA error*/
            gsa_error_id = GSA_ERROR_ID_GENERAL;
            break;
    }

	GCPL_DBG_INFO(("GetGsaErrorIdFromHepcErrorId gsa_error_id %u", gsa_error_id));

	GCPL_DBG_EXIT(gsa_error_id);
    return gsa_error_id; 
}

