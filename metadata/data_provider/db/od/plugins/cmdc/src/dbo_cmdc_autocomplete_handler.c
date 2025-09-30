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
*  File Name           : dbo_cmdc_autocomplete_handler.c
*  Author              : Dilip Kumar
*  Creation Date       :
*
*  Description         : Implementation of CMDC-Plugin Auto-Complete handlers.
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
#include "dp_db_event.h"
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
#include "pkn_query.h"

#include "device.h"
#include "apisvm.h"


#include "locator.h"
#include "service_common.h"

#include "db_client_api.h"
#include "appbase.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "service_api.h"
#include "blocked.h"
#include "client_cfg.h"
#include "appbase.h"
#include "transportstream.h"
#include "onsim.h"
#include "favourites.h"
#include "dvbsim.h"
#include "storage.h"
#include "autofav.h"
#include "profile.h"
#include "servicequery.h"
#include "dbutil.h"
#include "dp_db_autocomplete.h"
#include "dbo_db_conn_pool.h"


extern void DBO_CMDC_AutoCompleteResponseCb(CMDC_API_Notify_Response_t  *response);


/**
 * Static function prototypes
 */
static void DeleteAutoCompleteRecords(
                                DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info
                               );


/**
 * Function implementations
 */
static void DeleteAutoCompleteRecords(
                                DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info
                               )
{
    int                     sqlite_status = SQLITE_ERROR;
    char                    *err_msg = NULL;
    sqlite3                 *db_context = NULL;
    sqlite3_stmt            *delete_stmt = NULL;
    SYSTEM_STATUS           int_status = DP_API_STATUS_NOT_OK;
    DBO_SEARCH_REQ_SESSION  *session_info = NULL;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    session_info = plugin_int_info->session_info;

    DBO_DeletePluginAutoCompleteRecords(session_info->db_connmgr_hndl,
                            DBO_PLUGIN_TYPE_CMDC,
                            DB_SEARCH_ROW_INDEX(DBO_PLUGIN_TYPE_CMDC, 0),
                            DB_SEARCH_ROW_INDEX(DBO_PLUGIN_TYPE_CMDC, PLUGIN_MAX_RESULTS));

    int_status = DBO_CONNMGR_GetWritePrepStmt(session_info->db_connmgr_hndl,
                                               DBO_CONNMGR_DB_CLIENT_CMDC_PLUGIN,
                                               DBO_CONNMGR_STMT_TYPE_DELETE_NEXTCHARS,
                                               &db_context,
                                               &delete_stmt
                                              );
     if(DP_API_STATUS_OK == int_status)
     {
         sqlite_status = sqlite3_step(delete_stmt);
         if((SQLITE_OK != sqlite_status) && (SQLITE_DONE != sqlite_status))
         {
             err_msg = (char *)sqlite3_errmsg(db_context);
             DBO_CMDC_LOG_ERROR(("sqlite3_step failed, status = %u, err_msg = %s",
                                 sqlite_status, err_msg));
         }

         DBO_CONNMGR_ReleaseWritePrepStmt(session_info->db_connmgr_hndl, delete_stmt);
         delete_stmt = NULL;
     }
     else
     {
         DBO_CMDC_LOG_ERROR(("DBO_CONNMGR_GetWritePrepStmt failed, connmgr_hndl = 0x%X",
                             session_info->db_connmgr_hndl));
     }

    DBO_CMDC_LOG_FN_EXIT(0);
    return;
}


void DBO_CMDC_ProcessStartAutocompleteRequest(void   *handler_param)
{
    DBO_CMDC_SEARCH_INFO                    *cmdc_search_info = NULL;
    DBO_SEARCH_REQ_SESSION                  *session_info = NULL;
    DBO_SEARCH_PLUGIN_INFO                  *plugin_info = NULL;
    CMDC_API_Retrieval_Type_t               retrieval_type = CMDC_API_RETRIEVAL_TYPE_UNDEF;
    DBO_SEARCH_PLUGIN_INTERNAL              *plugin_int_info = NULL;
    CMDC_API_Request_Config_Params_t        config_params = {0};
    DBO_PLUGIN_PL_START_AUTOCOMPLETE_REQ    *payload = handler_param;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    if(NULL != payload)
    {
        plugin_info = payload->plugin_info;
        plugin_int_info = &(plugin_info->dbo_plugin_internal);
        session_info = plugin_int_info->session_info;
        cmdc_search_info = &(plugin_int_info->plugin.cmdc_search_info);

        DBO_CMDC_LOG_INFO1(("session_info = 0x%X, plugin_info = 0x%X",
                            session_info, plugin_info));

        if(DBO_SEARCH_STATUS_UNDEF == plugin_int_info->search_status)
        {
            CMDC_API_Create_RequestHandle(g_dbo_cmdc_client_hndl,
                                          &(cmdc_search_info->cmdc_request_handle)
                                         );
        }
        else
        {
            DeleteAutoCompleteRecords(plugin_int_info);
        }

        DBO_CMDC_AutoCompleteSetFilterParams(&(session_info->filter.as_filter),
                                     cmdc_search_info->cmdc_request_handle,
                                     plugin_info->content_type,
                                     &retrieval_type
                                    );

        config_params.reqId = retrieval_type;
        config_params.prop_collection_handle = CMDC_API_INVALID_PROPERTY_COLLECTION_HANDLE;
        config_params.prop_set_id = NULL;
        config_params.user_tag = (CMDC_API_UserTag)plugin_info;
        config_params.callback = DBO_CMDC_AutoCompleteResponseCb;

        CMDC_API_Configure_Request(cmdc_search_info->cmdc_request_handle,
                                   CMDC_API_REQUEST_CONFIG_PARAMS,
                                   &config_params);

        CMDC_API_Perform_Request(cmdc_search_info->cmdc_request_handle);

        DBO_CMDC_SetSearchReqAlarm(session_info->filter.as_filter.ac_filter.timeout,
                                   plugin_info
                                  );

        plugin_int_info->stop_status = DBO_SEARCH_STOP_STATUS_UNDEF;
        plugin_int_info->search_status = DBO_SEARCH_STATUS_IN_PROGRESS;
        DBO_SearchPluginAsyncNotifyCallback(DBO_SEARCH_PLUGIN_ASYNC_EVENT_SEARCH_STATUS,
                                            plugin_info);
    }

    DBO_CMDC_LOG_FN_EXIT(0);
    return;
}


void DBO_CMDC_ProcessStopAutocompleteRequest(void   *handler_param)
{
    DBO_CMDC_SEARCH_INFO                *cmdc_search_info = NULL;
    DBO_SEARCH_STOP_STATUS              stop_status = DBO_SEARCH_STOP_STATUS_UNDEF;
    DBO_SEARCH_PLUGIN_INFO              *plugin_info = NULL;
    DBO_SEARCH_PLUGIN_INTERNAL          *plugin_int_info = NULL;
    DBO_PLUGIN_PL_STOP_AUTOCOMPLETE_REQ *payload = handler_param;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    if(NULL != payload)
    {
        plugin_info = payload->plugin_info;
        plugin_int_info = &(plugin_info->dbo_plugin_internal);
        cmdc_search_info = &(plugin_int_info->plugin.cmdc_search_info);

        if(DBO_SEARCH_STATUS_IN_PROGRESS == plugin_int_info->search_status)
        {
            /* Cancel alarm if it is active. */
            if(SYSTEMALARM_HANDLE_ILLEGAL != cmdc_search_info->alarm_hdl)
            {
                (void)SYSTEMALARM_Cancel(cmdc_search_info->alarm_hdl);
                cmdc_search_info->alarm_hdl = SYSTEMALARM_HANDLE_ILLEGAL;
            }

            CMDC_API_Cancel_Request(cmdc_search_info->cmdc_request_handle);

            plugin_int_info->search_status = DBO_SEARCH_STATUS_STOPPED;
            stop_status = DBO_SEARCH_STOP_STATUS_SUCCESS;
        }
        else if((DBO_SEARCH_STATUS_SUCCESS == plugin_int_info->search_status) ||
                (DBO_SEARCH_STATUS_FAILED == plugin_int_info->search_status) ||
                (DBO_SEARCH_STATUS_TIMEDOUT == plugin_int_info->search_status)
               )
        {
            /* we can't stop auto-complete at this point */
            stop_status = DBO_SEARCH_STOP_STATUS_FAILED;
        }
        else
        {
            /* Ideally we shouldn't be in this state */
            stop_status = DBO_SEARCH_STOP_STATUS_FAILED;
        }

        plugin_int_info->stop_status = stop_status;
        DBO_SearchPluginAsyncNotifyCallback(DBO_SEARCH_PLUGIN_ASYNC_EVENT_STOP_STATUS,
                                            plugin_info);
    }

    DBO_CMDC_LOG_FN_EXIT(0);
    return;
}


void DBO_CMDC_ProcessDestroyAutocompleteRequest(void   *handler_param)
{
    DBO_CMDC_SEARCH_INFO                    *search_info = NULL;
    DBO_SEARCH_PLUGIN_INTERNAL              *plugin_int_info = NULL;
    DBO_PLUGIN_PL_DESTROY_AUTOCOMPLETE_REQ  *payload = handler_param;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    if(NULL != payload)
    {
        plugin_int_info = &(payload->plugin_info->dbo_plugin_internal);
        search_info = &(plugin_int_info->plugin.cmdc_search_info);

        DeleteAutoCompleteRecords(plugin_int_info);

        DBO_CMDC_DestroyCmdcRequest(search_info);

        plugin_int_info->search_status = DBO_SEARCH_STATUS_UNDEF;
        plugin_int_info->stop_status = DBO_SEARCH_STOP_STATUS_UNDEF;
        plugin_int_info->destroy_status = DBO_SEARCH_DESTROY_STATUS_SUCCESS;

        DBO_SearchPluginAsyncNotifyCallback(DBO_SEARCH_PLUGIN_ASYNC_EVENT_DESTROY_STATUS,
                                            payload->plugin_info);
    }

    DBO_CMDC_LOG_FN_EXIT(0);
    return;
}

