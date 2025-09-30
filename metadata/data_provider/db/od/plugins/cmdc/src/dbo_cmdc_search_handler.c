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
*  File Name           : dbo_cmdc_search_handler.c
*  Author              : Dilip Kumar
*  Creation Date       :
*
*  Description         : Implementation of DBO CMDC handler functions.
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
#include "cmdc_api_pb.h"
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
#include "cdbconfig.h"
#include "cdbcomn.h"


#include "dp_api.h"
#include "dp_db_search.h"
#include "event_db.h"
#include "dbo_cmdc_log.h"
#include "systemitc_common.h"
#include "systemitc_api.h"
#include "dp_db_planner.h"
#include "dbo_plugin_if.h"
#include "dbo_search.h"
#include "dbo_cmdc_task.h"
#include "dbo_cmdc_search.h"
#include "dbo_cmdc_grid_list.h"
#include "dbo_cmdc_db.h"
#include "dbo_cmdc_memdbg.h"
#include "dbo_db_conn_pool.h"

/******************************************************************************
 **************************          TODO          ****************************
 ******************************************************************************
 * 1. There are some inconsistencies while filling inband grid data and
 *    on-demand grid data. E.g. eventName uses CDB_MAX_EVENT_NAME_LENGTH
 *    macro while filling inband grid data, where as on-demand grid uses
 *    DBO_CMDC_MAX_TITLE_LEN macro.
 *
 * 2. We can re-use db insertion code between inband grid, and on-demand grid.
 *    Currently we are inserting the data in 2 different ways.
 *    And also we need to move inband db insertion code to dbo_cmdc_grid_list.c
 *
 */

/*******************************************************************************
 *
 *  Function Name : DBO_CMDC_ProcessCreateSearchRequest
 *  Description   : This function handler will create search request with CMDC by
 *                  making use of provided filter and sort params.
 *
 *  Parameters    : handler_param[IN] - Payload or Parameter of Handler.
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
void DBO_CMDC_ProcessCreateSearchRequest(void   *handler_param)
{
    DBO_SEARCH_STATUS                   dbo_search_status = DBO_SEARCH_STATUS_UNDEF;
    DBO_CMDC_SEARCH_INFO                *cmdc_search_info = NULL;
    DBO_SEARCH_REQ_SESSION              *session_info = NULL;
    DBO_SEARCH_PLUGIN_INFO              *plugin_info = NULL;
    DBO_PLUGIN_PL_CREATE_SEARCH_REQ     *payload = handler_param;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    if(NULL != payload)
    {
        plugin_info = payload->plugin_info;
        cmdc_search_info = &(plugin_info->dbo_plugin_internal.plugin.cmdc_search_info);
        session_info = plugin_info->dbo_plugin_internal.session_info;

        DBO_CMDC_LOG_INFO1(("session_info = 0x%X, plugin_info = 0x%X, session_handle = 0x%X",
                            session_info, plugin_info, (ULONG)session_info->caller_data));

        /* Insert the cached event (from event_table) to GRID table */
        if((GSA_SEARCH_TYPE_GRID_REQUEST == session_info->filter.gs_filter.search_type) &&
           (GSA_SEARCH_SOURCE_SI == (session_info->filter.gs_filter.source & GSA_SEARCH_SOURCE_SI)) &&
           (session_info->filter.gs_filter.grid_query_direction != GRID_QUERY_DIRECTION_REVERSE))
        {
            /*For Reverse query no need to copy events to Grid DB*/
            (void)DBE_CopyEventsToGridDB((ULONG)session_info->caller_data,
                                            &(session_info->filter.gs_filter));
        }

#ifdef ENABLE_CMDC_SUPPORT
        if(DBO_CMDC_PerformCmdcRequest(session_info, plugin_info, cmdc_search_info) == DP_API_STATUS_OK)
        {
            dbo_search_status = DBO_SEARCH_STATUS_IN_PROGRESS;
        }
        else
        {
            dbo_search_status = DBO_SEARCH_STATUS_FAILED;
        }
#endif  /* ENABLE_CMDC_SUPPORT */

        session_info->search_status_info.status = dbo_search_status;
        session_info->search_status_info.info.success.total_num_results = 0U;
        plugin_info->dbo_plugin_internal.search_status = dbo_search_status;
        DBO_SearchPluginAsyncNotifyCallback(DBO_SEARCH_PLUGIN_ASYNC_EVENT_SEARCH_STATUS,
                                            plugin_info);
    }

    DBO_CMDC_LOG_FN_EXIT(0);
    return;
}


/*******************************************************************************
 *
 *  Function Name : DBO_CMDC_ProcessDestroySearchRequest
 *  Description   : This function handler will destroy search request and release
 *                  internal resources.
 *
 *  Parameters    : handler_param[IN] - Payload or Parameter of Handler.
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
void DBO_CMDC_ProcessDestroySearchRequest(void  *handler_param)
{
    int                                 sqlite_status = SQLITE_ERROR;
    char                                query_string[DBO_CMDC_QUERY_SIZE] = {0};
    char                                *err_msg = NULL;
    uint32_t                            indx = 0U;
    sqlite3_stmt                        *delete_stmt_hndl = NULL;
    SYSTEM_STATUS                       int_status = DP_API_STATUS_NOT_OK;
    DBO_CMDC_SEARCH_INFO                *search_info = NULL;
    DBO_CMDC_CACHE_BLOCK                *cache_block = NULL;
    DBO_SEARCH_REQ_SESSION              *session_info = NULL;
    DBO_SEARCH_PLUGIN_INTERNAL          *plugin_int_info = NULL;
    DBO_PLUGIN_PL_DESTROY_SEARCH_REQ    *payload = handler_param;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    if(NULL != payload)
    {
        plugin_int_info = &(payload->plugin_info->dbo_plugin_internal);
        session_info = plugin_int_info->session_info;
        search_info = &(plugin_int_info->plugin.cmdc_search_info);
        cache_block = search_info->cache_block;

        if(GSA_SEARCH_TYPE_GRID_REQUEST == session_info->filter.gs_filter.search_type)
        {
            if(NULL != plugin_int_info->db_context)
            {
                DBO_CMDC_DELETE_RECORDS(query_string,
                        DP_DB_GRID_LIST_TABLE, (ULONG)session_info->caller_data);

                sqlite_status = sqlite3_exec((sqlite3 *)plugin_int_info->db_context,
                                             query_string,
                                             NULL,
                                             NULL,
                                             NULL);
                if(SQLITE_OK != sqlite_status)
                {
                    err_msg = (char *)sqlite3_errmsg((sqlite3*)plugin_int_info->db_context);
                    DBO_CMDC_LOG_ERROR(("sqlite3_exec failed, sqlite_status = %d, "
                                        "err_msg = %s", sqlite_status, err_msg));
                }
            }
        }
        else
        {
            /* Deleting the records from 0x00000000 to 0x0FFFFFFF */
            if (DP_API_STATUS_OK != DBO_DeletePluginRecords((void *)session_info->db_connmgr_hndl,
                                DBO_PLUGIN_TYPE_CMDC,
                                DB_SEARCH_ROW_INDEX(DBO_PLUGIN_TYPE_CMDC, 0),
                                DB_SEARCH_ROW_INDEX(DBO_PLUGIN_TYPE_CMDC, PLUGIN_MAX_RESULTS)))
            {
                    DBO_CMDC_LOG_ERROR(("DBO_DeletePluginRecords failed"));
            }
        }

        while(indx < DBO_CMDC_MAX_NUM_OF_CACHE_BLOCKS)
        {
            if(cache_block->attribute & DBO_PLUGIN_CACHE_ATTRIB_ALLOCATED)
            {
#ifdef ENABLE_CMDC_SUPPORT
                if(SYSTEMSTRING_NULL_HANDLE != cache_block->start_indx_locator)
                {
                    SYSTEMSTRING_Destroy(cache_block->start_indx_locator);
                    cache_block->start_indx_locator = SYSTEMSTRING_NULL_HANDLE;
                }

                if(SYSTEMSTRING_NULL_HANDLE != cache_block->end_indx_locator)
                {
                    SYSTEMSTRING_Destroy(cache_block->end_indx_locator);
                    cache_block->end_indx_locator = SYSTEMSTRING_NULL_HANDLE;
                }
#endif
            }
            cache_block->attribute = DBO_PLUGIN_CACHE_ATTRIB_FREE;

            ++indx;
            ++cache_block;
        }

#ifdef ENABLE_CMDC_SUPPORT
        (void)DBO_CMDC_DestroyCmdcRequest(search_info);
#endif

        plugin_int_info->search_status = DBO_SEARCH_STATUS_LAST;
        plugin_int_info->retrieval_status = DBO_SEARCH_RETRIEVAL_STATUS_UNDEF;
        plugin_int_info->destroy_status = DBO_SEARCH_DESTROY_STATUS_SUCCESS;

        DBO_SearchPluginAsyncNotifyCallback(DBO_SEARCH_PLUGIN_ASYNC_EVENT_DESTROY_STATUS,
                                            payload->plugin_info);
    }

    DBO_CMDC_LOG_FN_EXIT(0);
    return;
}

#ifndef ENABLE_CMDC_SUPPORT
/*******************************************************************************
 *
 *  Function Name : DBO_CMDC_ProcessPerformSearchRequest
 *  Description   : This function handler will perform search request with CMDC by
 *                  making use of provided retrieval parameters.
 *
 *  Parameters    : handler_param[IN] - Payload or Parameter of Handler.
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
void DBO_CMDC_ProcessPerformSearchRequest(void  *handler_param)
{
    DBO_SEARCH_PLUGIN_INTERNAL          *plugin_int_info = NULL;
    DBO_PLUGIN_PL_PERFORM_SEARCH_REQ    *payload = handler_param;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    if(NULL != payload)
    {
        DBO_CMDC_LOG_INFO1(("For non-connected boxes, this functionality is not required. Returning error."));

        plugin_int_info = &(payload->plugin_info->dbo_plugin_internal);

        plugin_int_info->retrieval_status = DBO_SEARCH_RETRIEVAL_STATUS_FAILED;
        plugin_int_info->retrieved_count = 0U;

        DBO_SearchPluginAsyncNotifyCallback(DBO_SEARCH_PLUGIN_ASYNC_EVENT_RETRIEVAL_STATUS,
                                            payload->plugin_info);
    }

    DBO_CMDC_LOG_FN_EXIT(0);
    return;
}
#endif

