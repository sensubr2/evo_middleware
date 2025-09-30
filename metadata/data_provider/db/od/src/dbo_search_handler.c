/*******************************************************************************
 *           Copyright (c) 2010       : NDS - News Digital Systems             *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 ******************************************************************************/
/*! \file dbo_search_handler.c
 *  \brief On Demand Database Manager module.
 *
 *  Handlers for the interfaces exposed from Database ON-DEMAND Manager Module
 *  that caters ondemand metadata requests.
 *  \author Nagarjuna Emani
 *  \see dbo_search.c, dbo_search.h, gs_common.h, gsa_common.h
 *
 */
/**
 * include files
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

#include "dp_api.h"
#include "dbo_log.h"
#include "systemitc_common.h"
#include "systemitc_api.h"
#include "event_db.h"
#include "dp_db_planner.h"
#include "dbo_plugin_if.h"
#include "dbo_search.h"
#include "dbo_task.h"
#include "dbo_plugin_mgr.h"
#include "dbo_search_handler.h"

static BOOLEAN isSearchRequiredOnPlugin(DBO_SEARCH_REQ_SESSION *req_session_info);

static BOOLEAN isLocalOriginFilterSet(_in_ CONTENT_ORIGIN_FILTER *origin_filter);

/*******************************************************************************
 *
 *  Function Name : DBO_ProcessCreateSearchRequest
 *  Description   : This function is handler for DBO_CreateSearchRequest()
 *                  and this initiates the create search requests to Plugins
 *                  through PluginMgr. If search request is initiated to atleast
 *                  to one plugin, search status will be notified as IN_PROGRESS
 *                  to Client of ODMgr. If failed to initiate request to all
 *                  plugins search status will be notified as FAILED. Client to
 *                  ODMgr is always notified using asynchronous callback, where
 *                  event is passed as DBO_SEARCH_ASYNC_EVENT_SEARCH_STATUS.
 *  Parameters    : [in]handler_param - payload to create search request.
 *                  Refer DBO_PL_CREATE_SEARCH_REQ structure.
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
void DBO_ProcessCreateSearchRequest(void    *handler_param)
{
    SYSTEM_STATUS               int_status = DP_API_STATUS_NOT_OK;
    DBO_SEARCH_STATUS           search_status = DBO_SEARCH_STATUS_UNDEF;
    DBO_SEARCH_REQ_SESSION      *req_session_info = NULL;
    DBO_PL_CREATE_SEARCH_REQ    *payload = handler_param;

    DBO_DECLARE_FUNCTION(__FUNCTION__);
    DBO_LOG_FN_ENTRY();

    if(NULL != payload)
    {
        req_session_info = payload->session_info;

        /* Initializing the is_data_from_main_db flag */
        req_session_info->plugin_info[0].dbo_plugin_internal.is_data_from_main_db = FALSE;

        if (FALSE == isSearchRequiredOnPlugin(req_session_info))
        {
            search_status = DBO_SEARCH_STATUS_SUCCESS;
            DBO_LOG_INFO1(("Search request is completed, session_info = 0x%X",
                            req_session_info));
        }
        else
        {
            if(SEARCH_TYPE_GLOBALSEARCH == req_session_info->search_type)
            {
                int_status = DBO_InitiateCreateSearchRequestToPlugins(req_session_info);
            }
            else
            {
                int_status = DBO_InitiateStartAutocompleteRequestToPlugins(req_session_info);
            }

            if(DP_API_STATUS_OK == int_status)
            {
                search_status = DBO_SEARCH_STATUS_IN_PROGRESS;
                DBO_LOG_INFO1(("Search request is initiated to atleast one plugin"
                               "session_info = 0x%X", req_session_info));
            }
            else
            {
                search_status = DBO_SEARCH_STATUS_FAILED;
                DBO_LOG_WARN(("Unable to initiate search request,"
                              "session_info = 0x%X", req_session_info));
            }
        }
        DBO_LOG_INFO1(("Notifying client, search_status = %d, session_info = 0x%X",
                        search_status, req_session_info));

        req_session_info->search_status_info.status = search_status;
        req_session_info->async_callback(req_session_info,
                                     DBO_SEARCH_ASYNC_EVENT_SEARCH_STATUS);
    }
    DBO_LOG_FN_EXIT(0);
    return;
}

/*******************************************************************************
 *
 *  Function Name : DBO_ProcessStopSearchRequest
 *  Description   : This function is handler for DBO_StopSearchRequest()
 *                  and this initiates the create search requests to Plugins
 *                  through PluginMgr. If search request is initiated to atleast
 *                  to one plugin, search status will be notified as IN_PROGRESS
 *                  to Client of ODMgr. If failed to initiate request to all
 *                  plugins search status will be notified as FAILED. Client to
 *                  ODMgr is always notified using asynchronous callback, where
 *                  event is passed as DBO_SEARCH_ASYNC_EVENT_SEARCH_STATUS.
 *  Parameters    : [in]handler_param - payload to create search request.
 *                  Refer DBO_PL_CREATE_SEARCH_REQ structure.
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
void DBO_ProcessStopSearchRequest(void    *handler_param)
{
    SYSTEM_STATUS               int_status = DP_API_STATUS_NOT_OK;
    DBO_PL_STOP_SEARCH_REQ      *payload = handler_param;

    DBO_DECLARE_FUNCTION(__FUNCTION__);
    DBO_LOG_FN_ENTRY();

    if(NULL != payload)
    {
        int_status = DBO_InitiateStopAutocompleteRequestToPlugins(payload->session_info);
        if(DP_API_STATUS_OK == int_status)
        {
            DBO_LOG_INFO1(("Stop Search request is initiated to atleast one plugin"));
        }
        else
        {
            DBO_LOG_WARN(("Unable to initiate stop search request,"));
        }
    }

    DBO_LOG_FN_EXIT(0);
    return;
}

/*******************************************************************************
 *
 *  Function Name : DBO_ProcessPerformSearchRequest
 *  Description   : This function is handler for DBO_PerformSearchRequest()
 *                  and this initiates the perform search requests to Plugins
 *                  through PluginMgr. If failed to initiate perform request to
 *                  all plugins retrieval status will be notified as FAILED.
 *                  Client to ODMgr is always notified using asynchronous callback,
 *                  where event is passed as DBO_SEARCH_ASYNC_EVENT_RETRIEVAL_STATUS.
 *  Parameters    : [in]handler_param - payload to perform search request.
 *                  Refer DBO_PL_PERFORM_SEARCH_REQ structure.
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
void DBO_ProcessPerformSearchRequest(void   *handler_param)
{
    ULONG                       count = 0U;
    ULONG                       start_index = 0U;
    BOOLEAN                     notify_client = TRUE;
    SYSTEM_STATUS               int_status = DP_API_STATUS_NOT_OK;
    DBO_SEARCH_REQ_SESSION      *session_info = NULL;
    DBO_SEARCH_RETRIEVAL_INFO   *retrieval_info = NULL;
    DBO_PL_PERFORM_SEARCH_REQ   *payload = handler_param;

    DBO_DECLARE_FUNCTION(__FUNCTION__);
    DBO_LOG_FN_ENTRY();

    if(NULL != payload)
    {
        count = payload->count;
        start_index = payload->start_index;
        session_info = payload->session_info;
        retrieval_info = &(session_info->retrieval_info);

        /* allow perform only if search is success */
        if(DBO_SEARCH_STATUS_SUCCESS == session_info->search_status_info.status)
        {
            if(0U < session_info->search_status_info.info.success.total_num_results)
            {
                int_status = DBO_InitiatePerformSearchRequestToPlugins(session_info,
                                                                       start_index,
                                                                       count);
                if(DP_API_STATUS_OK == int_status)
                {
                    notify_client = FALSE;
                }
                else
                {
                    retrieval_info->retrieval_status = DBO_SEARCH_RETRIEVAL_STATUS_FAILED;
                    retrieval_info->info.success.retrieved_count = 0U;
                    DBO_LOG_WARN(("Unable to initiate perform search request,"
                                  "session_info = 0x%X", session_info));
                }
            }
            else
            {
                retrieval_info->retrieval_status = DBO_SEARCH_RETRIEVAL_STATUS_SUCCESS;
                retrieval_info->info.success.retrieved_count = 0U;
            }
        }
        else
        {
            retrieval_info->retrieval_status = DBO_SEARCH_RETRIEVAL_STATUS_FAILED;
            retrieval_info->info.success.retrieved_count = 0U;

            DBO_LOG_WARN(("Perform search request is not allowed in this state"
                          "search_status = %d, total_num_results = %d",
                          session_info->search_status_info.status,
                          session_info->search_status_info.info.success.total_num_results));
        }

        if(TRUE == notify_client)
        {
            retrieval_info->start_index = start_index;
            retrieval_info->requested_count = count;

            DBO_LOG_INFO1(("Notifying perform search to client, session_info = 0x%X, "
                           "start_index = %d, count = %d, status = 0x%X",
                           session_info, start_index, count,
                           retrieval_info->retrieval_status));

            session_info->async_callback(session_info,
                                         DBO_SEARCH_ASYNC_EVENT_RETRIEVAL_STATUS);
        }
    }

    DBO_LOG_FN_EXIT(0);
    return;
}


/*******************************************************************************
 *
 *  Function Name : DBO_ProcessDestroySearchRequest
 *  Description   : This function is handler for DBO_DestroySearchRequest()
 *                  and this initiates the destroy search requests to Plugins
 *                  through PluginMgr. If failed to initiate destroy request to
 *                  atleast one plugin, destroy status will be notified as FAILED.
 *                  Client to ODMgr is always notified using asynchronous callback,
 *                  where event is passed as DBO_SEARCH_ASYNC_EVENT_DESTROY_STATUS.
 *  Parameters    : [in]handler_param - payload to destroy search request.
 *                  Refer DBO_PL_DESTROY_SEARCH_REQ structure.
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
void DBO_ProcessDestroySearchRequest(void   *handler_param)
{
    SYSTEM_STATUS               int_status = DP_API_STATUS_NOT_OK;
    DBO_SEARCH_REQ_SESSION      *session_info = NULL;
    DBO_PL_DESTROY_SEARCH_REQ   *payload = handler_param;

    DBO_DECLARE_FUNCTION(__FUNCTION__);
    DBO_LOG_FN_ENTRY();

    if(NULL != payload)
    {
        session_info = payload->session_info;

        if(SEARCH_TYPE_GLOBALSEARCH == session_info->search_type)
        {
            int_status = DBO_InitiateDestroySearchRequestToPlugins(session_info);
        }
        else
        {
            int_status = DBO_InitiateDestroyAutocompleteRequestToPlugins(session_info);
        }

        if(DP_API_STATUS_OK != int_status)
        {
            DBO_LOG_ERROR(("Notifying destroy search as failed to client, "
                           "session_info = 0x%X", session_info));

            session_info->destroy_status = DBO_SEARCH_DESTROY_STATUS_FAILED;
            session_info->async_callback(session_info,
                                         DBO_SEARCH_ASYNC_EVENT_DESTROY_STATUS);
        }
        else
        {
            DBO_LOG_INFO1(("Destroy request is initiated to all plugins"
                           "session_info = 0x%X", session_info));
        }
    }

    DBO_LOG_FN_EXIT(0);
    return;
}


/*******************************************************************************
 *
 *  Function Name : DBO_ProcessSearchPluginAsyncNotification
 *  Description   : This is the handler for DBO_SearchPluginAsyncNotifyCallback().
 *                  All the asynchrnous events related to search are processed
 *                  in this callback. After processing the respective events
 *                  Client to ODMgr is always notified using asynchronous callback,
 *                  where event passed depends on the event notified by Plugin.
 *  Parameters    : [in]handler_param - payload to plugin async notification.
 *                  Refer DBO_PL_SEARCH_PLUGIN_ASYNC_NOTIFY structure.
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
void DBO_ProcessSearchPluginAsyncNotification(void  *handler_param)
{
    DBO_PL_SEARCH_PLUGIN_ASYNC_NOTIFY   *payload = handler_param;

    DBO_DECLARE_FUNCTION(__FUNCTION__);
    DBO_LOG_FN_ENTRY();

    if(NULL != payload)
    {
        switch(payload->event)
        {
            case DBO_SEARCH_PLUGIN_ASYNC_EVENT_SEARCH_STATUS:
            {
                DBO_ProcessCreateSearchResponseFromPlugins(payload->plugin_info);
                break;
            }

            case DBO_SEARCH_PLUGIN_ASYNC_EVENT_STOP_STATUS:
            {
                DBO_ProcessStopAutocompleteResponseFromPlugins(payload->plugin_info);
                break;
            }

            case DBO_SEARCH_PLUGIN_ASYNC_EVENT_RETRIEVAL_STATUS:
            {
                DBO_ProcessPerformSearchResponseFromPlugins(payload->plugin_info);
                break;
            }

            case DBO_SEARCH_PLUGIN_ASYNC_EVENT_DESTROY_STATUS:
            {
                DBO_ProcessDestroySearchResponseFromPlugins(payload->plugin_info);
                break;
            }

            default:
            {
                DBO_LOG_FATAL(("Plugin responded with invalid async event, "
                               "event = %d, plugin_type = %d",
                               payload->event,
                               payload->plugin_info->plugin_type));
                break;
            }
        }
    }

    DBO_LOG_FN_EXIT(0);
    return;
}

/*******************************************************************************
 *
 *  Function Name : DBO_IsLocalOriginFilterTypeSetForSourceSI
 *  Description   : This method checks whether the ORIGIN_TYPE_LOCAL set
 *                      or not for GSA_SEARCH_SOURCE_SI
 *  Parameters    : [in]origin_filter_list -Origin filter
 *  Changes       :
 *  Returns       : BOOLEAN : -is_origin_local
 *
 ******************************************************************************/
BOOLEAN DBO_IsLocalOriginFilterTypeSetForSourceSI(
    _in_ CONTENT_ORIGIN_FILTER_LIST *origin_filter_list)
{
    USHORT      origin_filter_count = 0U;
    BOOLEAN     is_origin_local = FALSE;

    DBO_DECLARE_FUNCTION(__FUNCTION__);
    DBO_LOG_FN_ENTRY();

    if (origin_filter_list != NULL)
    {
        for(origin_filter_count = 0;
            origin_filter_count < origin_filter_list->num_of_items;
            origin_filter_count++)
        {
            if (origin_filter_list->origin_filter[origin_filter_count].source
                == GSA_SEARCH_SOURCE_SI)
            {
                is_origin_local =
                    isLocalOriginFilterSet(&origin_filter_list->origin_filter[origin_filter_count]);
            }
        }
    }
    DBO_LOG_FN_EXIT(is_origin_local);
    return is_origin_local;
}

static BOOLEAN isLocalOriginFilterSet(_in_ CONTENT_ORIGIN_FILTER *origin_filter)
{
    USHORT   origin_count = 0U;
    BOOLEAN  is_origin_local = FALSE;

    if (origin_filter != NULL)
    {
        for(origin_count = 0;
            origin_count < origin_filter->num_of_origins;
            origin_count++)
        {
            if (origin_filter->origin[origin_count]
                == ORIGIN_TYPE_LOCAL)
            {
                is_origin_local = TRUE;
                break;
            }
        }
    }
    return is_origin_local;
}

static BOOLEAN isSearchRequiredOnPlugin(DBO_SEARCH_REQ_SESSION *req_session_info)
{
    DBO_SEARCH_PLUGIN_INFO  *plugin_info = NULL;
    BOOLEAN                 is_data_available = FALSE;
    USHORT                  no_of_events = 0U;
    BOOLEAN                 is_origin_local = FALSE;

    DBO_DECLARE_FUNCTION(__FUNCTION__);
    DBO_LOG_FN_ENTRY();

	if (SEARCH_TYPE_GLOBALSEARCH == req_session_info->search_type)
	{
    is_origin_local =
        DBO_IsLocalOriginFilterTypeSetForSourceSI(&req_session_info->filter.gs_filter.origin_filter_list);
	}

    if ((SEARCH_TYPE_GLOBALSEARCH == req_session_info->search_type) &&
        ((GSA_SEARCH_TYPE_GRID_REQUEST == req_session_info->filter.gs_filter.search_type) ||
        ((GSA_SEARCH_TYPE_NORMAL_SEARCH == req_session_info->filter.gs_filter.search_type) &&
        (TRUE == is_origin_local)))&&
        (GSA_SEARCH_SOURCE_SI == (req_session_info->filter.gs_filter.source & GSA_SEARCH_SOURCE_SI)))
    {
        plugin_info = &(req_session_info->plugin_info[0]);
        plugin_info->dbo_plugin_internal.session_info = req_session_info;

        /* Go for DB check only if it is not done already */
        if (!req_session_info->filter.gs_filter.od_request_mask)
        {
            is_data_available = DBE_IsDataAvailableInCache(
                                        &req_session_info->filter.gs_filter, &no_of_events);
            if (TRUE == is_data_available)
            {
                plugin_info->dbo_plugin_internal.is_data_from_main_db = TRUE;

                /* This condition has to be re-verify for the IP service case when the
                         data partially available */
                if ((GSA_SEARCH_TYPE_NORMAL_SEARCH
                        == req_session_info->filter.gs_filter.search_type) &&
                    (TRUE == is_origin_local))
                {
                    if((0U != req_session_info->filter.gs_filter.max_events) &&
                       (no_of_events > req_session_info->filter.gs_filter.max_events)
                      )
                    {
                        no_of_events = req_session_info->filter.gs_filter.max_events;
                    }

                    req_session_info->search_status_info.info.success.total_num_results = no_of_events;
                }
            }
        }
    }

    DBO_LOG_FN_EXIT(is_data_available);
    return (is_data_available == FALSE) ? TRUE: FALSE;
}

