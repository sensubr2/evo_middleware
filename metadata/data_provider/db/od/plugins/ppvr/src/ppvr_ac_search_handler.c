/*****************************************************************************
*  Copyright (c) 2010       : CISCO
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in CISCO without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name         : Evolution PVR Metadata
*  Task/Module Name     : PVR
*  File Name            : pvr_task.c
*  Author               :
*  Originated           :
*
*  Description          : PVR Interface
*
******************************************************************************/

/* Std includes */
#include "type.h"
#include "stdint.h"

/* System common headers */
#include "device.h"
#include "xtv1_037.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apirtc.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apisvm.h"
#include "apievent.h"
#include "apisienq.h"
#include "apigui.h"
#include "apidbm.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "api_cmm.h"
#include "api_ffs.h"
#include "apimodem.h"
#include "apidld.h"
#include "apixdbg.h"
#include "apicontext.h"
#include "api_srs.h"
#include "locator.h"
#include "service_common.h"
#include "gsa_api.h"
#include "appbase.h"
#include "diag_log.h"

/* Nvram*/
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

#include "gs_common.h"
#include "content_util.h"

/* AppEngine specific headers */
#include "dvbsim.h"
#include "dvbeim.h"
#include "purchase.h"
#include "xtveim.h"
#include "globalsearch.h"

#include "system_common.h"
#include "systemstring.h"
#include "systemitc_api.h"

#include "sqlite3.h"
#include "dp_api.h"
#include "dp_internal.h"
#include "db_client_api.h"
#include "dp_db_planner.h"
#include "dbo_plugin_if.h"
#include "dbo_search.h"
#include "dp_gssearch.h"
#include "dbo_pvr_db.h"
#include "dp_db_search.h"
#include "db_util.h"
#include "dbo_log.h"
#include "dbo_plugin_mgr.h"

#include "pvr_internal.h"
#include "pvr_db.h"
#include "pvrquery.h"
#include "pvrqueryutil.h"

/* PVR includes */
#include "pvr_internal.h"

#include "pvr_log.h"
#include "pvr_db.h"
#include "ppvr_search_handler.h"
#include "dbo_db_conn_pool.h"
#include "dp_xtvutil.h"
#include "ppvr_search_util.h"

#include "dp_db_autocomplete.h"

/* As of now, only the event name is queried from Planner DB
 * This define has to increased if number of properties from planner is
 * increases and shouldn't be more than 'BASIC_METADATA_INFO_FILTER_PROPS'
 */
#define AUTOCOMPLETE_METADATA_INFO_FILTER_PROPS        (1)

#define MAX_GROUP_ID_LENGTH                                        32U
#define MAX_GROUP_TITLE_STRING_LEN         EPGE_NV_MAX_EVENT_NAME_SIZE

#define IS_BIT_SET(a, b)        ((a & b) == b)

/* Structure for Planner content result element. */
typedef struct _DBO_AUTOCOMPLETE_PLANNER_RESULT_ELEM
{
    UBYTE       title[EPGE_NV_MAX_EVENT_NAME_SIZE + 1];
} DBO_AUTOCOMPLETE_PLANNER_RESULT_ELEM;

static SYSTEM_STATUS SetBasicMetadataInfo(BASIC_METADATA_INFO *basic_metadata_info,
    UBYTE *filter_str, DBO_SEARCH_FILTER *dbo_search_filter);

static SYSTEM_STATUS FillResultValues(DBO_SEARCH_PLUGIN_INTERNAL* plugin_internal,
    DBO_AUTOCOMPLETE_PLANNER_RESULT_ELEM* result_element);

static SYSTEM_STATUS RetrieveAndBindValues(DBO_SEARCH_PLUGIN_INTERNAL  *plugin_internal);

static void SetBasicMetadataPropValues(
    DBO_AUTOCOMPLETE_PLANNER_RESULT_ELEM *search_result_element,
    ULONG num_of_elements,
    DBP_CONTENT_RES_PROP_VALUE *ppvr_result_prop);

static void DeleteAutoCompleteRecords(DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info);

#ifdef ENABLE_LP64_SUPPORT
void PPVR_AC_StopSearch(void *handler_param);
		
void PPVR_AC_DestroySearch(void *handler_param);

void PPVR_AC_StartSearch(void *handler_param);
#endif


/******************************************************************************
 *  Function Name : PPVR_AC_StartSearchRequest
 *****************************************************************************/
 /*!
 *  \brief          Start search request.
 *
 *  \param          plugin_internal - DBO_SEARCH_PLUGIN_INTERNAL
 *
 *  \return         SYSTEM_STATUS.
 *                   API success/failure status.
 *
 *****************************************************************************/
static SYSTEM_STATUS PPVR_AC_StartSearchRequest(DBO_SEARCH_PLUGIN_INTERNAL *dbo_plugin_internal)
{
    SYSTEM_STATUS               status = DP_API_STATUS_NOT_OK;
    DBO_PPVR_SEARCH_INFO*   ppvr_search_info = &(dbo_plugin_internal->plugin.ppvr_search_info);
    DBO_SEARCH_REQ_SESSION*    session_info = (DBO_SEARCH_REQ_SESSION *)dbo_plugin_internal->session_info;

    PVR_DECLARE_FUNCTION("PPVR_StartSearchRequest");

    ppvr_search_info->filter_str = DP_Malloc(PVR_QUERY_SIZE);
    memset(ppvr_search_info->filter_str, 0, PVR_QUERY_SIZE);

    ppvr_search_info->basic_metadata_info.ppvr_result_prop = NULL;

    status = SetBasicMetadataInfo(&(ppvr_search_info->basic_metadata_info),
                                    ppvr_search_info->filter_str,&(session_info->filter));

    PVR_LOG_INFO1(("PPVR_StartSearchRequest. Final Filter string: %s status[0x%x]",
        ppvr_search_info->filter_str, status));

    return status;
}

static void SetBasicMetadataPropValues(DBO_AUTOCOMPLETE_PLANNER_RESULT_ELEM *search_result_element,
                                        ULONG num_of_elements,
                                        DBP_CONTENT_RES_PROP_VALUE *ppvr_result_prop)
{
    ULONG offset = 0;
    ULONG indx = 0;
    PVR_DECLARE_FUNCTION("SetBasicMetadataPropValues");
    PVR_LOG_INFO1(("num_of_elements[%lu]", num_of_elements));

    for (indx = 0; indx < num_of_elements; indx++)
    {

        DBP_UPDATE_CHAR_CONTENT_RES_PROP(ppvr_result_prop,
            &search_result_element[indx].title[0],
            EPGE_NV_MAX_EVENT_NAME_SIZE,
            offset);
    }
}

/******************************************************************************
 *  Function Name : SetBasicMetadataInfo
 *****************************************************************************/
 /*!
 *  \brief          Set metadata info to propery values.
 *
 *  \param          basic_metadata_info - BASIC_METADATA_INFO
 *                  filter_str  - Filter string
 *                  gs_filter - Global search filter
 *
 *  \return         SYSTEM_STATUS.
 *                   API success/failure status.
 *
 *****************************************************************************/
static SYSTEM_STATUS SetBasicMetadataInfo(BASIC_METADATA_INFO *basic_metadata_info,
    UBYTE *filter_str, DBO_SEARCH_FILTER *dbo_search_filter)
{
    ULONG   offset = 0;
    UBYTE   *sql_query = NULL;
    USHORT  query_length = 0;
    EMD_PLANNER_PROP    *pvr_prop_id = NULL;
    SYSTEM_STATUS       status = DP_API_STATUS_NOT_OK;

    PVR_DECLARE_FUNCTION("SetBasicMetadataInfo");
    PVR_LOG_FN_ENTRY();

    memset(&basic_metadata_info->pvr_prop_id[0], 0, BASIC_METADATA_INFO_FILTER_PROPS);
    /*
     * Setting of request properties.
     */
    pvr_prop_id = &basic_metadata_info->pvr_prop_id[0];
    DBP_UPDATE_PROP_ID(pvr_prop_id, EMD_PLANNER_PROP_TITLE, offset);

   /*
     * Initialize the request properties
     */
    basic_metadata_info->content_request.content_req_prop.num_props = offset;
    basic_metadata_info->content_request.content_req_prop.prop_id_list = (ULONG *)&basic_metadata_info->pvr_prop_id[0];

    /*
     * Initialize the filter properties
     */
    sql_query = filter_str;
    status = PVRSEARCH_UTIL_FormatSQLBasicMetadataCondition(dbo_search_filter,
                    SEARCH_TYPE_AUTOCOMPLETE, (sql_query + query_length));
    /*
     * Remove last WHERE if search required for ALL.
     */
    DPUTIL_RemoveLastStr((char *)sql_query, SQL_WHERE);

    basic_metadata_info->content_request.filter_str = sql_query;

    PVR_LOG_INFO1(("SetBasicMetadataInfo: sql_query[%s]", sql_query));
    PVR_LOG_FN_EXIT(status);
    return status;
}

void PPVR_AC_StopSearch(void *handler_param)
{
    DBO_SEARCH_STOP_STATUS              stop_status = DBO_SEARCH_STOP_STATUS_UNDEF;
    DBO_SEARCH_PLUGIN_INFO              *plugin_info = NULL;
    DBO_SEARCH_PLUGIN_INTERNAL          *plugin_int_info = NULL;
    DBO_PLUGIN_PL_STOP_AUTOCOMPLETE_REQ *payload = handler_param;

    PVR_DECLARE_FUNCTION(__FUNCTION__);
    PVR_LOG_FN_ENTRY();

    if(NULL != payload)
    {
        plugin_info = payload->plugin_info;
        plugin_int_info = &(plugin_info->dbo_plugin_internal);

        if(DBO_SEARCH_STATUS_IN_PROGRESS == plugin_int_info->search_status)
        {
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

    PVR_LOG_FN_EXIT(0);
    return;

}

void PPVR_AC_DestroySearch(void *handler_param)
{
    DBO_SEARCH_PLUGIN_INTERNAL          *plugin_int_info = NULL;
    DBO_PLUGIN_PL_DESTROY_SEARCH_REQ    *payload = handler_param;

    PVR_DECLARE_FUNCTION("PPVR_AC_DestroySearch");
    PVR_LOG_FN_ENTRY();

    if(NULL != payload)
    {
        plugin_int_info = &(payload->plugin_info->dbo_plugin_internal);

        plugin_int_info->search_status = DBO_SEARCH_STATUS_LAST;
        plugin_int_info->retrieval_status = DBO_SEARCH_RETRIEVAL_STATUS_UNDEF;
        plugin_int_info->destroy_status = DBO_SEARCH_DESTROY_STATUS_SUCCESS;

        DBO_SearchPluginAsyncNotifyCallback(DBO_SEARCH_PLUGIN_ASYNC_EVENT_DESTROY_STATUS,
                                        payload->plugin_info);
    }

    PVR_LOG_FN_EXIT(DP_API_STATUS_OK);
    return;

}

/******************************************************************************
 *  Function Name : RetrieveAndBindValues
 *****************************************************************************/
 /*!
 *  \brief          Retrieve results and bind values.
 *
 *  \param          plugin_internal - DBO_SEARCH_PLUGIN_INTERNAL.
 *
 *  \return         SYSTEM_STATUS.
 *                   API success/failure status.
 *
 *****************************************************************************/
static SYSTEM_STATUS RetrieveAndBindValues(DBO_SEARCH_PLUGIN_INTERNAL  *plugin_internal)
{
    ULONG                   num_of_elements = 0;
    DBO_AUTOCOMPLETE_PLANNER_RESULT_ELEM   *result_element = NULL;
    ULONG                   query_length = 0;
    UBYTE                   *filter_str = NULL;
    BASIC_METADATA_INFO     *basic_metadata_info = NULL;
    SYSTEM_STATUS           status = DP_API_STATUS_NOT_OK;
    ULONG                   temp_query_length  = 0U;

    DBO_SEARCH_REQ_SESSION  *session_info = plugin_internal->session_info;

    PVR_DECLARE_FUNCTION("RetrieveAndBindValues");
    PVR_LOG_FN_ENTRY();

    do
    {
        basic_metadata_info = &(plugin_internal->plugin.ppvr_search_info.basic_metadata_info);

        num_of_elements = session_info->filter.as_filter.ac_filter.max_no_results;

        /*
         * Try to reuse ppvr_result_prop, if same number of element
         * requested.
         */
        if (NULL != basic_metadata_info->ppvr_result_prop)
        {
            if (num_of_elements != basic_metadata_info->num_of_elements)
            {
                DP_Free(basic_metadata_info->ppvr_result_prop);
                basic_metadata_info->ppvr_result_prop = NULL;
            }
        }

        /*
         * Allocate memory resuource, break if it fails.
         *
         */
        if (NULL == basic_metadata_info->ppvr_result_prop)
        {
            basic_metadata_info->ppvr_result_prop =
                    DP_Malloc((sizeof (DBP_CONTENT_RES_PROP_VALUE) * AUTOCOMPLETE_METADATA_INFO_FILTER_PROPS * num_of_elements));
            if(NULL == basic_metadata_info->ppvr_result_prop)
            {
                PVR_LOG_FATAL(("memory allocation failed(ppvr_result_prop)"));
                break;
            }
        }
        memset(&basic_metadata_info->ppvr_result_prop[0], 0,
                                    (AUTOCOMPLETE_METADATA_INFO_FILTER_PROPS * num_of_elements));

        /* This stores the the last page-retrieval count */
        basic_metadata_info->num_of_elements = num_of_elements;
        basic_metadata_info->content_request.num_of_req_results = num_of_elements;

        result_element = DP_Malloc(sizeof(DBO_AUTOCOMPLETE_PLANNER_RESULT_ELEM) * num_of_elements);
        if(NULL == result_element)
        {
            PVR_LOG_FATAL(("memory allocation failed(result_element)"));
            break;
        }
        memset(result_element,0,sizeof(DBO_AUTOCOMPLETE_PLANNER_RESULT_ELEM) * num_of_elements);

        /* Set memory for requested properties in CONTENT_RESULT_ELEM structure using
         * the RESULT structure allocated previously */
        /* Set all required properties */
        SetBasicMetadataPropValues(result_element, num_of_elements, &basic_metadata_info->ppvr_result_prop[0]);

        basic_metadata_info->content_result.content_res_props = &basic_metadata_info->ppvr_result_prop[0];

        /*
         * Update query string with start and end limits and sort criteria
         */
        filter_str = plugin_internal->plugin.ppvr_search_info.filter_str;

        query_length =  strlen((const char*)filter_str);

        temp_query_length  = query_length;

        PVRSEARCH_UTIL_AppendSortCriteria(plugin_internal, &temp_query_length, filter_str);

        sprintf((char *)(filter_str + temp_query_length), " LIMIT %lu OFFSET %lu",
                                    num_of_elements, plugin_internal->start_index);

        PVR_LOG_INFO1(("DBP_GetContent called with limit=%lu offset=%lu",
            num_of_elements, plugin_internal->start_index));

        /*
         * Retrieve results from PVR_TABLE.
         */
        status = DBP_GetContent(&basic_metadata_info->content_request,
                                    &basic_metadata_info->content_result);

        /* Clear LIMIT and OFFSET - for next retrieval attempt */
        filter_str[query_length] = '\0';


        /*
         * Bind values in to dbo global search statement and execute.
         */
        if((DP_API_STATUS_OK == status) && (basic_metadata_info->content_result.num_of_results_filled != 0))
        {
            status = FillResultValues(plugin_internal,result_element);
        }

        PVR_LOG_INFO1(("DBP_GetContent returns %0x results_filled=%lu",
            status, basic_metadata_info->content_result.num_of_results_filled));

        plugin_internal->retrieved_count = basic_metadata_info->content_result.num_of_results_filled;

        if (result_element)
        {
            DP_Free(result_element);
        }

    } while (FALSE);

    PVR_LOG_FN_EXIT(status);
    return status;
}

void PPVR_AC_StartSearch(void *handler_param)
{
    SYSTEM_STATUS                   status = DP_API_STATUS_NOT_OK;
    DBO_SEARCH_PLUGIN_INFO          *plugin_info = NULL;
    DBO_SEARCH_PLUGIN_INTERNAL      *plugin_internal = NULL;
    ULONG                           result_count =0;
    DBO_SEARCH_REQ_SESSION          *session_info = NULL;
    DBO_PPVR_SEARCH_INFO        *ppvr_search_info = NULL;
    DBO_PLUGIN_PL_CREATE_SEARCH_REQ *payload = handler_param;
    DBP_CONTENT_REQUEST_RESULT      req_res = INITIALIZE_DBP_CONTENT_REQUEST_RESULT;
    DBP_CONTENT_REQUEST             request = INITIALIZE_DBP_CONTENT_REQUEST;
    DBP_CONTENT_RESULT              result = INITIALIZE_DBP_CONTENT_RESULT;

    PVR_DECLARE_FUNCTION("PPVR_AC_StartSearch");
    PVR_LOG_FN_ENTRY();

    plugin_info = payload->plugin_info;
    plugin_internal = &(plugin_info->dbo_plugin_internal);
    session_info = plugin_info->dbo_plugin_internal.session_info;
    ppvr_search_info = &(plugin_internal->plugin.ppvr_search_info);

   /*
     * Reset the DB & Prepare Statement Handle
     */
    do
    {
    
        /*
         * Notified once after the process completion.
         * If message IN_PROGRESS followed by COMPLETED notified will overrides
         * 'plugin_internal->search_status' with last status. Since its sync call
         * and runs in higher priority than DBO mgr, first notification always get overridden.
         *
         * As same variable is refered in plugin mgr, so status is updated to maintain sync.
         */
        plugin_internal->search_status  = DBO_SEARCH_STATUS_IN_PROGRESS;

        if(DP_API_STATUS_OK != PPVR_AC_StartSearchRequest(plugin_internal))
        {
            PVR_LOG_ERROR(("pvr start search failed "));
            break;
        }

        req_res.request = &request;
        req_res.result = &result;
        req_res.request->filter_str = ppvr_search_info->filter_str;

        status = DBP_GetContentCountEx(&req_res);

        result_count = req_res.result->total_available_results;
    }while(FALSE);

    DeleteAutoCompleteRecords(plugin_internal);
    /*
         * Update search status in plugin info.
         */
     if(DP_API_STATUS_OK == status)
    {
        RetrieveAndBindValues(plugin_internal);
        plugin_internal->search_status  = DBO_SEARCH_STATUS_SUCCESS;
        plugin_internal->total_available_results = result_count;
        ppvr_search_info->num_of_search_results = result_count;

        session_info->search_status_info.status = DBO_SEARCH_STATUS_SUCCESS;
        session_info->search_status_info.info.success.total_num_results = result_count;
    }
    else
    {
        plugin_internal->search_status  = DBO_SEARCH_STATUS_FAILED;
        session_info->search_status_info.status = DBO_SEARCH_STATUS_FAILED;
    }

    PVR_LOG_INFO1(("PPVR_AC_StartSearch send event count[%lu] search status[%d]",
        result_count,plugin_internal->search_status));

    /*
     * Send search status to DBO Manager.
     */
    DBO_SearchPluginAsyncNotifyCallback(DBO_SEARCH_PLUGIN_ASYNC_EVENT_SEARCH_STATUS,
                                                                            plugin_info);
    PVR_LOG_FN_EXIT(status);
}

/******************************************************************************
 *  Function Name : FillResultValues
 *****************************************************************************/
 /*!
 *  \brief          Bind values into global search table.
 *
 *  \param          plugin_internal - DBO_SEARCH_PLUGIN_INTERNAL.
 *                  result_element - Array result elements.
 *                  event_ref - Array event reference.
 *
 *  \return         SYSTEM_STATUS.
 *                   API success/failure status.
 *
 *****************************************************************************/
static SYSTEM_STATUS FillResultValues(
                        DBO_SEARCH_PLUGIN_INTERNAL* plugin_internal,
                        DBO_AUTOCOMPLETE_PLANNER_RESULT_ELEM* result_element)
{
    ULONG                   count = 0;
    ULONG                   bindCount = 0;
    ULONG                   res_index = 0;
    DBO_PVR_DB_BIND         binds[DP_DB_AUTOCOMPLETE_INSERT_BIND_LAST -1]={{0}};
    SYSTEM_STATUS           status = DP_API_STATUS_NOT_OK;
    BASIC_METADATA_INFO     *basic_metadata_info = &(plugin_internal->plugin.ppvr_search_info.basic_metadata_info);
    DBO_SEARCH_REQ_SESSION          *session_info = NULL;
    sqlite3 *db_context = NULL;
    sqlite3_stmt *insert_prep_stmt_hndl = NULL;

    PVR_DECLARE_FUNCTION("FillResultValues ");
    PVR_LOG_FN_ENTRY();
    PVR_LOG_INFO1(("result avail[%lu]",basic_metadata_info->content_result.num_of_results_filled));

    session_info = plugin_internal->session_info;

    status = DBO_CONNMGR_GetWritePrepStmt(session_info->db_connmgr_hndl,
                                          DBO_CONNMGR_DB_CLIENT_PPVR_PLUGIN,
                                          DBO_CONNMGR_STMT_TYPE_INSERT_SUGGESTIONS,
                                          &db_context,
                                          &insert_prep_stmt_hndl
                                         );
    while((count < basic_metadata_info->content_result.num_of_results_filled) &&
          (DP_API_STATUS_OK == status))
    {
        res_index = count;

        memset(binds,0,DP_DB_AUTOCOMPLETE_INSERT_BIND_LAST-1);

        /*
               * Prepare column values to bind.
               */
        for(bindCount = 0;bindCount < DP_DB_AUTOCOMPLETE_INSERT_BIND_LAST - 1; bindCount++)
        {
            switch((bindCount+1))
            {
                case DP_DB_AUTOCOMPLETE_INSERT_BIND_ROW_INDX:
                    binds[bindCount].type           = DBO_PVR_DB_BIND_TYPE_INTEGER;
                    binds[bindCount].bind_value     = DP_DB_AUTOCOMPLETE_INSERT_BIND_ROW_INDX;
                    binds[bindCount].value.integer  =
                        DB_SEARCH_ROW_INDEX(DBO_PLUGIN_TYPE_PPVR, (plugin_internal->start_index + count));
                    break;

                case DP_DB_AUTOCOMPLETE_INSERT_BIND_CONTENT_TYPE:
                    binds[bindCount].type            = DBO_PVR_DB_BIND_TYPE_INTEGER;
                    binds[bindCount].bind_value      = DP_DB_AUTOCOMPLETE_INSERT_BIND_CONTENT_TYPE;
                    binds[bindCount].value.integer   = DBO_CONTENT_TYPE_PVR_LOCAL;
                    break;

                case DP_DB_AUTOCOMPLETE_INSERT_BIND_RESULT_STRING:
                    binds[bindCount].type           = DBO_PVR_DB_BIND_TYPE_STRING;
                    binds[bindCount].bind_value     = DP_DB_AUTOCOMPLETE_INSERT_BIND_RESULT_STRING;
                    binds[bindCount].value.string   = (const char *)result_element[res_index].title;
                    APIStrLen(result_element[res_index].title,(USHORT*)&binds[bindCount].length);
                    break;

                default:
                   PVR_LOG_INFO1(("FillResultValues Not supported bindCount[%lu] ",bindCount));
                    break;
            }

        } // End of for(bindCount)


        DP_SQLITE3_RESET(insert_prep_stmt_hndl);
        DP_SQLITE3_CLEAR_BINDINGS(insert_prep_stmt_hndl);

        /*
         * Bind Column values.
         */
        status = DBO_PVR_DB_BindValues((DP_DBContext*)db_context,
                                                 (DP_PrepStmt*)insert_prep_stmt_hndl,
                                                 (int)bindCount-1,
                                                 (DBO_PVR_DB_BIND *)&binds);
        if(DP_API_STATUS_OK == status)
        {
            /*
             * Execute statement.
             */
            if( DP_API_STATUS_OK != DBO_PVR_DB_ExecPrepStmt(NULL, NULL,
                                                                (DP_PrepStmt *)insert_prep_stmt_hndl,NULL))
            {
                PVR_LOG_ERROR(("DBO_PVR_DB_ExecPrepStmt failed !!!"));
                status = DP_API_STATUS_NOT_OK;
            }
            PVR_LOG_INFO1(("FillResultValues DBO_PVR_DB_ExecPrepStmt success"));
        }
        ++count;
    } // End of for(count)

    if(NULL != insert_prep_stmt_hndl)
    {
        DBO_CONNMGR_ReleaseWritePrepStmt(session_info->db_connmgr_hndl, insert_prep_stmt_hndl);
        insert_prep_stmt_hndl = NULL;
        db_context = NULL;
    }

    PVR_LOG_FN_EXIT(status);
    return status;
}

/**
 * Function implementations
 */
static void DeleteAutoCompleteRecords(
                                DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info
                               )
{
    int                     sqlite_status = SQLITE_ERROR;
    sqlite3                 *db_context = NULL;
    sqlite3_stmt            *delete_stmt = NULL;
    SYSTEM_STATUS           int_status = DP_API_STATUS_NOT_OK;
    DBO_SEARCH_REQ_SESSION  *session_info = NULL;

    PVR_DECLARE_FUNCTION(__FUNCTION__);
    PVR_LOG_FN_ENTRY();

    session_info = plugin_int_info->session_info;

    DBO_DeletePluginAutoCompleteRecords(session_info->db_connmgr_hndl,
                            DBO_PLUGIN_TYPE_PPVR,
                            DB_SEARCH_ROW_INDEX(DBO_PLUGIN_TYPE_PPVR, 0),
                            DB_SEARCH_ROW_INDEX(DBO_PLUGIN_TYPE_PPVR, PLUGIN_MAX_RESULTS));

    /* TODO:: Have to common fn for delete the strings from Next char tabel*/
    int_status = DBO_CONNMGR_GetWritePrepStmt(session_info->db_connmgr_hndl,
                                               DBO_CONNMGR_DB_CLIENT_PPVR_PLUGIN,
                                               DBO_CONNMGR_STMT_TYPE_DELETE_NEXTCHARS,
                                               &db_context,
                                               &delete_stmt
                                              );
     if(DP_API_STATUS_OK == int_status)
     {
         sqlite_status = sqlite3_step(delete_stmt);
         if((SQLITE_OK != sqlite_status) && (SQLITE_DONE != sqlite_status))
         {
             PVR_LOG_ERROR(("sqlite3_step failed, status = %u, err_msg = %s",
                                 sqlite_status, (char *)sqlite3_errmsg(db_context)));
         }

         DBO_CONNMGR_ReleaseWritePrepStmt(session_info->db_connmgr_hndl, delete_stmt);
         delete_stmt = NULL;
     }
     else
     {
         PVR_LOG_ERROR(("DBO_CONNMGR_GetWritePrepStmt failed, connmgr_hndl = 0x%X",
                             session_info->db_connmgr_hndl));
     }

    PVR_LOG_FN_EXIT(0);
    return;
}

