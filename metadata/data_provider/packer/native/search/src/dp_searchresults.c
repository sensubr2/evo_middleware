/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  Data Provider                                           *
*  Task/Module Name    :  DP interface for Global Search Module           *
*  File Name           :  dp_searchresult.c                                      *
*  Author              :  Satish Ambati                                         *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with Global Search Module         *
*                      :                                                      *
*                                                                             *
******************************************************************************/

/* Std includes */
#include "type.h"

#include <string.h>
#include <stdlib.h>
#include <stdio.h>

/* System common headers */
#include "device.h"
#include "xtv1_037.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apisvm.h"
#include "apicdb.h"
#include "apisienq.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apigui.h"
#include "api_ffs.h"
#include "locator.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apicontext.h"
#include "gsa_types.h"
#include "gsa_api.h"
#include "apirtc.h"

/* cmcf includes */
#include "diag_log.h"
#include "system_common.h"
#include "systemitc_api.h"
#include "systemitc_common.h"
#include "systemutil_common.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemalarm.h"
#include "systemstring.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

#ifdef FEATURE_MEDIA_EXTENDER
#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "naviapi.h"
#endif /* #ifdef FEATURE_MEDIA_EXTENDER */

/* AppEngine specific headers */
#include "appbase.h"
#include "dvbsim.h"
#include "dvbeim.h"
#include "appevent.h"
#include "transportstream.h"
#include "istorage.h"
#include "purchase.h"
#include "xtvsim.h"
#include "globalsearch.h"
#include "applog.h"

#include "sqlite3.h"
#include "system_common.h"
#include "dp_api.h"
#include "dpa_native.h"
#include "dp_internal.h"
#include "cdbconfig.h"
#include "cdbcomn.h"
#include "system_common.h"
#include "dp_api.h"
#include "db_client_api.h"
#include "dp_db_planner.h"
#include "dp_db_event.h"
#include "db_client_api.h"
#include "dbo_plugin_if.h"
#include "dbo_search.h"
#include "dp_gssearch.h"
#include "dp_db_search.h"
#include "dp_searchresults.h"
#include "pkn_query.h"

#include "onsim.h"
#include "favourites.h"
#include "blocked.h"
#include "autofav.h"
#include "profile.h"
#include "servicequery.h"
#include "service_api.h"
#include "dbutil.h"
#include "dbo_db_conn_pool.h"


#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params) EPGE_GLOBALSEARCH_DBG(params)
#else
    #define EPGE_DBG(params)
#endif
//#define EPGE_DBG(params) printf("dp_searchresults.c: DBG %s() %d ", __FUNCTION__, __LINE__); printf params; printf ("\n");
//#define EPGE_ERROR_DBG(params) printf("dp_searchresults.c: ERR %s() %d ", __FUNCTION__, __LINE__); printf params; printf ("\n");

typedef struct _retrieval_query_index_
{
    ULONG   start_row_indx;
    ULONG   end_row_indx;
}RETRIEVAL_QUERY_INDEX;

typedef struct _retrieval_query_bind_params_
{
    ULONG   num_of_rows[2];
    RETRIEVAL_QUERY_INDEX   query_index[GSA_MAX_NUM_OF_PLUGINS][2];
}RETRIEVAL_QUERY_BIND_PARAMS;


static void CalculateRetrievalQueryBindValues(
                                GS_SEARCH_SESSION_INFO      *session_info,
                                RETRIEVAL_QUERY_BIND_PARAMS *retrieval_params,
                                UBYTE                       *num_retrievals_reqd
                               );

static GS_STATUS BindRetrievalQueryParams(
                                GS_SEARCH_SESSION_INFO      *session_info,
                                RETRIEVAL_QUERY_BIND_PARAMS  *retrieval_params,
                                USHORT                      retrieval_param_indx
                               );

static GS_STATUS GetEngineContentTypeFromDBOContentType(
                                        DBO_CONTENT_TYPE    dbo_content_type,
                                        BOOLEAN             is_download_event,
                                        CONTENT_SOURCE_TYPE *engine_content_type
                                       );

#ifdef FEATURE_GSA_PURCHASE_HISTORY
static GS_STATUS GetGlobalSearchPurchaseHistoryContent(GS_SEARCH_SESSION_INFO *p_session_info,
                                                        DP_SEARCH_RESULT_ELEM *result_elem);
#endif

/*Method gets the VOD result elements*/
static GS_STATUS GetGlobalSearchVODContent(_in_ GS_SEARCH_SESSION_INFO *p_session_info,
                                            _in_out_ DP_SEARCH_RESULT_ELEM     *result_elem);

/*Method gets the group result elements*/
static GS_STATUS GetGlobalSearchGroupContent(_in_ GS_SEARCH_SESSION_INFO *p_session_info,
                                             _in_out_ DP_SEARCH_RESULT_ELEM     *result_elem);

/*Method gets the Broadcaster/LTV result elements*/
static GS_STATUS GetGlobalSearchBroadcastContent(_in_ GS_SEARCH_SESSION_INFO *p_session_info,
                                            _in_out_ DP_SEARCH_RESULT_ELEM *result_elem);

#if (defined FEATURE_PPVR_SUPPORT  || defined ENABLE_NPVR_SUPPORT)
static void GetEventResolutionFromResultAttributes(
                        _in_ ULONG                      result_attrib,
                        _out_ XSTREAM_DEFINITION_TYPE   *event_resolution_type
                       );
static GS_STATUS GetGlobalSearchPVRContent(
    GS_SEARCH_SESSION_INFO *p_session_info, DP_SEARCH_RESULT_ELEM *result_elem);
static void printPVRElementInfo(DP_RECORDED_RESULT_ELEM *result);
#endif

static void SearchResult_GetEventDBRetrievalStmt(
                            _in_ GS_SEARCH_SESSION_INFO *session_info,
                            _in_ SERVICE_REF            *srv_ref,
                            _in_out_ sqlite3_stmt       **retrieval_stmt,
                            _out_ PKN_STATEMENT_TYPE    *statement_type);

static void CopyEventsToSearchResult(
                    _in_ sqlite3_stmt               *stmt,
                    _in_ LOCATOR                    *serv_loc,
                    _in_out_ DP_SEARCH_RESULT_ELEM  *result_array,
                    _out_ USHORT                    *list_size);

static void CopyEventsToGridWindowResponse(
                        _in_ sqlite3_stmt           *retrieval_stmt,
                        _in_out_ GRID_SERVICE_INFO   *grid_resp_serv);

static GS_STATUS GetGlobalSearchContentListFromMainDB(
                    _in_ GS_SEARCH_SESSION_INFO *p_session_info,
                    _in_out_ DP_SEARCH_RESULT_ELEM  *result_array);

static void GetSQLReadStmtHandle(GS_SEARCH_SESSION_INFO *session_info, ULONG no_of_aggregated_plugins);

static void AssignPluginRetrievedResults(
                GS_SEARCH_SESSION_INFO *session_info,
                USHORT *plugin_specific_results
                );

static void MapResultAttribFromEFlags(
                    _in_ ULONG e_Flag, _in_out_ ULONG *result_attrib);


static void CalculateRetrievalQueryBindValues(
                                GS_SEARCH_SESSION_INFO      *session_info,
                                RETRIEVAL_QUERY_BIND_PARAMS *retrieval_params,
                                UBYTE                       *num_retrievals_reqd
                               )
{
    ULONG                   total_num_results = 0U;
    ULONG                   request_start_indx = 0U;
    ULONG                   retrieved_count = 0U;
    USHORT                 indx = 0U;
    DBO_SEARCH_REQ_SESSION  *req_session = NULL;

    EPGE_ENTRY_DBG((__FUNCTION__));

    req_session = &(session_info->req_session);
    total_num_results = req_session->search_status_info.info.success.total_num_results;

    EPGE_DBG(("total_num_results = %u, request_start_indx = %u, retrieved_count = %u",
              total_num_results, request_start_indx, retrieved_count));

    while((indx < GSA_MAX_NUM_OF_PLUGINS) &&
        (IS_PLUGIN_TYPE_VALID(session_info->req_session.plugin_info[indx].plugin_type)))
    {
        retrieved_count = req_session->plugin_info[indx].dbo_plugin_internal.retrieved_count;
        if(0 < retrieved_count)
        {
            request_start_indx = req_session->plugin_info[indx].dbo_plugin_internal.start_index;
            if((request_start_indx + retrieved_count) > total_num_results)
            {
                retrieval_params->query_index[indx][0].start_row_indx= DB_SEARCH_ROW_INDEX(req_session->plugin_info[indx].plugin_type, request_start_indx);
                retrieval_params->query_index[indx][0].end_row_indx = DB_SEARCH_ROW_INDEX(req_session->plugin_info[indx].plugin_type, (total_num_results - 1));
                retrieval_params->num_of_rows[0] += ((retrieval_params->query_index[indx][0].end_row_indx -retrieval_params->query_index[indx][0].start_row_indx) + 1);

                retrieval_params->query_index[indx][1].start_row_indx = DB_SEARCH_ROW_INDEX(req_session->plugin_info[indx].plugin_type, 0);
                retrieval_params->query_index[indx][1].end_row_indx = DB_SEARCH_ROW_INDEX(req_session->plugin_info[indx].plugin_type, (((request_start_indx + retrieved_count) - total_num_results) - 1));
                retrieval_params->num_of_rows[1] += (retrieved_count - retrieval_params->num_of_rows[0]);
                *num_retrievals_reqd = 2;

                EPGE_DBG(("1st start_indx = %u, end_indx = %u, limit = %u", retrieval_params->query_index[indx][0].start_row_indx,
                          retrieval_params->query_index[indx][0].end_row_indx, retrieval_params->num_of_rows[0]));
                EPGE_DBG(("2nd start_indx = %u, end_indx = %u, limit = %u", retrieval_params->query_index[indx][1].start_row_indx,
                          retrieval_params->query_index[indx][1].end_row_indx, retrieval_params->num_of_rows[1]));
            }
            else
            {
                retrieval_params->query_index[indx][0].start_row_indx =DB_SEARCH_ROW_INDEX(req_session->plugin_info[indx].plugin_type, request_start_indx);
                retrieval_params->query_index[indx][0].end_row_indx = DB_SEARCH_ROW_INDEX(req_session->plugin_info[indx].plugin_type, ((request_start_indx + retrieved_count) - 1));
                if((retrieved_count + retrieval_params->num_of_rows[0]) > session_info->req_session.retrieval_info.requested_count)
                {
                    retrieval_params->num_of_rows[0] = session_info->req_session.retrieval_info.requested_count;
                }
                else
                {
                    retrieval_params->num_of_rows[0] += retrieved_count;
                }
                *num_retrievals_reqd = 1;

                EPGE_DBG(("1st start_indx = %u, end_indx = %u, limit = %u", retrieval_params->query_index[indx][0].start_row_indx,
                        retrieval_params->query_index[indx][0].end_row_indx, retrieval_params->num_of_rows[0]));
            }
        }
        indx++;
    }
    EPGE_EXIT_DBG((__FUNCTION__));
    return;
}

static GS_STATUS BindRetrievalQueryParams(
                                GS_SEARCH_SESSION_INFO      *session_info,
                                RETRIEVAL_QUERY_BIND_PARAMS  *retrieval_params,
                                USHORT                      retrieval_param_indx
                               )
{
    int         sqlite_status   = SQLITE_ERROR;
    GS_STATUS   ret_status      = GS_STATUS_NOT_OK;
    USHORT      plugin_indx     = 0U;
    USHORT      bind_idx        = 1U;

    EPGE_ENTRY_DBG((__FUNCTION__));

    /* Start index begins with 1 */
    bind_idx = 1;
    while((plugin_indx < GSA_MAX_NUM_OF_PLUGINS) &&
        (IS_PLUGIN_TYPE_VALID(session_info->req_session.plugin_info[plugin_indx].plugin_type)))
    {
        if(0 < session_info->req_session.plugin_info[plugin_indx].dbo_plugin_internal.retrieved_count)
        {
            sqlite_status = sqlite3_bind_int(
                                session_info->retrieval_stmt,
                                 bind_idx,
                                 retrieval_params->query_index[plugin_indx][retrieval_param_indx].start_row_indx
                                );
            if(SQLITE_OK != sqlite_status)
            {
                EPGE_ERROR_DBG(("sqlite3_bind_int failed, sqlite_status = %d", sqlite_status));
                break;
            }
            bind_idx++;
            sqlite_status = sqlite3_bind_int(
                                    session_info->retrieval_stmt,
                                     bind_idx,
                                     retrieval_params->query_index[plugin_indx][retrieval_param_indx].end_row_indx
                                    );

            if(SQLITE_OK != sqlite_status)
            {
                EPGE_ERROR_DBG(("sqlite3_bind_int failed, sqlite_status = %d", sqlite_status));
                break;
            }
            bind_idx++;
        }
        plugin_indx++;
    }
    if(SQLITE_OK != sqlite3_bind_int(session_info->retrieval_stmt,
                                     bind_idx,
                                     retrieval_params->num_of_rows[retrieval_param_indx]
                                    ))
    {
        EPGE_ERROR_DBG(("sqlite3_bind_int failed, sqlite_status = %d", sqlite_status));
    }
    else if (SQLITE_OK == sqlite_status)
    {
        ret_status = GS_STATUS_OK;
    }
    EPGE_EXIT_DBG((__FUNCTION__));
    return ret_status;
}

static void GetSQLReadStmtHandle(GS_SEARCH_SESSION_INFO *session_info,
                    ULONG  no_of_aggregated_plugins)
{
    DBO_CONNMGR_STMT_REQUEST stmt_req = {{0}};

    EPGE_ENTRY_DBG((__FUNCTION__));

    /* If the search query is based on multiple sources then Statement_type will be set to
      * DBO_CONNMGR_STMT_TYPE_RETRIEVE_SEARCH_RESULTS_BY_CRITERIA  to prepare the dynamic
      * query with order criteria to get aggreagted results.
      * Else will use the defined query from dp_db_search.h to retrieve the results
      */
    if (1 < no_of_aggregated_plugins)
    {
        if (DBO_PREVIOUS_PAGE == session_info->req_session.retrieval_info.retrieval_direction)
        {
            stmt_req.is_direction_backward = TRUE;
        }

        stmt_req.stmt_type = DBO_CONNMGR_STMT_TYPE_RETRIEVE_SEARCH_RESULTS_BY_CRITERIA;
        stmt_req.no_of_aggregated_plugins = no_of_aggregated_plugins;
        stmt_req.sort_criteria = session_info->req_session.sort_criteria;
    }
    else
    {
        stmt_req.stmt_type = DBO_CONNMGR_STMT_TYPE_RETRIEVE_SEARCH_RESULTS;
    }

    DBO_CONNMGR_GetReadPrepStmt(session_info->req_session.db_connmgr_hndl,
                    DBO_CONNMGR_DB_CLIENT_APPTASK,
                    &(stmt_req),
                    &(session_info->dbe_db_handle),
                    &(session_info->retrieval_stmt)
                   );

    EPGE_EXIT_DBG((__FUNCTION__));
    return;
}

static GS_STATUS GetEngineContentTypeFromDBOContentType(
                                        DBO_CONTENT_TYPE    dbo_content_type,
                                        BOOLEAN             is_download_event,
                                        CONTENT_SOURCE_TYPE *engine_content_type
                                       )
{
    GS_STATUS   ret_status = GS_STATUS_OK;

    EPGE_ENTRY_DBG((__FUNCTION__));

    switch(dbo_content_type)
    {
        case DBO_CONTENT_TYPE_CMDC_VOD:
        {
            *engine_content_type = CONTENT_SOURCE_TYPE_VOD_ASSET;
            break;
        }

        case DBO_CONTENT_TYPE_CMDC_GROUP:
        {
            *engine_content_type = CONTENT_SOURCE_TYPE_GROUP_ASSET;
            break;
        }

        case DBO_CONTENT_TYPE_CMDC_LTV:
        {
            *engine_content_type = CONTENT_SOURCE_TYPE_BROADCAST_EVENT;
            break;
        }

#ifdef FEATURE_PPVR_SUPPORT
        case DBO_CONTENT_TYPE_PVR_LOCAL:
        {
            *engine_content_type = ((is_download_event) ?
                                    CONTENT_SOURCE_TYPE_DOWNLOADED_EVENT:
                                    CONTENT_SOURCE_TYPE_RECORDED_EVENT
                                   );
            break;
        }

        case DBO_CONTENT_TYPE_PVR_GROUP:
        {
            *engine_content_type = CONTENT_SOURCE_TYPE_GROUP_ASSET;
            break;
        }
#endif

#ifdef ENABLE_NPVR_SUPPORT
        case DBO_CONTENT_TYPE_PPS_PVR:
        {
            *engine_content_type = CONTENT_SOURCE_TYPE_RECORDED_EVENT;
            break;
        }
#endif

#ifdef FEATURE_GSA_PURCHASE_HISTORY
        case DBO_CONTENT_TYPE_HEP_PURCHASE_HISTORY:
        {
            *engine_content_type = CONTENT_SOURCE_TYPE_PURCHASE_HISTORY;
            break;
        }
#endif
        default:
        {
            *engine_content_type = CONTENT_SOURCE_TYPE_UNDEF;
            ret_status = GS_STATUS_NOT_OK;
            break;
        }
    }

    EPGE_DBG(("dbo_content_type = %u, is_download_event = %u, engine_content_type = %u",
               dbo_content_type, is_download_event, *engine_content_type));

    EPGE_EXIT_DBG((__FUNCTION__));
    return ret_status;
}


GS_STATUS SearchResult_PopulateGridWindowEventsFromDB(
                                    GS_SEARCH_SESSION_INFO* session_info,
                                    GRID_WINDOW_RESP*       grid_resp)
{
    int32_t             sqlite_status = SQLITE_ERROR;
    USHORT              indx = 0U;
    GS_STATUS           ret_status = GS_STATUS_OK;
    GRID_SERVICE_INFO   *grid_resp_serv = NULL;
    unsigned long long  service_triplet = 0;
    unsigned long long  min_row_id = 0;
    unsigned long long  max_row_id = 0;
    PKN_STATEMENT_TYPE  statement_type;
    sqlite3_stmt        *retrieval_stmt = NULL;

    EPGE_ENTRY_DBG(("SearchResult_PopulateGridWindowEventsFromDB"));

    grid_resp_serv = grid_resp->grid_resp_serv;

    for(indx = 0U; indx < grid_resp->num_services; indx++)
    {
        grid_resp_serv->no_of_events = 0U;
		sqlite_status = SQLITE_ERROR;

        EPGE_DBG(("SearchResult_PopulateGridWindowEventsFromDB: result_in_db: %d num_serv: %d",
            session_info->req_session.plugin_info[0].dbo_plugin_internal.is_data_from_main_db,
            grid_resp->num_services));
        if(session_info->req_session.plugin_info[0].dbo_plugin_internal.is_data_from_main_db)
        {
            SearchResult_GetEventDBRetrievalStmt(
                                session_info,
                                &(grid_resp_serv->serv_ref),
                                &retrieval_stmt,
                                &statement_type);
            if (NULL != retrieval_stmt)
            {
                sqlite_status = SQLITE_ROW;
                ret_status = GS_STATUS_OK;
            }
        }
        else
        {
            retrieval_stmt = session_info->retrieval_stmt;

            service_triplet = (sqlite_int64)DP_GET_SERVICE_TRIPLET(
                                    grid_resp_serv->serv_ref.original_network_id,
                                    grid_resp_serv->serv_ref.transport_stream_id,
                                    grid_resp_serv->serv_ref.service_id);

            min_row_id = service_triplet << 16;
            max_row_id = min_row_id | 0xFFFF;

            EPGE_DBG(("service_triplet: [%d.%d.%d], min_row_id: %llu, max_row_id: %llu",
                      grid_resp_serv->serv_ref.original_network_id,
                      grid_resp_serv->serv_ref.transport_stream_id,
                      grid_resp_serv->serv_ref.service_id,
                      min_row_id,
                      max_row_id));

            if(SQLITE_OK != (sqlite_status = sqlite3_bind_int64(
                                                retrieval_stmt,
                                                1,
                                                min_row_id)))
            {
                EPGE_ERROR_DBG(("sqlite3_bind_int64(bind_index: 1,failed with 0x%08X param_a: %llu",
                    sqlite_status, min_row_id));
                ret_status = GS_STATUS_NOT_OK;
            }
            else if(SQLITE_OK != (sqlite_status = sqlite3_bind_int64(
                                        retrieval_stmt,
                                        2,
                                        max_row_id)))
            {
                EPGE_ERROR_DBG(("sqlite3_bind_int64(bind_index: 2,failed with 0x%08X param_a: %llu",
                    sqlite_status, max_row_id));

                ret_status = GS_STATUS_NOT_OK;
            }
            else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int(
                                        retrieval_stmt,
                                        3,
                                        session_info->session_handle)))
            {
                EPGE_ERROR_DBG(("sqlite3_bind_int(bind_index: 3,failed with 0x%08X param_a: %lu",
                    sqlite_status, session_info->session_handle));
                ret_status = GS_STATUS_NOT_OK;
            }
            else
            {
                sqlite_status = sqlite3_step(retrieval_stmt);
            }
        }

        if (sqlite_status == SQLITE_ROW)
        {
            CopyEventsToGridWindowResponse(
                    retrieval_stmt, grid_resp_serv);
        }
        else if( SQLITE_DONE == sqlite_status)
        {
            /* reset the stmt incase of no result for the particular service */
            DP_SQLITE3_RESET(retrieval_stmt);
        }
        else
        {
            /* nop */
        }

        if( (session_info->req_session.plugin_info[0].dbo_plugin_internal.is_data_from_main_db) &&
            (NULL != retrieval_stmt))
        {
            PKN_ReleaseStatement(statement_type, retrieval_stmt);
        }

        /* goto next service */
        ++grid_resp_serv;
    }
    EPGE_EXIT_DBG(("SearchResult_PopulateGridWindowEventsFromDB"));
    return ret_status;
}

/***************************** EXTERNAL FUNCTIONS *******************************/
GS_STATUS SearchResult_GetGridItemContentList(
                            _in_ GS_SEARCH_SESSION_INFO     *session_info,
                            _in_ LOCATOR                    *serv_loc,
                            _in_out_ DP_SEARCH_RESULT_ELEM  *result_array,
                            _out_ USHORT                    *list_size)
{
    GS_STATUS           return_status = GS_STATUS_OK;
    int32_t             sqlite_status = SQLITE_ERROR;
    unsigned long long  service_triplet = 0;
    unsigned long long  min_row_id = 0;
    unsigned long long  max_row_id = 0;
    sqlite3_stmt        *retrieval_stmt = NULL;
    PKN_STATEMENT_TYPE  statement_type = PKN_STATEMENT_TYPE_MAX_VALUE;

    if ((NULL == serv_loc) || (NULL == result_array) || (NULL == list_size))
    {
        EPGE_ERROR_DBG(("One of the parameter is NULL  serv_loc: 0x%08X, result_array: 0x%08X, list_size: 0x%08X",
             serv_loc, result_array, list_size));
        return_status = GS_STATUS_INVALID_PARAM;
    }
    else
    {
        EPGE_DBG(("SearchResult_GetGridItemContentList: result_in_db: %d",
            session_info->req_session.plugin_info[0].dbo_plugin_internal.is_data_from_main_db));
        if(session_info->req_session.plugin_info[0].dbo_plugin_internal.is_data_from_main_db)
        {
            SearchResult_GetEventDBRetrievalStmt(
                                session_info,
                                &(serv_loc->loc.srv_ref),
                                &retrieval_stmt,
                                &statement_type);
            if (NULL != retrieval_stmt)
            {
                sqlite_status = SQLITE_ROW;
                return_status = GS_STATUS_OK;
            }
        }
        else
        {
            retrieval_stmt = session_info->retrieval_stmt;

            service_triplet = (sqlite_int64)DP_GET_SERVICE_TRIPLET(
                                    serv_loc->loc.srv_ref.original_network_id,
                                    serv_loc->loc.srv_ref.transport_stream_id,
                                    serv_loc->loc.srv_ref.service_id);

            min_row_id = service_triplet << 16;
            max_row_id = min_row_id | 0xFFFF;

            EPGE_DBG(("service_triplet: %llu [%d.%d.%d], min_row_id: %llu, max_row_id: %llu session_handle: %d",
                service_triplet,
                serv_loc->loc.srv_ref.original_network_id, serv_loc->loc.srv_ref.transport_stream_id,
                serv_loc->loc.srv_ref.service_id, min_row_id, max_row_id,
                session_info->session_handle));

            if (SQLITE_OK != (sqlite_status = sqlite3_bind_int64(
                                                retrieval_stmt,
                                                1,
                                                min_row_id)))
            {
                return_status = GS_STATUS_NOT_OK;
            }
            else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int64(
                                        retrieval_stmt,
                                        2,
                                        max_row_id)))
            {
                return_status = GS_STATUS_NOT_OK;
            }
            else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int(
                                        retrieval_stmt,
                                        3,
                                        session_info->session_handle)))
            {
                return_status = GS_STATUS_NOT_OK;
            }
            else
            {
                sqlite_status = sqlite3_step(retrieval_stmt);
                return_status = GS_STATUS_OK;
            }
        }

        if (sqlite_status == SQLITE_ROW)
        {
            CopyEventsToSearchResult(
                        retrieval_stmt,
                        serv_loc,
                        result_array,
                        list_size);

            if(session_info->req_session.plugin_info[0].dbo_plugin_internal.is_data_from_main_db)
            {
                PKN_ReleaseStatement(statement_type, retrieval_stmt);
            }
        }
        else if( SQLITE_DONE == sqlite_status)
        {
            /* reset the stmt incase of no result for the particular service */
            DP_SQLITE3_RESET(retrieval_stmt);
        }
        else
        {
            /* nop */
        }
    }

    EPGE_DBG(("SearchResult_GetGridItemContentList : return_status[0X%x]", return_status));
    return return_status;
}

GS_STATUS SearchResult_GetGlobalSearchContentList(GS_SEARCH_SESSION_INFO *session_info,
            _in_out_ DP_SEARCH_RESULT_ELEM  *result_array)
{
    GS_STATUS                   status = GS_STATUS_NOT_OK;
    int32_t                     sqlite_status;
    ULONG                       content_indx = 0U;
    unsigned char               *str_ptr = NULL;
    DBO_CONTENT_TYPE            content_type = DBO_CONTENT_TYPE_UNDEF;
    int                         str_length = 0;
    BOOLEAN                     is_download_event = FALSE;
    UBYTE                       indx = 0U;
    RETRIEVAL_QUERY_BIND_PARAMS retrieval_params = {0};
    UBYTE                       num_retrievals_reqd = 0U;
    ULONG                       no_of_aggregated_plugins = 1;
    USHORT                      plugin_specific_results[GSA_MAX_NUM_OF_PLUGINS] = {0};

    EPGE_DBG(("SearchResult_GetGlobalSearchContentList"));

    if(session_info->req_session.plugin_info[0].dbo_plugin_internal.is_data_from_main_db)
    {
        status = GetGlobalSearchContentListFromMainDB(session_info, result_array);
    }
    else
    {
        no_of_aggregated_plugins = DBO_GetAggregationPluginCount(&session_info->req_session);
        GetSQLReadStmtHandle(session_info,no_of_aggregated_plugins);

        CalculateRetrievalQueryBindValues(session_info,
                                          &retrieval_params,
                                          &num_retrievals_reqd
                                         );

        for(indx = 0; indx < num_retrievals_reqd; ++indx)
        {
            status = BindRetrievalQueryParams(session_info,
                                              &(retrieval_params),
                                              indx);

            if(GS_STATUS_OK == status)
            {
                sqlite_status = sqlite3_step(session_info->retrieval_stmt);
                while ( (sqlite_status == SQLITE_ROW) )
                {
                    content_type = sqlite3_column_int(session_info->retrieval_stmt,
                                                    PKN_SEARCH_COL_INDEX_CONTENT_TYPE);
#ifdef FEATURE_PPVR_SUPPORT
                    is_download_event = (BOOLEAN)sqlite3_column_int(session_info->retrieval_stmt,
                                                                PKN_SEARCH_COL_INDEX_IS_DOWNLOAD_EVENT);
#else
                    is_download_event = FALSE;
#endif
                    GetEngineContentTypeFromDBOContentType(content_type,
                                               is_download_event,
                                               &(result_array[content_indx].result_source_type)
                                              );

                    switch(content_type)
                    {
                        case DBO_CONTENT_TYPE_CMDC_VOD:
                            status = GetGlobalSearchVODContent(session_info, &result_array[content_indx]);
                            ++(plugin_specific_results[(DBO_PLUGIN_TYPE_CMDC - 1)]);
                        break;

                        case DBO_CONTENT_TYPE_CMDC_GROUP:
                            status = GetGlobalSearchGroupContent(session_info, &result_array[content_indx]);
                            ++(plugin_specific_results[(DBO_PLUGIN_TYPE_CMDC - 1)]);
                        break;

                        case DBO_CONTENT_TYPE_CMDC_LTV:
                            status = GetGlobalSearchBroadcastContent(session_info, &result_array[content_indx]);
                            ++(plugin_specific_results[(DBO_PLUGIN_TYPE_CMDC - 1)]);
                        break;

#ifdef FEATURE_PPVR_SUPPORT
                        case DBO_CONTENT_TYPE_PVR_LOCAL:
                            status = GetGlobalSearchPVRContent(session_info, &result_array[content_indx]);
                            ++(plugin_specific_results[(DBO_PLUGIN_TYPE_PPVR - 1)]);
                        break;

                        case DBO_CONTENT_TYPE_PVR_GROUP:
                            status = GetGlobalSearchGroupContent(session_info, &result_array[content_indx]);
                            ++(plugin_specific_results[(DBO_PLUGIN_TYPE_PPVR - 1)]);
                        break;
#endif

#ifdef ENABLE_NPVR_SUPPORT
                        case DBO_CONTENT_TYPE_PPS_PVR:
                            status = GetGlobalSearchPVRContent(session_info,
                                            &result_array[content_indx]);
                            ++(plugin_specific_results[(DBO_PLUGIN_TYPE_PPS - 1)]);
                        break;
#endif

#ifdef FEATURE_GSA_PURCHASE_HISTORY
                        case DBO_CONTENT_TYPE_HEP_PURCHASE_HISTORY:
                            status = GetGlobalSearchPurchaseHistoryContent(session_info,
                                        &result_array[content_indx]);
                            ++(plugin_specific_results[(DBO_PLUGIN_TYPE_HEP - 1)]);
                        break;
#endif
                        default:
                        break;
                    }

                    str_ptr = (unsigned char *)sqlite3_column_text(session_info->retrieval_stmt, PKN_SEARCH_COL_INDEX_CONTENT_IDENTIFIER);
                    if(NULL != str_ptr)
                    {
                        EPGE_DBG(("content-identifier = %s\n", str_ptr));
                        APPBASE_GetLocatorFromCU((UBYTE *)str_ptr, &(result_array[content_indx].locator));
                    }

                    str_ptr = (unsigned char *)sqlite3_column_text(session_info->retrieval_stmt, PKN_SEARCH_COL_INDEX_COLLAPSING_LOCATOR);
                    if(NULL != str_ptr)
                    {
                        result_array[content_indx].is_collapsed = TRUE;
                        str_length = sqlite3_column_bytes(session_info->retrieval_stmt, PKN_SEARCH_COL_INDEX_COLLAPSING_LOCATOR);
                        str_length = (str_length > EPGE_MAX_COLLAPSE_ID_LEN -1)?(EPGE_MAX_COLLAPSE_ID_LEN -1):str_length;

                        memcpy(result_array[content_indx].collapsed_info.collapsed_id, str_ptr, str_length);
                    }
                    else
                    {
                        result_array[content_indx].is_collapsed = FALSE;
                    }

                    EPGE_DBG(("co_indx [%lu] rw_idx [%d] title [%s]\n", content_indx, sqlite3_column_int(session_info->retrieval_stmt,PKN_SEARCH_COL_INDEX_ROW_INDX),
                        sqlite3_column_text(session_info->retrieval_stmt, PKN_SEARCH_COL_INDEX_TITLE)));

                    content_indx++;
                    sqlite_status = sqlite3_step(session_info->retrieval_stmt);
                }
                AssignPluginRetrievedResults(session_info,
                                                plugin_specific_results);

                (void)DP_SQLITE3_CLEAR_BINDINGS(session_info->retrieval_stmt);
                (void)DP_SQLITE3_RESET(session_info->retrieval_stmt);

                status = GS_STATUS_OK;
            }
            else
            {
                EPGE_ERROR_DBG(("BindRetrievalQueryParams failed, status = 0x%X", status));
            }
        }

        DBO_CONNMGR_ReleaseReadPrepStmt(session_info->req_session.db_connmgr_hndl,
                                        session_info->retrieval_stmt
                                       );

        session_info->retrieval_stmt = NULL;
        session_info->dbe_db_handle = NULL;
    }

    EPGE_DBG(("SearchResult_GetGlobalSearchContentList : status[0X%x] ", status));
    return status;
}


GS_STATUS SearchResult_GetResultSourceTypeArray(GS_SEARCH_SESSION_INFO *session_info,
                                                _out_ CONTENT_SOURCE_TYPE *source_types,
                                                _out_ BOOLEAN *collapsed_array,
                                                _out_ ULONG *item_type,
                                                _in_  ULONG list_size)
{
    GS_STATUS                   status = GS_STATUS_NOT_OK;
    unsigned char               *str_ptr = NULL;
    int32_t                     sqlite_status;
    ULONG                       content_indx = 0U;
    ULONG                       no_of_aggregated_plugins = 1;
    DBO_CONTENT_TYPE            content_type = DBO_CONTENT_TYPE_UNDEF;
    BOOLEAN                     is_download_event = FALSE;
    UBYTE                       indx = 0U;
    UBYTE                       num_retrievals_reqd = 0U;
    RETRIEVAL_QUERY_BIND_PARAMS retrieval_params = {0};

    EPGE_DBG(("SearchResult_GetResultSourceTypeArray"));

    if (TRUE == session_info->req_session.plugin_info[0].dbo_plugin_internal.is_data_from_main_db)
    {
        /*This hard coded code has to be updated with proper condition check*/
        for(content_indx = 0;
            content_indx < session_info->req_session.search_status_info.info.success.total_num_results;
            content_indx++)
        {
            source_types[content_indx] = CONTENT_SOURCE_TYPE_BROADCAST_EVENT;
        }
        status = GS_STATUS_OK ;

        /*TODO : collapsed_array*/
    }
    else
    {
        no_of_aggregated_plugins = DBO_GetAggregationPluginCount(&session_info->req_session);
        GetSQLReadStmtHandle(session_info,no_of_aggregated_plugins);

        CalculateRetrievalQueryBindValues(session_info,
                                          &retrieval_params,
                                          &num_retrievals_reqd
                                         );

        for(indx = 0; indx < num_retrievals_reqd; ++indx)
        {
            status = BindRetrievalQueryParams(session_info,
                                              &(retrieval_params),
                                              indx);
            if(GS_STATUS_OK == status)
            {
                sqlite_status = sqlite3_step(session_info->retrieval_stmt);

                while ( (sqlite_status == SQLITE_ROW) )
                {
                    content_type = sqlite3_column_int(session_info->retrieval_stmt, PKN_SEARCH_COL_INDEX_CONTENT_TYPE);
#ifdef FEATURE_PPVR_SUPPORT
                    is_download_event = (BOOLEAN)sqlite3_column_int(session_info->retrieval_stmt, PKN_SEARCH_COL_INDEX_IS_DOWNLOAD_EVENT);
#else
                    is_download_event = FALSE;
#endif
                    GetEngineContentTypeFromDBOContentType(content_type,
                                                           is_download_event,
                                                           &(source_types[content_indx])
                                                          );

                    str_ptr = (unsigned char *)sqlite3_column_text(session_info->retrieval_stmt, PKN_SEARCH_COL_INDEX_COLLAPSING_LOCATOR);
                    collapsed_array[content_indx] = ((NULL != str_ptr) ? TRUE : FALSE);

                    content_indx++;
                    sqlite_status = sqlite3_step(session_info->retrieval_stmt);
                }

                (void)DP_SQLITE3_CLEAR_BINDINGS(session_info->retrieval_stmt);
                (void)DP_SQLITE3_RESET(session_info->retrieval_stmt);

                status = GS_STATUS_OK;
            }
        }

        DBO_CONNMGR_ReleaseReadPrepStmt(session_info->req_session.db_connmgr_hndl,
                                        session_info->retrieval_stmt
                                       );
        session_info->retrieval_stmt = NULL;
        session_info->dbe_db_handle = NULL;
    }

    EPGE_DBG(("SearchResult_GetResultSourceTypeArray : status[0X%x] ", status));
    return status;
}


/***************************** STATIC FUNCTIONS *******************************/

static void AssignPluginRetrievedResults(
                GS_SEARCH_SESSION_INFO *session_info,
                USHORT *plugin_specific_results
                )
{
    DBO_SEARCH_PLUGIN_INFO *plugin_info = &(session_info->req_session.plugin_info[0]);
    USHORT plugin_indx = 0;

    while((plugin_indx < GSA_MAX_NUM_OF_PLUGINS) &&
          IS_PLUGIN_TYPE_VALID(plugin_info->plugin_type))
    {
        /* If the request was to fetch next page results, add plugin_specific_results to retreival_offset.
          *.plugin_specific_results :-Number of results that belongs to particular source(CMDC/PPVR) retrieved on previous search
          *.from gloablsearch_db.
         */
        if (DBO_PREVIOUS_PAGE != session_info->req_session.retrieval_info.retrieval_direction)
        {
            plugin_info->retrieval_offset += plugin_specific_results[(plugin_info->plugin_type) - 1];
        }
        plugin_info->retrieved_searchdb_results_count =
                        plugin_specific_results[(plugin_info->plugin_type) - 1];
        ++plugin_indx;
        ++plugin_info;
    }

    return;
}

static GS_STATUS GetGlobalSearchVODContent(GS_SEARCH_SESSION_INFO *p_session_info,
                                            DP_SEARCH_RESULT_ELEM     *result_elem)
{
    GS_STATUS                   status = GS_STATUS_OK;
    DP_ON_DEMAND_RESULT_ELEM    *vod_asset = NULL;
    UBYTE                       *str_ptr = NULL;
    USHORT                      str_length = 0;

    EPGE_DBG(("GetGlobalSearchVODContent"));

    vod_asset = &(result_elem->result_elem.on_demand_result_info);

    str_ptr = (unsigned char *)sqlite3_column_text(p_session_info->retrieval_stmt,PKN_SEARCH_COL_INDEX_TITLE);
    if (NULL != str_ptr)
    {
        APIStrLen(str_ptr,&str_length);
        if(str_length > 0)
        {
            vod_asset->title = (UBYTE*)DP_Malloc(str_length);
            if(NULL != vod_asset->title)
            {
                APIStrCpy(vod_asset->title,str_ptr);
            }
        }
        EPGE_DBG(("GetGlobalSearchVODContent:vod_asset->title : %s\n",vod_asset->title));
        str_length = 0;
    }

    str_ptr = (unsigned char *)sqlite3_column_text(p_session_info->retrieval_stmt,PKN_SEARCH_COL_INDEX_EPISODE_TITLE);
    if (NULL != str_ptr)
    {
        APIStrLen(str_ptr,&str_length);
        if(str_length > 0)
        {
            vod_asset->episode_title = (UBYTE*)DP_Malloc(str_length);
            if(NULL != vod_asset->episode_title)
            {
                APIStrCpy(vod_asset->episode_title,str_ptr);
            }
        }
        EPGE_DBG(("GetGlobalSearchVODContent:vod_asset->episode_title : %s\n",vod_asset->episode_title));
        str_length = 0;
    }

    str_ptr = (unsigned char *)sqlite3_column_text(p_session_info->retrieval_stmt,PKN_SEARCH_COL_INDEX_MEDIA_URI);
    if(NULL != str_ptr)
    {
        str_length = sqlite3_column_bytes(p_session_info->retrieval_stmt,PKN_SEARCH_COL_INDEX_MEDIA_URI);
        str_length = (str_length > EPGE_MAX_THUMBNAIL_URL_LEN -1)?(EPGE_MAX_THUMBNAIL_URL_LEN -1):str_length;

        memcpy(vod_asset->thumbnail_url, str_ptr, str_length);
    }

    vod_asset->main_genre = (UBYTE)sqlite3_column_int(p_session_info->retrieval_stmt,PKN_SEARCH_COL_INDEX_GENRE);
    vod_asset->sub_genre = (UBYTE)sqlite3_column_int(p_session_info->retrieval_stmt,PKN_SEARCH_COL_INDEX_SUB_GENRE);

    vod_asset->parental_rating  = (UBYTE)sqlite3_column_int(p_session_info->retrieval_stmt,PKN_SEARCH_COL_INDEX_PARENTAL_RATING);
    vod_asset->start_time       = (ULONG)sqlite3_column_int(p_session_info->retrieval_stmt,PKN_SEARCH_COL_INDEX_BROADCAST_DATE_TIME);
    vod_asset->exhibition_time  = (ULONG)sqlite3_column_int(p_session_info->retrieval_stmt,PKN_SEARCH_COL_INDEX_EXHIBITION_DATE_TIME);
    vod_asset->group_type       = (ULONG)sqlite3_column_int(p_session_info->retrieval_stmt,PKN_SEARCH_COL_INDEX_GROUP_TYPE);
    vod_asset->content_bits     = (UBYTE)sqlite3_column_int(p_session_info->retrieval_stmt,PKN_SEARCH_COL_INDEX_CONTENT_BITS);
    vod_asset->duration         = (ULONG)sqlite3_column_int(p_session_info->retrieval_stmt,PKN_SEARCH_COL_INDEX_DURATION);
    vod_asset->result_attrib    = (ULONG)sqlite3_column_int(p_session_info->retrieval_stmt,PKN_SEARCH_COL_INDEX_RESULT_ATTRIB);
    vod_asset->star_rating      = (USHORT)sqlite3_column_int(p_session_info->retrieval_stmt,PKN_SEARCH_COL_INDEX_STAR_RATING);
    vod_asset->year_of_release  = sqlite3_column_int(p_session_info->retrieval_stmt,PKN_SEARCH_COL_INDEX_PRODUCTION_YEAR);
    vod_asset->end_time         = vod_asset->start_time + vod_asset->duration;
    vod_asset->rank             = vod_asset->star_rating;

    str_ptr = (unsigned char *)sqlite3_column_text(p_session_info->retrieval_stmt,PKN_SEARCH_COL_INDEX_PARENT_GROUP_IDENTIFER);

    if(NULL != str_ptr)
    {
        APPBASE_GetLocatorFromCU((UBYTE *)str_ptr, &(vod_asset->parent_locator));
    }

    EPGE_DBG(("GetGlobalSearchVODContent : status[0X%x] ", status));
    return status;
}

static GS_STATUS GetGlobalSearchGroupContent(GS_SEARCH_SESSION_INFO *p_session_info,
                                             DP_SEARCH_RESULT_ELEM     *result_elem)
{
    GS_STATUS                   status = GS_STATUS_OK;
    DP_GROUP_CONTENT_RESULT_ELEM    *group_content = NULL;
    unsigned char                   *str_ptr = NULL;
    int                             str_length = 0;

    EPGE_DBG(("GetGlobalSearchGroupContent"));

    group_content = &(result_elem->result_elem.group_content_result_info);

    group_content->parent_group_id = NULL;
    str_ptr = (unsigned char *)sqlite3_column_text(p_session_info->retrieval_stmt,PKN_SEARCH_COL_INDEX_TITLE);

    if (NULL != str_ptr)
    {
        DP_COPY_EVENT_NAME(((char *)group_content->title), (const char *)str_ptr);
    }

    str_ptr = (unsigned char *)sqlite3_column_text(p_session_info->retrieval_stmt,PKN_SEARCH_COL_INDEX_MEDIA_URI);

    if(NULL != str_ptr)
    {
        str_length = sqlite3_column_bytes(p_session_info->retrieval_stmt,PKN_SEARCH_COL_INDEX_MEDIA_URI);
        str_length = (str_length > EPGE_MAX_THUMBNAIL_URL_LEN -1)?(EPGE_MAX_THUMBNAIL_URL_LEN -1):str_length;

        memcpy(group_content->thumbnail_url, str_ptr, str_length);
    }

    group_content->main_genre = (UBYTE)sqlite3_column_int(p_session_info->retrieval_stmt,PKN_SEARCH_COL_INDEX_GENRE);
    group_content->sub_genre = (UBYTE)sqlite3_column_int(p_session_info->retrieval_stmt,PKN_SEARCH_COL_INDEX_SUB_GENRE);
    group_content->parental_rating  = (UBYTE)sqlite3_column_int(p_session_info->retrieval_stmt,PKN_SEARCH_COL_INDEX_PARENTAL_RATING);
    group_content->exhibition_time  = (ULONG)sqlite3_column_int(p_session_info->retrieval_stmt,PKN_SEARCH_COL_INDEX_EXHIBITION_DATE_TIME);
    group_content->group_type       = (ULONG)sqlite3_column_int(p_session_info->retrieval_stmt,PKN_SEARCH_COL_INDEX_GROUP_TYPE);
    group_content->content_bits     = (UBYTE)sqlite3_column_int(p_session_info->retrieval_stmt,PKN_SEARCH_COL_INDEX_CONTENT_BITS);
    group_content->result_attrib    = (ULONG)sqlite3_column_int(p_session_info->retrieval_stmt,PKN_SEARCH_COL_INDEX_RESULT_ATTRIB);
    group_content->star_rating      = (USHORT)sqlite3_column_int(p_session_info->retrieval_stmt,PKN_SEARCH_COL_INDEX_STAR_RATING);
    group_content->year_of_release  = sqlite3_column_int(p_session_info->retrieval_stmt,PKN_SEARCH_COL_INDEX_PRODUCTION_YEAR);
    group_content->rank             = group_content->star_rating;
    group_content->lock_status = (ULONG)sqlite3_column_int(p_session_info->retrieval_stmt,PKN_SEARCH_COL_INDEX_LOCK_STATUS);

#ifdef FEATURE_PPVR_SUPPORT
    group_content->nb_members       = sqlite3_column_int(p_session_info->retrieval_stmt,PKN_SEARCH_COL_INDEX_NUM_GROUP_MEMBERS);
#endif

   str_ptr = (unsigned char *)sqlite3_column_text(p_session_info->retrieval_stmt,PKN_SEARCH_COL_INDEX_CHANNEL_NAME);

    if(NULL != str_ptr)
    {
        str_length = sqlite3_column_bytes(p_session_info->retrieval_stmt,PKN_SEARCH_COL_INDEX_CHANNEL_NAME);
        memset((char *)group_content->channel_name, '\0', DP_MAX_CHANNEL_NAME_LEN);
        memcpy((char *)group_content->channel_name, str_ptr,
               ((str_length >= DP_MAX_CHANNEL_NAME_LEN) ? (DP_MAX_CHANNEL_NAME_LEN - 1): str_length));
    }

    EPGE_DBG(("GetGlobalSearchGroupContent : status[0X%x] ", status));
    return status;
}

static GS_STATUS GetGlobalSearchBroadcastContent(
    GS_SEARCH_SESSION_INFO *p_session_info, DP_SEARCH_RESULT_ELEM *result_elem)
{
    GS_STATUS status = GS_STATUS_OK;
    DP_BROADCAST_RESULT_ELEM *broadcast_event = NULL;
    unsigned char *str_ptr = NULL;
    int str_length = 0;

    EPGE_DBG(("GetGlobalSearchBroadcastContent"));

    broadcast_event = &(result_elem->result_elem.broadcast_result_info);

    str_ptr = (unsigned char *)sqlite3_column_text(p_session_info->retrieval_stmt,PKN_SEARCH_COL_INDEX_TITLE);
    if(NULL != str_ptr)
    {
        DP_COPY_EVENT_NAME(((char *)broadcast_event->title), (const char *)str_ptr);
    }

    str_ptr = (unsigned char *)sqlite3_column_text(p_session_info->retrieval_stmt,PKN_SEARCH_COL_INDEX_EVENT_SYNOPSIS);
    if(NULL != str_ptr)
    {
        str_length = sqlite3_column_bytes(p_session_info->retrieval_stmt,PKN_SEARCH_COL_INDEX_EVENT_SYNOPSIS);
        str_length = (str_length > SYNOPSIS_MAX_SIZE -1)?(SYNOPSIS_MAX_SIZE -1):str_length;
        memcpy(broadcast_event->evt_desc, str_ptr, str_length);
    }

    str_ptr = (unsigned char *)sqlite3_column_text(p_session_info->retrieval_stmt,PKN_SEARCH_COL_INDEX_MEDIA_URI);
    if(NULL != str_ptr)
    {
        str_length = sqlite3_column_bytes(p_session_info->retrieval_stmt,PKN_SEARCH_COL_INDEX_MEDIA_URI);
        str_length = (str_length > EPGE_MAX_THUMBNAIL_URL_LEN -1)?(EPGE_MAX_THUMBNAIL_URL_LEN -1):str_length;
        memcpy(broadcast_event->thumbnail_url, str_ptr, str_length);
    }

    broadcast_event->start_time
        = (ULONG)sqlite3_column_int(p_session_info->retrieval_stmt,PKN_SEARCH_COL_INDEX_BROADCAST_DATE_TIME);
    broadcast_event->result_attrib
        = (ULONG)sqlite3_column_int(p_session_info->retrieval_stmt,PKN_SEARCH_COL_INDEX_RESULT_ATTRIB);
    broadcast_event->duration
        = (ULONG)sqlite3_column_int(p_session_info->retrieval_stmt,PKN_SEARCH_COL_INDEX_DURATION);
    broadcast_event->series_id
        = (ULONG)sqlite3_column_int(p_session_info->retrieval_stmt,PKN_SEARCH_COL_INDEX_SERIES_ID);
    broadcast_event->year_of_release
        = sqlite3_column_int(p_session_info->retrieval_stmt,PKN_SEARCH_COL_INDEX_PRODUCTION_YEAR);
    broadcast_event->exhibition_time
        = (ULONG)sqlite3_column_int(p_session_info->retrieval_stmt,PKN_SEARCH_COL_INDEX_EXHIBITION_DATE_TIME);
    broadcast_event->star_rating
        = (USHORT)sqlite3_column_int(p_session_info->retrieval_stmt,PKN_SEARCH_COL_INDEX_STAR_RATING);


    //price, epg_info_bits, can't be filled now
    broadcast_event->main_genre = (UBYTE)sqlite3_column_int(p_session_info->retrieval_stmt,PKN_SEARCH_COL_INDEX_GENRE);
    broadcast_event->sub_genre = (UBYTE)sqlite3_column_int(p_session_info->retrieval_stmt,PKN_SEARCH_COL_INDEX_SUB_GENRE);
    broadcast_event->content_bits
        = (UBYTE)sqlite3_column_int(p_session_info->retrieval_stmt,PKN_SEARCH_COL_INDEX_USER_NIBBLES);
    broadcast_event->parental_rating
        = (UBYTE)sqlite3_column_int(p_session_info->retrieval_stmt,PKN_SEARCH_COL_INDEX_PARENTAL_RATING);
    broadcast_event->evt_catchup_flag = (broadcast_event->result_attrib & GSA_RESULT_ATTRIB_IS_CATCHUP_AVAILABLE)? TRUE : FALSE;

    EPGE_DBG(("GetGlobalSearchBroadcastContent : status[0X%x] ", status));
    return status;
}

static void CopyEventsToGridWindowResponse(
                        _in_ sqlite3_stmt           *retrieval_stmt,
                        _in_out_ GRID_SERVICE_INFO   *grid_resp_serv)
{
    int32_t             sqlite_status = SQLITE_ROW;
    char *              char_pointer = NULL;
    ULONG               actual_start_time = 0U;
    ULONG               e_Flag = 0U;
    int                 str_length = 0;
    USHORT              num_event_props = 0U;
    USHORT              indx = 0U;
    USHORT              group_type = 0U;
    EVENT_PROPERTY      *event_prop = NULL;
    GRID_EVENT_INFO     *dvb_evt = grid_resp_serv->p_grid_event;

    while(SQLITE_ROW == sqlite_status)
    {
#ifdef SERIES_LINK
        group_type = sqlite3_column_int(retrieval_stmt,
                                    PKN_EVENT_COL_INDEX_GROUP_TYPE);
        /* group_type is wrongly entered as 0 when populated temp db, which has to be corrected */
#if 0
        if(group_type & EMDE_GROUP_SERIES)
#endif
        {
            dvb_evt->event_crid_info->series_id = sqlite3_column_int(retrieval_stmt, PKN_EVENT_COL_INDEX_GROUP_ID);
            dvb_evt->event_crid_info->series_exp_date = sqlite3_column_int(retrieval_stmt, PKN_EVENT_COL_INDEX_GROUP_EXPIRY_DATE);
        }
        if(group_type & EMDE_GROUP_UPID)
        {
            dvb_evt->event_crid_info->upid = sqlite3_column_int(retrieval_stmt, PKN_EVENT_COL_INDEX_UPID);
            dvb_evt->event_crid_info->upid_exp_date = sqlite3_column_int(retrieval_stmt, PKN_EVENT_COL_INDEX_UPID_EXPIRY_DATE);
        }
#endif

        dvb_evt->event_id = sqlite3_column_int(retrieval_stmt, PKN_EVENT_COL_INDEX_EVENT_ID);
        char_pointer = (char *)sqlite3_column_text(retrieval_stmt, PKN_EVENT_COL_INDEX_EVENT_NAME);
        if(NULL != char_pointer)
        {
            DP_COPY_EVENT_NAME(((char *)dvb_evt->event_title), char_pointer);
        }

        char_pointer = (char *)sqlite3_column_text(retrieval_stmt, PKN_EVENT_COL_INDEX_SYNOPSIS);
        if(NULL != char_pointer)
        {
            str_length = sqlite3_column_bytes(retrieval_stmt, PKN_EVENT_COL_INDEX_SYNOPSIS);
            memset((char *)dvb_evt->synopsis, '\0', SYNOPSIS_MAX_SIZE);
            memcpy((char *)dvb_evt->synopsis, char_pointer,
                   ((str_length >= SYNOPSIS_MAX_SIZE) ? (SYNOPSIS_MAX_SIZE - 1): str_length));
        }

        actual_start_time = sqlite3_column_int(retrieval_stmt, PKN_EVENT_COL_INDEX_START_TIME);
        APIAnsiTimeTypeToNdsTime(&actual_start_time, &dvb_evt->start_date_time);
        dvb_evt->event_duration = sqlite3_column_int(retrieval_stmt, PKN_EVENT_COL_INDEX_DURATION);

        dvb_evt->event_rating = sqlite3_column_int(retrieval_stmt, PKN_EVENT_COL_INDEX_PARENTAL_RATING);
        dvb_evt->user_nibble = COMPUTE_GENRE(
            sqlite3_column_int(retrieval_stmt, PKN_EVENT_COL_INDEX_GENRE),
            sqlite3_column_int(retrieval_stmt, PKN_EVENT_COL_INDEX_SUB_GENRE));
        dvb_evt->event_content = sqlite3_column_int(retrieval_stmt, PKN_EVENT_COL_INDEX_USER_NIBBLES);

        e_Flag = sqlite3_column_int(retrieval_stmt, PKN_EVENT_COL_INDEX_FLAGS);

        /* Fill various flags information through private data */
        indx = 0U;
        event_prop = (EVENT_PROPERTY *)(dvb_evt->private_data_byte);
        num_event_props = dvb_evt->private_data_len;

        EPGE_DBG(("event_prop = 0x%X, num_event_props = %d", event_prop, num_event_props));

        while(indx < num_event_props)
        {
            EPGE_DBG(("event_prop_type = %d", event_prop->type));

            switch(event_prop->type)
            {
                case CATCH_UP_AVAILABILITY:
                {
                    event_prop->property_val.bool_val = ((e_Flag & BIT_EVENT_FLAGS_CATCHUP_AVAILABLE_MASK) ?
                                                          TRUE :
                                                          FALSE
                                                         );
                   EPGE_DBG(("CATCH_UP_AVAILABILITY value = %d", event_prop->property_val.bool_val));
                    break;
                }

                case RESTART_AVAILABILITY:
                {
                    event_prop->property_val.bool_val = ((e_Flag & BIT_EVENT_FLAGS_RESTART_AVAILABLE_MASK) ?
                                                          TRUE :
                                                          FALSE
                                                         );
                    EPGE_DBG(("RESTART_AVAILABILITY value = %d", event_prop->property_val.bool_val));
                    break;
                }

                default:
                {
                    EPGE_DBG(("Not filling event_property = %d information", event_prop->type));
                    break;
                }
            }

            ++indx;
            ++event_prop;
        }

        EPGE_DBG(("CopyEventsToGridWindowResponse: INDEX[%d] EID[%ld] SID[%ld]"
            "TID[%ld] NID[%ld] TITLE[%s] Desc[%s] start_time[%d] duration[%ld] rating[%d] "
            "genre[%d] flags[%d]",
         grid_resp_serv->no_of_events, dvb_evt->event_id,
         grid_resp_serv->serv_ref.service_id,
         grid_resp_serv->serv_ref.transport_stream_id,
         grid_resp_serv->serv_ref.original_network_id,
         dvb_evt->event_title, dvb_evt->synopsis,
         actual_start_time, dvb_evt->event_duration,
         dvb_evt->event_rating, dvb_evt->user_nibble, e_Flag));

        ++dvb_evt;
        ++grid_resp_serv->no_of_events;

        sqlite_status = sqlite3_step(retrieval_stmt);
    }
    sqlite_status = DP_SQLITE3_RESET(retrieval_stmt);
    if(SQLITE_OK != sqlite_status)
    {
        /* Ignore the error */
        EPGE_ERROR_DBG(("CopyEventsToGridWindowResponse : sqlite3_reset failed, "
                        "sqlite_status = %d", sqlite_status));
    }

    sqlite_status = DP_SQLITE3_CLEAR_BINDINGS(retrieval_stmt);
    if(SQLITE_OK != sqlite_status)
    {
        /* Ignore the error */
        EPGE_ERROR_DBG(("CopyEventsToGridWindowResponse : sqlite3_clear_bindings failed, "
                        "sqlite_status = %d", sqlite_status));
    }
}

static void CopyEventsToSearchResult(
                    _in_ sqlite3_stmt               *stmt,
                    _in_ LOCATOR                    *serv_loc,
                    _in_out_ DP_SEARCH_RESULT_ELEM  *result_array,
                    _out_ USHORT                    *list_size)
{
    int32_t                     sqlite_status = SQLITE_ROW;
    char                        *char_pointer = NULL;
    USHORT                      no_of_events = 0;
    DP_BROADCAST_RESULT_ELEM    *broadcast_result_info = NULL;
    LOCATOR                     *result_locator = NULL;
    ULONG                       e_Flag = 0;
    USHORT                      group_type = 0;
    ULONG                       num_of_bytes = 0;
    int                         str_length = 0;

    no_of_events = 0;

    while (sqlite_status == SQLITE_ROW)
    {
        broadcast_result_info = &(result_array[no_of_events].result_elem.broadcast_result_info);

        broadcast_result_info = &(result_array[no_of_events].result_elem.broadcast_result_info);
        result_locator = &(result_array[no_of_events].locator);
#ifdef SERIES_LINK
        group_type = sqlite3_column_int(stmt, PKN_EVENT_COL_INDEX_GROUP_TYPE);
        if (group_type & EMDE_GROUP_SERIES)
        {
            broadcast_result_info->series_id = sqlite3_column_int(stmt, PKN_EVENT_COL_INDEX_GROUP_ID);
        }
#endif
        result_locator->loc_type = LOCATOR_TYPE_DVB_EVENT;
        result_locator->loc.evt_ref.event_id = sqlite3_column_int(stmt, PKN_EVENT_COL_INDEX_EVENT_ID);
        result_locator->loc.evt_ref.service_id= serv_loc->loc.srv_ref.service_id;
        result_locator->loc.evt_ref.transport_stream_id= serv_loc->loc.srv_ref.transport_stream_id;
        result_locator->loc.evt_ref.original_network_id= serv_loc->loc.srv_ref.original_network_id;

        num_of_bytes = (ULONG)sqlite3_column_bytes(stmt, PKN_EVENT_COL_INDEX_CONTENT_IDENTIFIER);
        if (num_of_bytes > 0)
        {
            char_pointer = (char *)sqlite3_column_text(stmt, PKN_EVENT_COL_INDEX_CONTENT_IDENTIFIER);
            if (NULL != char_pointer)
            {
                strncpy((char *)result_locator->content_identifier, char_pointer, EPGE_MAX_LOCATOR_URI_LENGTH - 1);
                result_locator->content_identifier[EPGE_MAX_LOCATOR_URI_LENGTH - 1] = '\0';
            }
        }

        char_pointer = (char*)sqlite3_column_text(stmt, PKN_EVENT_COL_INDEX_EVENT_NAME);
        if (NULL != char_pointer)
        {
            DP_COPY_EVENT_NAME(((char *)broadcast_result_info->title), char_pointer);
        }

        char_pointer = (char *)sqlite3_column_text(stmt, PKN_EVENT_COL_INDEX_SYNOPSIS);
        if (NULL != char_pointer)
        {
            str_length = sqlite3_column_bytes(stmt, PKN_EVENT_COL_INDEX_SYNOPSIS);
            memset((char *)broadcast_result_info->evt_desc, '\0', SYNOPSIS_MAX_SIZE);
            memcpy((char *)broadcast_result_info->evt_desc, char_pointer,
                   ((str_length >= SYNOPSIS_MAX_SIZE) ? (SYNOPSIS_MAX_SIZE - 1): str_length));
        }

        broadcast_result_info->duration = sqlite3_column_int(stmt, PKN_EVENT_COL_INDEX_DURATION);

        /*DVBEvent expects the duration in millisecond*/
        broadcast_result_info->duration = broadcast_result_info->duration * 1000;
        broadcast_result_info->start_time = sqlite3_column_int(stmt, PKN_EVENT_COL_INDEX_START_TIME);
        broadcast_result_info->parental_rating = sqlite3_column_int(stmt, PKN_EVENT_COL_INDEX_PARENTAL_RATING);

        broadcast_result_info->main_genre = sqlite3_column_int(stmt, PKN_EVENT_COL_INDEX_GENRE);
        broadcast_result_info->sub_genre = sqlite3_column_int(stmt, PKN_EVENT_COL_INDEX_SUB_GENRE);

        /* content_bits contains ppv+mulatiLang+fecm+userNibble information */
        broadcast_result_info->content_bits = sqlite3_column_int(stmt, PKN_EVENT_COL_INDEX_USER_NIBBLES);
        broadcast_result_info->epg_info_bits = sqlite3_column_int(stmt, PKN_EVENT_COL_INDEX_EPG_INFO_BITS);
#ifdef PROGRAM_ID_LINKED_TO_DVBEVENT
        broadcast_result_info->program_id_linked_to_dvbevent = sqlite3_column_int(stmt, PKN_EVENT_COL_INDEX_PROGRAM_ID_LINKED_TO_DVBEVENT);
#else
        broadcast_result_info->program_id_linked_to_dvbevent = 0;
#endif

        e_Flag = sqlite3_column_int(stmt, PKN_EVENT_COL_INDEX_FLAGS);
        if (e_Flag & BIT_EVENT_FLAGS_CATCHUP_AVAILABLE_MASK)
        {
            broadcast_result_info->evt_catchup_flag = (UBYTE)TRUE;
        }

        MapResultAttribFromEFlags(e_Flag, &broadcast_result_info->result_attrib);

        /*Bydefualt source type is BROADCAST, and its filled in Java*/
        result_array[no_of_events].result_source_type = CONTENT_SOURCE_TYPE_BROADCAST_EVENT;

        EPGE_DBG(("CopyEventsToSearchResult : INDEX[%d] EID[%ld] SID[%ld]"
            "TID[%ld] NID[%ld] TITLE[%s] Desc[%s] start_day[%d] col_start_time[%d] start_time[%d] duration[%ld] rating[%d] "
            "genre[%d] evt_catchup_flag[%d] row_id[%llu]",
         no_of_events, result_locator->loc.evt_ref.event_id,
         result_locator->loc.evt_ref.service_id,
         result_locator->loc.evt_ref.transport_stream_id,
         result_locator->loc.evt_ref.original_network_id,
         broadcast_result_info->title, broadcast_result_info->evt_desc,
         sqlite3_column_int(stmt, PKN_EVENT_COL_INDEX_START_DAY),
         sqlite3_column_int(stmt, PKN_EVENT_COL_INDEX_START_TIME),
         broadcast_result_info->start_time, broadcast_result_info->duration,
         broadcast_result_info->parental_rating, broadcast_result_info->main_genre,
         broadcast_result_info->evt_catchup_flag,
         sqlite3_column_int64(stmt, PKN_EVENT_COL_INDEX_ROW_ID)));

        no_of_events++;
        sqlite_status = sqlite3_step(stmt);
    }
    *list_size = no_of_events;

    if (SQLITE_OK != (sqlite_status = DP_SQLITE3_RESET(stmt)))
    {
        /* Ignore the error */
        EPGE_ERROR_DBG(("CopyEventsToSearchResult : sqlite3_clear_bindings failed, "
                        "sqlite_status = %d", sqlite_status));
    }
    if (SQLITE_OK != (sqlite_status = DP_SQLITE3_CLEAR_BINDINGS(stmt)))
    {
        /* Ignore the error */
        EPGE_ERROR_DBG(("CopyEventsToSearchResult : sqlite3_clear_bindings failed, "
                        "sqlite_status = %d", sqlite_status));
    }

    EPGE_DBG(("CopyEventsToSearchResult : list_size[%d]", *list_size));
}

static void SearchResult_GetEventDBRetrievalStmt(
                            _in_ GS_SEARCH_SESSION_INFO *session_info,
                            _in_ SERVICE_REF            *srv_ref,
                            _in_out_ sqlite3_stmt       **retrieval_stmt,
                            _out_ PKN_STATEMENT_TYPE    *statement_type)
{
    PKN_STATEMENT_TYPE      pkn_statement_type = 0;
    int32_t                 start_db_day = 0;
    int32_t                 end_db_day;
    GLOBAL_SEARCH_FILTER    *gs_filter = NULL;
    DBO_SEARCH_REQ_SESSION  *session_req_info = NULL;
    PKN_GRID_EVENT_FILTER   grid_event_filter = {{0}, 0};
    SYSTEM_STATUS           system_status = DP_API_STATUS_NOT_OK;
    ULONG  event_count = 0;

    if(NULL != session_info)
    {
        session_req_info = session_info->req_session.plugin_info[0].dbo_plugin_internal.session_info;
        if(NULL != session_req_info)
        {
            gs_filter = &(session_req_info->filter.gs_filter);
            grid_event_filter.start_ansi_time = gs_filter->start_time;
            grid_event_filter.end_ansi_time = gs_filter->end_time;

            getDBDayForGrid(
                        grid_event_filter.start_ansi_time,
                        grid_event_filter.end_ansi_time,
                        &start_db_day,
                        &end_db_day);

            pkn_statement_type = PKN_GetStatementType(start_db_day,end_db_day);

            if(gs_filter->search_type == GSA_SEARCH_TYPE_NORMAL_SEARCH)
            {
                   event_count = session_req_info->retrieval_info.info.success.retrieved_count;
            }
            else
            {
                    event_count = gs_filter->max_events;
            }

            if (event_count > SYSTEM_MAX_NUM_DVB_EVENT_CACHE)
            {
                grid_event_filter.number_of_events = SYSTEM_MAX_NUM_DVB_EVENT_CACHE;
            }
            else
            {
                grid_event_filter.number_of_events = event_count;
            }
            memcpy(&grid_event_filter.serv_ref, srv_ref, sizeof(SERVICE_REF));

            if (SYSTEM_STATUS_IS_OK(system_status = PKN_CheckAndGetStatement(
                    pkn_statement_type, (void *)(&grid_event_filter), retrieval_stmt)))
            {
                *statement_type = pkn_statement_type;
            }
            else
            {
                *retrieval_stmt = NULL;
            }
        }
    }
}
static GS_STATUS GetGlobalSearchContentListFromMainDB(
                    _in_ GS_SEARCH_SESSION_INFO *p_session_info,
                    _in_out_ DP_SEARCH_RESULT_ELEM  *result_array)
{
    GS_STATUS           status = GS_STATUS_NOT_OK;
    USHORT              list_size = 0U;
    sqlite3_stmt        *retrieval_stmt = NULL;
    PKN_STATEMENT_TYPE  statement_type = PKN_STATEMENT_TYPE_MAX_VALUE;

    if ((p_session_info != NULL) && (result_array != NULL))
    {
        SearchResult_GetEventDBRetrievalStmt(
                            p_session_info,
                            &(p_session_info->req_session.filter.gs_filter.locator->loc.srv_ref),
                            &retrieval_stmt,
                            &statement_type);
        if (NULL != retrieval_stmt)
        {
            CopyEventsToSearchResult(
                            retrieval_stmt,
                            p_session_info->req_session.filter.gs_filter.locator,
                            result_array,
                            &list_size);
            PKN_ReleaseStatement(statement_type, retrieval_stmt);
            status = GS_STATUS_OK;
        }
    }
    EPGE_DBG(("GetGlobalSearchContentListFromMainDB : status[0X%x] ", status));
    return status;
}

#ifdef FEATURE_GSA_PURCHASE_HISTORY
static GS_STATUS GetGlobalSearchPurchaseHistoryContent(GS_SEARCH_SESSION_INFO *p_session_info, DP_SEARCH_RESULT_ELEM *result_elem)
{
    GS_STATUS  status = GS_STATUS_OK;
    DP_PURCHASE_HISTORY_RESULT_ELEM *purchase_history_result_info;
    unsigned char *str_ptr = NULL;

    purchase_history_result_info = &result_elem->result_elem.purchase_history_result_info;

    str_ptr = (unsigned char *)sqlite3_column_text(p_session_info->retrieval_stmt, PKN_SEARCH_COL_INDEX_TITLE);
    if (NULL != str_ptr)
    {
        DP_COPY_EVENT_NAME(((char *)&purchase_history_result_info->content_name[0]),((const char *)str_ptr));
    }

    str_ptr = (unsigned char *)sqlite3_column_text(p_session_info->retrieval_stmt, PKN_SEARCH_COL_INDEX_PRICE);
    if (NULL != str_ptr)
    {
        strncpy(((char *)&purchase_history_result_info->price[0]),((const char *) str_ptr), sizeof(purchase_history_result_info->price));
        purchase_history_result_info->price[sizeof(purchase_history_result_info->price) - 1] = '\0';
    }

    purchase_history_result_info->purchase_date = sqlite3_column_int(p_session_info->retrieval_stmt, PKN_SEARCH_COL_INDEX_PURCHASE_DATE);
    purchase_history_result_info->expiry_date   = sqlite3_column_int(p_session_info->retrieval_stmt, PKN_SEARCH_COL_INDEX_EXPIRATION_DATE_TIME);
    return (status);
}
#endif

#if (defined FEATURE_PPVR_SUPPORT  || defined ENABLE_NPVR_SUPPORT)
static void GetEventResolutionFromResultAttributes(
                        _in_ ULONG                      result_attrib,
                        _out_ XSTREAM_DEFINITION_TYPE   *event_resolution_type
                       )
{
    EPGE_ENTRY_DBG(("GetEventResolutionFromResultAttributes"));

    if(result_attrib & GSA_RESULT_ATTRIB_SD)
    {
        *event_resolution_type = XSTREAM_DEFINITION_TYPE_VIDEO_SD;
    }
    else if(result_attrib & GSA_RESULT_ATTRIB_HD)
    {
        *event_resolution_type = XSTREAM_DEFINITION_TYPE_VIDEO_HD;
    }
    else if(result_attrib & GSA_RESULT_ATTRIB_3D)
    {
        *event_resolution_type = XSTREAM_DEFINITION_TYPE_VIDEO_3D;
    }
    else if(result_attrib & GSA_RESULT_ATTRIB_UHD_4K)
    {
        *event_resolution_type = XSTREAM_DEFINITION_TYPE_VIDEO_UHD_4K;
    }
    else
    {
        *event_resolution_type = XSTREAM_DEFINITION_TYPE_UNDEF;
    }

    EPGE_DBG(("result_attrib = 0x%X, event_resolution_type = %d",
              result_attrib, *event_resolution_type));

    EPGE_EXIT_DBG(("GetEventResolutionFromResultAttributes"));;
    return;
}


static GS_STATUS GetGlobalSearchPVRContent(
                            GS_SEARCH_SESSION_INFO *p_session_info, DP_SEARCH_RESULT_ELEM *result_elem)
{
    GS_STATUS               status = GS_STATUS_OK;
    DP_RECORDED_RESULT_ELEM *recorded_event = NULL;
    unsigned char           *str_ptr = NULL;
    int                     str_length = 0;
    sqlite3_int64           event_triplet = 0;
    DVB_EVENT_REF           event_ref = {0};

    EPGE_DBG(("GetGlobalSearchPVRContent"));

    recorded_event = &(result_elem->result_elem.recorded_result_info);

    str_ptr = (unsigned char *)sqlite3_column_text(p_session_info->retrieval_stmt,PKN_SEARCH_COL_INDEX_TITLE);

    EPGE_DBG(("GetGlobalSearchPVRContent media title[%s]",str_ptr));
    if(NULL != str_ptr)
    {
        DP_COPY_EVENT_NAME(((char *)recorded_event->title),((const char *) str_ptr));
    }

    str_ptr = (unsigned char *)sqlite3_column_text(p_session_info->retrieval_stmt,PKN_SEARCH_COL_INDEX_MEDIA_URI);

    EPGE_DBG(("GetGlobalSearchPVRContent media uri[%s]",str_ptr));
    if(NULL != str_ptr)
    {
        str_length = sqlite3_column_bytes(p_session_info->retrieval_stmt,PKN_SEARCH_COL_INDEX_MEDIA_URI);
        str_length = (str_length > EPGE_MAX_THUMBNAIL_URL_LEN -1)?(EPGE_MAX_THUMBNAIL_URL_LEN -1):str_length;
        memcpy(recorded_event->thumbnail_url, str_ptr, str_length);
    }

    str_ptr = (unsigned char *)sqlite3_column_text(p_session_info->retrieval_stmt,PKN_SEARCH_COL_INDEX_CHANNEL_NAME);

    EPGE_DBG(("GetGlobalSearchPVRContent channel name[%s]",str_ptr));
    if(NULL != str_ptr)
    {
        str_length = sqlite3_column_bytes(p_session_info->retrieval_stmt,PKN_SEARCH_COL_INDEX_CHANNEL_NAME);
        memset((char *)recorded_event->channel_name, '\0', DP_MAX_CHANNEL_NAME_LEN);
        memcpy((char *)recorded_event->channel_name, str_ptr,
               ((str_length >= DP_MAX_CHANNEL_NAME_LEN) ? (DP_MAX_CHANNEL_NAME_LEN - 1): str_length));
    }

    recorded_event->recorded_time
        = (ULONG)sqlite3_column_int(p_session_info->retrieval_stmt,PKN_SEARCH_COL_INDEX_RECORD_TIME);
    recorded_event->sch_duration
        = (ULONG)sqlite3_column_int(p_session_info->retrieval_stmt,PKN_SEARCH_COL_INDEX_DURATION);
    recorded_event->sch_start_time
        = (ULONG)sqlite3_column_int(p_session_info->retrieval_stmt,PKN_SEARCH_COL_INDEX_BROADCAST_DATE_TIME);
    recorded_event->expiration_date_time
        = (ULONG)sqlite3_column_int(p_session_info->retrieval_stmt,PKN_SEARCH_COL_INDEX_EXPIRATION_DATE_TIME);

    event_triplet
        = sqlite3_column_int64(p_session_info->retrieval_stmt,PKN_SEARCH_COL_INDEX_EVENT_LOCATOR);
    DP_GET_EVENT_REF(event_triplet, (&event_ref));

    recorded_event->channel_locator.service_id = event_ref.service_id;
    recorded_event->channel_locator.transport_stream_id = event_ref.transport_stream_id;;
    recorded_event->channel_locator.original_network_id = event_ref.original_network_id;

    EPGE_DBG(("GetGlobalSearchPVRContent channel locator [%d.%d.%d]",event_ref.service_id,event_ref.transport_stream_id,
                                                event_ref.original_network_id));

    recorded_event->channel_number
        = (ULONG)sqlite3_column_int(p_session_info->retrieval_stmt,PKN_SEARCH_COL_INDEX_CHANNEL_NO);
    recorded_event->result_attrib
        = (ULONG)sqlite3_column_int(p_session_info->retrieval_stmt,PKN_SEARCH_COL_INDEX_RESULT_ATTRIB);

    GetEventResolutionFromResultAttributes(recorded_event->result_attrib,
                                           &(recorded_event->event_resolution_type)
                                          );

    recorded_event->duration
        = (ULONG)sqlite3_column_int(p_session_info->retrieval_stmt,PKN_SEARCH_COL_INDEX_RECORD_DURATION);
    recorded_event->series_id
        = (ULONG)sqlite3_column_int(p_session_info->retrieval_stmt,PKN_SEARCH_COL_INDEX_SERIES_ID);
    recorded_event->year_of_release
        = sqlite3_column_int(p_session_info->retrieval_stmt,PKN_SEARCH_COL_INDEX_PRODUCTION_YEAR);
    recorded_event->exhibition_time
        = (ULONG)sqlite3_column_int(p_session_info->retrieval_stmt,PKN_SEARCH_COL_INDEX_EXHIBITION_DATE_TIME);
    recorded_event->star_rating
        = (USHORT)sqlite3_column_int(p_session_info->retrieval_stmt,PKN_SEARCH_COL_INDEX_STAR_RATING);
    recorded_event->main_genre
        = (UBYTE)sqlite3_column_int(p_session_info->retrieval_stmt,PKN_SEARCH_COL_INDEX_GENRE);
    recorded_event->sub_genre
        = (UBYTE)sqlite3_column_int(p_session_info->retrieval_stmt,PKN_SEARCH_COL_INDEX_SUB_GENRE);
    recorded_event->content_bits
        = (UBYTE)sqlite3_column_int(p_session_info->retrieval_stmt,PKN_SEARCH_COL_INDEX_CONTENT_BITS);
    recorded_event->parental_rating
        = (UBYTE)sqlite3_column_int(p_session_info->retrieval_stmt,PKN_SEARCH_COL_INDEX_PARENTAL_RATING);
    recorded_event->booking_priority
        = (ULONG)sqlite3_column_int(p_session_info->retrieval_stmt,PKN_SEARCH_COL_INDEX_BOOKING_PRIORITY);
    recorded_event->booking_time
        = (ULONG)sqlite3_column_int(p_session_info->retrieval_stmt,PKN_SEARCH_COL_INDEX_BOOKING_TIME);
    recorded_event->booking_type
        = (UBYTE)sqlite3_column_int(p_session_info->retrieval_stmt,PKN_SEARCH_COL_INDEX_BOOKING_TYPE);
    recorded_event->content_classification_type
        = (UBYTE)sqlite3_column_int(p_session_info->retrieval_stmt,PKN_SEARCH_COL_INDEX_CONTENT_CLS_TYPE);
    recorded_event->content_status
        = (UBYTE)sqlite3_column_int(p_session_info->retrieval_stmt,PKN_SEARCH_COL_INDEX_CONTENT_STATUS);
    recorded_event->is_download_event
        = (UBYTE)sqlite3_column_int(p_session_info->retrieval_stmt,PKN_SEARCH_COL_INDEX_IS_DOWNLOAD_EVENT);
    recorded_event->remind_status
        = (UBYTE)sqlite3_column_int(p_session_info->retrieval_stmt,PKN_SEARCH_COL_INDEX_REMIND_STATUS);
    recorded_event->record_status
        = (UBYTE)sqlite3_column_int(p_session_info->retrieval_stmt,PKN_SEARCH_COL_INDEX_RECORD_STATUS);
    recorded_event->download_status
        = (UBYTE)sqlite3_column_int(p_session_info->retrieval_stmt,PKN_SEARCH_COL_INDEX_DOWNLOAD_BOOKING_STATUS);
    if(recorded_event->is_download_event)
    {
        recorded_event->disk_estimated_size
            = (BOOLEAN)sqlite3_column_int(p_session_info->retrieval_stmt,PKN_SEARCH_COL_INDEX_ACTUAL_SIZE);
        recorded_event->result_justification
            = (BOOLEAN)sqlite3_column_int(p_session_info->retrieval_stmt,PKN_SEARCH_COL_INDEX_RESULT_JUSTIFICATION);
    }
    recorded_event->is_viewed
        = (BOOLEAN)sqlite3_column_int(p_session_info->retrieval_stmt,PKN_SEARCH_COL_INDEX_IS_VIEWED);
    recorded_event->is_resident
        = (BOOLEAN)sqlite3_column_int(p_session_info->retrieval_stmt,PKN_SEARCH_COL_INDEX_IS_RESIDENT);
    recorded_event->service_type
        = (UBYTE)sqlite3_column_int(p_session_info->retrieval_stmt,PKN_SEARCH_COL_INDEX_SERVICE_TYPE);
    recorded_event->suspended_reason_code
        = (UBYTE)sqlite3_column_int(p_session_info->retrieval_stmt,PKN_SEARCH_COL_INDEX_SUSPEND_REASON);
    recorded_event->record_reason_code
        = (ULONG)sqlite3_column_int(p_session_info->retrieval_stmt,PKN_SEARCH_COL_INDEX_RECORD_REASON_CODE);
    recorded_event->offer_type
        = (UBYTE)sqlite3_column_int(p_session_info->retrieval_stmt,PKN_SEARCH_COL_INDEX_OFFER_TYPE);
    str_ptr = (unsigned char *)sqlite3_column_text(p_session_info->retrieval_stmt,PKN_SEARCH_COL_INDEX_PARENT_GROUP_IDENTIFER);
    if(NULL != str_ptr)
    {
        APPBASE_GetLocatorFromCU((UBYTE *)str_ptr, &(recorded_event->parent_locator));
    }
    printPVRElementInfo(recorded_event);

    EPGE_DBG(("GetGlobalSearchPVRContent : status[0X%x] ", status));
    return status;
}

static void MapResultAttribFromEFlags(
                    _in_ ULONG e_Flag, _in_out_ ULONG *result_attrib)
{
    /*Currently only restart and catchup_available field are been maped. In future
    this can be extend on need basis.*/
    if (e_Flag & BIT_EVENT_FLAGS_RESTART_AVAILABLE_MASK)
    {
        *result_attrib |= GSA_RESULT_ATTRIB_IS_RESTART;
    }

    if (e_Flag & BIT_EVENT_FLAGS_CATCHUP_AVAILABLE_MASK)
    {
        *result_attrib |= GSA_RESULT_ATTRIB_IS_CATCHUP_AVAILABLE;
    }
}

static void printPVRElementInfo(DP_RECORDED_RESULT_ELEM *result)
{

    EPGE_DBG(("printPVRElementInfo Result START -------->"));
    EPGE_DBG(("result 0x%x", result));
    EPGE_DBG(("Title: [%x] Title Value %.*s", result->title,MAX_STRING_LEN,result->title));
    EPGE_DBG(("Thumbnail URL: [%x] Thumb Nail url %.*s", result->thumbnail_url,MAX_STRING_LEN,result->thumbnail_url));
    EPGE_DBG(("Channel Name: [%x] Channel Name Value %.*s", result->channel_name,MAX_STRING_LEN, result->channel_name));
    EPGE_DBG(("channel_locator[0x%x, 0x%x, 0x%x]", result->channel_locator.service_id,
        result->channel_locator.transport_stream_id,
        result->channel_locator.original_network_id));
    EPGE_DBG(("Recorded Time: [%lu]", result->recorded_time));
    EPGE_DBG(("Event Attributes: [%x]", result->result_attrib));
    EPGE_DBG(("SeriesId: [%u]", result->series_id));
    EPGE_DBG(("Recorded Duration: [%u]", result->duration));
    EPGE_DBG(("Price: [%u]", result->price));
    EPGE_DBG(("Year Of Release: [%u]", result->year_of_release));
    EPGE_DBG(("disk_estimated_size: [%u]", result->disk_estimated_size));
    EPGE_DBG(("Scheduled Start Time: [%u]", result->sch_start_time));
    EPGE_DBG(("Scheduled Duration: [%u]", result->sch_duration));
    EPGE_DBG(("Expiration Time: [%u]", result->expiration_date_time));
    EPGE_DBG(("Exbhibition time: [%lu]", result->exhibition_time));
    EPGE_DBG(("booking_priority: [%lu]", result->booking_priority));
    EPGE_DBG(("booking_time: [%lu]", result->booking_time));
    EPGE_DBG(("star_rating: [%lu]", result->star_rating));
    EPGE_DBG(("Channel Number: [%d]", result->channel_number));
    EPGE_DBG(("Event Resolution Type: [%d]", result->event_resolution_type));
    EPGE_DBG(("Booking Type: [%u]", result->booking_type));
    EPGE_DBG(("service_type: [%u]", result->service_type));
    EPGE_DBG(("content_classification_type: [%u]", result->content_classification_type));
    EPGE_DBG(("content_status: [%u]", result->content_status));
    EPGE_DBG(("remind_status: [%d]", result->remind_status));
    EPGE_DBG(("record_status: [%d]", result->record_status));
    EPGE_DBG(("download_status: [%d]", result->download_status));
    EPGE_DBG(("Info Bits: [%x]", result->epg_info_bits));
    EPGE_DBG(("Main Genre: [%u]", result->main_genre));
    EPGE_DBG(("Sub Genre: [%u]", result->sub_genre));
    EPGE_DBG(("Content Bits: [%u]", result->content_bits));
    EPGE_DBG(("Parental Rating: [%u]", result->parental_rating));
    EPGE_DBG(("Viewed: [%d]", result->is_viewed));
    EPGE_DBG(("Stored: [%d]", result->is_resident));
    EPGE_DBG(("is_download_event: [%d]", result->is_download_event));
    EPGE_DBG(("suspended_reason_code: [%d]", result->suspended_reason_code));
    EPGE_DBG(("record_reason_code: [%d]", result->record_reason_code));
    EPGE_DBG(("record_reason_code: [%d]", result->offer_type));
    EPGE_DBG(("printPVRElementInfo Result END -------->"));
}
#endif

