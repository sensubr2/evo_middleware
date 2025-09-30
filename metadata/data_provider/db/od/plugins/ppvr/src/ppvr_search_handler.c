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
#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT
#include "xsignup.h"
#endif /* FEATURE_SERIES_TRANSCODE_SUPPORT */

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

/* Nvram*/
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* AppEngine specific headers */
#include "appbase.h"
#include "dvbsim.h"
#include "dvbeim.h"
#include "purchase.h"

#include "amsdata.h"
#include "dvbsim.h"
#include "dvbeim.h"
#include "purchase.h"
#include "corestubs.h"
#include "istorage.h"
#include "favourites.h"
#include "onsim.h"
#include "xtvsim.h"
#include "xtveim.h"
#include "xtvcontrol.h"
#include "xtvsignup.h"
#include "xtvseries.h"
#include "system.h"
#include "profile.h"
#include "streamstate.h"
#include "remotebook.h"
#include "parental.h"
#include "videoguard.h"
#include "remoteaction.h"
#include "remotesrsaction.h"
#include "appeng_mutex.h"
#include "applog.h"
#include "gs_common.h"


/* Navigator */
#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "naviapi.h"

/* Girgit */
#include "gimtypes.h"

#include "transportstream.h"
#include "istorage.h"
#include "xtvsim.h"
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
#include "globalsearch.h"

#include "content_util.h"

#include "system_common.h"
#include "systemstring.h"
#include "systemutil_dlist.h"
#include "systemutil_thread.h"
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
#include "dbo_cfg.h"

#include "pvr_internal.h"
#include "pvr_db.h"
#include "pvrquery.h"
#include "pvrqueryutil.h"

/* PVR includes */
#include "pvr_internal.h"

#include "pvr_cfg.h"
#include "pvr_log.h"
#include "ppvr_if.h"
#include "pvr_db.h"
#include "signup_db.h"
#include "ppvr_search_handler.h"
#include "dbo_db_conn_pool.h"
#include "dp_xtvutil.h"
#include "dp_db_util.h"
#include "signup_util.h"
#include "ppvr_search_util.h"

static ULONG FormatPPVRQuerySelectProperties(
                                    _in_ ULONG db_type,
                                    _in_ DBP_CONTENT_REQ_PROP *select_props,
                                    _out_ UBYTE **sql_query);

#define PVR_SEARCH_QUERY_SIZE   512U
#define DISPLAY_ORDER_START                                         4U
#define MAX_GROUP_ID_LENGTH                                        32U
#define MAX_GROUP_TITLE_STRING_LEN         EPGE_NV_MAX_EVENT_NAME_SIZE
#define MATCH_JUMP_LOCATOR_LIMIT                                   50U

#define IS_BIT_SET(a, b)        ((a & b) == b)

/* Priority values(Ascending order) of Download list sort type */
typedef enum _ppvr_download_list_sort_priority_
{
    PPVR_DOWNLOAD_LIST_SORT_PRIORITY_ACTIVE,
    PPVR_DOWNLOAD_LIST_SORT_PRIORITY_QUEUED,
    PPVR_DOWNLOAD_LIST_SORT_PRIORITY_SUSPENDED,
    PPVR_DOWNLOAD_LIST_SORT_PRIORITY_DEFAULT
} PPVR_DOWNLOAD_LIST_SORT_PRIORITY;

/* Structure for Planner content result element. */
typedef struct _DP_TEMP_PLANNER_RESULT_ELEM
{
    SERVICE_REF channel_locator;
    LOCATOR     parent_locator;
    LOCATOR     locator;
    UBYTE       title[EPGE_NV_MAX_EVENT_NAME_SIZE + 1];
    UBYTE       thumbnail_url[EPGE_MAX_THUMBNAIL_URL_LEN];
    UBYTE       channel_name[DP_MAX_CHANNEL_NAME_LEN];
    UBYTE       epg_info_bits[GSA_MAX_EPG_INFO_BITS];
    UBYTE       group_id[MAX_GROUP_ID_LENGTH];
    UBYTE       group_title[MAX_GROUP_TITLE_STRING_LEN];
    UBYTE       *parent_group_id;
    ULONG       result_attrib;
    ULONG       series_id;
    ULONG       season_num;
    ULONG       nb_members;
    ULONG       year_of_release;
    ULONG       recorded_duration; /*this is duration of last recorded episode*/
    ULONG       channel_number;
    ULONG       exhibition_time;
    ULONG       group_type;
    ULONG       group_hash_key;
    ULONG       lock_status;
    ULONG       recorded_time;
    ULONG       duration;
    ULONG       disk_estimated_size;
    ULONG       sch_start_time;
    ULONG       sch_duration;
    ULONG       expiration_date_time;
    ULONG       booking_priority;
    ULONG       booking_time;
    XSTREAM_DEFINITION_TYPE         event_resolution_type;
    XTV_BOOKING_TYPE                booking_type;
    GSA_SERVICE_TYPE                service_type;
    GSA_CONTENT_CLASSIFICATION_TYPE content_classification_type;
    GSA_DVR_CONTENT_STATUS          content_status;
    GSA_DVR_REMINDER_STATUS         remind_status;
    XTV_EVENT_RECORD_STATUS         record_status;
    GSA_PDL_DOWNLOAD_STATUS         download_status;
    XRECORD_BOOKING_STATUS          record_booking_status;
    XEVENT_STATUS                   xtv_event_status;
    ULONG          record_reason_code;
    ULONG          result_justification;
    ULONG          suspended_reason_code;
    ULONG          price;
    ULONG          star_rating;
    ULONG          rank;
    ULONG          group_count; /*added to maintain the group series count*/
    ULONG          signup_id;
    ULONG          ofr_typ;
    ULONG          main_genre;
    ULONG          sub_genre;
    ULONG          content_bits;
    ULONG          parental_rating;
    ULONG          info_bit_length;
    BOOLEAN        is_viewed;
    BOOLEAN        is_resident;
    BOOLEAN        is_download_event;
    BOOLEAN        is_manual_record;
    BOOLEAN        is_auto_tune;
    BOOLEAN        is_failed;
} DP_PLANNER_RESULT_ELEM;

/* Modifying this list of properties has impact on SQLite Cache usage.
   One record with these 5 properties requires about 300 Bytes. Assumming
   1000 Records, SQLite cache for Group Query has been set as 300KB (EMD_COLLAPSE_QUERY_SQLITE_MEMORY) */
typedef struct _DP_TEMP_GROUP_QUERY_RES_ELEM_
{
    ULONG       program_id;
    ULONG       group_count;
    ULONG       booking_time;
    ULONG       sch_start_time;
    UBYTE       title[EPGE_NV_MAX_EVENT_NAME_SIZE + 1];
}DP_GROUP_QUERY_RES_ELEM;

/* add this array to handle virtual properties*/
PPVR_VIRTUAL_PROPERTY_SCHEMA_PROP g_ppvr_virtual_property_schema_prop[] = {
    {VIR_PLANNER_PROP_GRP_COUNT_INDEX, "GpCnt", EMD_PLANNER_PROP_VIRTUAL_GRP_COUNT },        /*EMD_PLANNER_PROP_VIRTUAL_GRP_COUNT*/
    {VIR_PLANNER_PROP_TITLE_INDEX, GBSEARCH_PLANNER_TITLE, EMD_PLANNER_PROP_VIRTUAL_TITLE }         /*EMD_PLANNER_PROP_VIRTUAL_TITLE*/
};

/*Structure for listing planner db fields which needs to be matched for jump locator functionalities*/
typedef struct match_props{
    ULONG prog_id;
    ULONG series_id;
    ULONG gp_hash_key;
}MATCH_PROPS;

static SYSTEM_STATUS PPVR_RetrieveAndBindValues(DBO_SEARCH_PLUGIN_INTERNAL  *plugin_internal);

static SYSTEM_STATUS PVR_FillResultValues(DBO_SEARCH_PLUGIN_INTERNAL  *plugin_internal,
                                          DP_PLANNER_RESULT_ELEM   *result_element,
                                          DVB_EVENT_REF *event_ref,
                                          DP_GROUP_QUERY_RES_ELEM *pGrp_sorted_set);

static void PVR_PrintResultInfo(DP_PLANNER_RESULT_ELEM *result);

static SYSTEM_STATUS PPVR_StartSearchRequest(DBO_SEARCH_PLUGIN_INTERNAL *dbo_plugin_internal);
static SYSTEM_STATUS PVR_SetBasicMetadataInfo(DBO_PPVR_SEARCH_INFO* ppvr_search_info,
    DBO_SEARCH_FILTER *dbo_search_filter);

static void PVR_SetBasicMetadataPropValues(DP_PLANNER_RESULT_ELEM *search_result_element,
                                        ULONG num_of_elements,
                                        DVB_EVENT_REF *event_ref,
                                        DBP_CONTENT_RES_PROP_VALUE *ppvr_result_prop);

static void PutEventResolutionToResultAttributes(_in_ XSTREAM_DEFINITION_TYPE event_resolution_type,
    _out_ ULONG *result_attrib);

static XULONG GetXTVEventStatus(DP_PLANNER_RESULT_ELEM *result);

static PPVR_RECORD_STATUS GetXTVEventRecordStatusFromParams( _in_ XCONTENT_STATUS content_status,
                                                                    _in_ XRECORD_BOOKING_STATUS  xrecord_booking_status,
                                                                    _in_ XBOOL                   is_failed);

static SYSTEM_STATUS PVR_SetGroupAndExpansionFilter (_in_ DBO_SEARCH_FILTER *p_dbo_filter,
                                                     _in_out_ DBO_PPVR_SEARCH_INFO *p_search_info);

static SYSTEM_STATUS PPVR_RetrieveResultPrepareSqlStmt(
    DBO_PPVR_SEARCH_INFO*       ppvr_search_info, GSA_SORT_CRITERIA_LIST *sort_criteria);

static int SetGroupingClause (UBYTE *sql_string, UBYTE *ungrouped_filter, GSA_GROUP_TYPE_FLAG group_type,
    GSA_SORT_CRITERIA_LIST *sort_criteria, ULONG groups_set);

static int SetUnGroupingClause (UBYTE *sql_string, UBYTE *ungrouped_filter, GSA_GROUP_TYPE_FLAG group_filter_set);

static SYSTEM_STATUS PPVR_PopulateGroupTitleName (DP_PLANNER_RESULT_ELEM *result_element);

static SYSTEM_STATUS PPVR_SetGroupProperty (   DBO_PPVR_SEARCH_INFO *ppvr_search_info,
    DP_PLANNER_RESULT_ELEM *     result_element);

static SYSTEM_STATUS PopulateGroupLockStatus (UBYTE    *temp_query,
    DBO_PPVR_SEARCH_INFO *ppvr_search_info, DP_PLANNER_RESULT_ELEM *     result_element);

static void MatchJumpLocator(DBO_SEARCH_PLUGIN_INFO *plugin_info, ULONG result_count, ULONG *match_index);

static void PVR_SetPropListForGroupQuery (DBO_PPVR_SEARCH_INFO *ppvr_search_info);

static void PVR_SetGroupQueryPropValues(DP_GROUP_QUERY_RES_ELEM *search_result_element,
                                        ULONG num_of_elements,
                                        DBP_CONTENT_RES_PROP_VALUE *ppvr_result_prop);

static void DeleteInsertedResults(DBO_SEARCH_REQ_SESSION    *session_info);

static BOOLEAN isGroupContentQuery (GLOBAL_SEARCH_FILTER   *gs_filter);

static GSA_SORT_ORDER GetSortOrderTypeForCollapsing(GSA_SORT_CRITERIA_LIST *sort_criteria);

/******************************************************************************
 *  Function Name : PPVR_StartSearch
 *****************************************************************************/
 /*!
 * @Brief          PVR Search handler. Search local PVR assets.
 *
 * @Params:        handler_param - DBO_PLUGIN_PL_CREATE_SEARCH_REQ.
 *
 * @return:        void
 *                 Post events for any success/failures.
 *
 *****************************************************************************/
void PPVR_StartSearch(void *handler_param)
{
    SYSTEM_STATUS                   status = DP_API_STATUS_NOT_OK;
    DBO_SEARCH_PLUGIN_INFO          *plugin_info = NULL;
    DBO_SEARCH_PLUGIN_INTERNAL      *plugin_internal = NULL;
    ULONG                           result_count =0;
    DBO_SEARCH_REQ_SESSION          *session_info = NULL;
    DBO_PPVR_SEARCH_INFO        *ppvr_search_info = NULL;
    DBO_PLUGIN_PL_CREATE_SEARCH_REQ *payload = handler_param;
    ULONG                           match_index = 0;
    ULONG                           mask_high = 0;
    ULONG                           mask_low = 0;
    DBP_CONTENT_REQUEST_RESULT      req_res = INITIALIZE_DBP_CONTENT_REQUEST_RESULT;
    DBP_CONTENT_REQUEST             request = INITIALIZE_DBP_CONTENT_REQUEST;
    DBP_CONTENT_RESULT              result = INITIALIZE_DBP_CONTENT_RESULT;

    PVR_DECLARE_FUNCTION("PPVR_StartSearch");
    PVR_LOG_FN_ENTRY();

    plugin_info = payload->plugin_info;
    plugin_internal = &(plugin_info->dbo_plugin_internal);
    session_info = plugin_info->dbo_plugin_internal.session_info;
    ppvr_search_info = &(plugin_internal->plugin.ppvr_search_info);

    mask_high = session_info->filter.gs_filter.filter_mask_hi;
    mask_low = session_info->filter.gs_filter.filter_mask_lo;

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
        plugin_internal->search_status = DBO_SEARCH_STATUS_IN_PROGRESS;

        if(DP_API_STATUS_OK != PPVR_StartSearchRequest(plugin_internal))
        {
            PVR_LOG_ERROR(("pvr start search failed "));
            break;
        }

        req_res.request = &request;
        req_res.result = &result;
        req_res.request->filter_str = ppvr_search_info->filter_str;

        status = DBP_GetContentCountEx(&req_res);

        result_count = req_res.result->total_available_results;

        if ((FILTER_MASK(mask_high,mask_low) & FILTER_MASK_JUMP_LOCATOR)== FILTER_MASK_JUMP_LOCATOR)
        {
            /*Match the jump locator and get the index if the locator is found*/
            MatchJumpLocator(plugin_info, result_count, &match_index);

            /*Update the index value to fetch the result from spacific postion at retrival time*/
            plugin_internal->jump_index = match_index;
        }

    }while(FALSE);

    /*
     * Update search status in plugin info.
     */
     if(DP_API_STATUS_OK == status)
    {
        plugin_internal->search_status  = DBO_SEARCH_STATUS_SUCCESS;
        plugin_internal->total_available_results = result_count;

        session_info->search_status_info.status = DBO_SEARCH_STATUS_SUCCESS;
        session_info->search_status_info.info.success.total_num_results = result_count;
    }
    else
    {
        plugin_internal->search_status  = DBO_SEARCH_STATUS_FAILED;
        session_info->search_status_info.status = DBO_SEARCH_STATUS_FAILED;
    }

    PVR_LOG_INFO1(("PPVR_StartSearch send event count[%lu] search status[%d]",result_count
                                                            ,plugin_internal->search_status));

    /*
     * Send search status to DBO Manager.
     */
    DBO_SearchPluginAsyncNotifyCallback(DBO_SEARCH_PLUGIN_ASYNC_EVENT_SEARCH_STATUS,
                                                                            plugin_info);
    PVR_LOG_FN_EXIT(status);
}


/******************************************************************************
 *  Function Name : PPVR_RetrieveResults
 *****************************************************************************/
 /*!
 *  \brief          Retrieve results handler. Retrieve PVR assets.
 *
 *  \param          handler_param - DBO_PLUGIN_PL_PERFORM_SEARCH_REQ.
 *
 *  \return         void.
 *                  Post events for any success/failures.
 *
 *****************************************************************************/
void PPVR_RetrieveResults(void *handler_param)
{
    SYSTEM_STATUS                       pvr_status = DP_API_STATUS_OK;
    DBO_SEARCH_PLUGIN_INFO              *plugin_info = NULL;
    DBO_SEARCH_PLUGIN_INTERNAL          *plugin_internal = NULL;
    DBO_PPVR_SEARCH_INFO                 *ppvr_search_info = NULL;
    DBO_SEARCH_REQ_SESSION              *session_info = NULL;
    DBO_PLUGIN_PL_PERFORM_SEARCH_REQ    *payload = handler_param;

    PVR_DECLARE_FUNCTION("PPVR_RetrieveResults");
    PVR_LOG_FN_ENTRY();

    plugin_info = payload->plugin_info;
    plugin_internal = &(plugin_info->dbo_plugin_internal);
    ppvr_search_info = &(plugin_internal->plugin.ppvr_search_info);
    session_info = plugin_info->dbo_plugin_internal.session_info;

    DeleteInsertedResults(session_info);

    /*
     * If available results < requested results, update requested results
     * with available results.
     */
    if(ppvr_search_info->num_of_search_results < plugin_internal->nb_elem)
    {
        ppvr_search_info->num_of_request_result = ppvr_search_info->num_of_search_results;
    }
    else
    {
        ppvr_search_info->num_of_request_result = plugin_internal->nb_elem;
    }

    pvr_status = PPVR_RetrieveAndBindValues(plugin_internal);
    ppvr_search_info->num_of_objects_written = plugin_internal->retrieved_count;
    plugin_internal->retrieval_status = (DP_API_STATUS_OK == pvr_status) ? \
                                            DBO_SEARCH_RETRIEVAL_STATUS_SUCCESS : \
                                            DBO_SEARCH_RETRIEVAL_STATUS_FAILED;

    PVR_LOG_INFO1(("PPVR_RetrieveResults plugin_internal->retrieval_status[%d] ",plugin_internal->retrieval_status));
    PVR_LOG_INFO1(("PPVR_RetrieveResults plugin_internal->retrieved_count[%lu] ",plugin_internal->retrieved_count));

    DBO_SearchPluginAsyncNotifyCallback(DBO_SEARCH_PLUGIN_ASYNC_EVENT_RETRIEVAL_STATUS,
                                                                              plugin_info);

    PVR_LOG_FN_EXIT(pvr_status);
}

static ULONG FormatPPVRQuerySelectProperties(
                                    _in_ ULONG db_type,
                                    _in_ DBP_CONTENT_REQ_PROP *select_props,
                                    _out_ UBYTE **out_sql_query)
{
    ULONG       indx = 0;
    USHORT      query_length = 0;
    UBYTE       *sql_query = NULL;

    PVR_DECLARE_FUNCTION("FormatPPVRQuerySelectProperties");
    PVR_LOG_INFO1(("FormatPPVRQuerySelectProperties"));

    if (NULL == (sql_query = (UBYTE *)DP_Malloc(PVR_QUERY_SIZE)))
    {
        PVR_LOG_FATAL(("Memory unavailable to create query"));
        return 0;
    }

    query_length += sprintf((char *)(sql_query + query_length), SQL_SELECT);

    /* When number of requested props are 0, which means select everything */
    if (0 == select_props->num_props)
    {
        query_length += sprintf((char *)(sql_query + query_length), SQL_STAR);
    }

    for (indx = 0; indx < select_props->num_props; indx++)
    {
        if (EMD_PLANNER_PROP_VIRTUAL_TITLE == select_props->prop_id_list[indx])
        {
            query_length += sprintf((char *)(sql_query + query_length), "%s convertToUTF8(%s) As %s",
                                ((0 != indx) ? "," : ""),
                                DP_DB_GetPropertyName(db_type, EMD_PLANNER_PROP_TITLE),
                                (char*)g_ppvr_virtual_property_schema_prop[VIR_PLANNER_PROP_TITLE_INDEX].column_name);
        }
        else
        {
            query_length += sprintf((char *)(sql_query + query_length), "%s%s",
                                ((0 != indx) ? "," : ""),
                                DP_DB_GetPropertyName(db_type, select_props->prop_id_list[indx]));
        }
    }

    query_length += sprintf((char *)(sql_query + query_length), SQL_FROM " %s ", DP_DB_GetTableName(db_type));

    *out_sql_query = sql_query;
    return query_length;
}

/******************************************************************************
 *  Function Name : PPVR_RetrieveAndBindValues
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
static SYSTEM_STATUS PPVR_RetrieveAndBindValues(DBO_SEARCH_PLUGIN_INTERNAL  *plugin_internal)
{
    char *prog_id_query_str = NULL;
    DP_GROUP_QUERY_RES_ELEM *pGrp_sorted_res = NULL;
    ULONG                   num_of_elements = 0;
    DP_PLANNER_RESULT_ELEM   *result_element = NULL;
    UBYTE *sql_query = NULL;
    ULONG                   query_length = 0;
    UBYTE                   *filter_str = NULL;
    DVB_EVENT_REF           *event_ref = NULL;
    BASIC_METADATA_INFO     *basic_metadata_info = NULL;
    SYSTEM_STATUS           status = DP_API_STATUS_NOT_OK;
    GSA_SORT_CRITERIA_LIST  *sort_criteria = NULL;
    ULONG                   temp_query_length  = 0U;
    USHORT sql_query_length = 0;
    /* variables for series-sort changes*/
    UBYTE                   l_index = 0;
    ULONG                   str_index = 0;
    BOOLEAN           collapsing_req = false;

    PVR_DECLARE_FUNCTION("PPVR_RetrieveAndBindValues");
    PVR_LOG_FN_ENTRY();

    do
    {
         /* check if the collapsing is required  */
        if ((plugin_internal->plugin.ppvr_search_info.search_req_type == SEARCH_REQ_TYPE_GROUP_RES_ONLY) ||
             (plugin_internal->plugin.ppvr_search_info.search_req_type == SEARCH_REQ_TYPE_GROUP_AND_INIDIVIDUAL_RES))
        {
            collapsing_req = true;
        }

        basic_metadata_info = &(plugin_internal->plugin.ppvr_search_info.basic_metadata_info);
        num_of_elements = plugin_internal->nb_elem;
        sort_criteria = &(((DBO_SEARCH_REQ_SESSION *)plugin_internal->session_info)->sort_criteria);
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
                    DP_Malloc((sizeof (DBP_CONTENT_RES_PROP_VALUE) * BASIC_METADATA_INFO_FILTER_PROPS * num_of_elements));
            if(NULL == basic_metadata_info->ppvr_result_prop)
            {
                PVR_LOG_FATAL(("memory allocation failed(ppvr_result_prop)"));
                break;
            }
        }
        memset(&basic_metadata_info->ppvr_result_prop[0], 0,
                                    (BASIC_METADATA_INFO_FILTER_PROPS * num_of_elements));

        /* Allocate Group Result props if its a collapsing/Grouping request */
        if (collapsing_req == TRUE)
        {
            if (NULL != basic_metadata_info->ppvr_result_prop_grp)
            {
                if (num_of_elements != basic_metadata_info->num_of_elements)
                {
                    DP_Free(basic_metadata_info->ppvr_result_prop_grp);
                    basic_metadata_info->ppvr_result_prop_grp = NULL;
                }
            }

            if (NULL == basic_metadata_info->ppvr_result_prop_grp)
            {
                basic_metadata_info->ppvr_result_prop_grp =
                        DP_Malloc((sizeof (DBP_CONTENT_RES_PROP_VALUE) * NUM_BASIC_METADATA_GROUP_QUERY_PROPS * num_of_elements));
                if(NULL == basic_metadata_info->ppvr_result_prop_grp)
                {
                    PVR_LOG_FATAL(("memory allocation failed(ppvr_result_prop_grp)"));
                    break;
                }
            }
            memset(&basic_metadata_info->ppvr_result_prop_grp[0], 0,
                                        (NUM_BASIC_METADATA_GROUP_QUERY_PROPS * num_of_elements));
        }

        basic_metadata_info->num_of_elements = num_of_elements;   /* This stores the the last page-retrieval count */
        basic_metadata_info->content_request.num_of_req_results = num_of_elements;

        /* Allocate memory for Temp Result structure and related result fields */
        event_ref = DP_Malloc(sizeof(DVB_EVENT_REF) * num_of_elements);
        if(NULL == event_ref)
        {
            PVR_LOG_FATAL(("memory allocation failed(event_ref)"));
            break;
        }
        memset(event_ref,0,sizeof(DVB_EVENT_REF) * num_of_elements);

        result_element = DP_Malloc(sizeof(DP_PLANNER_RESULT_ELEM) * num_of_elements);
        if(NULL == result_element)
        {
            DP_Free(event_ref);
            PVR_LOG_FATAL(("memory allocation failed(result_element)"));
            break;
        }
        memset(result_element,0,sizeof(DP_PLANNER_RESULT_ELEM) * num_of_elements);

        if (collapsing_req == TRUE)
        {
            pGrp_sorted_res = DP_Malloc(sizeof(DP_GROUP_QUERY_RES_ELEM) * num_of_elements);
            if(NULL == pGrp_sorted_res)
            {
                DP_Free(event_ref);
                DP_Free(result_element);
                PVR_LOG_FATAL(("memory allocation failed(result_element)"));
                break;
            }
            memset(pGrp_sorted_res,0,sizeof(DP_GROUP_QUERY_RES_ELEM) * num_of_elements);
        }

        /* Set memory for requested properties in CONTENT_RESULT_ELEM structure using the RESULT structure allocated previously */
        if (collapsing_req == TRUE)
        {
            /* Set Collapsing-query properties */
            PVR_SetGroupQueryPropValues(pGrp_sorted_res, num_of_elements,
                                        &basic_metadata_info->ppvr_result_prop_grp[0]);
            basic_metadata_info->content_result.content_res_props = &basic_metadata_info->ppvr_result_prop_grp[0];
        }
        else
        {
            /* Set all required properties */
            PVR_SetBasicMetadataPropValues(result_element, num_of_elements, event_ref,
                                           &basic_metadata_info->ppvr_result_prop[0]);
            basic_metadata_info->content_result.content_res_props = &basic_metadata_info->ppvr_result_prop[0];
        }

        /* Reform the filter string and request properties if this is a collapsing request */
        if (collapsing_req == true)
        {
            /*  in this case, different DBP_API will be called with complete sql query */

            /* Modify the SELECT PROP LIST to have only PrgID and proerties required for SORTING */
            PVR_SetPropListForGroupQuery(&(plugin_internal->plugin.ppvr_search_info));

            /* Only first retrieval sql string is created. Subsequent retrieval, it is reused. */
            if (plugin_internal->plugin.ppvr_search_info.sql_str == NULL)
            {
                PPVR_RetrieveResultPrepareSqlStmt(&(plugin_internal->plugin.ppvr_search_info), sort_criteria);
            }
        }

        /*
         * Update query string with start and end limits and sort criteria
         */
        if (collapsing_req == true)
        {
            /* SQL String is used when collapsing */
            filter_str = plugin_internal->plugin.ppvr_search_info.sql_str;
        }
        else
        {
            filter_str = plugin_internal->plugin.ppvr_search_info.filter_str;
        }
        query_length =  strlen((const char*)filter_str);

        temp_query_length  = query_length;

        PVRSEARCH_UTIL_AppendSortCriteria(plugin_internal, &temp_query_length, filter_str);

        sprintf((char *)(filter_str + temp_query_length), " LIMIT %lu OFFSET %lu",
                                    num_of_elements, plugin_internal->start_index);

        PVR_LOG_INFO1(("DBP_GetContent called with limit=%lu offset=%lu", num_of_elements, plugin_internal->start_index));

        /*
         * Retrieve results from PVR_TABLE.
         */
        if (TRUE == collapsing_req )
        {
            basic_metadata_info->content_request.sql_str = filter_str;
            basic_metadata_info->content_result.num_of_results_filled = 0;
            basic_metadata_info->content_result.resultCB =
                        (DP_SQL_EXEC_RESULTS_CALLBACK_FN) PPVR_RetrieveResultCallbackForVirtualProp;

            status = DBP_GetContentBySqlQuery(&basic_metadata_info->content_request,
                                        &basic_metadata_info->content_result);
        }
        else
        {
            sql_query_length = FormatPPVRQuerySelectProperties(PVRDB_DB_TYPE_PLANNER,
                &(basic_metadata_info->content_request.content_req_prop),
                &sql_query);

            basic_metadata_info->content_request.sql_str = sql_query;
            basic_metadata_info->content_result.num_of_results_filled = 0;
            basic_metadata_info->content_result.resultCB =
                        (DP_SQL_EXEC_RESULTS_CALLBACK_FN) PPVR_RetrieveResultCallbackForVirtualProp;

            sql_query_length += sprintf((char *)(sql_query + sql_query_length), SQL_WHERE);

            if (filter_str)
            {
                sql_query_length += sprintf((char *)(sql_query + sql_query_length), "%s",
                                            filter_str);
            }

            status = DBP_GetContentBySqlQuery(&basic_metadata_info->content_request,
                                        &basic_metadata_info->content_result);

            DP_Free(sql_query);

        }

        /* Clear LIMIT and OFFSET - for next retrieval attempt */
        filter_str[query_length] = '\0';

        /* Request the progids returned in previous query if its a collapsing request */
        if ((status == DP_API_STATUS_OK) && (collapsing_req == TRUE) && (basic_metadata_info->content_result.num_of_results_filled != 0))
        {
          prog_id_query_str = DP_Malloc(PVR_QUERY_SIZE_2048);

          if(NULL == prog_id_query_str)
          {
              PVR_LOG_FATAL(("memory allocation failed(prog_id_query_str)"));
              break;
           }

            if ((pGrp_sorted_res != NULL) && (prog_id_query_str != NULL))
            {
                str_index = sprintf(prog_id_query_str, "%s IN (", PVRDB_GetPropertyName(EMD_PLANNER_PROP_PROGRAMID));

                /* prepare prog-id query: SELECT <PROPS> FROM PLANNER WHERE PrgId IN (...) */
                /* Num_of_elements is now what was returned by the previous query */
                num_of_elements = basic_metadata_info->content_result.num_of_results_filled;
                for (l_index = 0; l_index < num_of_elements; l_index++)
                {
                    str_index += sprintf(&prog_id_query_str[str_index], "%lu,", pGrp_sorted_res[l_index].program_id);
                }

                /* Remove extra comma */
                prog_id_query_str[str_index-1] = '\0';
                str_index--;

                /* Close the brackets */
                sprintf(&prog_id_query_str[str_index], ") LIMIT %lu ", basic_metadata_info->content_result.num_of_results_filled);

                PVR_LOG_INFO1(("Program ID Query String: %s", prog_id_query_str));

                /* Prepare the Select Properties for the  */
                basic_metadata_info->content_request.content_req_prop.prop_id_list = (ULONG *)&basic_metadata_info->pvr_prop_id[0];
                basic_metadata_info->content_request.content_req_prop.num_props    = BASIC_METADATA_INFO_FILTER_PROPS;
                basic_metadata_info->content_request.num_of_req_results = num_of_elements;
                basic_metadata_info->content_request.filter_str = (UBYTE*) prog_id_query_str;

                /* Reset result structures as we are making another request with already allocated memory */
                memset(event_ref,0,sizeof(DVB_EVENT_REF) * num_of_elements);
                memset(result_element,0,sizeof(DP_PLANNER_RESULT_ELEM) * num_of_elements);

                /* Set PropValues without collapsing */
                PVR_SetBasicMetadataPropValues(result_element, num_of_elements, event_ref,
                                               &basic_metadata_info->ppvr_result_prop[0]);

                basic_metadata_info->content_result.num_of_results_filled = 0;
                basic_metadata_info->content_result.content_res_props = &basic_metadata_info->ppvr_result_prop[0];

                sql_query_length = FormatPPVRQuerySelectProperties(PVRDB_DB_TYPE_PLANNER,
                    &(basic_metadata_info->content_request.content_req_prop),
                    &sql_query);

                basic_metadata_info->content_request.sql_str = sql_query;
                basic_metadata_info->content_result.resultCB =
                            (DP_SQL_EXEC_RESULTS_CALLBACK_FN) PPVR_RetrieveResultCallbackForVirtualProp;

                sql_query_length += sprintf((char *)(sql_query + sql_query_length), SQL_WHERE);
                sql_query_length += sprintf((char *)(sql_query + sql_query_length), "%s",
                                            prog_id_query_str);

                status = DBP_GetContentBySqlQuery(&basic_metadata_info->content_request,
                                            &basic_metadata_info->content_result);

                DP_Free(sql_query);

            }
            else
            {
                PVR_LOG_INFO1(("Failed to allcoate memory for DP_GROUP_QUERY_RES_ELEM, num_results: %d",num_of_elements));
                status = DP_API_STATUS_NO_MEMORY;
            }

        }

        /*
         * Bind values in to dbo global search statement and execute.
         */
        if((DP_API_STATUS_OK == status) && (basic_metadata_info->content_result.num_of_results_filled != 0))
        {
            status = PVR_FillResultValues(plugin_internal,result_element,event_ref, pGrp_sorted_res);
        }

        PVR_LOG_INFO1(("DBP_GetContent returns %0x results_filled=%lu", status, basic_metadata_info->content_result.num_of_results_filled));

        plugin_internal->retrieved_count = basic_metadata_info->content_result.num_of_results_filled;

    } while (FALSE);

    if (NULL != event_ref)
    {
        DP_Free(event_ref);
    }

    if (result_element)
    {
        DP_Free(result_element);
    }

    if (NULL != pGrp_sorted_res)
    {
        DP_Free(pGrp_sorted_res);
    }

    if(NULL != prog_id_query_str)
    {
        DP_Free(prog_id_query_str);
    }

    PVR_LOG_FN_EXIT(status);
    return status;
}

static void PVR_SetBasicMetadataPropValues(DP_PLANNER_RESULT_ELEM *search_result_element,
                                        ULONG num_of_elements,
                                        DVB_EVENT_REF *event_ref,
                                        DBP_CONTENT_RES_PROP_VALUE *ppvr_result_prop)
{
    ULONG offset = 0;
    ULONG indx = 0;
    PVR_DECLARE_FUNCTION("SetBasicMetadataPropValues");
    PVR_LOG_INFO1(("num_of_elements[%lu]", num_of_elements));

    for (indx = 0; indx < num_of_elements; indx++)
    {
        search_result_element[indx].locator.loc_type = 0x03; /*LOCATOR_TYPE_XTV_EVENT */

        DBP_UPDATE_INT_CONTENT_RES_PROP(ppvr_result_prop,
            &search_result_element[indx].locator.origin_type,
            offset);
        DBP_UPDATE_PRIV_CONTENT_RES_PROP(ppvr_result_prop,
            &event_ref[indx],
            sizeof(DVB_EVENT_REF),
            offset);
        DBP_UPDATE_PRIV_CONTENT_RES_PROP(ppvr_result_prop,
            &search_result_element[indx].epg_info_bits,
            sizeof(search_result_element->epg_info_bits),
            offset);
        DBP_UPDATE_INT_CONTENT_RES_PROP(ppvr_result_prop,
            &search_result_element[indx].content_bits,
            offset);
        DBP_UPDATE_INT_CONTENT_RES_PROP(ppvr_result_prop,
            &search_result_element[indx].content_status,
            offset);
        DBP_UPDATE_INT_CONTENT_RES_PROP(ppvr_result_prop,
            &search_result_element[indx].exhibition_time,
            offset);
        DBP_UPDATE_INT_CONTENT_RES_PROP(ppvr_result_prop,
            &search_result_element[indx].is_viewed,
            offset);
        DBP_UPDATE_INT_CONTENT_RES_PROP(ppvr_result_prop,
            &search_result_element[indx].is_resident,
            offset);
        DBP_UPDATE_INT_CONTENT_RES_PROP(ppvr_result_prop,
            &search_result_element[indx].disk_estimated_size,
            offset);
        DBP_UPDATE_INT_CONTENT_RES_PROP(ppvr_result_prop,
            &search_result_element[indx].remind_status,
            offset);
        DBP_UPDATE_INT_CONTENT_RES_PROP(ppvr_result_prop,
            &search_result_element[indx].record_status,
            offset);
        DBP_UPDATE_INT_CONTENT_RES_PROP(ppvr_result_prop,
            &search_result_element[indx].download_status,
            offset);
        DBP_UPDATE_INT_CONTENT_RES_PROP(ppvr_result_prop,
            &search_result_element[indx].recorded_time,
            offset);
        DBP_UPDATE_INT_CONTENT_RES_PROP(ppvr_result_prop,
            &search_result_element[indx].duration,
            offset);
        /** Price property is not retrieved as there is mismatch in datatype
         * (Stored as string is db with currency code e.g 10.20EUR, but global
         * search interfaces expect it as integer) and requires some vertical
         * change. In legacy GSA code also DVR-Plugin never retrieves this field.
         */
        DBP_UPDATE_INT_CONTENT_RES_PROP(ppvr_result_prop,
            &search_result_element[indx].series_id,
            offset);
        DBP_UPDATE_INT_CONTENT_RES_PROP(ppvr_result_prop,
            &search_result_element[indx].main_genre,
            offset);
        DBP_UPDATE_INT_CONTENT_RES_PROP(ppvr_result_prop,
            &search_result_element[indx].sub_genre,
            offset);
        DBP_UPDATE_INT_CONTENT_RES_PROP(ppvr_result_prop,
            &search_result_element[indx].parental_rating,
            offset);
        DBP_UPDATE_INT_CONTENT_RES_PROP(ppvr_result_prop,
            &search_result_element[indx].star_rating,
            offset);
        DBP_UPDATE_INT_CONTENT_RES_PROP(ppvr_result_prop,
            &search_result_element[indx].year_of_release,
            offset);
        DBP_UPDATE_INT_CONTENT_RES_PROP(ppvr_result_prop,
            &search_result_element[indx].sch_start_time,
            offset);
        DBP_UPDATE_INT_CONTENT_RES_PROP(ppvr_result_prop,
            &search_result_element[indx].expiration_date_time,
            offset);
        DBP_UPDATE_INT_CONTENT_RES_PROP(ppvr_result_prop,
            &search_result_element[indx].booking_type,
            offset);
        DBP_UPDATE_INT_CONTENT_RES_PROP(ppvr_result_prop,
            &search_result_element[indx].event_resolution_type,
            offset);
        DBP_UPDATE_INT_CONTENT_RES_PROP(ppvr_result_prop,
            &search_result_element[indx].service_type,
            offset);
        DBP_UPDATE_INT_CONTENT_RES_PROP(ppvr_result_prop,
            &search_result_element[indx].channel_number,
            offset);
        DBP_UPDATE_CHAR_CONTENT_RES_PROP(ppvr_result_prop,
            &search_result_element[indx].title[0],
            EPGE_NV_MAX_EVENT_NAME_SIZE,
            offset);
        DBP_UPDATE_CHAR_CONTENT_RES_PROP(ppvr_result_prop,
            &search_result_element[indx].channel_name[0],
            DP_MAX_CHANNEL_NAME_LEN,
            offset);
        DBP_UPDATE_PRIV_CONTENT_RES_PROP(ppvr_result_prop,
            &search_result_element[indx].locator.content_identifier[0],
            EPGE_MAX_LOCATOR_URI_LENGTH + 3,
            offset);
        DBP_UPDATE_INT_CONTENT_RES_PROP(ppvr_result_prop,
            &(search_result_element[indx].locator.loc.xtv_prog_id),
            offset);
        DBP_UPDATE_INT_CONTENT_RES_PROP(ppvr_result_prop,
            &search_result_element[indx].booking_priority,
            offset);
        DBP_UPDATE_INT_CONTENT_RES_PROP(ppvr_result_prop,
            &search_result_element[indx].booking_time,
            offset);
        DBP_UPDATE_INT_CONTENT_RES_PROP(ppvr_result_prop,
            &search_result_element[indx].is_download_event,
            offset);
        DBP_UPDATE_INT_CONTENT_RES_PROP(ppvr_result_prop,
            &search_result_element[indx].result_justification,
            offset);
        DBP_UPDATE_INT_CONTENT_RES_PROP(ppvr_result_prop,
            &search_result_element[indx].suspended_reason_code,
            offset);
        DBP_UPDATE_INT_CONTENT_RES_PROP(ppvr_result_prop,
            &search_result_element[indx].is_manual_record,
            offset);
        DBP_UPDATE_INT_CONTENT_RES_PROP(ppvr_result_prop,
            &search_result_element[indx].is_auto_tune,
            offset);
        DBP_UPDATE_INT_CONTENT_RES_PROP(ppvr_result_prop,
            &search_result_element[indx].is_failed,
            offset);
        DBP_UPDATE_INT_CONTENT_RES_PROP(ppvr_result_prop,
            &search_result_element[indx].record_booking_status,
            offset);
        DBP_UPDATE_INT_CONTENT_RES_PROP(ppvr_result_prop,
            &search_result_element[indx].xtv_event_status,
            offset);
        DBP_UPDATE_CHAR_CONTENT_RES_PROP(ppvr_result_prop,
            &search_result_element[indx].group_id[0],
            MAX_GROUP_ID_LENGTH,offset);
        DBP_UPDATE_INT_CONTENT_RES_PROP(ppvr_result_prop,
            &search_result_element[indx].group_type,
            offset);
        DBP_UPDATE_INT_CONTENT_RES_PROP(ppvr_result_prop,
            &search_result_element[indx].group_hash_key,
            offset);
        DBP_UPDATE_CHAR_CONTENT_RES_PROP(ppvr_result_prop,
            &search_result_element[indx].group_title[0],
            MAX_GROUP_TITLE_STRING_LEN,
            offset);
        DBP_UPDATE_INT_CONTENT_RES_PROP(ppvr_result_prop,
            &search_result_element[indx].signup_id,
            offset);
        DBP_UPDATE_INT_CONTENT_RES_PROP(ppvr_result_prop,
            &search_result_element[indx].ofr_typ,
            offset);
        DBP_UPDATE_CHAR_CONTENT_RES_PROP(ppvr_result_prop,
            &search_result_element[indx].thumbnail_url[0],
            EPGE_MAX_THUMBNAIL_URL_LEN,
            offset);
    }
}

static void PutEventResolutionToResultAttributes(_in_ XSTREAM_DEFINITION_TYPE event_resolution_type,
    _out_ ULONG *result_attrib)
{
    ULONG attrib = *result_attrib;

    PVR_DECLARE_FUNCTION("PutEventResolutionToResultAttributes");
    PVR_LOG_INFO1(("input result_attrib [0x%lx]", *result_attrib));

    if (event_resolution_type == XSTREAM_DEFINITION_TYPE_VIDEO_SD)
    {
        attrib |= GSA_RESULT_ATTRIB_SD;
    }
    else if (event_resolution_type == XSTREAM_DEFINITION_TYPE_VIDEO_HD)
    {
         attrib |= GSA_RESULT_ATTRIB_HD;
    }
    else if (event_resolution_type == XSTREAM_DEFINITION_TYPE_VIDEO_3D)
    {
        attrib |= GSA_RESULT_ATTRIB_3D;
    }
    else if (event_resolution_type == XSTREAM_DEFINITION_TYPE_VIDEO_UHD_4K)
    {
        attrib |= GSA_RESULT_ATTRIB_UHD_4K;
    }
    else
    {
        attrib |= GSA_RESULT_ATTRIB_SD;
    }

    *result_attrib = attrib;
    PVR_LOG_INFO1(("input result_attrib [0x%lx]", *result_attrib));
}


/******************************************************************************
 *  Function Name : PVR_FillResultValues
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
static SYSTEM_STATUS PVR_FillResultValues(
                                    DBO_SEARCH_PLUGIN_INTERNAL* plugin_internal,
                                    DP_PLANNER_RESULT_ELEM *     result_element,
                                    DVB_EVENT_REF *             event_ref,
                                    DP_GROUP_QUERY_RES_ELEM *pGrp_sorted_set)
{
    ULONG                   count = 0;
    ULONG                   bindCount = 0;
    ULONG                   res_index = 0;
    int                     group_id_len = 0;
    BOOLEAN       individual_group_elem_collapse = DBO_PLUGIN_GET_PPVR_INDIVIDUAL_ELEM_COLLAPSE_FLAG();
    sqlite3_int64              eventLocator = 0;
    DBO_PVR_DB_BIND         binds[DP_DB_SEARCH_INSERT_BIND_LAST -1]={{0}};
    SYSTEM_STATUS           status = DP_API_STATUS_NOT_OK;
    STATUS                  mw_status = ERROR;
    UBYTE                   content_identifier[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = {0};
    UBYTE                   parent_content_identifier[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = {0};
    LOCATOR                 *xtvLocator = NULL;
    BASIC_METADATA_INFO     *basic_metadata_info = &(plugin_internal->plugin.ppvr_search_info.basic_metadata_info);
    DBO_PPVR_SEARCH_INFO     *ppvr_search_info = &(plugin_internal->plugin.ppvr_search_info);
    CU_GROUP_CONTENT_REF group_ref = {0};
    BOOLEAN is_group             = false;
    BOOLEAN collapse_req         = false;
    DBO_SEARCH_REQ_SESSION          *session_info = NULL;
    sqlite3 *db_context = NULL;
    sqlite3_stmt *insert_prep_stmt_hndl = NULL;

    PVR_DECLARE_FUNCTION("PVR_FillResultValues ");
    PVR_LOG_FN_ENTRY();
    PVR_LOG_INFO1(("result avail[%lu]",basic_metadata_info->content_result.num_of_results_filled));

    session_info = plugin_internal->session_info;

    status = DBO_CONNMGR_GetWritePrepStmt(session_info->db_connmgr_hndl,
                                          DBO_CONNMGR_DB_CLIENT_PPVR_PLUGIN,
                                          DBO_CONNMGR_STMT_TYPE_INSERT_SEARCH_RESULTS,
                                          &db_context,
                                          &insert_prep_stmt_hndl
                                         );
    if ((ppvr_search_info->search_req_type == SEARCH_REQ_TYPE_GROUP_AND_INIDIVIDUAL_RES) ||
        (ppvr_search_info->search_req_type == SEARCH_REQ_TYPE_GROUP_RES_ONLY))
    {
        collapse_req = true;
    }

    while((count < basic_metadata_info->content_result.num_of_results_filled) &&
          (DP_API_STATUS_OK == status))
    {
        /* Check whether this a Group/Collapse query */
        if ((pGrp_sorted_set != NULL) && (collapse_req == true))
        {
            /* find the result element index which matches the sorted set program-id */
            for (res_index = 0; res_index < basic_metadata_info->content_result.num_of_results_filled; res_index++)
            {
                if (result_element[res_index].locator.loc.xtv_prog_id ==
                    pGrp_sorted_set[count].program_id)
                {
                    result_element[res_index].group_count = pGrp_sorted_set[count].group_count;
                    break;
                }
            }

            /* This condition should not occur where-in the program-id in sorted group set is
               not found in the result set */
            if (res_index >= basic_metadata_info->content_result.num_of_results_filled)
            {
                PVR_LOG_ERROR(("FATAL!! Sorted Prog Id not found in result set, returning!!!"));
                status = DP_API_STATUS_NOT_OK;
                return status;
            }
        }
        else
        {
            res_index = count;
        }

        is_group = false;
        memset(binds,0,DP_DB_SEARCH_INSERT_BIND_LAST-1);
        memset(&group_ref,0,sizeof(CU_GROUP_CONTENT_REF));

        result_element[res_index].channel_locator.service_id = event_ref[res_index].service_id;
        result_element[res_index].channel_locator.transport_stream_id = event_ref[res_index].transport_stream_id;
        result_element[res_index].channel_locator.original_network_id = event_ref[res_index].original_network_id;
        result_element[res_index].sch_duration = result_element[res_index].duration;
        eventLocator = DP_CREATE_EVENT_LOCATOR(event_ref[res_index].original_network_id,
                                                event_ref[res_index].transport_stream_id,
                                                event_ref[res_index].service_id,
                                                event_ref[res_index].event_id);

        PVR_LOG_INFO1(("PVR_FillResultValues result count[%lu] " ,count+1));
        PVR_LOG_INFO1(("PVR_FillResultValues event locator[%d.%d.%d.%d] ",event_ref[res_index].original_network_id,
                                                                event_ref[res_index].transport_stream_id,
                                                                event_ref[res_index].service_id,
                                                                event_ref[res_index].event_id));

        PVR_PrintResultInfo(&result_element[res_index]);

        xtvLocator = &(result_element[res_index]).locator;
        group_id_len = strlen((char*)result_element[res_index].group_id);

        /* Grouping/Collapsing to be done only when requested by Application for the group-type. */
        if (collapse_req == true)
        {
            /* If the items grouped is more than one, or if the items grouped is equal to one and the
            flag is set(newco project), then group.. */
            if ((result_element[res_index].group_count > 1)||
                    ((result_element[res_index].group_count==1)&&(individual_group_elem_collapse==true)))
            {
                is_group=true;
            }

            /* Setting is_group to TRUE  to avoid query resulting in individual conent instead of group content ,
            when a query is fired using group content locator to get group content.*/
            if((isGroupContentQuery(&session_info->filter.gs_filter) == true) && (is_group == false))
            {
                is_group=true;
            }
        }
        if (is_group == true)
        {
            PPVR_SetGroupProperty(ppvr_search_info,&result_element[res_index]);

        /* Get group id length */
            group_id_len = strlen((char*)result_element[res_index].group_id);


            /* Creating Group Locator (Group-Content Type, Local Origin)
               Group ID passed in the creation is the PDL-Group ID to support subsequent Series-Card launch. */
            if (result_element[res_index].series_id != INVALID_SERIES_ID)
            {
                group_ref.series_id = &result_element[res_index].series_id;
            }
            group_ref.program_id = NULL;
            if (group_id_len != 0)
            {
                group_ref.group_id = result_element[res_index].group_id;
            }
            if (result_element[res_index].signup_id != DBP_INVALID_SIGNUP_ID)
            {
                group_ref.signup_id = &result_element[res_index].signup_id;
            }
            mw_status = CU_CreateContentIdentifier(CU_CONTENT_SOURCE_LOCAL,CU_CONTENT_TYPE_GROUP,
                                                  &group_ref,(UBYTE*)&content_identifier,
                                                  MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
        }
        else
        {
            mw_status = CU_CreateContentIdentifier(CU_CONTENT_SOURCE_LOCAL,CU_CONTENT_TYPE_PVR,
                                              &xtvLocator->loc.xtv_prog_id,(UBYTE*)&content_identifier,
                                              MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
        }
        PVR_LOG_INFO1(("PVR_FillResultValues(content-util) content_identifier[%s] status[%d]",content_identifier,mw_status));

        /*
         * Prepare column values to bind.
         */
        for(bindCount = 0;bindCount < DP_DB_SEARCH_INSERT_BIND_LAST - 1; bindCount++)
        {
            switch((bindCount+1))
            {
                case DP_DB_SEARCH_INSERT_BIND_CONTENT_TYPE:
                    binds[bindCount].type            = DBO_PVR_DB_BIND_TYPE_INTEGER;
                    binds[bindCount].bind_value      = DP_DB_SEARCH_INSERT_BIND_CONTENT_TYPE;
                    if (is_group == TRUE)
                    {
                        binds[bindCount].value.integer   = DBO_CONTENT_TYPE_PVR_GROUP;
                    }
                    else
                    {
                        binds[bindCount].value.integer   = DBO_CONTENT_TYPE_PVR_LOCAL;
                    }
                    break;

                case DP_DB_SEARCH_INSERT_BIND_ROW_INDX:
                    binds[bindCount].type           = DBO_PVR_DB_BIND_TYPE_INTEGER;
                    binds[bindCount].bind_value     = DP_DB_SEARCH_INSERT_BIND_ROW_INDX;
                    binds[bindCount].value.integer  = DB_SEARCH_ROW_INDEX(DBO_PLUGIN_TYPE_PPVR, (plugin_internal->start_index + count));
                    break;

                case DP_DB_SEARCH_INSERT_BIND_TITLE:
                    binds[bindCount].type           = DBO_PVR_DB_BIND_TYPE_STRING;
                    binds[bindCount].bind_value     = DP_DB_SEARCH_INSERT_BIND_TITLE;
                    if (is_group == TRUE)
                    {
                        int group_title_len =0;

                        APIStrLen(result_element[res_index].group_title,(USHORT*)&group_title_len);
                        /* Set Group Title in result if a valid title is available. */
                        if (group_title_len > 1) /* 1 char is defaultly added for null by APIStrLen */
                        {
                            binds[bindCount].value.string = (const char *)result_element[res_index].group_title;
                            binds[bindCount].length         = group_title_len;
                        }
                        else
                        {
                            binds[bindCount].value.string = (const char *)result_element[res_index].title;
                            APIStrLen(result_element[res_index].title,(USHORT*)&binds[bindCount].length);
                        }
                    }
                    else
                    {
                        binds[bindCount].value.string   = (const char *)result_element[res_index].title;
                        APIStrLen(result_element[res_index].title,(USHORT*)&binds[bindCount].length);
                    }
                    break;

                case DP_DB_SEARCH_INSERT_BIND_GENRE:
                    binds[bindCount].type           = DBO_PVR_DB_BIND_TYPE_INTEGER;
                    binds[bindCount].bind_value     = DP_DB_SEARCH_INSERT_BIND_GENRE;
                    binds[bindCount].value.integer  = result_element[res_index].main_genre;
                    break;

                case DP_DB_SEARCH_INSERT_BIND_OFFER_TYPE:
                    binds[bindCount].type           = DBO_PVR_DB_BIND_TYPE_INTEGER;
                    binds[bindCount].bind_value     = DP_DB_SEARCH_INSERT_BIND_OFFER_TYPE;
                    binds[bindCount].value.integer  = result_element[res_index].ofr_typ;
                    break;

                case DP_DB_SEARCH_INSERT_BIND_SUB_GENRE:
                    binds[bindCount].type           = DBO_PVR_DB_BIND_TYPE_INTEGER;
                    binds[bindCount].bind_value     = DP_DB_SEARCH_INSERT_BIND_SUB_GENRE;
                    binds[bindCount].value.integer  = result_element[res_index].sub_genre;
                    break;

                case DP_DB_SEARCH_INSERT_BIND_PARENTAL_RATING:
                    binds[bindCount].type           = DBO_PVR_DB_BIND_TYPE_INTEGER;
                    binds[bindCount].bind_value     = DP_DB_SEARCH_INSERT_BIND_PARENTAL_RATING;
                    binds[bindCount].value.integer   = result_element[res_index].parental_rating;
                    break;

                case DP_DB_SEARCH_INSERT_BIND_BROADCAST_DATE_TIME:
                    binds[bindCount].type           = DBO_PVR_DB_BIND_TYPE_INTEGER;
                    binds[bindCount].bind_value     = DP_DB_SEARCH_INSERT_BIND_BROADCAST_DATE_TIME;
                    binds[bindCount].value.integer  = result_element[res_index].sch_start_time;
                    break;

                    /* TODO:Need to check this*/
                case DP_DB_SEARCH_INSERT_BIND_EXHIBITION_DATE_TIME:
                    binds[bindCount].type           = DBO_PVR_DB_BIND_TYPE_INTEGER;
                    binds[bindCount].bind_value     = DP_DB_SEARCH_INSERT_BIND_EXHIBITION_DATE_TIME;
                    binds[bindCount].value.integer  = result_element[res_index].exhibition_time;
                    break;

                case DP_DB_SEARCH_INSERT_BIND_PARENT_GROUP_IDENTIFER:
                    binds[bindCount].type           = DBO_PVR_DB_BIND_TYPE_STRING;
                    binds[bindCount].bind_value     = DP_DB_SEARCH_INSERT_BIND_PARENT_GROUP_IDENTIFER;
                    binds[bindCount].value.string   = NULL;
                    binds[bindCount].length         = 0u;

                    /* For Expanded results the content_group_id is the  Parent group Identifier. So copying it back*/
                    if (ppvr_search_info->search_req_type == SEARCH_REQ_TYPE_EXPANDED_RES_ONLY)
                    {
                        strcpy((char *)parent_content_identifier,(char *)session_info->filter.gs_filter.content_group_id);
                    }
                    /* Parent Group Locator is valid if the result is NOT group and
                       one or more Group properties (series_id, group_id, sign_up id) are valid */
                    else if ((is_group == false) &&
                        ((result_element[res_index].series_id != INVALID_SERIES_ID) ||
                             (group_id_len != 0)))
                    {
                        memset(&group_ref,0,sizeof(CU_GROUP_CONTENT_REF));

                        if (result_element[res_index].series_id != INVALID_SERIES_ID)
                        {
                            group_ref.series_id = &result_element[res_index].series_id;
                        }

                        if (result_element[res_index].signup_id != DBP_INVALID_SIGNUP_ID)
                        {
                            group_ref.signup_id = &result_element[res_index].signup_id;
                        }

                        if (group_id_len != 0)
                        {
                            group_ref.group_id = result_element[res_index].group_id;
                        }

                        mw_status = CU_CreateContentIdentifier(CU_CONTENT_SOURCE_LOCAL,CU_CONTENT_TYPE_GROUP,
                                                            &group_ref,(UBYTE*)parent_content_identifier,
                                                            MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
                    }
                    else
                    {
                        parent_content_identifier[0] = '\0';
                    }

                    binds[bindCount].value.string   = (const char *)parent_content_identifier;
                    binds[bindCount].length         = strlen((const char *)parent_content_identifier);


                    break;

                case DP_DB_SEARCH_INSERT_BIND_CONTENT_IDENTIFIER:
                    binds[bindCount].type           = DBO_PVR_DB_BIND_TYPE_STRING;
                    binds[bindCount].bind_value     = DP_DB_SEARCH_INSERT_BIND_CONTENT_IDENTIFIER;
                    binds[bindCount].value.string   = (const char *)&content_identifier;
                    binds[bindCount].length         = strlen((const char *)content_identifier);
                    break;

                case DP_DB_SEARCH_INSERT_BIND_PRODUCTION_YEAR:
                    binds[bindCount].type           = DBO_PVR_DB_BIND_TYPE_INTEGER;
                    binds[bindCount].bind_value     = DP_DB_SEARCH_INSERT_BIND_PRODUCTION_YEAR;
                    binds[bindCount].value.integer   = result_element[res_index].year_of_release;
                    break;

                case DP_DB_SEARCH_INSERT_BIND_DURATION:
                    binds[bindCount].type           = DBO_PVR_DB_BIND_TYPE_INTEGER;
                    binds[bindCount].bind_value     = DP_DB_SEARCH_INSERT_BIND_DURATION;
                    binds[bindCount].value.integer  = result_element[res_index].sch_duration;
                    break;

                case DP_DB_SEARCH_INSERT_BIND_USER_NIBBLES:
                    binds[bindCount].type           = DBO_PVR_DB_BIND_TYPE_INTEGER;
                    binds[bindCount].bind_value     = DP_DB_SEARCH_INSERT_BIND_USER_NIBBLES;
                    binds[bindCount].value.integer  = result_element[res_index].content_bits;
                    break;				
                case DP_DB_SEARCH_INSERT_BIND_MEDIA_URI:
                    binds[bindCount].type           = DBO_PVR_DB_BIND_TYPE_STRING;
                    binds[bindCount].bind_value     = DP_DB_SEARCH_INSERT_BIND_MEDIA_URI;
                    binds[bindCount].value.string   = (const char *)result_element[res_index].thumbnail_url;
                    APIStrLen(result_element[res_index].thumbnail_url,(USHORT*)&binds[bindCount].length);
                    break;
                /* Collapsed locator being checked against null in client side
                 * (refer: SearchResult_GetResultSourceTypeArray)to findout whether
                 * the event is part of collapsed.
                 *
                 * So nothing binded for this property.
                 * TODO: Needs to check for correct binding value for PPVR plugin.
                 */
                case DP_DB_SEARCH_INSERT_BIND_COLLAPSING_LOCATOR:
                    break;

                case DP_DB_SEARCH_INSERT_BIND_RESULT_ATTRIB:
                    binds[bindCount].type           = DBO_PVR_DB_BIND_TYPE_INTEGER;
                    binds[bindCount].bind_value     = DP_DB_SEARCH_INSERT_BIND_RESULT_ATTRIB;
                    PutEventResolutionToResultAttributes(result_element[res_index].event_resolution_type,
                                                            &(result_element[res_index].result_attrib));
                    binds[bindCount].value.integer  = result_element[res_index].result_attrib;
                    break;

                case DP_DB_SEARCH_INSERT_BIND_GROUP_TYPE:
                    binds[bindCount].type           = DBO_PVR_DB_BIND_TYPE_INTEGER;
                    binds[bindCount].bind_value     = DP_DB_SEARCH_INSERT_BIND_GROUP_TYPE;
                    binds[bindCount].value.integer  = result_element[res_index].group_type;
                    break;

                case DP_DB_SEARCH_INSERT_BIND_CONTENT_BITS:
                    binds[bindCount].type           = DBO_PVR_DB_BIND_TYPE_INTEGER;
                    binds[bindCount].bind_value     = DP_DB_SEARCH_INSERT_BIND_CONTENT_BITS;
                    binds[bindCount].value.integer  = result_element[res_index].content_bits;
                    break;

                case DP_DB_SEARCH_INSERT_BIND_EXPIRATION_DATE_TIME:
                    binds[bindCount].type           = DBO_PVR_DB_BIND_TYPE_INTEGER;
                    binds[bindCount].bind_value     = DP_DB_SEARCH_INSERT_BIND_EXPIRATION_DATE_TIME;
                    binds[bindCount].value.integer  = result_element[res_index].expiration_date_time;
                    break;

                case DP_DB_SEARCH_INSERT_BIND_SERIES_ID:
                    binds[bindCount].type           = DBO_PVR_DB_BIND_TYPE_INTEGER;
                    binds[bindCount].bind_value     = DP_DB_SEARCH_INSERT_BIND_SERIES_ID;
                    binds[bindCount].value.integer  = result_element[res_index].series_id;
                    break;

                case DP_DB_SEARCH_INSERT_BIND_STAR_RATING:
                    binds[bindCount].type           = DBO_PVR_DB_BIND_TYPE_INTEGER;
                    binds[bindCount].bind_value     = DP_DB_SEARCH_INSERT_BIND_STAR_RATING;
                    binds[bindCount].value.integer   = result_element[res_index].star_rating;
                    break;

                case DP_DB_SEARCH_INSERT_BIND_EPG_BITS:
                    binds[bindCount].type           = DBO_PVR_DB_BIND_TYPE_STRING;
                    binds[bindCount].bind_value     = DP_DB_SEARCH_INSERT_BIND_EPG_BITS;
                    binds[bindCount].value.string   = (const char *)&(result_element[res_index].epg_info_bits);
                    binds[bindCount].length         = sizeof(result_element[res_index].epg_info_bits);
                    break;

                case DP_DB_SEARCH_INSERT_BIND_CHANNEL_NAME:
                    binds[bindCount].type           = DBO_PVR_DB_BIND_TYPE_STRING;
                    binds[bindCount].bind_value     = DP_DB_SEARCH_INSERT_BIND_CHANNEL_NAME;
                    binds[bindCount].value.string   = (const char *)result_element[res_index].channel_name;

                    if ((result_element[res_index].channel_name[0] == '\0') && (result_element[res_index].is_download_event))
                    {
                        /* if the event is an ButToOwn/IPPV, then channel name has to come from configuration*/
                        if (E_XPURCHASED_OFFER_TYPE_BUYTOOWN == result_element[res_index].ofr_typ)
                        {
                            /*BTO event channel name will be marked as "purchased" for "NEWCO"*/
                            binds[bindCount].value.string = (const char *)dbo_plugin_ppvr_BTO_channel_name;
                        }
                        else
                        {
                            /*IPPV channel name*/
                            binds[bindCount].value.string = (const char *)dbo_plugin_ppvr_VOD_channel_name;
                        }
                    }

                    binds[bindCount].length         = strlen((const char *)binds[bindCount].value.string);
                    break;

                case DP_DB_SEARCH_INSERT_BIND_RECORD_TIME:
                    binds[bindCount].type           = DBO_PVR_DB_BIND_TYPE_INTEGER;
                    binds[bindCount].bind_value     = DP_DB_SEARCH_INSERT_BIND_RECORD_TIME;
                    binds[bindCount].value.integer   = result_element[res_index].recorded_time;
                    break;

                case DP_DB_SEARCH_INSERT_BIND_CHANNEL_NO:
                    binds[bindCount].type           = DBO_PVR_DB_BIND_TYPE_INTEGER;
                    binds[bindCount].bind_value     = DP_DB_SEARCH_INSERT_BIND_CHANNEL_NO;
                    binds[bindCount].value.integer  = result_element[res_index].channel_number;
                    break;

                case DP_DB_SEARCH_INSERT_BIND_SERVICE_TYPE:
                    binds[bindCount].type           = DBO_PVR_DB_BIND_TYPE_INTEGER;
                    binds[bindCount].bind_value     = DP_DB_SEARCH_INSERT_BIND_SERVICE_TYPE;
                    binds[bindCount].value.integer  = result_element[res_index].service_type;
                    break;

                case DP_DB_SEARCH_INSERT_BIND_BOOKING_PRIORITY:
                    binds[bindCount].type           = DBO_PVR_DB_BIND_TYPE_INTEGER;
                    binds[bindCount].bind_value     = DP_DB_SEARCH_INSERT_BIND_BOOKING_PRIORITY;
                    binds[bindCount].value.integer  = result_element[res_index].booking_priority;
                    break;
                case DP_DB_SEARCH_INSERT_BIND_BOOKING_TIME:
                    binds[bindCount].type           = DBO_PVR_DB_BIND_TYPE_INTEGER;
                    binds[bindCount].bind_value     = DP_DB_SEARCH_INSERT_BIND_BOOKING_TIME;
                    binds[bindCount].value.integer  = result_element[res_index].booking_time;
                    break;

                case DP_DB_SEARCH_INSERT_BIND_BOOKING_TYPE:
                    binds[bindCount].type           = DBO_PVR_DB_BIND_TYPE_INTEGER;
                    binds[bindCount].bind_value     = DP_DB_SEARCH_INSERT_BIND_BOOKING_TYPE;
                    binds[bindCount].value.integer  = result_element[res_index].booking_type;
                    break;

                case DP_DB_SEARCH_INSERT_BIND_CONTENT_CLS_TYPE:
                    binds[bindCount].type           = DBO_PVR_DB_BIND_TYPE_INTEGER;
                    binds[bindCount].bind_value     = DP_DB_SEARCH_INSERT_BIND_CONTENT_CLS_TYPE;
                    binds[bindCount].value.integer  = result_element[res_index].content_classification_type;
                    break;

                case DP_DB_SEARCH_INSERT_BIND_CONTENT_STATUS:
                    binds[bindCount].type           = DBO_PVR_DB_BIND_TYPE_INTEGER;
                    binds[bindCount].bind_value     = DP_DB_SEARCH_INSERT_BIND_CONTENT_STATUS;
                    binds[bindCount].value.integer  = result_element[res_index].content_status;
                    break;

                case DP_DB_SEARCH_INSERT_BIND_REMIND_STATUS:
                    binds[bindCount].type           = DBO_PVR_DB_BIND_TYPE_INTEGER;
                    binds[bindCount].bind_value     = DP_DB_SEARCH_INSERT_BIND_REMIND_STATUS;
                    binds[bindCount].value.integer  = (int)result_element[res_index].remind_status;
                    break;

                case DP_DB_SEARCH_INSERT_BIND_RECORD_STATUS:
                    binds[bindCount].type           = DBO_PVR_DB_BIND_TYPE_INTEGER;
                    binds[bindCount].bind_value     = DP_DB_SEARCH_INSERT_BIND_RECORD_STATUS;
                    binds[bindCount].value.integer = GetXTVEventStatus(&result_element[res_index]);
                    break;

                case DP_DB_SEARCH_INSERT_BIND_DOWNLOAD_BOOKING_STATUS:
                    binds[bindCount].type           = DBO_PVR_DB_BIND_TYPE_INTEGER;
                    binds[bindCount].bind_value     = DP_DB_SEARCH_INSERT_BIND_DOWNLOAD_BOOKING_STATUS;
                    binds[bindCount].value.integer  = (int)result_element[res_index].download_status;
                    break;

                case DP_DB_SEARCH_INSERT_BIND_IS_VIEWED:
                    binds[bindCount].type           = DBO_PVR_DB_BIND_TYPE_INTEGER;
                    binds[bindCount].bind_value     = DP_DB_SEARCH_INSERT_BIND_IS_VIEWED;
                    binds[bindCount].value.integer  = result_element[res_index].is_viewed;
                    break;

                case DP_DB_SEARCH_INSERT_BIND_IS_RESIDENT:
                    binds[bindCount].type           = DBO_PVR_DB_BIND_TYPE_INTEGER;
                    binds[bindCount].bind_value     = DP_DB_SEARCH_INSERT_BIND_IS_RESIDENT;
                    binds[bindCount].value.integer  = result_element[res_index].is_resident;
                    break;

                case DP_DB_SEARCH_INSERT_BIND_EVENT_LOCATOR:
                    binds[bindCount].type           = DBO_PVR_DB_BIND_TYPE_INTEGER;
                    binds[bindCount].bind_value     = DP_DB_SEARCH_INSERT_BIND_EVENT_LOCATOR;
                    binds[bindCount].value.integer  = eventLocator;
                    break;

                case DP_DB_SEARCH_INSERT_BIND_IS_DOWNLOAD_EVENT:
                    binds[bindCount].type = DBO_PVR_DB_BIND_TYPE_INTEGER;
                    binds[bindCount].bind_value = DP_DB_SEARCH_INSERT_BIND_IS_DOWNLOAD_EVENT;
                    binds[bindCount].value.integer = result_element[res_index].is_download_event;
                    break;

                case DP_DB_SEARCH_INSERT_BIND_RESULT_JUSTIFICATION:
                    binds[bindCount].type           = DBO_PVR_DB_BIND_TYPE_INTEGER;
                    binds[bindCount].bind_value     = DP_DB_SEARCH_INSERT_BIND_RESULT_JUSTIFICATION;
                    binds[bindCount].value.integer  = result_element[res_index].result_justification;
                    break;

                case DP_DB_SEARCH_INSERT_BIND_ACTUAL_SIZE:
                    binds[bindCount].type           = DBO_PVR_DB_BIND_TYPE_INTEGER;
                    binds[bindCount].bind_value     = DP_DB_SEARCH_INSERT_BIND_ACTUAL_SIZE;
                    binds[bindCount].value.integer  = result_element[res_index].disk_estimated_size;
                    break;

                case DP_DB_SEARCH_INSERT_BIND_SUSPEND_REASON:
                    binds[bindCount].type           = DBO_PVR_DB_BIND_TYPE_INTEGER;
                    binds[bindCount].bind_value     = DP_DB_SEARCH_INSERT_BIND_SUSPEND_REASON;
                    binds[bindCount].value.integer  = result_element[res_index].suspended_reason_code;
                    break;

                case DP_DB_SEARCH_INSERT_BIND_RECORD_DURATION:
                    binds[bindCount].type           = DBO_PVR_DB_BIND_TYPE_INTEGER;
                    binds[bindCount].bind_value     = DP_DB_SEARCH_INSERT_BIND_RECORD_DURATION;
                    binds[bindCount].value.integer  = result_element[res_index].duration;
                    break;

                case DP_DB_SEARCH_INSERT_BIND_RECORD_REASON_CODE:
                    binds[bindCount].type           = DBO_PVR_DB_BIND_TYPE_INTEGER;
                    binds[bindCount].bind_value     = DP_DB_SEARCH_INSERT_BIND_RECORD_REASON_CODE;
                    binds[bindCount].value.integer  = result_element[res_index].record_reason_code;
                    break;
                case DP_DB_SEARCH_INSERT_BIND_NUM_GROUP_MEMBERS:
                    binds[bindCount].type           = DBO_PVR_DB_BIND_TYPE_INTEGER;
                    binds[bindCount].bind_value     = DP_DB_SEARCH_INSERT_BIND_NUM_GROUP_MEMBERS;
                    binds[bindCount].value.integer  = result_element[res_index].group_count;
                    break;
               case DP_DB_SEARCH_INSERT_BIND_LOCK_STATUS:
                    binds[bindCount].type           = DBO_PVR_DB_BIND_TYPE_INTEGER;
                    binds[bindCount].bind_value     = DP_DB_SEARCH_INSERT_BIND_LOCK_STATUS;
                    binds[bindCount].value.integer  = result_element[res_index].lock_status;
                    break;

                default:
                   PVR_LOG_INFO1(("PVR_FillResultValues Not supported bindCount[%lu] ",bindCount));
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
            PVR_LOG_INFO1(("PVR_FillResultValues DBO_PVR_DB_ExecPrepStmt success "));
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

/******************************************************************************
 *  Function Name : PVR_PrintResultInfo
 *****************************************************************************/
 /*!
 *  \brief          DEbug method to print result info.
 *
 *  \param          result - DP_PLANNER_RESULT_ELEM.
 *
 *  \return         void.
 *
 *****************************************************************************/
static void PVR_PrintResultInfo(DP_PLANNER_RESULT_ELEM *result)
{
    PVR_DECLARE_FUNCTION("PVR_PrintResultInfo");
    PVR_LOG_INFO1(("PVR_PrintResultInfo Result START -------->"));
    PVR_LOG_INFO1(("result 0x%x", (unsigned int) result));
    PVR_LOG_INFO1(("Title: [0x%x] Title Value %.*s", (unsigned int) result->title,MAX_STRING_LEN,result->title));
    PVR_LOG_INFO1(("Thumbnail URL: [0x%x] Thumb Nail url %.*s", (unsigned int) result->thumbnail_url,MAX_STRING_LEN,result->thumbnail_url));
    PVR_LOG_INFO1(("Channel Name: [0x%x] Channel Name Value %.*s", (unsigned int) result->channel_name,MAX_STRING_LEN, result->channel_name));
    PVR_LOG_INFO1(("channel_locator[0x%x, 0x%x, 0x%x]", (unsigned int) result->channel_locator.service_id,
        result->channel_locator.transport_stream_id,
        result->channel_locator.original_network_id));
    PVR_LOG_INFO1(("Recorded Time: [%lu]", result->recorded_time));
    PVR_LOG_INFO1(("Event Attributes: [0x%lx]", result->result_attrib));
    PVR_LOG_INFO1(("SeriesId: [%lu]", result->series_id));
    PVR_LOG_INFO1(("Recorded Duration: [%lu]", result->duration));
    PVR_LOG_INFO1(("Price: [%u]", result->price));
    PVR_LOG_INFO1(("Year Of Release: [%lu]", result->year_of_release));
    PVR_LOG_INFO1(("disk_estimated_size: [%lu]", result->disk_estimated_size));
    PVR_LOG_INFO1(("Scheduled Start Time: [%lu]", result->sch_start_time));
    PVR_LOG_INFO1(("Scheduled Duration: [%lu]", result->sch_duration));
    PVR_LOG_INFO1(("Expiration Time: [%lu]", result->expiration_date_time));
    PVR_LOG_INFO1(("Exbhibition time: [%lu]", result->exhibition_time));
    PVR_LOG_INFO1(("booking_priority: [%lu]", result->booking_priority));
    PVR_LOG_INFO1(("booking_time: [%lu]", result->booking_time));
    PVR_LOG_INFO1(("star_rating: [%u]", result->star_rating));
    PVR_LOG_INFO1(("Channel Number: [%ld]", result->channel_number));
    PVR_LOG_INFO1(("Event Resolution Type: [%d]", result->event_resolution_type));
    PVR_LOG_INFO1(("Booking Type: [%u]", result->booking_type));
    PVR_LOG_INFO1(("service_type: [%u]", result->service_type));
    PVR_LOG_INFO1(("content_classification_type: [%u]", result->content_classification_type));
    PVR_LOG_INFO1(("content_status: [%u]", result->content_status));
    PVR_LOG_INFO1(("remind_status: [%d]", result->remind_status));
    PVR_LOG_INFO1(("record_status: [%d]", result->record_status));
    PVR_LOG_INFO1(("download_status: [%d]", result->download_status));
    PVR_LOG_INFO1(("Info Bits: [%x]", (unsigned int) result->epg_info_bits));
    PVR_LOG_INFO1(("Main Genre: [%u]", result->main_genre));
    PVR_LOG_INFO1(("Sub Genre: [%u]", result->sub_genre));
    PVR_LOG_INFO1(("Content Bits: [%u]", result->content_bits));
    PVR_LOG_INFO1(("Parental Rating: [%u]", result->parental_rating));
    PVR_LOG_INFO1(("Viewed: [%d]", result->is_viewed));
    PVR_LOG_INFO1(("Stored: [%d]", result->is_resident));
    PVR_LOG_INFO1(("Viewed: [%d]", result->is_download_event));
    PVR_LOG_INFO1(("Stored: [%lu]", result->result_justification));
    PVR_LOG_INFO1(("Stored: group_id :[%s]", result->group_id));
    PVR_LOG_INFO1(("Stored: group_count :[%d]", result->group_count));
    PVR_LOG_INFO1(("Stored: signup_id :[%d]", result->signup_id));
    PVR_LOG_INFO1(("PVR_PrintResultInfo Result END -------->"));

}



/******************************************************************************
 *  Function Name : PPVR_Destroy
 *****************************************************************************/
 /*!
 *  \brief          Destroy search session.
 *
 *  \param          handler_param - DBO_PLUGIN_PL_DESTROY_SEARCH_REQ.
 *
 *  \return         void.
 *                  Post events for any success/failures.
 *
 *****************************************************************************/
void PPVR_Destroy(void   *handler_param)
{
    DBO_SEARCH_PLUGIN_INFO              *plugin_info = NULL;
    DBO_PPVR_SEARCH_INFO            *ppvr_search_info  = NULL;
    DBO_SEARCH_PLUGIN_INTERNAL          *plugin_internal = NULL;
    DBO_PLUGIN_PL_DESTROY_SEARCH_REQ    *payload = handler_param;
    BASIC_METADATA_INFO *basic_metadata_info = NULL;
    DBO_SEARCH_REQ_SESSION          *session_info = NULL;

    PVR_DECLARE_FUNCTION("PPVR_Destroy");
    PVR_LOG_FN_ENTRY();

    plugin_info = payload->plugin_info;
    plugin_internal = &(plugin_info->dbo_plugin_internal);
    ppvr_search_info = &(plugin_internal->plugin.ppvr_search_info);
    basic_metadata_info = &(ppvr_search_info->basic_metadata_info);
    session_info = plugin_info->dbo_plugin_internal.session_info;

    DeleteInsertedResults(session_info);

    /*
     * Release resources if any.
     */

    if (NULL != basic_metadata_info->ppvr_result_prop)
    {
        DP_Free(basic_metadata_info->ppvr_result_prop);
        basic_metadata_info->ppvr_result_prop = NULL;
    }

    if (NULL != basic_metadata_info->ppvr_result_prop_grp)
    {
        DP_Free(basic_metadata_info->ppvr_result_prop_grp);
        basic_metadata_info->ppvr_result_prop_grp = NULL;
    }

    if (NULL != plugin_internal->plugin.ppvr_search_info.filter_str)
    {
        DP_Free(plugin_internal->plugin.ppvr_search_info.filter_str);
        plugin_internal->plugin.ppvr_search_info.filter_str = NULL;
    }

    if (NULL != plugin_internal->plugin.ppvr_search_info.sql_str)
    {
        DP_Free(plugin_internal->plugin.ppvr_search_info.sql_str);
        plugin_internal->plugin.ppvr_search_info.sql_str = NULL;
    }

    if (NULL != plugin_internal->plugin.ppvr_search_info.uncollapsed_filter_str)
    {
        DP_Free(plugin_internal->plugin.ppvr_search_info.uncollapsed_filter_str);
        plugin_internal->plugin.ppvr_search_info.uncollapsed_filter_str = NULL;
    }

     /* Clear the current session info */
     memset(ppvr_search_info,0,sizeof(DBO_PPVR_SEARCH_INFO));

    /*
     * Notify destroy status to OD Manager.
     */
    plugin_internal->destroy_status =DBO_SEARCH_DESTROY_STATUS_SUCCESS;
    DBO_SearchPluginAsyncNotifyCallback(DBO_SEARCH_PLUGIN_ASYNC_EVENT_DESTROY_STATUS,
                                                                            plugin_info);
    PVR_LOG_INFO1(("PPVR_Destroy Exit"));

    PVR_LOG_FN_EXIT(0);
}


/******************************************************************************
 *  Function Name : PPVR_StartSearchRequest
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
static SYSTEM_STATUS PPVR_StartSearchRequest(DBO_SEARCH_PLUGIN_INTERNAL *dbo_plugin_internal)
{
    SYSTEM_STATUS               status = DP_API_STATUS_NOT_OK;
    DBO_PPVR_SEARCH_INFO*   ppvr_search_info = &(dbo_plugin_internal->plugin.ppvr_search_info);
    DBO_SEARCH_REQ_SESSION*    session_info = (DBO_SEARCH_REQ_SESSION *)dbo_plugin_internal->session_info;

    PVR_DECLARE_FUNCTION("PPVR_StartSearchRequest");

    ppvr_search_info->filter_str = DP_Malloc(PVR_QUERY_SIZE);
    memset(ppvr_search_info->filter_str, 0, PVR_QUERY_SIZE);

    ppvr_search_info->basic_metadata_info.ppvr_result_prop = NULL;
    status = PVR_SetBasicMetadataInfo(ppvr_search_info,
                                    &(session_info->filter));

    /* Set Grouping/Expansion filter */
    if (status == DP_API_STATUS_OK)
    {
         status = PVR_SetGroupAndExpansionFilter(&session_info->filter, ppvr_search_info);
    }

    PVR_LOG_INFO1(("PPVR_StartSearchRequest. Final Filter string: %s", ppvr_search_info->filter_str));

    return status;
}

/******************************************************************************
 *  Function Name : PVR_SetBasicMetadataInfo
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
static SYSTEM_STATUS PVR_SetBasicMetadataInfo(DBO_PPVR_SEARCH_INFO* ppvr_search_info,
    DBO_SEARCH_FILTER *dbo_search_filter)
{
    BASIC_METADATA_INFO *basic_metadata_info = NULL;
    UBYTE *filter_str = NULL;
    ULONG   offset = 0;
    UBYTE   *sql_query = NULL;
    USHORT  query_length = 0;
    EMD_PLANNER_PROP    *pvr_prop_id = NULL;
    SYSTEM_STATUS       status = DP_API_STATUS_NOT_OK;

    PVR_DECLARE_FUNCTION("PVR_SetBasicMetadataInfo");
    PVR_LOG_FN_ENTRY();

    basic_metadata_info = &(ppvr_search_info->basic_metadata_info);
    filter_str = ppvr_search_info->filter_str;

    memset(&basic_metadata_info->pvr_prop_id[0], 0, BASIC_METADATA_INFO_FILTER_PROPS);

    /*
     * Setting of request properties.
     */
    pvr_prop_id = &basic_metadata_info->pvr_prop_id[0];
    DBP_UPDATE_PROP_ID(pvr_prop_id, EMD_PLANNER_PROP_CONTENT_ORIGIN_TYPE, offset);
    DBP_UPDATE_PROP_ID(pvr_prop_id, EMD_PLANNER_PROP_EVENT_REF, offset);
    DBP_UPDATE_PROP_ID(pvr_prop_id, EMD_PLANNER_PROP_EPG_INFO_BITS, offset);
    DBP_UPDATE_PROP_ID(pvr_prop_id, EMD_PLANNER_PROP_CONTENT_FLAG, offset);
    DBP_UPDATE_PROP_ID(pvr_prop_id, EMD_PLANNER_PROP_CONTENT_STATUS, offset);
    DBP_UPDATE_PROP_ID(pvr_prop_id, EMD_PLANNER_PROP_EXHIBITION_TIME, offset);
    DBP_UPDATE_PROP_ID(pvr_prop_id, EMD_PLANNER_PROP_IS_VIEWED, offset);
    DBP_UPDATE_PROP_ID(pvr_prop_id, EMD_PLANNER_PROP_KEEP_FLAG, offset);
    DBP_UPDATE_PROP_ID(pvr_prop_id, EMD_PLANNER_PROP_PROGRAM_SIZE_KB, offset);
    DBP_UPDATE_PROP_ID(pvr_prop_id, EMD_PLANNER_PROP_STRATEGY_REMIND, offset);
    DBP_UPDATE_PROP_ID(pvr_prop_id, EMD_PLANNER_PROP_STRATEGY_RECORD, offset);
    DBP_UPDATE_PROP_ID(pvr_prop_id, EMD_PLANNER_PROP_DOWNLOAD_BOOKING_STATUS, offset);
    DBP_UPDATE_PROP_ID(pvr_prop_id, EMD_PLANNER_PROP_RECORDING_START_TIME, offset);
    DBP_UPDATE_PROP_ID(pvr_prop_id, EMD_PLANNER_PROP_DURATION, offset);
    DBP_UPDATE_PROP_ID(pvr_prop_id, EMD_PLANNER_PROP_SERIES_ID, offset);
    DBP_UPDATE_PROP_ID(pvr_prop_id, EMD_PLANNER_PROP_GENRE, offset);
    DBP_UPDATE_PROP_ID(pvr_prop_id, EMD_PLANNER_PROP_SUBGENRE, offset);
    DBP_UPDATE_PROP_ID(pvr_prop_id, EMD_PLANNER_PROP_PARENTAL_RATING, offset);
    DBP_UPDATE_PROP_ID(pvr_prop_id, EMD_PLANNER_PROP_STAR_RATING, offset);
    DBP_UPDATE_PROP_ID(pvr_prop_id, EMD_PLANNER_PROP_YEAROFRELEASE, offset);
    DBP_UPDATE_PROP_ID(pvr_prop_id, EMD_PLANNER_PROP_EVENT_START_TIME, offset);
    DBP_UPDATE_PROP_ID(pvr_prop_id, EMD_PLANNER_PROP_EXPIRATION_TIME, offset);
    DBP_UPDATE_PROP_ID(pvr_prop_id, EMD_PLANNER_PROP_BOOKING_TYPE, offset);
    DBP_UPDATE_PROP_ID(pvr_prop_id, EMD_PLANNER_PROP_EVENT_RESOLUTION_TYPE, offset);
    DBP_UPDATE_PROP_ID(pvr_prop_id, EMD_PLANNER_PROP_SERVICE_TYPE, offset);
    DBP_UPDATE_PROP_ID(pvr_prop_id, EMD_PLANNER_PROP_CHANNEL_NUMBER, offset);

    if (TRUE == ppvr_search_info->is_utf8_conv_reqd)
    {
        DBP_UPDATE_PROP_ID(pvr_prop_id, EMD_PLANNER_PROP_VIRTUAL_TITLE, offset);
    }
    else
    {
        DBP_UPDATE_PROP_ID(pvr_prop_id, EMD_PLANNER_PROP_TITLE, offset);
    }

    DBP_UPDATE_PROP_ID(pvr_prop_id, EMD_PLANNER_PROP_CHANNEL_NAME, offset);
    DBP_UPDATE_PROP_ID(pvr_prop_id, EMD_PLANNER_PROP_CONTENTID, offset);
    DBP_UPDATE_PROP_ID(pvr_prop_id, EMD_PLANNER_PROP_PROGRAMID, offset);
    DBP_UPDATE_PROP_ID(pvr_prop_id, EMD_PLANNER_PROP_EVENT_BOOKING_PRIORITY, offset);
    DBP_UPDATE_PROP_ID(pvr_prop_id, EMD_PLANNER_PROP_BOOKING_START_TIME, offset);
    DBP_UPDATE_PROP_ID(pvr_prop_id, EMD_PLANNER_PROP_IS_DOWNLOAD_EVENT, offset);
    DBP_UPDATE_PROP_ID(pvr_prop_id, EMD_PLANNER_PROP_RECORD_REASON, offset);
    DBP_UPDATE_PROP_ID(pvr_prop_id, EMD_PLANNER_PROP_SUSPENDED_REASON_CODE, offset);
    DBP_UPDATE_PROP_ID(pvr_prop_id, EMD_PLANNER_PROP_IS_MANUAL_RECORD, offset);
    DBP_UPDATE_PROP_ID(pvr_prop_id, EMD_PLANNER_PROP_IS_AUTO_TUNE, offset);
    DBP_UPDATE_PROP_ID(pvr_prop_id, EMD_PLANNER_PROP_IS_FAILED, offset);
    DBP_UPDATE_PROP_ID(pvr_prop_id, EMD_PLANNER_PROP_RECORD_BOOKING_STATUS, offset);
    DBP_UPDATE_PROP_ID(pvr_prop_id, EMD_PLANNER_PROP_XTV_EVENT_STATUS, offset);
    DBP_UPDATE_PROP_ID(pvr_prop_id, EMD_PLANNER_PROP_PDL_GROUP_ID, offset);
    DBP_UPDATE_PROP_ID(pvr_prop_id, EMD_PLANNER_PROP_GROUP_TYPE, offset);
    DBP_UPDATE_PROP_ID(pvr_prop_id, EMD_PLANNER_PROP_GRP_CONTENT_HASH_KEY, offset);
    DBP_UPDATE_PROP_ID(pvr_prop_id, EMD_PLANNER_PROP_GRP_TITLE, offset);
    DBP_UPDATE_PROP_ID(pvr_prop_id, EMD_PLANNER_PROP_SIGNUP_HDL_ID, offset);
    DBP_UPDATE_PROP_ID(pvr_prop_id, EMD_PLANNER_PROP_PURCHASED_OFFER_TYPE, offset);
    DBP_UPDATE_PROP_ID(pvr_prop_id, EMD_PLANNER_PROP_EVENT_MEDIA, offset);

    /*
     * Initialize the request properties
     */

    basic_metadata_info->content_request.content_req_prop.num_props = offset;
    basic_metadata_info->content_request.content_req_prop.prop_id_list =
                                    (ULONG *)&basic_metadata_info->pvr_prop_id[0];
    /*
     * Initialize the filter properties
     */
    sql_query = filter_str;
    status = PVRSEARCH_UTIL_FormatSQLBasicMetadataCondition(dbo_search_filter,
                SEARCH_TYPE_GLOBALSEARCH, (sql_query + query_length));

    /*
     * Remove last WHERE if search required for ALL.
     */
    DPUTIL_RemoveLastStr((char *)sql_query, SQL_WHERE);

    basic_metadata_info->content_request.filter_str = sql_query;

    PVR_LOG_INFO1(("PVR_SetBasicMetadataInfo: sql_query[%s]", sql_query));
    PVR_LOG_FN_EXIT(status);
    return status;
}

/******************************************************************************
 *  Function Name : PVR_SetGroupAndExpansionFilter
 *****************************************************************************/
 /*!
 *  \brief          Set filter for Grouping (Collapsing) OR Expansion requests
 *
 *  \param          gs_filter - GLOBAL_SEARCH_FILTER
 *                  ppvr_search_info  - DBO_PPVR_SEARCH_INFO
 *
 *  \return         SYSTEM_STATUS.
 *                   API success/failure status.
 *
 *****************************************************************************/
static SYSTEM_STATUS PVR_SetGroupAndExpansionFilter (_in_ DBO_SEARCH_FILTER *p_dbo_filter,
                                             _in_out_ DBO_PPVR_SEARCH_INFO *ppvr_search_info)
{
    unsigned char group_id[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = {0};
    ULONG group_hash_key = 0;
    ULONG series_id = INVALID_SERIES_ID;
    ULONG signup_id = 0;
    SEARCH_REQ_TYPES req_type = SEARCH_REQ_TYPE_UNDEF;
    GSA_GROUP_TYPE_FLAG group_types_req        = GSA_GROUP_TYPE_UNDEF;
    GSA_GROUP_TYPE_FLAG group_filters_set      = GSA_GROUP_TYPE_UNDEF;
    SYSTEM_STATUS               status = DP_API_STATUS_OK;
    CU_CONTENT_TYPE     type     = CU_CONTENT_TYPE_INVALID;
    CU_CONTENT_SOURCE   source   = CU_CONTENT_SOURCE_INVALID;
    UBYTE  *temp_query = NULL;
    LONG query_index = 0;
    STATUS mw_status = ERROR;
    GLOBAL_SEARCH_FILTER *gs_filter = &p_dbo_filter->gs_filter;
    GSA_GROUP_TYPE_FLAG group_filters_supported[] =  {
                                                        GSA_GROUP_TYPE_PRESENTATION,
                                                        GSA_GROUP_TYPE_SHOW,
                                                        GSA_GROUP_TYPE_SERIES,
                                                        GSA_GROUP_TYPE_SIGNUP,
                                                     };

    UBYTE count = 0;

    PVR_DECLARE_FUNCTION("PVR_SetGroupAndExpansionFilter");
    PVR_LOG_FN_ENTRY();
    PVR_LOG_INFO1(("PVR_SetGroupAndExpansionFilter"));

    /* Memory allocation for temporary query being formed */
    temp_query = (UBYTE *)DP_Malloc(PVR_QUERY_SIZE);

    if (NULL != temp_query)
    {
        memset(temp_query, 0, PVR_QUERY_SIZE);
    }
    else
    {
        status = DP_API_STATUS_NO_MEMORY;
    }

    req_type = PVRSEARCH_UTIL_GetSearchReqType(p_dbo_filter, SEARCH_TYPE_GLOBALSEARCH);
    group_types_req = PVRSEARCH_UTIL_GetGroupTypesRequired(gs_filter);
    PVR_LOG_INFO1(("req_type[%d] group_types_req[%d]", req_type, group_types_req ));

    if (req_type == SEARCH_REQ_TYPE_EXPANDED_RES_ONLY)
    {
        /* Extract the group properties (pdl-group id, series-id, sign-up id) and set the filter
         * to extract only those events belonging to the group. */
        CU_GetContentType(gs_filter->content_group_id,&type);
        CU_GetContentSource(gs_filter->content_group_id,&source);

        if((CU_CONTENT_TYPE_GROUP == type) && (CU_CONTENT_SOURCE_LOCAL == source))
        {
            /* Try first for Series ID presence in content_group_id. If series ID is not present
             * then the group has only PDL content expansion request based on SeriesID (This group
             * may have even PDL contents also).
             * Refer : GROUP_OPTION
             */
            mw_status = CU_GetContentReference(
                            (UBYTE *)gs_filter->content_group_id,
                            CU_GET_REF_TYPE_SERIES_ID,
                            (void*)&series_id,
                            sizeof(ULONG));

            if ((OK == mw_status) && (NULL != temp_query))
            {
                DP_UTIL_AddInt(PVRDB_DB_TYPE_PLANNER, temp_query,
                    EMD_PLANNER_PROP_SERIES_ID, series_id, SQL_AND);
            }
            else
            {
                mw_status = CU_GetContentReference(
                                (UBYTE *)gs_filter->content_group_id,
                                CU_GET_REF_TYPE_SIGNUP_ID,
                                (void*)&signup_id,
                                sizeof(ULONG));

                if ((OK == mw_status) && (NULL != temp_query))
                {
                    DP_UTIL_AddInt(PVRDB_DB_TYPE_PLANNER, temp_query,
                        EMD_PLANNER_PROP_SIGNUP_HDL_ID, signup_id, SQL_AND);
                }
                else
                {
                    /* expansion request for PDL Group content alone */
                    mw_status = CU_GetContentReference(
                                    (UBYTE *)gs_filter->content_group_id,
                                    CU_GET_REF_TYPE_GROUP_ID,
                                    (void*)group_id,
                                    MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);

                    if ((OK == mw_status) && (NULL != temp_query))
                    {
                        /* Add  events also with out setting the series ID in planner
                         * but with valid Group Type (roll forward scenarios) */
                        (void)sprintf((char*)temp_query,
                                        "(%s IS NULL OR %s IS %d) AND %s  NOT NULL AND ",
                                        PVRDB_GetPropertyName(EMD_PLANNER_PROP_SERIES_ID),
                                        PVRDB_GetPropertyName(EMD_PLANNER_PROP_SERIES_ID),
                                        INVALID_SERIES_ID,
                                        PVRDB_GetPropertyName(EMD_PLANNER_PROP_GROUP_TYPE));

                        group_hash_key = DB_UTIL_GetHash((const char *)group_id);
                        DP_UTIL_AddInt(PVRDB_DB_TYPE_PLANNER, temp_query,
                            EMD_PLANNER_PROP_GRP_CONTENT_HASH_KEY, group_hash_key, SQL_AND);
                    }
                }
            }

            if ((OK == mw_status) && (NULL != temp_query))
            {
                /* Append the exising filer string */
                query_index = strlen((char *)temp_query);
                (void) sprintf((char *)(temp_query + query_index), " %s", ppvr_search_info->filter_str);
                strcpy((char *) ppvr_search_info->filter_str, (char *)temp_query);
                ppvr_search_info->search_req_type = req_type;
                status = DP_API_STATUS_OK;
            }
            else
            {
                PVR_LOG_INFO1(("PVR_SetGroupAndExpansionFilter: "
                    "CU_GetContentReference failed with status: %d", mw_status));
                status = DP_API_STATUS_INVALID_PARAMETER;
            }
        }
        else
        {
            PVR_LOG_INFO1(("PVR_SetGroupAndExpansionFilter: Unknown content type: %u "
                "AND/OR unknown content source: %u", type, source));
            status = DP_API_STATUS_INVALID_PARAMETER;
        }
    }
    else if ((req_type == SEARCH_REQ_TYPE_GROUP_AND_INIDIVIDUAL_RES) ||
             (req_type == SEARCH_REQ_TYPE_GROUP_RES_ONLY))
    {
        ppvr_search_info->uncollapsed_filter_str = NULL;
        ppvr_search_info->uncollapsed_filter_str = DP_Malloc(PVR_QUERY_SIZE);
        if ((NULL != ppvr_search_info->uncollapsed_filter_str) && (NULL != temp_query))
        {
            memset(ppvr_search_info->uncollapsed_filter_str, 0, PVR_QUERY_SIZE);
            strcpy((char *) ppvr_search_info->uncollapsed_filter_str, (char *)ppvr_search_info->filter_str);

            /* Outer Filter: "PrgId IN (...)" */
            query_index = sprintf((char*)temp_query, "%s IN ( ",
                                         PVRDB_GetPropertyName(EMD_PLANNER_PROP_PROGRAMID));

            /* Set Grouping Filters
             * Grouping Query: "SELECT PrgId FROM PLANNER WHERE <Group-Prop> NOT NULL AND <Ungrouped-Filter> GROUP BY <Group-Prop>
             */
            for ( ;count < (sizeof(group_filters_supported) / sizeof(GSA_GROUP_TYPE_FLAG)); count++)
            {
                if ((group_types_req & group_filters_supported[count]) == group_filters_supported[count])
                {
                    if (group_filters_set != GSA_GROUP_TYPE_UNDEF)
                    {
                        query_index += sprintf((char *)(&temp_query[query_index]), SQL_UNION);
                    }

                    query_index += sprintf((char *)&temp_query[query_index], "SELECT %s FROM %s WHERE ",
                                        PVRDB_GetPropertyName(EMD_PLANNER_PROP_PROGRAMID),
                                        TABLE_PLANNER);

                    /* By considering this query formation only to get the count, the sort_criteria passed as 'NULL' */
                    query_index += SetGroupingClause(&temp_query[query_index],
                                        ppvr_search_info->uncollapsed_filter_str, group_filters_supported[count], NULL, group_filters_set);

                    /* Indicates 'grouping' has been enabled. Used for Ungrouping query */
                    group_filters_set |= group_filters_supported[count];
                }
            }

            /* Other groups need to be supported here */

            /* Set Non-Group filters */
            /* UnGrouping Query: "SELECT PrgId FROM PLANNER WHERE <Group-Prop(s)> IS NULL AND <Ungrouped-Filter-String> */
            if (req_type == SEARCH_REQ_TYPE_GROUP_AND_INIDIVIDUAL_RES)
            {
                if (group_filters_set != GSA_GROUP_TYPE_UNDEF)
                {
                    query_index += sprintf((char *)&temp_query[query_index], "%s", "UNION ALL ");
                }

                query_index += sprintf((char *)&temp_query[query_index], "SELECT %s FROM %s WHERE ",
                                           PVRDB_GetPropertyName(EMD_PLANNER_PROP_PROGRAMID),
                                           TABLE_PLANNER);

                query_index += SetUnGroupingClause(&temp_query[query_index],
                                    ppvr_search_info->uncollapsed_filter_str, group_filters_set);
            }

            query_index += sprintf((char *)&temp_query[query_index], "%s",") ");
            PVR_LOG_INFO1(("PVR_SetGroupAndExpansionFilter: Length of the query: %d", query_index));

            /* Copy the temp query statement to filter str*/
            strcpy((char *) ppvr_search_info->filter_str, (char *)temp_query);
            ppvr_search_info->collapsing_group_mask = group_types_req;
            ppvr_search_info->search_req_type = req_type;
            status = DP_API_STATUS_OK;
        }
    }
    else if (req_type == SEARCH_REQ_TYPE_INDIVIDUAL_RES_ONLY)
    {
        PVR_LOG_INFO1(("PVR_SetGroupAndExpansionFilter: Only Individual results requested. No Grouping clause set."));
        status = DP_API_STATUS_OK;
    }
    else
    {
        PVR_LOG_INFO1(("PVR_SetGroupAndExpansionFilter: No Grouping/Expansion request set. Nothing to be done."));
        status = DP_API_STATUS_OK;
    }

    if (NULL != temp_query)
    {
        DP_Free(temp_query);
    }

    PVR_LOG_INFO1(("PVR_SetGroupAndExpansionFilter: Final Filter String: [%s] ",
        ppvr_search_info->filter_str));
    PVR_LOG_FN_EXIT(status);

    return status;
}

static XULONG GetXTVEventStatus(DP_PLANNER_RESULT_ELEM *result)
{
    XULONG event_status = XTV_EVENT_STATUS_UNKNOWN;
    XULONG booking_type = XTV_BOOKING_TYPE_UNKNOWN;
    DBP_BOOKING_DETAILS  booking_details;
    STATUS               stat = NOT_OK;
    XEVENT_STATUS     remind_status = E_XEVENT_STAT_ILLEGAL;
    XBOOL       is_remind = XFALSE                    ;
    XBOOL       is_record = XFALSE                    ;
    XBOOL       is_manual = XFALSE                    ;
    XULONG      xbooking_type = F_XBOOKING_TYPE_UNDEF     ;
    XBOOL       is_download = XFALSE                    ;
    XBOOL       is_auto_tune = XFALSE                    ;
    XCONTENT_STATUS         content_status          = E_XCONTENT_STATUS_ILLEGAL;
    XRECORD_BOOKING_STATUS  xrecord_booking_status  = E_XRECORD_BOOKING_STATUS_ILLEGAL;
    XBOOL       is_failed               = XFALSE;

    PVR_DECLARE_FUNCTION("AppendContentLocatorListFilter");

    is_record = (XBOOL) result->record_status;
    is_remind = (XBOOL) result->remind_status;
    xbooking_type = (XULONG) result->booking_type;
    is_manual = (XBOOL) result->is_manual_record;
    is_download = (XBOOL) result->is_download_event;
    is_auto_tune = (XBOOL) result->is_auto_tune;
    remind_status = result->xtv_event_status;
    is_failed = (XBOOL) result->is_failed;
    xrecord_booking_status = (XRECORD_BOOKING_STATUS) result->record_booking_status;
    content_status = (XCONTENT_STATUS) result->content_status;

    stat = PVRQUERY_Util_PopulateBookingDetails(is_remind,is_record,
                is_manual, is_download,is_auto_tune, (DBP_BOOKING_TYPE)xbooking_type, &booking_details );
    booking_type = booking_details.booking_type;

    switch(remind_status)
    {
        case E_XEVENT_STAT_REMIND:
            event_status = XTV_EVENT_REMIND_STATUS_REMIND;
            break;

        case E_XEVENT_STAT_REMINDED:
            event_status = XTV_EVENT_REMIND_STATUS_REMINDED;
            break;

        default:
            break;
    }

    if(event_status == XTV_EVENT_STATUS_UNKNOWN)
    {
        if(!((booking_type == XTV_BOOKING_TYPE_SCHEDULE_REMIND)  ||
                        (booking_type == XTV_BOOKING_TYPE_SCHEDULE_AUTO_TUNE_REMIND)  ||
                        (booking_type == XTV_BOOKING_TYPE_REMOTE_BOOK_REMIND)))
        {
            event_status = GetXTVEventRecordStatusFromParams(content_status,
                                                    xrecord_booking_status, is_failed);
        }
    }
    PVR_LOG_INFO3(("event_status: %d", event_status));
    return event_status;
}

static PPVR_RECORD_STATUS GetXTVEventRecordStatusFromParams( _in_ XCONTENT_STATUS content_status,
                                _in_ XRECORD_BOOKING_STATUS  xrecord_booking_status,
                                _in_ XBOOL                   is_failed)
{
    PVR_DECLARE_FUNCTION("GetXTVEventRecordStatusFromParams");

    PPVR_RECORD_STATUS record_status = PPVR_RECORD_STATUS_UNKNOWN;

    if (is_failed == XFALSE)
    {
        switch(xrecord_booking_status)
        {
            case E_XRECORD_BOOKING_STATUS_TO_RECORD:
            case E_XRECORD_BOOKING_STATUS_STARTING_RECORD:

                if (content_status == E_XCONTENT_STATUS_NO_CONTENT)
                {
                    record_status = PPVR_RECORD_STATUS_RECORD;
                }
                else if (content_status == E_XCONTENT_STATUS_ALL)
                {
                    record_status = PPVR_RECORD_STATUS_RECORDED;
                }
                else if (content_status == E_XCONTENT_STATUS_PARTIAL)
                {
                    record_status = PPVR_RECORD_STATUS_PARTIAL_RECORDED;
                }
                break;

            case E_XRECORD_BOOKING_STATUS_RECORDING:
            case E_XRECORD_BOOKING_STATUS_ENDING_RECORD:

                if (content_status == E_XCONTENT_STATUS_ALL)
                {
                    record_status = PPVR_RECORD_STATUS_RECORDING;
                }
                else  if (content_status == E_XCONTENT_STATUS_PARTIAL)
                {
                    record_status = PPVR_RECORD_STATUS_PARTIAL_RECORDING;
                }
                break;

            case E_XRECORD_BOOKING_STATUS_ENDED:

                if (content_status == E_XCONTENT_STATUS_ALL)
                {
                    record_status = PPVR_RECORD_STATUS_RECORDED;
                }
                else  if (content_status == E_XCONTENT_STATUS_PARTIAL)
                {
                    record_status = PPVR_RECORD_STATUS_PARTIAL_RECORDED;
                }
                break;

            default:
                PVR_LOG_INFO3(("Unknown Type xrecord_booking_status = %d", xrecord_booking_status));
                break;
        }
    }
    else
    {
        if ((xrecord_booking_status == E_XRECORD_BOOKING_STATUS_TO_RECORD)        ||
            (xrecord_booking_status == E_XRECORD_BOOKING_STATUS_STARTING_RECORD)  ||
            (xrecord_booking_status == E_XRECORD_BOOKING_STATUS_ENDED))
        {
            if (content_status == E_XCONTENT_STATUS_NO_CONTENT)
            {
                record_status = PPVR_RECORD_STATUS_FAILED;
            }
        }
    }
    return record_status;
}

ULONG PPVR_RetrieveResultCallbackForVirtualProp(void *user_data,
                                    int argc,
                                    char* argv,
                                    char** azColName)
{

    DBP_CONTENT_RES_PROP_VALUE *content_res_props = (DBP_CONTENT_RES_PROP_VALUE*)user_data;
    EMD_PLANNER_PROP_VIRTUAL vir_prop_index = argc;
    char    *endptr = NULL;
    ULONG status =0;
    USHORT  length = 0;

    PVR_DECLARE_FUNCTION("PPVR_RetrieveResultCallbackForVirtualProp");
    PVR_LOG_FN_ENTRY();

    /* Validation*/
    if (NULL == argv )
    {
        return status;
    }

    switch (vir_prop_index)
    {
        case EMD_PLANNER_PROP_VIRTUAL_GRP_COUNT:
        {
            *(content_res_props->integer_value) = strtoul(argv, &endptr, 0);
            PVR_LOG_INFO1(("PPVR_RetrieveResultCallbackForVirtualProp: vir_prop_index:[%d]  value::[%lu]",
                vir_prop_index, *(content_res_props->integer_value)));
        }
        break;

        case EMD_PLANNER_PROP_VIRTUAL_TITLE:
        {
            if (argv)
            {
                /* Unicode is not supported */
                APIStrLen((const UBYTE *)argv, &length);
                if (content_res_props->char_value.length < (ULONG)length)
                {
                    length = (USHORT)content_res_props->char_value.length;
                }

                APIStrnCpy(content_res_props->char_value.char_value, (const UBYTE *)argv, length);
            }
        }
        break;

        default:
            break;
    }

    PVR_LOG_FN_EXIT(status);

    return status;
}

/******************************************************************************
 *  Function Name : PPVR_RetrieveResultPrepareSqlStmt
 *****************************************************************************/
 /*!
 *  \brief          Prepare the sql query for SELECT and FROM clause for te collapsed list.
 *
 *  \param          DBO_PPVR_SEARCH_INFO*		ppvr_search_info
 *
 *  \return         SYSTEM_STATUS.
 *                   API success/failure status.
 *
 *****************************************************************************/
static SYSTEM_STATUS PPVR_RetrieveResultPrepareSqlStmt(
    DBO_PPVR_SEARCH_INFO*       ppvr_search_info, GSA_SORT_CRITERIA_LIST *sort_criteria)
{

    SYSTEM_STATUS           status = DP_API_STATUS_NOT_OK;
    BASIC_METADATA_INFO     *basic_metadata_info = NULL;
    GSA_GROUP_TYPE_FLAG     group_filter_set = GSA_GROUP_TYPE_UNDEF;
    UBYTE  * sql_query = NULL;
    ULONG    query_length = 0;
    ULONG    indx = 0;
    ULONG    virt_prop_indx = 0;
    DBP_CONTENT_REQ_PROP *select_props = NULL;
    UBYTE   *str = NULL;
    ULONG   str_max_length = PVR_QUERY_SIZE;
    ULONG  len = 0;
    BOOLEAN individual_group_elem_collapse = DBO_PLUGIN_GET_PPVR_INDIVIDUAL_ELEM_COLLAPSE_FLAG();
    ULONG group_type_map_emd_prop [][2] =   {
                                                {GSA_GROUP_TYPE_PRESENTATION,EMD_PLANNER_PROP_GRP_CONTENT_HASH_KEY},
                                                {GSA_GROUP_TYPE_SERIES, EMD_PLANNER_PROP_SERIES_ID},
                                                {GSA_GROUP_TYPE_SIGNUP, EMD_PLANNER_PROP_SIGNUP_HDL_ID},
                                                {GSA_GROUP_TYPE_SHOW, EMD_PLANNER_PROP_PDL_GROUP_ID}
                                            };
    UBYTE count = 0;

    PVR_DECLARE_FUNCTION("PPVR_RetrieveResultPrepareSqlStmt");
    PVR_LOG_FN_ENTRY();

    /* Validation*/
    if (NULL == ppvr_search_info )
    {
        status = DP_API_STATUS_INVALID_PARAMETER;
        return status;
    }

    str = (UBYTE *) DP_Malloc(str_max_length);
    if (NULL == str)
    {
        status = DP_API_STATUS_NOT_OK;
        return status;
    }
    else
    {
        memset(str, 0X00, str_max_length);
    }

    /* reset the filter string to prepare a new sql query */
    sql_query = ppvr_search_info->filter_str;
    memset(sql_query, 0, ppvr_search_info->filter_str_len);

    /* Clear it for fresh preparation than the one prepared in start start */
    sql_query[query_length] = '\0';
    basic_metadata_info = &(ppvr_search_info->basic_metadata_info);
    status = DP_API_STATUS_OK;

    /* This function will handle the string query preparation for 'collapsed" sorting
    *   the query string will be SELECT <prop_list> FROM <from_clause_query>
    *   SELECT <prop_list> FROM (SELECT <prop_list>, count(GpHashKy) as cnt FROM PLANNER WHERE GpHashKy NOT NULL AND <Uncollapsed Filter String> GROUP BY GpHashKy UNION
                               SELECT <prop-list>, 1 as cnt FROM PLANNER WHERE GpHashKy IS NULL AND <Uncollpased Filter String> )
    *
    */
    query_length += sprintf((char *)(sql_query + query_length), SQL_SELECT);

    /* prepare the properties list string */
    select_props = &(basic_metadata_info->content_request.content_req_prop);
    for (indx = 0; indx < select_props->num_props; indx++)
    {
        if (select_props->prop_id_list[indx]< EMD_PLANNER_PROP_MAX )
        {
            query_length += sprintf((char *)(sql_query + query_length), "%s%s",((0 != indx) ? "," : ""),
                                PVRDB_GetPropertyName(select_props->prop_id_list[indx]));
        }
        else
        {
            virt_prop_indx = ((select_props->prop_id_list[indx]) - (EMD_PLANNER_PROP_VIRTUAL_START + 1));

            query_length += sprintf((char *)(sql_query + query_length), "%s%s",((0 != indx) ? "," : ""),
                                (char*)g_ppvr_virtual_property_schema_prop[virt_prop_indx].column_name);
        }
    }

    /* */
    query_length += sprintf((char *)(sql_query + query_length), SQL_FROM);

    for ( ;count < (sizeof(group_type_map_emd_prop) / sizeof(group_type_map_emd_prop[0])); count++)
    {
        if ((ppvr_search_info->collapsing_group_mask & group_type_map_emd_prop[count][0]) == group_type_map_emd_prop[count][0])
        {
            /* Now to form the FROM CLAUSE */
            /*
             *(SELECT * FROM PLANNER WHERE GpHashKy NOT NULL GROUP BY GpHashKy UNION
                       SELECT *, 1 as cnt FROM PLANNER WHERE GpHashKy IS NULL)
             */
            if (group_filter_set != GSA_GROUP_TYPE_UNDEF)
            {
                len += sprintf((char *)(str + len), SQL_UNION);
            }

            /* prepare the properties list string */
            len += sprintf((char *)(str + len), SQL_SELECT);
            select_props = &(basic_metadata_info->content_request.content_req_prop);
            for (indx = 0; indx < select_props->num_props; indx++)
            {
                if (select_props->prop_id_list[indx]< EMD_PLANNER_PROP_MAX)
                {
                    len  += sprintf((char *)(str + len), "%s%s",((0 != indx) ? "," : ""),
                                        PVRDB_GetPropertyName(select_props->prop_id_list[indx]));
                }
                else
                {
                    if (EMD_PLANNER_PROP_VIRTUAL_TITLE == select_props->prop_id_list[indx])
                    {
                    /*Since CMDC source results are always getting stored to search db in UTF8 format it is required to store PPVR results too in UTF8 format.
                        to support alphabetic sorting inside aggregated search listing. Conversion to UTF8 is also required to support multiple EPG languages.*/
                        len += sprintf((char *)(str + len), "%s convertToUTF8(%s) As %s",
                                            ((0 != indx) ? "," : ""),
                                            DP_DB_GetPropertyName(PVRDB_DB_TYPE_PLANNER, EMD_PLANNER_PROP_TITLE),
                                            GBSEARCH_PLANNER_TITLE);
                    }
                    /* Virtual Props are appended separately in nested queries */
                }
            }

            /* count(GpHashKy) as cnt*/
            len += sprintf((char *)(str + len), ", count(%s)" SQL_AS "%s",
                           (char *)PVRDB_GetPropertyName(group_type_map_emd_prop[count][1]),
                           (char *)g_ppvr_virtual_property_schema_prop[VIR_PLANNER_PROP_GRP_COUNT_INDEX].column_name);

            /* FROM PLANNER */
            len += sprintf((char *)(str + len), SQL_FROM TABLE_PLANNER SQL_WHERE);

            len += SetGroupingClause(str+len, ppvr_search_info->uncollapsed_filter_str,
                                    group_type_map_emd_prop[count][0], sort_criteria, group_filter_set);

            group_filter_set |= group_type_map_emd_prop[count][0];
        }
    }

    /* Add the Ungrouping clause depending on the groups set if GROUP AND INDIVIDUAL results are requested */
    if (ppvr_search_info->search_req_type == SEARCH_REQ_TYPE_GROUP_AND_INIDIVIDUAL_RES)
    {
        if (group_filter_set != GSA_GROUP_TYPE_UNDEF)
        {
            /*UNION with next statement */
            len += sprintf((char *)(str + len),  " UNION ALL "  );
        }

        /* next query:
        * SELECT *, 1 as cnt FROM PLANNER WHERE GpHashKy IS NULL
        */

        /* prepare the properties list string */
        len += sprintf((char *)(str + len), SQL_SELECT);
        select_props = &(basic_metadata_info->content_request.content_req_prop);
        for (indx = 0; indx < select_props->num_props; indx++)
        {
            if (select_props->prop_id_list[indx]< EMD_PLANNER_PROP_MAX )
            {
                len  += sprintf((char *)(str + len), "%s%s",((0 != indx) ? "," : ""),
                                    PVRDB_GetPropertyName(select_props->prop_id_list[indx]));
            }
            else
            {
                if (EMD_PLANNER_PROP_VIRTUAL_TITLE == select_props->prop_id_list[indx])
                {
                    len += sprintf((char *)(str + len), "%s convertToUTF8(%s) As %s",
                                        ((0 != indx) ? "," : ""),
                                        DP_DB_GetPropertyName(PVRDB_DB_TYPE_PLANNER, EMD_PLANNER_PROP_TITLE),
                                        GBSEARCH_PLANNER_TITLE);
                }
                /* Virtual Props are appended separately in nested queries */
            }
        }
        if(individual_group_elem_collapse)
        {
            /* 0 as cnt - hardcoded to be compatible with previous query*/
            len += sprintf((char *)(str + len), ", 0" SQL_AS "%s",
                              (char *)  g_ppvr_virtual_property_schema_prop[VIR_PLANNER_PROP_GRP_COUNT_INDEX].column_name );
        }
        else
        {
            len += sprintf((char *)(str + len), ", 1" SQL_AS "%s",
                              (char *)  g_ppvr_virtual_property_schema_prop[VIR_PLANNER_PROP_GRP_COUNT_INDEX].column_name );
        }
        /* FROM PLANNER */
        len += sprintf((char *)(str + len),
                                            SQL_FROM TABLE_PLANNER );

        /* WHERE CLAUSE */
        len += sprintf((char *)(str + len),
                                            SQL_WHERE );

        len += SetUnGroupingClause(str+len, ppvr_search_info->uncollapsed_filter_str, group_filter_set);
    }
    /* Encapsulate the Grouping and Ungrouping queries within  the outer query */
    query_length += sprintf((char *)(sql_query + query_length),
                            " %s %s %s", SQL_OPEN_PARENTHESIS, str, SQL_CLOSE_PARENTHESIS);

    /* Assign filter str to sql str and make filter str null so that we dont 'prepare' sql string again */
    ppvr_search_info->sql_str = ppvr_search_info->filter_str;
    ppvr_search_info->filter_str = NULL;

    if (NULL != str)
    {
        DP_Free(str);
    }

    PVR_LOG_INFO1(("PPVR_RetrieveResultPrepareSqlStmt: query_string:[%s] length:[%lu]", sql_query, query_length));
    PVR_LOG_FN_EXIT(status);

    return status;
}

/* As per the OSN requirement, title name of collapsed series recorded contents should
 * be the last recorded one, so based on the sort criteria given to get the recorded list
 * deciding the sort order for getting collapsed event title
 */
static GSA_SORT_ORDER GetSortOrderTypeForCollapsing(GSA_SORT_CRITERIA_LIST *sort_criteria)
{
    UBYTE sort_count = 0;
    GSA_SORT_ORDER sort_order = GSA_SORT_ORDER_ASCENDING;

    if (NULL != sort_criteria)
    {
        for (;sort_count < sort_criteria->num_sort_criterion; sort_count++)
        {
            /* Checking field_type to 'GSA_RESULT_SORT_FIELD_START_TIME' added based on the
             * sorting type given for 'Recorded' tab of planner, which can be removed and can make it
             * common for other screens as well if required.
             */
            if ((sort_criteria->criteria[sort_count].field_type == GSA_RESULT_SORT_FIELD_START_TIME) &&
                (sort_criteria->criteria[sort_count].order_type == GSA_SORT_ORDER_DESCENDING))
            {
                sort_order = GSA_SORT_ORDER_DESCENDING;
                break;
            }
        }
    }
    return sort_order;
}

static int SetGroupingClause (UBYTE *sql_string, UBYTE *ungrouped_filter, GSA_GROUP_TYPE_FLAG group_type,
    GSA_SORT_CRITERIA_LIST *sort_criteria, ULONG groups_set)
{
    int query_len = 0;

    PVR_DECLARE_FUNCTION("SetGroupingClause");
    PVR_LOG_FN_ENTRY();

    PVR_LOG_INFO1(("SetGroupingClause: Group Filter already set: %d", groups_set));

    switch(group_type)
    {
        case GSA_GROUP_TYPE_PRESENTATION:

            /* Grouping query:  SERIES-ID IS NULL AND GP-Hash-Key NOT NULL AND <Ungrouped_filter> GROUP BY Gp-Hash-key */
            query_len = sprintf((char*) sql_string, "((%s=%d OR %s IS NULL) AND %s NOT NULL AND %s)%s%s,%s ",
                                    PVRDB_GetPropertyName(EMD_PLANNER_PROP_SERIES_ID),
                                    INVALID_SERIES_ID,
                                    PVRDB_GetPropertyName(EMD_PLANNER_PROP_SERIES_ID),
                                    PVRDB_GetPropertyName(EMD_PLANNER_PROP_GRP_CONTENT_HASH_KEY),
                                    ungrouped_filter,
                                    SQL_GROUPBY,
                                    PVRDB_GetPropertyName(EMD_PLANNER_PROP_GRP_CONTENT_HASH_KEY),
                                    PVRDB_GetPropertyName(EMD_PLANNER_PROP_GROUP_TYPE));
            /* Grouping query: GP-Hash-Key NOT NULL AND <Ungrouped_filter> GROUP BY Gp-Hash-key */
            /* */

            break;

        case GSA_GROUP_TYPE_SERIES:
            /*
                 GROUP_OPTION   BType   SrsId   Handle  Row     GpHsKy
                ------------------------------------------------------

                Recording       1       Null    Null    Null    Null

                TBR Once        1       Null    Null    Null    Null

                TBR Reccur      2       Null    3       4       Null

                Series Once     1       181     Null    Null    Null

                Series Recc     258     181     1       249     Null

                PDL Recc        260     181     Null    Null    9AB76

             */

            if (groups_set & GSA_GROUP_TYPE_SIGNUP == GSA_GROUP_TYPE_SIGNUP)
            {
                query_len = sprintf((char*) sql_string, "((%s IS NULL OR %s IS %d) AND (%s NOT NULL AND %s>0) AND %s)%s%s ",
                                    PVRDB_GetPropertyName(EMD_PLANNER_PROP_SIGNUP_HDL_ID),
                                    PVRDB_GetPropertyName(EMD_PLANNER_PROP_SIGNUP_HDL_ID),
                                    DBP_INVALID_SIGNUP_ID,
                                    PVRDB_GetPropertyName(EMD_PLANNER_PROP_SERIES_ID),
                                    PVRDB_GetPropertyName(EMD_PLANNER_PROP_SERIES_ID),
                                    ungrouped_filter,
                                    SQL_GROUPBY,
                                    PVRDB_GetPropertyName(EMD_PLANNER_PROP_SERIES_ID));
            }
            else
            {
                query_len = sprintf((char*) sql_string, "((%s NOT NULL AND %s>0) AND %s)%s%s ",
                                    PVRDB_GetPropertyName(EMD_PLANNER_PROP_SERIES_ID),
                                    PVRDB_GetPropertyName(EMD_PLANNER_PROP_SERIES_ID),
                                    ungrouped_filter,
                                    SQL_GROUPBY,
                                    PVRDB_GetPropertyName(EMD_PLANNER_PROP_SERIES_ID));
            }
 
            /* Grouping query: SERIES_ID NOT NULL AND <Ungrouped_filter> GROUP BY SERIES_ID */
            if (GSA_SORT_ORDER_ASCENDING == GetSortOrderTypeForCollapsing(sort_criteria))
            {
                /* OSN project has requirement to display Series Title as Title of the first booked episode of series.
                * Query is modified accordingly  Appending string <HAVING MIN(PRGID)>*/
                query_len += sprintf((char*) (sql_string + query_len), " %s(%s)",
                                    SQL_HAVING SQL_MIN,
                                    PVRDB_GetPropertyName(EMD_PLANNER_PROP_PROGRAMID));
            }
            break;

        case GSA_GROUP_TYPE_SIGNUP:
            /* Grouping query: ((SERIES_ID IS NULL) OR (SERIES_ID = INVALID_SERIES_ID)) AND (GROUP IS NULL) AND (SIGNUP NOT NULL)
             * AND SIGNUP IS VALID) AND <Ungrouped_filter> GROUP BY SIGNUP_ID
             * EMD_PLANNER_PROP_SIGNUP_HDL_ID is common for all Series */
            /* */
            if ((groups_set & GSA_GROUP_TYPE_SERIES) == GSA_GROUP_TYPE_SERIES)
            {
                query_len = sprintf((char*) sql_string, "(((%s IS NULL) OR (%s = %d)) AND (%s NOT NULL) AND (%s!=%d) AND %s)%s%s ",
                                    PVRDB_GetPropertyName(EMD_PLANNER_PROP_SERIES_ID),
                                    PVRDB_GetPropertyName(EMD_PLANNER_PROP_SERIES_ID),
                                    INVALID_SERIES_ID,
                                    PVRDB_GetPropertyName(EMD_PLANNER_PROP_SIGNUP_HDL_ID),
                                    PVRDB_GetPropertyName(EMD_PLANNER_PROP_SIGNUP_HDL_ID),
                                    DBP_INVALID_SIGNUP_ID,
                                    ungrouped_filter,
                                    SQL_GROUPBY,
                                    PVRDB_GetPropertyName(EMD_PLANNER_PROP_SIGNUP_HDL_ID));
            }
            else
            {
                query_len = sprintf((char*) sql_string, "((%s NOT NULL) AND (%s!=%d) AND %s)%s%s ",
                                    PVRDB_GetPropertyName(EMD_PLANNER_PROP_SIGNUP_HDL_ID),
                                    PVRDB_GetPropertyName(EMD_PLANNER_PROP_SIGNUP_HDL_ID),
                                    DBP_INVALID_SIGNUP_ID,
                                    ungrouped_filter,
                                    SQL_GROUPBY,
                                    PVRDB_GetPropertyName(EMD_PLANNER_PROP_SIGNUP_HDL_ID));
            }
            break;

        case GSA_GROUP_TYPE_SHOW:

            query_len = sprintf((char*) sql_string, "(%s NOT NULL AND (%s=%d OR %s=%d) AND %s)%s%s ",
                                PVRDB_GetPropertyName(EMD_PLANNER_PROP_GRP_CONTENT_HASH_KEY),
                                PVRDB_GetPropertyName(EMD_PLANNER_PROP_GROUP_TYPE),
                                GSA_GROUP_TYPE_SHOW,
                                PVRDB_GetPropertyName(EMD_PLANNER_PROP_GROUP_TYPE),
                                GSA_GROUP_TYPE_SERIES,
                                ungrouped_filter,
                                SQL_GROUPBY,
                                PVRDB_GetPropertyName(EMD_PLANNER_PROP_GRP_CONTENT_HASH_KEY));
            break;
        default:

            PVR_LOG_INFO1(("SetGroupingClause: Unhandled Group Type: %d", group_type));
            break;
    }

    return query_len;
}

static int SetUnGroupingClause (UBYTE *sql_string, UBYTE *ungrouped_filter, GSA_GROUP_TYPE_FLAG group_filter_set)
{
    int query_len = 0;

    if ((group_filter_set & GSA_GROUP_TYPE_PRESENTATION) == GSA_GROUP_TYPE_PRESENTATION)
    {
        query_len += sprintf((char*) ( sql_string+query_len), "%s IS NULL AND ",
        PVRDB_GetPropertyName(EMD_PLANNER_PROP_GRP_CONTENT_HASH_KEY));
    }

    if (( group_filter_set &GSA_GROUP_TYPE_SERIES) == GSA_GROUP_TYPE_SERIES)
    {
        /* ((SERIES_ID = INVALID_SERIES_ID) OR (SERIES_ID IS NULL))*/
        query_len += sprintf((char*) (sql_string+query_len), "(%s=%d OR %s IS NULL) AND ",
        PVRDB_GetPropertyName(EMD_PLANNER_PROP_SERIES_ID),
        INVALID_SERIES_ID,
        PVRDB_GetPropertyName(EMD_PLANNER_PROP_SERIES_ID));
    }

    if ((group_filter_set &GSA_GROUP_TYPE_SIGNUP) == GSA_GROUP_TYPE_SIGNUP)
    {
            query_len += sprintf((char*) (sql_string+query_len), "(%s IS NULL OR %s=%d) AND ",
                PVRDB_GetPropertyName(EMD_PLANNER_PROP_SIGNUP_HDL_ID),
                PVRDB_GetPropertyName(EMD_PLANNER_PROP_SIGNUP_HDL_ID),
                DBP_INVALID_SIGNUP_ID);
    }

    /* Other combinaitons of Groups-set need to be handled */
    if ((group_filter_set & GSA_GROUP_TYPE_SHOW) == GSA_GROUP_TYPE_SHOW)
    {
        query_len += sprintf((char*) ( sql_string+query_len), "(%s IS NULL OR %s=%d) AND ",
        PVRDB_GetPropertyName(EMD_PLANNER_PROP_GROUP_TYPE),
        PVRDB_GetPropertyName(EMD_PLANNER_PROP_GROUP_TYPE),
        GSA_GROUP_TYPE_PRESENTATION);
    }
    query_len += sprintf((char*) (sql_string+query_len), "%s  ",
    ungrouped_filter);

    return query_len;
}

/******************************************************************************
 *  Function Name : PPVR_SetGroupProperty
 *****************************************************************************/
 /*!
 *  \brief          Set the group type and the group title.
 *
 *  \param          GSA_GROUP_TYPE_FLAG     collapsing_group_mask,DP_PLANNER_RESULT_ELEM *     result_element
 *
 *  \return         SYSTEM_STATUS.
 *                   API success/failure status.
 *
 *****************************************************************************/
static SYSTEM_STATUS PPVR_SetGroupProperty (   DBO_PPVR_SEARCH_INFO *ppvr_search_info,
    DP_PLANNER_RESULT_ELEM *     result_element)
{
    UBYTE *temp_query                               = NULL;
    DBP_CONTENT_REQUEST content_request             = INITIALIZE_DBP_CONTENT_REQUEST;
    DBP_CONTENT_RESULT content_result               = INITIALIZE_DBP_CONTENT_RESULT;
    EMD_PLANNER_PROP pvr_prop_id[2]                 = {EMD_PLANNER_PROP_GRP_TITLE,EMD_PLANNER_PROP_PDL_GROUP_ID};
    EMD_PLANNER_PROP pvr_prop_signup_id[1]          = {EMD_PLANNER_PROP_SIGNUP_HDL_ID};
    DBP_CONTENT_RES_PROP_VALUE ppvr_result_prop[2]  =
                                    {INITIALIZE_DBP_CONTENT_RES_PROP_VALUE,INITIALIZE_DBP_CONTENT_RES_PROP_VALUE};
    DBP_CONTENT_RES_PROP_VALUE ppvr_signup_id_result_prop[1]  =
                                    {INITIALIZE_DBP_CONTENT_RES_PROP_VALUE};
    DBP_SIGNUP_CONTENT_REQUEST sign_up_content_request  = INITIALIZE_DBP_SIGNUP_CONTENT_REQUEST;
    GSA_GROUP_TYPE_FLAG collapsing_group_mask       = ppvr_search_info->collapsing_group_mask;
    DBP_CONTENT_REQUEST_RESULT req_res              = INITIALIZE_DBP_CONTENT_REQUEST_RESULT;
    DBP_CONTENT_PROPERTY update_prop[1]             = {INITIALIZE_DBP_CONTENT_PROPERTY};
    LONG query_index = 0;
    ULONG status = DP_API_STATUS_OK;

    PVR_DECLARE_FUNCTION("PPVR_SetGroupProperty");
    PVR_LOG_FN_ENTRY();

    PVR_LOG_INFO1(("PPVR_SetGroupProperty: Entered "));

    PVR_LOG_INFO1(("PPVR_SetGroupProperty: collapsing_group_mask is: %d",collapsing_group_mask));

    if (result_element == NULL)
    {
        status = DP_API_STATUS_INVALID_PARAMETER;
        return status;
    }

    /* Memory allocation for temporary query being formed */
    temp_query = DP_Malloc(PVR_QUERY_SIZE);

    if (NULL != temp_query)
    {
        memset(temp_query,0,PVR_QUERY_SIZE);
    }
    else
    {
        status = DP_API_STATUS_NO_MEMORY;
    }

        /* Set Group Type for Series & PDL Events*/
    if ((((collapsing_group_mask & GSA_GROUP_VIDEO_TYPE_FLAG_SERIES) == GSA_GROUP_VIDEO_TYPE_FLAG_SERIES) &&
         (result_element->series_id != INVALID_SERIES_ID)) &&
         ((collapsing_group_mask & GSA_GROUP_VIDEO_TYPE_FLAG_PRESENTATION) == GSA_GROUP_VIDEO_TYPE_FLAG_PRESENTATION))
    {
        /*If query is with Group ID & Series ID then result can have the Group Title as NULL
        (if the last event has only Series ID). This needs a query to get the valid Group title
         for the given series ID*/
         PVR_LOG_INFO1(("PPVR_SetGroupProperty: Inside GSA_GROUP_VIDEO_TYPE_FLAG_SERIES Series ID is: %d",
                        result_element->series_id));
         if ((strlen((char*)result_element->group_id) == 0) && (NULL != temp_query))
         {
            ppvr_result_prop[0].char_value.char_value     = result_element->group_title;
            ppvr_result_prop[0].char_value.length           = MAX_GROUP_TITLE_STRING_LEN;
            ppvr_result_prop[1].char_value.char_value     = result_element->group_id;
            ppvr_result_prop[1].char_value.length            = MAX_GROUP_ID_LENGTH;
            /* do query to get Group Title with series ID*/
            /* Initialize the request properties */
            content_request.content_req_prop.num_props  = 2;
            content_request.content_req_prop.prop_id_list = (ULONG *) pvr_prop_id;
            content_request.num_of_req_results               = 1;

            /* query: GROUP-ID NOT NULL AND SERIES-ID =  <series_id>  AND <uncollapsed_filter_str> */
            query_index += sprintf((char *)&temp_query[query_index], " %s NOT NULL AND %s = %lu AND %s ",
                                           PVRDB_GetPropertyName(EMD_PLANNER_PROP_PDL_GROUP_ID),
                                           PVRDB_GetPropertyName(EMD_PLANNER_PROP_SERIES_ID),
                                           result_element->series_id,
                                           ppvr_search_info->uncollapsed_filter_str);
            content_request.filter_str = temp_query;
            PVR_LOG_INFO1(("PPVR_SetGroupProperty: filter_str is: %s ", temp_query));

            /* Initialize the result properties */
            content_result.content_res_props = (DBP_CONTENT_RES_PROP_VALUE*)&ppvr_result_prop;

            status =  DBP_GetContent(&content_request,&content_result);
            PVR_LOG_INFO1(("PPVR_SetGroupProperty: num_of_results_filled : %d, group_title: %s ",
                            content_result.num_of_results_filled,
                            content_result.content_res_props->char_value.char_value));
            /*For both XTV and PDL events*/
            if (content_result.num_of_results_filled > 0)
            {
                result_element->group_type = GSA_GROUP_VIDEO_TYPE_FLAG_SERIES |
                                             GSA_GROUP_VIDEO_TYPE_FLAG_PRESENTATION;
            }
            /* For only XTV events set Group Type*/
            else
            {
                result_element->group_type = GSA_GROUP_VIDEO_TYPE_FLAG_SERIES;
            }

         }
         /* When group ID is valid set Group Type*/
         else
         {
             result_element->group_type = GSA_GROUP_VIDEO_TYPE_FLAG_SERIES |
                                             GSA_GROUP_VIDEO_TYPE_FLAG_PRESENTATION;
             /* Query to get the Signup-Id when Signup-Id is invalid, */
             if (DBP_INVALID_SIGNUP_ID == result_element->signup_id)
             {
                 ppvr_signup_id_result_prop[0].integer_value = &(result_element->signup_id);
                 content_request.content_req_prop.num_props = 1;
                 content_request.content_req_prop.prop_id_list = (ULONG *) pvr_prop_signup_id;
                 content_request.num_of_req_results = 1;
                 /* query: SIGN-UP-ID NOT NULL AND SERIES-ID =  <series_id>  AND <uncollapsed_filter_str> */
                 query_index += sprintf((char *)&temp_query[query_index], " %s NOT NULL AND %s = %lu AND %s ",
                                            PVRDB_GetPropertyName(EMD_PLANNER_PROP_SIGNUP_HDL_ID),
                                            PVRDB_GetPropertyName(EMD_PLANNER_PROP_SERIES_ID),
                                            result_element->series_id,
                                            ppvr_search_info->uncollapsed_filter_str);
                 content_request.filter_str = temp_query;
                 PVR_LOG_INFO1(("PPVR_SetGroupProperty: sign up id filter_str is: %s ", temp_query));
                 content_result.content_res_props = (DBP_CONTENT_RES_PROP_VALUE*)&ppvr_signup_id_result_prop;
                 status =  DBP_GetContent(&content_request,&content_result);
                 PVR_LOG_INFO1(("PPVR_SetGroupProperty: Signup-Id : %d, Signup-Id query status : %d ",
                                             result_element->signup_id,status));
             }
        }
    }

    /* Set Group Type for SignUP Events*/
    if (((GSA_GROUP_VIDEO_TYPE_FLAG_SIGNUP == (collapsing_group_mask & GSA_GROUP_VIDEO_TYPE_FLAG_SIGNUP)) ||
        (GSA_GROUP_VIDEO_TYPE_FLAG_SERIES == (collapsing_group_mask & GSA_GROUP_VIDEO_TYPE_FLAG_SERIES))) &&
        (DBP_INVALID_SIGNUP_ID != result_element->signup_id) &&
        (NULL != temp_query))
    {
        req_res.request = &sign_up_content_request;
        req_res.result = &content_result;
        sign_up_content_request.db_type = PVRDB_DB_TYPE_SIGNUP;
        sign_up_content_request.filter_content.content_property = &update_prop[0];

        DBP_UPDATE_INT_CONTENT_PROP(update_prop, EMD_SIGNUP_PROP_AUTO_ID,
            result_element->signup_id, sign_up_content_request.filter_content.num_of_properties);

        status = DBP_GetContentCountEx(&req_res);

        /* Must to confirm active record and set the flag */
        if ((DP_API_STATUS_OK == status) && (content_result.num_of_results_filled > 0) && (result_element->series_id != INVALID_SERIES_ID))
        {
            /* Group type is set as sign-up, series group flag is removed. */
            result_element->group_type |= GSA_GROUP_VIDEO_TYPE_FLAG_SERIES;
            result_element->group_type &= (~GSA_GROUP_VIDEO_TYPE_FLAG_SIGNUP);
        }
        else if ((DP_API_STATUS_OK == status) && (content_result.num_of_results_filled > 0) /* && Series_id Invalid*/ )
        {
            /* Based on Signup handle its concluded as Recurrence of records i.e., TBR */
            result_element->group_type |= GSA_GROUP_VIDEO_TYPE_FLAG_SIGNUP;
            result_element->group_type &= (~GSA_GROUP_VIDEO_TYPE_FLAG_SERIES);
        }
        else
        {
            PVR_LOG_INFO1(("This is not a sign-up group. status[%u] Group type[%d] count[%d]",
                status, result_element->group_type, content_result.num_of_results_filled ));
            status = DP_API_STATUS_OK;
        }
    }

    PPVR_PopulateGroupTitleName(result_element);
    PopulateGroupLockStatus(temp_query, ppvr_search_info, result_element);

    if (NULL != temp_query)
    {
        DP_Free(temp_query);
    }

    return status;
}
/******************************************************************************
 *  Function Name : PPVR_PopulateGroupTitleName
 *****************************************************************************/
 /*!
 *  \brief          poluate the group string title from title string.
 *
 *  \param          GSA_GROUP_TYPE_FLAG     collapsing_group_mask,
 *
 *  \return         SYSTEM_STATUS.
 *                   API success/failure status.
 *
 *****************************************************************************/

static SYSTEM_STATUS PPVR_PopulateGroupTitleName (    DP_PLANNER_RESULT_ELEM *     result_element)
{
    ULONG    status =DP_API_STATUS_OK;
    USHORT  length = 0;
    USHORT group_title_len = 0;

    PVR_DECLARE_FUNCTION("PPVR_PopulateGroupTitleName");
    PVR_LOG_FN_ENTRY();

    if (result_element == NULL)
    {
            PVR_LOG_INFO1(("PPVR_PopulateGroupTitleName:result_element is NULL"));
            status = DP_API_STATUS_INVALID_PARAMETER;
            return status;
    }
    /* For Group Events the result_element will hav valid group_title. But for Series or Signup alone events,title is considered as Group Title*/
    if ((((result_element->group_type & GSA_GROUP_VIDEO_TYPE_FLAG_SIGNUP) == GSA_GROUP_VIDEO_TYPE_FLAG_SIGNUP)||
         ((result_element->group_type & GSA_GROUP_VIDEO_TYPE_FLAG_SERIES) == GSA_GROUP_VIDEO_TYPE_FLAG_SERIES)) &&
         ((result_element->group_type & GSA_GROUP_VIDEO_TYPE_FLAG_PRESENTATION) != GSA_GROUP_VIDEO_TYPE_FLAG_PRESENTATION) &&
         ((result_element->group_type & GSA_GROUP_VIDEO_TYPE_FLAG_SHOW) != GSA_GROUP_VIDEO_TYPE_FLAG_SHOW))

    {
        APIStrLen(result_element->group_title, &group_title_len);
        if (group_title_len <= 1)
        {
            APIStrLen(result_element->title,&length);
            memcpy((char *)result_element->group_title, result_element->title,length);
        }
    }
    PVR_LOG_INFO1(("PPVR_PopulateGroupTitleName:group_title is:  %s",result_element->group_title));

    return status;

}

/******************************************************************************
 *  Function Name : PopulateGroupLockStatus
 *****************************************************************************/
 /*!
 *  \brief          poluate the group lock status based on a query - with series id and iskeep status.
 *
 *  \param         UBYTE    *temp_query, - query string
 *	 DBO_PPVR_SEARCH_INFO *ppvr_search_info =
 *     DP_PLANNER_RESULT_ELEM *     result_element
 *
 *  \return         SYSTEM_STATUS.
 *                   API success/failure status.
 *
 *****************************************************************************/
static SYSTEM_STATUS PopulateGroupLockStatus (  UBYTE    *temp_query,
                                                DBO_PPVR_SEARCH_INFO *ppvr_search_info,
                                                DP_PLANNER_RESULT_ELEM *     result_element)
{
    ULONG  status = DP_API_STATUS_OK;
    EMD_PLANNER_PROP                 pvr_prop_id[1] = {EMD_PLANNER_PROP_KEEP_FLAG};
    DBP_CONTENT_RES_PROP_VALUE  ppvr_result_prop[1] = {INITIALIZE_DBP_CONTENT_RES_PROP_VALUE};
    DBP_CONTENT_REQUEST             content_request = INITIALIZE_DBP_CONTENT_REQUEST;
    DBP_CONTENT_RESULT                content_result= INITIALIZE_DBP_CONTENT_RESULT;
    LONG                               query_index  = 0;
    ULONG                               id          = INVALID_SERIES_ID;
    EMD_PLANNER_PROP                 filter_prop_id = EMD_PLANNER_PROP_MAX;


    PVR_DECLARE_FUNCTION("PopulateGroupLockStatus");

    if ((result_element == NULL) || (temp_query == NULL))
    {
        status = DP_API_STATUS_INVALID_PARAMETER;
    }

    /* to prepare and populate lock_status only for series/sign-up, group_id is 0 for series and signup */
    if ((status == DP_API_STATUS_OK) &&
        ((result_element->series_id != INVALID_SERIES_ID) ||
        (result_element->signup_id != DBP_INVALID_SIGNUP_ID)))
    {
        result_element->lock_status = 0; /* is_resident */

        ppvr_result_prop[0].integer_value = &(result_element->lock_status);

        /* Initialize the request properties */
        content_request.content_req_prop.num_props      = 1;
        content_request.content_req_prop.prop_id_list   = (ULONG *) pvr_prop_id;
        content_request.num_of_req_results              = 1;

        if (result_element->series_id != INVALID_SERIES_ID)
        {
            id = result_element->series_id;
            filter_prop_id = EMD_PLANNER_PROP_SERIES_ID;
        }
        else
        {
            id = result_element->signup_id;
            filter_prop_id = EMD_PLANNER_PROP_SIGNUP_HDL_ID;
        }

        /* Grouping query:  GROUP-ID NOT NULL AND SERIES-ID =  <series_id>  AND <uncollapsed_filter_str> */
        query_index += sprintf((char *)&temp_query[query_index], " %s = %lu AND %s = %d AND %s ",
                                       PVRDB_GetPropertyName(filter_prop_id), id,
                                       PVRDB_GetPropertyName(EMD_PLANNER_PROP_KEEP_FLAG), TRUE,
                                       ppvr_search_info->uncollapsed_filter_str);

        content_request.filter_str = temp_query;
        PVR_LOG_INFO1(("PPVR_SetGroupProperty: filter_str is: %s ", temp_query));
        /* Initialize the result properties */
        content_result.content_res_props = (DBP_CONTENT_RES_PROP_VALUE*)&ppvr_result_prop;

        status =  DBP_GetContent(&content_request,&content_result);
        PVR_LOG_INFO1(("PopulateGroupLockStatus: num_of_results_filled : %d, lock_status: %d ",
            content_result.num_of_results_filled,result_element->lock_status));
    }
    return status;
}

void MatchJumpLocator(DBO_SEARCH_PLUGIN_INFO *plugin_info, ULONG result_count, ULONG *match_index)
{
    PVR_DECLARE_FUNCTION("MatchJumpLocator");

    SYSTEM_STATUS                   status = DP_API_STATUS_NOT_OK;
    DBO_SEARCH_REQ_SESSION          *session_info = NULL;
    DBO_PPVR_SEARCH_INFO            *ppvr_search_info = NULL;
    DBO_SEARCH_PLUGIN_INTERNAL      *plugin_internal = NULL;
    GLOBAL_SEARCH_FILTER            *gs_filter = NULL;
    ULONG                           query_length = 0;
    ULONG                           temp_query_length  = 0U;
    UBYTE                           *temp_filter_str;
    MATCH_PROPS                     *p_match_props = NULL;
    MATCH_PROPS                     *p_temp_match_props = NULL;
    DBP_CONTENT_REQUEST             content_request = INITIALIZE_DBP_CONTENT_REQUEST;
    DBP_CONTENT_RESULT              content_result = INITIALIZE_DBP_CONTENT_RESULT;
    EMD_PLANNER_PROP                pvr_prop_id[3] = {EMD_PLANNER_PROP_PROGRAMID, EMD_PLANNER_PROP_SERIES_ID, EMD_PLANNER_PROP_GRP_CONTENT_HASH_KEY};
    DBP_CONTENT_RES_PROP_VALUE      *ppvr_result_prop = NULL;
    ULONG                           num_of_elements = MATCH_JUMP_LOCATOR_LIMIT;
    ULONG                           offset = 0;
    USHORT                          list_index = 0;
    CU_CONTENT_TYPE                 type     = CU_CONTENT_TYPE_INVALID;
    CU_CONTENT_SOURCE               source   = CU_CONTENT_SOURCE_INVALID;
    STATUS                          mw_status = ERROR;
    ULONG                           series_id = INVALID_SERIES_ID;
    unsigned char                   group_id[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = {0};
    ULONG                           group_hash_key = 0;
    ULONG                           prog_id = DBP_INVALID_PROGRAM_ID;
    USHORT                          res_list_index = 0;
    BOOLEAN                         break_loop = false;

    if ((plugin_info != NULL)&& (match_index != NULL))
    {
        plugin_internal = &(plugin_info->dbo_plugin_internal);
        session_info = plugin_info->dbo_plugin_internal.session_info;
        ppvr_search_info = &(plugin_internal->plugin.ppvr_search_info);
        gs_filter = &(session_info->filter.gs_filter);

        /*For the very first time while retrieving the results if the result count is less than
                MATCH_JUMP_LOCATOR_LIMIT then it will query only for result_count value but
                if the result_count is more than MATCH_JUMP_LOCATOR_LIMIT then it will query in
                set of MATCH_JUMP_LOCATOR_LIMIT*/
        if (num_of_elements > result_count)
        {
            num_of_elements = result_count;
        }

        temp_filter_str = DP_Malloc(PVR_QUERY_SIZE);
        strcpy((char *)temp_filter_str, (const char*)ppvr_search_info->filter_str);

        query_length = strlen((const char*)temp_filter_str);
        temp_query_length  = query_length;

        /* ORDER BY clause */
        PVRSEARCH_UTIL_AppendSortCriteria(plugin_internal, &temp_query_length, temp_filter_str);

        /* Initialize the request properties */
        content_request.content_req_prop.num_props = 3;
        content_request.content_req_prop.prop_id_list = (ULONG *)pvr_prop_id;
        content_request.filter_str = temp_filter_str;
        content_request.num_of_req_results = num_of_elements;

        /* Initialize the result properties */
        p_match_props = DP_Malloc(sizeof(MATCH_PROPS) * num_of_elements);
        ppvr_result_prop = DP_Malloc((sizeof (DBP_CONTENT_RES_PROP_VALUE) * 3 * num_of_elements));
        p_temp_match_props = p_match_props;
        for (list_index = 0; list_index < (num_of_elements * 3); list_index++)
        {
            ppvr_result_prop[list_index].integer_value = &(p_temp_match_props->prog_id);
            ppvr_result_prop[++list_index].integer_value = &(p_temp_match_props->series_id);
            ppvr_result_prop[++list_index].integer_value = &(p_temp_match_props->gp_hash_key);
            ++p_temp_match_props;
        }
        content_result.content_res_props = ppvr_result_prop;

        CU_GetContentType(gs_filter->jump_locator.content_identifier,&type);
        CU_GetContentSource(gs_filter->jump_locator.content_identifier,&source);

        if((CU_CONTENT_TYPE_GROUP == type) && (CU_CONTENT_SOURCE_LOCAL == source))
        {
            mw_status = CU_GetContentReference(
                                (UBYTE *)gs_filter->jump_locator.content_identifier,
                                CU_GET_REF_TYPE_SERIES_ID,
                                (void*)&series_id,
                                sizeof(ULONG));

            mw_status |= CU_GetContentReference(
                                (UBYTE *)gs_filter->jump_locator.content_identifier,
                                CU_GET_REF_TYPE_GROUP_ID,
                                group_id,
                                MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
            group_hash_key = DB_UTIL_GetHash((const char *)group_id);
        }
        else if ((CU_CONTENT_TYPE_PVR == type) && (CU_CONTENT_SOURCE_LOCAL == source))
        {
            mw_status = CU_GetContentReference(
                                (UBYTE *)gs_filter->jump_locator.content_identifier,
                                CU_GET_REF_TYPE_PROGRAM_ID,
                                (void*)&prog_id,
                                sizeof(ULONG));
        }

        if (mw_status == OK)
        {
            while (break_loop == false)
            {
                memset(p_match_props,0,(sizeof(MATCH_PROPS) * num_of_elements));
#ifdef ENABLE_LP64_SUPPORT
                memset((temp_filter_str + temp_query_length),0, (size_t)(PVR_QUERY_SIZE - temp_query_length));
#else
                memset((temp_filter_str + temp_query_length),0, sizeof(PVR_QUERY_SIZE - temp_query_length));
#endif
                /* Appending LIMIT and OFFSET */
                sprintf((char *)(temp_filter_str + temp_query_length), " LIMIT %lu OFFSET %lu",
                                                num_of_elements, offset);

                status =  DBP_GetContent(&content_request,&content_result);
                PVR_LOG_INFO1(("MatchJumpLocator: num_of_results_filled : %d, group_title: %s ",
                    content_result.num_of_results_filled,content_result.content_res_props->char_value.char_value));

                if((DP_API_STATUS_OK == status) && (content_result.num_of_results_filled != 0))
                {
                    for (res_list_index = 0; res_list_index < content_result.num_of_results_filled; res_list_index++)
                    {
                        if (CU_CONTENT_TYPE_PVR == type)
                        {
                            if (p_match_props[res_list_index].prog_id == prog_id)
                            {
                                break_loop = true;
                                break;
                            }
                        }
                        else if (CU_CONTENT_TYPE_GROUP == type)
                        {
                            if (p_match_props[res_list_index].series_id == series_id)
                            {
                                break_loop = true;
                                break;
                            }
                            else if (p_match_props[res_list_index].gp_hash_key == group_hash_key)
                            {
                                break_loop = true;
                                break;
                            }
                        }
                    }
                    if (break_loop == true)
                    {
                        *match_index = res_list_index + offset;
                    }
                }
                else
                {
                    break_loop = true;
                }
                offset = offset + num_of_elements;
            }
        }
        if (NULL != ppvr_result_prop)
        {
            DP_Free(ppvr_result_prop);
        }
        if (NULL != p_match_props)
        {
            DP_Free(p_match_props);
        }
        if (NULL != temp_filter_str)
        {
            DP_Free(temp_filter_str);
        }
    }
}

static void PVR_SetPropListForGroupQuery (DBO_PPVR_SEARCH_INFO *ppvr_search_info)
{
    BASIC_METADATA_INFO *basic_metadata_info = &(ppvr_search_info->basic_metadata_info);
    ULONG   offset = 0;
    EMD_PLANNER_PROP *pvr_prop_id = NULL;

    PVR_DECLARE_FUNCTION("PVR_SetPropListForGroupQuery");
    PVR_LOG_FN_ENTRY();

    memset(&basic_metadata_info->pvr_prop_id_grp[0], 0, NUM_BASIC_METADATA_GROUP_QUERY_PROPS);

    /*
     * Setting of request properties.
     */
    pvr_prop_id = &basic_metadata_info->pvr_prop_id_grp[0];

    DBP_UPDATE_PROP_ID(pvr_prop_id, EMD_PLANNER_PROP_PROGRAMID, offset);
    DBP_UPDATE_PROP_ID(pvr_prop_id, EMD_PLANNER_PROP_BOOKING_START_TIME, offset);
    DBP_UPDATE_PROP_ID(pvr_prop_id, EMD_PLANNER_PROP_EVENT_START_TIME, offset);

    if (TRUE == ppvr_search_info->is_utf8_conv_reqd)
    {
        DBP_UPDATE_PROP_ID(pvr_prop_id, EMD_PLANNER_PROP_VIRTUAL_TITLE, offset);
    }
    else
    {
        DBP_UPDATE_PROP_ID(pvr_prop_id, EMD_PLANNER_PROP_TITLE, offset);
    }

    DBP_UPDATE_PROP_ID(pvr_prop_id, EMD_PLANNER_PROP_VIRTUAL_GRP_COUNT,offset );

    /* update the number of properties*/
    basic_metadata_info->content_request.content_req_prop.num_props = offset;
    basic_metadata_info->content_request.content_req_prop.prop_id_list = (ULONG *)&basic_metadata_info->pvr_prop_id_grp[0];
}

static void PVR_SetGroupQueryPropValues(DP_GROUP_QUERY_RES_ELEM *search_result_element,
                                        ULONG num_of_elements,
                                        DBP_CONTENT_RES_PROP_VALUE *ppvr_result_prop)
{
    ULONG offset = 0;
    ULONG indx = 0;
    PVR_DECLARE_FUNCTION("SetBasicMetadataPropValues");
    PVR_LOG_INFO1(("num_of_elements[%lu]", num_of_elements));

    for (indx = 0; indx < num_of_elements; indx++)
    {
        /* Collapsing required, Request only Program ID and Sorting properties. */
        DBP_UPDATE_INT_CONTENT_RES_PROP(ppvr_result_prop,
            &(search_result_element[indx].program_id),
            offset);
        DBP_UPDATE_INT_CONTENT_RES_PROP(ppvr_result_prop,
            &search_result_element[indx].booking_time,
            offset);
        DBP_UPDATE_INT_CONTENT_RES_PROP(ppvr_result_prop,
            &search_result_element[indx].sch_start_time,
            offset);
        DBP_UPDATE_CHAR_CONTENT_RES_PROP(ppvr_result_prop,
            &search_result_element[indx].title[0],
            EPGE_NV_MAX_EVENT_NAME_SIZE,
            offset);
        DBP_UPDATE_INT_CONTENT_RES_PROP(ppvr_result_prop,
                                        &search_result_element[indx].group_count,
                                        offset);
    }
}

/* Deletes the search results which were inserted only by PPVR plugin*/
static void DeleteInsertedResults(DBO_SEARCH_REQ_SESSION *session_info)
{
    PVR_DECLARE_FUNCTION("DeleteInsertedResults");
    PVR_LOG_FN_ENTRY();

    /* Deleting the records from 0x10000000 to 0x1FFFFFFF */
    if (DP_API_STATUS_OK != DBO_DeletePluginRecords((void *)session_info->db_connmgr_hndl,
                        DBO_PLUGIN_TYPE_PPVR,
                        DB_SEARCH_ROW_INDEX(DBO_PLUGIN_TYPE_PPVR, 0),
                        DB_SEARCH_ROW_INDEX(DBO_PLUGIN_TYPE_PPVR, PLUGIN_MAX_RESULTS)))
    {
            PVR_LOG_ERROR(("DBO_DeletePluginRecords failed"));
    }

    PVR_LOG_FN_EXIT(0);
    return;
}

/******************************************************************************
 *  Function Name : isGroupContentQuery
 *****************************************************************************/
 /*!
 *  \brief          checks if a query is fired using Group content locator.
 *
 *  \param       gs_filter - GLOBAL_SEARCH_FILTER
 *
 *  \return        boolean value.
 *                   TRUE if query fired using Group content locator.
 *
 *****************************************************************************/
static BOOLEAN isGroupContentQuery (GLOBAL_SEARCH_FILTER   *gs_filter)
{
    USHORT              locator_index;
    LOCATOR             *locator = gs_filter->locator;
    STATUS              cu_status = NOT_OK;
    CU_CONTENT_SOURCE   cu_source = CU_CONTENT_SOURCE_INVALID;
    CU_CONTENT_TYPE     content_type = CU_CONTENT_TYPE_INVALID;

    if ((FILTER_MASK(gs_filter->filter_mask_hi,gs_filter->filter_mask_lo) & FILTER_MASK_CONTENT_LOCATOR_LIST)== FILTER_MASK_CONTENT_LOCATOR_LIST)
    {
        for (locator_index = 0;locator_index < gs_filter->no_of_loc;locator_index ++)
        {
            cu_source = CU_CONTENT_SOURCE_INVALID;
            content_type = CU_CONTENT_TYPE_INVALID;
            cu_status = CU_GetContentSource(&(locator[locator_index].content_identifier[0]), &cu_source);
            if ((OK == cu_status) && (CU_CONTENT_SOURCE_LOCAL == cu_source))
            {
                cu_status = CU_GetContentType(&(locator[locator_index].content_identifier[0]), &content_type);
                if ((OK == cu_status) && (content_type == CU_CONTENT_TYPE_GROUP))
                {
                    return true;
                }
            }
        }
    }
    return false;
}

