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
*  Project Name        :  Data Provider                                       *
*  Task/Module Name    :  DP interface for Global Search Module               *
*  File Name           :  dp_globalsearch.c                                   *
*  Author              :  Satish Ambati                                       *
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
#include "ucos.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apisvm.h"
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

/* Navigator */
#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "naviapi.h"

/* Girgit */
#include "gimtypes.h"

/* Nvram*/
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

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
#include "gsinternal.h"
#include "applog.h"
#include "parental.h"
#include "videoguard.h"
#include "states.h"
#include "onsim.h"
#include "apirtc.h"
#include "favourites.h"
#include "cablescan.h"
#include "xtvcontrol.h"
#include "xtvappinit.h"
#include "girgitmanageradapter.h"
#include "remotebook.h"
#include "streamstate.h"
#include "simonitoring.h"
#include "housekeeping.h"
#include "storage.h"
#include "autofav.h"
#include "epgads.h"
#include "dlna.h"

#include "blocked.h"
#include "biss.h"
#include "profile.h"

#include "lpsapi_common.h"

#include "servicequery.h"
#include "gshistory.h"

/* cmcf includes */
#include "diag_log.h"
#include "system_common.h"
#include "systemitc_api.h"
#include "systemitc_common.h"
#include "systemutil_common.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemalarm.h"

#include "event_db.h"
#include "dp_api.h"
#include "dp_db_search.h"
#include "dp_db_planner.h"
#include "dbo_plugin_if.h"
#include "dbo_search.h"
#include "dbo_cfg.h"

/* Internal Includes */
#include "sqlite3.h"
#include "pkr_init.h"
#include "dp_event.h"
#include "pkr_task.h"
#include "dp_db_planner.h"
#include "dp_gssearch.h"
#include "dp_searchresults.h"

#include "pkn_query.h"
#include "dp_internal.h"
#include "gsa.h"
#include "dp_gsautocomplete.h"
#include "dp_acresults.h"
#include "dbo_search_handler.h"
#include "dbo_db_conn_pool.h"
#include "gridquery.h"


#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params) EPGE_GLOBALSEARCH_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

#define PREPARE_STATEMENT_MAX_LENGTH    (2048)
#define INVALID_SESSION_INDEX           (0xFFFF)
#define IS_FILTER_SET(high_mask, low_mask, filter)   (\
                        ((FILTER_MASK(high_mask, low_mask) & filter) == filter) \
                        )

#define IS_BIT_SET(a, b)    ((a & b) == b)

/* Macro to indicate the Base value for conversion */
#define DECIMAL_BASE               (10)

#define IS_PLUGIN_TYPE_VALID(plugin_type)   (\
                    ((plugin_type > DBO_PLUGIN_TYPE_UNDEF) && \
                     (plugin_type < DBO_PLUGIN_TYPE_LAST)) \
                    )

/* The active session info list */
static GS_SEARCH_SESSION_INFO_LIST f_active_gs_session_list;

static GS_AUTOCOMPLETE_SESSION_INFO_LIST f_active_gs_ac_session_list;

/***************************** STATIC FUNCTION DECLARATIONS *******************************/

/* Method gets search session info matching given session handle */
static GS_SEARCH_SESSION_INFO *GetGlobalSearchSessionUsingHandle(
                                                _in_    ULONG   session_handle
                                               );

static GS_AUTOCOMPLETE_SESSION_INFO *GetAutoCompleteSessionUsingHandle(
                                                    _in_ ULONG  session_handle
                                                   );

/* Method allocates one free global search session */
static GS_SEARCH_SESSION_INFO *GetFreeGlobalSearchSession(void);

static GS_AUTOCOMPLETE_SESSION_INFO *GetFreeAutoCompleteSession(void);

static void ReleaseAutoCompleteSession(
                                GS_AUTOCOMPLETE_SESSION_INFO    *session_info
                               );

static void SetAutocompleteSearchParameters(
                            _in_ AUTOCOMPLETE_SEARCH_FILTER     *filter,
                            _in_ UBYTE                          *search_string,
                            _in_ GS_AUTOCOMPLETE_SESSION_INFO   *session_info
                           );

static SYSTEM_STATUS AutocompleteNotifyStatusClbk(_in_ void *session_info,
                                                  _in_ DBO_SEARCH_ASYNC_EVENT event);

static SYSTEM_STATUS RestartAutocompleteRequest(
                                AUTOCOMPLETE_SEARCH_FILTER      *filter,
                                UBYTE                           *search_string,
                                GS_AUTOCOMPLETE_SESSION_INFO    *session_info
                               );

/*Method handles retrieval of search results. */
static GS_STATUS HandleRetrieveSearch(GS_SEARCH_SESSION_INFO    *session_info,
                                      ULONG                     retrieval_flag,
                                      ULONG                     num_of_elements,
                                      LONG                      skip_count
                                     );

/* Method handles start search operations, this is called on reciving SEARCH_OPERATION_START event.*/
static GS_STATUS SearchStartOperationHandler(AP_PL_SEARCH_STATUS_EVENT* start_pl);

/* Method handles stop search operations, this is called on reciving SEARCH_OPERATION_STOP event.*/
static GS_STATUS SearchStopOperationHandler(AP_PL_SEARCH_STOP_EVENT* stop_pl);

/* Method handles search retrieve operations, this is called on reciving SEARCH_OPERATION_LIST_RETRIEVE event.*/
static GS_STATUS SearchRetrieveOperationHandler(AP_PL_SEARCH_RETRIEVE_EVENT* retrieve_pl);

/* Method handles destroy search operations, this is called on reciving AUTOCOMPLETE_OPERATION_DESTROY event.*/
static GS_STATUS SearchCloseOperationHandler(AP_PL_SEARCH_CLOSE_EVENT* close_pl);

static GS_STATUS AutoCompleteStartOperationHandler(
                                AP_PL_AUTOCOMPLETE_START_EVENT  *start_payload
                               );

static GS_STATUS AutoCompleteStopOperationHandler(
                                AP_PL_AUTOCOMPLETE_STOP_EVENT   *stop_payload
                               );

static GS_STATUS AutoCompleteDestroyOperationHandler(
                            AP_PL_AUTOCOMPLETE_DESTROY_EVENT    *destroy_payload
                           );

/*Method notifies search status to application.*/
static void NotifySearchStatus(_in_ SEARCH_STATUS           status,
                               _in_ GS_SEARCH_SESSION_INFO  *session_info
                              );

/*Method notifies autocomplete status to application.*/
static void NotifyAutoCompleteStatus( _in_ SEARCH_STATUS status,
                                      _in_ GS_AUTOCOMPLETE_SESSION_INFO *ac_session_info);

/*Method generates session handles which is latter used for identifies the session info.*/
static ULONG GenerateUniqueSessionHandle(void);

/*Method sets application passed search filter and sort criteria in static variable.*/
static void SetGlobalSearchParameters(_in_  GLOBAL_SEARCH_FILTER    *filter,
                                      _in_  GSA_SORT_CRITERIA_LIST  *sort_criteria,
                                      _in_  GS_SEARCH_SESSION_INFO  *session_info
                                     );

/*Method free up the cache on destorying session.*/
static void FreeSearchFilterResource(GS_SEARCH_SESSION_INFO *session_info);

static SYSTEM_STATUS StartAutocompleteRequest(GS_AUTOCOMPLETE_SESSION_INFO *session_info);

/*Methos makes the search request.*/
static GS_STATUS CreateSearchRequest(GLOBAL_SEARCH_FILTER   *filter,
                                     GS_SEARCH_SESSION_INFO *session_info
                                    );

static SYSTEM_STATUS GridWindowSearchNotifyClbk(
                                        void                    *session_info,
                                        DBO_SEARCH_ASYNC_EVENT  event
                                       );

static SYSTEM_STATUS SearchNotifyStatusClbk(void *db_session_info,
                                            DBO_SEARCH_ASYNC_EVENT event);

/*Method is being invoked on retrieve results callback.*/
static SYSTEM_STATUS SearchRetrieveResultsCallback(void *user_cookie,
                                                   DBO_SEARCH_ASYNC_EVENT event);

static GS_STATUS PrepareFiltersGridWindowRequest(
                                GS_SEARCH_SESSION_INFO          *session_info,
                                GRID_SI_QUERY_REQUEST_FILTER    *request_filter
                                );

static void PrepareSortCriteriaGridWindowRequest(
                                GS_SEARCH_SESSION_INFO          *session_info,
                                GRID_SI_QUERY_REQUEST_FILTER    *request_filter
                               );

static GS_STATUS CreateSearchOOBRequest(GLOBAL_SEARCH_FILTER    *filter,
                                        GS_SEARCH_SESSION_INFO  *session_info
                                       );

static STATUS SetClientIDFilter(GLOBAL_SEARCH_FILTER    *filter);

/*Method makes search request with OD for non grid request.*/
static GS_STATUS CreateGlobalSearchRequest(GLOBAL_SEARCH_FILTER     *filter,
                                           GS_SEARCH_SESSION_INFO   *session_info
                                          );

static BOOLEAN CheckAndSelectSource(
                                ULONG                       source_supported,
                                ULONG                       origin_supported,
                                ULONG                       source_requested,
                                CONTENT_ORIGIN_FILTER_LIST  *origin_filter_list
                               );

#ifdef FEATURE_PPVR_SUPPORT
static BOOLEAN CheckAndSelectPPVRPlugin(
                                ULONG                       source_requested,
                                UBYTE                       result_element_type,
                                CONTENT_ORIGIN_FILTER_LIST  *origin_filter_list,
                                DBO_SEARCH_PLUGIN_INFO      *plugin_info
                               );
#endif  /* FEATURE_PPVR_SUPPORT */

#ifdef FEATURE_GSA_PURCHASE_HISTORY
static BOOLEAN CheckAndSelectHEPPlugin(
                                ULONG                       source_requested,
                                CONTENT_ORIGIN_FILTER_LIST  *origin_filter_list,
                                DBO_SEARCH_PLUGIN_INFO      *plugin_info
                               );
#endif  /* FEATURE_HEP_SUPPORT */

#ifdef ENABLE_NPVR_SUPPORT
static BOOLEAN CheckAndSelectPPSPlugin(
                                ULONG                       source_requested,
                                UBYTE                       result_element_type,
                                CONTENT_ORIGIN_FILTER_LIST  *origin_filter_list,
                                DBO_SEARCH_PLUGIN_INFO      *plugin_info
                               );
#endif

static BOOLEAN CheckAndSelectCMDCPlugin(
                                ULONG                       source_requested,
                                UBYTE                       result_element_type,
                                CONTENT_ORIGIN_FILTER_LIST  *origin_filter_list,
                                DBO_SEARCH_PLUGIN_INFO      *plugin_info
                               );

static BOOLEAN CheckAndSelectPlugins(
                                ULONG                       source_requested,
                                UBYTE                       result_element_type,
                                CONTENT_ORIGIN_FILTER_LIST  *origin_filter_list,
                                DBO_SEARCH_PLUGIN_INFO      *plugin_info
                               );

static GS_STATUS SetAndNotifySessionRetrievalInfo(
                            _in_ DBO_SEARCH_RETRIEVAL_INFO      *retrieval_info,
                            _in_ GSA_OPERATION_HANDLE           session_handle,
                            _in_ DBO_SEARCH_RETRIEVAL_STATUS    status,
                            _in_ ULONG                          temp_start_index,
                            _in_ ULONG                          retrieved_count);

#ifdef FEATURE_GLOBAL_SEARCH


/***************************** EXTERNAL FUNCTIONS *******************************/
GS_STATUS ENGAPIGlobalSearchStart(_in_ GLOBAL_SEARCH_FILTER     *filter,
                                  _in_ GSA_SORT_CRITERIA_LIST   *sort_criteria,
                                  _out_ ULONG                   *search_handle
                                 )
{
    GS_STATUS               ret_status = GS_STATUS_NOT_OK;
    GLOBAL_SEARCH_FILTER    *global_search_filter = NULL;
    GS_SEARCH_SESSION_INFO  *session_info = NULL;

    EPGE_ENTRY_DBG((__FUNCTION__));

    if((NULL == filter) ||
       (NULL == search_handle) ||
       (NULL == sort_criteria) ||
       (0U == sort_criteria->num_sort_criterion)
      )
    {
        EPGE_ERROR_DBG(("Invalid parameters passed"));
        return GS_STATUS_INVALID_PARAM;
    }

    /* Get the available slot in active session list */
    session_info = GetFreeGlobalSearchSession();
    if(NULL != session_info)
    {
        SetGlobalSearchParameters(filter,
                                  sort_criteria,
                                  session_info
                                 );

        global_search_filter = &(session_info->req_session.filter.gs_filter);
        ret_status = CreateSearchRequest(global_search_filter,
                                         session_info
                                        );
        if(GS_STATUS_OK == ret_status)
        {
            *search_handle = session_info->session_handle;
            EPGE_DBG(("CreateSearchRequest is succesful, search_handle = 0x%lX",
                      *search_handle));
        }
        else
        {
            session_info->session_handle = GSA_INVALID_HANDLE;
            EPGE_ERROR_DBG(("CreateSearchRequest failed, status = 0x%X",
                             ret_status));
        }
    }
    else
    {
        ret_status = GS_STATUS_NUM_OF_SESSIONS_EXCEEDED;
        EPGE_ERROR_DBG(("Unable to get free global search session"));
    }

    EPGE_EXIT_DBG((__FUNCTION__));
    return ret_status;
}


GS_STATUS ENGAPIGlobalSearchStop(_in_ ULONG search_handle)
{
    STATUS                      int_status = ERROR;
    GS_STATUS                   ret_status = GS_STATUS_NOT_OK;
    GS_SEARCH_SESSION_INFO      *session_info = NULL;
    AP_PL_GLOBALSEARCH_EVENT    payload = {0};

    EPGE_ENTRY_DBG((__FUNCTION__));

    session_info = GetGlobalSearchSessionUsingHandle(search_handle);
    if(NULL != session_info)
    {
        payload.search_operation = SEARCH_OPERATION_STOP;
        payload.data.pl_search_status.param_bag = 0;
        payload.data.pl_search_status.response.search_status = GSA_SEARCH_STOP_SUCCESS;
        payload.data.pl_search_status.session_handle = search_handle;

        int_status = APISendSelfEvent(AP_EV_MISC_GLOBAL_SEARCH_EVENT,
                                      &payload,
                                      sizeof(AP_PL_GLOBALSEARCH_EVENT)
                                     );
        if(OK == int_status)
        {
            session_info->is_session_stopped =TRUE;
            ret_status = GS_STATUS_OK;
            EPGE_DBG(("StopSearch event posted to AppTask, search_handle = 0x%lX",
                      search_handle));
        }
        else
        {
            EPGE_ERROR_DBG(("SEARCH_OPERATION_STOP event posting failed, "
                            "search_handle = 0x%lX", search_handle));
        }
    }
    else
    {
        EPGE_ERROR_DBG(("Unable fo find valid search session with "
                        "search_handle = 0x%lX", search_handle));
    }

    EPGE_EXIT_DBG((__FUNCTION__));
    return ret_status;
}


GS_STATUS ENGAPIGlobalSearchDestroy(_in_ ULONG  search_handle)
{
    STATUS                      os_status = ERROR;
    GS_STATUS                   ret_status = GS_STATUS_NOT_OK;
    SYSTEM_STATUS               dbo_status = DP_API_STATUS_NOT_OK;
    GS_SEARCH_SESSION_INFO      *session_info = NULL;
    AP_PL_GLOBALSEARCH_EVENT    payload = {0};

    EPGE_ENTRY_DBG((__FUNCTION__));

    session_info = GetGlobalSearchSessionUsingHandle(search_handle);
    if(NULL != session_info)
    {
        if ((DBO_PLUGIN_TYPE_UNDEF != session_info->req_session.plugin_info[0].plugin_type) &&
            (FALSE == session_info->req_session.plugin_info[0].dbo_plugin_internal.is_data_from_main_db))
        {
            session_info->req_session.async_callback = SearchNotifyStatusClbk;

            dbo_status = DBO_DestroySearchRequest(&(session_info->req_session));
            if(DP_API_STATUS_OK == dbo_status)
            {
                session_info->is_session_destroyed = TRUE;
                ret_status = GS_STATUS_OK;
                EPGE_DBG(("DestroySearch request sent to ODMgr, search_handle = 0x%lX",
                          search_handle));
            }
            else
            {
                EPGE_ERROR_DBG(("DBO_DestroySearchRequest failed, status = 0x%X, "
                                "search_handle = 0x%lX", dbo_status, search_handle));
            }
        }
        else
        {
            payload.search_operation = SEARCH_OPERATION_DESTROY;
            payload.data.pl_search_close.session_handle = search_handle;
            payload.data.pl_search_close.status = GSA_SEARCH_CLOSE_SUCCESS;

            os_status = APISendSelfEvent(AP_EV_MISC_GLOBAL_SEARCH_EVENT,
                                         &payload,
                                         sizeof(AP_PL_GLOBALSEARCH_EVENT)
                                        );
            if(OK == os_status)
            {
                session_info->is_session_destroyed = TRUE;
                ret_status = GS_STATUS_OK;
                EPGE_DBG(("DestroySearch event posted to AppTask, "
                          "search_handle = 0x%lX", search_handle));
            }
            else
            {
                EPGE_ERROR_DBG(("SEARCH_OPERATION_DESTROY event posting failed, "
                                "search_handle = 0x%lX", search_handle));
            }
        }
    }
    else
    {
        EPGE_ERROR_DBG(("Unable fo find valid search session with "
                        "search_handle = 0x%lX", search_handle));
    }

    EPGE_EXIT_DBG((__FUNCTION__));
    return ret_status;
}


GS_STATUS ENGAPIGlobalSearchRetrieveResults(_in_ ULONG  session_handle,
                                            _in_ ULONG  num_of_elements,
                                            _in_ ULONG  retrieval_flag,
                                            _in_ LONG   skip_count
                                           )
{
    GS_STATUS               ret_status = GS_STATUS_NOT_OK;
    GS_SEARCH_SESSION_INFO  *session_info = NULL;

    EPGE_ENTRY_DBG((__FUNCTION__));

    EPGE_DBG(("search_handle = 0x%lX, num_of_elements = %lu, retrieval_flag = %lu, "
              "skip_count = %ld", session_handle, num_of_elements, retrieval_flag,
              skip_count));
    session_info = GetGlobalSearchSessionUsingHandle(session_handle);
    if(NULL != session_info)
    {
        if(TRUE == session_info->is_retrieval_in_progress)
        {
            ret_status = GS_STATUS_LIST_RETRIEVAL_IN_PROGRESS;
            EPGE_ERROR_DBG(("Previous retrieval in progress, can't honor new request, "
                            "search_handle = 0x%lX", session_handle));
        }
        else
        {
           ret_status = HandleRetrieveSearch(session_info,
                                             retrieval_flag,
                                             num_of_elements,
                                             skip_count
                                            );
        }
    }
    else
    {
        EPGE_ERROR_DBG(("Unable fo find valid search session with "
                        "search_handle = 0x%lX", session_handle));
    }

    EPGE_EXIT_DBG((__FUNCTION__));
    return ret_status;
}


GS_STATUS ENGAPIGlobalSearchExpandResults(_in_ UBYTE    *search_language,
                                          _in_ ULONG    session_handle,
                                          _in_ UBYTE    *collapse_id,
                                          _in_ ULONG    source
                                         )
{
    EPGE_ENTRY_DBG((__FUNCTION__));

    EPGE_ERROR_DBG(("Deprecated API, and is not implemented in EVO-DB"));

    EPGE_EXIT_DBG((__FUNCTION__));
    return GS_STATUS_NOT_SUPPORTED;
}


GS_STATUS ENGAPIGlobalSearchGetResultCount(_in_ ULONG   search_handle,
                                           _out_ ULONG  *num_of_elements
                                          )
{
    GS_STATUS               ret_status = GS_STATUS_NOT_OK;
    GLOBAL_SEARCH_FILTER    *search_filter = NULL;
    DBO_SEARCH_STATUS_INFO  *search_status_info = NULL;
    GS_SEARCH_SESSION_INFO  *session_info = NULL;

    EPGE_ENTRY_DBG((__FUNCTION__));

    if((GSA_INVALID_HANDLE == search_handle) ||
       (NULL == num_of_elements)
      )
    {
        EPGE_ERROR_DBG(("Invalid parameters passed"));
        return GS_STATUS_INVALID_PARAM;
    }

    session_info = GetGlobalSearchSessionUsingHandle(search_handle);
    if(NULL != session_info)
    {
        search_filter = &(session_info->req_session.filter.gs_filter);
        *num_of_elements = 0U;

        if(GSA_SEARCH_TYPE_GRID_REQUEST == search_filter->search_type)
        {
            *num_of_elements = search_filter->no_of_loc;
            EPGE_DBG(("search_handle = 0x%lX, search_type = Grid, count = %lu",
                      search_handle, *num_of_elements));
        }
        else
        {
            search_status_info = &(session_info->req_session.search_status_info);

            if((DBO_SEARCH_STATUS_SUCCESS == search_status_info->status) ||
               (DBO_SEARCH_STATUS_PARTIAL == search_status_info->status)
              )
            {
                *num_of_elements = search_status_info->info.success.total_num_results;
            }

            EPGE_DBG(("search_handle = 0x%lX, search_type = %lu, count = %lu, "
                      "search_status = %d", search_handle, search_filter->search_type,
                      *num_of_elements, search_status_info->status));
        }

        ret_status = GS_STATUS_OK;
    }
    else
    {
        EPGE_ERROR_DBG(("Unable fo find valid search session with "
                        "search_handle = 0x%lX", search_handle));
    }

    EPGE_EXIT_DBG((__FUNCTION__));
    return ret_status;
}


GS_STATUS ENGAPIGlobalSearchGetLastRetrievedStartIndex(_in_ ULONG   search_handle,
                                                       _out_ ULONG  *start_index
                                                      )
{
    GS_STATUS               ret_status = GS_STATUS_NOT_OK;
    GS_SEARCH_SESSION_INFO  *session_info = NULL;

    EPGE_ENTRY_DBG((__FUNCTION__));

    if((GSA_INVALID_HANDLE == search_handle) ||
       (NULL == start_index)
      )
    {
        EPGE_ERROR_DBG(("Invalid parameters passed"));
        return GS_STATUS_INVALID_PARAM;
    }

    session_info = GetGlobalSearchSessionUsingHandle(search_handle);
    if(NULL != session_info)
    {
        *start_index = session_info->start_index;
        ret_status = GS_STATUS_OK;
        EPGE_DBG(("search_handle = 0x%lX, last_retrieved_indx = %lu",
                  search_handle, *start_index));
    }
    else
    {
        EPGE_ERROR_DBG(("Unable fo find valid search session with "
                        "search_handle = 0x%lX", search_handle));
    }

    EPGE_EXIT_DBG((__FUNCTION__));
    return ret_status;
}


GS_STATUS ENGAPIGlobalSearchGetSuggestionLetters(
                                _in_ ULONG                      session_handle,
                                _in_out_ SYSTEMSTRING_Handle    *sys_string
                               )
{
    GS_STATUS                       ret_status = GS_STATUS_NOT_OK;
    sqlite3                         *db_context = NULL;
    sqlite3_stmt                    *nextchar_stmt = NULL;
    GS_AUTOCOMPLETE_SESSION_INFO    *session_info = NULL;
    DBO_CONNMGR_STMT_REQUEST                     stmt_req;

    EPGE_ENTRY_DBG((__FUNCTION__));

    if((GSA_INVALID_HANDLE == session_handle) ||
       (NULL == sys_string)
      )
    {
        EPGE_ERROR_DBG(("Invalid parameters passed"));
        return GS_STATUS_INVALID_PARAM;
    }

    session_info = GetAutoCompleteSessionUsingHandle(session_handle);
    if(NULL != session_info)
    {
        stmt_req.stmt_type = DBO_CONNMGR_STMT_TYPE_RETRIEVE_NEXTCHARS;
        DBO_CONNMGR_GetReadPrepStmt(session_info->req_session.db_connmgr_hndl,
                                    DBO_CONNMGR_DB_CLIENT_APPTASK,
                                    &stmt_req,
                                    &db_context,
                                    &nextchar_stmt
                                   );
        if(NULL != nextchar_stmt)
        {
            ret_status = ACResults_GetNextCharSet(session_info,
                                                  db_context,
                                                  nextchar_stmt,
                                                  sys_string
                                                 );

            DBO_CONNMGR_ReleaseReadPrepStmt(session_info->req_session.db_connmgr_hndl,
                                            nextchar_stmt
                                           );
            nextchar_stmt = NULL;
            db_context = NULL;
        }
        else
        {
            EPGE_ERROR_DBG(("DBO_CONNMGR_GetReadPrepStmt failed, search_handle = 0x%X",
                            session_handle));
        }
    }
    else
    {
        EPGE_ERROR_DBG(("Unable fo find valid autocomplete session with "
                        "search_handle = 0x%lX", session_handle));
    }

    EPGE_EXIT_DBG((__FUNCTION__));
    return ret_status;
}


GS_STATUS ENGAPIGlobalSearchGetSearchListSize(_in_ ULONG    session_handle,
                                              _out_ USHORT  *list_size
                                             )
{
    GS_STATUS                   ret_status = GS_STATUS_NOT_OK;
    GS_SEARCH_SESSION_INFO      *session_info = NULL;
    DBO_SEARCH_RETRIEVAL_INFO   *retrieval_info = NULL;

    EPGE_ENTRY_DBG((__FUNCTION__));

    if((GSA_INVALID_HANDLE == session_handle) ||
       (NULL == list_size)
      )
    {
        EPGE_ERROR_DBG(("Invalid parameters passed"));
        return GS_STATUS_INVALID_PARAM;
    }

    session_info = GetGlobalSearchSessionUsingHandle(session_handle);
    if(NULL != session_info)
    {
        *list_size = 0U;
        retrieval_info = &(session_info->req_session.retrieval_info);

        if((DBO_SEARCH_RETRIEVAL_STATUS_SUCCESS == retrieval_info->retrieval_status) ||
           (DBO_SEARCH_RETRIEVAL_STATUS_PARTIAL == retrieval_info->retrieval_status))
        {
            *list_size = retrieval_info->info.success.retrieved_count;
        }

        ret_status = GS_STATUS_OK;
        EPGE_DBG(("search_handle = 0x%lX, list_size = %d, retrieval_status = %d",
                  session_handle, *list_size, retrieval_info->retrieval_status));
    }
    else
    {
        EPGE_ERROR_DBG(("Unable fo find valid search session with "
                        "search_handle = 0x%lX", session_handle));
    }
    EPGE_EXIT_DBG((__FUNCTION__));
    return ret_status;
}


GS_STATUS ENGAPIGlobalSearchGetResultSourceTypeArray(
                                _in_ ULONG                  session_handle,
                                _out_ CONTENT_SOURCE_TYPE   *source_types,
                                _out_ BOOLEAN               *collapsed_array,
                                _out_ ULONG                 *item_type,
                                _in_ ULONG                  list_size
                               )
{
    GS_STATUS               ret_status = GS_STATUS_NOT_OK;
    GS_SEARCH_SESSION_INFO  *session_info = NULL;

    EPGE_ENTRY_DBG((__FUNCTION__));

    if((NULL == source_types) ||
       (NULL == collapsed_array) ||
       (GSA_INVALID_HANDLE == session_handle) ||
       (NULL == item_type)
      )
    {
        EPGE_ERROR_DBG(("Invalid parameters passed"));
        return GS_STATUS_INVALID_PARAM;
    }

    session_info = GetGlobalSearchSessionUsingHandle(session_handle);
    if(NULL != session_info)
    {
        ret_status = SearchResult_GetResultSourceTypeArray(session_info,
                                                           source_types,
                                                           collapsed_array,
                                                           item_type,
                                                           list_size
                                                          );
    }
    else
    {
        EPGE_ERROR_DBG(("Unable fo find valid search session with "
                        "search_handle = 0x%lX", session_handle));
    }

    EPGE_EXIT_DBG((__FUNCTION__));
    return ret_status;
}


GS_STATUS ENGAPIGlobalSearchGetSearchResultList(
                        _in_ ULONG                      session_handle,
                        _in_out_ DP_SEARCH_RESULT_ELEM  *result_array
                       )
{
    GS_STATUS                   ret_status = GS_STATUS_NOT_OK;
    GS_SEARCH_SESSION_INFO      *session_info = NULL;
    DBO_SEARCH_RETRIEVAL_INFO   *retrieval_info = NULL;

    EPGE_ENTRY_DBG((__FUNCTION__));

    if((NULL == result_array) ||
       (GSA_INVALID_HANDLE == session_handle)
      )
    {
        EPGE_ERROR_DBG(("Invalid parameters passed"));
        return GS_STATUS_INVALID_PARAM;
    }

    session_info = GetGlobalSearchSessionUsingHandle(session_handle);
    if(NULL != session_info)
    {
        retrieval_info = &(session_info->req_session.retrieval_info);

        EPGE_DBG(("search_handle = 0x%lX, retrieval_in_progress = %d, retrieval_status = %d, retrieved_count = %lu",
                  session_handle, session_info->is_retrieval_in_progress,
                  retrieval_info->retrieval_status,
                  retrieval_info->info.success.retrieved_count));

        if((FALSE == session_info->is_retrieval_in_progress) &&
           ((DBO_SEARCH_RETRIEVAL_STATUS_SUCCESS == retrieval_info->retrieval_status) ||
            (DBO_SEARCH_RETRIEVAL_STATUS_PARTIAL == retrieval_info->retrieval_status)) &&
           (0U < retrieval_info->info.success.retrieved_count)
          )
        {
            ret_status = SearchResult_GetGlobalSearchContentList(session_info,
                                                                 result_array
                                                                );
        }
    }
    else
    {
        EPGE_ERROR_DBG(("Unable fo find valid search session with "
                        "search_handle = 0x%lX", session_handle));
    }

    EPGE_EXIT_DBG((__FUNCTION__));
    return ret_status;
}


GS_STATUS ENGAPIGlobalSearchDestroySearchResultListCache(_in_ ULONG session_handle)
{
    EPGE_ENTRY_DBG((__FUNCTION__));

    /* No functionality in EvoDB, hence stubbed */
    EPGE_DBG(("search_handle = 0x%lX", session_handle));

    EPGE_EXIT_DBG((__FUNCTION__));
    return GS_STATUS_OK;
}


GS_STATUS ENGAPIGlobalSearchSaveRecentSearchQuery(
                                    _in_ GLOBAL_SEARCH_FILTER   *filter,
                                    _in_ GSA_SORT_CRITERIA_LIST *sort_criteria
                                   )
{
    return GSHISTORY_SaveRecentSearchQuery(filter, sort_criteria);
}


GS_STATUS ENGAPIGlobalSearchAutoCompleteStart(
                                _in_ AUTOCOMPLETE_SEARCH_FILTER *filter,
                                _in_ UBYTE                      *search_string,
                                _in_out_ ULONG                  *session_handle
                               )
{
    GS_STATUS                       ret_status = GS_STATUS_NOT_OK;
    SYSTEM_STATUS                   int_status = DP_API_STATUS_NOT_OK;
    GS_AUTOCOMPLETE_SESSION_INFO    *session_info = NULL;

    EPGE_ENTRY_DBG((__FUNCTION__));

    if((NULL == filter) ||
       (NULL == session_handle) ||
       (NULL == search_string)
      )
    {
        EPGE_ERROR_DBG(("Invalid parameters passed"));
        return GS_STATUS_INVALID_PARAM;
    }

    /* AutoComplete start is called for first time */
    if(GSA_INVALID_HANDLE == *session_handle)
    {
        session_info = GetFreeAutoCompleteSession();
        if(NULL != session_info)
        {
            SetAutocompleteSearchParameters(filter,
                                            search_string,
                                            session_info
                                           );

            int_status = StartAutocompleteRequest(session_info);
            if(DP_API_STATUS_OK == int_status)
            {
                *session_handle = session_info->session_handle;
                ret_status = GS_STATUS_OK;
                EPGE_DBG(("StartAutocompleteRequest is succesful, "
                          "search_handle = 0x%lX, search_string = %s",
                          *session_handle, search_string));
            }
            else
            {
                ReleaseAutoCompleteSession(session_info);
                EPGE_DBG(("StartAutocompleteRequest is failed, "
                          "search_string = %s, status = 0x%X",
                          search_string, int_status));
            }
        }
        else
        {
            ret_status = GS_STATUS_NUM_OF_SESSIONS_EXCEEDED;
            EPGE_ERROR_DBG(("Unable to get free autocomplete search session"
                            "search_string = %s", search_string));
        }
    }
    else
    {
        session_info = GetAutoCompleteSessionUsingHandle(*session_handle);
        if(NULL != session_info)
        {
            int_status = RestartAutocompleteRequest(filter,
                                                    search_string,
                                                    session_info
                                                   );
            if(DP_API_STATUS_OK == int_status)
            {
                ret_status = GS_STATUS_OK;
                EPGE_DBG(("RestartAutocompleteRequest is succesful, "
                          "search_handle = 0x%lX, search_string = %s",
                          *session_handle, search_string));
            }
            else
            {
                EPGE_DBG(("RestartAutocompleteRequest failed to restart, "
                          "search_handle = 0x%lX, search_string = %s",
                          *session_handle, search_string));
            }
        }
        else
        {
            EPGE_ERROR_DBG(("Unable fo find valid autocomplete session with "
                            "search_handle = 0x%lX, search_string = %s",
                            *session_handle, search_string));
        }
    }

    EPGE_EXIT_DBG((__FUNCTION__));
    return ret_status;
}


GS_STATUS ENGAPIGlobalSearchAutoCompleteDestroy(_in_ ULONG  session_handle)
{
    GS_STATUS                       ret_status = GS_STATUS_NOT_OK;
    SYSTEM_STATUS                   dbo_status = DP_API_STATUS_NOT_OK;
    GS_AUTOCOMPLETE_SESSION_INFO    *session_info = NULL;

    EPGE_ENTRY_DBG((__FUNCTION__));

    if(GSA_INVALID_HANDLE == session_handle)
    {
        EPGE_ERROR_DBG(("Invalid parameters passed"));
        return GS_STATUS_INVALID_PARAM;
    }

    session_info = GetAutoCompleteSessionUsingHandle(session_handle);
    if(NULL != session_info)
    {
        dbo_status = DBO_DestroySearchRequest(&(session_info->req_session));
        if(DP_API_STATUS_OK == dbo_status)
        {
            session_info->is_session_destroyed = TRUE;
            ret_status = GS_STATUS_OK;
            EPGE_DBG(("DestroySearch request sent to ODMgr, search_handle = 0x%lX",
                      session_handle));
        }
        else
        {
            EPGE_ERROR_DBG(("DBO_DestroySearchRequest failed, status = 0x%X, "
                            "search_handle = 0x%lX", dbo_status, session_handle));
        }
    }
    else
    {
        EPGE_ERROR_DBG(("Unable fo find valid autocomplete session with "
                        "search_handle = 0x%lX", session_handle));
    }

    EPGE_EXIT_DBG((__FUNCTION__));
    return ret_status;
}


GS_STATUS ENGAPIGlobalSearchAutoCompleteStop(_in_ ULONG session_handle)
{
    GS_STATUS                       ret_status = GS_STATUS_NOT_OK;
    SYSTEM_STATUS                   int_status = DP_API_STATUS_NOT_OK;
    GS_AUTOCOMPLETE_SESSION_INFO    *session_info = NULL;

    EPGE_ENTRY_DBG((__FUNCTION__));

    if(GSA_INVALID_HANDLE == session_handle)
    {
        EPGE_ERROR_DBG(("Invalid parameters passed"));
        return GS_STATUS_INVALID_PARAM;
    }

    session_info = GetAutoCompleteSessionUsingHandle(session_handle);
    if(NULL != session_info)
    {
        int_status = DBO_StopSearchRequest(&(session_info->req_session));
        if(DP_API_STATUS_OK == int_status)
        {
            session_info->is_session_stopped = TRUE;
            ret_status = GS_STATUS_OK;
            EPGE_DBG(("DBO_StopSearchRequest succesful, search_handle = 0x%lX",
                      session_handle));
        }
        else
        {
            EPGE_ERROR_DBG(("DBO_StopSearchRequest failed, status = 0x%X, "
                            "search_handle = 0x%lX", int_status, session_handle));
        }
    }
    else
    {
        EPGE_ERROR_DBG(("Unable fo find valid autocomplete session with "
                        "search_handle = 0x%lX", session_handle));
    }

    EPGE_EXIT_DBG((__FUNCTION__));
    return ret_status;
}


GS_STATUS ENGAPIGlobalSearchGetAutoCompleteListSize(
                                            _in_ ULONG      session_handle,
                                            _out_ USHORT    *list_size
                                           )
{
    GS_STATUS                       ret_status = GS_STATUS_NOT_OK;
    GS_AUTOCOMPLETE_SESSION_INFO    *session_info = NULL;

    EPGE_ENTRY_DBG((__FUNCTION__));

    if((NULL == list_size) ||
       (GSA_INVALID_HANDLE == session_handle)
      )
    {
        EPGE_ERROR_DBG(("Invalid parameters passed"));
        return GS_STATUS_INVALID_PARAM;
    }

    session_info = GetAutoCompleteSessionUsingHandle(session_handle);
    if(NULL != session_info)
    {
        *list_size = 0U;

        if((DBO_SEARCH_STATUS_SUCCESS == session_info->req_session.search_status_info.status) ||
           (DBO_SEARCH_STATUS_PARTIAL == session_info->req_session.search_status_info.status))
        {
            *list_size = session_info->req_session.search_status_info.info.success.total_num_results;
        }

        ret_status = GS_STATUS_OK;
        EPGE_DBG(("search_handle = 0x%lX, list_size =%u",
                  session_handle, *list_size));
    }
    else
    {
        EPGE_ERROR_DBG(("Unable fo find valid autocomplete session with "
                        "search_handle = 0x%lX", session_handle));
    }

    EPGE_EXIT_DBG((__FUNCTION__));
    return ret_status;
}

GS_STATUS ENGAPIGlobalSearchGetAutoCompleteResultList(
                                _in_ ULONG                      session_handle,
                                _in_out_ DP_AUTOCOMPLETE_RESULT *result_array,
                                _in_ ULONG                      list_size
                               )
{
    GS_STATUS                       ret_status = GS_STATUS_NOT_OK;
    sqlite3                         *db_context = NULL;
    sqlite3_stmt                    *retrieval_stmt = NULL;
    GS_AUTOCOMPLETE_SESSION_INFO    *session_info = NULL;
    DBO_CONNMGR_STMT_REQUEST                       stmt_req;
    USHORT no_of_search_plugins = 0;

    EPGE_ENTRY_DBG((__FUNCTION__));

    if((NULL == result_array) ||
       (GSA_INVALID_HANDLE == session_handle) ||
       (0U == list_size)
      )
    {
        EPGE_ERROR_DBG(("Invalid parameters passed"));
        return GS_STATUS_INVALID_PARAM;
    }

    session_info = GetAutoCompleteSessionUsingHandle(session_handle);
    if(NULL != session_info)
    {
        no_of_search_plugins = DBO_GetAggregationPluginCount(&session_info->req_session);
        /* If the search query is based on multiple sources then Statement_type will be set to
          * DBO_CONNMGR_STMT_TYPE_RETRIEVE_SEARCH_RESULTS_BY_CRITERIA  to prepare the dynamic
          * query with order criteria to get aggreagted results.
          * Else will use the defined query from dp_db_search.h to retrieve the results
          */
        if ((1 < no_of_search_plugins) && (0 < session_info->req_session.sort_criteria.num_sort_criterion))
        {
            stmt_req.stmt_type = DBO_CONNMGR_STMT_TYPE_RETRIEVE_SEARCH_RESULTS_BY_CRITERIA;
            stmt_req.no_of_aggregated_plugins = no_of_search_plugins;
            stmt_req.sort_criteria = session_info->req_session.sort_criteria;
        }
        else
        {
            stmt_req.stmt_type = DBO_CONNMGR_STMT_TYPE_RETRIEVE_SUGGESTIONS;
        }

        DBO_CONNMGR_GetReadPrepStmt(session_info->req_session.db_connmgr_hndl,
                                    DBO_CONNMGR_DB_CLIENT_APPTASK,
                                    &stmt_req,
                                    &db_context,
                                    &retrieval_stmt
                                   );
        if(NULL != retrieval_stmt)
        {
            ret_status = ACResults_GetAutocompleteResultsList(session_info,
                                                              db_context,
                                                              retrieval_stmt,
                                                              result_array,
                                                              list_size
                                                             );

            DBO_CONNMGR_ReleaseReadPrepStmt(session_info->req_session.db_connmgr_hndl,
                                            retrieval_stmt
                                           );
            retrieval_stmt = NULL;
            db_context = NULL;
        }
        else
        {
            EPGE_ERROR_DBG(("DBO_CONNMGR_GetReadPrepStmt failed, search_handle = 0x%lX",
                            session_handle));
        }
    }
    else
    {
        EPGE_ERROR_DBG(("Unable fo find valid autocomplete session with "
                        "search_handle = 0x%lX", session_handle));
    }

    EPGE_EXIT_DBG((__FUNCTION__));
    return ret_status;
}


GS_STATUS ENGAPIGlobalSearchDestroyAutoCompleteResultListCache(
                                                    _in_ ULONG  session_handle
                                                   )
{
    EPGE_ENTRY_DBG((__FUNCTION__));

    /* No functionality in EvoDB, hence stubbed */
    EPGE_DBG(("search_handle = 0x%lX", session_handle));

    EPGE_EXIT_DBG((__FUNCTION__));
    return GS_STATUS_OK;
}


USHORT ENGAPIGlobalSearchGetHistoryListSize(void)
{
    return GSHISTORY_GetHistoryListSize();

}


GS_STATUS ENGAPIGlobalSearchGetSearchHistory(
                                _in_out_ SEARCH_HISTORY_INFO    *search_history,
                                _in_ USHORT                     list_size
                               )
{
    return GSHISTORY_GetSearchHistory(search_history, list_size);

}


GS_STATUS ENGAPIGlobalSearchClearSearchHistory(void)
{
    return GSHISTORY_ClearSearchHistory();

}


void ENGAPIGlobalSearchShutDown(void)
{
    EPGE_ENTRY_DBG((__FUNCTION__));

    EPGE_ERROR_DBG(("This functionality is not implemented in EvoDB"));

    EPGE_EXIT_DBG((__FUNCTION__));
    return;
}

GS_STATUS ENGAPIGlobalSearchFailureReason(_in_ ULONG session_handle,
    _out_ ULONG *search_failure_reason)
{
    EPGE_ENTRY_DBG((__FUNCTION__));

    /* Currently supported in GSA only for DBS project */
    EPGE_DBG(("search_handle = 0x%lX", session_handle));

    EPGE_EXIT_DBG((__FUNCTION__));
    return GS_STATUS_OK;
}

/***************************** Data provider Internal Functions *******************************/

/* Method to Handle the search events in App task Context */
GS_STATUS DPGLOBALSEARCH_Handler(_in_ ULONG event,
                                 _in_ void* payload)
{
    AP_PL_GLOBALSEARCH_EVENT *search_payload = (AP_PL_GLOBALSEARCH_EVENT*)payload;
    GS_STATUS status = GS_STATUS_NOT_OK;

    EPGE_ENTRY_DBG(("DPGLOBALSEARCH_Handler"));
    EPGE_DBG(("DPGLOBALSEARCH_Handler : event[%ld]", event));

    if (search_payload != NULL)
    {
        EPGE_DBG(("DPGLOBALSEARCH_Handler search_operation[%d]", search_payload->search_operation));

        switch (search_payload->search_operation)
        {
            case SEARCH_OPERATION_START:
                status = SearchStartOperationHandler(&(search_payload->data.pl_search_status));
                break;

            case SEARCH_OPERATION_STOP:
                status = SearchStopOperationHandler(&(search_payload->data.pl_search_stop));
                break;

            case SEARCH_OPERATION_LIST_RETRIEVE:
                status = SearchRetrieveOperationHandler(&(search_payload->data.pl_search_retrieve));
                break;

            case SEARCH_OPERATION_DESTROY:
                status = SearchCloseOperationHandler(&(search_payload->data.pl_search_close));
                break;

            case AUTOCOMPLETE_OPERATION_START:
                status = AutoCompleteStartOperationHandler(&(search_payload->data.pl_autocomplete_start));
                break;

            case AUTOCOMPLETE_OPERATION_STOP:
                status = AutoCompleteStopOperationHandler(&(search_payload->data.pl_autocomplete_stop));
                break;

            case AUTOCOMPLETE_OPERATION_DESTROY:
                status = AutoCompleteDestroyOperationHandler(&(search_payload->data.pl_autocomplete_destroy));
                break;

            default:
                break;
        } /* End Switch */
    }

    EPGE_DBG(("DPGLOBALSEARCH_Handler status[%d]", status));
    EPGE_EXIT_DBG(("DPGLOBALSEARCH_Handler"));
    return status;
}


/***************************** STATIC FUNCTIONS *******************************/
static GS_AUTOCOMPLETE_SESSION_INFO *GetAutoCompleteSessionUsingHandle(
                                                    _in_ ULONG  session_handle
                                                   )
{
    USHORT                          indx = 0U;
    GS_AUTOCOMPLETE_SESSION_INFO    *session_info = NULL;

    EPGE_ENTRY_DBG(("GetAutoCompleteSessionUsingHandle"));

    if(GSA_INVALID_HANDLE != session_handle)
    {
        for(indx = 0U; indx < GSA_MAX_AUTOCOMPLETE_SESSIONS; ++indx)
        {
            if(f_active_gs_ac_session_list.session_info[indx].session_handle == session_handle)
            {
                session_info = &(f_active_gs_ac_session_list.session_info[indx]);
                break;
            }
        }
    }

    EPGE_EXIT_DBG(("GetAutoCompleteSessionUsingHandle returned, session_info = 0x%X",
                    session_info));
    return session_info;
}


static void NotifyAutoCompleteStatus( _in_ SEARCH_STATUS status,
                                      _in_ GS_AUTOCOMPLETE_SESSION_INFO *ac_session_info)
{
    NotifySearchStatusHandler ac_notify_handler = NULL;
    BOOLEAN notify = FALSE;

    EPGE_DBG(("NotifyAutoCompleteStatus: auto complete status: %d", status));

    if (GS_STATUS_OK == GLOBALSEARCH_GetNotificationHandler(&ac_notify_handler))
    {
        /*Status is INITIATED/COMPLETED and session is not stopped OR
        Status is not DISPOSE and session is not destroyed then only notify */
        if (((status == SEARCH_COMPLETED) || (status == SEARCH_INITIATED) || (status == SEARCH_FAILED))&&
            (ac_session_info->is_session_stopped == FALSE) &&
            (ac_session_info->is_session_destroyed == FALSE))
        {
            notify = TRUE;
        }
        else if (((status == SEARCH_STOP_SUCCESS) || (status == SEARCH_STOP_FAILED))&&
            (ac_session_info->is_session_destroyed == FALSE))
        {
            notify = TRUE;
        }
        else if ((status == SEARCH_DISPOSE_SUCCESS) || (status == SEARCH_DISPOSE_FAILED))
        {
            notify = TRUE;
        }

        if (notify == TRUE)
        {
            /* Notify to Application only if session destroy is not requested. */
            ac_notify_handler(status, ac_session_info->session_handle, SEARCH_TYPE_AUTOCOMPLETE);
            //destroy_list = FALSE;
        }
    }
    else
    {
        EPGE_DBG(("NotifyAutoCompleteStatus : GetRegisteredSearchHandler FAILED"));
    }
}


static BOOLEAN CheckAndSelectSource(
                                ULONG                       source_supported,
                                ULONG                       origin_supported,
                                ULONG                       source_requested,
                                CONTENT_ORIGIN_FILTER_LIST  *origin_filter_list
                               )
{
    ULONG                   num_sources = 0U;
    ULONG                   num_origins = 0U;
    ULONG                   *temp_origin = NULL;
    BOOLEAN                 ret_value = FALSE;
    CONTENT_ORIGIN_FILTER   *origin_filter = NULL;

    EPGE_ENTRY_DBG(("CheckAndSelectSource"));

    if(NULL != origin_filter_list)
    {
        num_sources = 0U;
        origin_filter = origin_filter_list->origin_filter;

        while(num_sources < origin_filter_list->num_of_items)
        {
            if(IS_BIT_SET(origin_filter->source,
                          source_supported)
              )
            {
                num_origins = 0U;
                temp_origin = origin_filter->origin;

                while(num_origins < origin_filter->num_of_origins)
                {
                    /** Currently we support checking one origin per source. In
                     * future this logic needs change to support multiple origins
                     * per source. E.g. DVR content search on Local and Remote
                     */
                    if(*temp_origin == origin_supported)
                    {
                        ret_value = TRUE;
                        break;
                    }
                    ++num_origins;
                    ++temp_origin;
                }
                break;
            }

            ++num_sources;
            ++origin_filter;
        }
    }
    else
    {
        /* Origin is not considered, so by-default origin-all */
        ret_value = (IS_BIT_SET(source_requested, source_supported) ? TRUE : FALSE);
    }

    EPGE_DBG(("CheckAndSelectSource Source = %lu, Origin = %lu, Selected = %d",
               source_requested, origin_supported, ret_value));

    EPGE_EXIT_DBG(("CheckAndSelectSource"));
    return ret_value;
}


#ifdef FEATURE_PPVR_SUPPORT
static BOOLEAN CheckAndSelectPPVRPlugin(
                                ULONG                       source_requested,
                                UBYTE                       result_element_type,
                                CONTENT_ORIGIN_FILTER_LIST  *origin_filter_list,
                                DBO_SEARCH_PLUGIN_INFO      *plugin_info
                               )
{
    BOOLEAN             is_plugin_selected = FALSE;
    DBO_CONTENT_TYPE    content_type = DBO_CONTENT_TYPE_UNDEF;

    EPGE_ENTRY_DBG(("CheckAndSelectPPVRPlugin"));

    if(CheckAndSelectSource(GSA_SEARCH_SOURCE_DVR,
                            ORIGIN_TYPE_LOCAL,
                            source_requested,
                            origin_filter_list
                           )
       )
    {
        content_type = DBO_CONTENT_TYPE_PVR_LOCAL;
    }

    /* Plugin is selected only if it supports LTV or VOD or both content.
     * 'Group' content is not supported alone. It should be combined
     * with either LTV or VOD or both.
     */
    if(DBO_CONTENT_TYPE_UNDEF != content_type)
    {
        /* Use 'result_element_type' for GROUP content, as 'source' is deprecated */
        if(IS_BIT_SET(result_element_type,
                      GS_RESULT_ELEMENT_TYPE_GROUP)
          )
        {
            content_type |= DBO_CONTENT_TYPE_PVR_GROUP;
        }

        is_plugin_selected = TRUE;
        plugin_info->plugin_type = DBO_PLUGIN_TYPE_PPVR;
        plugin_info->content_type = content_type;
        EPGE_DBG(("PPVR-Plugin is selected, content_type = %d", content_type));
    }
    else
    {
        EPGE_DBG(("PPVR-Plugin is not selected for this search session"));
    }

    EPGE_EXIT_DBG(("CheckAndSelectPPVRPlugin"));
    return is_plugin_selected;
}
#endif  /* FEATURE_PPVR_SUPPORT */


#ifdef FEATURE_GSA_PURCHASE_HISTORY
static BOOLEAN CheckAndSelectHEPPlugin(
                                ULONG                       source_requested,
                                CONTENT_ORIGIN_FILTER_LIST  *origin_filter_list,
                                DBO_SEARCH_PLUGIN_INFO      *plugin_info
                               )
{
    BOOLEAN is_plugin_selected = FALSE;

    EPGE_ENTRY_DBG((__FUNCTION__));

    if(CheckAndSelectSource(GSA_SEARCH_SOURCE_PURCHASE_HISTORY,
                            ORIGIN_TYPE_REMOTE_NETWORK,
                            source_requested,
                            origin_filter_list
                           )
       )
    {
        is_plugin_selected        = TRUE;
        plugin_info->plugin_type  = DBO_PLUGIN_TYPE_HEP;
        plugin_info->content_type = DBO_CONTENT_TYPE_HEP_PURCHASE_HISTORY;
        EPGE_DBG(("HEP-Plugin is selected, content_type = [%d]",
                                              DBO_CONTENT_TYPE_HEP_PURCHASE_HISTORY));
    }
    else
    {
        EPGE_DBG(("HEP-Plugin is not selected for this search session"));
    }

    EPGE_EXIT_DBG(("CheckAndSelectHEPPlugin"));
    return is_plugin_selected;
}
#endif


#ifdef ENABLE_NPVR_SUPPORT
static BOOLEAN CheckAndSelectPPSPlugin(
                                ULONG                       source_requested,
                                UBYTE                       result_element_type,
                                CONTENT_ORIGIN_FILTER_LIST  *origin_filter_list,
                                DBO_SEARCH_PLUGIN_INFO      *plugin_info
                               )
{
    BOOLEAN             is_plugin_selected = FALSE;

    EPGE_ENTRY_DBG(("CheckAndSelectPPSPlugin"));

    if(CheckAndSelectSource(GSA_SEARCH_SOURCE_DVR,
                            ORIGIN_TYPE_REMOTE_NETWORK,
                            source_requested,
                            origin_filter_list
                           )
       )
    {
        is_plugin_selected = TRUE;
        plugin_info->plugin_type = DBO_PLUGIN_TYPE_PPS;
        plugin_info->content_type = DBO_CONTENT_TYPE_PPS_PVR;
        EPGE_DBG(("PPS-Plugin is selected, content_type = [%d]",
                                              DBO_CONTENT_TYPE_PPS_PVR));
    }
    else
    {
        EPGE_DBG(("PPS-Plugin is not selected for this search session"));
    }

    EPGE_EXIT_DBG(("CheckAndSelectPPSPlugin"));
    return is_plugin_selected;
}
#endif


static BOOLEAN CheckAndSelectCMDCPlugin(
                                ULONG                       source_requested,
                                UBYTE                       result_element_type,
                                CONTENT_ORIGIN_FILTER_LIST  *origin_filter_list,
                                DBO_SEARCH_PLUGIN_INFO      *plugin_info
                               )
{
    BOOLEAN             is_plugin_selected = FALSE;
    DBO_CONTENT_TYPE    content_type= DBO_CONTENT_TYPE_UNDEF;
    DBO_CONTENT_TYPE    plugin_source_support = DBO_CONTENT_TYPE_UNDEF;

    EPGE_ENTRY_DBG(("CheckAndSelectCMDCPlugin"));

    /* For CMDC-Plugin, source capabilities are read from cfg */
    plugin_source_support = DBO_PLUGIN_GET_CMDC_SOURCES_SUPPORTED();

    /* Does CMDC-Plugin supports LTV content? */
    if((IS_BIT_SET(plugin_source_support, DBO_CONTENT_TYPE_CMDC_LTV)) &&
       (CheckAndSelectSource(GSA_SEARCH_SOURCE_SI,
                             ORIGIN_TYPE_REMOTE_NETWORK,
                             source_requested,
                             origin_filter_list
                            )
        )
       )
    {
        content_type |= DBO_CONTENT_TYPE_CMDC_LTV;
    }

    /* Does CMDC-Plugin supports VOD content? */
    if((IS_BIT_SET(plugin_source_support, DBO_CONTENT_TYPE_CMDC_VOD)) &&
       (CheckAndSelectSource(GSA_SEARCH_SOURCE_VOD,
                             ORIGIN_TYPE_REMOTE_NETWORK,
                             source_requested,
                             origin_filter_list
                            )
        )
       )
    {
        content_type |= DBO_CONTENT_TYPE_CMDC_VOD;
    }

        /* This condition check will allow to make DBO request for origin type local as well.*/
        if(TRUE == DBO_IsLocalOriginFilterTypeSetForSourceSI(origin_filter_list))
        {
            content_type |= DBO_CONTENT_TYPE_CMDC_LTV;
        }

        /* Plugin is selected only if it supports LTV or VOD or both content.
             * 'Group' content is not supported alone. It should be combined
             * with either LTV or VOD or both.
             */
        if(DBO_CONTENT_TYPE_UNDEF != content_type)
    {
        /* Use 'result_element_type' for GROUP content, as 'source' is deprecated */
        if(IS_BIT_SET(result_element_type,
                      GS_RESULT_ELEMENT_TYPE_GROUP)
           &&
           IS_BIT_SET(plugin_source_support,
                      DBO_CONTENT_TYPE_CMDC_GROUP)
          )
        {
            content_type |= DBO_CONTENT_TYPE_CMDC_GROUP;
        }

        is_plugin_selected = TRUE;
        plugin_info->plugin_type = DBO_PLUGIN_TYPE_CMDC;
        plugin_info->content_type = content_type;
        EPGE_DBG(("CMDC-Plugin is selected, content_type = %d", content_type));
    }
    else
    {
        EPGE_DBG(("CMDC-Plugin is not selected for this search session"));
    }

    EPGE_EXIT_DBG(("CheckAndSelectCMDCPlugin"));
    return is_plugin_selected;
}


static BOOLEAN CheckAndSelectPlugins(
                                ULONG                       source_requested,
                                UBYTE                       result_element_type,
                                CONTENT_ORIGIN_FILTER_LIST  *origin_filter_list,
                                DBO_SEARCH_PLUGIN_INFO      *plugin_info
                               )
{
    USHORT  plugin_indx = 0U;
    BOOLEAN any_plugin_selected = FALSE;
    BOOLEAN plugin_selected = FALSE;

    EPGE_ENTRY_DBG(("CheckAndSelectPlugins"));

    /*
      *When the source type is GSA_SEARCH_SOURCE_ALL, the result count was aggregation of PURCHASE_HISTORY
      *and other sources which was not expected result.
      *Hence if condition is added and if true then,read the config value for search_sources
      *which is the result of OR of all GSA source types except GSA_SEARCH_SOURCE_PURCHASE_HISTORY
      *as the source type for fetching purchase history is a constant value.
      */
    if ((source_requested & GSA_SEARCH_SOURCE_ALL) == GSA_SEARCH_SOURCE_ALL)
    {
        source_requested = DBO_ReadAllSourceMask();
    }

    /* PPVR Plugin selection */
#ifdef FEATURE_PPVR_SUPPORT
    plugin_selected = CheckAndSelectPPVRPlugin(source_requested,
                                               result_element_type,
                                               origin_filter_list,
                                               plugin_info
                                              );
    if(TRUE == plugin_selected)
    {
        ++plugin_indx;
        ++plugin_info;
        any_plugin_selected = TRUE;
    }
#endif  /* FEATURE_PPVR_SUPPORT */

    /* CMDC-Plugin selection */
    if(plugin_indx < GSA_MAX_NUM_OF_PLUGINS)
    {
        plugin_selected = CheckAndSelectCMDCPlugin(source_requested,
                                                   result_element_type,
                                                   origin_filter_list,
                                                   plugin_info
                                                  );
        if(TRUE == plugin_selected)
        {
            ++plugin_indx;
            ++plugin_info;
            any_plugin_selected = TRUE;
        }
    }

#ifdef ENABLE_NPVR_SUPPORT
    /* PPS-Plugin selection */
    if(plugin_indx < GSA_MAX_NUM_OF_PLUGINS)
    {
        plugin_selected = CheckAndSelectPPSPlugin(source_requested,
                                                   result_element_type,
                                                   origin_filter_list,
                                                   plugin_info
                                                  );
        if(TRUE == plugin_selected)
        {
            ++plugin_indx;
            ++plugin_info;
            any_plugin_selected = TRUE;
        }
    }
#endif  /* ENABLE_NPVR_SUPPORT */

#ifdef FEATURE_GSA_PURCHASE_HISTORY
        /* HEP-Plugin selection */
    if(plugin_indx < GSA_MAX_NUM_OF_PLUGINS)
        {
            plugin_selected = CheckAndSelectHEPPlugin(source_requested,
                                                      origin_filter_list,
                                                      plugin_info
                                                     );
            if(TRUE == plugin_selected)
            {
                ++plugin_indx;
                ++plugin_info;
                any_plugin_selected = TRUE;
            }
        }
#endif  /* FEATURE_GSA_PURCHASE_HISTORY */


    EPGE_EXIT_DBG(("CheckAndSelectPlugins"));
    return any_plugin_selected;
}


static GS_AUTOCOMPLETE_SESSION_INFO *GetFreeAutoCompleteSession(void)
{
    USHORT                          indx = 0U;
    GS_AUTOCOMPLETE_SESSION_INFO    *session_info = NULL;

    EPGE_ENTRY_DBG((__FUNCTION__));

    /* Algorithm: Need to take the least recently used slot */
    for(indx = f_active_gs_ac_session_list.free_session_pos; indx < GSA_MAX_AUTOCOMPLETE_SESSIONS; ++indx)
    {
        if(GSA_INVALID_HANDLE == f_active_gs_ac_session_list.session_info[indx].session_handle)
        {
            session_info = &(f_active_gs_ac_session_list.session_info[indx]);
            break;
        }
    }

    if(NULL == session_info)
    {
        for(indx = 0U; indx < f_active_gs_ac_session_list.free_session_pos; ++indx)
        {
            if(GSA_INVALID_HANDLE == f_active_gs_ac_session_list.session_info[indx].session_handle)
            {
                session_info = &(f_active_gs_ac_session_list.session_info[indx]);
                break;
            }
        }
    }

    if(NULL != session_info)
    {
        memset(session_info, 0x00, sizeof(GS_AUTOCOMPLETE_SESSION_INFO));

        session_info->session_handle = GenerateUniqueSessionHandle();
        session_info->is_session_destroyed = FALSE;
        session_info->is_session_stopped = FALSE;
        session_info->req_session.search_status_info.status = DBO_SEARCH_STATUS_UNDEF;
        session_info->req_session.stop_status = DBO_SEARCH_STOP_STATUS_UNDEF;

        EPGE_DBG(("Free autocomplete session found, indx = %d, search_handle = 0x%lX, "
                  "session_info = 0x%X", indx, session_info->session_handle,
                  session_info));

        /* This method assumes the max session check is already done & be able to find one empty
        session slot. No Error handling done. */
        f_active_gs_ac_session_list.free_session_pos = (((GSA_MAX_AUTOCOMPLETE_SESSIONS - 1) == indx ) ?
                                                        (0) :
                                                        (indx + 1)
                                                       );
    }

    EPGE_EXIT_DBG((__FUNCTION__));
    return session_info;
}


static void ReleaseAutoCompleteSession(
                                GS_AUTOCOMPLETE_SESSION_INFO    *session_info
                               )
{
    EPGE_ENTRY_DBG((__FUNCTION__));

    if(SYSTEMSTRING_NULL_HANDLE != session_info->next_char_hdl)
    {
        SYSTEMSTRING_Destroy(session_info->next_char_hdl);
        session_info->next_char_hdl = SYSTEMSTRING_NULL_HANDLE;
    }

    session_info->session_handle = GSA_INVALID_HANDLE;

    EPGE_EXIT_DBG((__FUNCTION__));
    return;
}


static GS_STATUS HandleRetrieveSearch(GS_SEARCH_SESSION_INFO    *session_info,
                                      ULONG                     retrieval_flag,
                                      ULONG                     num_of_elements,
                                      LONG                      skip_count
                                     )
{
    LONG                        temp_start_index = 0;
    ULONG                       prev_retrieval_count = 0U;
    ULONG                       total_result_count = 0U;
    GS_STATUS                   ret_status = GS_STATUS_NOT_OK;
    SYSTEM_STATUS               int_status = DP_API_STATUS_NOT_OK;
    GSA_CAROUSEL_MODE           carousel_mode = GSA_CAROUSEL_MODE_OFF;
    GLOBAL_SEARCH_FILTER        *search_filter = NULL;
    DBO_SEARCH_REQ_SESSION      *req_session = NULL;
    DBO_SEARCH_RETRIEVAL_INFO   *retrieval_info = NULL;

    EPGE_ENTRY_DBG(("HandleRetrieveSearch"));

    EPGE_DBG(("HandleRetrieveSearch - retrv_flag [0x%lX] skipcount %ld req_count %lu",
               retrieval_flag,
               skip_count,
               num_of_elements
              ));

    req_session = &(session_info->req_session);
    search_filter = &(req_session->filter.gs_filter);
    retrieval_info = &(req_session->retrieval_info);

    if(IS_FILTER_SET(search_filter->filter_mask_hi,
                     search_filter->filter_mask_lo,
                     FILTER_MASK_CIRCULAR_MODE
                    )
      )
    {
        carousel_mode = search_filter->circular_mode;
    }

    if((DBO_SEARCH_RETRIEVAL_STATUS_SUCCESS == retrieval_info->retrieval_status) ||
       (DBO_SEARCH_RETRIEVAL_STATUS_PARTIAL == retrieval_info->retrieval_status)
      )
    {
        prev_retrieval_count = retrieval_info->info.success.retrieved_count;
    }

    if((DBO_SEARCH_STATUS_SUCCESS == req_session->search_status_info.status) ||
       (DBO_SEARCH_STATUS_PARTIAL == req_session->search_status_info.status)
      )
    {
        total_result_count = req_session->search_status_info.info.success.total_num_results;
    }

    if(0 < total_result_count)
    {
        if(PREVIOUS_PAGE == retrieval_flag)
        {
            temp_start_index = session_info->start_index - skip_count - num_of_elements;
        }
        else if(FIRST_PAGE == retrieval_flag)
        {
            /* First page is also considered as Next page. */
            session_info->start_index = 0U;
            temp_start_index = skip_count;
        }
        else if(JUMP_LOCATOR_PAGE == retrieval_flag)
        {
            temp_start_index = req_session->search_status_info.jump_index + skip_count;
        }
        else
        {
            temp_start_index = retrieval_info->start_index + prev_retrieval_count + skip_count;
        }

        if(GSA_CAROUSEL_MODE_ON != carousel_mode)
        {
            /* Non carousel mode */

            if((LONG)temp_start_index > (LONG)total_result_count)
            {
                temp_start_index = total_result_count;
                num_of_elements = 0;
            }
            else if(temp_start_index < 0)
            {
                temp_start_index = 0;
            }
        }
        else
        {
            /* Carousel mode */
            if(temp_start_index >= (LONG)total_result_count)
            {
               temp_start_index = temp_start_index % total_result_count;
            }
            else if(temp_start_index < 0)
            {
                temp_start_index = temp_start_index % (LONG)total_result_count;
                temp_start_index = temp_start_index + total_result_count;
                temp_start_index = temp_start_index % (LONG)total_result_count;
            }
        }

        EPGE_DBG(("HandleRetrieveSearch: OD request with temp_start_index %ld req_count %lu",
                                        temp_start_index,
                                        num_of_elements));

        if (req_session->plugin_info[0].dbo_plugin_internal.is_data_from_main_db == FALSE)
        {
            memset(retrieval_info, 0x00, sizeof(DBO_SEARCH_RETRIEVAL_INFO));
            retrieval_info->retrieval_direction = retrieval_flag;
            retrieval_info->start_index = temp_start_index;
            retrieval_info->requested_count = num_of_elements;
            req_session->async_callback = SearchRetrieveResultsCallback;

            int_status = DBO_PerformSearchRequest(req_session,
                                                  temp_start_index,
                                                  num_of_elements
                                                 );
            if(DP_API_STATUS_OK == int_status)
            {
                session_info->is_retrieval_in_progress = TRUE;
                ret_status = GS_STATUS_OK;
            }
            else
            {
                EPGE_ERROR_DBG(("DBO_PerformSearchRequest failed"));
            }
        }
        else /*If data availabe in main DB then no need to make DBO request*/
        {
            session_info->is_retrieval_in_progress = FALSE;
            /*TODO : currently retrieved_count has been filled with the
                    page size(num_of_elements). This has to be modified (i.e. It has to be calculated
                    properly that how many results are already given and what should be the count)
                    when the actual paging is implemented for Viasat behaviour.*/
            ret_status = SetAndNotifySessionRetrievalInfo(
                                retrieval_info,
                                ((GSA_OPERATION_HANDLE)req_session->caller_data),
                                DBO_SEARCH_RETRIEVAL_STATUS_SUCCESS,
                                temp_start_index,
                                num_of_elements);
        }
    }
    else
    {
        session_info->is_retrieval_in_progress = FALSE;
        /*Here the forth param has been set to zero as the total_result_count
            doesn't have a valid no*/
        ret_status = SetAndNotifySessionRetrievalInfo(
                                retrieval_info,
                                ((GSA_OPERATION_HANDLE)req_session->caller_data),
                                DBO_SEARCH_RETRIEVAL_STATUS_SUCCESS,
                                temp_start_index,
                                0U);
    }

    EPGE_EXIT_DBG(("HandleRetrieveSearch returned, status = %d", ret_status));
    return ret_status;
}

/* Method to Handle the search start event in App task Context */
static GS_STATUS SearchStartOperationHandler(AP_PL_SEARCH_STATUS_EVENT* start_pl)
{
    GS_STATUS status = GS_STATUS_NOT_OK;
    SEARCH_STATUS search_status = SEARCH_FAILED;
    GS_SEARCH_SESSION_INFO  *session_info = NULL;

    EPGE_DBG(("SearchStartOperationHandler: status: [%d] session_handle: [%x]",
        start_pl->response.search_status, start_pl->session_handle));

    session_info = GetGlobalSearchSessionUsingHandle(start_pl->session_handle);
    if(NULL != session_info)
    {
        switch(start_pl->response.search_status)
        {
            case GSA_SEARCH_STATUS_INITIATED:
                search_status = SEARCH_INITIATED;
                break;

            case GSA_SEARCH_STATUS_COMPLETE:
                search_status = SEARCH_COMPLETED;
                break;

            case GSA_SEARCH_STATUS_FAILED:
                search_status = SEARCH_FAILED;
                break;

            default:
                break;
        }
        NotifySearchStatus(search_status, session_info);
        status = GS_STATUS_OK;
    }

    EPGE_DBG(("SearchStartOperationHandler status[%d]", status));
    return status;
}


/* Method to Handle the search stop event in App task Context */
static GS_STATUS SearchStopOperationHandler(AP_PL_SEARCH_STOP_EVENT* stop_pl)
{
    GS_STATUS status = GS_STATUS_NOT_OK;
    SEARCH_STATUS search_status = SEARCH_STOP_FAILED;
    GS_SEARCH_SESSION_INFO  *session_info = NULL;

    EPGE_DBG(("SearchStopOperationHandler: status: [%d] session_handle: [%x]",
        stop_pl->status, stop_pl->session_handle));

    session_info = GetGlobalSearchSessionUsingHandle(stop_pl->session_handle);
    if(NULL != session_info)
    {
        switch(stop_pl->status)
        {
        case GSA_SEARCH_STOP_SUCCESS:
            search_status = SEARCH_STOP_SUCCESS;
            break;

        case GSA_SEARCH_STOP_FAILED:
        default:
            break;
        }
        NotifySearchStatus(search_status, session_info);
        status = GS_STATUS_OK;
    }

    EPGE_DBG(("SearchStopOperationHandler status[%d]", status));
    return status;
}


static GS_STATUS SearchRetrieveOperationHandler(AP_PL_SEARCH_RETRIEVE_EVENT* retrieve_pl)
{
    GS_STATUS status = GS_STATUS_NOT_OK;
    SEARCH_STATUS search_status = SEARCH_RETRIEVAL_FAILED;
    GS_SEARCH_SESSION_INFO  *session_info = NULL;

    EPGE_DBG(("SearchRetrieveOperationHandler: status: [%d] session_handle: [%x] start index %lu",
        retrieve_pl->status, retrieve_pl->session_handle, retrieve_pl->start_index));

    session_info = GetGlobalSearchSessionUsingHandle(retrieve_pl->session_handle);
    if(NULL != session_info)
    {
        session_info->is_retrieval_in_progress = FALSE;

        if((GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS == retrieve_pl->status) ||
           (GSA_SEARCH_RESULT_RETRIEVAL_INCOMPLETE == retrieve_pl->status))
        {
            session_info->start_index = retrieve_pl->start_index;
        }

        switch (retrieve_pl->status)
        {
            case GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS:
                search_status = SEARCH_RETRIEVAL_SUCCESS;
                break;

            case GSA_SEARCH_RESULT_RETRIEVAL_INSUFFICIENT_RESULTS:
                search_status = SEARCH_RETRIEVAL_INSUFFICIENT_RESULTS;
                break;

            case GSA_SEARCH_RESULT_RETRIEVAL_FAILED:
            default:
                break;
        }

        EPGE_DBG(("SearchRetrieveOperationHandler::notify retrieve status : %d",search_status));
        NotifySearchStatus(search_status, session_info);
        status = GS_STATUS_OK;
    }

    return status;
}


/* Method to Handle the search close event in App task Context */
static GS_STATUS SearchCloseOperationHandler(AP_PL_SEARCH_CLOSE_EVENT* close_pl)
{
    GS_STATUS status = GS_STATUS_NOT_OK;
    SEARCH_STATUS search_status = SEARCH_DISPOSE_FAILED;
    GS_SEARCH_SESSION_INFO  *session_info = NULL;

    EPGE_DBG(("SearchCloseOperationHandler: status: [%d] session_handle: [%x]",
        close_pl->status, close_pl->session_handle));

    session_info = GetGlobalSearchSessionUsingHandle(close_pl->session_handle);
    if(NULL != session_info)
    {
        FreeSearchFilterResource(session_info);

        /*DestroySearchResultList(&session_info->result_list,
            &f_active_gs_session_list.session_info[session_index].num_result_elems);*/

        switch (close_pl->status)
        {
            case GSA_SEARCH_CLOSE_SUCCESS:
                search_status = SEARCH_DISPOSE_SUCCESS;
                break;

            case GSA_SEARCH_CLOSE_FAILED:
            default:
                break;
        }
        NotifySearchStatus(search_status, session_info);

        memset(session_info, 0, sizeof(GS_SEARCH_SESSION_INFO));
        status = GS_STATUS_OK;
    }

    EPGE_DBG(("SearchCloseOperationHandler status[%d]", status));
    return status;
}


static GS_STATUS AutoCompleteStartOperationHandler(
                                AP_PL_AUTOCOMPLETE_START_EVENT  *start_payload
                               )
{
    GS_STATUS                       ret_status = GS_STATUS_NOT_OK;
    SEARCH_STATUS                   search_status = SEARCH_FAILED;
    GS_AUTOCOMPLETE_SESSION_INFO    *sesson_info = NULL;

    EPGE_ENTRY_DBG((__FUNCTION__));

    sesson_info = GetAutoCompleteSessionUsingHandle(start_payload->session_handle);
    if(NULL != sesson_info)
    {
        switch(start_payload->status)
        {
            case GSA_AUTOCOMPLETE_START_SUCCCESS:
            {
                search_status = SEARCH_COMPLETED;
            }
            break;

            case GSA_AUTOCOMPLETE_TIME_OUT:
            {
                /* On timeout session, if the results are available in any of the plugins
                   will set this new search status SEARCH_TIMEOUT_RESULTS_AVAILABLE to EPG*/
                if(start_payload->num_result_elems > 0)
                {
                    search_status = SEARCH_TIMEOUT_RESULTS_AVAILABLE;
                }
                else
                {
                    search_status = SEARCH_TIMEDOUT;
                }
            }
            break;

            default:
            {
                search_status = SEARCH_FAILED;
            }
            break;
        }

        ret_status = GS_STATUS_OK;
        EPGE_DBG(("Notifying application, search_handle = 0x%lX, search_status = %u",
                  start_payload->session_handle, search_status));

        NotifyAutoCompleteStatus(search_status,
                                 sesson_info
                                );
    }
    else
    {
        EPGE_ERROR_DBG(("Unable fo find valid autocomplete session with "
                        "search_handle = 0x%lX", start_payload->session_handle));
    }

    EPGE_EXIT_DBG((__FUNCTION__));
    return ret_status;
}


static GS_STATUS AutoCompleteStopOperationHandler(
                                AP_PL_AUTOCOMPLETE_STOP_EVENT   *stop_payload
                               )
{
    GS_STATUS                       ret_status = GS_STATUS_NOT_OK;
    SEARCH_STATUS                   search_status = SEARCH_STOP_FAILED;
    GS_AUTOCOMPLETE_SESSION_INFO    *sesson_info = NULL;

    EPGE_ENTRY_DBG((__FUNCTION__));

    sesson_info = GetAutoCompleteSessionUsingHandle(stop_payload->session_handle);
    if(NULL != sesson_info)
    {
        switch(stop_payload->status)
        {
            case GSA_AUTOCOMPLETE_STOP_SUCCESS:
            {
                search_status = SEARCH_STOP_SUCCESS;
                break;
            }

            case GSA_AUTOCOMPLETE_STOP_FAILED:
            default:
            {
                break;
            }
        }

        ret_status = GS_STATUS_OK;
        EPGE_DBG(("Notifying application, search_handle = 0x%lX, stop_status = %u",
                  stop_payload->session_handle, search_status));

        NotifyAutoCompleteStatus(search_status,
                                 sesson_info
                                );
    }
    else
    {
        EPGE_ERROR_DBG(("Unable fo find valid autocomplete session with "
                        "search_handle = 0x%lX", stop_payload->session_handle));
    }

    EPGE_EXIT_DBG((__FUNCTION__));
    return ret_status;
}


static GS_STATUS AutoCompleteDestroyOperationHandler(
                            AP_PL_AUTOCOMPLETE_DESTROY_EVENT    *destroy_payload
                           )
{
    GS_STATUS                       ret_status = GS_STATUS_NOT_OK;
    SEARCH_STATUS                   search_status = SEARCH_DISPOSE_FAILED;
    GS_AUTOCOMPLETE_SESSION_INFO    *sesson_info = NULL;

    EPGE_ENTRY_DBG((__FUNCTION__));

    sesson_info = GetAutoCompleteSessionUsingHandle(destroy_payload->session_handle);
    if(NULL != sesson_info)
    {
        switch(destroy_payload->status)
        {
            case GSA_AUTOCOMPLETE_DESTROY_SUCCESS:
            {
                search_status = SEARCH_DISPOSE_SUCCESS;
                break;
            }

            case GSA_AUTOCOMPLETE_DESTROY_FAILED:
            default:
            {
                break;
            }
        }

        EPGE_DBG(("Notifying application, search_handle = 0x%lX, destroy_status = %u",
                  destroy_payload->session_handle, search_status));

        NotifyAutoCompleteStatus(search_status,
                                 sesson_info
                                );

        /* Clear the session info from the session list. */
        ReleaseAutoCompleteSession(sesson_info);
    }
    else
    {
        EPGE_ERROR_DBG(("Unable fo find valid autocomplete session with "
                        "search_handle = 0x%lX", destroy_payload->session_handle));
    }

    EPGE_EXIT_DBG((__FUNCTION__));
    return ret_status;
}


/* Method to Notify the search status to JNI/Java application in App task Context */
static void NotifySearchStatus(_in_ SEARCH_STATUS           status,
                               _in_ GS_SEARCH_SESSION_INFO  *session_info
                              )
{
    BOOLEAN notify = FALSE;
    NotifySearchStatusHandler gs_notify_handler = NULL;

    EPGE_DBG(("NotifySearchStatus: search status: %d", status));
    EPGE_DBG(("NotifySearchStatus: STATUS[%d] destroyed: [%d] stopped[%d]",
        status, session_info->is_session_destroyed,
        session_info->is_session_stopped));

    if (GS_STATUS_OK == GLOBALSEARCH_GetNotificationHandler(&gs_notify_handler))
    {
        /*Status is INITIATED/COMPLETED and session is not stopped OR
        Status is not DISPOSE and session is not destroyed then only notify */
        if (((status == SEARCH_COMPLETED) || (status == SEARCH_INITIATED) || (status == SEARCH_FAILED) ||
            (status == SEARCH_RETRIEVAL_SUCCESS) || (status == SEARCH_RETRIEVAL_FAILED))&&
            (session_info->is_session_stopped == FALSE) &&
            (session_info->is_session_destroyed == FALSE))
        {
            notify = TRUE;
        }
        else if ((status == SEARCH_STOP_SUCCESS) &&
            (session_info->is_session_destroyed == FALSE))
        {
            notify = TRUE;
        }
        else if ((status == SEARCH_DISPOSE_SUCCESS) || (status == SEARCH_DISPOSE_FAILED))
        {
            notify = TRUE;
        }

        if (notify == TRUE)
        {
            /* Notify to Application only if session destroy is not requested. */
            gs_notify_handler(status, session_info->session_handle, SEARCH_TYPE_GLOBALSEARCH);
            //destroy_list = FALSE;
        }
    }
    else
    {
        EPGE_DBG(("NotifySearchStatus: !!! Handler not registered !!!"));
    }
#if 0
    if (destroy_list == TRUE)
    {
        /* This case can come only when a session has previously requested for
           some data and before the response is processed by AppEngine, EPG has
           requested for session destroy. Once event is processed, it is found
           that session destroy has already been requested and hence instead of
           caching the result list freeing it here. This is done to make sure
           that the system does not run out of semaphores as every DLIST requires
           1 semaphore. */
        DestroySearchResultList(&f_active_gs_session_list.session_info[session_index].result_list,
            &f_active_gs_session_list.session_info[session_index].num_result_elems);
    }
#endif

}


/* Method to set Client ID filter to GLOBAL_SEARCH_FILTER */
static STATUS SetClientIDFilter(GLOBAL_SEARCH_FILTER    *filter)
{
    STATUS              status = NOT_OK;
    ULONG               card_id = 0;

    EPGE_ENTRY_DBG(("SetClientIDFilter"));

    status = VIDEOGUARD_GetSmartCardID(&card_id);

    if(OK == status)
    {

        /* status returned from this function will be always OK */
        status = APPBASE_Itoa(card_id, &(filter->client_id[0]), DECIMAL_BASE);
        EPGE_DBG(("SetClientIDFilter: CLIENT ID: [%s] strlength [%d] status = [%d]",
            filter->client_id, strlen((char *)filter->client_id), status));
    }
    else
    {
        EPGE_DBG(("SetClientIDFilter: VIDEOGUARD_GetSmartCardID status = [%d]",
            status));
    }

    return status;
}


/* Method to Create Global Search request */
static GS_STATUS CreateGlobalSearchRequest(GLOBAL_SEARCH_FILTER     *filter,
                                           GS_SEARCH_SESSION_INFO   *session_info
                                          )
{
    UBYTE                       result_element_type = 0U;
    BOOLEAN                     any_plugin_selected = FALSE;
    GS_STATUS                   ret_status = GS_STATUS_NOT_OK;
    SYSTEM_STATUS               int_status = DP_API_STATUS_NOT_OK;
    DBO_SEARCH_PLUGIN_INFO      *plugin_info = NULL;
    CONTENT_ORIGIN_FILTER_LIST  *origin_filter_list = NULL;

    EPGE_ENTRY_DBG(("CreateGlobalSearchRequest"));

    plugin_info = session_info->req_session.plugin_info;

    if(IS_FILTER_SET(filter->filter_mask_hi,
                     filter->filter_mask_lo,
                     FILTER_MASK_ORIGIN_FILTER_LIST
                    )
      )
    {
        origin_filter_list = &(filter->origin_filter_list);
    }

    if(IS_FILTER_SET(filter->filter_mask_hi,
                     filter->filter_mask_lo,
                     FILTER_MASK_RESULT_ELEMENT_TYPE
                    )
      )
    {
        result_element_type = filter->result_element_type;
    }

    any_plugin_selected = CheckAndSelectPlugins(filter->source,
                                                result_element_type,
                                                origin_filter_list,
                                                plugin_info
                                               );
    if(TRUE == any_plugin_selected)
    {
        session_info->req_session.search_type = SEARCH_TYPE_GLOBALSEARCH;
        session_info->req_session.caller_data = (void *)session_info->session_handle;
        session_info->req_session.async_callback = SearchNotifyStatusClbk;

        int_status = DBO_CreateSearchRequest(&(session_info->req_session));
        if(DP_API_STATUS_OK == int_status)
        {
            ret_status = GS_STATUS_OK;
            EPGE_DBG(("CreateGlobalSearchRequest - Search request is initiated with ODMgr"));
        }
        else
        {
            EPGE_ERROR_DBG(("CreateGlobalSearchRequest - DBO_CreateSearchRequest failed"));
        }
    }

    EPGE_EXIT_DBG(("CreateGlobalSearchRequest returned, status = %d", ret_status));
    return ret_status;
}


/* Method to Create Out of Band Grid request  */
static GS_STATUS CreateSearchOOBRequest(GLOBAL_SEARCH_FILTER    *filter,
                                        GS_SEARCH_SESSION_INFO  *session_info
                                       )
{
    UBYTE                   bouquet_id_str[20];
    USHORT                  bouquet_id;
    GS_STATUS               ret_status = GS_STATUS_NOT_OK;
    SYSTEM_STATUS           int_status = DP_API_STATUS_NOT_OK;
    DBO_SEARCH_PLUGIN_INFO  *plugin_info = NULL;

    EPGE_ENTRY_DBG(("CreateSearchOOBRequest"));

    /* Fill the plugin Info */
    plugin_info = session_info->req_session.plugin_info;

    plugin_info[0].plugin_type = DBO_PLUGIN_TYPE_CMDC;
    plugin_info[0].content_type = DBO_CONTENT_TYPE_CMDC_LTV;

    GRIDQUERY_GetCachedDBInfo(&session_info->dbe_db_handle,
                    &session_info->req_session.plugin_info[0].dbo_plugin_internal.insert_prep_stmt_handle,
                    &session_info->retrieval_stmt);
    session_info->req_session.plugin_info[0].dbo_plugin_internal.db_context = session_info->dbe_db_handle;

    VIDEOGUARD_GetBouquetIDFromFrontEndType(IP_FRONTEND, &bouquet_id);
    /** Adding Offset in case of IPMC OTT installation mode to point to master bouquet.
      * Offset addition cannot be handled inside VIDEOGUARD_GetBouquetIDFromFrontEndType()
      * as done in case of HYBRID mode because IPMC_Frontend and IPMC_OTT_frontend point to same IP_FRONTEND
      */
#if defined (FEATURE_UNIFIED_PROFILE_SUPPORT)
    if(TRUE == CORE_IsBoxInIPMultiCastOTTMode())
    {
        bouquet_id += CLIENT_GetBouquetOffsetForIPMCOTTMode();
    }
#endif
    sprintf((char*)bouquet_id_str, "%d", bouquet_id);

    strcpy((char*)filter->region_id, (const char*)bouquet_id_str);
    filter->filter_mask_lo |= FILTER_MASK_REGION_ID;

    filter->search_type = GSA_SEARCH_TYPE_GRID_REQUEST;
    session_info->req_session.search_type = SEARCH_TYPE_GLOBALSEARCH;
    session_info->req_session.caller_data =  (void *)session_info->session_handle;
    session_info->req_session.async_callback = SearchNotifyStatusClbk;

    int_status = DBO_CreateSearchRequest(&(session_info->req_session));
    if(DP_API_STATUS_OK == int_status)
    {
        ret_status = GS_STATUS_OK;
        EPGE_DBG(("CreateSearchOOBRequest - Search request is initiated with ODMgr"));
    }
    else
    {
        EPGE_ERROR_DBG(("CreateSearchOOBRequest - DBO_CreateSearchRequest failed"));
    }

    EPGE_EXIT_DBG(("CreateSearchOOBRequest returned, status = %d", ret_status));
    return ret_status;
}


static void UpdateSIPreferredServiceLocators(GLOBAL_SEARCH_FILTER *filter)
{
#ifdef FEATURE_HYBRID_SERVICE_LIST
    STATUS status = ERROR;
    EPG_SERVICE_INFO serv_info = {{0}};
    USHORT loop_index = 0;
#endif /* FEATURE_HYBRID_SERVICE_LIST */

    EPGE_DBG(("UpdateSIPreferredServiceLocators: no_of_loc[%d]", filter->no_of_loc));

#ifdef FEATURE_HYBRID_SERVICE_LIST
    for (; loop_index < filter->no_of_loc; loop_index ++)
    {
        status = ENGAPIServiceQueryGetEPGServiceInfoFromServiceLocator(
                    &(filter->locator[loop_index]), &serv_info);
        EPGE_DBG(("UpdateSIPreferredServiceLocators: "
            "ENGAPIServiceQueryGetEPGServiceInfoFromServiceLocator: status[%d] "
            "Triplet[%d %d %d]", status, filter->locator[loop_index].loc.srv_ref.service_id,
            filter->locator[loop_index].loc.srv_ref.transport_stream_id,
            filter->locator[loop_index].loc.srv_ref.original_network_id));
        if (OK ==status)
        {
            status = ENGAPIServiceQueryGetSIPreferredServiceInfo(&serv_info);
            EPGE_DBG(("UpdateSIPreferredServiceLocators: "
                "ENGAPIServiceQueryGetSIPreferredServiceInfo: status[%d]", status));
            if (OK ==status)
            {
                filter->locator[loop_index].loc.srv_ref =
                    serv_info.serv_locator.loc.srv_ref;
                EPGE_DBG(("UpdateSIPreferredServiceLocators: After Overridden: Triplet[%d %d %d]",
                    filter->locator[loop_index].loc.srv_ref.service_id,
                    filter->locator[loop_index].loc.srv_ref.transport_stream_id,
                    filter->locator[loop_index].loc.srv_ref.original_network_id));
            }
        }
    }
#endif

    return;
}


static void SetAutocompleteSearchParameters(
                            _in_ AUTOCOMPLETE_SEARCH_FILTER     *filter,
                            _in_ UBYTE                          *search_string,
                            _in_ GS_AUTOCOMPLETE_SESSION_INFO   *session_info
                           )
{
    /* Copy the complete filter data first */
    memcpy(&(session_info->req_session.filter.as_filter.input_string[0]),
           search_string,
           GSA_MAX_AUTOCOMPLETE_STRING_LENGTH
          );

    memcpy(&(session_info->req_session.dbo_internal.as_start_filter.input_string[0]),
           search_string,
           GSA_MAX_AUTOCOMPLETE_STRING_LENGTH
          );
    session_info->req_session.dbo_internal.as_start_filter.max_no_results = filter->max_no_results;

    memcpy(&(session_info->req_session.filter.as_filter.ac_filter), filter, sizeof(AUTOCOMPLETE_SEARCH_FILTER));
    session_info->req_session.sort_criteria.num_sort_criterion = 0;

    return;
}


static void SetGlobalSearchParameters(_in_  GLOBAL_SEARCH_FILTER    *filter,
                                      _in_  GSA_SORT_CRITERIA_LIST  *sort_criteria,
                                      _in_  GS_SEARCH_SESSION_INFO  *session_info
                                     )
{
    GLOBAL_SEARCH_FILTER *global_search_filter = NULL;

    global_search_filter = &(session_info->req_session.filter.gs_filter);
    session_info->req_session.sort_criteria = *sort_criteria;

    /* Copy the complete filter data first */
    memcpy(global_search_filter, filter, sizeof(GLOBAL_SEARCH_FILTER));

    /**** Update any filter data which needs to be overriden *****/
    /* Update search type */
    if (((FILTER_MASK(filter->filter_mask_hi, filter->filter_mask_lo) & FILTER_MASK_RESULT_ELEMENT_TYPE)
        == FILTER_MASK_RESULT_ELEMENT_TYPE) &&
        (global_search_filter->result_element_type == GS_RESULT_ELEMENT_TYPE_GRID_ITEM) &&
        (global_search_filter->grid_item_type == RESULT_ELEMENT_GRID_ITEM_TYPE_SERVICE))
    {
        global_search_filter->search_type = GSA_SEARCH_TYPE_GRID_REQUEST;

        /* Use the preferred SI language for GRID request */
        DP_API_GetConfigParams(DP_API_CONFIG_PARAMS_SI_LANGUAGE,
                            (void *)&global_search_filter->search_language);
    }
    else
    {
        global_search_filter->search_type = filter->search_type;
    }

    if ( ((FILTER_MASK(filter->filter_mask_hi, filter->filter_mask_lo) & FILTER_MASK_SERVICE_LOCATOR_LIST) == FILTER_MASK_SERVICE_LOCATOR_LIST) ||
        ((FILTER_MASK(filter->filter_mask_hi,filter->filter_mask_lo) & FILTER_MASK_CONTENT_LOCATOR_LIST) == FILTER_MASK_CONTENT_LOCATOR_LIST) )
    {
        /* In this case 'locator' field has data, which needs to be copied to local memory */
        global_search_filter->no_of_loc = filter->no_of_loc;
        global_search_filter->locator = (LOCATOR*) DP_Malloc(sizeof(LOCATOR) * filter->no_of_loc);
        memcpy(global_search_filter->locator, filter->locator, (sizeof(LOCATOR) * filter->no_of_loc));

        if (global_search_filter->search_type == GSA_SEARCH_TYPE_GRID_REQUEST)
        {
            UpdateSIPreferredServiceLocators(global_search_filter);
        }
    }

    /* Set Client ID filter for search types other than grid request */
    if(GSA_SEARCH_TYPE_GRID_REQUEST != global_search_filter->search_type)
    {
        SetClientIDFilter(global_search_filter);
    }

    if ((FILTER_MASK(filter->filter_mask_hi, filter->filter_mask_lo) & FILTER_MASK_COLLAPSED_INFO) ==
        FILTER_MASK_COLLAPSED_INFO)
    {
        /* TBD: Needs memory allocation */
    }

    return;
}


static SYSTEM_STATUS StartAutocompleteRequest(GS_AUTOCOMPLETE_SESSION_INFO *session_info)
{
    UBYTE                       result_element_type = 0U;
    BOOLEAN                     any_plugin_selected = FALSE;
    SYSTEM_STATUS               ret_status = DP_API_STATUS_NOT_OK;
    DBO_SEARCH_PLUGIN_INFO      *plugin_info = NULL;
    AUTOCOMPLETE_SEARCH_FILTER  *filter_info = NULL;
    CONTENT_ORIGIN_FILTER_LIST  *origin_filter_list = NULL;

    EPGE_ENTRY_DBG((__FUNCTION__));

    plugin_info = session_info->req_session.plugin_info;
    filter_info = &(session_info->req_session.filter.as_filter.ac_filter);

    if(IS_FILTER_SET(filter_info->filter_mask_hi,
                     filter_info->filter_mask_lo,
                     FILTER_MASK_ORIGIN_FILTER_LIST
                    )
      )
    {
        origin_filter_list = &(filter_info->origin_filter_list);
    }

    if(IS_FILTER_SET(filter_info->filter_mask_hi,
                     filter_info->filter_mask_lo,
                     FILTER_MASK_RESULT_ELEMENT_TYPE
                    )
      )
    {
        result_element_type = filter_info->result_element_type;
    }

    any_plugin_selected = CheckAndSelectPlugins(filter_info->source,
                                                result_element_type,
                                                origin_filter_list,
                                                plugin_info
                                               );
    if(TRUE == any_plugin_selected)
    {
        session_info->req_session.search_type = SEARCH_TYPE_AUTOCOMPLETE;
        session_info->req_session.caller_data =  (void *)session_info->session_handle;
        session_info->req_session.async_callback = AutocompleteNotifyStatusClbk;

        ret_status= DBO_CreateSearchRequest(&(session_info->req_session));
    }
    else
    {
        EPGE_ERROR_DBG(("None of the plugins selected with given search criteria"));
    }

    EPGE_EXIT_DBG((__FUNCTION__));
    return ret_status;
}


static SYSTEM_STATUS RestartAutocompleteRequest(
                                AUTOCOMPLETE_SEARCH_FILTER      *filter,
                                UBYTE                           *search_string,
                                GS_AUTOCOMPLETE_SESSION_INFO    *session_info
                               )
{
    SYSTEM_STATUS           ret_status = DP_API_STATUS_NOT_OK;
    DBO_SEARCH_REQ_SESSION  *req_session = NULL;

    EPGE_ENTRY_DBG((__FUNCTION__));

    req_session = &(session_info->req_session);

    if(DBO_SEARCH_STATUS_IN_PROGRESS != req_session->search_status_info.status)
    {
        if(SYSTEMSTRING_NULL_HANDLE != session_info->next_char_hdl)
        {
            SYSTEMSTRING_Destroy(session_info->next_char_hdl);
            session_info->next_char_hdl = SYSTEMSTRING_NULL_HANDLE;
        }

        memcpy(&(req_session->dbo_internal.as_start_filter.input_string[0]),
               search_string,
               GSA_MAX_AUTOCOMPLETE_STRING_LENGTH
              );

        session_info->is_session_stopped = FALSE;
        req_session->search_type = SEARCH_TYPE_AUTOCOMPLETE;
        req_session->dbo_internal.as_start_filter.max_no_results = filter->max_no_results;
        req_session->caller_data = (void *)session_info->session_handle;
        req_session->async_callback = AutocompleteNotifyStatusClbk;

        ret_status = DBO_CreateSearchRequest(req_session);
    }
    else
    {
        EPGE_ERROR_DBG(("Can't restart as previous autocomplete is in-progress"));
    }

    EPGE_EXIT_DBG((__FUNCTION__));
    return ret_status;
}


static GS_STATUS CreateSearchRequest(GLOBAL_SEARCH_FILTER   *filter,
                                     GS_SEARCH_SESSION_INFO *session_info
                                    )
{
    GS_STATUS           ret_status = GS_STATUS_NOT_OK;
    DBO_CONTENT_TYPE    plugin_source_support = DBO_PLUGIN_GET_CMDC_SOURCES_SUPPORTED();

    EPGE_ENTRY_DBG(("CreateSearchRequest"));

    EPGE_DBG(("CreateSearchRequest - source[0x%lX] search_type[%lu] plugin_source_support[%d]",
              filter->source,
              filter->search_type,
              plugin_source_support));

    /* Check if search type is Grid then go for OOB request to CMDC plugin */
    if((GSA_SEARCH_TYPE_GRID_REQUEST == filter->search_type) &&
       (IS_BIT_SET(filter->source, GSA_SEARCH_SOURCE_SI)) &&
       (IS_BIT_SET(plugin_source_support, DBO_CONTENT_TYPE_CMDC_LTV))
      )
    {
        /* Go OOB and store oob result in temp db and post completed event */
        ret_status = CreateSearchOOBRequest(filter,
                                            session_info);
    }
    else
    {
        /* It is considered as global search request */
        ret_status = CreateGlobalSearchRequest(filter,
                                               session_info);
    }

    EPGE_EXIT_DBG(("CreateSearchRequest returned, status = %d", ret_status));
    return ret_status;
}


static SYSTEM_STATUS AutocompleteNotifyStatusClbk(
                                    _in_ void                     *session_info,
                                    _in_ DBO_SEARCH_ASYNC_EVENT   event
                                   )
{
    BOOLEAN                  notify_client = true;
    SYSTEM_STATUS            ret_status = ERROR;
    DBO_SEARCH_REQ_SESSION  *req_session = (DBO_SEARCH_REQ_SESSION *)session_info;
    AP_PL_GLOBALSEARCH_EVENT payload = {0};

    if(DBO_SEARCH_ASYNC_EVENT_SEARCH_STATUS == event)
    {
        payload.search_operation = AUTOCOMPLETE_OPERATION_START;
        payload.data.pl_autocomplete_start.session_handle = (ULONG)req_session->caller_data;

        EPGE_DBG(("AutocompleteNotifyStatusClbk : search status = %d sess hdl %lu", req_session->search_status_info.status,
                                                    payload.data.pl_autocomplete_start.session_handle));

        switch(req_session->search_status_info.status)
        {
            case DBO_SEARCH_STATUS_SUCCESS:
            {
                payload.data.pl_autocomplete_start.status = GSA_AUTOCOMPLETE_START_SUCCCESS;
                payload.data.pl_autocomplete_start.max_available_results = req_session->search_status_info.info.success.total_num_results;
                payload.data.pl_autocomplete_start.num_result_elems = req_session->search_status_info.info.success.total_num_results;
            }
            break;

            case DBO_SEARCH_STATUS_FAILED:
                payload.data.pl_autocomplete_start.status = GSA_AUTOCOMPLETE_START_FAILED;
            break;

            case DBO_SEARCH_STATUS_PARTIAL:
            case DBO_SEARCH_STATUS_TIMEDOUT:
                payload.data.pl_autocomplete_start.status = GSA_AUTOCOMPLETE_TIME_OUT;
                payload.data.pl_autocomplete_start.max_available_results = req_session->search_status_info.info.success.total_num_results;
                payload.data.pl_autocomplete_start.num_result_elems = req_session->search_status_info.info.success.total_num_results;
            break;

            default:
                notify_client = false;
            break;
        }
    }
    else if(DBO_SEARCH_ASYNC_EVENT_STOP_STATUS == event)
    {
        payload.search_operation = AUTOCOMPLETE_OPERATION_STOP;
        payload.data.pl_autocomplete_stop.session_handle = (ULONG)req_session->caller_data;

        EPGE_DBG(("AutocompleteNotifyStatusClbk : before calling session_handle = %d", payload.data.pl_autocomplete_stop.session_handle));

        switch(req_session->stop_status)
        {
            case DBO_SEARCH_STOP_STATUS_SUCCESS:
                payload.data.pl_autocomplete_stop.status = GSA_AUTOCOMPLETE_STOP_SUCCESS;
                break;

            case DBO_SEARCH_STOP_STATUS_FAILED:
                payload.data.pl_autocomplete_stop.status = GSA_AUTOCOMPLETE_STOP_FAILED;
                break;

            default:
                notify_client = false;
                break;
        }
    }
    else if(DBO_SEARCH_ASYNC_EVENT_DESTROY_STATUS == event)
    {
        payload.search_operation = AUTOCOMPLETE_OPERATION_DESTROY;
        payload.data.pl_autocomplete_destroy.session_handle = (ULONG)req_session->caller_data;

        EPGE_DBG(("AutocompleteNotifyStatusClbk : before calling session_handle = %d", payload.data.pl_autocomplete_destroy.session_handle));

        switch(req_session->destroy_status)
        {
            case DBO_SEARCH_DESTROY_STATUS_SUCCESS:
                payload.data.pl_autocomplete_destroy.status = GSA_AUTOCOMPLETE_DESTROY_SUCCESS;
                break;

            case DBO_SEARCH_DESTROY_STATUS_FAILED:
                payload.data.pl_autocomplete_destroy.status = GSA_AUTOCOMPLETE_DESTROY_FAILED;
                break;

            default:
                notify_client = false;
                break;
        }
    }
    else
    {
        notify_client = false;
    }

    if(true == notify_client)
    {
        ret_status = APISendSelfEvent(AP_EV_MISC_GLOBAL_SEARCH_EVENT,
                                      &payload,
                                      sizeof(AP_PL_GLOBALSEARCH_EVENT));
    }

    EPGE_DBG(("AutocompleteNotifyStatusClbk : Exit ret_status[%d] ", ret_status));
    return ret_status;
}


static SYSTEM_STATUS SearchNotifyStatusClbk(_in_ void *session_info,
                                            _in_ DBO_SEARCH_ASYNC_EVENT event)
{
    BOOLEAN                  notify_client = true;
    SYSTEM_STATUS            ret_status = ERROR;
    AP_PL_GLOBALSEARCH_EVENT payload = {0};
    DBO_SEARCH_REQ_SESSION   *db_session_info = (DBO_SEARCH_REQ_SESSION *)session_info;

    if(DBO_SEARCH_ASYNC_EVENT_SEARCH_STATUS == event)
    {
        memset(&payload, 0x0, sizeof(AP_PL_GLOBALSEARCH_EVENT));
        payload.search_operation = SEARCH_OPERATION_START;
        payload.data.pl_search_status.param_bag = 0;
        payload.data.pl_search_status.session_handle = (ULONG)db_session_info->caller_data;

        EPGE_DBG(("SearchNotifyStatusClbk : search status = %d sess hdl %lu", db_session_info->search_status_info.status,
                                                    payload.data.pl_search_status.session_handle));

        switch(db_session_info->search_status_info.status)
        {
            case DBO_SEARCH_STATUS_IN_PROGRESS:
            {
                payload.data.pl_search_status.response.search_status = GSA_SEARCH_STATUS_INITIATED;
                break;
            }

            case DBO_SEARCH_STATUS_SUCCESS:
                    payload.data.pl_search_status.response.search_status = GSA_SEARCH_STATUS_COMPLETE;
                break;

            case DBO_SEARCH_STATUS_FAILED:
                /* Incase of grid query, EPG might have queried for SAT + IP services SI.
                 * If IP services SI fetch fails due network failures, server down etc.
                 * We should be showing atleast satellite SI fetched locally.
                 * So entire grid search status should go as COMPLETE instead of FAILED.
                 */
                if(GSA_SEARCH_TYPE_GRID_REQUEST == db_session_info->filter.gs_filter.search_type)
                {
                    payload.data.pl_search_status.response.search_status = GSA_SEARCH_STATUS_COMPLETE;
                }
                else
                {
                    payload.data.pl_search_status.response.search_status = GSA_SEARCH_STATUS_FAILED;
                }
                break;

            default:
                notify_client = false;
                break;
        }
    }
    else if(DBO_SEARCH_ASYNC_EVENT_DESTROY_STATUS == event)
    {
        memset(&payload, 0x0, sizeof(AP_PL_GLOBALSEARCH_EVENT));
        payload.search_operation = SEARCH_OPERATION_DESTROY;
        payload.data.pl_search_close.session_handle = (ULONG)db_session_info->caller_data;

        EPGE_DBG(("SearchNotifyStatusClbk : before calling session_handle = %d", payload.data.pl_search_close.session_handle));

        switch(db_session_info->destroy_status)
        {
            case DBO_SEARCH_DESTROY_STATUS_SUCCESS:
                payload.data.pl_search_close.status = GSA_SEARCH_CLOSE_SUCCESS;
                break;

            case DBO_SEARCH_DESTROY_STATUS_FAILED:
                payload.data.pl_search_close.status = GSA_SEARCH_CLOSE_FAILED;
                break;

            default:
                notify_client = false;
                break;
        }
    }
    else
    {
        notify_client = false;
    }

    if(true == notify_client)
    {
        ret_status = APISendSelfEvent(AP_EV_MISC_GLOBAL_SEARCH_EVENT,
                                      &payload,
                                      sizeof(AP_PL_GLOBALSEARCH_EVENT));
    }

    EPGE_DBG(("SearchNotifyStatusClbk : Exit ret_status[%d] ", ret_status));
    return ret_status;
}

static SYSTEM_STATUS SearchRetrieveResultsCallback(void *user_cookie,
                                                   DBO_SEARCH_ASYNC_EVENT event)
{
    SYSTEM_STATUS ret_status = SYSTEM_STATUS_OK;
    AP_PL_GLOBALSEARCH_EVENT        payload = {0};
    DBO_SEARCH_REQ_SESSION *dbo_session_info = NULL;
    BOOLEAN post_required = TRUE;

    dbo_session_info = (DBO_SEARCH_REQ_SESSION*)user_cookie;

    if(DBO_SEARCH_ASYNC_EVENT_RETRIEVAL_STATUS == event)
    {
        payload.search_operation = SEARCH_OPERATION_LIST_RETRIEVE;
        payload.data.pl_search_retrieve.session_handle =
                                (GSA_OPERATION_HANDLE)dbo_session_info->caller_data;

        EPGE_DBG(("SearchRetrieveResultsCallback : retrv status = %d sess hdl %lu", dbo_session_info->retrieval_info.retrieval_status,
                                                    payload.data.pl_search_status.session_handle));

        payload.data.pl_search_retrieve.start_index = dbo_session_info->retrieval_info.start_index;

        if((DBO_SEARCH_RETRIEVAL_STATUS_SUCCESS == dbo_session_info->retrieval_info.retrieval_status) ||
           (DBO_SEARCH_RETRIEVAL_STATUS_PARTIAL == dbo_session_info->retrieval_info.retrieval_status))
        {
            payload.data.pl_search_retrieve.nb_elem = dbo_session_info->retrieval_info.info.success.retrieved_count;
        }

        switch(dbo_session_info->retrieval_info.retrieval_status)
        {
            case DBO_SEARCH_RETRIEVAL_STATUS_SUCCESS:
                payload.data.pl_search_retrieve.status = GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS;
                break;

            case DBO_SEARCH_RETRIEVAL_STATUS_PARTIAL:
                payload.data.pl_search_retrieve.status = GSA_SEARCH_RESULT_RETRIEVAL_INCOMPLETE;
                break;

            case DBO_SEARCH_RETRIEVAL_STATUS_IN_PROGRESS:
                post_required = FALSE;
                break;

            default:
                payload.data.pl_search_retrieve.status = GSA_SEARCH_RESULT_RETRIEVAL_FAILED;
                break;
        }
    }
    else
    {
        post_required = FALSE;
    }

    if(TRUE == post_required)
    {
        if(OK != APISendSelfEvent(AP_EV_MISC_GLOBAL_SEARCH_EVENT, &payload,
                                      sizeof(AP_PL_GLOBALSEARCH_EVENT)))
        {

            ret_status = SYSTEM_STATUS_NOT_OK;
        }
    }

    EPGE_DBG(("SearchRetrieveResultsCallback : Exit ret_status[%d] ", ret_status));

    return ret_status;
}
#endif /* FEATURE_GLOBAL_SEARCH */


static SYSTEM_STATUS GridWindowSearchNotifyClbk(
                                        void                    *session_info,
                                        DBO_SEARCH_ASYNC_EVENT  event
                                       )
{
    bool                    notify_client = false;
    PL_OOB_GRID_WINDOW      pl_oob_grid_window = {0};
    GS_SEARCH_SESSION_INFO  *search_session_info = NULL;
    DBO_SEARCH_REQ_SESSION  *req_session_info = NULL;

    EPGE_ENTRY_DBG(("GridWindowSearchNotifyClbk"));

    if(NULL != session_info)
    {
        req_session_info = session_info;
        search_session_info = GetGlobalSearchSessionUsingHandle((ULONG)(req_session_info->caller_data));
        if(NULL != search_session_info)
        {
            EPGE_DBG(("GridWindowSearchNotifyClbk - search_event = %d", event));

            if(DBO_SEARCH_ASYNC_EVENT_SEARCH_STATUS == event)
            {
                EPGE_DBG(("GridWindowSearchNotifyClbk - search_status = %d", req_session_info->search_status_info.status));

                /* Incase of grid query, EPG might have queried for SAT + IP services SI.
                 * If IP services SI fetch fails due network failures, server down etc.
                 * We should be showing atleast satellite SI fetched locally.
                 * So entire grid search status should go as COMPLETE instead of FAILED.
                 */
                if((DBO_SEARCH_STATUS_SUCCESS == req_session_info->search_status_info.status) ||
                   (DBO_SEARCH_STATUS_FAILED == req_session_info->search_status_info.status) ||
                   (DBO_SEARCH_STATUS_TIMEDOUT == req_session_info->search_status_info.status)
                  )
                {
                    notify_client = true;
                    pl_oob_grid_window.req_id = search_session_info->session_handle;
                    pl_oob_grid_window.error_code = OK;
                }
                else
                {
                    notify_client = false;
                    EPGE_DBG(("Ignoring search_status = %d for gridwindow query",
                              req_session_info->search_status_info.status));
                }
            }
            else if(DBO_SEARCH_ASYNC_EVENT_DESTROY_STATUS == event)
            {
                FreeSearchFilterResource(search_session_info);
                memset(search_session_info, 0x0, sizeof(GS_SEARCH_SESSION_INFO));
            }
            else
            {
                /** There is no retrieval for grid queries, so apart from
                 * create/destroy events, we are not supposed to received any event.
                 */
                EPGE_ERROR_DBG(("Invalid asynchronous search event = %d received", event));
            }

            if(true == notify_client)
            {
                APISendSelfEvent(EV_OOB_GRID_RESP,
                                 &pl_oob_grid_window,
                                 sizeof(PL_OOB_GRID_WINDOW)
                                );
            }
        }
    }

    EPGE_EXIT_DBG(("GridWindowSearchNotifyClbk returned"));
    return DP_API_STATUS_OK;
}


/** @brief Generates the unique session handle
*/
static ULONG GenerateUniqueSessionHandle(void)
{
    static ULONG session_handle_gen = 0;    /* The Session handle generator */


    return ++session_handle_gen;
}

/* Method to free the dynamic memory allocated during the set search paramters in start search */
static void FreeSearchFilterResource(GS_SEARCH_SESSION_INFO *session_info)
{
    GLOBAL_SEARCH_FILTER *global_search_filter = NULL;

    global_search_filter = &(session_info->req_session.filter.gs_filter);

    /* free the memory allocated for locator */
    if(NULL != global_search_filter->locator)
    {
        DP_Free(global_search_filter->locator);
        global_search_filter->locator = NULL;
    }

}

static GS_SEARCH_SESSION_INFO *GetGlobalSearchSessionUsingHandle(
                                                _in_    ULONG   session_handle
                                               )
{
    USHORT                  indx = 0U;
    GS_SEARCH_SESSION_INFO  *session_info = NULL;

    EPGE_ENTRY_DBG(("GetGlobalSearchSessionUsingHandle"));

    if(GSA_INVALID_HANDLE != session_handle)
    {
        for(indx = 0U; indx < GSA_MAX_SEARCH_SESSIONS; ++indx)
        {
            if(session_handle == f_active_gs_session_list.session_info[indx].session_handle)
            {
                session_info = &(f_active_gs_session_list.session_info[indx]);
                break;
            }
        }
    }

    EPGE_EXIT_DBG(("GetGlobalSearchSessionUsingHandle returned, session_info = 0x%X",
                    session_info));
    return session_info;
}


static GS_SEARCH_SESSION_INFO *GetFreeGlobalSearchSession(void)
{
    USHORT                  indx = 0U;
    GS_SEARCH_SESSION_INFO  *session_info = NULL;

    EPGE_ENTRY_DBG((__FUNCTION__));

    for(indx = f_active_gs_session_list.free_session_pos; indx < GSA_MAX_SEARCH_SESSIONS; ++indx)
    {
        if(GSA_INVALID_HANDLE == f_active_gs_session_list.session_info[indx].session_handle)
        {
            session_info = &(f_active_gs_session_list.session_info[indx]);
            break;
        }
    }

    if(NULL == session_info)
    {
        for(indx = 0U; indx < f_active_gs_session_list.free_session_pos; ++indx)
        {
            if(GSA_INVALID_HANDLE == f_active_gs_session_list.session_info[indx].session_handle)
            {
                session_info = &(f_active_gs_session_list.session_info[indx]);
                break;
            }
        }
    }

    if(NULL != session_info)
    {
        memset(session_info, 0x00, sizeof(GS_SEARCH_SESSION_INFO));
        session_info->session_handle = GenerateUniqueSessionHandle();
        session_info->is_session_destroyed = FALSE;
        session_info->is_retrieval_in_progress = FALSE;
        session_info->is_session_stopped = FALSE;

        EPGE_DBG(("Free search session found, indx = %d, search_handle = 0x%lX, "
                  "session_info = 0x%X", indx, session_info->session_handle,
                  session_info));

        f_active_gs_session_list.free_session_pos = (((GSA_MAX_SEARCH_SESSIONS - 1U) == indx) ?
                                                      (0U) :
                                                      (indx + 1U)
                                                     );
    }

    EPGE_EXIT_DBG((__FUNCTION__));
    return session_info;
}


GS_STATUS ENGAPIGlobalSearchDestroyGridWindowRequest(ULONG  request_handle)
{
    USHORT                      indx = 0U;
    BOOLEAN                     valid_session_found = FALSE;
    GS_STATUS                   ret_status = GS_STATUS_NOT_OK;
    SYSTEM_STATUS               int_status = DP_API_STATUS_NOT_OK;
    SYSTEM_STATUS               cumulative_status = DP_API_STATUS_OK;
    GS_SEARCH_SESSION_INFO      *session_info = NULL;
    AP_PL_GLOBALSEARCH_EVENT    payload = {0};
    STATUS                      os_status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIGlobalSearchDestroyGridWindowRequest"));

    for(indx = 0U; indx < GSA_MAX_SEARCH_SESSIONS; ++indx)
    {
        session_info = &(f_active_gs_session_list.session_info[indx]);

        if (TRUE == session_info->req_session.plugin_info[0].dbo_plugin_internal.is_data_from_main_db)
        {
            payload.search_operation = SEARCH_OPERATION_DESTROY;
            payload.data.pl_search_close.session_handle = session_info->session_handle;
            payload.data.pl_search_close.status = GSA_SEARCH_CLOSE_SUCCESS;

            os_status = APISendSelfEvent(AP_EV_MISC_GLOBAL_SEARCH_EVENT,
                                         &payload,
                                         sizeof(AP_PL_GLOBALSEARCH_EVENT)
                                        );
            if(OK == os_status)
            {
                session_info->is_session_destroyed = TRUE;
                ret_status = GS_STATUS_OK;
                EPGE_DBG(("DestroySearch event posted to AppTask, "
                          "search_handle = 0x%lX", session_info->session_handle));
            }
            else
            {
                EPGE_ERROR_DBG(("SEARCH_OPERATION_DESTROY event posting failed, "
                                "search_handle = 0x%lX", session_info->session_handle));
            }
        }
        else
        /** When request_handle = 0U --> means cancel all grid window queries.
         * Otherwise we need to cancel specific grid window request.
         */
        if((GridWindowSearchNotifyClbk == session_info->req_session.async_callback) &&
           (false == session_info->is_session_destroyed) &&
           ((0U == request_handle) ||
            (request_handle == session_info->session_handle))
           )
        {
            valid_session_found = TRUE;
            EPGE_DBG(("cancelling grid window query, request_handle = %d",
                      session_info->session_handle));

            int_status = DBO_DestroySearchRequest(&(session_info->req_session));
            if(DP_API_STATUS_OK == int_status)
            {
                cumulative_status |= DP_API_STATUS_OK;
                session_info->is_session_destroyed = true;
            }
            else
            {
                cumulative_status |= DP_API_STATUS_NOT_OK;
                EPGE_ERROR_DBG(("DBO_DestroySearchRequest failed, request_handle = %d",
                                session_info->session_handle));
            }
        }
    }

    /** return NOT_OK when invalid session handle passed (incase of cancel specific
     * request) or there are no requests to cancel at all (incase of cancel all
     * requests). Will also return NOT_OK when a valid session is found, but we
     * failed to delete internally. In all other cases we return status as OK.
     */
    if(FALSE == valid_session_found)
    {
        ret_status = GS_STATUS_NOT_OK;
    }
    else
    {
        ret_status = ((DP_API_STATUS_OK == cumulative_status) ?
                      (GS_STATUS_OK) :
                      (GS_STATUS_NOT_OK)
                     );
    }

    EPGE_EXIT_DBG(("ENGAPIGlobalSearchDestroyGridWindowRequest returned, status = 0x%X",
                    ret_status));
    return ret_status;
}


static GS_STATUS PrepareFiltersGridWindowRequest(
                                GS_SEARCH_SESSION_INFO          *session_info,
                                GRID_SI_QUERY_REQUEST_FILTER    *request_filter
                                )
{
    ULONG                   indx = 0U;
    USHORT                  bouquet_id;
    STATUS                  int_status = ERROR;
    GS_STATUS               ret_status = GS_STATUS_OK;
    DVB_SERVICE_LOCATOR     *service_locator = NULL;
    GLOBAL_SEARCH_FILTER    *search_filter = NULL;
    DBO_SEARCH_PLUGIN_INFO  *plugin_info = NULL;

    EPGE_ENTRY_DBG(("PrepareFiltersGridWindowRequest"));

    search_filter = &(session_info->req_session.filter.gs_filter);

    /* choose the plugin for LTV first */
    plugin_info = session_info->req_session.plugin_info;

    plugin_info[0].plugin_type = DBO_PLUGIN_TYPE_CMDC;
    plugin_info[0].content_type = DBO_CONTENT_TYPE_CMDC_LTV;

    /* make a grid-request with CMDC-C */
    search_filter->search_type = GSA_SEARCH_TYPE_GRID_REQUEST;
    search_filter->source = GSA_SEARCH_SOURCE_SI;

    /* Use the preferred SI language for GRID request */
    DP_API_GetConfigParams(DP_API_CONFIG_PARAMS_SI_LANGUAGE,
                            (void *)&search_filter->search_language);

    /* bouquet-id filter */
    int_status = VIDEOGUARD_GetBouquetIDFromFrontEndType(IP_FRONTEND,
                                                         &bouquet_id);
    if(OK == int_status)
    {
        /** Adding Offset in case of IPMC OTT installation mode to point to master bouquet.
            * Offset addition cannot be handled inside VIDEOGUARD_GetBouquetIDFromFrontEndType()
            * as done in case of HYBRID mode because IPMC_Frontend and IPMC_OTT_frontend point to same IP_FRONTEND
            */
#if defined (FEATURE_UNIFIED_PROFILE_SUPPORT)
        if(TRUE == CORE_IsBoxInIPMultiCastOTTMode())
        {
            bouquet_id += CLIENT_GetBouquetOffsetForIPMCOTTMode();
        }
#endif
        sprintf((char*)search_filter->region_id, "%d", bouquet_id);
        search_filter->filter_mask_lo |= FILTER_MASK_REGION_ID;
    }
    else
    {
        ret_status = GS_STATUS_NOT_OK;
        EPGE_ERROR_DBG(("VIDEOGUARD_GetBouquetIDFromFrontEndType failed for IP_FRONTEND"));
    }

    /* service-list filter */
    search_filter->no_of_loc = request_filter->service_loc_list.loc_list_size;
    search_filter->locator = DP_Malloc(sizeof(LOCATOR) * (search_filter->no_of_loc));
    if(NULL != search_filter->locator)
    {
        service_locator = request_filter->service_loc_list.loc_list;

        for(indx = 0U; indx < search_filter->no_of_loc; ++indx)
        {
            memcpy(&(search_filter->locator[indx]),
                   &(service_locator[indx].service_locator),
                   sizeof(LOCATOR)
                  );

            EPGE_DBG(("service_triplet: [%d.%d.%d]. content_identifier = %s\n",
                        service_locator[indx].service_locator.loc.srv_ref.original_network_id,
                        service_locator[indx].service_locator.loc.srv_ref.transport_stream_id,
                        service_locator[indx].service_locator.loc.srv_ref.service_id,
                        service_locator[indx].service_locator.content_identifier
                      ));
        }
        search_filter->filter_mask_lo |= FILTER_MASK_SERVICE_LOCATOR_LIST;
    }
    else
    {
        ret_status = GS_STATUS_NOT_OK;
        EPGE_ERROR_DBG(("DP_Malloc failed while allocating memory for service locators"));
    }

    /* duration and num_events mask are mutually exclusive.
     * When the duration mask is set, we are limiting the max_events per service.
     */
    if(IS_BIT_SET(request_filter->evt_filter.filter_mask, DVB_EVENT_FILTER_NUM_EVENT_MASK))
    {
        search_filter->max_events = request_filter->evt_filter.num_required_events;
        EPGE_DBG(("Grid window request is for num of events = %d", search_filter->max_events));
    }
    else if(IS_BIT_SET(request_filter->evt_filter.filter_mask, DVB_EVENT_FILTER_DURATION_MASK))
    {
        search_filter->max_events =(SYSTEM_MAX_NUM_DVB_EVENT_CACHE / search_filter->no_of_loc);
        EPGE_DBG(("Grid window request is for duration = %d secs", request_filter->evt_filter.duration));
    }

    /* start-time and end-time filters */
    search_filter->start_time = request_filter->evt_filter.start_time;
    search_filter->filter_mask_lo |= FILTER_MASK_START_TIME;
    search_filter->end_time = (request_filter->evt_filter.start_time + request_filter->evt_filter.duration);
    search_filter->filter_mask_lo |= FILTER_MASK_END_TIME;

    if(search_filter->max_events >= SYSTEM_MAX_NUM_DVB_EVENT_CACHE)
    {
        search_filter->max_events = SYSTEM_MAX_NUM_DVB_EVENT_CACHE - 1;
    }

    EPGE_EXIT_DBG(("PrepareFiltersGridWindowRequest returned, status = 0x%X",
                   ret_status));
    return ret_status;
}

static void PrepareSortCriteriaGridWindowRequest(
                                GS_SEARCH_SESSION_INFO          *session_info,
                                GRID_SI_QUERY_REQUEST_FILTER    *request_filter
                               )
{
    GSA_SORT_CRITERIA_LIST  *sort_criteria = NULL;

    EPGE_ENTRY_DBG(("PrepareSortCriteriaGridWindowRequest"));

    sort_criteria = &(session_info->req_session.sort_criteria);

    if(request_filter->scroll_direction == GRID_FLAG_BACKWARD)
    {
        sort_criteria->num_sort_criterion = 1U;
        sort_criteria->criteria[0].field_type = GSA_RESULT_SORT_FIELD_START_TIME;
        sort_criteria->criteria[0].order_type = GSA_SORT_ORDER_DESCENDING;
        EPGE_DBG(("PrepareSortCriteriaGridWindowRequest - results will be in descending order"));
    }
    else
    {
        sort_criteria->num_sort_criterion = 1U;
        sort_criteria->criteria[0].field_type = GSA_RESULT_SORT_FIELD_START_TIME;
        sort_criteria->criteria[0].order_type = GSA_SORT_ORDER_ASCENDING;
        EPGE_DBG(("PrepareSortCriteriaGridWindowRequest - results will be in ascending order"));
    }

    EPGE_EXIT_DBG(("PrepareSortCriteriaGridWindowRequest returned"));
    return;
}

static GS_STATUS SetAndNotifySessionRetrievalInfo(
                            _in_ DBO_SEARCH_RETRIEVAL_INFO      *retrieval_info,
                            _in_ GSA_OPERATION_HANDLE           session_handle,
                            _in_ DBO_SEARCH_RETRIEVAL_STATUS    status,
                            _in_ ULONG                          temp_start_index,
                            _in_ ULONG                          retrieved_count)
{
    GS_STATUS                   ret_status = GS_STATUS_NOT_OK;
    AP_PL_GLOBALSEARCH_EVENT    payload = {0};

    EPGE_DBG(("SetAndNotifySessionRetrievalInfo session_handle =%d "
                "status = %d, temp_start_index = %d, retrieved_count = %d",
                session_handle, status, temp_start_index, retrieved_count));
    if (retrieval_info != NULL)
    {
        /* Setting retrieval_info for future uses */
        retrieval_info->retrieval_status = status;
        retrieval_info->start_index = temp_start_index;
        retrieval_info->requested_count = retrieved_count;
        retrieval_info->info.success.retrieved_count = retrieved_count;

        /* Setting payload to notify */
        payload.search_operation = SEARCH_OPERATION_LIST_RETRIEVE;
        payload.data.pl_search_retrieve.session_handle = session_handle;
        payload.data.pl_search_retrieve.nb_elem = retrieval_info->info.success.retrieved_count;
        payload.data.pl_search_retrieve.status = GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS;
        payload.data.pl_search_retrieve.start_index = retrieval_info->start_index;

        if(OK != APISendSelfEvent(AP_EV_MISC_GLOBAL_SEARCH_EVENT, &payload,
                                      sizeof(AP_PL_GLOBALSEARCH_EVENT)))
        {
            ret_status = SYSTEM_STATUS_NOT_OK;
        }
        ret_status = GS_STATUS_OK;
    }
    EPGE_DBG(("SetAndNotifySessionRetrievalInfo returned, ret_status = %d", ret_status));
    return ret_status;
}

GS_STATUS ENGAPIGlobalSearchSendGridWindowRequest(
                _in_    GRID_SI_QUERY_REQUEST_FILTER    *request_filter,
                _out_   SI_QUERY_RESPONSE               *query_resp,
                _out_   ULONG                           *request_handle,
                _out_   USHORT                          *resp_status)
{
    GS_STATUS               ret_status = GS_STATUS_NOT_OK;
    SYSTEM_STATUS           int_status = DP_API_STATUS_NOT_OK;
    GS_SEARCH_SESSION_INFO  *session_info = NULL;
    DBO_SEARCH_REQ_SESSION  *request_session = NULL;
    BOOLEAN                 is_data_available = FALSE;
    USHORT                  no_of_events = 0U;

    EPGE_ENTRY_DBG(("ENGAPIGlobalSearchSendGridWindowRequest:"));

    session_info = GetFreeGlobalSearchSession();
    if(NULL != session_info)
    {
        request_session = &(session_info->req_session);

        ret_status = PrepareFiltersGridWindowRequest(session_info,
                                                     request_filter
                                                    );
        if(GS_STATUS_OK == ret_status)
        {
            PrepareSortCriteriaGridWindowRequest(session_info,
                                                 request_filter
                                                );

            /* making grid-request with OD */
            request_session->search_type = SEARCH_TYPE_GLOBALSEARCH;
            request_session->async_callback = GridWindowSearchNotifyClbk;
            request_session->caller_data = (void *)(session_info->session_handle);

            GRIDQUERY_GetCachedDBInfo(&session_info->dbe_db_handle,
                    &session_info->req_session.plugin_info[0].dbo_plugin_internal.insert_prep_stmt_handle,
                    &session_info->retrieval_stmt);
            session_info->req_session.plugin_info[0].dbo_plugin_internal.db_context = session_info->dbe_db_handle;

            /* gs_filter->od_request_mask will be set for the services need OD query */
            is_data_available = DBE_IsDataAvailableInCache(
                                    &session_info->req_session.filter.gs_filter, &no_of_events);
            EPGE_DBG(("is_data_available: %d od_service_mask: 0x%X",
                        is_data_available,
                        session_info->req_session.filter.gs_filter.od_request_mask));
            if (TRUE == is_data_available)
            {
                /* Data is available in cache. So no need to go for OD */
                session_info->req_session.search_status_info.status = DBO_SEARCH_STATUS_SUCCESS;

                session_info->req_session.plugin_info[0].dbo_plugin_internal.session_info =
                                    &session_info->req_session;
                session_info->req_session.plugin_info[0].dbo_plugin_internal.is_data_from_main_db = TRUE;

                GridWindowSearchNotifyClbk(&session_info->req_session,
                                        DBO_SEARCH_ASYNC_EVENT_SEARCH_STATUS);
                *resp_status = OK;
                int_status = DP_API_STATUS_OK;
            }
            else
            {
                *resp_status = STATUS_ASYNCHRONOUS;
                int_status = DBO_CreateSearchRequest(&(session_info->req_session));
            }

            if(DP_API_STATUS_OK == int_status)
            {
                *request_handle = session_info->session_handle;
                ret_status = GS_STATUS_OK;
                EPGE_DBG(("OD request initiated for grid window, handle = %d", *request_handle));
            }
            else
            {
                /* Free the session, allocated resources */
                FreeSearchFilterResource(session_info);
                memset(session_info, 0, sizeof(GS_SEARCH_SESSION_INFO));
                EPGE_ERROR_DBG(("Failed to initiate OD search request for grid window request"));
            }
        }
        else
        {
            /* Free the session, allocated resources */
            FreeSearchFilterResource(session_info);
            memset(session_info, 0, sizeof(GS_SEARCH_SESSION_INFO));
            EPGE_ERROR_DBG(("Failed to prepare search filters for grid window request"));
        }
    }
    else
    {
        ret_status = GS_STATUS_NUM_OF_SESSIONS_EXCEEDED;
        EPGE_ERROR_DBG(("GetFreeGlobalSearchSession returned failure"));
    }

    EPGE_EXIT_DBG(("ENGAPIGlobalSearchSendGridWindowRequest returned, status = 0x%X",
                   ret_status));
    return ret_status;
}

GS_STATUS ENGAPIGlobalSearchGetGridItemContentList(_in_ ULONG session_handle,
                                                   _in_ USHORT service_index,
                                                   _in_out_ DP_SEARCH_RESULT_ELEM *result_array,
                                                   _out_ USHORT *list_size)
{
    GS_STATUS status = GS_STATUS_NOT_OK;
    GS_SEARCH_SESSION_INFO  *session_info = NULL;

    EPGE_ENTRY_DBG(("ENGAPIGlobalSearchGetGridItemContentList"));
    EPGE_DBG(("ENGAPIGlobalSearchGetGridItemContentList : session_handle[%d]", session_handle));

    if ((session_handle == GSA_INVALID_HANDLE) || (result_array == NULL))
    {
        EPGE_DBG(("ENGAPIGlobalSearchGetGridItemContentList : ERROR "));
        return status;
    }

    session_info = GetGlobalSearchSessionUsingHandle(session_handle);
    if(NULL != session_info)
    {
        status = SearchResult_GetGridItemContentList(
                                    session_info,
                                    &(session_info->req_session.filter.gs_filter.locator[service_index]),
                                    result_array,
                                    list_size);
    }

    EPGE_DBG(("ENGAPIGlobalSearchGetGridItemContentList: status[%d] list_size[%d]",
        status, *list_size));
    EPGE_EXIT_DBG(("ENGAPIGlobalSearchGetGridItemContentList"));
    return status;
}

GS_STATUS ENGAPIGlobalSearchGetGridWindowEvents(
                                            ULONG               request_handle,
                                            GRID_WINDOW_RESP    *grid_resp
                                           )
{
    USHORT                  indx = 0U;
    GS_STATUS               ret_status = GS_STATUS_NOT_OK;
    GS_SEARCH_SESSION_INFO  *session_info = NULL;

    EPGE_ENTRY_DBG(("ENGAPIGlobalSearchGetGridWindowEvents"));

    for(indx = 0U; indx < GSA_MAX_SEARCH_SESSIONS; ++indx)
    {
        session_info = &(f_active_gs_session_list.session_info[indx]);

        if (request_handle == session_info->session_handle)
        {
            ret_status = SearchResult_PopulateGridWindowEventsFromDB(session_info, grid_resp);
            break;
        }
    }

    EPGE_EXIT_DBG(("ENGAPIGlobalSearchGetGridWindowEvents returned, status = 0x%X",
                    ret_status));
    return ret_status;
}

