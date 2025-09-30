/*******************************************************************************
 *           Copyright (c) 2014       : CISCO Systems                          *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in CISCO Systems.                  *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 ******************************************************************************/
/*! \file dbo_plugin_mgr.c
 *  \brief On Demand Database Manager module.
 *
 *  Plugin manager which handles PVR, CMDC Plugins. Responsible for invoking
 *  search related plugin specific routines.
 *
 *  \author Nagarjuna Emani
 *  \see dbo_search.c, dbo_search.h, gs_common.h, gsa_common.h
 *
 *
 */
/**
 *includes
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
#include "event_db.h"
#include "dp_db_search.h"
#include "dp_internal.h"
#include "dbo_log.h"
#include "systemitc_common.h"
#include "systemitc_api.h"
#include "dp_db_planner.h"
#include "dbo_plugin_if.h"
#include "dbo_search.h"
#include "dbo_task.h"
#include "dbo_search_handler.h"
#include "dbo_plugin_mgr.h"
#include "ppvr_if.h"
#include "dbo_cmdc_if.h"
#include "dbo_db_conn_pool.h"
#ifdef ENABLE_NPVR_SUPPORT
#include "dbo_pps_if.h"
#endif
#ifdef FEATURE_GSA_PURCHASE_HISTORY
#include "dbo_hep_if.h"
#endif

/**
 * extern variables
 */
/**
 * static variables
 */
static DBO_PLUGIN_CLASS f_dbo_registered_plugins[DBO_PLUGIN_TYPE_LAST - 1];


/**
 * local defines
 */
#define GET_CLASS_INFO_FROM_PLUGIN_TYPE(type)   (\
                        &(f_dbo_registered_plugins[type - 1]) \
                        )


/**
 * static function prototypes
 */
static void FindCreateSearchCumulativeStatus(
                                        DBO_SEARCH_PLUGIN_INFO  *plugin_info,
                                        DBO_SEARCH_STATUS       *search_status,
                                        ULONG                   *total_results
                                        );

static void FindPerformSearchCumulativeStatus(
                                        DBO_SEARCH_PLUGIN_INFO  *plugin_info,
                                        DBO_SEARCH_RETRIEVAL_STATUS *retrieval_status,
                                        ULONG *total_retrieved_count
                                        );

static void FindStopSearchCumulativeStatus(
                                    DBO_SEARCH_PLUGIN_INFO      *plugin_info,
                                    DBO_SEARCH_STOP_STATUS      *stop_status
                                    );

static void FindDestroySearchCumulativeStatus(
                                    DBO_SEARCH_PLUGIN_INFO      *plugin_info,
                                    DBO_SEARCH_DESTROY_STATUS   *destroy_status
                                    );

static ULONG GetAggregationPluginCount(DBO_SEARCH_REQ_SESSION *session_info);

static void CalculateStartIndex(DBO_SEARCH_PLUGIN_INFO *plugin_info,
                                ULONG                   start_index,
                                ULONG                   count
                                );

static SYSTEM_STATUS DeletePluginRecords(void *connmgr_hndl,
                                            DBO_PLUGIN_TYPE plugin_type,
                                            DBO_CONNMGR_STMT_TYPE   stmt_type,
                                            ULONG start_idx,
                                            ULONG end_idx);

static void CheckUTF8ConvRequiredForPPVR(DBO_SEARCH_PLUGIN_INFO *plugin_info);

/*******************************************************************************
 *
 *  Function Name : FindCreateSearchCumulativeStatus
 *  Description   :
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static void FindCreateSearchCumulativeStatus(
                                        DBO_SEARCH_PLUGIN_INFO  *plugin_info,
                                        DBO_SEARCH_STATUS       *search_status,
                                        ULONG                   *total_results
                                        )
{
    ULONG               indx = 0U;
    ULONG               temp_total_results = 0U;
    ULONG               plugin_reported_count = 0U;
    BOOLEAN             any_plugin_reported_success = FALSE;
    BOOLEAN             any_plugin_reported_failure = FALSE;
    BOOLEAN             any_plugin_in_progress = FALSE;
    DBO_SEARCH_STATUS   plugin_search_status = DBO_SEARCH_STATUS_UNDEF;

    DBO_DECLARE_FUNCTION(__FUNCTION__);
    DBO_LOG_FN_ENTRY();

    /* Cumulative search status is
     * IN_PROGRESS - if atleast one plugin is in IN_PROGRESS.
     * SUCCESS     - if all plugins reported (either success/failed/timedout)
     *               and out of all the reported plugins, atleast one plugin
     *               returned SUCCESS.
     * FAILURE     - if all plugins reported (either success/failed/timedout)
     *               and out of all the reported plugins, none of the plugin
     *               returned SUCCESS.
     */
    while((indx < GSA_MAX_NUM_OF_PLUGINS) &&
          IS_PLUGIN_TYPE_VALID(plugin_info->plugin_type))
    {
        plugin_search_status = plugin_info->dbo_plugin_internal.search_status;
        plugin_reported_count = plugin_info->dbo_plugin_internal.total_available_results;

        DBO_LOG_INFO3(("plugin_type = %d, search_status = %d, total_available_results = %d",
                       plugin_info->plugin_type, plugin_search_status, plugin_reported_count));

        if(DBO_SEARCH_STATUS_SUCCESS == plugin_search_status)
        {
            any_plugin_reported_success = TRUE;
            temp_total_results += plugin_reported_count;
        }
        else if((DBO_SEARCH_STATUS_FAILED == plugin_search_status) ||
                (DBO_SEARCH_STATUS_TIMEDOUT == plugin_search_status))
        {
            any_plugin_reported_failure = TRUE;
        }
        else if(DBO_SEARCH_STATUS_IN_PROGRESS == plugin_search_status)
        {
            any_plugin_in_progress = TRUE;
            break;
        }
        else
        {
            any_plugin_in_progress = TRUE;
            DBO_LOG_WARN(("Plugin_type = %d reported an unhandled search_state = %d",
                           plugin_info->plugin_type,
                           plugin_search_status));
            break;
        }

        ++indx;
        ++plugin_info;
    }

    if(TRUE == any_plugin_in_progress)
    {
        *search_status = DBO_SEARCH_STATUS_IN_PROGRESS;
        *total_results = 0U;
    }
    else
    {
        if(TRUE == any_plugin_reported_success)
        {
            *search_status = DBO_SEARCH_STATUS_SUCCESS;
            *total_results = temp_total_results;
        }
        else
        {
            *search_status = DBO_SEARCH_STATUS_FAILED;
            *total_results = 0U;
        }
    }

    DBO_UNUSED_VARIABLE(any_plugin_reported_failure);
    DBO_LOG_FN_EXIT(0);
    return;
}

static void FindPerformSearchCumulativeStatus(
                                        DBO_SEARCH_PLUGIN_INFO  *plugin_info,
                                        DBO_SEARCH_RETRIEVAL_STATUS *retrieval_status,
                                        ULONG *total_retrieved_count
                                        )
{
    ULONG               indx = 0U;
    ULONG               temp_total_results = 0U;
    ULONG               plugin_reported_count = 0U;
    BOOLEAN             any_plugin_reported_success = FALSE;
    BOOLEAN             any_plugin_reported_failure = FALSE;
    BOOLEAN             any_plugin_in_progress = FALSE;

    DBO_SEARCH_RETRIEVAL_STATUS   plugin_retrieval_status = DBO_SEARCH_RETRIEVAL_STATUS_UNDEF;

    DBO_DECLARE_FUNCTION(__FUNCTION__);
    DBO_LOG_FN_ENTRY();

    /* Cumulative retrieval status is
     *
     * IN_PROGRESS - if atleast one plugin is in IN_PROGRESS.
     * SUCCESS     - if all plugins reported (either success/failed/timedout)
     *               and out of all the reported plugins, atleast one plugin
     *               returned SUCCESS.
     * FAILURE     - if all plugins reported (either success/failed/timedout)
     *               and out of all the reported plugins, none of the plugin
     *               returned SUCCESS.
     */
    while ((indx < GSA_MAX_NUM_OF_PLUGINS) &&
          IS_PLUGIN_TYPE_VALID(plugin_info->plugin_type))
    {
        plugin_retrieval_status = plugin_info->dbo_plugin_internal.retrieval_status;
        plugin_reported_count = plugin_info->dbo_plugin_internal.retrieved_count;

        DBO_LOG_INFO3(("plugin_type = %d, retrieval_status = %d, plugin_reported_count = %d",
                       plugin_info->plugin_type, plugin_retrieval_status, plugin_reported_count));

        if(DBO_SEARCH_RETRIEVAL_STATUS_SUCCESS == plugin_retrieval_status)
        {
            any_plugin_reported_success = TRUE;
            temp_total_results += plugin_reported_count;
        }
        else if((DBO_SEARCH_RETRIEVAL_STATUS_FAILED == plugin_retrieval_status) ||
                (DBO_SEARCH_RETRIEVAL_STATUS_TIMEDOUT == plugin_retrieval_status))
        {
            any_plugin_reported_failure = TRUE;
        }
        else if((DBO_SEARCH_RETRIEVAL_STATUS_IN_PROGRESS == plugin_retrieval_status) ||
            (DBO_SEARCH_RETRIEVAL_STATUS_PARTIAL == plugin_retrieval_status))
        {
            any_plugin_in_progress = TRUE;
            break;
        }
        /*
          * Retrieval status could be 'UNDEF' if the search status of plugin is FAILED/TIMEOUT/SUCCESS with zero results
          * If the search status of any one plugin is IN PROGRESS, then the retrieval process shouldn't be triggered
          */
        else
        {
            /* If search status is failed/timedout, then retrieval status considered as failure */
            if ((DBO_SEARCH_STATUS_FAILED == plugin_info->dbo_plugin_internal.search_status) ||
                (DBO_SEARCH_STATUS_TIMEDOUT == plugin_info->dbo_plugin_internal.search_status))
            {
                any_plugin_reported_failure = TRUE;
            }
            /* If the search status is success and results are 0 then retrieval status considered as SUCCESS */
            else if ((DBO_SEARCH_STATUS_SUCCESS == plugin_info->dbo_plugin_internal.search_status) &&
                        (0 == plugin_info->dbo_plugin_internal.total_available_results))
            {
                any_plugin_reported_success = TRUE;
            }
            else
            {
                any_plugin_in_progress = TRUE;
                DBO_LOG_WARN(("Plugin_type = %d reported an unhandled retrieval_state = %d",
                               plugin_info->plugin_type,
                               plugin_retrieval_status));
                break;
            }
        }

        ++indx;
        ++plugin_info;
    }

    if(TRUE == any_plugin_in_progress)
    {
        *retrieval_status = DBO_SEARCH_RETRIEVAL_STATUS_IN_PROGRESS;
        *total_retrieved_count = 0;
    }
    else
    {
        if(TRUE == any_plugin_reported_success)
        {
            *retrieval_status = DBO_SEARCH_RETRIEVAL_STATUS_SUCCESS;
            *total_retrieved_count = temp_total_results;
        }
        else
        {
            *retrieval_status = DBO_SEARCH_RETRIEVAL_STATUS_FAILED;
        }
    }

    DBO_LOG_INFO1(("FindPerformSearchCumulativeStatus total_retrieved_count %lu retrieval_status %d ",
        *total_retrieved_count, *retrieval_status));

    DBO_UNUSED_VARIABLE(any_plugin_reported_failure);
    DBO_LOG_FN_EXIT(0);
    return;
}

/*******************************************************************************
 *
 *  Function Name : FindStopSearchCumulativeStatus
 *  Description   :
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static void FindStopSearchCumulativeStatus(
                                    DBO_SEARCH_PLUGIN_INFO      *plugin_info,
                                    DBO_SEARCH_STOP_STATUS      *stop_status
                                    )
{
    ULONG                       indx = 0U;
    DBO_SEARCH_STOP_STATUS      cumulative_status = DBO_SEARCH_STOP_STATUS_SUCCESS;
    DBO_SEARCH_STOP_STATUS      plugin_status;

    DBO_DECLARE_FUNCTION(__FUNCTION__);
    DBO_LOG_FN_ENTRY();

    /* Cumulative destroy status is
     * IN_PROGRESS - if atleast one plugin is in IN_PROGRESS.
     * FAILURE     - if atleast one plugin reported FAILURE.
     * SUCCESS     - if all plugins reported SUCCESS.
     */
    while((indx < GSA_MAX_NUM_OF_PLUGINS) &&
          IS_PLUGIN_TYPE_VALID(plugin_info->plugin_type))
    {
        plugin_status = plugin_info->dbo_plugin_internal.stop_status;

        DBO_LOG_INFO3(("plugin_type = %d, stop_status = %d",
                       plugin_info->plugin_type, plugin_status));

        if(DBO_SEARCH_STATUS_IN_PROGRESS == plugin_info->dbo_plugin_internal.search_status)
        {
            if(DBO_SEARCH_STOP_STATUS_FAILED == plugin_status)
            {
                cumulative_status = DBO_SEARCH_STOP_STATUS_FAILED;
                /* don't break, other plugins might be in IN_PROGRESS */
            }
            else if(DBO_SEARCH_STOP_STATUS_IN_PROGRESS == plugin_status)
            {
                cumulative_status = DBO_SEARCH_STOP_STATUS_IN_PROGRESS;
                break;
            }
            else if(DBO_SEARCH_STOP_STATUS_SUCCESS == plugin_status)
            {
                /* examine all other plugins, for failures/in-progress status */
            }
            else
            {
                cumulative_status = DBO_SEARCH_STOP_STATUS_IN_PROGRESS;
                DBO_LOG_WARN(("Plugin_type = %d reported an unhandled stop_state = %d",
                               plugin_info->plugin_type,
                               plugin_status));
                break;
            }
        }

        ++indx;
        ++plugin_info;
    }

    *stop_status = cumulative_status;

    DBO_LOG_FN_EXIT(0);
    return;
}

/*******************************************************************************
 *
 *  Function Name : FindDestroySearchCumulativeStatus
 *  Description   :
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static void FindDestroySearchCumulativeStatus(
                                    DBO_SEARCH_PLUGIN_INFO      *plugin_info,
                                    DBO_SEARCH_DESTROY_STATUS   *destroy_status
                                    )
{
    ULONG                       indx = 0U;
    DBO_SEARCH_DESTROY_STATUS   cumulative_status = DBO_SEARCH_DESTROY_STATUS_SUCCESS;
    DBO_SEARCH_DESTROY_STATUS   plugin_status;

    DBO_DECLARE_FUNCTION(__FUNCTION__);
    DBO_LOG_FN_ENTRY();

    /* Cumulative destroy status is
     * IN_PROGRESS - if atleast one plugin is in IN_PROGRESS.
     * FAILURE     - if atleast one plugin reported FAILURE.
     * SUCCESS     - if all plugins reported SUCCESS.
     */
    while((indx < GSA_MAX_NUM_OF_PLUGINS) &&
          IS_PLUGIN_TYPE_VALID(plugin_info->plugin_type))
    {
        plugin_status = plugin_info->dbo_plugin_internal.destroy_status;

        DBO_LOG_INFO3(("plugin_type = %d, destroy_status = %d",
                       plugin_info->plugin_type, plugin_status));

        if(DBO_SEARCH_DESTROY_STATUS_FAILED == plugin_status)
        {
            cumulative_status = DBO_SEARCH_DESTROY_STATUS_FAILED;
            /* don't break, other plugins might be in IN_PROGRESS */
        }
        else if(DBO_SEARCH_DESTROY_STATUS_IN_PROGRESS == plugin_status)
        {
            cumulative_status = DBO_SEARCH_DESTROY_STATUS_IN_PROGRESS;
            break;
        }
        else if(DBO_SEARCH_DESTROY_STATUS_SUCCESS == plugin_status)
        {
            /* examine all other plugins, for failures/in-progress status */
        }
        else
        {
            cumulative_status = DBO_SEARCH_DESTROY_STATUS_IN_PROGRESS;
            DBO_LOG_WARN(("Plugin_type = %d reported an unhandled destroy_state = %d",
                           plugin_info->plugin_type,
                           plugin_status));
            break;
        }

        ++indx;
        ++plugin_info;
    }

    *destroy_status = cumulative_status;

    DBO_LOG_FN_EXIT(0);
    return;
}

static DBO_CONNMGR_DB_CLIENT MapDBOPluinTypeToConnMgrType(DBO_PLUGIN_TYPE plugin_type)
{
    DBO_CONNMGR_DB_CLIENT requesting_client = DBO_CONNMGR_DB_CLIENT_UNDEF;

    DBO_DECLARE_FUNCTION(__FUNCTION__);

    switch(plugin_type)
    {
        case DBO_PLUGIN_TYPE_CMDC:
            requesting_client = DBO_CONNMGR_DB_CLIENT_CMDC_PLUGIN;
            break;

#ifdef ENABLE_NPVR_SUPPORT
        case DBO_PLUGIN_TYPE_PPS:
            requesting_client = DBO_CONNMGR_DB_CLIENT_PPSC_PLUGIN;
            break;
#endif

#ifdef FEATURE_PPVR_SUPPORT
        case DBO_PLUGIN_TYPE_PPVR:
            requesting_client = DBO_CONNMGR_DB_CLIENT_PPVR_PLUGIN;
            break;
#endif

#ifdef FEATURE_GSA_PURCHASE_HISTORY
        case DBO_PLUGIN_TYPE_HEP:
            requesting_client = DBO_CONNMGR_DB_CLIENT_HEPC_PLUGIN;
            break;
#endif

        default:
            DBO_LOG_ERROR(("Unhandled DBO plugin for deletion [%lu]", plugin_type));
            break;
    }

    return requesting_client;
}

/*******************************************************************************
 *
 *  Function Name : DBO_RegisterPlugins
 *  Description   : This function registers various plugins (CMDC, PVR etc) and
 *                  handlers to be invoked by OD Manager during search/auto-complete.
 *  Parameters    : void
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
INLINE void DBO_RegisterPlugins(void)
{
    DBO_DECLARE_FUNCTION(__FUNCTION__);
    DBO_LOG_FN_ENTRY();
    DBO_CONNMGR_Init();

    f_dbo_registered_plugins[DBO_PLUGIN_TYPE_CMDC - 1] = g_dbo_plugin_class_cmdc;
    DBO_LOG_INFO1(("CMDC Plugin is registered with ODMgr"));

#ifdef FEATURE_PPVR_SUPPORT
    f_dbo_registered_plugins[DBO_PLUGIN_TYPE_PPVR - 1] = g_plugin_class_ppvr;
    DBO_LOG_INFO1(("PPVR Plugin is registered with ODMgr"));
#endif

#ifdef ENABLE_NPVR_SUPPORT
    f_dbo_registered_plugins[DBO_PLUGIN_TYPE_PPS - 1] = g_dbo_plugin_class_pps;
    DBO_LOG_INFO1(("PPS Plugin is registered with ODMgr"));
#endif
#ifdef FEATURE_GSA_PURCHASE_HISTORY
    f_dbo_registered_plugins[DBO_PLUGIN_TYPE_HEP - 1] = g_dbo_plugin_class_hep;
    DBO_LOG_INFO1(("HEP Plugin is registered with ODMgr"));
#endif
    DBO_LOG_FN_EXIT(0);
    return;
}


/*******************************************************************************
 *
 *  Function Name : DBO_SearchPluginAsyncNotifyCallback
 *  Description   : This is the callback that is invoked by all plugins for
 *                  notifying search related events asynchronously to DBO Task.
 *                  This function takes the events from respective plugins and
 *                  posts them to DBO Task for further processing.
 *  Parameters    : [in]event - asynchrnous search event from plugin.
 *                  Refer DBO_SEARCH_PLUGIN_ASYNC_EVENT for list of events.
 *                  [in]plugin_info - data structures related to plugin, which
 *                  invoked this callback.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if plugin asynchronous event successfully
 *                  posted to DBO Task.
 *                  DP_API_STATUS_NOT_OK - if failed to post asynchronous event
 *                  to DBO Task.
 *
 ******************************************************************************/
SYSTEM_STATUS DBO_SearchPluginAsyncNotifyCallback(
                                    DBO_SEARCH_PLUGIN_ASYNC_EVENT   event,
                                    DBO_SEARCH_PLUGIN_INFO          *plugin_info
                                    )
{
    SYSTEM_STATUS                       ret_status = DP_API_STATUS_NOT_OK;
    SYSTEM_STATUS                       itc_status = SYSTEMITC_NOT_OK;
    DBO_PL_SEARCH_PLUGIN_ASYNC_NOTIFY   payload = {0};

    DBO_DECLARE_FUNCTION(__FUNCTION__);
    DBO_LOG_FN_ENTRY();

    payload.plugin_info = plugin_info;
    payload.event = event;

    itc_status = SYSTEMITC_API_PostEvent(&f_dbo_queue_handle,
#ifdef ENABLE_LP64_SUPPORT
                                         (uintptr_t)DBO_ProcessSearchPluginAsyncNotification,
#else
                                         (uint32_t)DBO_ProcessSearchPluginAsyncNotification,
#endif
                                         (void *)&payload,
                                         sizeof(DBO_PL_SEARCH_PLUGIN_ASYNC_NOTIFY));
    if(SYSTEMITC_OK == itc_status)
    {
        ret_status = DP_API_STATUS_OK;
        DBO_LOG_INFO1(("plugin async notification event posted, "
                       "event = %d, plugin_type = %d",
                       event, plugin_info->plugin_type));
    }
    else
    {
         DBO_LOG_FATAL(("plugin async notification event posting failed, "
                        "event = %d, plugin_type = %d, itc_status = 0x%X",
                        event, plugin_info->plugin_type, itc_status));
    }

    DBO_LOG_FN_EXIT(ret_status);
    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name : DBO_InitiateCreateSearchRequestToPlugins
 *  Description   : This function initiates create search request to list of
 *                  plugins on which search has to be performed. When first
 *                  invalid plugin_type is encountered it is treated as end of
 *                  plugin list.
 *  Parameters    : [in]session_info - session containing all search related
 *                  parameters
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if able to invoke create search request
 *                  to atleast one plugin.
 *                  DP_API_STATUS_NOT_OK - if failed to invoke create search
 *                  request to all plugins.
 *
 ******************************************************************************/
SYSTEM_STATUS DBO_InitiateCreateSearchRequestToPlugins(
                                        DBO_SEARCH_REQ_SESSION  *session_info
                                        )
{
    ULONG                           indx = 0U;
    SYSTEM_STATUS                   int_status = DP_API_STATUS_NOT_OK;
    SYSTEM_STATUS                   ret_status = DP_API_STATUS_NOT_OK;
    SYSTEM_STATUS                   itc_status = SYSTEMITC_NOT_OK;
    DBO_PLUGIN_CLASS                *plugin_class = NULL;
    DBO_SEARCH_PLUGIN_INFO          *plugin_info = NULL;
    DBO_PLUGIN_PL_CREATE_SEARCH_REQ payload = {0};

    DBO_DECLARE_FUNCTION(__FUNCTION__);
    DBO_LOG_FN_ENTRY();

    plugin_info = &(session_info->plugin_info[0]);

    /* Creating the search table and preparing the insertion statement */
    if ((GSA_SEARCH_TYPE_GRID_REQUEST == session_info->filter.gs_filter.search_type) &&
        (GSA_SEARCH_SOURCE_SI == (session_info->filter.gs_filter.source & GSA_SEARCH_SOURCE_SI)))
    {
        int_status = DP_API_STATUS_OK;
    }
    else
    {
        int_status = DBO_CONNMGR_GetFreeDBSession(DBO_CONNMGR_DB_TYPE_GLOBALSEARCH,
                                                  &(session_info->db_connmgr_hndl)
                                                 );
        if(DP_API_STATUS_OK != int_status)
        {
            DBO_LOG_ERROR(("DBO_CONNMGR_GetFreeDBSession failed, status = 0x%X",
                           int_status));
        }
    }

    if(DP_API_STATUS_OK == int_status)
    {
        while((indx < GSA_MAX_NUM_OF_PLUGINS) &&
              IS_PLUGIN_TYPE_VALID(plugin_info->plugin_type))
        {
            plugin_info->retrieval_offset = 0;
            plugin_info->retrieved_searchdb_results_count = 0;
            plugin_info->dbo_plugin_internal.session_info = session_info;
            plugin_class = GET_CLASS_INFO_FROM_PLUGIN_TYPE(plugin_info->plugin_type);

            payload.plugin_info = plugin_info;
            if (DBO_PLUGIN_TYPE_PPVR == plugin_info->plugin_type)
            {
            /*Since CMDC source results are always getting stored to search DB in UTF8 format, it is required to store PPVR results too in UTF8 format.
                to support alphabetic sorting inside aggregated search listing.*/
                    CheckUTF8ConvRequiredForPPVR(plugin_info);
            }
            itc_status = SYSTEMITC_API_PostEvent(plugin_class->queue_handle,
#ifdef ENABLE_LP64_SUPPORT
                                                 (uintptr_t)plugin_class->create_search_handler,
#else
                                                 (uint32_t)plugin_class->create_search_handler,
#endif
                                                 (void *)&payload,
                                                 sizeof(DBO_PLUGIN_PL_CREATE_SEARCH_REQ));
            if(SYSTEMITC_OK == itc_status)
            {
                ret_status = DP_API_STATUS_OK;
                DBO_LOG_INFO1(("Create search request initiated, "
                               "session_info = 0x%X, plugin_type = %d",
                               session_info, plugin_info->plugin_type));
            }
            else
            {
                DBO_LOG_WARN(("Failed to initiate create search request, "
                              "session_info = 0x%X, plugin_type = %d",
                              session_info, plugin_info->plugin_type));
            }

            ++indx;
            ++plugin_info;
        }
    }
    else
    {
        DBO_LOG_ERROR(("Failed to create DB and statements"));
    }

    DBO_LOG_FN_EXIT(ret_status);
    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name : DBO_ProcessCreateSearchResponseFromPlugins
 *  Description   :
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
SYSTEM_STATUS DBO_ProcessCreateSearchResponseFromPlugins(
                                            DBO_SEARCH_PLUGIN_INFO  *plugin_info
                                            )
{
    ULONG                   total_available_results = 0U;
    SYSTEM_STATUS           ret_status = DP_API_STATUS_NOT_OK;
    DBO_SEARCH_STATUS       search_status = DBO_SEARCH_STATUS_FAILED;
    DBO_SEARCH_REQ_SESSION  *session_info = NULL;
    ULONG                   mask_high = 0;
    ULONG                   mask_low = 0;

    DBO_DECLARE_FUNCTION(__FUNCTION__);
    DBO_LOG_FN_ENTRY();

    session_info = plugin_info->dbo_plugin_internal.session_info;

    DBO_LOG_INFO1(("session_info = 0x%X, plugin_type = %d, plugin_search_status = %d",
                    session_info,
                    plugin_info->plugin_type,
                    plugin_info->dbo_plugin_internal.search_status));

    FindCreateSearchCumulativeStatus(session_info->plugin_info,
                                     &search_status,
                                     &total_available_results);
    if(DBO_SEARCH_STATUS_IN_PROGRESS != search_status)
    {
        session_info->search_status_info.status = search_status;

        if ((SEARCH_TYPE_AUTOCOMPLETE == session_info->search_type) &&
            (session_info->filter.as_filter.ac_filter.max_no_results < total_available_results))
        {
            session_info->search_status_info.info.success.total_num_results = session_info->filter.as_filter.ac_filter.max_no_results;
        }
        else
        {
            session_info->search_status_info.info.success.total_num_results = total_available_results;
        }

        mask_high = session_info->filter.gs_filter.filter_mask_hi;
        mask_low = session_info->filter.gs_filter.filter_mask_lo;
        if ((FILTER_MASK(mask_high,mask_low) & FILTER_MASK_JUMP_LOCATOR)== FILTER_MASK_JUMP_LOCATOR)
        {
            if((search_status == DBO_SEARCH_STATUS_SUCCESS) || (search_status == DBO_SEARCH_STATUS_PARTIAL))
            {
                session_info->search_status_info.jump_index = plugin_info->dbo_plugin_internal.jump_index;
            }
        }
        DBO_LOG_INFO1(("Notifying search_status as complete to client, "
                       "session_info = 0x%X, search_status = %d, total_results = %d",
                       session_info, search_status,
                       total_available_results));

        ret_status = DP_API_STATUS_OK;
        session_info->async_callback(session_info,
                                     DBO_SEARCH_ASYNC_EVENT_SEARCH_STATUS);
    }
    else
    {
        ret_status = DP_API_STATUS_OK;
        DBO_LOG_INFO1(("Not all plugins reported search as complete, let's wait!!"));
    }

    DBO_LOG_FN_EXIT(ret_status);
    return ret_status;
}

static ULONG GetAggregationPluginCount(DBO_SEARCH_REQ_SESSION *session_info)
{
    USHORT indx = 0;
    DBO_SEARCH_PLUGIN_INFO *plugin_info = NULL;
    plugin_info = &(session_info->plugin_info[0]);

    while ((indx < GSA_MAX_NUM_OF_PLUGINS) &&
          IS_PLUGIN_TYPE_VALID(plugin_info->plugin_type))
    {
        indx++;
        plugin_info++;
    }
    return indx;
}

static void CalculateStartIndex(DBO_SEARCH_PLUGIN_INFO *plugin_info,
                                ULONG                   start_index,
                                ULONG                   count)
{
    DBO_SEARCH_REQ_SESSION *session_info = (DBO_SEARCH_REQ_SESSION *)plugin_info->dbo_plugin_internal.session_info;

    if (1 < GetAggregationPluginCount(session_info))
    {
          /*
          *.retreival_offset :-This field can be referred as end_index for specific plugin, till where the plugin_specific reults were retrieved
          *.from globalsearch_db during previous search.
         .* retrieved_searchdb_results_count :-Count of plugin specific results retrieved on previous search from global_search_db.
        . */
        if (DBO_PREVIOUS_PAGE == session_info->retrieval_info.retrieval_direction)
        {
            /*.
             *. Previous page request:
             *. plugin's start index for the search will be 0, in case number of plugin specific results available in search_db is less than the requested count.
             *. Otherwise, start index should be assigned to retreival_offset - count( No of results requested by the application).
             *. plugin's end_index(retreival_offset) for this search should be "retrieval_offset - retrieved_searchdb_results_count".
             */
            plugin_info->retrieval_offset = (plugin_info->retrieval_offset-
                                        plugin_info->retrieved_searchdb_results_count);

            if(plugin_info->retrieval_offset< count)
            {
                /*This case will be hit when number of plugin specific results available in search_db is less than the requested count */
                plugin_info->dbo_plugin_internal.start_index = 0;
                plugin_info->dbo_plugin_internal.nb_elem = plugin_info->retrieval_offset;
            }
            else
            {
                /*This case will be hit when number of results from particular source available in search_db is more than or equal to the requested count */
                plugin_info->dbo_plugin_internal.start_index = (plugin_info->retrieval_offset - count);
                plugin_info->dbo_plugin_internal.nb_elem = count;
            }
        }
        else
        {
              /* First page/Next page/Jump_locator pgae request:
               * Jump locator case is handled only for single plugin request.
               * if apllication comes with aggregation request, same is not handled.
               * Implementation to handle aggregation request for jump_locator_page is yet to be done.
              */
            if (DBO_JUMP_LOCATOR_PAGE == session_info->retrieval_info.retrieval_direction)
            {
                plugin_info->retrieval_offset= start_index;
            }
            else if (start_index == 0)
            {
                /* In this case application will request to start search from 0th index. Hence resetting retreival_offset to 0  */
                plugin_info->retrieval_offset = 0;
            }
            plugin_info->dbo_plugin_internal.start_index = plugin_info->retrieval_offset;
            plugin_info->dbo_plugin_internal.nb_elem = count;
        }
    }
    else
    {
        plugin_info->retrieval_offset = start_index;
        plugin_info->dbo_plugin_internal.start_index = plugin_info->retrieval_offset;
        plugin_info->dbo_plugin_internal.nb_elem = count;
    }

    return;
}

/*******************************************************************************
 *
 *  Function Name : DBO_InitiatePerformSearchRequestToPlugins
 *  Description   : This function initiates perform search request to list of
 *                  plugins on which retrieve has to be performed. When first
 *                  invalid plugin_type is encountered it is treated as end of
 *                  plugin list.
 *  Parameters    : [in]session_info - session containing all search related
 *                  parameters
 *                  [in]start_index - index from which results should be retrieved.
 *                  [in]count - number of results needed from start_index.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if able to invoke perform search request
 *                  to atleast one plugin.
 *                  DP_API_STATUS_NOT_OK - if failed to invoke perform search
 *                  request to all plugins.
 *
 ******************************************************************************/
SYSTEM_STATUS DBO_InitiatePerformSearchRequestToPlugins(
                                        DBO_SEARCH_REQ_SESSION  *session_info,
                                        ULONG                   start_index,
                                        ULONG                   count
                                        )
{
    ULONG                               indx = 0U;
    SYSTEM_STATUS                       ret_status = DP_API_STATUS_NOT_OK;
    SYSTEM_STATUS                       itc_status = SYSTEMITC_NOT_OK;
    DBO_PLUGIN_CLASS                    *plugin_class = NULL;
    DBO_SEARCH_PLUGIN_INFO              *plugin_info = NULL;
    DBO_PLUGIN_PL_PERFORM_SEARCH_REQ    payload = {0};

    DBO_DECLARE_FUNCTION(__FUNCTION__);
    DBO_LOG_FN_ENTRY();

    plugin_info = &(session_info->plugin_info[0]);
    while((indx < GSA_MAX_NUM_OF_PLUGINS) &&
          IS_PLUGIN_TYPE_VALID(plugin_info->plugin_type))
    {
        if(((DBO_SEARCH_STATUS_SUCCESS == plugin_info->dbo_plugin_internal.search_status) ||
            (DBO_SEARCH_STATUS_PARTIAL == plugin_info->dbo_plugin_internal.search_status)) &&
            (plugin_info->dbo_plugin_internal.total_available_results))
        {
            CalculateStartIndex(plugin_info, start_index, count);

            plugin_class = GET_CLASS_INFO_FROM_PLUGIN_TYPE(plugin_info->plugin_type);
            payload.plugin_info = plugin_info;

            /* Resetting retrieval_status to UNDEF is necessary here.
              *.While finding the cumulative status of multiple sources(plugins) involved in search,retrieval status of last search request was getting considered.
              *.To avoid duplicate success notifications to EPG, setting the retrieval_status of plugin to UNDEF before posting next request to plugins.
            */
            plugin_info->dbo_plugin_internal.retrieval_status = DBO_SEARCH_RETRIEVAL_STATUS_UNDEF;
            itc_status = SYSTEMITC_API_PostEvent(plugin_class->queue_handle,
#ifdef ENABLE_LP64_SUPPORT
                                                 (uintptr_t)plugin_class->perform_search_handler,
#else
                                                 (uint32_t)plugin_class->perform_search_handler,
#endif
                                                 (void *)&payload,
                                                 sizeof(DBO_PLUGIN_PL_PERFORM_SEARCH_REQ));
            if(SYSTEMITC_OK == itc_status)
            {
                ret_status = DP_API_STATUS_OK;
                DBO_LOG_INFO1(("perform search request initiated, "
                               "plugin_type = %d, session_info = 0x%X",
                               plugin_info->plugin_type, session_info));
            }
            else
            {
                DBO_LOG_WARN(("Failed to initiate perform search request, "
                              "plugin_type = %d, session_info = 0x%X",
                               plugin_info->plugin_type, session_info));
            }
        }

        ++indx;
        ++plugin_info;
    }

    DBO_LOG_FN_EXIT(ret_status);
    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name : DBO_ProcessPerformSearchResponseFromPlugins
 *  Description   :
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
SYSTEM_STATUS DBO_ProcessPerformSearchResponseFromPlugins(
                                        DBO_SEARCH_PLUGIN_INFO  *plugin_info
                                        )
{
    SYSTEM_STATUS               ret_status = DP_API_STATUS_NOT_OK;
    DBO_SEARCH_REQ_SESSION      *session_info = NULL;
    DBO_SEARCH_RETRIEVAL_INFO   *retrieval_info = NULL;
    DBO_SEARCH_RETRIEVAL_STATUS retrieval_status;
    ULONG total_retrieved_count = 0;

    DBO_DECLARE_FUNCTION(__FUNCTION__);
    DBO_LOG_FN_ENTRY();

    session_info = plugin_info->dbo_plugin_internal.session_info;
    retrieval_info = &(session_info->retrieval_info);
    retrieval_status = plugin_info->dbo_plugin_internal.retrieval_status;

    DBO_LOG_INFO1(("session_info = 0x%X, plugin_type = %d, plugin_retrieval_status = %d",
                    session_info,
                    plugin_info->plugin_type,
                    retrieval_status));

    FindPerformSearchCumulativeStatus(session_info->plugin_info,
        &retrieval_status, &total_retrieved_count);

    if(((DBO_SEARCH_RETRIEVAL_STATUS_FAILED == retrieval_status) ||
       (DBO_SEARCH_RETRIEVAL_STATUS_SUCCESS == retrieval_status) ||
       (DBO_SEARCH_RETRIEVAL_STATUS_TIMEDOUT == retrieval_status)) &&
       (retrieval_info->retrieval_status != retrieval_status))
    {
        /* For aggregated list request, retrieval offset will be calculated in 'CalculateStartIndex' */
        if (1 == GetAggregationPluginCount(session_info))
        {
            plugin_info->retrieval_offset = session_info->retrieval_info.start_index;
        }
        retrieval_info->retrieval_status = retrieval_status;

        if (total_retrieved_count > session_info->retrieval_info.requested_count)
        {
            retrieval_info->info.success.retrieved_count = session_info->retrieval_info.requested_count;
        }
        else
        {
            retrieval_info->info.success.retrieved_count = total_retrieved_count;
        }

        DBO_LOG_INFO1(("Notifying perform search as complete to client, "
                       "session_info = 0x%X, status = %d",
                       session_info, retrieval_status));

        session_info->async_callback(session_info,
                                     DBO_SEARCH_ASYNC_EVENT_RETRIEVAL_STATUS);
        ret_status = DP_API_STATUS_OK;
    }
    else
    {
        ret_status = DP_API_STATUS_OK;
        DBO_LOG_WARN(("Plugin_type = %d reported an unhandled retrieval_status = %d",
                       plugin_info->plugin_type,
                       retrieval_status));
    }

    DBO_LOG_FN_EXIT(ret_status);
    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name : DBO_InitiateDestroySearchRequestToPlugins
 *  Description   : This function initiates destroy search request to list of
 *                  plugins on which destroy has to be performed. When first
 *                  invalid plugin_type is encountered it is treated as end of
 *                  plugin list.
 *  Parameters    : [in]session_info - session containing all search related
 *                  parameters
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if able to invoke destroy search request
 *                  on all plugins.
 *                  DP_API_STATUS_NOT_OK - if failed to invoke destroy search
 *                  request on atleast one plugin.
 *
 ******************************************************************************/
SYSTEM_STATUS DBO_InitiateDestroySearchRequestToPlugins(
                                        DBO_SEARCH_REQ_SESSION  *session_info
                                        )
{
    ULONG                               indx = 0U;
    SYSTEM_STATUS                       ret_status = DP_API_STATUS_OK;
    SYSTEM_STATUS                       itc_status = SYSTEMITC_OK;
    DBO_PLUGIN_CLASS                    *plugin_class = NULL;
    DBO_SEARCH_PLUGIN_INFO              *plugin_info = NULL;
    DBO_PLUGIN_PL_DESTROY_SEARCH_REQ    payload = {0};

    DBO_DECLARE_FUNCTION(__FUNCTION__);
    DBO_LOG_FN_ENTRY();

    plugin_info = &(session_info->plugin_info[0]);

    while((indx < GSA_MAX_NUM_OF_PLUGINS) &&
          IS_PLUGIN_TYPE_VALID(plugin_info->plugin_type))
    {
        plugin_class = GET_CLASS_INFO_FROM_PLUGIN_TYPE(plugin_info->plugin_type);

        payload.plugin_info = plugin_info;

        itc_status = SYSTEMITC_API_PostEvent(plugin_class->queue_handle,
#ifdef ENABLE_LP64_SUPPORT
                                             (uintptr_t)plugin_class->destroy_search_handler,
#else
                                             (uint32_t)plugin_class->destroy_search_handler,
#endif
                                             (void *)&payload,
                                             sizeof(DBO_PLUGIN_PL_DESTROY_SEARCH_REQ));
        if(SYSTEMITC_OK == itc_status)
        {
            DBO_LOG_INFO1(("destroy search request initiated, "
                           "plugin_type = %d, session_info = 0x%X",
                           plugin_info->plugin_type, session_info));
        }
        else
        {
            ret_status = DP_API_STATUS_NOT_OK;
            DBO_LOG_WARN(("Failed to initiate destroy search request, "
                          "plugin_type = %d, session_info = 0x%X",
                           plugin_info->plugin_type, session_info));
        }

        ++indx;
        ++plugin_info;
    }

    DBO_LOG_FN_EXIT(ret_status);
    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name : DBO_ProcessDestroySearchResponseFromPlugins
 *  Description   :
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
SYSTEM_STATUS DBO_ProcessDestroySearchResponseFromPlugins(
                                DBO_SEARCH_PLUGIN_INFO  *plugin_info
                                )
{
    SYSTEM_STATUS               ret_status = DP_API_STATUS_NOT_OK;
    DBO_SEARCH_REQ_SESSION      *session_info = NULL;
    DBO_SEARCH_DESTROY_STATUS   destroy_status;

    DBO_DECLARE_FUNCTION(__FUNCTION__);
    DBO_LOG_FN_ENTRY();

    session_info = plugin_info->dbo_plugin_internal.session_info;

    DBO_LOG_INFO1(("session_info = 0x%X, plugin_type = %d, plugin_destroy_status = %d",
                    session_info,
                    plugin_info->plugin_type,
                    plugin_info->dbo_plugin_internal.destroy_status));

    FindDestroySearchCumulativeStatus(session_info->plugin_info,
                                      &destroy_status);

    if(DBO_SEARCH_DESTROY_STATUS_IN_PROGRESS != destroy_status)
    {
        DBO_LOG_INFO1(("Notifying destroy search as complete to client, "
                       "session_info = 0x%X, destroy_status = %d",
                       session_info, destroy_status));

        if(DBO_CONNMGR_INVALID_CONN_HNDL != session_info->db_connmgr_hndl)
        {
            DBO_CONNMGR_ReleaseDBSession(session_info->db_connmgr_hndl);
            session_info->db_connmgr_hndl = DBO_CONNMGR_INVALID_CONN_HNDL;
        }

        session_info->destroy_status = destroy_status;
        session_info->async_callback(session_info,
                                     DBO_SEARCH_ASYNC_EVENT_DESTROY_STATUS);
        ret_status = DP_API_STATUS_OK;
    }
    else
    {
        ret_status = DP_API_STATUS_OK;
        DBO_LOG_INFO1(("Not all plugins reported destroy as complete, let's wait!!"));
    }

    DBO_LOG_FN_EXIT(ret_status);
    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name : DBO_InitiateStartAutocompleteRequestToPlugins
 *  Description   : This function initiates create search request to list of
 *                  plugins on which search has to be performed. When first
 *                  invalid plugin_type is encountered it is treated as end of
 *                  plugin list.
 *  Parameters    : [in]session_info - session containing all search related
 *                  parameters
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if able to invoke create search request
 *                  to atleast one plugin.
 *                  DP_API_STATUS_NOT_OK - if failed to invoke create search
 *                  request to all plugins.
 *
 ******************************************************************************/
SYSTEM_STATUS DBO_InitiateStartAutocompleteRequestToPlugins(
                                                DBO_SEARCH_REQ_SESSION  *session_info
                                                )
{
    ULONG                           indx = 0U;
    SYSTEM_STATUS                   int_status = DP_API_STATUS_OK;
    SYSTEM_STATUS                   ret_status = DP_API_STATUS_NOT_OK;
    SYSTEM_STATUS                   itc_status = SYSTEMITC_NOT_OK;
    DBO_PLUGIN_CLASS                *plugin_class = NULL;
    DBO_SEARCH_PLUGIN_INFO          *plugin_info = NULL;
    DBO_PLUGIN_PL_START_AUTOCOMPLETE_REQ payload = {0};

    DBO_DECLARE_FUNCTION(__FUNCTION__);
    DBO_LOG_FN_ENTRY();

    /* Check if start is already in progress. */
    if(DBO_SEARCH_STATUS_IN_PROGRESS != session_info->search_status_info.status)
    {
        plugin_info = &(session_info->plugin_info[0]);

        if(DBO_CONNMGR_INVALID_CONN_HNDL == session_info->db_connmgr_hndl)
        {
            int_status = DBO_CONNMGR_GetFreeDBSession(DBO_CONNMGR_DB_TYPE_AUTOCOMPLETE,
                                                      &(session_info->db_connmgr_hndl)
                                                     );
            if(DP_API_STATUS_OK != int_status)
            {
                DBO_LOG_ERROR(("DBO_CONNMGR_GetFreeDBSession failed, status = 0x%X",
                               int_status));
            }
        }

        /* This would be restart autocomplete operation. */
        if((DBO_SEARCH_STATUS_UNDEF != session_info->search_status_info.status) &&
           (DP_API_STATUS_OK == int_status)
          )
        {
            /* TODO Delete Old records from Tables */
            memcpy(&(session_info->filter.as_filter.input_string[0]),
                                        &(session_info->dbo_internal.as_start_filter.input_string[0]),
                                        GSA_MAX_AUTOCOMPLETE_STRING_LENGTH);
            session_info->filter.as_filter.ac_filter.max_no_results = session_info->dbo_internal.as_start_filter.max_no_results;
        }

        if(DP_API_STATUS_OK == int_status)
        {
            while((indx < GSA_MAX_NUM_OF_PLUGINS) &&
                  IS_PLUGIN_TYPE_VALID(plugin_info->plugin_type))
            {
                plugin_info->dbo_plugin_internal.session_info = session_info;
                plugin_class = GET_CLASS_INFO_FROM_PLUGIN_TYPE(plugin_info->plugin_type);

                payload.plugin_info = plugin_info;

                /* Making status to undef by considering the previous serch is stopped */
                itc_status = SYSTEMITC_API_PostEvent(plugin_class->queue_handle,
#ifdef ENABLE_LP64_SUPPORT
                                                 (uintptr_t)plugin_class->start_autocomplete_handler,
#else
                                                 (uint32_t)plugin_class->start_autocomplete_handler,
#endif                                              
                                                 (void *)&payload,
                                                 sizeof(DBO_PLUGIN_PL_START_AUTOCOMPLETE_REQ));

                if(SYSTEMITC_OK == itc_status)
                {
                    ret_status = DP_API_STATUS_OK;
                    DBO_LOG_INFO1(("Create search request initiated, "
                                   "session_info = 0x%X, plugin_type = %d",
                                   session_info, plugin_info->plugin_type));
                }
                else
                {
                    DBO_LOG_WARN(("Failed to initiate create search request, "
                                  "session_info = 0x%X, plugin_type = %d",
                                  session_info, plugin_info->plugin_type));
                }

                ++indx;
                ++plugin_info;
            }
        }
    }

    DBO_LOG_FN_EXIT(ret_status);
    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name : DBO_InitiateStopAutocompleteRequestToPlugins
 *  Description   : This function initiates create search request to list of
 *                  plugins on which search has to be performed. When first
 *                  invalid plugin_type is encountered it is treated as end of
 *                  plugin list.
 *  Parameters    : [in]session_info - session containing all search related
 *                  parameters
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if able to invoke create search request
 *                  to atleast one plugin.
 *                  DP_API_STATUS_NOT_OK - if failed to invoke create search
 *                  request to all plugins.
 *
 ******************************************************************************/
SYSTEM_STATUS DBO_InitiateStopAutocompleteRequestToPlugins(
                                                DBO_SEARCH_REQ_SESSION  *session_info
                                                )
{
    ULONG                                indx = 0U;
    SYSTEM_STATUS                        ret_status = DP_API_STATUS_OK;
    SYSTEM_STATUS                        itc_status = SYSTEMITC_NOT_OK;
    DBO_PLUGIN_CLASS                     *plugin_class = NULL;
    DBO_SEARCH_PLUGIN_INFO               *plugin_info = NULL;
    DBO_PLUGIN_PL_STOP_AUTOCOMPLETE_REQ  payload = {0};

    DBO_DECLARE_FUNCTION(__FUNCTION__);
    DBO_LOG_FN_ENTRY();

    plugin_info = &(session_info->plugin_info[0]);

    while((indx < GSA_MAX_NUM_OF_PLUGINS) &&
          IS_PLUGIN_TYPE_VALID(plugin_info->plugin_type))
    {
        if(DBO_SEARCH_STATUS_IN_PROGRESS == plugin_info->dbo_plugin_internal.search_status)
        {
            plugin_info->dbo_plugin_internal.session_info = session_info;
            plugin_class = GET_CLASS_INFO_FROM_PLUGIN_TYPE(plugin_info->plugin_type);

            payload.plugin_info = plugin_info;

            itc_status = SYSTEMITC_API_PostEvent(plugin_class->queue_handle,
#ifdef ENABLE_LP64_SUPPORT
                                         (uintptr_t)plugin_class->stop_autocomplete_handler,
#else
                                         (uint32_t)plugin_class->stop_autocomplete_handler,
#endif
                                         (void *)&payload,
                                         sizeof(DBO_PLUGIN_PL_STOP_AUTOCOMPLETE_REQ));

            if(SYSTEMITC_OK == itc_status)
            {
                DBO_LOG_INFO1(("stop autocomplete request initiated, "
                               "session_info = 0x%X, plugin_type = %d",
                               session_info, plugin_info->plugin_type));
            }
            else
            {
                ret_status = DP_API_STATUS_NOT_OK;
                DBO_LOG_WARN(("Failed to initiate stop autocomplete request, "
                              "session_info = 0x%X, plugin_type = %d",
                              session_info, plugin_info->plugin_type));
            }
        }
        else
        {
            plugin_info->dbo_plugin_internal.search_status = DBO_SEARCH_STATUS_STOPPED;
            DBO_ProcessStopAutocompleteResponseFromPlugins(plugin_info);
        }

        ++indx;
        ++plugin_info;
    }

    DBO_LOG_FN_EXIT(ret_status);
    return ret_status;
}

/*******************************************************************************
 *
 *  Function Name : DBO_ProcessStopSearchResponseFromPlugins
 *  Description   :
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
SYSTEM_STATUS DBO_ProcessStopAutocompleteResponseFromPlugins(
                                DBO_SEARCH_PLUGIN_INFO  *plugin_info
                                )
{
    SYSTEM_STATUS               ret_status = DP_API_STATUS_NOT_OK;
    DBO_SEARCH_REQ_SESSION      *session_info = NULL;
    DBO_SEARCH_STOP_STATUS      stop_status;

    DBO_DECLARE_FUNCTION(__FUNCTION__);
    DBO_LOG_FN_ENTRY();

    session_info = plugin_info->dbo_plugin_internal.session_info;

    DBO_LOG_INFO1(("session_info = 0x%X, plugin_type = %d, stop_status = %d",
                    session_info,
                    plugin_info->plugin_type,
                    plugin_info->dbo_plugin_internal.stop_status));

    FindStopSearchCumulativeStatus(session_info->plugin_info,
                                   &stop_status);

    DBO_LOG_ERROR(("Notifying search stop status to client, "
                   "session_info = 0x%X, stop_status = %d",
                   session_info, stop_status));

    if(DBO_SEARCH_STOP_STATUS_SUCCESS == stop_status)
    {
        session_info->search_status_info.status = DBO_SEARCH_STATUS_STOPPED;
    }

    session_info->stop_status = stop_status;
    session_info->async_callback(session_info,
                                 DBO_SEARCH_ASYNC_EVENT_STOP_STATUS);
    ret_status = DP_API_STATUS_OK;


    DBO_LOG_FN_EXIT(ret_status);
    return ret_status;
}

/*******************************************************************************
 *
 *  Function Name : DBO_InitiateDestroyAutocompleteRequestToPlugins
 *  Description   : This function initiates destroy autocomplete request to list of
 *                  plugins on which destroy has to be performed. When first
 *                  invalid plugin_type is encountered it is treated as end of
 *                  plugin list.
 *  Parameters    : [in]session_info - session containing all autocomplete related
 *                  parameters
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if able to invoke destroy autocomplete request
 *                  on all plugins.
 *                  DP_API_STATUS_NOT_OK - if failed to invoke destroy autocomplete
 *                  request on atleast one plugin.
 *
 ******************************************************************************/
SYSTEM_STATUS DBO_InitiateDestroyAutocompleteRequestToPlugins(
                                        DBO_SEARCH_REQ_SESSION  *session_info
                                        )
{
    ULONG                                   indx = 0U;
    SYSTEM_STATUS                           ret_status = DP_API_STATUS_OK;
    SYSTEM_STATUS                           itc_status = SYSTEMITC_OK;
    DBO_PLUGIN_CLASS                        *plugin_class = NULL;
    DBO_SEARCH_PLUGIN_INFO                  *plugin_info = NULL;
    DBO_PLUGIN_PL_DESTROY_AUTOCOMPLETE_REQ  payload = {0};

    DBO_DECLARE_FUNCTION(__FUNCTION__);
    DBO_LOG_FN_ENTRY();

    plugin_info = &(session_info->plugin_info[0]);

    while((indx < GSA_MAX_NUM_OF_PLUGINS) &&
          IS_PLUGIN_TYPE_VALID(plugin_info->plugin_type))
    {
        plugin_class = GET_CLASS_INFO_FROM_PLUGIN_TYPE(plugin_info->plugin_type);

        payload.plugin_info = plugin_info;

        itc_status = SYSTEMITC_API_PostEvent(plugin_class->queue_handle,
#ifdef ENABLE_LP64_SUPPORT
                                             (uintptr_t)plugin_class->destroy_autocomplete_handler,
#else
                                             (uint32_t)plugin_class->destroy_autocomplete_handler,
#endif
                                             (void *)&payload,
                                             sizeof(DBO_PLUGIN_PL_DESTROY_AUTOCOMPLETE_REQ));

        if(SYSTEMITC_OK == itc_status)
        {
            DBO_LOG_INFO1(("destroy autocomplete request initiated, "
                           "plugin_type = %d, session_info = 0x%X",
                           plugin_info->plugin_type, session_info));
        }
        else
        {
            ret_status = DP_API_STATUS_NOT_OK;
            DBO_LOG_WARN(("Failed to initiate destroy autocomplete request, "
                          "plugin_type = %d, session_info = 0x%X",
                           plugin_info->plugin_type, session_info));
        }

        ++indx;
        ++plugin_info;
    }

    DBO_LOG_FN_EXIT(ret_status);
    return ret_status;
}

SYSTEM_STATUS DBO_DeletePluginAutoCompleteRecords(void *connmgr_hndl,
                                                DBO_PLUGIN_TYPE plugin_type,
                                                ULONG start_idx,
                                                ULONG end_idx)
{
    return DeletePluginRecords(connmgr_hndl,
                        plugin_type,
                        DBO_CONNMGR_STMT_TYPE_DELETE_SUGGESTIONS,
                        start_idx,
                        end_idx);
}

SYSTEM_STATUS DBO_DeletePluginRecords(void *connmgr_hndl,
                                            DBO_PLUGIN_TYPE plugin_type,
                                            ULONG start_idx,
                                            ULONG end_idx)
{
    return DeletePluginRecords(connmgr_hndl,
                        plugin_type,
                        DBO_CONNMGR_STMT_TYPE_DELETE_SEARCH_RESULTS,
                        start_idx,
                        end_idx);
}

static SYSTEM_STATUS DeletePluginRecords(void *connmgr_hndl,
                                            DBO_PLUGIN_TYPE plugin_type,
                                            DBO_CONNMGR_STMT_TYPE   stmt_type,
                                            ULONG start_idx,
                                            ULONG end_idx)

{
    int             sqlite_status = SQLITE_ERROR;
    char            *err_msg = NULL;
    sqlite3         *db_context = NULL;
    sqlite3_stmt    *delete_stmt_hndl = NULL;
    SYSTEM_STATUS   int_status = DP_API_STATUS_NOT_OK;
    DBO_CONNMGR_DB_CLIENT requesting_client = DBO_CONNMGR_DB_CLIENT_UNDEF;
    DBO_CONNMGR_HNDL db_connmgr_hndl = (DBO_CONNMGR_HNDL)connmgr_hndl;

    DBO_DECLARE_FUNCTION("DBO_DeletePluginRecords");
    DBO_LOG_FN_ENTRY();

    requesting_client = MapDBOPluinTypeToConnMgrType(plugin_type);

    if (DBO_CONNMGR_DB_CLIENT_UNDEF != requesting_client)
    {
        int_status = DBO_CONNMGR_GetWritePrepStmt(db_connmgr_hndl,
                                                  requesting_client,
                                                  stmt_type,
                                                  &db_context,
                                                  &delete_stmt_hndl
                                                 );
    }

    if(DP_API_STATUS_OK == int_status)
    {
        do
        {
            sqlite_status = sqlite3_bind_int(delete_stmt_hndl,
                                             DP_DB_GLOBALSEARCH_DELETE_RESULTS_BIND_START_INDX,
                                             start_idx);

            if(SQLITE_OK != sqlite_status)
            {
                err_msg = (char *)sqlite3_errmsg(db_context);
                DBO_LOG_ERROR(("sqlite3_bind_int failed, status = %u, err_msg = %s",
                                    sqlite_status, err_msg));
                break;
            }

            sqlite_status = sqlite3_bind_int(delete_stmt_hndl,
                                             DP_DB_GLOBALSEARCH_DELETE_RESULTS_BIND_END_INDX,
                                             end_idx);

            if(SQLITE_OK != sqlite_status)
            {
                err_msg = (char *)sqlite3_errmsg(db_context);
                DBO_LOG_ERROR(("sqlite3_bind_int failed, status = %u, err_msg = %s",
                                    sqlite_status, err_msg));
                break;
            }

            sqlite_status = sqlite3_step(delete_stmt_hndl);
            if((SQLITE_OK != sqlite_status) && (SQLITE_DONE != sqlite_status))
            {
                err_msg = (char *)sqlite3_errmsg(db_context);
                DBO_LOG_ERROR(("sqlite3_step failed, status = %u, err_msg = %s",
                                    sqlite_status, err_msg));
                break;
            }
        }while(FALSE);

        DP_SQLITE3_RESET(delete_stmt_hndl);
        DP_SQLITE3_CLEAR_BINDINGS(delete_stmt_hndl);

        DBO_CONNMGR_ReleaseWritePrepStmt(db_connmgr_hndl,
                                         delete_stmt_hndl);
        delete_stmt_hndl = NULL;
        db_context = NULL;

        if ((SQLITE_OK != sqlite_status) && (SQLITE_DONE != sqlite_status))
        {
            int_status = DP_API_STATUS_NOT_OK;
        }
    }
    else
    {
        DBO_LOG_ERROR(("DBO_CONNMGR_GetWritePrepStmt failed, status = 0x%X",
                       int_status));
    }

    DBO_LOG_FN_EXIT(int_status);
    return int_status;
}

static void CheckUTF8ConvRequiredForPPVR(DBO_SEARCH_PLUGIN_INFO *plugin_info)
{
    DBO_SEARCH_PLUGIN_INTERNAL *plugin_internal = &(plugin_info->dbo_plugin_internal);
    GSA_SORT_CRITERIA_LIST *sort_criteria = NULL;
    DBO_PLUGIN_TYPE plugin_type = plugin_info->plugin_type;
    UBYTE loop_count = 0;
    DBO_SEARCH_REQ_SESSION *session_info = (DBO_SEARCH_REQ_SESSION *)plugin_info->dbo_plugin_internal.session_info;

    if (DBO_PLUGIN_TYPE_PPVR == plugin_type)
    {
        /*Since CMDC source results are always getting stored to search DB in UTF8 format, it is required to store PPVR results too in UTF8 format.
        to support alphabetic sorting inside aggregated search listing.*/
        plugin_internal->plugin.ppvr_search_info.is_utf8_conv_reqd = FALSE;
        sort_criteria = &(session_info->sort_criteria);

        for (loop_count = 0; loop_count < sort_criteria->num_sort_criterion; loop_count++)
        {
            if (GSA_RESULT_SORT_FIELD_RESULT_NAME == sort_criteria->criteria[loop_count].field_type)
            {
                plugin_internal->plugin.ppvr_search_info.is_utf8_conv_reqd = TRUE;
                break;
            }
        }
    }

    return;
}

