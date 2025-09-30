/*******************************************************************************
 *           Copyright (c) 2010       : NDS - News Digital Systems             *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 ******************************************************************************/
/*! \file dbo_hep_search_handler.c
 *  \brief Interfaces exposed from CMDC-Plugin to On-Demand Manager module.
 *
 *  This is the interface to OD-Manager to initialize and use the functionality
 *  exposed from HEP-Plugin.
 *  \author Amit Katyal
 *
 */
/**
* include files
*/
#include "type.h"
/* API40 Includes */
#include "apitype.h"
#include "memcfg.h"
#include "locator.h"
#include "gsa.h"
#include "gs_common.h"
#include "diag_log.h"
#include "sqlite3.h"
#include "dp_api.h"
#include "systemitc_common.h"
#include "systemitc_api.h"
#include "dp_db_planner.h"
#include "dbo_plugin_if.h"
#include "dbo_search.h"
/* HEPC include */
#include "cmdc_hep_api.h"
#include "cmdc_hep_api_common.h"
#include "cmdc_hep_device_config.h"
#include "cmdc_hep_filter_sort.h"
#include "cmdc_hep_property.h"
#include "cmdc_hep_response_property.h"
/* plugin include */
#include "dbo_hep_log.h"
#include "dbo_hep_search_handler.h"


/* defines */
#define IS_BIT_SET(a, b)    ((a & b) == b)
/* Cmdc context handle */
extern SYSTEMITC_API_QUEUE g_dbo_cmdc_queue_handle;
/* CMDC HEP client handle */
extern CMDC_HEP_API_ClientHandle_t g_hep_client_handle;
/* HEP plugin info */
DBO_HEP_PLUGIN_INFO f_hep_plugin_info = {(CMDC_HEP_API_RequestHandle_t)CMDC_HEP_API_INVALID_HANDLE, NULL};

/* static functions */
static CMDC_HEP_API_UserTag_t GetHEPRequestUserTag(void);
static BOOLEAN ValidateAndUpdateRequestType(DBO_SEARCH_REQ_SESSION *session_info, DBO_HEP_SEARCH_INFO *hep_search_info);

/*******************************************************************************
 *
 *  Function Name : ValidateAndUpdateRequestType
 *  Description   : This function validates the request type
 *  Parameters    : session_info     - Search session info
 *                  hep_search_info  - HEP search info
 *  Changes       :
 *  Returns       : TRUE     - if request type is valid
 *                  FALSE    - If request type is not valid
 *
 ******************************************************************************/
static BOOLEAN ValidateAndUpdateRequestType(DBO_SEARCH_REQ_SESSION *session_info, DBO_HEP_SEARCH_INFO *hep_search_info)
{
    BOOLEAN return_status = FALSE;

    DBO_HEP_DECLARE_FUNCTION(__FUNCTION__);
    DBO_HEP_LOG_FN_ENTRY();

    if (IS_BIT_SET(GSA_SEARCH_SOURCE_PURCHASE_HISTORY, session_info->filter.gs_filter.source))
    {
        DBO_HEP_LOG_INFO1(("IsValidRequestType :: request_type 0x%X", session_info->filter.gs_filter.source));
        hep_search_info->hep_request_type = CMDC_HEP_API_RETRIEVAL_TYPE_PURCHASE_HISTORY;
        return_status = TRUE;
    }

    DBO_HEP_LOG_FN_EXIT(return_status);
    return (return_status);
}

/*******************************************************************************
 *  Function Name : GetHEPRequestUserTag
 *  Description   : This function returns the unique user tag for the request.
 *  Parameters    : NONE
 *  Changes       :
 *  Returns       : CMDC_HEP_API_UserTag_t - user tag
 *
 ******************************************************************************/
static CMDC_HEP_API_UserTag_t GetHEPRequestUserTag(void)
{
    static CMDC_HEP_API_UserTag_t hep_req_user_tag = 0;

    DBO_HEP_DECLARE_FUNCTION(__FUNCTION__);
    DBO_HEP_LOG_FN_ENTRY();

    hep_req_user_tag++;
    if (hep_req_user_tag == 0)
    {
        hep_req_user_tag++;
    }

    DBO_HEP_LOG_FN_EXIT(hep_req_user_tag);
    return (hep_req_user_tag);
}

/**
 * Function implementations
 */
/*******************************************************************************
 *
 *  Function Name : DBO_HEP_StartSearch
 *  Description   : This function will initiate purchase history request with HEP server
 *                  by using provided filter and sort parameters
 *  Parameters    : handler_param[IN] - Payload or Parameter of Handler.
 *  Changes       :
 *  Returns       : NONE
 *
 ******************************************************************************/
void DBO_HEP_StartSearch(void *handler_param)
{
    DBO_SEARCH_STATUS                 dbo_search_status   = DBO_SEARCH_STATUS_FAILED;
    DBO_PLUGIN_PL_CREATE_SEARCH_REQ   *search_req_payload = handler_param;
    DBO_HEP_SEARCH_INFO               *hep_search_info    = NULL;
    DBO_SEARCH_REQ_SESSION            *session_info       = NULL;
    DBO_SEARCH_PLUGIN_INFO            *plugin_info        = NULL;
    CMDC_HEP_API_RequestConfigParams_t config_params      = {CMDC_HEP_API_RETRIEVAL_TYPE_UNDEF, 0, NULL};

    DBO_HEP_DECLARE_FUNCTION(__FUNCTION__);
    DBO_HEP_LOG_FN_ENTRY();
    do
    {
        if ((NULL == search_req_payload) || (NULL == search_req_payload->plugin_info) ||
            (NULL == search_req_payload->plugin_info->dbo_plugin_internal.session_info))
        {
            break;
        }

        hep_search_info = &search_req_payload->plugin_info->dbo_plugin_internal.plugin.hep_search_info;
        session_info    = (DBO_SEARCH_REQ_SESSION*)search_req_payload->plugin_info->dbo_plugin_internal.session_info;
        plugin_info     = search_req_payload->plugin_info;
        if (!ValidateAndUpdateRequestType(session_info, hep_search_info))
        {
            DBO_HEP_LOG_ERROR(("ValidateAndUpdateRequestType:failed"));
            break;
        }
        if (CMDC_HEP_API_STATUS_OK != CMDC_HEP_API_Create_RequestHandle(g_hep_client_handle, &hep_search_info->hep_request_handle))
        {
            DBO_HEP_LOG_ERROR(("CMDC_HEP_API_Create_RequestHandle:failed"));
            break;
        }

        if (DBO_HEP_UpdateFilterAndSortParams(session_info, hep_search_info) != DP_API_STATUS_OK)
        {
            DBO_HEP_LOG_ERROR(("DBO_HEP_UpdateFilterAndSortParams:failed"));
            break;
        }
        hep_search_info->user_tag = GetHEPRequestUserTag();
        config_params.req_id      = hep_search_info->hep_request_type;
        config_params.callback    = DBO_HEP_Plugin_NotifySearchStatus;
        config_params.user_tag    = hep_search_info->user_tag;

        if (CMDC_HEP_API_STATUS_OK != CMDC_HEP_API_Configure_Request(hep_search_info->hep_request_handle,
                                                                     CMDC_HEP_API_REQUEST_CONFIG_PARAMS,
                                                                     (void *)&config_params))
        {
            DBO_HEP_LOG_ERROR(("CMDC_HEP_API_Configure_Request:failed"));
            break;
        }

        if (CMDC_HEP_API_STATUS_OK != CMDC_HEP_API_PerformRequest(hep_search_info->hep_request_handle))
        {
            DBO_HEP_LOG_ERROR(("CMDC_HEP_API_PerformRequest:failed"));
            break;
        }
        f_hep_plugin_info.plugin_info = plugin_info;
        f_hep_plugin_info.hep_request_handle = hep_search_info->hep_request_handle;
        hep_search_info->cache_block[0].attribute = DBO_PLUGIN_CACHE_ATTRIB_FREE;
        hep_search_info->cache_block[1].attribute = DBO_PLUGIN_CACHE_ATTRIB_FREE;
        dbo_search_status             = DBO_SEARCH_STATUS_IN_PROGRESS;
        hep_search_info->request_indx = 0;
        hep_search_info->resp_count   = 0;
        hep_search_info->alarm_hdl    = SYSTEMALARM_HANDLE_ILLEGAL;
        (void)DBO_HEP_SetSearchReqAlarm(plugin_info);
        DBO_HEP_LOG_INFO1(("CMDC_HEP_API_PerformRequest:successfull"));
    } while(FALSE);

    /* Notify search status */
    if (NULL != plugin_info)
    {
        plugin_info->dbo_plugin_internal.search_status = dbo_search_status;
        plugin_info->dbo_plugin_internal.total_available_results = 0U;
        DBO_SearchPluginAsyncNotifyCallback(DBO_SEARCH_PLUGIN_ASYNC_EVENT_SEARCH_STATUS,
                                            plugin_info);
    }
    DBO_HEP_LOG_FN_EXIT(0);
}

/*******************************************************************************
 *
 *  Function Name : DBO_HEP_RetrieveSearchResults
 *  Description   : This function will check if the requested results are available
 *                  in the cache. If yes, then it will return the results from the
 *                  cache otherwise it will send the request to the HEP server.
 *  Parameters    : handler_param[IN] - Payload or Parameter of Handler.
 *  Changes       :
 *  Returns       : NONE
 *
 ******************************************************************************/
void DBO_HEP_RetrieveSearchResults(void *handler_param)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    DBO_PLUGIN_PL_CREATE_SEARCH_REQ *search_req_payload = handler_param;
    DBO_HEP_SEARCH_INFO             *hep_search_info    = NULL;
    DBO_SEARCH_REQ_SESSION          *session_info       = NULL;
    DBO_SEARCH_PLUGIN_INFO          *plugin_info        = NULL;
    uint32_t result_count                               = 0;
    uint32_t request_page_number                        = 0;
    CMDC_HEP_API_RequestConfigParams_t config_params    = {CMDC_HEP_API_RETRIEVAL_TYPE_UNDEF, 0, NULL};
    BOOLEAN is_notify = FALSE;

    DBO_HEP_DECLARE_FUNCTION(__FUNCTION__);
    DBO_HEP_LOG_FN_ENTRY();

    do
    {
        if ((NULL == search_req_payload) || (NULL == search_req_payload->plugin_info) ||
            (NULL == search_req_payload->plugin_info->dbo_plugin_internal.session_info))
        {
            break;
        }

        if (search_req_payload->plugin_info->dbo_plugin_internal.start_index >
            search_req_payload->plugin_info->dbo_plugin_internal.total_available_results)
        {
            DBO_HEP_LOG_ERROR(("Bad Request::Failed::start_idx is > total records"));
            break;
        }
        is_notify       = TRUE;
        plugin_info     = search_req_payload->plugin_info;
        plugin_info->dbo_plugin_internal.retrieval_status = DBO_SEARCH_RETRIEVAL_STATUS_FAILED;
        hep_search_info = &search_req_payload->plugin_info->dbo_plugin_internal.plugin.hep_search_info;
        hep_search_info->cache_block[0].attribute &= ~DBO_PLUGIN_CACHE_ATTRIB_LOCKED;
        hep_search_info->cache_block[1].attribute &= ~DBO_PLUGIN_CACHE_ATTRIB_LOCKED;
        session_info = (DBO_SEARCH_REQ_SESSION*)search_req_payload->plugin_info->dbo_plugin_internal.session_info;
        status       = DBO_HEP_SearchResultsInLocalCache(session_info, plugin_info, &result_count, &request_page_number);
        if (DP_API_STATUS_OK == status)
        {
            /* results are available in the cache */
            plugin_info->dbo_plugin_internal.retrieval_status = DBO_SEARCH_RETRIEVAL_STATUS_SUCCESS;
            plugin_info->dbo_plugin_internal.retrieved_count  = result_count;
        }
        else
        {
            /* Results are not available in the cache */
            DBO_HEP_LOG_INFO1(("results not available in the cache::Failed::start_idx is > total records"));
            if (0U == request_page_number)
            {
                DBO_HEP_LOG_ERROR(("pagination params not correct"));
                break;
            }

            hep_search_info->request_indx = ((request_page_number - 1) * DBO_HEP_GetPageSize(session_info));
            hep_search_info->resp_count   = 0;
            DBO_HEP_ResetPurchaseHistoryFilterParams(hep_search_info);
            if (DBO_HEP_UpdateFilterAndSortParams(session_info, hep_search_info) != DP_API_STATUS_OK)
            {
                DBO_HEP_LOG_ERROR(("DBO_HEP_UpdateFilterAndSortParams:failed"));
                break;
            }

            hep_search_info->user_tag     = GetHEPRequestUserTag();
            config_params.req_id          = hep_search_info->hep_request_type;
            config_params.callback        = DBO_HEP_Plugin_NotifySearchStatus;
            config_params.user_tag        = hep_search_info->user_tag;

            if (CMDC_HEP_API_STATUS_OK != CMDC_HEP_API_Configure_Request(hep_search_info->hep_request_handle,
                                                                         CMDC_HEP_API_REQUEST_CONFIG_PARAMS,
                                                                         (void *)&config_params))
            {
                DBO_HEP_LOG_ERROR(("CMDC_HEP_API_Configure_Request:failed"));
                break;
            }

            if (CMDC_HEP_API_STATUS_OK != CMDC_HEP_API_PerformRequest(hep_search_info->hep_request_handle))
            {
                DBO_HEP_LOG_ERROR(("CMDC_HEP_API_PerformRequest:failed"));
                break;
            }
            plugin_info->dbo_plugin_internal.retrieval_status = DBO_SEARCH_STATUS_IN_PROGRESS;
            hep_search_info->alarm_hdl    = SYSTEMALARM_HANDLE_ILLEGAL;
            (void)DBO_HEP_SetSearchReqAlarm(plugin_info);
            DBO_HEP_LOG_ERROR(("DBO_HEP_RetrieveSearchResults:successfull"));
        }
    }while(FALSE);

    if (is_notify)
    {
        DBO_SearchPluginAsyncNotifyCallback(DBO_SEARCH_PLUGIN_ASYNC_EVENT_RETRIEVAL_STATUS,
                                            plugin_info);
    }
    DBO_HEP_LOG_FN_EXIT(0);
}

/*******************************************************************************
 *
 *  Function Name : DBO_HEP_DestroySearchRequest
 *  Description   : This function will destory the request and will free up all the
 *                  resources associated with the request.
 *  Parameters    : handler_param[IN] - Payload or Parameter of Handler.
 *  Changes       :
 *  Returns       : NONE
 *
 ******************************************************************************/
void DBO_HEP_DestroySearchRequest(void *handler_param)
{
    int                                 sqlite_status = SQLITE_ERROR;
    char                                *err_msg = NULL;
    DBO_HEP_SEARCH_INFO                 *search_info = NULL;
    DBO_SEARCH_PLUGIN_INTERNAL          *plugin_int_info = NULL;
    DBO_PLUGIN_PL_DESTROY_SEARCH_REQ    *payload = handler_param;

    DBO_HEP_DECLARE_FUNCTION(__FUNCTION__);
    DBO_HEP_LOG_FN_ENTRY();

    if (NULL != payload)
    {
        plugin_int_info = &(payload->plugin_info->dbo_plugin_internal);
        search_info = &(plugin_int_info->plugin.hep_search_info);

        DBO_HEP_DeleteAllCacheBlockRecords(plugin_int_info);

        /* Cancel alarm if it is active. */
        if (SYSTEMALARM_HANDLE_ILLEGAL != search_info->alarm_hdl)
        {
            (void)SYSTEMALARM_Cancel(search_info->alarm_hdl);
            search_info->alarm_hdl = SYSTEMALARM_HANDLE_ILLEGAL;
        }

        if ((CMDC_HEP_API_RequestHandle_t)CMDC_HEP_API_INVALID_HANDLE != search_info->hep_request_handle)
        {
            (void)CMDC_HEP_API_DestroyRequest(search_info->hep_request_handle);
            search_info->hep_request_handle      = (CMDC_HEP_API_RequestHandle_t)CMDC_HEP_API_INVALID_HANDLE;
            f_hep_plugin_info.plugin_info        = NULL;
            f_hep_plugin_info.hep_request_handle = (CMDC_HEP_API_RequestHandle_t)CMDC_HEP_API_INVALID_HANDLE;
            DBO_HEP_LOG_INFO1(("DBO_HEP_DestroySearchRequest:successfull"));
        }
        plugin_int_info->search_status    = DBO_SEARCH_STATUS_LAST;
        plugin_int_info->retrieval_status = DBO_SEARCH_RETRIEVAL_STATUS_UNDEF;
        plugin_int_info->destroy_status   = DBO_SEARCH_DESTROY_STATUS_SUCCESS;
        DBO_SearchPluginAsyncNotifyCallback(DBO_SEARCH_PLUGIN_ASYNC_EVENT_DESTROY_STATUS,
                                            payload->plugin_info);
    }
    DBO_HEP_LOG_FN_EXIT(0);
}