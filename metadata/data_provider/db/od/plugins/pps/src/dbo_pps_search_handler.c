/*****************************************************************************
*  Copyright (c) 2014  : CISCO Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in CISCO Systems. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Evolution Metadata Program
*  Task/Module Name    : Data provider
*  File Name           : dbo_pps_search_handler.c
*  Author              : Dilip Kumar
*  Creation Date       : 08/01/2015
*
*  Description         : Implementation of DBO PPS handler functions.
*
******************************************************************************/
/**
 * include files
 */
#include "type.h"
#include "system_common.h"
#include "ucos.h"
#include "xtvtypes.h"
#include "device.h"

/* API40 Includes */
#include "apitype.h"
#include "memcfg.h"
#include "locator.h"
#include "gsa.h"
#include "gs_common.h"
#include "diag_log.h"
#include "apidbm.h"
#include "apicdb.h"
#include "apisienq.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apigui.h"
#include "apisvm.h"
#include "api_ffs.h"

#include "sqlite3.h"
#include "cdbcomn.h"
#include "cdbconfig.h"

#include "dp_api.h"
#include "dp_db_search.h"

#include "dbo_pps_log.h"
#include "systemitc_common.h"
#include "systemitc_api.h"
#include "dp_db_planner.h"
#include "dbo_plugin_if.h"
#include "dbo_search.h"
#include "dbo_pps_task.h"
#include "dbo_pps_search.h"
#include "dbo_pps_db.h"
#include "pkn_query.h"

/**
 * local defines
 */
 /*Max number of PPS plugin search session active*/
#define DBO_PPS_MAX_NUMBER_OF_SESSION                               GSA_MAX_SEARCH_SESSIONS

/**
 * local variables
 */
static DBO_PPS_PLUGIN_INFO f_pps_plugin_info[DBO_PPS_MAX_NUMBER_OF_SESSION] = {{PPSC_API_INVALID_REQUEST_HANDLE,NULL}};

/**
 * Function implementations
 */
/*******************************************************************************
 *
 *  Function Name : DBO_PPS_InitPPSPluginInfoArray
 *  Description   : This function will initialize array of plugin info.
 *  Parameters    : None
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if initialization is successful
 *                  DP_API_STATUS_NOT_OK - failed
 *
 ******************************************************************************/
SYSTEM_STATUS DBO_PPS_InitPPSPluginInfoArray(void)
{
    SYSTEM_STATUS ret_status = DP_API_STATUS_OK;
    uint32_t      l_index = 0U;

    DBO_PPS_DECLARE_FUNCTION(__FUNCTION__);
    DBO_PPS_LOG_FN_ENTRY();

    for (l_index = 0U; l_index < DBO_PPS_MAX_NUMBER_OF_SESSION; l_index++)
    {
        f_pps_plugin_info[l_index].request_handle = PPSC_API_INVALID_REQUEST_HANDLE;
        f_pps_plugin_info[l_index].plugin_info = NULL;
    }

    DBO_PPS_LOG_FN_EXIT(ret_status);
    return ret_status;
}

/*******************************************************************************
 *
 *  Function Name : DBO_PPS_InsertPPSPluginInfo
 *  Description   : This function will store plugin info corresponding to PPSC request handle
 *  Parameters    : [in]pps_request_handle - PPSC request handle
 *                  [in]plugin_info - corresponding plugin info
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if storing is successful
 *                  DP_API_STATUS_NOT_OK - failed
 *
 ******************************************************************************/
SYSTEM_STATUS DBO_PPS_InsertPPSPluginInfo(
                                        PPSC_API_REQUEST_HANDLE     pps_request_handle,
                                        DBO_SEARCH_PLUGIN_INFO              *plugin_info
                                        )
{
    SYSTEM_STATUS ret_status = DP_API_STATUS_NOT_OK;
    uint32_t      l_index = 0U;

    DBO_PPS_DECLARE_FUNCTION(__FUNCTION__);
    DBO_PPS_LOG_FN_ENTRY();

    for (l_index = 0U; l_index < DBO_PPS_MAX_NUMBER_OF_SESSION; l_index++)
    {
        if (PPSC_API_INVALID_REQUEST_HANDLE == f_pps_plugin_info[l_index].request_handle)
        {
            f_pps_plugin_info[l_index].request_handle = pps_request_handle;
            f_pps_plugin_info[l_index].plugin_info = plugin_info;
            ret_status = DP_API_STATUS_OK;
            break;
        }
    }

    DBO_PPS_LOG_FN_EXIT(ret_status);
    return ret_status;
}

/*******************************************************************************
 *
 *  Function Name : DBO_PPS_DeletePPSPluginInfo
 *  Description   : This function will delete plugin info stored corresponding to PPSC request handle
 *  Parameters    : [in]pps_request_handle - PPSC request handle
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if Delete is successful
 *                  DP_API_STATUS_NOT_OK - failed
 *
 ******************************************************************************/
SYSTEM_STATUS DBO_PPS_DeletePPSPluginInfo(
                                        PPSC_API_REQUEST_HANDLE     pps_request_handle
                                        )
{
    SYSTEM_STATUS ret_status = DP_API_STATUS_NOT_OK;
    uint32_t      l_index = 0U;

    DBO_PPS_DECLARE_FUNCTION(__FUNCTION__);
    DBO_PPS_LOG_FN_ENTRY();

    for (l_index = 0U; l_index < DBO_PPS_MAX_NUMBER_OF_SESSION; l_index++)
    {
        if (pps_request_handle == f_pps_plugin_info[l_index].request_handle)
        {
            f_pps_plugin_info[l_index].request_handle = PPSC_API_INVALID_REQUEST_HANDLE;
            f_pps_plugin_info[l_index].plugin_info = NULL;
            ret_status = DP_API_STATUS_OK;
            break;
        }
    }

    DBO_PPS_LOG_FN_EXIT(ret_status);
    return ret_status;
}

/*******************************************************************************
 *
 *  Function Name : DBO_PPS_GetPPSPluginInfo
 *  Description   : This function will get plugin info stored corresponding to PPSC request handle
 *  Parameters    : [in]pps_request_handle - PPSC request handle
 *                  [in/out]plugin_info - corresponding plugin info
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if Delete is successful
 *                  DP_API_STATUS_NOT_OK - failed
 *
 ******************************************************************************/
SYSTEM_STATUS DBO_PPS_GetPPSPluginInfo(
                                        PPSC_API_REQUEST_HANDLE     pps_request_handle,
                                        DBO_SEARCH_PLUGIN_INFO              **plugin_info
                                        )
{
    SYSTEM_STATUS ret_status = DP_API_STATUS_NOT_OK;
    uint32_t      l_index = 0U;

    DBO_PPS_DECLARE_FUNCTION(__FUNCTION__);
    DBO_PPS_LOG_FN_ENTRY();

    for (l_index = 0U; l_index < DBO_PPS_MAX_NUMBER_OF_SESSION; l_index++)
    {
        if (pps_request_handle == f_pps_plugin_info[l_index].request_handle)
        {
            *plugin_info = f_pps_plugin_info[l_index].plugin_info;
            ret_status = DP_API_STATUS_OK;
            break;
        }
    }

    DBO_PPS_LOG_FN_EXIT(ret_status);
    return ret_status;
}

/*******************************************************************************
 *
 *  Function Name : DBO_PPS_ProcessCreateSearchRequest
 *  Description   : This function handler will create search request with PPS by
 *                  making use of provided filter and sort params.
 *
 *  Parameters    : handler_param[IN] - Payload or Parameter of Handler.
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
void DBO_PPS_ProcessCreateSearchRequest(void   *handler_param)
{
    DBO_SEARCH_STATUS                   dbo_search_status = DBO_SEARCH_STATUS_FAILED;
    DBO_PPS_SEARCH_INFO                 *pps_search_info = NULL;
    DBO_SEARCH_REQ_SESSION              *session_info = NULL;
    DBO_SEARCH_PLUGIN_INFO              *plugin_info = NULL;
    DBO_PLUGIN_PL_CREATE_SEARCH_REQ     *payload = handler_param;

    DBO_PPS_DECLARE_FUNCTION(__FUNCTION__);
    DBO_PPS_LOG_FN_ENTRY();

    if (NULL != payload)
    {
        plugin_info = payload->plugin_info;
        pps_search_info = &(plugin_info->dbo_plugin_internal.plugin.pps_search_info);
        session_info = plugin_info->dbo_plugin_internal.session_info;

        DBO_PPS_LOG_INFO1(("session_info = 0x%X, plugin_info = 0x%X",
                            session_info, plugin_info));

        /* Get PPSC request type for provided global search filters */
        if (DP_API_STATUS_OK == DBO_PPS_UpdatePPSCRequestType(&(session_info->filter.gs_filter),
                                                              &(pps_search_info->request_type)))
        {
            if ((PPSC_API_REQUEST_TYPE_START < pps_search_info->request_type) &&
                (PPSC_API_REQUEST_TYPE_END > pps_search_info->request_type))
            {
                if (DP_API_STATUS_OK == DBO_PPS_PerformPPSRequest(session_info, plugin_info, pps_search_info))
                {
                    (void)DBO_PPS_InsertPPSPluginInfo(pps_search_info->pps_request_handle, plugin_info);
                    dbo_search_status = DBO_SEARCH_STATUS_IN_PROGRESS;
                }
            }
            else
            {
                /* Filters are not applicable for PPS Plugin, report search status
                   as Success with result count as zero to OD Manager. */
                dbo_search_status = DBO_SEARCH_STATUS_SUCCESS;
            }
        }
        else
        {
            DBO_PPS_LOG_ERROR(("Failed to get PPSC request type"));
        }

        plugin_info->dbo_plugin_internal.search_status = dbo_search_status;
        plugin_info->dbo_plugin_internal.total_available_results = 0U;
        DBO_SearchPluginAsyncNotifyCallback(DBO_SEARCH_PLUGIN_ASYNC_EVENT_SEARCH_STATUS,
                                            plugin_info);
    }

    DBO_PPS_LOG_FN_EXIT(0);
    return;
}

/*******************************************************************************
 *
 *  Function Name : DBO_PPS_ProcessDestroySearchRequest
 *  Description   : This function handler will destroy search request and release
 *                  internal resources.
 *
 *  Parameters    : handler_param[IN] - Payload or Parameter of Handler.
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
void DBO_PPS_ProcessDestroySearchRequest(void  *handler_param)
{
    int                                 sqlite_status = SQLITE_ERROR;
    char                                *err_msg = NULL;
    DBO_PPS_SEARCH_INFO                 *search_info = NULL;
    DBO_SEARCH_REQ_SESSION              *session_info = NULL;
    DBO_SEARCH_PLUGIN_INTERNAL          *plugin_int_info = NULL;
    DBO_PLUGIN_PL_DESTROY_SEARCH_REQ    *payload = handler_param;

    DBO_PPS_DECLARE_FUNCTION(__FUNCTION__);
    DBO_PPS_LOG_FN_ENTRY();

    if (NULL != payload)
    {
        plugin_int_info = &(payload->plugin_info->dbo_plugin_internal);
        session_info = plugin_int_info->session_info;
        search_info = &(plugin_int_info->plugin.pps_search_info);

        DBO_PPS_DeleteAllCacheBlockRecords(plugin_int_info);

        /* Cancel alarm if it is active. */
        if (SYSTEMALARM_HANDLE_ILLEGAL != search_info->alarm_hdl)
        {
            (void)SYSTEMALARM_Cancel(search_info->alarm_hdl);
            search_info->alarm_hdl = SYSTEMALARM_HANDLE_ILLEGAL;
        }

        if (PPSC_API_INVALID_REQUEST_HANDLE != search_info->pps_request_handle)
        {
            DBO_PPS_DeletePPSPluginInfo(search_info->pps_request_handle);
            (void)PPSC_API_DestroyRequest(search_info->pps_request_handle);
            search_info->pps_request_handle = PPSC_API_INVALID_REQUEST_HANDLE;
        }

        plugin_int_info->search_status = DBO_SEARCH_STATUS_LAST;
        plugin_int_info->retrieval_status = DBO_SEARCH_RETRIEVAL_STATUS_UNDEF;
        plugin_int_info->destroy_status = DBO_SEARCH_DESTROY_STATUS_SUCCESS;

        DBO_SearchPluginAsyncNotifyCallback(DBO_SEARCH_PLUGIN_ASYNC_EVENT_DESTROY_STATUS,
                                            payload->plugin_info);
    }

    DBO_PPS_LOG_FN_EXIT(0);
    return;
}

/*******************************************************************************
 *
 *  Function Name : DBO_PPS_ProcessPerformSearchRequest
 *  Description   : This function handler will perform search request with PPS by
 *                  making use of provided retrieval parameters.
 *
 *  Parameters    : handler_param[IN] - Payload or Parameter of Handler.
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
void DBO_PPS_ProcessPerformSearchRequest(void  *handler_param)
{
    DBO_PLUGIN_PL_PERFORM_SEARCH_REQ    *payload = handler_param;
    DBO_SEARCH_PLUGIN_INTERNAL          *plugin_int_info = NULL;
    DBO_PPS_SEARCH_INFO                 *pps_search_info = NULL;
    uint32_t                            end_index = 0U;
    DBO_PPS_PAGINATION_PARAMS           pagination_params;
    SYSTEM_STATUS                       int_status = DP_API_STATUS_NOT_OK;

    DBO_PPS_DECLARE_FUNCTION(__FUNCTION__);
    DBO_PPS_LOG_FN_ENTRY();

    if (NULL != payload)
    {
        plugin_int_info = &(payload->plugin_info->dbo_plugin_internal);
        pps_search_info = &(plugin_int_info->plugin.pps_search_info);

        pps_search_info->cache_block[0].attribute &= ~(DBO_PLUGIN_CACHE_ATTRIB_LOCKED);
        pps_search_info->cache_block[1].attribute &= ~(DBO_PLUGIN_CACHE_ATTRIB_LOCKED);

        end_index = (plugin_int_info->start_index + plugin_int_info->nb_elem) - 1U;

        if (end_index >= plugin_int_info->total_available_results)
        {
            end_index =  plugin_int_info->total_available_results - 1;
            plugin_int_info->nb_elem = (end_index - plugin_int_info->start_index) + 1;
        }

        if (plugin_int_info->start_index < plugin_int_info->total_available_results)
        {
            int_status = DBO_PPS_GetPaginationParamsforRequestIndices(plugin_int_info->start_index,
                                                                      end_index,
                                                                      plugin_int_info,
                                                                      &pagination_params);
            if (DP_API_STATUS_OK == int_status)
            {
                if ((SYSTEMSTRING_NULL_HANDLE != pagination_params.page_url) ||
                    (pagination_params.count > 0))
                {
                    int_status = DBO_PPS_MakeOnDemandPaginationQuery(payload->plugin_info,
                                                                     pps_search_info,
                                                                     &pagination_params);

                    if (DP_API_STATUS_OK == int_status)
                    {
                        DBO_PPS_LOG_INFO1(("request_indx = %lu", pagination_params.expected_result_indx));
                        pps_search_info->request_indx = pagination_params.expected_result_indx;
                        pps_search_info->resp_count = 0;
                        plugin_int_info->retrieval_status = DBO_SEARCH_RETRIEVAL_STATUS_IN_PROGRESS;
                        plugin_int_info->retrieved_count = 0U;
                    }
                    else
                    {
                        DBO_PPS_LOG_ERROR(("Failed to request on demand int_status = 0x%x", int_status));
                    }
                }
                else
                {
                     /* As cache suffice requests, notify retrieval status as complete */
                    plugin_int_info->retrieval_status = DBO_SEARCH_RETRIEVAL_STATUS_SUCCESS;
                    plugin_int_info->retrieved_count = plugin_int_info->nb_elem;
                }
            }
            else
            {
                DBO_PPS_LOG_ERROR(("Failed to request on demand int_status = 0x%x", int_status));
            }
        }

        if (DP_API_STATUS_OK != int_status)
        {
            plugin_int_info->retrieval_status = DBO_SEARCH_RETRIEVAL_STATUS_FAILED;
            plugin_int_info->retrieved_count = 0U;
        }

        DBO_SearchPluginAsyncNotifyCallback(DBO_SEARCH_PLUGIN_ASYNC_EVENT_RETRIEVAL_STATUS,
                                            payload->plugin_info);
    }

    DBO_PPS_LOG_FN_EXIT(0);
    return;
}

