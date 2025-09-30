/*******************************************************************************
 *           Copyright (c) 2010       : NDS - News Digital Systems             *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 ******************************************************************************/
/*! \file dbo_search.c
 *  \brief On Demand Database Manager module.
 *
 *  Interfaces to the Database ON-DEMAND Manager Module to cater ondemand metadata
 *  requests.
 *  \author Nagarjuna Emani
 *  \see dbo_search.h, gs_common.h, gsa_common.h
 *
 */
/**
 * includes
 */
#include "type.h"
#include "system_common.h"
#include "ucos.h"
#include "sqlite3.h"
#include "xtvtypes.h"


/* API40 Includes */
#include "apitype.h"
#include "memcfg.h"
#include "locator.h"
#include "gsa.h"
#include "gs_common.h"
#include "diag_log.h"
#include "content_util.h"

/* Data provider Includes */
#include "dp_api.h"
#include "systemitc_common.h"
#include "systemitc_api.h"
#include "dp_db_planner.h"
#include "dbo_plugin_if.h"
#include "dbo_search.h"
#include "dbo_task.h"
#include "dbo_log.h"
#include "dbo_search_handler.h"


/*******************************************************************************
 *
 *  Function Name : DBO_CreateSearchRequest
 *  Description   : This function posts create search request event to DBO Task.
 *  Parameters    : [in]session_info - session containing all search related
 *                  parameters. Please note that this parameter also acts as
 *                  unique session handle. So it is the responsibility of the
 *                  caller to provide unique session_info for each search request.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if create search request event succesfully
 *                  posted to DBO Task.
 *                  DP_API_STATUS_NOT_OK - if failed to post create search request
 *                  event to DBO Task.
 *                  DP_API_STATUS_INVALID_PARAMETER - when session_info passed as
 *                  NULL.
 *
 ******************************************************************************/
SYSTEM_STATUS DBO_CreateSearchRequest(DBO_SEARCH_REQ_SESSION    *session_info)
{
    SYSTEM_STATUS               ret_status = DP_API_STATUS_NOT_OK;
    SYSTEM_STATUS               itc_status = SYSTEMITC_NOT_OK;
    DBO_PL_CREATE_SEARCH_REQ    payload = {0};

    DBO_DECLARE_FUNCTION(__FUNCTION__);
    DBO_LOG_FN_ENTRY();

    DBO_LOG_PARAMS(("session_info = 0x%X", session_info));

    if(NULL != session_info)
    {
        payload.session_info = session_info;

        itc_status = SYSTEMITC_API_PostEvent(&f_dbo_queue_handle,
#ifdef ENABLE_LP64_SUPPORT
                                             (uintptr_t)DBO_ProcessCreateSearchRequest,
#else
                                             (uint32_t)DBO_ProcessCreateSearchRequest,
#endif
                                             (void *)&payload,
                                             sizeof(DBO_PL_CREATE_SEARCH_REQ));
        if(SYSTEMITC_OK == itc_status)
        {
            ret_status = DP_API_STATUS_OK;
            DBO_LOG_INFO1(("create search request event posted, "
                           "session_info = 0x%X", session_info));
        }
        else
        {
            DBO_LOG_FATAL(("create search request event posting failed, "
                           "session_info = 0x%X, itc_status = 0x%X",
                           session_info, itc_status));
        }
    }
    else
    {
        ret_status = DP_API_STATUS_INVALID_PARAMETER;
        DBO_LOG_ERROR(("session_info is passed as NULL"));
    }

    DBO_LOG_FN_EXIT(ret_status);
    return ret_status;
}

/*******************************************************************************
 *
 *  Function Name : DBO_StopSearchRequest
 *  Description   : This function posts create search request event to DBO Task.
 *  Parameters    : [in]session_info - session containing all search related
 *                  parameters. Please note that this parameter also acts as
 *                  unique session handle. So it is the responsibility of the
 *                  caller to provide unique session_info for each search request.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if create search request event succesfully
 *                  posted to DBO Task.
 *                  DP_API_STATUS_NOT_OK - if failed to post create search request
 *                  event to DBO Task.
 *                  DP_API_STATUS_INVALID_PARAMETER - when session_info passed as
 *                  NULL.
 *
 ******************************************************************************/
SYSTEM_STATUS DBO_StopSearchRequest(DBO_SEARCH_REQ_SESSION    *session_info)
{
    SYSTEM_STATUS               ret_status = DP_API_STATUS_NOT_OK;
    SYSTEM_STATUS               itc_status = SYSTEMITC_NOT_OK;
    DBO_PL_STOP_SEARCH_REQ      payload = {0};

    DBO_DECLARE_FUNCTION(__FUNCTION__);
    DBO_LOG_FN_ENTRY();

    DBO_LOG_PARAMS(("session_info = 0x%X", session_info));

    if(NULL != session_info)
    {
        /* Stop is applied for Autocomplete only as it can be restarted. */
        if(SEARCH_TYPE_AUTOCOMPLETE == session_info->search_type)
        {
            payload.session_info = session_info;

            itc_status = SYSTEMITC_API_PostEvent(&f_dbo_queue_handle,
#ifdef ENABLE_LP64_SUPPORT
                                                 (uintptr_t)DBO_ProcessStopSearchRequest,
#else
                                                 (uint32_t)DBO_ProcessStopSearchRequest,
#endif
                                                 (void *)&payload,
                                                 sizeof(DBO_PL_STOP_SEARCH_REQ));
            if(SYSTEMITC_OK == itc_status)
            {
                ret_status = DP_API_STATUS_OK;
                DBO_LOG_INFO1(("stop search request event posted, "
                               "session_info = 0x%X", session_info));
            }
            else
            {
                DBO_LOG_FATAL(("stop search request event posting failed, "
                               "session_info = 0x%X, itc_status = 0x%X",
                               session_info, itc_status));
            }
        }
        else
        {
            ret_status = DP_API_STATUS_NOT_SUPPORTED;
        }
    }
    else
    {
        ret_status = DP_API_STATUS_INVALID_PARAMETER;
        DBO_LOG_ERROR(("session_info is passed as NULL"));
    }

    DBO_LOG_FN_EXIT(ret_status);
    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name : DBO_PerformSearchRequest
 *  Description   : This function posts perform search request event to DBO Task.
 *  Parameters    : [in]session_info - session containing all search related
 *                  parameters. It is the responsibility of the caller to provide
 *                  valid session_info for which DBO_CreateSearchRequest() called
 *                  and ODMgr replied with valid total search results in
 *                  DBO_SEARCH_ASYNC_EVENT_SEARCH_STATUS asynchronous event.
 *                  [in]start_index - index from which results should be retrieved.
 *                  [in]count - number of results needed from start_index.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if perform search request event succesfully
 *                  posted to DBO Task.
 *                  DP_API_STATUS_NOT_OK - if failed to post perform search request
 *                  event to DBO Task.
 *                  DP_API_STATUS_INVALID_PARAMETER - in either of the following
 *                      session_info passed as NULL.
 *                      count passed as 0.
 *
 ******************************************************************************/
SYSTEM_STATUS DBO_PerformSearchRequest(DBO_SEARCH_REQ_SESSION   *session_info,
                                       ULONG                    start_index,
                                       ULONG                    count
                                       )
{
    SYSTEM_STATUS               ret_status = DP_API_STATUS_NOT_OK;
    SYSTEM_STATUS               itc_status = SYSTEMITC_NOT_OK;
    DBO_PL_PERFORM_SEARCH_REQ   payload = {0};

    DBO_DECLARE_FUNCTION(__FUNCTION__);
    DBO_LOG_FN_ENTRY();

    DBO_LOG_PARAMS(("session_info = 0x%X, start_index = %d, count = %d",
                    session_info, start_index, count));

    if((NULL != session_info) &&
       (0U != count))
    {
        payload.session_info = session_info;
        payload.start_index = start_index;
        payload.count = count;

        itc_status = SYSTEMITC_API_PostEvent(&f_dbo_queue_handle,
#ifdef ENABLE_LP64_SUPPORT
                                             (uintptr_t)DBO_ProcessPerformSearchRequest,
#else
                                             (uint32_t)DBO_ProcessPerformSearchRequest,
#endif
                                             (void *)&payload,
                                             sizeof(DBO_PL_PERFORM_SEARCH_REQ));
        if(SYSTEMITC_OK == itc_status)
        {
            ret_status = DP_API_STATUS_OK;
            DBO_LOG_INFO1(("perform search request event posted, "
                           "session_info = 0x%X, start_index = %d, count = %d",
                           session_info, start_index, count));
        }
        else
        {
            DBO_LOG_FATAL(("perform search request event posting failed, "
                           "session_info = 0x%X, start_index = %d, count = %d, ",
                           session_info, start_index, count));
        }
    }
    else
    {
        ret_status = DP_API_STATUS_INVALID_PARAMETER;
        DBO_LOG_ERROR(("Invalid parameters passed, "
                       "session_info = 0x%X, count = %d",
                       session_info, count));
    }

    DBO_LOG_FN_EXIT(ret_status);
    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name : DBO_DestroySearchRequest
 *  Description   : This function posts destroy search request event to DBO Task.
 *  Parameters    : [in]session_info - session containing all search related
 *                  parameters. It is the responsibility of the caller to provide
 *                  valid session_info for destroying, ODMgr doesn't have any
 *                  mechanism to check the validity of the session_info. Please
 *                  note that caller should re-use the session_info only after
 *                  receiving succesful DBO_SEARCH_ASYNC_EVENT_DESTROY_STATUS
 *                  asynchronous event from ODMgr.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if destroy search request event succesfully
 *                  posted to DBO Task.
 *                  DP_API_STATUS_NOT_OK - if failed to post destroy search request
 *                  event to DBO Task.
 *                  DP_API_STATUS_INVALID_PARAMETER - when session_info passed as
 *                  NULL.
 *
 ******************************************************************************/
SYSTEM_STATUS DBO_DestroySearchRequest(DBO_SEARCH_REQ_SESSION   *session_info)
{
    SYSTEM_STATUS               ret_status = DP_API_STATUS_NOT_OK;
    SYSTEM_STATUS               itc_status = SYSTEMITC_NOT_OK;
    DBO_PL_DESTROY_SEARCH_REQ   payload = {0};

    DBO_DECLARE_FUNCTION(__FUNCTION__);
    DBO_LOG_FN_ENTRY();

    DBO_LOG_PARAMS(("session_info = 0x%X", session_info));

    if(NULL != session_info)
    {
        payload.session_info = session_info;

        itc_status = SYSTEMITC_API_PostEvent(&f_dbo_queue_handle,
#ifdef ENABLE_LP64_SUPPORT
                                             (uintptr_t)DBO_ProcessDestroySearchRequest,
#else
                                             (uint32_t)DBO_ProcessDestroySearchRequest,
#endif
                                             (void *)&payload,
                                             sizeof(DBO_PL_DESTROY_SEARCH_REQ));
        if(SYSTEMITC_OK == itc_status)
        {
            ret_status = DP_API_STATUS_OK;
            DBO_LOG_INFO1(("destroy search request event posted, "
                           "session_info = 0x%X", session_info));
        }
        else
        {
            DBO_LOG_FATAL(("destroy search request event posting failed, "
                           "session_info = 0x%X, itc_status = 0x%X",
                           session_info, itc_status));
        }
    }
    else
    {
        ret_status = DP_API_STATUS_INVALID_PARAMETER;
        DBO_LOG_ERROR(("session_info is passed as NULL"));
    }

    DBO_LOG_FN_EXIT(ret_status);
    return ret_status;
}

/*******************************************************************************
 *
 *  Function Name : DBO_GetAggregationPluginCount
 *  Description   : This util function counts the number of plugins involved in search query
 *  Parameters    : [in]session_info - session containing all search related
 *                  parameters. It is the responsibility of the caller to provide
 *                  valid session_info for getting proper info, ODMgr doesn't have any
 *                  mechanism to check the validity of the session_info.
 *  Changes       :
 *  Returns       :plug_in_count - involved in search request
 *
 ******************************************************************************/
ULONG DBO_GetAggregationPluginCount(DBO_SEARCH_REQ_SESSION *session_info)
{
    USHORT plug_in_count = 0;
    USHORT indx = 0;
    DBO_SEARCH_PLUGIN_INFO *plugin_info = NULL;

    plugin_info = &(session_info->plugin_info[0]);

    while ((indx < GSA_MAX_NUM_OF_PLUGINS) &&
          IS_PLUGIN_TYPE_VALID(plugin_info->plugin_type))
    {
        /* Plugin count is incremented only in case of one or more results added to the search table by that plugin */
        if (0 < plugin_info->dbo_plugin_internal.retrieved_count)
        {
            ++plug_in_count;
        }
        ++indx;
        plugin_info++;
    }
    return plug_in_count;
}

